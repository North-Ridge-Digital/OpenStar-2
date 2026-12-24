/*
 * tsii_shared_msgs.cpp - host <-> card message rings in BAR0 (tsii_encoder.sys 1.0.9).
 *
 * Authors: The 3D Crew (the in-house IntelliStar developer group, Atlanta). Reconstruction of
 * c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_encoder_driver_project\sys\tsii_shared_msgs.cpp
 * from the 1.0.9 checked build and its PDB, functions in the original line order.
 *
 * Two TsiiMsgqAdmin blocks at BAR0 + 0x20000 (downstream, host -> card) and BAR0 + 0x20010
 * (upstream, card -> host), all four words big-endian BAR0 offsets {start, end, next_wr,
 * next_rd}. The host writes downstream next_wr and upstream next_rd only. Message headers carry
 * the signature 0x13377331 and a big-endian msgSize.
 */
#include "tsii_precomp.h"
#include "tsii_encoder_wdf.h"

/* 0x142A0 InitSharedMessageBuffer -- spin locks and a copy buffer as large as the upstream ring
 * (original defect: called on every D0 entry; nothing frees the locks, and the buffer of the
 * previous D0 cycle is freed but not NULLed) */
BOOLEAN
InitSharedMessageBuffer(VOID)
{
    ULONG bufferSize;

    if (!NT_SUCCESS(WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->messaging.dpcSpinLock))) {
        DbgPrint("Unable to create dpc spin lock\n");
        return FALSE;
    }
    if (!NT_SUCCESS(WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->messaging.sendSpinLock))) {
        DbgPrint("Unable to create msg send spin lock\n");
        return FALSE;
    }
    bufferSize = sizeof(ULONG) * (ULONG)(gPdx->tsiiUpstreamQBufEnd - gPdx->tsiiUpstreamQBufStart);
    gPdx->messaging.sharedMsgTempBuffer = ExAllocatePoolWithTag(NonPagedPool, bufferSize, 'bqms');
    if (gPdx->messaging.sharedMsgTempBuffer == NULL) {
        DbgPrint("Unable to allocate %u bytes of memory for SharedMessageBuffer\n", bufferSize);
        return FALSE;
    }
    DbgPrint("Allocated Shared Msg buffer size: %d\n", bufferSize);
    return TRUE;
}

/* 0x14380 UninitSharedMessageBuffer */
VOID
UninitSharedMessageBuffer(VOID)
{
    DbgPrint("UninitSharedMessageBuffer\n");
    if (gPdx->messaging.sharedMsgTempBuffer != NULL) {
        DbgPrint("Freeing Shared Message Buffer\n");
        ExFreePoolWithTag(gPdx->messaging.sharedMsgTempBuffer, 0);
    }
}

/*
 * 0x143D0 ReadSharedRegister -- reads a ring register the card may be updating until two
 * consecutive reads agree; prints the history when that took more than one retry.
 * original defect: no bound -- more than 10 retries run past values[21].
 */
ULONG
ReadSharedRegister(
    unsigned long *reg,
    char regChar
    )
{
    int i;
    int idx;
    ULONG values[21];
    int reads;

    idx = 0;
    reads = 0;
    values[0] = READ_REGISTER_ULONG(reg);
    values[1] = READ_REGISTER_ULONG(reg);
    while (values[idx] != values[idx + 1]) {
        idx += 2;
        reads++;
        values[idx] = READ_REGISTER_ULONG(reg);
        values[idx + 1] = READ_REGISTER_ULONG(reg);
    }
    if (reads > 1) {
        DbgPrint("RC:%c:%d vals: ", regChar, reads);
        for (i = 0; i < idx; i++) {
            DbgPrint(" 0x%08x", values[i]);
        }
    }
    return values[idx + 1];
}

/*
 * 0x144B0 SendMessage -- copies one message into the downstream ring (wrapping if needed) and
 * advances next_wr. Callers hold messaging.sendSpinLock and ring the doorbell themselves.
 * msgHdr->msgSize is converted to big-endian in place.
 * original defect: the "wrapped" free-space test has no -1, so a message can fill the ring
 * completely and make head == tail (= empty) for the card.
 */
BOOLEAN
SendMessage(
    PTsiiMsgHeader msgHdr
    )
{
    ULONG tail;
    ULONG ms2;
    PUCHAR baseAddr;
    PUCHAR dest;
    ULONG end;
    ULONG start;
    ULONG ms1;
    ULONG head;
    PTsiiMsgqAdmin dsq;
    USHORT msgSize;
    ULONG freeSpace;

    dsq = gPdx->tsiiDownstreamQAdmin;
    baseAddr = (PUCHAR)gPdx->bar0VirtualAddress;
    head = ReadSharedRegister((unsigned long *)&dsq->next_wr, 's');
    tail = ReadSharedRegister((unsigned long *)&dsq->next_rd, 's');
    start = ReadSharedRegister((unsigned long *)&dsq->start, 's');
    end = ReadSharedRegister((unsigned long *)&dsq->end, 's');
    head = ntohl(head);
    tail = ntohl(tail);
    start = ntohl(start);
    end = ntohl(end);

    msgSize = msgHdr->msgSize;
    msgHdr->msgSize = htons(msgHdr->msgSize);

    if (head >= tail) {
        ms1 = end - head;
        ms2 = tail - start;
        freeSpace = ms1 + ms2;
        if (msgSize > freeSpace) {
            DbgPrint("Host Outbound Queue Full\n");
            return FALSE;
        } else if (msgSize > ms1) {
            /* wraps: first part up to the end of the ring, the rest from its start */
            ms2 = msgSize - ms1;
            dest = baseAddr + head;
            memcpy(dest, msgHdr, ms1);
            dest = baseAddr + start;
            memcpy(dest, (PUCHAR)msgHdr + ms1, ms2);
            head = start + ms2;
            WRITE_REGISTER_ULONG((PULONG)&dsq->next_wr, htonl(head));
        } else {
            dest = baseAddr + head;
            memcpy(dest, msgHdr, msgSize);
            head += msgSize;
            if (head == end) {
                head = start;
            }
            WRITE_REGISTER_ULONG((PULONG)&dsq->next_wr, htonl(head));
        }
    } else {
        if (tail - head - 1 < msgSize) {
            DbgPrint("Host Outbound Queue Full\n");
            return FALSE;
        } else {
            dest = baseAddr + head;
            memcpy(dest, msgHdr, msgSize);
            head += msgSize;
            if (head == end) {
                head = start;
            }
            WRITE_REGISTER_ULONG((PULONG)&dsq->next_wr, htonl(head));
        }
    }
    return TRUE;
}

