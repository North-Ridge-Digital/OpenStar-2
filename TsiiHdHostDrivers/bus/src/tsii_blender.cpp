/*
 * tsii_blender.cpp - the \Blender sub-device, tsii_bus.sys 1.0.9 (The 3D Crew).
 *
 * Frame life cycle: InitUserlandBuffers maps MAX_FRAME_HANDLES 8 MB frames into the renderer's
 * process; BlenderStart puts them all on ulFreeFrameQueue; BLENDER_GET hands one out (or parks the
 * request on pendingQueue); BLENDER_PUT moves it to ulRenderedFrameQueue and releases renderedSem;
 * the transmit thread waits for {frame credit, free host frame, rendered frame}, copies the frame
 * into a PPC host frame (common buffer) and sends BLENDER_OPCODE/BLENDER_FRAME_SEND_CMD.
 */
#include "tsii_precomp.h"

/* 0x14660 BlenderInit */
NTSTATUS BlenderInit(VOID)
{
    NTSTATUS status;

    DbgPrint("BlenderInit()\n");

    if (!NT_SUCCESS(WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->blender.ulFFQSpinLock)))
        DbgPrint("Unable to create ulFFQ spin lock\n");

    if (!NT_SUCCESS(WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->blender.ulRFQSpinLock)))
        DbgPrint("Unable to create ulRFQ spin lock\n");

    if (!NT_SUCCESS(WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->blender.blenderSpinLock)))
        DbgPrint("Unable to create blender spin lock\n");

    if (!NT_SUCCESS(WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->blender.blenderShutdownSpinLock)))
        DbgPrint("Unable to create blenderShutdown spin lock\n");

    status = WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->blender.blenderCloseSpinLock);
    if (!NT_SUCCESS(status))
        DbgPrint("Unable to create blenderClose  spin lock\n");

    gPdx->blender.ulFreeFrameQueue.Init(MAX_FRAME_HANDLES + 1, sizeof(PVOID));
    gPdx->blender.ulRenderedFrameQueue.Init(MAX_FRAME_HANDLES + 1, sizeof(PVOID));

    KeInitializeSemaphore(&gPdx->blender.renderedSem, 0, MAX_FRAME_HANDLES);

    if (!BlenderXmitThreadInit())
        return BLENDER_INIT_ERROR;

    gPdx->blender.frameRequests = 0;

    /* 59.94 Hz: 8008 samples per 5 frames at 48 kHz */
    gPdx->blender.sampleSizeSeq[0] = 1602;
    gPdx->blender.sampleSizeSeq[1] = 1601;
    gPdx->blender.sampleSizeSeq[2] = 1602;
    gPdx->blender.sampleSizeSeq[3] = 1601;
    gPdx->blender.sampleSizeSeq[4] = 1602;
    gPdx->blender.sampleSizeSeqIdx = 0;

    gPdx->blender.started = FALSE;

    return status;
}

/* 0x14830 BlenderOpen */
NTSTATUS BlenderOpen(VOID)
{
    NTSTATUS status;

    status = InitUserlandBuffers();
    if (!NT_SUCCESS(status))
        return status;

    /* original defect: zeroes the ref count RequestBlenderPermissions just took */
    gPdx->permissionsTable.blenderRefCnt = 0;
    gPdx->blender.opened = TRUE;

    return STATUS_SUCCESS;
}

