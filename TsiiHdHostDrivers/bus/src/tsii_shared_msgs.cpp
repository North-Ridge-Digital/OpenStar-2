/*
 * tsii_shared_msgs.cpp - host <-> card message rings, message dispatch and the IP-over-transport
 * reassembly of tsii_bus.sys 1.0.9 (The 3D Crew). See tsii_shared_msgs.h for the ring layout.
 *
 * Ring admin words (start, end, next_wr, next_rd) are BAR0 offsets, big-endian. The PCIe read of
 * an admin word is retried until two consecutive reads agree (ReadSharedRegister).
 * Downstream (host -> PPC): the host owns next_wr ("head"), the PPC next_rd ("tail");
 * one byte is kept free when the ring is not wrapped. Upstream (PPC -> host): the reverse.
 */
#include "tsii_precomp.h"

/* IP datagram reassembly state (ProcessPacketMsg) */
static UCHAR ipPayload[IP_FRAME_BUFFER_SIZE];
static UCHAR *pIpPayload = ipPayload;
static USHORT currIpPktSize;
static bool gotFirstStartTransportPacket;
static USHORT ipPktsLeft;
static ULONG ipPktLen;
static UINT32 uniqueId;
static UCHAR lastCc;
static UCHAR thisCc;

/* 0x17520 InitSharedMessageBuffer */
UCHAR InitSharedMessageBuffer(VOID)
{
    SIZE_T bufferSize;

    if (!NT_SUCCESS(WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->messaging.dpcSpinLock)))
        DbgPrint("Unable to create dpc spin lock\n");

    if (!NT_SUCCESS(WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->messaging.sendSpinLock)))
        DbgPrint("Unable to create msg send spin lock\n");

    /* the whole upstream ring can be drained at once */
    bufferSize = (gPdx->tsiiUpstreamQBufEnd - gPdx->tsiiUpstreamQBufStart) * sizeof(ULONG);

    gPdx->messaging.sharedMsgTempBuffer = ExAllocatePoolWithTag(NonPagedPool, bufferSize, SHARED_MSG_POOL_TAG);
    if (gPdx->messaging.sharedMsgTempBuffer == NULL)
    {
        DbgPrint("Unable to allocate %u bytes of memory for SharedMessageBuffer\n", bufferSize);
        return FALSE;
    }

    DbgPrint("Allocated Shared Msg buffer size: %d\n", bufferSize);
    return TRUE;
}

/* 0x17590 UninitSharedMessageBuffer */
VOID UninitSharedMessageBuffer(VOID)
{
    DbgPrint("UninitSharedMessageBuffer\n");

    if (gPdx->messaging.sharedMsgTempBuffer != NULL)
    {
        DbgPrint("Freeing Shared Message Buffer\n");
        ExFreePoolWithTag(gPdx->messaging.sharedMsgTempBuffer, 0);
        /* original defect: the pointer is not cleared */
    }
}

/*
 * 0x175E0 ReadSharedRegister
 * Reads a ring admin word in pairs until both reads agree; c ('s' send / 'r' receive) tags the
 * debug output when more than one retry was needed.
 */
ULONG ReadSharedRegister(PULONG reg, char c)
{
    int i;
    int idx;
    ULONG values[21];
    int reads;

    idx = 0;
    reads = 0;

    values[idx] = READ_REGISTER_ULONG(reg);
    values[idx + 1] = READ_REGISTER_ULONG(reg);

    /* original defect: no bound on idx, values[] overflows after 10 mismatching pairs */
    while (values[idx] != values[idx + 1])
    {
        idx += 2;
        reads++;
        values[idx] = READ_REGISTER_ULONG(reg);
        values[idx + 1] = READ_REGISTER_ULONG(reg);
    }

    if (reads > 1)
    {
        DbgPrint("RC:%c:%d vals: ", c, reads);
        for (i = 0; i < idx; i++)
            DbgPrint(" 0x%08x", values[i]);
    }

    return values[idx + 1];
}

/*
 * 0x176C0 SendMessage
 * Copies one message into the downstream ring and advances next_wr. msgHdr->msgSize is given in
 * host order and is byte-swapped in place. Caller holds messaging.sendSpinLock.
 */
