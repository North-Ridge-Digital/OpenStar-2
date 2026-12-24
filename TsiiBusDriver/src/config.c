/*
 * config.c -- IOCTL_TSII_CFG_* (persistent key/value configuration) -- a stub in 6.12.
 *
 * Each CFG handler parks the request on configQueue, starts a one-shot thread that retrieves it
 * again and hands the KeyValueParams to an empty function, and then *also* completes the request
 * itself. The request is therefore completed while still on configQueue and a second time by
 * the thread (a double completion that KMDF verifier -- enabled by the INF -- reports). Faithful
 * to the binary; see docs/IOCTL.md.
 */
#include "tsii_bus.h"

/*
 * 0x1AE80 -- empty. The original's linker folded this with TsiiEvtFileClose (identical code);
 * the config thread calls it with the request's KeyValueParams.
 */
static VOID
TsiiConfigKeyValue(
    _In_ PKeyValueParams KeyValue
    )
{
    UNREFERENCED_PARAMETER(KeyValue);
}

/*
 * 0x1AE90 TsiiConfigThread. Operations 4 (board info) and 6 (health) are never requested in
 * this image -- leftovers of an earlier dispatcher; operation 3 prints "Remove Configuration".
 */
VOID
TsiiConfigThread(
    _In_ PVOID StartContext
    )
{
    size_t outLength;
    PVOID outBuffer;
    PVOID out;
    PVOID kv;
    size_t inLength;
    BOOLEAN haveRequest;
    PVOID inBuffer;
    WDFREQUEST request;
    ULONG information;
    NTSTATUS status;
    BOOLEAN infoResult;
    LONG healthLength;

    UNREFERENCED_PARAMETER(StartContext);
    haveRequest = FALSE;
    status = STATUS_SUCCESS;
    information = 0;
    /*
     * if/else-if chain with every exit written out in place, as laid out in the original.
     * A failed queue lookup returns without PsTerminateSystemThread.
     */
    if (gPdx->ConfigOperation == 4) {
        DbgPrint("Get Board Info\n");
        status = TsiiRetrieveRequest(gPdx->configQueue, IOCTL_TSII_GET_BOARD_INFO, &request);
        if (status < 0) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        haveRequest = TRUE;
        status = WdfRequestRetrieveOutputBuffer(request, 0, &outBuffer, &outLength);
        if (status < 0) {
            DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto Complete;
        }
        out = outBuffer;
        infoResult = TsiiReadBoardInfo((PCHAR)out);
        if (infoResult) {
            status = STATUS_SUCCESS;
        } else {
            DbgPrint("Error Reading Board Info: %d\n", 0);
            status = STATUS_UNSUCCESSFUL;
        }
    } else if (gPdx->ConfigOperation == CFG_ADD) {
        DbgPrint("Config Add\n");
        status = TsiiRetrieveRequest(gPdx->configQueue, IOCTL_TSII_CFG_ADD, &request);
        if (status < 0) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        haveRequest = TRUE;
        status = WdfRequestRetrieveInputBuffer(request, sizeof(KeyValueParams), &inBuffer, &inLength);
        if (status < 0) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto Complete;
        }
        kv = inBuffer;
        TsiiConfigKeyValue((PKeyValueParams)kv);
        status = STATUS_SUCCESS;
    } else if (gPdx->ConfigOperation == CFG_REMOVE) {
        DbgPrint("Remove Configuration\n");
        status = TsiiRetrieveRequest(gPdx->configQueue, IOCTL_TSII_CFG_REMOVE, &request);
        if (status < 0) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        haveRequest = TRUE;
        status = WdfRequestRetrieveInputBuffer(request, sizeof(KeyValueParams), &inBuffer, &inLength);
        if (status < 0) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto Complete;
        }
        kv = inBuffer;
        TsiiConfigKeyValue((PKeyValueParams)kv);
        status = STATUS_SUCCESS;
    } else if (gPdx->ConfigOperation == CFG_UPDATE) {
        DbgPrint("Update Configuration\n");
        status = TsiiRetrieveRequest(gPdx->configQueue, IOCTL_TSII_CFG_UPDATE, &request);
        if (status < 0) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        haveRequest = TRUE;
        status = WdfRequestRetrieveInputBuffer(request, sizeof(KeyValueParams), &inBuffer, &inLength);
        if (status < 0) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto Complete;
        }
        kv = inBuffer;
        TsiiConfigKeyValue((PKeyValueParams)kv);
        status = STATUS_SUCCESS;
    } else if (gPdx->ConfigOperation == CFG_INIT) {
        DbgPrint("Remove Configuration\n");
        status = TsiiRetrieveRequest(gPdx->configQueue, IOCTL_TSII_CFG_INIT, &request);
        if (status < 0) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        haveRequest = TRUE;
        status = WdfRequestRetrieveInputBuffer(request, sizeof(KeyValueParams), &inBuffer, &inLength);
        if (status < 0) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto Complete;
        }
        kv = inBuffer;
        TsiiConfigKeyValue((PKeyValueParams)kv);
        status = STATUS_SUCCESS;
    } else if (gPdx->ConfigOperation == 5) {
        DbgPrint("Completing Configuration\n");
        status = TsiiRetrieveRequest(gPdx->configQueue, IOCTL_TSII_CFG_DONE, &request);
        if (status < 0) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        haveRequest = TRUE;
        TsiiNop();
        status = STATUS_SUCCESS;
    } else if (gPdx->ConfigOperation == 6) {
        status = TsiiRetrieveRequest(gPdx->configQueue, IOCTL_TSII_GET_HEALTH, &request);
        if (status < 0) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        haveRequest = TRUE;
        status = WdfRequestRetrieveOutputBuffer(request, TSII_HEALTH_OUTPUT_SIZE, &outBuffer, &outLength);
        if (status < 0) {
            DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto Complete;
        }
        out = outBuffer;
        WdfSpinLockAcquire(gPdx->HealthLock);
        HealthClose();
        StringBufferTerminate(&gPdx->HealthBuffer);
        healthLength = StringBufferLength(&gPdx->HealthBuffer);
        StringBufferCopyOut(&gPdx->HealthBuffer, out, healthLength);
        outLength = healthLength;
        information = healthLength;
        HealthReset(FALSE);
        WdfSpinLockRelease(gPdx->HealthLock);
        status = STATUS_SUCCESS;
    }

