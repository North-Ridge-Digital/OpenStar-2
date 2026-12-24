/*
 * board.c -- \\.\TS_II_BUS\Board: open/close, permissions, flash request handlers, timing and
 * time-code IOCTLs, PCR update.
 *
 * Time codes are TSII_VITC values handled as a ULONG (byte 0 hour .. byte 3 frame). Two clocks
 * exist: VideoVitc (+264, "video time"; never advanced by this image, so it stays 00:00:00:00)
 * and BlenderVitc (+1296, "render time", advanced by every BLENDER_GET).
 */
#include "tsii_bus.h"

/* 0x17A30 BoardOpen */
NTSTATUS
BoardOpen(VOID)
{
    if (!gPdx->BoardOpen) {
        if (WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->SignalingLock) < 0) {
            DbgPrint("Unable to create signaling spin lock\n");
        }
        gPdx->BoardOpen = TRUE;
    }
    ++gPdx->BoardOpenCount;
    DbgPrint("Board opened\n");
    return STATUS_SUCCESS;
}

/* 0x17AC0 BoardClose */
VOID
BoardClose(VOID)
{
    if (--gPdx->BoardOpenCount == 0) {
        gPdx->BoardOpen = FALSE;
    }
}

/* 0x18C00 AddBoardPermissions */
NTSTATUS
AddBoardPermissions(
    _In_ WDFREQUEST Request,
    _In_ WDFFILEOBJECT FileObject
    )
{
    BOOLEAN control;
    PWDFFILEOBJECT_CONTEXT context;

    control = (IoGetCurrentIrpStackLocation(WdfRequestWdmGetIrp(Request))
                   ->Parameters.Create.SecurityContext->DesiredAccess & FILE_WRITE_DATA) != 0;
    context = TsiiGetFileContext(FileObject);
    if (control) {
        DbgPrint("Board Control Access requested\n");
        if (gPdx->BoardControl) {
            DbgPrint("Board already granted Control access\n");
            return STATUS_UNSUCCESSFUL;
        }
        gPdx->BoardControl = TRUE;
        context->Subdevice = TsiiSubdeviceBoard;
        context->Permission = TsiiPermissionControl;
        ++gPdx->BoardHandles;
        DbgPrint("Board Control Access granted\n");
    } else {
        DbgPrint("Board Status Access granted\n");
        context->Subdevice = TsiiSubdeviceBoard;
        context->Permission = TsiiPermissionStatus;
        ++gPdx->BoardHandles;
    }
    return STATUS_SUCCESS;
}

/* 0x18D40 RemoveBoardPermissions */
VOID
RemoveBoardPermissions(
    _In_ WDFFILEOBJECT FileObject
    )
{
    PWDFFILEOBJECT_CONTEXT context;

    context = TsiiGetFileContext(FileObject);
    if (context->Subdevice != TsiiSubdeviceBoard) {
        DbgPrint("RemoveBoardPermissions() invoked on wrong object!\n");
        return;
    }
    if (context->Permission == TsiiPermissionControl) {
        DbgPrint("Removing Board Control Access\n");
        gPdx->BoardControl = FALSE;
    } else {
        DbgPrint("Removing Board Status Access\n");
    }
    --gPdx->BoardHandles;
}

/*
 * 0x1ABA0 TsiiCheckPermission -- the handle the request came on must hold Permission. Only the
 * permission is compared, not the sub-device: a control handle on any sub-device passes.
 */
NTSTATUS
TsiiCheckPermission(
    _In_ WDFREQUEST Request,
    _In_ ULONG Permission
    )
{
    WDFFILEOBJECT fileObject;

    fileObject = WdfRequestGetFileObject(Request);
    if (TsiiGetFileContext(fileObject)->Permission == Permission) {
        return STATUS_SUCCESS;
    }
    DbgPrint("Operation not permitted\n");
    return STATUS_UNSUCCESSFUL;
}

/* ------------------------------------------------------------------------------------------
 * Flash requests (performed by TsiiFlashThread, flash.c)
 * ---------------------------------------------------------------------------------------- */