UCHAR SendMessage(PTsiiMsgHeader msgHdr)
{
    ULONG head;
    ULONG tail;
    ULONG start;
    ULONG end;
    PUCHAR baseAddr;
    PTsiiMsgqAdmin dsq;
    USHORT msgSize;
    ULONG ms1;
    ULONG ms2;
    ULONG availSize;
    PUCHAR headAddr;

    dsq = gPdx->tsiiDownstreamQAdmin;
    baseAddr = (PUCHAR)gPdx->bar0VirtualAddress;

    head  = ReadSharedRegister((PULONG)&dsq->next_wr, 's');
    tail  = ReadSharedRegister((PULONG)&dsq->next_rd, 's');
    start = ReadSharedRegister((PULONG)&dsq->start, 's');
    end   = ReadSharedRegister((PULONG)&dsq->end, 's');

    head  = RtlUlongByteSwap(head);
    tail  = RtlUlongByteSwap(tail);
    start = RtlUlongByteSwap(start);
    end   = RtlUlongByteSwap(end);

    msgSize = msgHdr->msgSize;
    msgHdr->msgSize = RtlUshortByteSwap(msgHdr->msgSize);

    if (head >= tail)
    {
        /* free space is [head, end) + [start, tail) */
        ms1 = end - head;
        ms2 = tail - start;
        availSize = ms1 + ms2;

        if (msgSize > availSize)
        {
            /* original defect: no byte is kept free here, a full ring looks empty */
            DbgPrint("Host Outbound Queue Full\n");
            return FALSE;
        }
        else
        {
            if (msgSize > ms1)
            {
                /* wraps */
                ms2 = msgSize - ms1;

                headAddr = baseAddr + head;
                memcpy(headAddr, msgHdr, ms1);

                headAddr = baseAddr + start;
                memcpy(headAddr, (PUCHAR)msgHdr + ms1, ms2);

                head = start + ms2;
                WRITE_REGISTER_ULONG((PULONG)&dsq->next_wr, RtlUlongByteSwap(head));
            }
            else
            {
                headAddr = baseAddr + head;
                memcpy(headAddr, msgHdr, msgSize);

                head += msgSize;
                if (head == end)
                    head = start;

                WRITE_REGISTER_ULONG((PULONG)&dsq->next_wr, RtlUlongByteSwap(head));
            }
        }
    }
    else
    {
        if ((tail - head - 1) < msgSize)
        {
            DbgPrint("Host Outbound Queue Full\n");
            return FALSE;
        }
        else
        {
            headAddr = baseAddr + head;
            memcpy(headAddr, msgHdr, msgSize);

            head += msgSize;
            if (head == end)
                head = start;

            WRITE_REGISTER_ULONG((PULONG)&dsq->next_wr, RtlUlongByteSwap(head));
        }
    }

    return TRUE;
}

/*
 * 0x178E0 ReceiveMessage
 * Copies everything queued in the upstream ring into messaging.sharedMsgTempBuffer and frees it
 * (next_rd = next_wr). Called from TsiiDpc under messaging.dpcSpinLock.
 */
UCHAR ReceiveMessage(VOID)
{
    ULONG msgLength;
    ULONG ms1;
    ULONG ms2;
    ULONG reads;
    ULONG head;
    ULONG tail;
    ULONG start;
    ULONG end;
    PUCHAR baseAddr;
    PULONG tailAddr;
    PTsiiMsgqAdmin usq;

    msgLength = 0;
    reads = 0;

    usq = gPdx->tsiiUpstreamQAdmin;
    baseAddr = (PUCHAR)gPdx->bar0VirtualAddress;

    head  = ReadSharedRegister((PULONG)&usq->next_wr, 'r');
    tail  = ReadSharedRegister((PULONG)&usq->next_rd, 'r');
    start = ReadSharedRegister((PULONG)&usq->start, 'r');
    end   = ReadSharedRegister((PULONG)&usq->end, 'r');

    head  = RtlUlongByteSwap(head);
    tail  = RtlUlongByteSwap(tail);
    start = RtlUlongByteSwap(start);
    end   = RtlUlongByteSwap(end);

    gPdx->messaging.lastMsgWrite = head;
    gPdx->messaging.lastMsgRead  = tail;
    gPdx->messaging.lastMsgStart = start;
    gPdx->messaging.lastMsgEnd   = end;

    if (head == tail)
    {
        DbgPrint("Empty Rx Queue! We shouldn't have been interrupted\n");
        return FALSE;
    }

    tailAddr = (PULONG)(baseAddr + tail);
    gPdx->messaging.tailAddress = tailAddr;

    if (head > tail)
    {
        msgLength = head - tail;
        memcpy(gPdx->messaging.sharedMsgTempBuffer, tailAddr, msgLength);
        gPdx->messaging.sharedMsgTempBuffUsed = msgLength;

        /* consumed everything up to head */
        tail = head;
        tail = RtlUlongByteSwap(tail);
        WRITE_REGISTER_ULONG((PULONG)&usq->next_rd, tail);
    }
    else
    {
        /* wrapped: [tail, end) then [start, head) */
        ms1 = end - tail;
        ms2 = head - start;
        msgLength = ms1 + ms2;

        memcpy(gPdx->messaging.sharedMsgTempBuffer, tailAddr, ms1);
        memcpy((PUCHAR)gPdx->messaging.sharedMsgTempBuffer + ms1, baseAddr + start, ms2);
        gPdx->messaging.sharedMsgTempBuffUsed = ms1 + ms2;

        tail = head;
        tail = RtlUlongByteSwap(tail);
        WRITE_REGISTER_ULONG((PULONG)&usq->next_rd, tail);
    }

    return TRUE;
}