/* 0x14870 InitUserlandBuffers - map the frames into gPdx->blender.pid and preset their headers */
NTSTATUS InitUserlandBuffers(VOID)
{
    NTSTATUS status;
    UCHAR idx;
    PVOID uBuffVA;
    PVOID kBuffVA;
    PMDL mdl;
    PUCHAR curFrame;
    ULONG sizeLeft;
    TsiiUserFrameHeader tsiiUserFrameHdr;

    uBuffVA = NULL;
    kBuffVA = NULL;
    mdl = NULL;

    for (idx = 0; idx < MAX_FRAME_HANDLES; idx++)
    {
        status = CreateAndMapUserBuffer(&uBuffVA, &mdl, &kBuffVA, TSII_HOST_FRAME_STRIDE, gPdx->blender.pid);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to allocate userland frame buffer for idx: %d\n", idx);
            return status;
        }

        gPdx->blender.frameHandleTable[idx].uFrame = uBuffVA;
        gPdx->blender.frameHandleTable[idx].kFrame = kBuffVA;
        gPdx->blender.frameHandleTable[idx].mdl = mdl;

        tsiiUserFrameHdr.hostIndex = idx;
        tsiiUserFrameHdr.frameUserVirtualAddress = (PUCHAR)uBuffVA;
        curFrame = (PUCHAR)kBuffVA;
        tsiiUserFrameHdr.videoSize = VIDEO_FRAME_SIZE;
        tsiiUserFrameHdr.audioSize = AUDIO_FRAME_SIZE;
        tsiiUserFrameHdr.dataSize = DATA_FRAME_SIZE;
        tsiiUserFrameHdr.bkgHorizOffset = 0;
        tsiiUserFrameHdr.bkgVertOffset = 0;
        tsiiUserFrameHdr.bkgWidth = 1920;
        tsiiUserFrameHdr.bkgHeight = 1080;
        tsiiUserFrameHdr.audioBlendChan0 = 0;
        tsiiUserFrameHdr.audioBlendChan1 = 0;
        tsiiUserFrameHdr.audioBlendChan2 = 0;
        tsiiUserFrameHdr.audioBlendChan3 = 0;
        tsiiUserFrameHdr.audioBlendChan4 = 0;
        tsiiUserFrameHdr.audioBlendChan5 = 0;

        *(PTsiiUserFrameHeader)curFrame = tsiiUserFrameHdr;
        curFrame += sizeof(TsiiUserFrameHeader);

        /* test pattern: everything after the header is filled with idx + 10 */
        sizeLeft = TSII_HOST_FRAME_STRIDE - sizeof(TsiiUserFrameHeader);
        memset(curFrame, idx + 10, sizeLeft);
    }

    return STATUS_SUCCESS;
}

/* 0x14A00 BlenderUninit */
VOID BlenderUninit(VOID)
{
    if (gPdx->blender.opened)
        BlenderClose(true);

    /* original defect: the transmit thread is never actually stopped here */
    DbgPrint("Stopping Blender Xmit Thread...\n");

    DbgPrint("Uninitializing Frame Queues...\n");
    gPdx->blender.ulFreeFrameQueue.Uninit();
    gPdx->blender.ulRenderedFrameQueue.Uninit();
}

/*
 * 0x14A60 BlenderClose
 * shutdown: stop the transmit thread (wait up to 30 x 100 ms). Otherwise wait up to 60 x 100 ms
 * for the in-flight frames to drain back to the free queue (then re-initialise renderedSem).
 * Either way flush both queues and unmap the user frames.
 */
