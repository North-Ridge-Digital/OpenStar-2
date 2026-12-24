/*
 * tsii_board.cpp - the \Board sub-device, tsii_bus.sys 1.0.9 (The 3D Crew).
 *
 * Firmware (IOCTL_TSII_FLASH_*) and board info go through the flash thread; time code signals are
 * IOCTLs that stay pending on signalPendingQueue (with a SIGNAL_CONTEXT) until the video VITC
 * (time source 0, from BLENDER_VITC_CMD) or the rendered VITC (time source 1) reaches the target;
 * user mode waits on the overlapped IOCTL. Time codes compare as big-endian HH:MM:SS:FF dwords.
 */
#include "tsii_precomp.h"

/* 0x15D80 BoardOpen */
NTSTATUS BoardOpen(VOID)
{
    if (!gPdx->board.opened)
    {
        if (!NT_SUCCESS(WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->board.signalingSpinLock)))
            DbgPrint("Unable to create signaling spin lock\n");

        gPdx->board.opened = TRUE;
    }

    gPdx->board.openRefCount++;

    DbgPrint("Board opened\n");

    return STATUS_SUCCESS;
}

/* 0x15E10 BoardClose */
VOID BoardClose(VOID)
{
    gPdx->board.openRefCount--;

    if (gPdx->board.openRefCount == 0)
        gPdx->board.opened = FALSE;
}