/* 0x17B10 IOCTL_TSII_FLASH_READ_FIRMWARE */
VOID
BoardFlashRead(
    _In_ WDFREQUEST Request
    )
{
    NTSTATUS status;

    if (!gPdx->BoardOpen) {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    if (TsiiCheckPermission(Request, TsiiPermissionControl) < 0) {
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    if (WdfRequestForwardToIoQueue(Request, gPdx->flashQueue) < 0) {
        DbgPrint("Unable to enqueue request onto flashQueue\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = TsiiSpawnFlashJob(READ_FLASH);
    if (status < 0) {
        DbgPrint("FLASH READ FAILED\n");
        WdfRequestCompleteWithInformation(Request, status, 0);
    }
}

/* 0x17C00 IOCTL_TSII_FLASH_WRITE_FIRMWARE */
VOID
BoardFlashWrite(
    _In_ WDFREQUEST Request
    )
{
    NTSTATUS status;

    DbgPrint("WriteFirmware()\n");
    if (!gPdx->BoardOpen) {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    DbgPrint("1 ");
    if (TsiiCheckPermission(Request, TsiiPermissionControl) < 0) {
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    DbgPrint("2 ");
    if (WdfRequestForwardToIoQueue(Request, gPdx->flashQueue) < 0) {
        DbgPrint("Unable to enqueue request onto flashQueue\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    DbgPrint("3 ");
    status = TsiiSpawnFlashJob(WRITE_FLASH);
    if (status >= 0) {
        DbgPrint("4 ");
    } else {
        DbgPrint("FLASH WRITE FAILED\n");
        WdfRequestCompleteWithInformation(Request, status, 0);
    }
}

/* 0x17D30 IOCTL_TSII_FLASH_ERASE_FIRMWARE */
VOID
BoardFlashErase(
    _In_ WDFREQUEST Request
    )
{
    if (!gPdx->BoardOpen) {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    if (TsiiCheckPermission(Request, TsiiPermissionControl) < 0) {
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    if (WdfRequestForwardToIoQueue(Request, gPdx->flashQueue) < 0) {
        DbgPrint("Unable to enqueue request onto flashQueue\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    if (TsiiSpawnFlashJob(ERASE_FLASH) < 0) {
        DbgPrint("FLASH ERASE FAILED\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
    }
}

/* 0x18DD0 IOCTL_TSII_GET_BOARD_INFO -- no permission check */
VOID
BoardGetBoardInfo(
    _In_ WDFREQUEST Request
    )
{
    NTSTATUS status;

    if (!gPdx->BoardOpen) {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = WdfRequestForwardToIoQueue(Request, gPdx->flashQueue);
    if (status < 0) {
        DbgPrint("Unable to enqueue request onto flashQueue\n");
        WdfRequestCompleteWithInformation(Request, status, 0);
        return;
    }
    status = TsiiSpawnFlashJob(3);
    if (status < 0) {
        DbgPrint("BOARD INFO FAILED\n");
        WdfRequestCompleteWithInformation(Request, status, 0);
    }
}

/* ------------------------------------------------------------------------------------------
 * Status
 * ---------------------------------------------------------------------------------------- */

/*
 * 0x17E20 IOCTL_TSII_BOARD_QUERY_PERFORMANCE -- QueryPerformanceParams (0x1C bytes);
 * Information 0. I2JPipeline's TwcCirrusMon polls this for boardBooted/blenderInited/rebootNeeded.
 */
VOID
BoardQueryPerformance(
    _In_ WDFREQUEST Request
    )
{
    size_t length;
    PQueryPerformanceParams params;
    NTSTATUS status;
    PVOID buffer;

    status = STATUS_SUCCESS;
    if (!gPdx->BoardOpen) {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = WdfRequestRetrieveOutputBuffer(Request, sizeof(QueryPerformanceParams), &buffer, &length);
    if (status < 0) {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    params = (PQueryPerformanceParams)buffer;
    params->roundTripRenderTime = gPdx->RoundTripRenderTime;
    params->idleTime = gPdx->IdleTime;
    params->timerTickResolution = gPdx->TimeIncrement;
    params->renderedFrameCount = (UCHAR)FrameQueueCount(&gPdx->ulRFQ);
    params->freeFrameCount = (UCHAR)FrameQueueCount(&gPdx->ulFFQ);
    *(ULONG UNALIGNED *)&params->renderTime = gPdx->BlenderVitc;
    *(ULONG UNALIGNED *)&params->videoTime = gPdx->VideoVitc;
    params->boardBooted = gPdx->BoardBooted;
    params->blenderInited = gPdx->BlenderInited;
    params->rebootNeeded = gPdx->RebootNeeded;
    WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
}

/* 0x17FC0 IOCTL_TSII_BOARD_QUERY_TIMECODE -- TimeCodeQueryParams(32) {vizTime, currentTime} */
VOID
BoardQueryTimeCode(
    _In_ WDFREQUEST Request
    )
{
    size_t length;
    BOOLEAN isFrom32BitProcess;
    PULONG out;
    NTSTATUS status;
    PVOID buffer;
    size_t minimumSize;

    status = STATUS_SUCCESS;
    isFrom32BitProcess = WdfRequestIsFrom32BitProcess(Request);
    if (!gPdx->BoardOpen) {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    minimumSize = isFrom32BitProcess ? sizeof(TimeCodeQueryParams32) : sizeof(TimeCodeQueryParams);
    status = WdfRequestRetrieveOutputBuffer(Request, minimumSize, &buffer, &length);
    if (status < 0) {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    out = (PULONG)buffer;
    if (isFrom32BitProcess) {
        *(PULONG)&((TimeCodeQueryParams32 *)out)->vizTime = gPdx->BlenderVitc;
        *(PULONG)&((TimeCodeQueryParams32 *)out)->currentTime = gPdx->VideoVitc;
    } else {
        *(PULONG)&((PTimeCodeQueryParams)out)->vizTime = gPdx->BlenderVitc;
        *(PULONG)&((PTimeCodeQueryParams)out)->currentTime = gPdx->VideoVitc;
    }
    WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
}

/* ------------------------------------------------------------------------------------------
 * Time-code signalling
 * ---------------------------------------------------------------------------------------- */

/*
 * 0x18E90 TsiiCompareVitc -- compares two VITCs as raw ULONGs (so effectively by the *frame*
 * byte first, then second, minute, hour -- not chronologically; original):
 *   0 equal; 1 Vitc "after" Reference; -1 "before"; -2 outside the window.
 * 0x1000000 / 0x17000000 are "one frame unit" / "23 frame units" in the top byte.
 */
LONG
TsiiCompareVitc(
    _In_ ULONG Vitc,
    _In_ ULONG Reference
    )
{
    if (Vitc == Reference) {
        return 0;
    }
    if (Vitc > Reference && Vitc < Reference + 0x1000000) {
        return 1;
    }
    if (Vitc < Reference && Vitc + 0x17000000 < Reference) {
        return 1;
    }
    if (Vitc < Reference && Vitc + 0x1000000 > Reference) {
        return -1;
    }
    if (Vitc > Reference && Vitc > Reference + 0x17000000) {
        return -1;
    }
    return -2;
}

/* 0x18100 IOCTL_TSII_BOARD_CANCEL_TIMECODE -- cancels the SIGNAL_AT_TIMECODE with eventHandle */
VOID
BoardCancelTimeCode(
    _In_ WDFREQUEST Request
    )
{
    size_t length;
    BOOLEAN isFrom32BitProcess;
    PULONG params;
    WDFREQUEST pending;
    NTSTATUS status;
    PVOID buffer;
    size_t minimumSize;
    LONG eventHandle;

    status = STATUS_SUCCESS;
    isFrom32BitProcess = WdfRequestIsFrom32BitProcess(Request);
    DbgPrint("CancelTimeCode() ");
    if (!gPdx->BoardOpen) {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    minimumSize = isFrom32BitProcess ? sizeof(TimeCodeSignalParams32) : sizeof(TimeCodeSignalParams);
    status = WdfRequestRetrieveInputBuffer(Request, minimumSize, &buffer, &length);
    if (status < 0) {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    params = (PULONG)buffer;
    if (isFrom32BitProcess) {
        DbgPrint("event handle: 0x%08x\n", params[1]);
    } else {
        DbgPrint("event handle: 0x%016llx\n", ((PTimeCodeSignalParams)params)->eventHandle);
    }
    if (isFrom32BitProcess) {
        eventHandle = (LONG)params[1];
    } else {
        eventHandle = (LONG)params[2];
    }
    status = TsiiRetrieveEventRequest(gPdx->signalPendingQueue, IOCTL_TSII_BOARD_SIGNAL_AT_TIMECODE,
                                      &pending, eventHandle);
    if (status < 0) {
        DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    DbgPrint("CancelTimeCode() success\n");
    WdfRequestCompleteWithInformation(pending, STATUS_CANCELLED, 0);
    WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
}

/*
 * 0x182C0 IOCTL_TSII_BOARD_SIGNAL_AT_TIMECODE -- completes at once if the time is now/past,
 * fails if it is outside the window, otherwise parks the request (with a SIGNAL_CONTEXT) on
 * signalPendingQueue. User mode waits for the IOCTL to complete; the event handle only
 * identifies the request for CANCEL_TIMECODE (the driver never signals the event itself).
 * A timeSource other than 0/1 leaves the comparison result uninitialised (original).
 */
VOID
BoardSignalAtTimeCode(
    _In_ WDFREQUEST Request
    )
{
    WDF_OBJECT_ATTRIBUTES attributes;
    size_t length;
    ULONG signalTime;
    BOOLEAN isFrom32BitProcess;
    PUCHAR params;
    UCHAR timeSource;
    PVOID context;
    NTSTATUS status;
    LONG compare;
    PVOID buffer;
    size_t minimumSize;
    PULONG signalTimePtr;
    PUCHAR t;
    PUCHAR v;

    isFrom32BitProcess = WdfRequestIsFrom32BitProcess(Request);
    if (!gPdx->BoardOpen) {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    minimumSize = isFrom32BitProcess ? sizeof(TimeCodeSignalParams32) : sizeof(TimeCodeSignalParams);
    status = WdfRequestRetrieveInputBuffer(Request, minimumSize, &buffer, &length);
    if (status < 0) {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    context = NULL;
    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    WDF_OBJECT_ATTRIBUTES_SET_CONTEXT_TYPE(&attributes, SIGNAL_CONTEXT);
    status = WdfObjectAllocateContext(Request, &attributes, &context);
    if (status < 0) {
        DbgPrint("Unable to set request context\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    params = (PUCHAR)buffer;
    if (isFrom32BitProcess) {
        signalTimePtr = (PULONG)(params + FIELD_OFFSET(TimeCodeSignalParams32, signalTime));
    } else {
        signalTimePtr = (PULONG)(params + FIELD_OFFSET(TimeCodeSignalParams, signalTime));
    }
    signalTime = *signalTimePtr;
    if (isFrom32BitProcess) {
        timeSource = params[FIELD_OFFSET(TimeCodeSignalParams32, timeSource)];
    } else {
        timeSource = params[FIELD_OFFSET(TimeCodeSignalParams, timeSource)];
    }
    t = (PUCHAR)&signalTime;
    DbgPrint("SignalAtTimeCode(): %d:%d:%d:%d\n", t[0], t[1], t[2], t[3]);
    if (isFrom32BitProcess) {
        DbgPrint("event handle: 0x%08x\n", ((PULONG)params)[1]);
    } else {
        DbgPrint("event handle: 0x%016llx\n", ((PTimeCodeSignalParams)params)->eventHandle);
    }
#pragma warning(suppress: 4701)     /* compare is uninitialised for timeSource > 1 (original) */
    if (timeSource == VIDEO_TIME_SOURCE) {
        compare = TsiiCompareVitc(signalTime, gPdx->VideoVitc);
    } else if (timeSource == RENDER_TIME_SOURCE) {
        compare = TsiiCompareVitc(signalTime, gPdx->BlenderVitc);
    }
#pragma warning(suppress: 4701)
    if (compare == -1 || compare == 0) {
        v = (PUCHAR)&gPdx->VideoVitc;
        DbgPrint("video vitc time now, or already passed.  completing request to signal event\n");
        DbgPrint("signal vitc: %d:%d:%d:%d video vitc: %d:%d:%d:%d\n", t[0], t[1], t[2], t[3],
                 v[0], v[1], v[2], v[3]);
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        return;
    }
    if (compare == -2) {
        DbgPrint("signal vitc: %d:%d:%d:%d outside 1 hour limit\n", t[0], t[1], t[2], t[3]);
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    ((PSIGNAL_CONTEXT)context)->SignalTime = signalTime;
    ((PSIGNAL_CONTEXT)context)->EventHandle =
        (LONG)(isFrom32BitProcess ? ((PULONG)params)[1] : ((PULONG)params)[2]);
    ((PSIGNAL_CONTEXT)context)->TimeSource = timeSource;
    status = WdfRequestForwardToIoQueue(Request, gPdx->signalPendingQueue);
    if (status < 0) {
        DbgPrint("Unable to enqueue request onto PendingQueue\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
    }
}

/*
 * 0x18770 IOCTL_TSII_BOARD_SIGNAL_IN_FRAMES -- like SIGNAL_AT_TIMECODE with the target time
 * VideoVitc + frames (frames truncated to a byte), always parked.
 */
VOID
BoardSignalInFrames(
    _In_ WDFREQUEST Request
    )
{
    WDF_OBJECT_ATTRIBUTES attributes;
    size_t length;
    BOOLEAN isFrom32BitProcess;
    PULONG params;
    ULONG frames;
    UCHAR timeSource;
    ULONG signalTime;
    PVOID context;
    NTSTATUS status;
    PVOID buffer;
    size_t minimumSize;
    PUCHAR t;

    isFrom32BitProcess = WdfRequestIsFrom32BitProcess(Request);
    if (!gPdx->BoardOpen) {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    minimumSize = isFrom32BitProcess ? sizeof(FrameSignalParams32) : sizeof(FrameSignalParams);
    status = WdfRequestRetrieveInputBuffer(Request, minimumSize, &buffer, &length);
    if (status < 0) {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    context = NULL;
    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    WDF_OBJECT_ATTRIBUTES_SET_CONTEXT_TYPE(&attributes, SIGNAL_CONTEXT);
    status = WdfObjectAllocateContext(Request, &attributes, &context);
    if (status < 0) {
        DbgPrint("Unable to set request context\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    params = (PULONG)buffer;
    frames = isFrom32BitProcess ? params[2] : params[4];
    timeSource = isFrom32BitProcess ? ((PUCHAR)params)[12] : ((PUCHAR)params)[20];
    signalTime = TsiiVitcAddFrames(gPdx->VideoVitc, (UCHAR)frames);
    t = (PUCHAR)&signalTime;
    DbgPrint("SignalInFrames(%d) %d:%d:%d:%d\n", frames, t[0], t[1], t[2], t[3]);
    ((PSIGNAL_CONTEXT)context)->SignalTime = signalTime;
    ((PSIGNAL_CONTEXT)context)->EventHandle = (LONG)(isFrom32BitProcess ? params[1] : params[2]);
    ((PSIGNAL_CONTEXT)context)->TimeSource = timeSource;
    status = WdfRequestForwardToIoQueue(Request, gPdx->signalPendingQueue);
    if (status < 0) {
        DbgPrint("Unable to enqueue request onto PendingQueue\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
    }
}

/*
 * 0x18A70 BoardSignalPendingTimeCodes -- after every BLENDER_PUT: completes all parked
 * SIGNAL_AT_TIMECODE, then SIGNAL_IN_FRAMES requests of RENDER_TIME_SOURCE that are due at the
 * later of the two clocks. Video-source requests are never completed (VideoVitc never moves).
 */
VOID
BoardSignalPendingTimeCodes(VOID)
{
    ULONG now;
    WDFREQUEST request;
    BOOLEAN done;
    NTSTATUS status;
    LONG compare;
    PUCHAR t;

    done = FALSE;
    if (!gPdx->BoardOpen || !gPdx->BlenderOpen) {
        return;
    }
    compare = TsiiCompareVitc(gPdx->VideoVitc, gPdx->BlenderVitc);
    if ((ULONG)compare > 1) {
        now = gPdx->BlenderVitc;
    } else {
        now = gPdx->VideoVitc;
    }
    t = (PUCHAR)&now;
    while (!done) {
        status = TsiiRetrieveTimeCodeRequest(gPdx->signalPendingQueue, IOCTL_TSII_BOARD_SIGNAL_AT_TIMECODE,
                                             &request, now, RENDER_TIME_SOURCE);
        if (status < 0) {
            done = TRUE;
        } else {
            DbgPrint("RFire Signal! (atTimeCode) %d:%d:%d:%d\n", t[0], t[1], t[2], t[3]);
            WdfRequestCompleteWithInformation(request, status, 0);
        }
    }
    done = FALSE;
    while (!done) {
        status = TsiiRetrieveTimeCodeRequest(gPdx->signalPendingQueue, IOCTL_TSII_BOARD_SIGNAL_IN_FRAMES,
                                             &request, now, RENDER_TIME_SOURCE);
        if (status < 0) {
            done = TRUE;
        } else {
            DbgPrint("RFire Signal! (inFrames) %d:%d:%d:%d\n", t[0], t[1], t[2], t[3]);
            WdfRequestCompleteWithInformation(request, status, 0);
        }
    }
}

/* ------------------------------------------------------------------------------------------
 * PCR
 * ---------------------------------------------------------------------------------------- */

/*
 * 0x18F40 IOCTL_TSII_BOARD_PCR_UPDATE -- input UpdatePcrParams {UINT64 pcr} (27 MHz, from
 * I2JPipeline TwcPcr). Sends PCR_OPCODE with the board's free-running timer (BAR1+0x4203C, i.e.
 * DMTIMER at L4 0x4804203C -- INFERRED: DM814x TIMER3 TCRR) sampled now.
 */
VOID
BoardPcrUpdate(
    _In_ WDFREQUEST Request
    )
{
    size_t length;
    PVOID inBuffer;
    TsiiPcrMsg msg;
    NTSTATUS status;
    int failed;
    PVOID buffer;

    failed = 0;
    if (!gPdx->BoardOpen) {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = WdfRequestRetrieveInputBuffer(Request, sizeof(UpdatePcrParams), &buffer, &length);
    if (status < 0) {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    inBuffer = buffer;
    msg.header.command = 0;
    msg.header.opcode = PCR_OPCODE;
    msg.header.msgSize = sizeof(TsiiPcrMsg);
    msg.header.signature = MSG_SIGNATURE;
    msg.header.dmaPtr = 0;
    msg.header.dmaSize = 0;
    msg.timer_val = *(volatile ULONG *)(gPdx->Bar1VirtAddr + TSII_PCR_TIMER_OFFSET);
    msg.pcr = ((PUpdatePcrParams)buffer)->pcr;
    WdfSpinLockAcquire(gPdx->MsgSendLock);
    if (!TsiiSendSharedMessage(&msg)) {
        DbgPrint("Failed to send TsiiUpdatePcrMsg Cmd\n");
        failed = -1;
    }
    WdfSpinLockRelease(gPdx->MsgSendLock);
    if (failed) {
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
    } else {
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
    }
    UNREFERENCED_PARAMETER(inBuffer);
}