VOID BlenderClose(bool shutdown)
{
    LONG rfqCnt;
    LONG ffqCnt;
    LONG retryCount;
    LONG idx;
    LARGE_INTEGER waitNs100;

    rfqCnt = 1;
    retryCount = 0;

    gPdx->blender.opened = FALSE;

    DbgPrint("BlenderClose(%d)\n", shutdown);

    if (gPdx->blender.started)
    {
        if (shutdown)
        {
            WdfSpinLockAcquire(gPdx->blender.blenderShutdownSpinLock);
            gPdx->blender.xmitThreadState = Stopping;
            WdfSpinLockRelease(gPdx->blender.blenderShutdownSpinLock);

            WdfSpinLockAcquire(gPdx->blender.blenderCloseSpinLock);
            rfqCnt = gPdx->blender.ulRenderedFrameQueue.Count();
            ffqCnt = gPdx->blender.ulFreeFrameQueue.Count();
            WdfSpinLockRelease(gPdx->blender.blenderCloseSpinLock);

            if ((ffqCnt < MAX_FRAME_HANDLES - 1) || (rfqCnt > 0))
            {
                retryCount = 0;
                DbgPrint("ffqCnt = %d  rfqCnt = %d\n", ffqCnt, rfqCnt);

                while (gPdx->blender.xmitThreadState != Stopped)
                {
                    if (retryCount == 30)
                    {
                        WdfSpinLockAcquire(gPdx->blender.blenderCloseSpinLock);
                        rfqCnt = gPdx->blender.ulRenderedFrameQueue.Count();
                        ffqCnt = gPdx->blender.ulFreeFrameQueue.Count();
                        WdfSpinLockRelease(gPdx->blender.blenderCloseSpinLock);
                        DbgPrint("ffqCnt = %d  rfqCnt = %d\n", ffqCnt, rfqCnt);
                        DbgPrint("Timeout expired waiting for xmitThread to stop\n");
                        break;
                    }

                    waitNs100.QuadPart = -1000000;      /* 100 ms */
                    KeDelayExecutionThread(KernelMode, FALSE, &waitNs100);
                    retryCount++;
                }
            }
            else
            {
                DbgPrint("ffqCnt = %d  rfqCnt = %d\n", ffqCnt, rfqCnt);
            }
        }

        if (!shutdown)
        {
            retryCount = 0;
            rfqCnt = 1;
            ffqCnt = 1;

            while ((ffqCnt < MAX_FRAME_HANDLES - 1) || (rfqCnt > 0))
            {
                waitNs100.QuadPart = -1000000;          /* 100 ms */
                KeDelayExecutionThread(KernelMode, FALSE, &waitNs100);

                if (retryCount == 60)
                {
                    DbgPrint("Re-Initializing Semaphore...\n");
                    KeInitializeSemaphore(&gPdx->blender.renderedSem, 0, MAX_FRAME_HANDLES);
                    break;
                }

                WdfSpinLockAcquire(gPdx->blender.blenderCloseSpinLock);
                rfqCnt = gPdx->blender.ulRenderedFrameQueue.Count();
                ffqCnt = gPdx->blender.ulFreeFrameQueue.Count();
                WdfSpinLockRelease(gPdx->blender.blenderCloseSpinLock);

                retryCount++;

                DbgPrint("RetryCnt=%d  rfqCnt=%d  ffqCnt=%d\n", retryCount, rfqCnt, ffqCnt);
            }
        }

        WdfSpinLockAcquire(gPdx->blender.ulFFQSpinLock);
        gPdx->blender.ulFreeFrameQueue.Flush();
        WdfSpinLockRelease(gPdx->blender.ulFFQSpinLock);

        WdfSpinLockAcquire(gPdx->blender.ulRFQSpinLock);
        gPdx->blender.ulRenderedFrameQueue.Flush();
        WdfSpinLockRelease(gPdx->blender.ulRFQSpinLock);

        gPdx->blender.started = FALSE;
    }

    for (idx = 0; idx < MAX_FRAME_HANDLES; idx++)
    {
        if (!NT_SUCCESS(UnmapUserBuffer(gPdx->blender.frameHandleTable[idx].mdl,
                                        gPdx->blender.frameHandleTable[idx].uFrame,
                                        gPdx->blender.frameHandleTable[idx].kFrame)))
        {
            DbgPrint("Error unmapping userland buffer %d\n", idx);
            break;
        }
    }

    DbgPrint("Blender Closed\n");
}

