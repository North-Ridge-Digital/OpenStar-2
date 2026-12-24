/*
 * msgq.c -- shared-memory message queues between the PC and the Cirrus board.
 *
 * TsiiMsgq lives at BAR2 offset 0 (DDR 0xA0400000 on the board). queues[MSGQ_FROM_PC] (the
 * driver calls it the "downstream" queue) carries PC->board messages; queues[MSGQ_TO_PC]
 * ("upstream") board->PC messages. start/end/next_wr/next_rd are BAR2 offsets. The board's
 * values are read with TsiiReadSharedRegister, which re-reads until two consecutive reads agree
 * (PCIe reads racing the board's writes).
 * There is no interrupt: TsiiEvtTimerFunc polls the upstream queue every 10 ms.
 */
#include "tsii_bus.h"

/*
 * 0x19350 InitSharedMessageBuffer -- creates the DPC/send locks and allocates a buffer the size of
 * the upstream ring (pool tag 'smqb').
 */
BOOLEAN
InitSharedMessageBuffer(VOID)
{
    SIZE_T numberOfBytes;

    if (WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->DpcLock) < 0) {
        DbgPrint("Unable to create dpc spin lock\n");
    }
    if (WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->MsgSendLock) < 0) {
        DbgPrint("Unable to create msg send spin lock\n");
    }
    numberOfBytes = sizeof(ULONG) * ((PULONG)gPdx->tsiiUpstreamQEnd - (PULONG)gPdx->tsiiUpstreamQStart);
    if (numberOfBytes == 0) {
        DbgPrint("Uninitialized SharedMessageBuffer ???\n", 0);
        return FALSE;
    }
    DbgPrint("Allocating: %d bytes for SharedMessageBuffer\n", numberOfBytes);
    gPdx->SharedMessageBuffer = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, numberOfBytes, 'bqms');
    if (gPdx->SharedMessageBuffer == NULL) {
        DbgPrint("Unable to allocate %u bytes of memory for SharedMessageBuffer\n", numberOfBytes);
        return FALSE;
    }
    DbgPrint("Allocated Shared Msg buffer size: %d\n", numberOfBytes);
    return TRUE;
}

/*
 * 0x19490 UninitSharedMessageBuffer (frees with tag 0, pointer not cleared -- as original)
 */
VOID
UninitSharedMessageBuffer(VOID)
{
    DbgPrint("UninitSharedMessageBuffer\n");
    if (gPdx->SharedMessageBuffer != NULL) {
        DbgPrint("Freeing Shared Message Buffer\n");
        ExFreePoolWithTag(gPdx->SharedMessageBuffer, 0);
    }
}

/*
 * 0x194E0 TsiiReadSharedRegister -- reads a ULONG pairwise until two consecutive reads match
 * (at most 9 extra pairs). Tag is 's' (send path) or 'r' (read path) in the trace.
 */
ULONG
TsiiReadSharedRegister(
    _In_ volatile ULONG *Register,
    _In_ CHAR Tag
    )
{
    int retries;
    ULONG values[20];
    int n;
    int i;

    n = 0;
    retries = 0;
    values[0] = READ_REGISTER_ULONG(Register);
    values[n + 1] = READ_REGISTER_ULONG(Register);
    while (n < 18 && values[n] != values[n + 1]) {
        n += 2;
        ++retries;
        values[n] = READ_REGISTER_ULONG(Register);
        values[n + 1] = READ_REGISTER_ULONG(Register);
    }
    if (retries > 1) {
        ++gPdx->dbg_errReadSharedRegisterCnt;
        DbgPrint("RC:%c:%d vals: ", Tag, retries);
        for (i = 0; i < n; ++i) {
            DbgPrint(" 0x%08x", values[i]);
        }
    }
    return values[n + 1];
}