/* 0x17AE0 DispatchMessage - walks the received messages and hands each to its module by opcode */
VOID DispatchMessage(VOID)
{
    USHORT msgPartLen;
    UCHAR msgCnt;
    ULONG totalMsgLength;
    char *msg;
    PTsiiMsgHeader msgHdr;
    int jj;

    msgPartLen = 0;
    msgCnt = 0;

    totalMsgLength = gPdx->messaging.sharedMsgTempBuffUsed;
    msg = (char *)gPdx->messaging.sharedMsgTempBuffer;

    while (totalMsgLength != 0)
    {
        msgCnt++;

        msgHdr = (PTsiiMsgHeader)msg;
        msgPartLen = RtlUshortByteSwap(msgHdr->msgSize);

        if (msgHdr->signature != TSII_MSG_SIGNATURE_BE)
        {
            DbgPrint("msgLength: %d\n", totalMsgLength);
            DbgPrint("msgCnt: %d\n", msgCnt);
            DbgPrint("Invalid Framing Signature - Tossing Message\n");
            DbgPrint("Last Message: Read: 0x%08x Write: 0x%08x Start: 0x%08x End: 0x%08x Tail Addr: 0x%08p\n",
                     gPdx->messaging.lastMsgRead, gPdx->messaging.lastMsgWrite,
                     gPdx->messaging.lastMsgStart, gPdx->messaging.lastMsgEnd,
                     gPdx->messaging.tailAddress);
            DbgPrint("Msg Dump: (%d bytes)\n", totalMsgLength);

            for (jj = 0; jj < 128; jj++)
            {
                DbgPrint("%02x ", *msg);    /* original defect: signed char, 0x80+ print as ffffffxx */
                msg++;
            }

            return;
        }

        if (msgHdr->opcode == BOARD_OPCODE)
            ProcessBoardMsg(msgHdr);

        if (msgHdr->opcode == BLENDER_OPCODE)
            ProcessBlenderMsg((PTsiiFrameCreditMsg)msgHdr);

        if (msgHdr->opcode == SWITCHER_OPCODE)
            ProcessSwitchMsg(msgHdr);

        if (msgHdr->opcode == ONLINE_DECODER_OPCODE)
            ProcessOnlineDecoderMsg(msgHdr);

        if (msgHdr->opcode == OFFLINE_DECODER_OPCODE)
            ProcessOfflineDecoderMsg(msgHdr);

        if (msgHdr->opcode == PACKET_OPCODE)
            ProcessPacketMsg((PTsiiTransportPktMsg)msgHdr);

        if (msgHdr->opcode == HEALTH_OPCODE)
            ProcessConfigMsg((PTsiiKeyValueParams)msgHdr);

        totalMsgLength -= msgPartLen;
        msg += msgPartLen;
    }
}

/* 0x17CD0 ProcessBoardMsg */
UCHAR ProcessBoardMsg(PTsiiMsgHeader msg)
{
    DbgPrint("ProcessBoardMsg()\n");
    DbgPrint("Command: 0x%x\n", msg->command);
    return TRUE;
}

/*
 * 0x17D10 ProcessBlenderMsg
 *   BLENDER_FRAME_FREE_CMD   the PPC is done with host frame hostIndex: back on ppcFreeFrameQueue
 *   BLENDER_FRAME_CREDIT_CMD the PPC can take 'credits' more frames
 *   BLENDER_VITC_CMD         the video time code of the frame going out now (once per frame)
 */
