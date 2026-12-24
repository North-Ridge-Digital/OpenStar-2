/*
 * ioctl.c -- EvtIoDeviceControl of the default (parallel) queue and the cancel callback of the
 * manual queues. The handlers live with their sub-device (board.c, blender.c, switcher.c,
 * health.c); the test/diagnostic codes are handled inline here, as in the original.
 *
 * Faithful quirks (see docs/IOCTL.md):
 *  - Unknown codes, IOCTL_TSII_BOARD_UPDATE_TIME and IOCTL_TSII_DECODER_PUT_MPEG_PACKET are not
 *    handled at all: the request is never completed (it stays pending until the handle closes).
 *  - Every handler is reached regardless of which sub-device (Board/Blender/...) the handle
 *    was opened on; only the handlers themselves check BoardOpen/BlenderOpen/permissions.
 */
#include "tsii_bus.h"

/*
 * 0x12BF0 TsiiEvtIoDeviceControl
 */
VOID
TsiiEvtIoDeviceControl(
    _In_ WDFQUEUE Queue,
    _In_ WDFREQUEST Request,
    _In_ size_t OutputBufferLength,
    _In_ size_t InputBufferLength,
    _In_ ULONG IoControlCode
    )
{
    TsiiMsgHeader testMsg;
    PTSII_DIAG_PARAMS diag;
    size_t length;
    LONG p2;
    LONG fc;
    LONG p1;
    NTSTATUS status;
    PVOID buffer;
    PHYSICAL_ADDRESS physicalAddress;
    PUCHAR mapped;
    ULONG mappedSize;
    ULONG registerOffset;
    USHORT registerValue;
    TsiiKeyValueParams kvp;
    ULONG pattern[8];
    int i;
    PVOID bar2Scratch;
    ULONG sum;
    volatile ULONG *dsAdmin;
    ULONG dsStart;

    UNREFERENCED_PARAMETER(Queue);
    UNREFERENCED_PARAMETER(OutputBufferLength);
    UNREFERENCED_PARAMETER(InputBufferLength);

    switch (IoControlCode) {
    /* case bodies in the order the original lays them out (source order under /Od) */
    case IOCTL_TSII_FLASH_READ_FIRMWARE:        BoardFlashRead(Request); break;
    case IOCTL_TSII_FLASH_WRITE_FIRMWARE:       BoardFlashWrite(Request); break;
    case IOCTL_TSII_FLASH_ERASE_FIRMWARE:       BoardFlashErase(Request); break;
    case IOCTL_TSII_GET_BOARD_INFO:             BoardGetBoardInfo(Request); break;
    case IOCTL_TSII_BOARD_SIGNAL_AT_TIMECODE:   BoardSignalAtTimeCode(Request); break;
    case IOCTL_TSII_BOARD_SIGNAL_IN_FRAMES:     BoardSignalInFrames(Request); break;
    case IOCTL_TSII_BOARD_CANCEL_TIMECODE:      BoardCancelTimeCode(Request); break;
    case IOCTL_TSII_BOARD_QUERY_TIMECODE:       BoardQueryTimeCode(Request); break;
    case IOCTL_TSII_BOARD_QUERY_PERFORMANCE:    BoardQueryPerformance(Request); break;
    case IOCTL_TSII_CFG_ADD:                    BoardConfigAdd(Request); break;
    case IOCTL_TSII_CFG_REMOVE:                 BoardConfigRemove(Request); break;
    case IOCTL_TSII_CFG_UPDATE:                 BoardConfigUpdate(Request); break;
    case IOCTL_TSII_CFG_INIT:                   BoardConfigInit(Request); break;
    case IOCTL_TSII_CFG_DONE:                   BoardConfigDone(Request); break;
    case IOCTL_TSII_GET_HEALTH:                 TsiiGetHealth(Request); break;
    case IOCTL_TSII_LISTEN_FOR_HEALTH_EVENTS:   BoardListenForHealthEvents(Request); break;
    case IOCTL_TSII_BLENDER_START:              BlenderStart(Request); break;
    case IOCTL_TSII_BLENDER_GET:                BlenderGet(Request); break;
    case IOCTL_TSII_BLENDER_PUT:                BlenderPut(Request); break;
    case IOCTL_TSII_SWITCHER_SWITCH_SOURCE:     SwitcherSwitchSource(Request); break;
    case IOCTL_TSII_SWITCHER_FORCE_SWITCH_SOURCE: SwitcherForceSwitchSource(Request); break;
    case IOCTL_TSII_BOARD_PCR_UPDATE:           BoardPcrUpdate(Request); break;

    case IOCTL_TSII_GET_TEST:
        DbgPrint("IOCTL_TSII_GET_TEST\n");
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        break;
    case IOCTL_TSII_PUT_TEST:
        DbgPrint("IOCTL_TSII_PUT_TEST\n");
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        break;
    case IOCTL_TSII_IRQ_TEST:
        DbgPrint("IRQ TEST\n");
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        break;
    case IOCTL_TSII_MESSAGING_TEST:
        DbgPrint("MESSAGING TEST\n");
        testMsg.command = 0;
        testMsg.opcode = TEST_OPCODE;
        testMsg.msgSize = sizeof(TsiiMsgHeader);
        testMsg.signature = MSG_SIGNATURE;
        testMsg.dmaPtr = gPdx->CommonBufferLa.QuadPart;
        testMsg.dmaSize = TSII_FRAME_SIZE;
        WdfSpinLockAcquire(gPdx->MsgSendLock);
        if (TsiiSendSharedMessage(&testMsg)) {
            DbgPrint("Successfully sent TEST Shared Message Cmd\n");
        } else {
            DbgPrint("Failed to send Test Shared Message Cmd\n");
        }
        WdfSpinLockRelease(gPdx->MsgSendLock);
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        break;

    case IOCTL_TSII_DIAG:
        if (!gPdx->BoardOpen) {
            DbgPrint("Board isn't opened, or you have insufficient permissions\n");
            WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
            break;
        }
        status = WdfRequestRetrieveInputBuffer(Request, sizeof(TSII_DIAG_PARAMS), &buffer, &length);
        if (status < 0) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
            break;
        }
        diag = (PTSII_DIAG_PARAMS)buffer;
        fc = diag->fc;
        p1 = diag->p1;
        p2 = diag->p2;
        DbgPrint("fc=%d, p1=%d, p2=%d\n", fc, p1, p2);
        switch (fc) {
        case 1:
            break;
        case 2:     /* poll the board->PC queue once */
            WdfSpinLockAcquire(gPdx->DpcLock);
            if (TsiiReadSharedMessages()) {
                TsiiProcessSharedMessages();
            }
            WdfSpinLockRelease(gPdx->DpcLock);
            break;
        case 3:
            DbgPrint("TS_II_BUS: TsiiIrqEnable\n");
            break;
        case 4:
            DbgPrint("TS_II_BUS: TsiiIrqDisable() complete\n");
            break;
        case 7:     /* writes 0x4990 to physical 0xFEF0000C; the mapping is never released */
            registerOffset = 12;
            mappedSize = 0x1000;
            registerValue = 0x4990;
            physicalAddress.QuadPart = 0xFEF00000;
            mapped = (PUCHAR)MmMapIoSpace(physicalAddress, 0x1000, MmNonCached);
            if (mapped != NULL) {
                *(volatile ULONG *)(mapped + registerOffset) = registerValue;
            }
            UNREFERENCED_PARAMETER(mappedSize);
            break;
        case 8:
            DbgPrint("dbg_emptyRFQCnt=%d\n", gPdx->dbg_emptyRFQCnt);
            DbgPrint("dbg_emptyFFQCnt=%d\n", gPdx->dbg_emptyFFQCnt);
            DbgPrint("dbg_kFrameNullCnt=%d\n", gPdx->dbg_kFrameNullCnt);
            DbgPrint("dbg_uFrameNullCnt=%d\n", gPdx->dbg_uFrameNullCnt);
            DbgPrint("dbg_failedSendMessageCnt=%d\n", gPdx->dbg_failedSendMessageCnt);
            DbgPrint("dbg_renderedSemReinitCnt=%d\n", gPdx->dbg_renderedSemReinitCnt);
            DbgPrint("dbg_blenderCloseCnt=%d\n", gPdx->dbg_blenderCloseCnt);
            DbgPrint("dbg_unexpectedIndexCnt=%d\n", gPdx->dbg_unexpectedIndexCnt);
            DbgPrint("dbg_errReadSharedRegisterCnt=%d\n", gPdx->dbg_errReadSharedRegisterCnt);
            DbgPrint("dbg_PCtoBoardSMQFullCnt=%d\n", gPdx->dbg_PCtoBoardSMQFullCnt);
            DbgPrint("dbg_PCtoBoardSMQUnexpectedWrap=%d\n", gPdx->dbg_PCtoBoardSMQUnexpectedWrap);
            break;
        case 9:     /* inject a STATS key/value pair (header left uninitialised, as original) */
            kvp.kLen = 3;
            memcpy(kvp.key, "key", 4);
            kvp.vLen = 5;
            memcpy(kvp.value, "value", 6);
            ProcessHealthMsg(&kvp);
            break;
        case 99:
            __debugbreak();
            /* falls through, as in the original */
        case 100:   /* PCIe access timing loop: p1 = operation bits, p2 = iterations */
            dsAdmin = (volatile ULONG *)gPdx->tsiiDownstreamQAdmin;
            sum = 0;
            bar2Scratch = gPdx->Bar2VirtAddr + 0x20100;
            pattern[0] = 1;
            pattern[1] = 2;
            pattern[2] = 3;
            pattern[3] = 4;
            pattern[4] = 5;
            pattern[5] = 6;
            pattern[6] = 7;
            pattern[7] = 8;
            if (dsAdmin != NULL) {
                dsStart = dsAdmin[0];
                for (i = 0; i < p2; ++i) {
                    if (p1 & 1) {
                        sum += dsAdmin[3];                  /* next_rd */
                    }
                    if (p1 & 2) {
                        dsAdmin[0] = dsStart;               /* start */
                    }
                    if (p1 & 4) {
                        sum += *(volatile ULONG *)(gPdx->Bar1VirtAddr + TSII_PCR_TIMER_OFFSET);
                    }
                    if (p1 & 8) {
                        memcpy(bar2Scratch, pattern, sizeof(pattern));
                    }
                    if (p1 & 0x10) {
                        memcpy(pattern, bar2Scratch, sizeof(pattern));
                    }
                }
            }
            UNREFERENCED_PARAMETER(sum);
            break;
        default:
            DbgPrint("Ints total=%d, ignored=%d, dpcNotQueued=%d, dsMsgCount=%d\n",
                     gPdx->IntsTotal, gPdx->IntsIgnored, gPdx->DpcNotQueued, gPdx->dsMsgCount);
            break;
        }
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        break;

    /*
     * Listed but not handled: the request is never completed and stays pending, as is any
     * unknown code (the original has no default label: these two cases have their own jump
     * table entries, unknown codes go straight past the switch).
     */
    case IOCTL_TSII_BOARD_UPDATE_TIME:
        break;
    case IOCTL_TSII_DECODER_PUT_MPEG_PACKET:
        break;
    }
}

/*
 * 0x12B50 TsiiEvtIoCanceledOnQueue -- for pendingQueue, signalPendingQueue and
 * healthPendingQueue (flashQueue is named in the trace but has no cancel callback).
 */
VOID
TsiiEvtIoCanceledOnQueue(
    _In_ WDFQUEUE Queue,
    _In_ WDFREQUEST Request
    )
{
    DbgPrint("TsiiCanceledOnQueue()\n");
    if (Queue == gPdx->signalPendingQueue) {
        DbgPrint("SignalPendingQueue cancelled request\n");
    } else if (Queue == gPdx->pendingQueue) {
        DbgPrint("PendingQueue cancelled request\n");
    } else if (Queue == gPdx->flashQueue) {
        DbgPrint("FlashQueue cancelled request\n");
    }
    WdfRequestCompleteWithInformation(Request, STATUS_CANCELLED, 0);
}