/*
 * 0x19670 TsiiSendSharedMessage -- copies one message into the PC->board ring. When the message
 * does not fit before the end, a filler message (opcode ROLLOVER) covering the rest is written
 * and the message goes to the start. Caller holds MsgSendLock. (Branch order and the duplicated
 * "queue full" exits follow the original's code layout.)
 */
BOOLEAN
TsiiSendSharedMessage(
    _In_ PVOID Message
    )
{
    ULONG nextRd;
    ULONG nextWr;
    PUCHAR bar2;
    TsiiFillerMsg filler;
    ULONG end;
    ULONG start;
    PTsiiMsgqAdmin admin;
    USHORT msgSize;

    admin = gPdx->tsiiDownstreamQAdmin;
    bar2 = gPdx->Bar2VirtAddr;
    nextWr = TsiiReadSharedRegister((volatile ULONG *)&admin->next_wr, 's');
    nextRd = TsiiReadSharedRegister((volatile ULONG *)&admin->next_rd, 's');
    start = TsiiReadSharedRegister((volatile ULONG *)&admin->start, 's');
    end = TsiiReadSharedRegister((volatile ULONG *)&admin->end, 's');
    msgSize = ((PTsiiMsgHeader)Message)->msgSize;
    filler.header.signature = MSG_SIGNATURE;
    filler.header.msgSize = sizeof(TsiiFillerMsg);
    filler.header.command = 0;
    filler.header.opcode = ROLLOVER_OPCODE;
    filler.header.dmaPtr = 0;
    filler.header.dmaSize = 0;
    if (nextWr >= nextRd) {
        if ((ULONG64)msgSize + sizeof(TsiiFillerMsg) >= end - nextWr && msgSize >= nextRd - start) {
            ++gPdx->dbg_PCtoBoardSMQFullCnt;
            DbgPrint("PCtoBoard Queue Full\n");
            return FALSE;
        }
        if ((ULONG64)msgSize + sizeof(TsiiFillerMsg) >= end - nextWr) {
            filler.header.msgSize = (USHORT)(end - nextWr);
            memcpy(bar2 + nextWr, &filler, sizeof(TsiiFillerMsg));
            nextWr = start;
        }
        memcpy(bar2 + nextWr, Message, msgSize);
        WRITE_REGISTER_ULONG((volatile ULONG *)&admin->next_wr, msgSize + nextWr);
    } else {
        if (msgSize > nextRd - nextWr - 1) {
            ++gPdx->dbg_PCtoBoardSMQFullCnt;
            DbgPrint("PCtoBoard Queue Full\n");
            return FALSE;
        }
        memcpy(bar2 + nextWr, Message, msgSize);
        nextWr = msgSize + nextWr;
        if (nextWr == end) {
            ++gPdx->dbg_PCtoBoardSMQUnexpectedWrap;
            DbgPrint("UNEXPECTED next_wr wrapped!\n");
            nextWr = start;
        }
        WRITE_REGISTER_ULONG((volatile ULONG *)&admin->next_wr, nextWr);
    }
    return TRUE;
}

/*
 * 0x19930 TsiiReadSharedMessages -- copies everything between next_rd and next_wr of the
 * board->PC ring into SharedMessageBuffer (unwrapping) and consumes it.
 */