bool ProcessBlenderMsg(PTsiiFrameCreditMsg msg)
{
    bool status;
    PVOID semsX[2];
    UCHAR cmd;
    PTsiiFrameMsg tsiiFreeFrame;
    UCHAR index;
    PTsiiFrame tsiiFrame;
    PTsiiFrameCreditMsg frameCredit;
    PTsiiVitcMsg tsiiVitc;
    TSII_VITC currVitc;
    UINT32 vitcDiff;

    status = true;

    semsX[0] = &gPdx->frameCreditSem;
    semsX[1] = &gPdx->freeFrameSem;

    cmd = msg->header.command;

    WdfSpinLockAcquire(gPdx->blender.blenderShutdownSpinLock);

    if (gPdx->blender.xmitThreadState == Started)
    {
        switch (cmd)
        {
        case BLENDER_FRAME_FREE_CMD:
            tsiiFreeFrame = (PTsiiFrameMsg)msg;
            index = tsiiFreeFrame->hostIndex;
            tsiiFrame = (PTsiiFrame)(gPdx->commonBufferBaseVA + (index * TSII_HOST_FRAME_STRIDE));

            WdfSpinLockAcquire(gPdx->ppcFFQSpinLock);
            gPdx->ppcFreeFrameQueue.Write(tsiiFrame);
            WdfSpinLockRelease(gPdx->ppcFFQSpinLock);

            KeReleaseSemaphore(&gPdx->freeFrameSem, 0, 1, FALSE);
            break;

        case BLENDER_FRAME_CREDIT_CMD:
            frameCredit = msg;
            gPdx->frameCredits = frameCredit->credits;
            KeReleaseSemaphore(&gPdx->frameCreditSem, 0, frameCredit->credits, FALSE);

            /* INFERRED: a disabled test path (the code is there, the condition is constant false) */
            if (0)
            {
                WdfSpinLockAcquire(gPdx->blender.blenderCloseSpinLock);
                BlenderSendRedFrame();
                WdfSpinLockRelease(gPdx->blender.blenderCloseSpinLock);
            }
            break;

        case BLENDER_VITC_CMD:
            tsiiVitc = (PTsiiVitcMsg)msg;
            currVitc = tsiiVitc->vitc;

            WdfSpinLockAcquire(gPdx->blender.blenderSpinLock);

            /* keep the rendered time code the same distance ahead of video */
            vitcDiff = CalcVitcDifference(gPdx->blender.renderedVitc, gPdx->videoVitc);
            gPdx->videoVitc = UpdateVitcByOffset(gPdx->videoVitc, 1);

            if (!CompareVitc(&currVitc, &gPdx->videoVitc))
            {
                gPdx->blender.renderedVitc = UpdateVitcByOffset(currVitc, (UCHAR)vitcDiff);
                DbgPrint("Adj vitc by: %03d\n", vitcDiff);
            }
            else if (vitcDiff == 0)
            {
                gPdx->blender.renderedVitc = gPdx->videoVitc;
            }

            WdfSpinLockRelease(gPdx->blender.blenderSpinLock);

            gPdx->videoVitc = currVitc;

            if (!gPdx->gotFirstVitc)
                gPdx->gotFirstVitc = TRUE;

            CheckVideoTimeCodeSignal();
            CheckRenderTimeCodeSignal();
            break;

        default:
            break;
        }
    }

    WdfSpinLockRelease(gPdx->blender.blenderShutdownSpinLock);

    return status;
}

/* 0x17F90 ProcessSwitchMsg */
UCHAR ProcessSwitchMsg(PTsiiMsgHeader msg)
{
    UNREFERENCED_PARAMETER(msg);
    DbgPrint("ProcessSwitchMsg()\n");
    return TRUE;
}

/* 0x17FB0 ProcessOnlineDecoderMsg */
UCHAR ProcessOnlineDecoderMsg(PTsiiMsgHeader msg)
{
    UNREFERENCED_PARAMETER(msg);
    DbgPrint("ProcessOnlineDecoderMsg()\n");
    return TRUE;
}

/* 0x17FD0 ProcessOfflineDecoderMsg - OFFLINE_DECODER_MPEG_CREDIT_CMD */
UCHAR ProcessOfflineDecoderMsg(PTsiiMsgHeader msg)
{
    PTsiiMpegCreditMsg mpegCredit;

    if (msg->command == OFFLINE_DECODER_MPEG_CREDIT_CMD)
    {
        mpegCredit = (PTsiiMpegCreditMsg)msg;
        gPdx->mpegCredits += mpegCredit->credits;
        KeReleaseSemaphore(&gPdx->mpegCreditSem, 0, mpegCredit->credits, FALSE);
    }

    return TRUE;
}