Complete:
    if (haveRequest) {
        WdfRequestCompleteWithInformation(request, status, information);
    }
    PsTerminateSystemThread(STATUS_SUCCESS);
}

/*
 * 0x1AD00 TsiiSpawnConfigJob -- always returns STATUS_SUCCESS.
 */
NTSTATUS
TsiiSpawnConfigJob(
    _In_ ULONG Operation
    )
{
    OBJECT_ATTRIBUTES objectAttributes;
    NTSTATUS status;

    status = STATUS_SUCCESS;
    InitializeObjectAttributes(&objectAttributes, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);
    gPdx->ConfigOperation = Operation;
    status = PsCreateSystemThread(&gPdx->ConfigThread, THREAD_ALL_ACCESS, &objectAttributes, NULL, NULL,
                                  TsiiConfigThread, NULL);
    if (status != STATUS_SUCCESS) {
        DbgPrint("Unable to create Config Thread\n");
    }
    return STATUS_SUCCESS;
}

/*
 * 0x14A90 / 0x14B60 / 0x14C30 / 0x14D00 / 0x14DD0 -- the five CFG handlers are identical except
 * for the operation; written out separately as in the original.
 */
#define TSII_CFG_HANDLER(_name, _operation)                                                     \
VOID                                                                                            \
_name(                                                                                          \
    _In_ WDFREQUEST Request                                                                     \
    )                                                                                           \
{                                                                                               \
    NTSTATUS status;                                                                            \
                                                                                                \
    if (!gPdx->BoardOpen) {                                                                     \
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");                 \
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);                     \
        return;                                                                                 \
    }                                                                                           \
    status = WdfRequestForwardToIoQueue(Request, gPdx->configQueue);                            \
    if (status < 0) {                                                                           \
        DbgPrint("Unable to enqueue request onto configQueue\n");                               \
        WdfRequestCompleteWithInformation(Request, status, 0);                                  \
        return;                                                                                 \
    }                                                                                           \
    status = TsiiSpawnConfigJob(_operation);                                                    \
    if (status < 0) {                                                                           \
        DbgPrint("SPAWN CONFIG JOB FAILED\n");                                                  \
        WdfRequestCompleteWithInformation(Request, status, 0);                                  \
    } else {                                                                                    \
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);                          \
    }                                                                                           \
}

TSII_CFG_HANDLER(BoardConfigAdd, CFG_ADD)           /* 0x14A90 */
TSII_CFG_HANDLER(BoardConfigRemove, CFG_REMOVE)     /* 0x14B60 */
TSII_CFG_HANDLER(BoardConfigUpdate, CFG_UPDATE)     /* 0x14C30 */
TSII_CFG_HANDLER(BoardConfigInit, CFG_INIT)         /* 0x14D00 */
TSII_CFG_HANDLER(BoardConfigDone, 5)                /* 0x14DD0 */

/*
 * 0x14EA0 IOCTL_TSII_LISTEN_FOR_HEALTH_EVENTS -- parks the request on healthPendingQueue.
 * Nothing in 6.12 ever completes it (only cancellation, TsiiEvtIoCanceledOnQueue).
 */
VOID
BoardListenForHealthEvents(
    _In_ WDFREQUEST Request
    )
{
    if (!gPdx->BoardOpen) {
        DbgPrint("Decoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    if (WdfRequestForwardToIoQueue(Request, gPdx->healthPendingQueue) < 0) {
        DbgPrint("Unable to enqueue request onto healthPendingQueue\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
    }
}