BOOLEAN
TsiiReadSharedMessages(VOID)
{
    PTsiiMsgqAdmin admin;
    PUCHAR tail;
    ULONG nextRd;
    PUCHAR bar2;
    ULONG end;
    ULONG start;
    ULONG nextWr;

    admin = gPdx->tsiiUpstreamQAdmin;
    bar2 = gPdx->Bar2VirtAddr;
    nextWr = TsiiReadSharedRegister((volatile ULONG *)&admin->next_wr, 'r');
    nextRd = TsiiReadSharedRegister((volatile ULONG *)&admin->next_rd, 'r');
    start = TsiiReadSharedRegister((volatile ULONG *)&admin->start, 'r');
    end = TsiiReadSharedRegister((volatile ULONG *)&admin->end, 'r');
    gPdx->LastUsWrite = nextWr;
    gPdx->LastUsRead = nextRd;
    gPdx->LastUsStart = start;
    gPdx->LastUsEnd = end;
    if (nextWr == nextRd) {
        return FALSE;
    }
    tail = bar2 + nextRd;
    gPdx->LastUsTailAddr = tail;
    if (nextWr > nextRd) {
        memcpy(gPdx->SharedMessageBuffer, tail, nextWr - nextRd);
        gPdx->SharedMessageLength = nextWr - nextRd;
        WRITE_REGISTER_ULONG((volatile ULONG *)&admin->next_rd, nextWr);
    } else {
        memcpy(gPdx->SharedMessageBuffer, tail, end - nextRd);
        memcpy(gPdx->SharedMessageBuffer + end - nextRd, bar2 + start, nextWr - start);
        gPdx->SharedMessageLength = nextWr - start + end - nextRd;
        WRITE_REGISTER_ULONG((volatile ULONG *)&admin->next_rd, nextWr);
    }
    return TRUE;
}

/* 0x19DF0 */
static BOOLEAN
TsiiProcessTestMsg(
    _In_ PTsiiMsgHeader Message
    )
{
    DbgPrint("ProcessTestMsg()\n");
    DbgPrint("Command: 0x%x\n", Message->command);
    return TRUE;
}

/* 0x19E30 -- ROLLOVER (filler) message: nothing to do. */
static BOOLEAN
TsiiProcessRolloverMsg(VOID)
{
    return TRUE;
}

/*
 * 0x19E40 TsiiProcessDmaReleaseMsg -- the board has finished DMAing kernel frame hostIndex:
 * return it to ppcFFQ and release one count of ppcFFQSemaphore (wakes the Blender thread).
 */
static BOOLEAN
TsiiProcessDmaReleaseMsg(
    _In_ PTsiiFrameMsg Message
    )
{
    UCHAR opcode;
    UCHAR index;
    PVOID kFrame;

    opcode = Message->header.opcode;
    WdfSpinLockAcquire(gPdx->BlenderShutdownLock);
    if (!gPdx->BlenderShutdown && opcode == DMA_RELEASE_OPCODE) {
        index = Message->hostIndex;
        if (index < TSII_KERNEL_FRAME_COUNT) {
            if (gPdx->ExpectedFrameIndex == 7) {
                gPdx->ExpectedFrameIndex = 0;
            } else {
                ++gPdx->ExpectedFrameIndex;
            }
            if (gPdx->ExpectedFrameIndex != index) {
                ++gPdx->dbg_unexpectedIndexCnt;
                DbgPrint("ERROR expect index %d got %d\n", gPdx->ExpectedFrameIndex, index);
            }
            kFrame = gPdx->CommonBufferVa + TSII_KERNEL_FRAME_STRIDE * index;
            WdfSpinLockAcquire(gPdx->ppcFFQLock);
            FrameQueuePush(&gPdx->ppcFFQ, kFrame);
            WdfSpinLockRelease(gPdx->ppcFFQLock);
            KeReleaseSemaphore(&gPdx->ppcFFQSemaphore, 0, 1, FALSE);
        } else {
            DbgPrint("ERROR frame index %d out of range [0-%d]\n", index, TSII_KERNEL_FRAME_COUNT);
        }
    }
    WdfSpinLockRelease(gPdx->BlenderShutdownLock);
    return TRUE;
}

/*
 * 0x19B50 TsiiProcessSharedMessages -- walks the messages copied by TsiiReadSharedMessages.
 * A bad signature abandons the rest of the batch and dumps 128 bytes.
 */