/* MPEG-2 transport packet header (first 4 bytes, read as a little-endian dword) */

/* 0x18050 GetTransportHdrByteSync */
char GetTransportHdrByteSync(int v)
{
    v &= 0x000000FF;
    return (char)v;
}

/* 0x18070 GetTransportHdrErrorIndicator */
char GetTransportHdrErrorIndicator(int v)
{
    return (char)((v >> 8) & 0x80);
}

/* 0x18090 GetTransportHdrPayloadUnitStart */
char GetTransportHdrPayloadUnitStart(int v)
{
    return (char)((v >> 8) & 0x40);
}

/* 0x180B0 GetTransportHdrPID */
short GetTransportHdrPID(int v)
{
    short x;

    x = (short)(v >> 8);
    return RtlUshortByteSwap(x) & 0x1FFF;
}

/* 0x180E0 GetTransportAdaptationField */
char GetTransportAdaptationField(int v)
{
    return (char)((((v >> 24) & 0x30) >> 4) & 0x3);
}

/* 0x18100 GetTransportContinuityCounter */
char GetTransportContinuityCounter(int v)
{
    return (char)((v >> 24) & 0x0F);
}

/* 0x18120 ExtractTransportHeader - returns TRUE for payload_unit_start */
UCHAR ExtractTransportHeader(PUCHAR *currPktPtr, PUCHAR cc)
{
    UCHAR rc;
    ULONG transportHdr;
    short pid;
    UCHAR cCounter;

    rc = FALSE;

    transportHdr = *(PULONG)*currPktPtr;

    if (GetTransportHdrByteSync(transportHdr) != TS_SYNC_BYTE)
        DbgPrint("Invalid Transport Header Sync Byte!!!\n");

    /* original defect: the char result sign-extends to -128, so this never matches */
    if (GetTransportHdrErrorIndicator(transportHdr) == 0x80)
        DbgPrint("Transport Error Bit Set!!!\n");

    if (GetTransportHdrPayloadUnitStart(transportHdr) == 0x40)
        rc = TRUE;
    else
        rc = FALSE;

    pid = GetTransportHdrPID(transportHdr);

    switch (GetTransportAdaptationField(transportHdr))
    {
    default:    /* INFERRED: evaluated, not used */
        break;
    }

    cCounter = GetTransportContinuityCounter(transportHdr);
    *cc = cCounter;

    *currPktPtr += 4;

    return rc;
}

/*
 * 0x181E0 ExtractEthernetHeader
 * Builds the Ethernet header for a forwarded datagram: destination is the IPv4 multicast MAC of
 * the datagram's destination address (01:00:5E + low 23 bits), source 00:1E:BE:5B:2D:BF, IPv4.
 */
VOID ExtractEthernetHeader(PUCHAR *currPktPtr, PUCHAR *pIpPayload)
{
    UCHAR destIpAddr[4];
    UCHAR ethernet2Hdr[14];

    *(UNALIGNED ULONG *)destIpAddr = *(UNALIGNED ULONG *)(*currPktPtr + 16 + 12);

    ethernet2Hdr[0]  = 0x01;
    ethernet2Hdr[1]  = 0x00;
    ethernet2Hdr[2]  = 0x5E;
    ethernet2Hdr[3]  = destIpAddr[1];   /* original defect: the 0x7F mask of the multicast mapping is missing */
    ethernet2Hdr[4]  = destIpAddr[2];
    ethernet2Hdr[5]  = destIpAddr[3];
    ethernet2Hdr[6]  = 0x00;
    ethernet2Hdr[7]  = 0x1E;
    ethernet2Hdr[8]  = 0xBE;
    ethernet2Hdr[9]  = 0x5B;
    ethernet2Hdr[10] = 0x2D;
    ethernet2Hdr[11] = 0xBF;
    ethernet2Hdr[12] = 0x08;
    ethernet2Hdr[13] = 0x00;

    memcpy(*pIpPayload, ethernet2Hdr, sizeof(ethernet2Hdr));
    *pIpPayload += sizeof(ethernet2Hdr);

    /* INFERRED: what the 12 bytes after the pointer field are (a carousel/encapsulation header) */
    *currPktPtr += 12;
}