/* 0x14E30 BlenderStart - IOCTL_TSII_BLENDER_START: all frames become free */
VOID BlenderStart(WDFREQUEST request)
{
    int jj;

    if (gPdx->blender.opened)
    {
        if (!gPdx->blender.started)
        {
            WdfSpinLockAcquire(gPdx->blender.ulFFQSpinLock);
            for (jj = 0; jj < MAX_FRAME_HANDLES; jj++)
                gPdx->blender.ulFreeFrameQueue.Write(gPdx->blender.frameHandleTable[jj].kFrame);
            WdfSpinLockRelease(gPdx->blender.ulFFQSpinLock);

            gPdx->blender.started = TRUE;

            WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
        }
        else
        {
            DbgPrint("Blender already started, but return success anyway?\n");
            WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
        }
    }
    else
    {
        DbgPrint("Blender not opened\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }
}

/* 0x14F30 BlenderXmitThreadInit */
UCHAR BlenderXmitThreadInit(VOID)
{
    OBJECT_ATTRIBUTES threadObjAttrs;

    WdfSpinLockAcquire(gPdx->blender.blenderShutdownSpinLock);
    gPdx->blender.xmitThreadState = Initial;
    WdfSpinLockRelease(gPdx->blender.blenderShutdownSpinLock);

    InitializeObjectAttributes(&threadObjAttrs, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);

    if (PsCreateSystemThread(&gPdx->blender.xmitThread, THREAD_ALL_ACCESS, &threadObjAttrs, NULL, NULL,
                             BlenderXmitThreadProc, NULL) != STATUS_SUCCESS)
    {
        DbgPrint("Unable to create Blender Transmit Thread\n");
        return FALSE;
    }

    /* original defect: the message is all that is left of the credit-based semaphore set-up */
    DbgPrint("Initializing Semaphore based on %d credits\n", gPdx->frameCredits);

    return TRUE;
}

/*
 * 0x15000 BlenderXmitThreadProc
 * Waits for all of: a frame credit (FRAME_CREDIT_CMD), a free PPC host frame (BLENDER_FRAME_FREE_CMD)
 * and a rendered frame (BLENDER_PUT). If sending fails, the three counts are given back.
 */
VOID BlenderXmitThreadProc(PVOID context)
{
    NTSTATUS status;
    PVOID sems[3];

    UNREFERENCED_PARAMETER(context);

    sems[0] = &gPdx->frameCreditSem;
    sems[1] = &gPdx->freeFrameSem;
    sems[2] = &gPdx->blender.renderedSem;

    WdfSpinLockAcquire(gPdx->blender.blenderShutdownSpinLock);
    gPdx->blender.xmitThreadState = Started;
    WdfSpinLockRelease(gPdx->blender.blenderShutdownSpinLock);

    /* the PPC's TSII_HOST_FRAME_COUNT host frames start out free */
    KeReleaseSemaphore(&gPdx->freeFrameSem, 0, TSII_HOST_FRAME_COUNT, FALSE);

    DbgPrint("BlenderXmitThreadProc()\n");

    do
    {
        status = KeWaitForMultipleObjects(3, sems, WaitAll, Executive, KernelMode, FALSE, NULL, NULL);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("KeWaitForMultipleObjects() failed: %d\n", status);
            KeReleaseSemaphore(&gPdx->freeFrameSem, 0, 1, FALSE);
            KeReleaseSemaphore(&gPdx->frameCreditSem, 0, 1, FALSE);
            KeReleaseSemaphore(&gPdx->blender.renderedSem, 0, 1, FALSE);
        }
        else
        {
            if (gPdx->blender.xmitThreadState != Started)
                break;

            WdfSpinLockAcquire(gPdx->blender.blenderCloseSpinLock);
            if (!BlenderSendRenderedFrame())
            {
                KeReleaseSemaphore(&gPdx->freeFrameSem, 0, 1, FALSE);
                KeReleaseSemaphore(&gPdx->frameCreditSem, 0, 1, FALSE);
                KeReleaseSemaphore(&gPdx->blender.renderedSem, 0, 1, FALSE);
            }
            WdfSpinLockRelease(gPdx->blender.blenderCloseSpinLock);
        }
    } while (gPdx->blender.xmitThreadState == Started);

    DbgPrint("Exiting BlenderXmitThreadProc()\n");

    WdfSpinLockAcquire(gPdx->blender.blenderShutdownSpinLock);
    gPdx->blender.xmitThreadState = Stopped;
    WdfSpinLockRelease(gPdx->blender.blenderShutdownSpinLock);

    /* original defect: no PsTerminateSystemThread */
}

/* 0x15210 BlenderHandleGetFrameRequest - IOCTL_TSII_BLENDER_GET */
VOID BlenderHandleGetFrameRequest(WDFREQUEST request)
{
    /* original defect: the failure paths complete the request and then carry on using it */
    if (!gPdx->blender.opened)
    {
        DbgPrint("Blender must be opened first\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }

    if (!NT_SUCCESS(CheckPermissions(request, Control)))
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);

    if (gPdx->blender.ulFreeFrameQueue.Empty())
    {
        /* no free frame: park the request until BlenderSendRenderedFrame frees one */
        if (!NT_SUCCESS(WdfRequestForwardToIoQueue(request, gPdx->pendingQueue)))
        {
            DbgPrint("Unable to enqueue request onto PendingQueue\n");
            WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        }
        else
        {
            gPdx->blender.frameRequests++;
        }
    }
    else
    {
        BlenderGetFrame(request);
    }
}

/* 0x152F0 BlenderGetFrame - hand the next free frame (index + user address) to the renderer */
VOID BlenderGetFrame(WDFREQUEST request)
{
    NTSTATUS status;
    PVOID buffer;
    size_t length;
    PTsiiUserFrame tsiiUserFrame;
    PVideoGetParams vgp;

    tsiiUserFrame = NULL;

    /* original defect: failure paths complete the request and fall through */
    status = WdfRequestRetrieveOutputBuffer(request, sizeof(VideoGetParams), &buffer, &length);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }

    WdfSpinLockAcquire(gPdx->blender.ulFFQSpinLock);
    tsiiUserFrame = (PTsiiUserFrame)gPdx->blender.ulFreeFrameQueue.Read();
    WdfSpinLockRelease(gPdx->blender.ulFFQSpinLock);

    if (tsiiUserFrame == NULL)
    {
        DbgPrint("Null tsiiUserFrame!\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }

    WdfSpinLockAcquire(gPdx->blender.blenderSpinLock);
    tsiiUserFrame->header.audioSize = BlenderCalcAudioSize();
    tsiiUserFrame->header.vitc = BlenderCalcLatestVitc();
    WdfSpinLockRelease(gPdx->blender.blenderSpinLock);

    vgp = (PVideoGetParams)buffer;
    vgp->handle = tsiiUserFrame->header.hostIndex;
    vgp->uFrame = (PTsiiUserFrame)gPdx->blender.frameHandleTable[vgp->handle].uFrame;

    /* original defect: Information 0 although the output buffer was filled */
    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);

    TimeStampStart();
}

/* 0x15420 BlenderFreeFramePending - serve one parked BLENDER_GET */
VOID BlenderFreeFramePending(VOID)
{
    NTSTATUS status;
    WDFREQUEST request;

    status = TsiiGetPendingIoctlRequest(gPdx->pendingQueue, IOCTL_TSII_BLENDER_GET, &request);
    if (!NT_SUCCESS(status))
        DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
    else
        BlenderGetFrame(request);
}

/* 0x15480 BlenderPutTsiiFrame - IOCTL_TSII_BLENDER_PUT: input is the frame handle (UCHAR) */
VOID BlenderPutTsiiFrame(WDFREQUEST request)
{
    NTSTATUS status;
    PVOID buffer;
    size_t length;
    PUCHAR frameHandlePtr;
    UCHAR frameHandle;
    PTsiiUserFrame tsiiUserFrame;

    /* original defect: failure paths complete the request and fall through */
    if (!gPdx->blender.opened)
    {
        DbgPrint("Blender must be opened first\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }

    status = CheckPermissions(request, Control);
    if (!NT_SUCCESS(status))
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);

    status = WdfRequestRetrieveInputBuffer(request, sizeof(UCHAR), &buffer, &length);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }

    TimeStampEnd();

    frameHandlePtr = (PUCHAR)buffer;
    frameHandle = *frameHandlePtr;

    /* original defect: off by one, handle MAX_FRAME_HANDLES is let through */
    if (frameHandle > MAX_FRAME_HANDLES)
    {
        DbgPrint("Frame Handle: Out of range: %d\n", frameHandle);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }

    tsiiUserFrame = (PTsiiUserFrame)gPdx->blender.frameHandleTable[frameHandle].kFrame;

    WdfSpinLockAcquire(gPdx->blender.ulRFQSpinLock);
    gPdx->blender.ulRenderedFrameQueue.Write(tsiiUserFrame);
    WdfSpinLockRelease(gPdx->blender.ulRFQSpinLock);

    KeReleaseSemaphore(&gPdx->blender.renderedSem, 0, 1, FALSE);

    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);

    CheckRenderTimeCodeSignal();
}

/*
 * 0x155E0 BlenderSendRenderedFrame - transmit thread: copy one rendered frame into a free PPC
 * host frame and send BLENDER_FRAME_SEND_CMD (dmaPtr = host frame logical address,
 * dmaSize = TSII_FRAME_SIZE 0x7FA830, both big-endian). Returns TRUE if sent.
 */
UCHAR BlenderSendRenderedFrame(VOID)
{
    UCHAR frameReq;
    UCHAR index;
    PTsiiUserFrame uFrame;
    PTsiiFrame kFrame;
    PTsiiUserFrameHeader uhp;
    PTsiiUserFrameHeader khp;
    TsiiFrameMsg frameMsg;

    frameReq = FALSE;

    WdfSpinLockAcquire(gPdx->blender.ulRFQSpinLock);
    if (gPdx->blender.ulRenderedFrameQueue.Count() == 0)
    {
        DbgPrint("No Rendered Frames to send...\n");
        WdfSpinLockRelease(gPdx->blender.ulRFQSpinLock);
        return FALSE;
    }
    uFrame = (PTsiiUserFrame)gPdx->blender.ulRenderedFrameQueue.Read();
    WdfSpinLockRelease(gPdx->blender.ulRFQSpinLock);

    WdfSpinLockAcquire(gPdx->ppcFFQSpinLock);
    if (gPdx->ppcFreeFrameQueue.Count() == 0)
    {
        /* original defect: uFrame has been taken off the rendered queue and is lost */
        DbgPrint("No free Frames...\n");
        WdfSpinLockRelease(gPdx->ppcFFQSpinLock);
        return FALSE;
    }
    kFrame = (PTsiiFrame)gPdx->ppcFreeFrameQueue.Read();
    WdfSpinLockRelease(gPdx->ppcFFQSpinLock);

    if ((uFrame == NULL) || (kFrame == NULL))
    {
        DbgPrint("Invalid userland/kernel Frame\n");
        return FALSE;
    }

    /* keep the host frame's own index, take everything else from the user frame */
    index = kFrame->header.user.hostIndex;

    uhp = &uFrame->header;
    khp = &kFrame->header.user;
    *khp = *uhp;

    memcpy(kFrame->video, uFrame->video, VIDEO_FRAME_SIZE);
    memcpy(kFrame->audio, uFrame->audio, AUDIO_FRAME_SIZE);
    memcpy(kFrame->data, uFrame->data, DATA_FRAME_SIZE);

    kFrame->header.user.hostIndex = index;

    frameMsg.hostIndex = index;
    frameMsg.header.command = BLENDER_FRAME_SEND_CMD;
    frameMsg.header.opcode = BLENDER_OPCODE;
    frameMsg.header.msgSize = sizeof(TsiiFrameMsg);
    frameMsg.header.signature = TSII_MSG_SIGNATURE_BE;
    frameMsg.header.dmaPtr = RtlUlongByteSwap(kFrame->header.hostFrameKernelLogicalAddress.LowPart);
    frameMsg.header.dmaSize = RtlUlongByteSwap(TSII_FRAME_SIZE);

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    if (!SendMessage(&frameMsg.header))
    {
        /* original defect: the host frame is not returned to ppcFreeFrameQueue */
        DbgPrint("Failed to send Rendered Frame Message Cmd\n");
        WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
        return FALSE;
    }
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);

    WdfSpinLockAcquire(gPdx->blender.ulFFQSpinLock);
    gPdx->blender.ulFreeFrameQueue.Write(uFrame);
    WdfSpinLockRelease(gPdx->blender.ulFFQSpinLock);

    if (gPdx->blender.frameRequests)
    {
        if (gPdx->gotFirstVitc)
        {
            BlenderFreeFramePending();
            gPdx->blender.frameRequests--;
        }
        else
        {
            DbgPrint("Can't service frame request because we haven't received a VITC from PPC\n");
        }
    }

    return TRUE;
}