VOID
TsiiProcessSharedMessages(VOID)
{
    UCHAR msgCnt;
    PUCHAR msg;
    int msgLength;
    USHORT msgSize;
    int j;

    msgCnt = 0;
    msgLength = (int)gPdx->SharedMessageLength;
    msg = gPdx->SharedMessageBuffer;
    while (msgLength != 0) {
        ++msgCnt;
        msgSize = ((PTsiiMsgHeader)msg)->msgSize;
        if (((PTsiiMsgHeader)msg)->signature != MSG_SIGNATURE) {
            DbgPrint("msgLength: %d\n", msgLength);
            DbgPrint("msgCnt: %d\n", msgCnt);
            DbgPrint("Invalid Framing Signature - Tossing Message\n");
            DbgPrint("Last Message: Read: 0x%08x Write: 0x%08x Start: 0x%08x End: 0x%08x Tail Addr: 0x%08p\n",
                     gPdx->LastUsRead, gPdx->LastUsWrite, gPdx->LastUsStart, gPdx->LastUsEnd,
                     gPdx->LastUsTailAddr);
            DbgPrint("Msg Dump: (%d bytes)\n", msgLength);
            for (j = 0; j < 128; ++j) {
                DbgPrint("%02x ", (CHAR)*msg++);
            }
            return;
        }
        switch (((PTsiiMsgHeader)msg)->opcode) {
        case DMA_RELEASE_OPCODE:
            TsiiProcessDmaReleaseMsg((PTsiiFrameMsg)msg);
            break;
        case STATS_OPCODE:
            ProcessHealthMsg((PTsiiKeyValueParams)msg);
            break;
        case TEST_OPCODE:
            TsiiProcessTestMsg((PTsiiMsgHeader)msg);
            break;
        default:
            if (((PTsiiMsgHeader)msg)->opcode == ROLLOVER_OPCODE) {
                DbgPrint("Last Message: Read: 0x%08x Write: 0x%08x Start: 0x%08x End: 0x%08x Tail Addr: 0x%08p\n",
                         gPdx->LastUsRead, gPdx->LastUsWrite, gPdx->LastUsStart, gPdx->LastUsEnd,
                         gPdx->LastUsTailAddr);
                DbgPrint("T%d P%d\n", msgLength, msgSize);
                TsiiProcessRolloverMsg();
            } else {
                DbgPrint("T2: Unknown message from cirrus.  opcode=%X\n", ((PTsiiMsgHeader)msg)->opcode);
            }
            break;
        }
        msgLength -= msgSize;
        msg += msgSize;
    }
    gPdx->dsMsgCount += msgCnt;
}

/*
 * 0x12660 TsiiEvtTimerFunc -- 10 ms poll of the board->PC queue (stands in for an ISR/DPC).
 */
VOID
TsiiEvtTimerFunc(
    _In_ WDFTIMER Timer
    )
{
    UNREFERENCED_PARAMETER(Timer);
    WdfSpinLockAcquire(gPdx->DpcLock);
    while (TsiiReadSharedMessages()) {
        TsiiProcessSharedMessages();
    }
    WdfSpinLockRelease(gPdx->DpcLock);
}

/*
 * 0x137B0 TsiiSendDriverInitMsg -- first message after boot: the local time as Unix seconds.
 */
VOID
TsiiSendDriverInitMsg(VOID)
{
    LARGE_INTEGER systemTime;
    TsiiDriverInitMsg msg;
    ULONG unixTime;
    LARGE_INTEGER localTime;

    KeQuerySystemTime(&systemTime);
    ExSystemTimeToLocalTime(&systemTime, &localTime);
    unixTime = (ULONG)((localTime.QuadPart - 116444736000000000LL) / 10000000);
    msg.header.command = 0;
    msg.header.opcode = TEST_OPCODE;
    msg.header.msgSize = sizeof(TsiiDriverInitMsg);
    msg.header.signature = MSG_SIGNATURE;
    msg.header.dmaPtr = 0;
    msg.header.dmaSize = 0;
    msg.currentTime = unixTime;
    WdfSpinLockAcquire(gPdx->MsgSendLock);
    TsiiSendSharedMessage(&msg);
    WdfSpinLockRelease(gPdx->MsgSendLock);
}