/* 0x18290 ExtractIpPacketLen - IPv4 total length (0 if not a 20-byte-header IPv4 packet) */
USHORT ExtractIpPacketLen(PUCHAR *currPktPtr, PUCHAR *pIpPayload, UINT32 *uniqueId)
{
    USHORT uid;
    USHORT totalPktLen;

    UNREFERENCED_PARAMETER(pIpPayload);

    if (**currPktPtr != 0x45)
    {
        DbgPrint("Invalid Ip packet hdr\n");
        return 0;
    }

    uid = *(UNALIGNED USHORT *)(*currPktPtr + 4);
    *uniqueId = RtlUshortByteSwap(uid);

    totalPktLen = *(UNALIGNED USHORT *)(*currPktPtr + 2);
    return RtlUshortByteSwap(totalPktLen);
}

/*
 * 0x18300 ProcessPacketMsg - PACKET_OPCODE / PACKET_UPSTR_IP_PKT_CMD
 * The payload is a run of 188-byte transport packets carrying IP datagrams. A packet with
 * payload_unit_start begins a datagram (after a pointer byte and a 12-byte header); the datagram is
 * reassembled in ipPayload behind a synthetic Ethernet header and passed up to TsiiNdis.
 */
UCHAR ProcessPacketMsg(PTsiiTransportPktMsg msg)
{
    bool ipStartPacket;
    bool resetIp;
    PTsiiTransportPktMsg transportPacket;
    UINT32 totalTransportSize;
    PUCHAR pTransportPayload;
    UINT32 tpPacketCnt;
    PUCHAR currPktPtr;
    bool startTpPacket;
    IP_DATA_PACKET ipData;

    ipStartPacket = false;
    resetIp = false;

    switch (msg->header.command)
    {
    case PACKET_UPSTR_IP_PKT_CMD:
        transportPacket = msg;
        totalTransportSize = RtlUlongByteSwap(transportPacket->payloadCount);
        pTransportPayload = transportPacket->payload;

        tpPacketCnt = 0;
        while (tpPacketCnt < totalTransportSize)
        {
            currPktPtr = pTransportPayload;

            startTpPacket = ExtractTransportHeader(&currPktPtr, &thisCc);
            lastCc = thisCc;

            if (startTpPacket)
            {
                currPktPtr++;   /* pointer field */

                pIpPayload = ipPayload;
                ExtractEthernetHeader(&currPktPtr, &pIpPayload);

                ipPktLen = ExtractIpPacketLen(&currPktPtr, &pIpPayload, &uniqueId);
                ipPktsLeft = (USHORT)ipPktLen;
                ipPktsLeft += 4;

                if (ipPktsLeft == 0)
                {
                    pIpPayload = ipPayload;
                    pTransportPayload += TS_PACKET_SIZE;
                    tpPacketCnt += TS_PACKET_SIZE;
                    continue;
                }

                ipStartPacket = true;
                gotFirstStartTransportPacket = true;
            }
            else
            {
                if (!gotFirstStartTransportPacket)
                {
                    DbgPrint("T2 cc: %d uid: 0x%x\n", thisCc, uniqueId);
                    pTransportPayload += TS_PACKET_SIZE;
                    tpPacketCnt += TS_PACKET_SIZE;
                    continue;
                }

                ipStartPacket = false;
            }

            /* 171 = 188 - 4 (TS header) - 1 (pointer) - 12; 184 = 188 - 4 */
            if (ipStartPacket)
            {
                if (ipPktsLeft > 171)
                    currIpPktSize = 171;
                else
                    currIpPktSize = ipPktsLeft;
            }
            else
            {
                if (ipPktsLeft < 184)
                    currIpPktSize = ipPktsLeft;
                else
                    currIpPktSize = 184;
            }

            memcpy(pIpPayload, currPktPtr, currIpPktSize);
            ipPktsLeft -= currIpPktSize;

            if (ipPktsLeft == 0)
            {
                ipPktLen += 14;     /* Ethernet header */
                memcpy(ipData.payload, ipPayload, ipPktLen);
                ipData.payloadCount = ipPktLen;

                if (gPdx->ndisMpReady)
                    gPdx->fnWriteIpData(ipData, gPdx->mpAdapter);

                resetIp = true;
            }
            else
            {
                resetIp = false;
                pIpPayload += currIpPktSize;
                if (pIpPayload >= &ipPayload[sizeof(ipPayload)])
                    resetIp = true;
            }

            if (resetIp)
            {
                pIpPayload = ipPayload;
                gotFirstStartTransportPacket = false;
            }

            pTransportPayload += TS_PACKET_SIZE;
            tpPacketCnt += TS_PACKET_SIZE;
        }
        break;

    default:
        DbgPrint("Unhandled packet message\n");
        break;
    }

    return TRUE;
}