/*
 * 0x146D0 ReceiveMessage -- copies everything between next_rd and next_wr of the upstream ring
 * into messaging.sharedMsgTempBuffer and consumes it (next_rd = next_wr). DPC level.
 */
BOOLEAN
ReceiveMessage(VOID)
{
    PTsiiMsgqAdmin usq;
    PULONG tailAddr;
    ULONG unused = 0;                   /* INFERRED: [ebp-0Ch], initialised, never used */
    ULONG msgSize = 0;
    ULONG tail;
    ULONG ms2;
    PUCHAR baseAddr;
    ULONG end;
    ULONG start;
    ULONG ms1;
    ULONG head;

    UNREFERENCED_PARAMETER(unused);

    usq = gPdx->tsiiUpstreamQAdmin;
    baseAddr = (PUCHAR)gPdx->bar0VirtualAddress;
    head = ReadSharedRegister((unsigned long *)&usq->next_wr, 'r');
    tail = ReadSharedRegister((unsigned long *)&usq->next_rd, 'r');
    start = ReadSharedRegister((unsigned long *)&usq->start, 'r');
    end = ReadSharedRegister((unsigned long *)&usq->end, 'r');
    head = ntohl(head);
    tail = ntohl(tail);
    start = ntohl(start);
    end = ntohl(end);

    gPdx->messaging.lastMsgWrite = head;
    gPdx->messaging.lastMsgRead = tail;
    gPdx->messaging.lastMsgStart = start;
    gPdx->messaging.lastMsgEnd = end;

    if (head == tail) {
        DbgPrint("Empty Rx Queue! We shouldn't have been interrupted\n");
        return FALSE;
    }

    tailAddr = (PULONG)(baseAddr + tail);
    gPdx->messaging.tailAddress = tailAddr;
    if (head > tail) {
        msgSize = head - tail;
        memcpy(gPdx->messaging.sharedMsgTempBuffer, tailAddr, msgSize);
        gPdx->messaging.sharedMsgTempBuffUsed = msgSize;
        tail = head;
        tail = htonl(tail);
        WRITE_REGISTER_ULONG((PULONG)&usq->next_rd, tail);
    } else {
        ms1 = end - tail;
        ms2 = head - start;
        msgSize = ms1 + ms2;
        memcpy(gPdx->messaging.sharedMsgTempBuffer, tailAddr, ms1);
        memcpy((PUCHAR)gPdx->messaging.sharedMsgTempBuffer + ms1, baseAddr + start, ms2);
        gPdx->messaging.sharedMsgTempBuffUsed = ms1 + ms2;
        tail = head;
        tail = htonl(tail);
        WRITE_REGISTER_ULONG((PULONG)&usq->next_rd, tail);
    }
    return TRUE;
}

/*
 * 0x148B0 DispatchMessage -- walks the copied messages; only HEALTH_OPCODE ones are handled
 * (ProcessConfigMsg), everything else is skipped. A bad signature drops the rest of the batch
 * after dumping 128 bytes. original defect: a msgSize of 0 with a good signature loops forever.
 */
VOID
DispatchMessage(VOID)
{
    USHORT msgPartLen;
    UCHAR msgCnt;
    ULONG totalMsgLength;
    char *msg;
    PTsiiKeyValueParams kvMsg;
    int jj;

    msgPartLen = 0;
    msgCnt = 0;
    totalMsgLength = gPdx->messaging.sharedMsgTempBuffUsed;
    msg = (char *)gPdx->messaging.sharedMsgTempBuffer;
    while (totalMsgLength != 0) {
        msgCnt++;
        kvMsg = (PTsiiKeyValueParams)msg;
        msgPartLen = ntohs(kvMsg->header.msgSize);
        if (kvMsg->header.signature != TSII_MSG_SIGNATURE_SWAPPED) {
            DbgPrint("msgLength: %d\n", totalMsgLength);
            DbgPrint("msgCnt: %d\n", msgCnt);
            DbgPrint("Invalid Framing Signature - Tossing Message\n");
            DbgPrint("Last Message: Read: 0x%08x Write: 0x%08x Start: 0x%08x End: 0x%08x Tail Addr: 0x%08p\n",
                     gPdx->messaging.lastMsgRead,
                     gPdx->messaging.lastMsgWrite,
                     gPdx->messaging.lastMsgStart,
                     gPdx->messaging.lastMsgEnd,
                     gPdx->messaging.tailAddress);
            DbgPrint("Msg Dump: (%d bytes)\n", totalMsgLength);
            for (jj = 0; jj < 128; jj++) {
                DbgPrint("%02x ", *msg++);
            }
            return;
        }
        if (kvMsg->header.opcode == HEALTH_OPCODE) {
            ProcessConfigMsg(kvMsg);
        }
        totalMsgLength -= msgPartLen;
        msg += msgPartLen;
    }
}