/* 0x158B0 BlenderSendRedFrame - queue a solid red 1920x1080 frame (only referenced from dead code) */
VOID BlenderSendRedFrame(VOID)
{
    UCHAR frameReq;
    PTsiiUserFrame uFrame;
    PULONG pixel;
    ULONG jj;
    ULONG kk;
    int row;

    frameReq = FALSE;

    WdfSpinLockAcquire(gPdx->blender.ulFFQSpinLock);
    uFrame = (PTsiiUserFrame)gPdx->blender.ulFreeFrameQueue.Read();
    WdfSpinLockRelease(gPdx->blender.ulFFQSpinLock);

    /* original defect: no NULL check on uFrame */
    pixel = (PULONG)uFrame->video;
    memset(pixel, 0, VIDEO_FRAME_SIZE);

    row = 0;
    for (jj = 0; jj < 1080; jj++)
    {
        for (kk = 0; kk < 1920; kk++)
        {
            *pixel = 0xC00000FF;
            pixel++;
        }

        pixel = (PULONG)uFrame->video;
        row++;
        pixel += row * 1920;
    }

    uFrame->header.vitc = BlenderCalcLatestVitc();

    WdfSpinLockAcquire(gPdx->blender.ulRFQSpinLock);
    gPdx->blender.ulRenderedFrameQueue.Write(uFrame);
    WdfSpinLockRelease(gPdx->blender.ulRFQSpinLock);

    KeReleaseSemaphore(&gPdx->blender.renderedSem, 0, 1, FALSE);
}