/* 0x15E60 ReadFirmware - IOCTL_TSII_FLASH_READ_FIRMWARE */
VOID ReadFirmware(WDFREQUEST request)
{
    NTSTATUS status;

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    if (!NT_SUCCESS(CheckPermissions(request, Control)))
    {
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    if (!NT_SUCCESS(WdfRequestForwardToIoQueue(request, gPdx->flashQueue)))
    {
        DbgPrint("Unable to enqueue request onto flashQueue\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = SpawnFlashJob(READ);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("FLASH READ FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
    }
}

/* 0x15F40 WriteFirmware - IOCTL_TSII_FLASH_WRITE_FIRMWARE */
VOID WriteFirmware(WDFREQUEST request)
{
    NTSTATUS status;

    DbgPrint("WriteFirmware()\n");

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    DbgPrint("1 ");

    if (!NT_SUCCESS(CheckPermissions(request, Control)))
    {
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    DbgPrint("2 ");

    if (!NT_SUCCESS(WdfRequestForwardToIoQueue(request, gPdx->flashQueue)))
    {
        DbgPrint("Unable to enqueue request onto flashQueue\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    DbgPrint("3 ");

    status = SpawnFlashJob(WRITE);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("FLASH WRITE FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    DbgPrint("4 ");
}

/* 0x16060 EraseFirmware - IOCTL_TSII_FLASH_ERASE_FIRMWARE */
VOID EraseFirmware(WDFREQUEST request)
{
    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    if (!NT_SUCCESS(CheckPermissions(request, Control)))
    {
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    if (!NT_SUCCESS(WdfRequestForwardToIoQueue(request, gPdx->flashQueue)))
    {
        DbgPrint("Unable to enqueue request onto flashQueue\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    if (!NT_SUCCESS(SpawnFlashJob(ERASE)))
    {
        DbgPrint("FLASH ERASE FAILED\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }
}

/* 0x16140 QueryPerformance - IOCTL_TSII_BOARD_QUERY_PERFORMANCE */
VOID QueryPerformance(WDFREQUEST request)
{
    NTSTATUS status;
    PVOID buffer;
    size_t length;
    PQueryPerformanceParams qpp;

    status = STATUS_SUCCESS;

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestRetrieveOutputBuffer(request, sizeof(QueryPerformanceParams), &buffer, &length);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    qpp = (PQueryPerformanceParams)buffer;

    qpp->roundTripRenderTime = gPdx->renderTickTime;
    qpp->idleTime = gPdx->idleTickTime;
    qpp->timerTickResolution = gPdx->tickIncrement;
    qpp->renderedFrameCount = (UCHAR)gPdx->blender.ulRenderedFrameQueue.Count();
    qpp->freeFrameCount = (UCHAR)gPdx->blender.ulFreeFrameQueue.Count();
    qpp->renderTime = gPdx->blender.renderedVitc;
    qpp->videoTime = gPdx->videoVitc;

    /* original defect: Information 0, the caller is told nothing was returned */
    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x16270 QueryTimeCode - IOCTL_TSII_BOARD_QUERY_TIMECODE */
VOID QueryTimeCode(WDFREQUEST request)
{
    NTSTATUS status;
    PVOID buffer;
    size_t length;
    PTimeCodeQueryParams tcqp;

    status = STATUS_SUCCESS;

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestRetrieveOutputBuffer(request, sizeof(TimeCodeQueryParams), &buffer, &length);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    tcqp = (PTimeCodeQueryParams)buffer;

    tcqp->vizTime = gPdx->blender.renderedVitc;
    tcqp->currentTime = gPdx->videoVitc;

    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x16330 CancelTimeCode - IOCTL_TSII_BOARD_CANCEL_TIMECODE: cancels the signal for eventHandle */
VOID CancelTimeCode(WDFREQUEST request)
{
    NTSTATUS status;
    PVOID buffer;
    size_t length;
    PTimeCodeSignalParams tcsp;
    WDFREQUEST requestToCancel;

    status = STATUS_SUCCESS;

    DbgPrint("CancelTimeCode() ");

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestRetrieveInputBuffer(request, sizeof(TSII_VITC), &buffer, &length);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    tcsp = (PTimeCodeSignalParams)buffer;

    DbgPrint("event handle: 0x%08x\n", tcsp->eventHandle);

    /* original defect: only SIGNAL_AT_TIMECODE requests are looked at, not SIGNAL_IN_FRAMES */
    status = TsiiGetPendingSignalHandleRequest(gPdx->signalPendingQueue, IOCTL_TSII_BOARD_SIGNAL_AT_TIMECODE,
                                               &requestToCancel, tcsp->eventHandle);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    DbgPrint("CancelTimeCode() success\n");
    WdfRequestCompleteWithInformation(requestToCancel, STATUS_CANCELLED, 0);
    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/*
 * 0x16460 SignalAtTimeCode - IOCTL_TSII_BOARD_SIGNAL_AT_TIMECODE
 * Completes at once if the time is now or up to an hour past; fails if it is more than an hour
 * ahead (CompareTimeCodes -2); otherwise parks the request until the time code is reached.
 */
VOID SignalAtTimeCode(WDFREQUEST request)
{
    NTSTATUS status;
    int result;
    PVOID buffer;
    size_t length;
    PTimeCodeSignalParams tcsp;
    PSIGNAL_CONTEXT signalContext;
    WDF_OBJECT_ATTRIBUTES attribs;

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestRetrieveInputBuffer(request, sizeof(TSII_VITC), &buffer, &length);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    signalContext = NULL;

    WDF_OBJECT_ATTRIBUTES_INIT(&attribs);
    WDF_OBJECT_ATTRIBUTES_SET_CONTEXT_TYPE(&attribs, SIGNAL_CONTEXT);

    status = WdfObjectAllocateContext(request, &attribs, (PVOID *)&signalContext);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to set request context\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    tcsp = (PTimeCodeSignalParams)buffer;

    DbgPrint("SignalAtTimeCode(): %d:%d:%d:%d\n", tcsp->signalTime.hour, tcsp->signalTime.minute,
             tcsp->signalTime.second, tcsp->signalTime.frame);
    DbgPrint("event handle: 0x%08x\n", tcsp->eventHandle);

    /* original defect: result is uninitialised for any other time source */
    if (tcsp->timeSource == VIDEO_TIME_SOURCE)
        result = CompareTimeCodes(tcsp->signalTime, gPdx->videoVitc);
    else if (tcsp->timeSource == RENDER_TIME_SOURCE)
        result = CompareTimeCodes(tcsp->signalTime, gPdx->blender.renderedVitc);

    if ((result == -1) || (result == 0))
    {
        DbgPrint("video vitc time now, or already passed.  completing request to signal event\n");
        DbgPrint("signal vitc: %d:%d:%d:%d video vitc: %d:%d:%d:%d\n",
                 tcsp->signalTime.hour, tcsp->signalTime.minute, tcsp->signalTime.second,
                 tcsp->signalTime.frame, gPdx->videoVitc.hour, gPdx->videoVitc.minute,
                 gPdx->videoVitc.second, gPdx->videoVitc.frame);
        WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
        return;
    }

    if (result == -2)
    {
        DbgPrint("signal vitc: %d:%d:%d:%d outside 1 hour limit\n", tcsp->signalTime.hour,
                 tcsp->signalTime.minute, tcsp->signalTime.second, tcsp->signalTime.frame);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    signalContext->vitc = tcsp->signalTime;
    signalContext->handle = tcsp->eventHandle;
    signalContext->timeSource = tcsp->timeSource;

    status = WdfRequestForwardToIoQueue(request, gPdx->signalPendingQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to enqueue request onto PendingQueue\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }
}

/* 0x16700 SignalInFrames - IOCTL_TSII_BOARD_SIGNAL_IN_FRAMES: fire 'frames' frames after now */
VOID SignalInFrames(WDFREQUEST request)
{
    NTSTATUS status;
    PVOID buffer;
    size_t length;
    PFrameSignalParams fsp;
    TSII_VITC targetVitc;
    PSIGNAL_CONTEXT signalContext;
    WDF_OBJECT_ATTRIBUTES attribs;

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestRetrieveInputBuffer(request, sizeof(TSII_VITC), &buffer, &length);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    signalContext = NULL;

    WDF_OBJECT_ATTRIBUTES_INIT(&attribs);
    WDF_OBJECT_ATTRIBUTES_SET_CONTEXT_TYPE(&attribs, SIGNAL_CONTEXT);

    status = WdfObjectAllocateContext(request, &attribs, (PVOID *)&signalContext);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to set request context\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    fsp = (PFrameSignalParams)buffer;

    /* original defect: frames is truncated to a byte; always relative to video time */
    targetVitc = UpdateVitcByOffset(gPdx->videoVitc, (UCHAR)fsp->frames);

    DbgPrint("SignalInFrames(%d) %d:%d:%d:%d\n", fsp->frames, targetVitc.hour, targetVitc.minute,
             targetVitc.second, targetVitc.frame);

    signalContext->vitc = targetVitc;
    signalContext->handle = fsp->eventHandle;
    signalContext->timeSource = fsp->timeSource;

    status = WdfRequestForwardToIoQueue(request, gPdx->signalPendingQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to enqueue request onto PendingQueue\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }
}

/* 0x16890 CheckVideoTimeCodeSignal - fires every video-time signal that is due (per VITC message) */
VOID CheckVideoTimeCodeSignal(VOID)
{
    NTSTATUS status;
    UCHAR done;
    WDFREQUEST request;
    TSII_VITC v;

    done = FALSE;
    v = gPdx->videoVitc;

    if (gPdx->board.opened)
    {
        while (!done)
        {
            status = TsiiGetPendingSignalRequest(gPdx->signalPendingQueue, IOCTL_TSII_BOARD_SIGNAL_AT_TIMECODE,
                                                 &request, v, VIDEO_TIME_SOURCE);
            if (!NT_SUCCESS(status))
            {
                done = TRUE;
            }
            else
            {
                DbgPrint("VFire Signal! (atTimeCode) %d:%d:%d:%d\n", v.hour, v.minute, v.second, v.frame);
                WdfRequestCompleteWithInformation(request, status, 0);
            }
        }

        done = FALSE;
        while (!done)
        {
            status = TsiiGetPendingSignalRequest(gPdx->signalPendingQueue, IOCTL_TSII_BOARD_SIGNAL_IN_FRAMES,
                                                 &request, v, VIDEO_TIME_SOURCE);
            if (!NT_SUCCESS(status))
            {
                done = TRUE;
            }
            else
            {
                DbgPrint("VFire Signal! (inFrames) %d:%d:%d:%d\n", v.hour, v.minute, v.second, v.frame);
                WdfRequestCompleteWithInformation(request, status, 0);
            }
        }
    }
}

/* 0x169A0 CheckRenderTimeCodeSignal - same for render-time signals (the later of the two times) */
VOID CheckRenderTimeCodeSignal(VOID)
{
    NTSTATUS status;
    UCHAR done;
    int result;
    WDFREQUEST request;
    TSII_VITC v;

    done = FALSE;

    if (gPdx->board.opened && gPdx->blender.opened)
    {
        result = CompareTimeCodes(gPdx->videoVitc, gPdx->blender.renderedVitc);
        if ((result == 0) || (result == 1))
            v = gPdx->videoVitc;
        else
            v = gPdx->blender.renderedVitc;

        while (!done)
        {
            status = TsiiGetPendingSignalRequest(gPdx->signalPendingQueue, IOCTL_TSII_BOARD_SIGNAL_AT_TIMECODE,
                                                 &request, v, RENDER_TIME_SOURCE);
            if (!NT_SUCCESS(status))
            {
                done = TRUE;
            }
            else
            {
                DbgPrint("RFire Signal! (atTimeCode) %d:%d:%d:%d\n", v.hour, v.minute, v.second, v.frame);
                WdfRequestCompleteWithInformation(request, status, 0);
            }
        }

        done = FALSE;
        while (!done)
        {
            status = TsiiGetPendingSignalRequest(gPdx->signalPendingQueue, IOCTL_TSII_BOARD_SIGNAL_IN_FRAMES,
                                                 &request, v, RENDER_TIME_SOURCE);
            if (!NT_SUCCESS(status))
            {
                done = TRUE;
            }
            else
            {
                DbgPrint("RFire Signal! (inFrames) %d:%d:%d:%d\n", v.hour, v.minute, v.second, v.frame);
                WdfRequestCompleteWithInformation(request, status, 0);
            }
        }
    }
}

/*
 * 0x16B00 UpdateTime - IOCTL_TSII_BOARD_UPDATE_TIME
 * Sends NIELSEN_OPCODE / NIELSEN_SET_CMD with cmd NIELSEN_SET_TIME (time_t, isDst) to the
 * decoder card's Nielsen module, the heartbeat that keeps its watermark clock from drifting.
 */
VOID UpdateTime(WDFREQUEST request)
{
    NTSTATUS status;
    PVOID buffer;
    size_t length;
    PUpdateTimeParams utp;
    TsiiNielsenCmd msg;

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestRetrieveInputBuffer(request, sizeof(UINT32), &buffer, &length);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    utp = (PUpdateTimeParams)buffer;

    msg.header.command      = NIELSEN_SET_CMD;
    msg.header.opcode       = NIELSEN_OPCODE;
    msg.header.msgSize      = sizeof(TsiiNielsenCmd);
    msg.header.signature    = TSII_MSG_SIGNATURE_BE;
    msg.header.dmaPtr       = 0;
    msg.header.dmaSize      = 0;
    msg.cmd                 = NIELSEN_SET_TIME;
    msg.arg1                = RtlUlongByteSwap(utp->time);
    msg.arg2                = RtlUlongByteSwap(utp->isDst);
    msg.reserved            = 0;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    if (!SendMessage(&msg.header))
        DbgPrint("Failed to send TsiiTimeUpdateMsg Cmd\n");
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);

    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x16C30 RequestBoardPermissions */
NTSTATUS RequestBoardPermissions(WDFREQUEST request, WDFFILEOBJECT fileObject)
{
    bool WriteAccess;
    PWDFFILEOBJECT_CONTEXT fileContext;

    WriteAccess = (IoGetCurrentIrpStackLocation(WdfRequestWdmGetIrp(request))->
                       Parameters.Create.SecurityContext->DesiredAccess & FILE_WRITE_DATA) != 0;

    fileContext = GetWdfFileContext(fileObject);

    if (WriteAccess)
    {
        DbgPrint("Board Control Access requested\n");

        if (gPdx->permissionsTable.board)
        {
            DbgPrint("Board already granted Control access\n");
            return STATUS_UNSUCCESSFUL;
        }

        gPdx->permissionsTable.board = true;
        fileContext->object = Board;
        fileContext->permissions = Control;
        gPdx->permissionsTable.boardRefCnt++;
        DbgPrint("Board Control Access granted\n");
    }
    else
    {
        DbgPrint("Board Status Access granted\n");
        fileContext->object = Board;
        fileContext->permissions = Status;
        gPdx->permissionsTable.boardRefCnt++;
    }

    return STATUS_SUCCESS;
}

/* 0x16D50 RemoveBoardPermissions */
VOID RemoveBoardPermissions(WDFFILEOBJECT fileObject)
{
    PWDFFILEOBJECT_CONTEXT fileContext;

    fileContext = GetWdfFileContext(fileObject);

    if (fileContext->object != Board)
    {
        DbgPrint("RemoveBoardPermissions() invoked on wrong object!\n");
    }
    else
    {
        if (fileContext->permissions == Control)
        {
            DbgPrint("Removing Board Control Access\n");
            gPdx->permissionsTable.board = false;
        }
        else
        {
            DbgPrint("Removing Board Status Access\n");
        }

        gPdx->permissionsTable.boardRefCnt--;
    }
}

/* 0x16DD0 GetBoardInfo - IOCTL_TSII_GET_BOARD_INFO (any permission) */
VOID GetBoardInfo(WDFREQUEST request)
{
    NTSTATUS status;

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestForwardToIoQueue(request, gPdx->flashQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to enqueue request onto flashQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    status = SpawnFlashJob(INFO);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("BOARD INFO FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
    }
}

/*
 * 0x16E80 CompareTimeCodes
 *   0  tCheck == tRef
 *   1  tCheck is ahead of tRef by less than an hour (also across midnight)
 *  -1  tCheck is behind tRef by less than an hour (also across midnight)
 *  -2  more than an hour apart
 * (HH:MM:SS:FF as a big-endian dword: one hour = 0x01000000, 23 hours = 0x17000000)
 */
int CompareTimeCodes(TSII_VITC tCheck, TSII_VITC tRef)
{
    UINT32 uCheck;
    UINT32 uRef;

    uCheck = RtlUlongByteSwap(*(PUINT32)&tCheck);
    uRef = RtlUlongByteSwap(*(PUINT32)&tRef);

    if (uCheck == uRef)
        return 0;

    if ((uCheck > uRef) && (uCheck < uRef + 0x01000000))
        return 1;

    if ((uCheck < uRef) && (uCheck + 0x17000000 < uRef))
        return 1;

    if ((uCheck < uRef) && (uCheck + 0x01000000 > uRef))
        return -1;

    if ((uCheck > uRef) && (uCheck > uRef + 0x17000000))
        return -1;

    return -2;
}