/* 0x15A00 BlenderCalcLatestVitc - the rendered VITC advances one frame per frame handed out */
TSII_VITC BlenderCalcLatestVitc(VOID)
{
    gPdx->blender.renderedVitc = UpdateVitcByOffset(gPdx->blender.renderedVitc, 1);

    return gPdx->blender.renderedVitc;
}

/* 0x15A40 BlenderCalcAudioSize - bytes of audio for the next frame (6 channels x 32 bit) */
UINT32 BlenderCalcAudioSize(VOID)
{
    UINT32 sampleSize;

    sampleSize = gPdx->blender.sampleSizeSeq[gPdx->blender.sampleSizeSeqIdx++] * 24;

    if (gPdx->blender.sampleSizeSeqIdx >= 5)
        gPdx->blender.sampleSizeSeqIdx = 0;

    return sampleSize;
}

/* 0x15AC0 CompareVitc */
bool CompareVitc(PTSII_VITC vitc1, PTSII_VITC vitc2)
{
    return *(PUINT32)vitc1 == *(PUINT32)vitc2;
}

/* 0x15AF0 UpdateVitcByOffset - add frames to a 29.97 drop-frame time code */
TSII_VITC UpdateVitcByOffset(TSII_VITC currVitc, UCHAR frames)
{
    UCHAR jj;

    for (jj = 0; jj < frames; jj++)
    {
        currVitc.frame++;
        if (currVitc.frame == 30)
        {
            currVitc.frame = 0;
            currVitc.second++;
            if (currVitc.second == 60)
            {
                currVitc.second = 0;
                currVitc.minute++;
                if (currVitc.minute == 60)
                {
                    currVitc.minute = 0;
                    currVitc.hour++;
                    if (currVitc.hour == 24)
                        currVitc.hour = 0;
                }

                /* drop frames 0 and 1 except every tenth minute */
                if (currVitc.minute % 10)
                    currVitc.frame = 2;
            }
        }
    }

    return currVitc;
}

/* 0x15B90 CalcVitcDifference - frames from vitc2 forward to vitc1 */
UINT32 CalcVitcDifference(TSII_VITC vitc1, TSII_VITC vitc2)
{
    UINT32 frameCnt;

    frameCnt = 0;

    while (!CompareVitc(&vitc1, &vitc2))
    {
        vitc2 = UpdateVitcByOffset(vitc2, 1);
        frameCnt++;
    }

    return frameCnt;
}

/* 0x15BE0 RequestBlenderPermissions */
NTSTATUS RequestBlenderPermissions(WDFREQUEST request, WDFFILEOBJECT fileObject)
{
    bool WriteAccess;
    PWDFFILEOBJECT_CONTEXT fileContext;

    WriteAccess = (IoGetCurrentIrpStackLocation(WdfRequestWdmGetIrp(request))->
                       Parameters.Create.SecurityContext->DesiredAccess & FILE_WRITE_DATA) != 0;

    fileContext = GetWdfFileContext(fileObject);

    if (WriteAccess)
    {
        DbgPrint("Blender Control Access requested\n");

        if (gPdx->permissionsTable.blender)
        {
            DbgPrint("Blender already granted Control access\n");
            return STATUS_UNSUCCESSFUL;
        }

        gPdx->permissionsTable.blender = true;
        fileContext->object = Blender;
        fileContext->permissions = Control;
        gPdx->permissionsTable.blenderRefCnt++;
        DbgPrint("Blender Control Access granted\n");
    }
    else
    {
        DbgPrint("Blender Status Access granted\n");
        fileContext->object = Blender;
        fileContext->permissions = Status;
        gPdx->permissionsTable.blenderRefCnt++;
    }

    return STATUS_SUCCESS;
}

/* 0x15D00 RemoveBlenderPermissions */
VOID RemoveBlenderPermissions(WDFFILEOBJECT fileObject)
{
    PWDFFILEOBJECT_CONTEXT fileContext;

    fileContext = GetWdfFileContext(fileObject);

    if (fileContext->object == Blender)
    {
        if (fileContext->permissions == Control)
        {
            DbgPrint("Removing Blender Control Access\n");
            gPdx->permissionsTable.blender = false;
        }
        else
        {
            DbgPrint("Removing Blender Status Access\n");
        }

        gPdx->permissionsTable.blenderRefCnt--;
    }
    else
    {
        DbgPrint("RemoveBlenderPermissions() invoked on wrong object!\n");
    }
}
