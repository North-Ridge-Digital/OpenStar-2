/*
 * blender.c -- \\.\TS_II_BUS\Blender: the frame output path (user mode renders, the board plays).
 *
 * Frames:
 *   30 userland frames (TsiiUserFrame, 0xC0000 bytes each) are MDL pages mapped both into the
 *   opening process and into system space. ulFFQ holds free ones (kernel VAs), ulRFQ rendered ones.
 *   8 kernel frames (TsiiFrame) live in the DMA common buffer; ppcFFQ holds the free ones.
 * Flow:
 *   BLENDER_GET   pops ulFFQ (or parks the request on pendingQueue) and returns the frame index
 *                 and its user VA, after stamping audio sample counts and the render VITC.
 *   BLENDER_PUT   pushes the frame onto ulRFQ and releases RenderedSemaphore.
 *   xmit thread   waits for (free kernel frame AND rendered frame), copies the user frame into the
 *                 kernel frame, sends FRAME_OPCODE (board DMAs it out of host memory), returns the
 *                 user frame to ulFFQ and serves a parked GET.
 *   DMA_RELEASE   from the board returns the kernel frame (msgq.c).
 */
#include "tsii_bus.h"

/* ------------------------------------------------------------------------------------------
 * Frame pointer ring (0x15D70 .. 0x16080)
 * ---------------------------------------------------------------------------------------- */

/* 0x15D70 (pool tag 'fqmr' in memory order "frqm") */
BOOLEAN
FrameQueueInit(
    _Out_ PTSII_FRAME_QUEUE Queue,
    _In_ USHORT Capacity,
    _In_ USHORT ElementSize
    )
{
    USHORT size;

    size = (USHORT)(ElementSize * Capacity);
    Queue->Entries = (PVOID *)ExAllocatePoolWithTag(NonPagedPool, (USHORT)(ElementSize * Capacity), 'qmrf');
    if (Queue->Entries == NULL) {
        DbgPrint("Unable to allocate Queue\n");
        return FALSE;
    }
    memset(Queue->Entries, 0, size);
    Queue->Capacity = Capacity;
    Queue->ElementSize = ElementSize;
    Queue->WriteIndex = 0;
    Queue->ReadIndex = 0;
    Queue->Count = 0;
    return TRUE;
}

/* 0x15E30 */
VOID
FrameQueueUninit(
    _Inout_ PTSII_FRAME_QUEUE Queue
    )
{
    if (Queue->Entries != NULL) {
        ExFreePoolWithTag(Queue->Entries, 0);
        Queue->Entries = NULL;
        Queue->WriteIndex = 0;
        Queue->ReadIndex = 0;
        Queue->Count = 0;
    }
}

/* 0x15EA0 */
BOOLEAN
FrameQueueIsEmpty(
    _In_ PTSII_FRAME_QUEUE Queue
    )
{
    return Queue->WriteIndex == Queue->ReadIndex;
}

/* 0x15EE0 */
PVOID
FrameQueuePop(
    _Inout_ PTSII_FRAME_QUEUE Queue
    )
{
    PVOID entry;

    if (FrameQueueIsEmpty(Queue)) {
        DbgPrint("Empty Queue\n");
        return NULL;
    }
    entry = Queue->Entries[(int)Queue->ReadIndex++];
    --Queue->Count;
    if (Queue->ReadIndex == Queue->Capacity) {
        Queue->ReadIndex = 0;
    }
    return entry;
}

/* 0x15F80 -- a ring of Capacity slots holds Capacity-1 entries */
BOOLEAN
FrameQueuePush(
    _Inout_ PTSII_FRAME_QUEUE Queue,
    _In_ PVOID Entry
    )
{
    if (Queue->Entries == NULL) {
        DbgPrint("Queue doesn't exist!!!\n");
        return FALSE;
    }
    if (Queue->WriteIndex + 1 == Queue->ReadIndex ||
        (Queue->WriteIndex == Queue->Capacity - 1 && Queue->ReadIndex == 0)) {
        DbgPrint("Queue Full!!!\n");
        return FALSE;
    }
    Queue->Entries[(int)Queue->WriteIndex++] = Entry;
    ++Queue->Count;
    if (Queue->WriteIndex == Queue->Capacity) {
        Queue->WriteIndex = 0;
    }
    return TRUE;
}

/* 0x16060 */
ULONG
FrameQueueCount(
    _In_ PTSII_FRAME_QUEUE Queue
    )
{
    return Queue->Count;
}

/* 0x16080 */
VOID
FrameQueueReset(
    _Inout_ PTSII_FRAME_QUEUE Queue
    )
{
    Queue->WriteIndex = 0;
    Queue->ReadIndex = 0;
    Queue->Count = 0;
}

/* ------------------------------------------------------------------------------------------
 * Userland frame memory (0x1A910, 0x1AB30)
 * ---------------------------------------------------------------------------------------- */

/*
 * 0x1A910 -- allocates Size bytes of pages below 3 GB physical and maps them into system space
 * and into the current (opening) process.
 */
static NTSTATUS
TsiiAllocateUserFrame(
    _Out_ PVOID *UserVa,
    _Out_ PMDL *Mdl,
    _Out_ PVOID *KernelVa,
    _In_ SIZE_T Size
    )
{
    PHYSICAL_ADDRESS lowAddress;
    PHYSICAL_ADDRESS highAddress;
    PHYSICAL_ADDRESS skipBytes;
    SIZE_T byteCount;

    lowAddress.QuadPart = 0;
    highAddress.QuadPart = 0xBFFFFFFF;
    skipBytes.QuadPart = 0;
    *Mdl = MmAllocatePagesForMdl(lowAddress, highAddress, skipBytes, Size);
    if (*Mdl == NULL) {
        DbgPrint("MmAllocatePagesForMdl() failed\n");
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    byteCount = MmGetMdlByteCount(*Mdl);
    if (byteCount < Size) {
        DbgPrint("MmAllocatePagesForMdl() allocated less memory than we requested: req: 0x%08x allocated: 0x%08x\n",
                 Size, byteCount);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    /* MmGetSystemAddressForMdlSafe as the WDK 7600 macro expands it */
    if ((*Mdl)->MdlFlags & (MDL_MAPPED_TO_SYSTEM_VA | MDL_SOURCE_IS_NONPAGED_POOL)) {
        *KernelVa = (*Mdl)->MappedSystemVa;
    } else {
        *KernelVa = MmMapLockedPagesSpecifyCache(*Mdl, KernelMode, MmCached, NULL, FALSE, NormalPagePriority);
    }
    if (*KernelVa == NULL) {
        DbgPrint("Unable to get nonpaged kernel virtual address\n");
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    __try {
        *UserVa = MmMapLockedPagesSpecifyCache(*Mdl, UserMode, MmCached, NULL, FALSE, NormalPagePriority);
    } __except (TSII_EXCEPTION_FILTER_CODE_1) {
        DbgPrint("MmMapLockedPagesSpecifyCache()unable to map user address\n");
        MmFreePagesFromMdl(*Mdl);
        IoFreeMdl(*Mdl);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    if (*UserVa == NULL) {
        DbgPrint("MmMapLockedPagesSpecifyCache()unable to map user address\n");
        MmFreePagesFromMdl(*Mdl);
        IoFreeMdl(*Mdl);
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    return STATUS_SUCCESS;
}

/* 0x1AB30 */
static NTSTATUS
TsiiFreeUserFrame(
    _In_opt_ PMDL Mdl,
    _In_ PVOID UserVa,
    _In_ PVOID KernelVa
    )
{
    if (Mdl == NULL) {
        return STATUS_UNSUCCESSFUL;
    }
    MmUnmapLockedPages(UserVa, Mdl);
    MmUnmapLockedPages(KernelVa, Mdl);
    MmFreePagesFromMdl(Mdl);
    IoFreeMdl(Mdl);
    return STATUS_SUCCESS;
}

/*
 * 0x16330 -- allocates the 30 userland frames and initialises their headers; the payload is
 * filled with the byte (index + 10).
 */
static NTSTATUS
TsiiAllocateUserFrames(VOID)
{
    TsiiUserFrameHeader header;
    UCHAR i;
    PUCHAR kernelVa;
    PVOID userVa;
    PUCHAR payload;
    PMDL mdl;
    SIZE_T payloadSize;
    NTSTATUS status;

    userVa = NULL;
    kernelVa = NULL;
    mdl = NULL;
    for (i = 0; i < TSII_USER_FRAME_COUNT; ++i) {
        status = TsiiAllocateUserFrame(&userVa, &mdl, (PVOID *)&kernelVa, TSII_USER_FRAME_ALLOC);
        if (status < 0) {
            DbgPrint("Unable to allocate userland frame buffer for idx: %d\n", i);
            return status;
        }
        gPdx->UserFrames[i].UserVa = userVa;
        gPdx->UserFrames[i].KernelVa = kernelVa;
        gPdx->UserFrames[i].Mdl = mdl;
        header.hostIndex = i;       /* the remaining header fields keep stack contents (original) */
        payload = kernelVa;
        header.videoSize = VIDEO_FRAME_SIZE;
        header.audioSize = AUDIO_FRAME_SIZE;
        header.dataSize = DATA_FRAME_SIZE;
        header.sapSize = SAP_AUDIO_FRAME_SIZE;
        memcpy(kernelVa, &header, sizeof(header));
        payload += sizeof(header);
        payloadSize = TSII_USER_FRAME_ALLOC - sizeof(header);
        memset(payload, i + 10, TSII_USER_FRAME_ALLOC - sizeof(header));
        UNREFERENCED_PARAMETER(payloadSize);
    }
    return STATUS_SUCCESS;
}

/* ------------------------------------------------------------------------------------------
 * Transmit thread (0x16950, 0x16A10, 0x170F0)
 * ---------------------------------------------------------------------------------------- */

static KSTART_ROUTINE BlenderXmitThreadProc;
static BOOLEAN BlenderSendRenderedFrame(VOID);
static VOID BlenderServePendingGet(VOID);
static VOID BlenderCompleteGet(WDFREQUEST Request);

/* 0x16950 */
static BOOLEAN
BlenderXmitThreadInit(VOID)
{
    OBJECT_ATTRIBUTES objectAttributes;
    NTSTATUS status;

    DbgPrint("BlenderXmitThreadInit()\n");
    InitializeObjectAttributes(&objectAttributes, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);
    status = PsCreateSystemThread(&gPdx->BlenderXmitThread, THREAD_ALL_ACCESS, &objectAttributes,
                                  NULL, NULL, BlenderXmitThreadProc, NULL);
    if (status == STATUS_SUCCESS) {
        return TRUE;
    }
    DbgPrint("Unable to create Blender Transmit Thread\n");
    return FALSE;
}

/*
 * 0x16A10 -- waits for a free kernel frame and a rendered frame together. ppcFFQSemaphore is
 * released 8 times here to account for the 8 frames DeviceAdd put on ppcFFQ. The thread never
 * calls PsTerminateSystemThread; it returns when BlenderShutdown is set.
 */
static VOID
BlenderXmitThreadProc(
    _In_ PVOID StartContext
    )
{
    PVOID objects[2];
    NTSTATUS status;
    LONGLONG timeout;

    UNREFERENCED_PARAMETER(StartContext);
    status = STATUS_SUCCESS;
    timeout = -50000000;            /* 5 s, prepared but the wait is infinite */
    UNREFERENCED_PARAMETER(timeout);
    objects[0] = &gPdx->ppcFFQSemaphore;
    objects[1] = &gPdx->RenderedSemaphore;
    gPdx->BlenderShutdown = FALSE;
    KeReleaseSemaphore(&gPdx->ppcFFQSemaphore, 0, TSII_KERNEL_FRAME_COUNT, FALSE);
    DbgPrint("BlenderXmitThreadProc()\n");
    do {
        status = KeWaitForMultipleObjects(2, objects, WaitAll, Executive, KernelMode, FALSE, NULL, NULL);
        if (status >= 0) {
            if (gPdx->BlenderShutdown) {
                return;
            }
            WdfSpinLockAcquire(gPdx->BlenderCloseLock);
            if (!BlenderSendRenderedFrame()) {
                DbgPrint("BlenderSendRenderedFrame() failed\n");
            }
            WdfSpinLockRelease(gPdx->BlenderCloseLock);
        } else {
            DbgPrint("KeWaitForMultipleObjects() failed: %d\n", status);
        }
    } while (!gPdx->BlenderShutdown);
}

/*
 * 0x170F0 BlenderSendRenderedFrame -- copies a rendered user frame into a free DMA frame and
 * sends it to the board (FRAME_OPCODE; dmaPtr = the frame's bus address).
 */
static BOOLEAN
BlenderSendRenderedFrame(VOID)
{
    LONGLONG lowPts;
    LONGLONG highPts;
    PTsiiUserFrame uFrame;
    PTsiiFrame kFrame;
    UCHAR kIndex;
    TsiiFrameMsg msg;
    UCHAR hostIndex;
    PUCHAR uFrameBytes;
    PTsiiFrame kFrameHeader;
    LONGLONG ptsDiff;

    uFrameBytes = NULL;
    WdfSpinLockAcquire(gPdx->ulRFQLock);
    if (FrameQueueCount(&gPdx->ulRFQ) == 0) {
        ++gPdx->dbg_emptyRFQCnt;
        DbgPrint("Should never happen BUT No Rendered Frames to send...\n");
        KeReleaseSemaphore(&gPdx->ppcFFQSemaphore, 0, 1, FALSE);
        WdfSpinLockRelease(gPdx->ulRFQLock);
        return FALSE;
    }
    uFrameBytes = (PUCHAR)FrameQueuePop(&gPdx->ulRFQ);
    WdfSpinLockRelease(gPdx->ulRFQLock);

    WdfSpinLockAcquire(gPdx->ppcFFQLock);
    if (FrameQueueCount(&gPdx->ppcFFQ) == 0) {
        ++gPdx->dbg_emptyFFQCnt;
        DbgPrint("Should never happen BUT No free DMA Frames...\n");
        /* the rendered frame goes back to the *free* user queue (original) */
        WdfSpinLockAcquire(gPdx->ulFFQLock);
        FrameQueuePush(&gPdx->ulFFQ, uFrameBytes);
        WdfSpinLockRelease(gPdx->ulFFQLock);
        WdfSpinLockRelease(gPdx->ppcFFQLock);
        return FALSE;
    }
    kFrame = (PTsiiFrame)FrameQueuePop(&gPdx->ppcFFQ);
    WdfSpinLockRelease(gPdx->ppcFFQLock);

    if (uFrameBytes == NULL || kFrame == NULL) {
        if (uFrameBytes == NULL) {
            ++gPdx->dbg_uFrameNullCnt;
        }
        if (kFrame == NULL) {
            ++gPdx->dbg_kFrameNullCnt;
        }
        DbgPrint("Invalid userland/kernel Frame\n");
        return FALSE;
    }

    kIndex = (UCHAR)kFrame->header.user.hostIndex;
    uFrame = (PTsiiUserFrame)uFrameBytes;
    kFrameHeader = kFrame;
    memcpy(&kFrame->header.user, &uFrame->header, sizeof(TsiiUserFrameHeader));
    memcpy(kFrame->video, uFrame->video, VIDEO_FRAME_SIZE);
    memcpy(kFrame->audio, uFrame->audio, AUDIO_FRAME_SIZE);
    memcpy(kFrame->data, uFrame->data, DATA_FRAME_SIZE);
    memcpy(kFrame->sap, uFrame->sap, SAP_AUDIO_FRAME_SIZE);
    if (kFrame->header.user.pts27 <= gPdx->PrevPts) {
        lowPts = kFrameHeader->header.user.pts27;
        highPts = gPdx->PrevPts;
    } else {
        lowPts = gPdx->PrevPts;
        highPts = kFrameHeader->header.user.pts27;
    }
    ptsDiff = highPts - lowPts;
    if (highPts - lowPts > 910900) {        /* > 1 frame at 27 MHz (900900) + 10000 */
        DbgPrint("pts=%lld, prev pts=%lld, diff=%lld\n", kFrameHeader->header.user.pts27, gPdx->PrevPts,
                 highPts - lowPts);
    }
    gPdx->PrevPts = kFrameHeader->header.user.pts27;
    if (uFrame->header.hostIndex != (gPdx->PrevHostIndex + 1) % TSII_USER_FRAME_COUNT) {
        DbgPrint("uhp hostIndex=%d, prev hostIndex=%d\n", uFrame->header.hostIndex, gPdx->PrevHostIndex);
    }
    gPdx->PrevHostIndex = uFrame->header.hostIndex;
    kFrame->header.user.hostIndex = kIndex;
    hostIndex = kIndex;

    msg.hostIndex = hostIndex;
    msg.header.command = 0;
    msg.header.opcode = FRAME_OPCODE;
    msg.header.msgSize = sizeof(TsiiFrameMsg);
    msg.header.signature = MSG_SIGNATURE;
    msg.header.dmaPtr = kFrame->header.hostFrameKernelLogicalAddress;
    msg.header.dmaSize = TSII_FRAME_SIZE;
    WdfSpinLockAcquire(gPdx->MsgSendLock);
    if (!TsiiSendSharedMessage(&msg)) {
        ++gPdx->dbg_failedSendMessageCnt;
        DbgPrint("Failed to send Rendered Frame Message Cmd\n");
        WdfSpinLockAcquire(gPdx->ppcFFQLock);
        FrameQueuePush(&gPdx->ppcFFQ, kFrame);
        WdfSpinLockRelease(gPdx->ppcFFQLock);
        KeReleaseSemaphore(&gPdx->ppcFFQSemaphore, 0, 1, FALSE);
    }
    WdfSpinLockRelease(gPdx->MsgSendLock);

    WdfSpinLockAcquire(gPdx->ulFFQLock);
    FrameQueuePush(&gPdx->ulFFQ, uFrameBytes);
    WdfSpinLockRelease(gPdx->ulFFQLock);
    if (gPdx->PendingGetCount != 0) {
        if (gPdx->BoardReady) {
            BlenderServePendingGet();
            --gPdx->PendingGetCount;
        } else {
            DbgPrint("Can't service frame request because board is not ready\n");
        }
    }
    UNREFERENCED_PARAMETER(ptsDiff);
    return TRUE;
}

/* ------------------------------------------------------------------------------------------
 * Init / open / close (0x160B0, 0x162E0, 0x164F0, 0x16590)
 * ---------------------------------------------------------------------------------------- */

/*
 * 0x160B0 BlenderInit (from D0Entry). Returns the status of the last spin lock creation, or -2
 * when the transmit thread cannot be created.
 */
NTSTATUS
BlenderInit(VOID)
{
    NTSTATUS status;

    DbgPrint("BlenderInit()\n");
    if (WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->PendingQLock) < 0) {
        DbgPrint("Unable to create pendingQ spin lock\n");
    }
    if (WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->ulFFQLock) < 0) {
        DbgPrint("Unable to create ulFFQ spin lock\n");
    }
    if (WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->ulRFQLock) < 0) {
        DbgPrint("Unable to create ulRFQ spin lock\n");
    }
    if (WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->BlenderLock) < 0) {
        DbgPrint("Unable to create blender spin lock\n");
    }
    if (WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->BlenderShutdownLock) < 0) {
        DbgPrint("Unable to create blenderShutdown spin lock\n");
    }
    status = WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &gPdx->BlenderCloseLock);
    if (status < 0) {
        DbgPrint("Unable to create blenderClose  spin lock\n");
    }
    FrameQueueInit(&gPdx->ulFFQ, TSII_UL_QUEUE_CAPACITY, sizeof(PVOID));
    FrameQueueInit(&gPdx->ulRFQ, TSII_UL_QUEUE_CAPACITY, sizeof(PVOID));
    KeInitializeSemaphore(&gPdx->RenderedSemaphore, 0, TSII_USER_FRAME_COUNT);
    if (!BlenderXmitThreadInit()) {
        return (NTSTATUS)-2;
    }
    gPdx->PendingGetCount = 0;
    /* 48 kHz at 29.97 fps: 8008 samples per 5 frames */
    gPdx->AudioSamplesPattern[0] = 1602;
    gPdx->AudioSamplesPattern[1] = 1601;
    gPdx->AudioSamplesPattern[2] = 1602;
    gPdx->AudioSamplesPattern[3] = 1601;
    gPdx->AudioSamplesPattern[4] = 1602;
    gPdx->AudioSamplesIndex = 0;
    gPdx->BlenderStarted = FALSE;
    return status;
}

/* 0x162E0 BlenderOpen -- first open of \Blender (from TsiiEvtDeviceFileCreate) */
NTSTATUS
BlenderOpen(VOID)
{
    NTSTATUS status;

    status = TsiiAllocateUserFrames();
    if (status < 0) {
        return status;
    }
    gPdx->BlenderHandles = 0;
    gPdx->BlenderOpen = TRUE;
    return STATUS_SUCCESS;
}

/* 0x164F0 BlenderUninit (from D0Exit) */
VOID
BlenderUninit(VOID)
{
    if (gPdx->BlenderOpen) {
        BlenderClose(TRUE);
    }
    DbgPrint("Stopping Blender Xmit Thread...\n");
    WdfSpinLockAcquire(gPdx->BlenderShutdownLock);
    gPdx->BlenderShutdown = TRUE;
    WdfSpinLockRelease(gPdx->BlenderShutdownLock);
    DbgPrint("Uninitializing Frame Queues...\n");
    FrameQueueUninit(&gPdx->ulFFQ);
    FrameQueueUninit(&gPdx->ulRFQ);
}

/*
 * 0x16590 BlenderClose -- unless Force, waits (100 ms steps, up to 60) for the board to drain
 * the rendered frames; then resets both user queues and releases the 30 user frames.
 */
VOID
BlenderClose(
    _In_ BOOLEAN Force
    )
{
    ULONG rendered;
    int retryCnt;
    LARGE_INTEGER interval;
    int unused;
    NTSTATUS status;
    ULONG freeFrames;
    int i;

    rendered = 1;
    freeFrames = 1;
    unused = 0;
    retryCnt = 0;
    gPdx->BlenderOpen = FALSE;
    ++gPdx->dbg_blenderCloseCnt;
    DbgPrint("BlenderClose(%d)\n", Force);
    if (gPdx->BlenderStarted) {
        if (!Force) {
            while (freeFrames < 29 || rendered > 0) {
                interval.QuadPart = -1000000;
                KeDelayExecutionThread(KernelMode, FALSE, &interval);
                if (retryCnt == 60) {
                    DbgPrint("Re-Initializing Semaphore...\n");
                    ++gPdx->dbg_renderedSemReinitCnt;
                    KeInitializeSemaphore(&gPdx->RenderedSemaphore, 0, TSII_USER_FRAME_COUNT);
                    break;
                }
                DbgPrint("RetryCnt: %d\n", retryCnt++);
                WdfSpinLockAcquire(gPdx->BlenderCloseLock);
                rendered = FrameQueueCount(&gPdx->ulRFQ);
                freeFrames = FrameQueueCount(&gPdx->ulFFQ);
                WdfSpinLockRelease(gPdx->BlenderCloseLock);
            }
        }
        WdfSpinLockAcquire(gPdx->ulFFQLock);
        FrameQueueReset(&gPdx->ulFFQ);
        WdfSpinLockRelease(gPdx->ulFFQLock);
        WdfSpinLockAcquire(gPdx->ulRFQLock);
        FrameQueueReset(&gPdx->ulRFQ);
        WdfSpinLockRelease(gPdx->ulRFQLock);
        gPdx->BlenderStarted = FALSE;
    }
    for (i = 0; i < TSII_USER_FRAME_COUNT; ++i) {
        status = TsiiFreeUserFrame(gPdx->UserFrames[i].Mdl, gPdx->UserFrames[i].UserVa,
                                   gPdx->UserFrames[i].KernelVa);
        if (status < 0) {
            DbgPrint("Error unmapping userland buffer %d\n", i);
            break;
        }
    }
    UNREFERENCED_PARAMETER(unused);
    DbgPrint("Blender Closed\n");
}

/* ------------------------------------------------------------------------------------------
 * IOCTL handlers
 * ---------------------------------------------------------------------------------------- */

/* 0x16830 IOCTL_TSII_BLENDER_START -- puts all 30 user frames on ulFFQ */
VOID
BlenderStart(
    _In_ WDFREQUEST Request
    )
{
    int i;

    if (gPdx->BlenderOpen) {
        if (!gPdx->BlenderStarted) {
            WdfSpinLockAcquire(gPdx->ulFFQLock);
            for (i = 0; i < TSII_USER_FRAME_COUNT; ++i) {
                FrameQueuePush(&gPdx->ulFFQ, gPdx->UserFrames[i].KernelVa);
            }
            WdfSpinLockRelease(gPdx->ulFFQLock);
            gPdx->BlenderStarted = TRUE;
            WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        } else {
            DbgPrint("Blender already started, but return success anyway?\n");
            WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        }
    } else {
        DbgPrint("Blender not opened\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
    }
}

/* 0x176F0 -- audio samples for the next frame, in bytes per channel pair (samples * 8) */
static ULONG
BlenderNextAudioSize(VOID)
{
    ULONG size;

    size = 8 * gPdx->AudioSamplesPattern[gPdx->AudioSamplesIndex++];
    if (gPdx->AudioSamplesIndex >= 5) {
        gPdx->AudioSamplesIndex = 0;
    }
    return size;
}

/* 0x17770 -- adds Frames to a 30 fps drop-frame VITC */
ULONG
TsiiVitcAddFrames(
    _In_ ULONG Vitc,
    _In_ UCHAR Frames
    )
{
    UCHAR i;
    TSII_VITC *t;

    t = (TSII_VITC *)&Vitc;
    for (i = 0; i < Frames; ++i) {
        if (++t->frame == 30) {
            t->frame = 0;
            if (++t->second == 60) {
                t->second = 0;
                if (++t->minute == 60) {
                    t->minute = 0;
                    if (++t->hour == 24) {
                        t->hour = 0;
                    }
                }
                if (t->minute % 10 != 0) {
                    t->frame = 2;           /* drop frames 0 and 1 */
                }
            }
        }
    }
    return Vitc;
}

/* 0x176A0 -- advances and returns the render VITC */
static ULONG
BlenderNextVitc(VOID)
{
    ULONG vitc;

    vitc = TsiiVitcAddFrames(gPdx->BlenderVitc, 1);
    gPdx->BlenderVitc = vitc;
    return vitc;
}

/* 0x1AC00 -- milliseconds since the last PUT ("idleTime") */
ULONG
TsiiUpdateIdleTime(VOID)
{
    LARGE_INTEGER tickCount;
    ULONG nowMs;

    KeQueryTickCount(&tickCount);
    nowMs = (ULONG)(KeQueryTimeIncrement() * tickCount.QuadPart / 10000);
    gPdx->IdleTime = nowMs - gPdx->LastFrameTimeMs;
    gPdx->LastFrameTimeMs = nowMs;
    return nowMs;
}

/* 0x1AC80 -- milliseconds since the last GET ("roundTripRenderTime") */
ULONG
TsiiUpdateRoundTripTime(VOID)
{
    LARGE_INTEGER tickCount;
    ULONG nowMs;

    KeQueryTickCount(&tickCount);
    nowMs = (ULONG)(KeQueryTimeIncrement() * tickCount.QuadPart / 10000);
    gPdx->RoundTripRenderTime = nowMs - gPdx->LastFrameTimeMs;
    gPdx->LastFrameTimeMs = nowMs;
    return nowMs;
}

/*
 * 0x16CD0 -- completes a BLENDER_GET with a free user frame: {UCHAR handle; uFrame} (VideoGetParams
 * or VideoGetParams32). Information is 0 although the output buffer was written.
 */
static VOID
BlenderCompleteGet(
    _In_ WDFREQUEST Request
    )
{
    PVOID outBuffer;
    UCHAR index;
    size_t length;
    BOOLEAN isFrom32BitProcess;
    PTsiiUserFrame uFrame;
    NTSTATUS status;
    PVOID buffer;
    ULONG vitc;
    size_t minimumSize;

    uFrame = NULL;
    isFrom32BitProcess = WdfRequestIsFrom32BitProcess(Request);
    if (isFrom32BitProcess) {
        minimumSize = sizeof(VideoGetParams32);
    } else {
        minimumSize = sizeof(VideoGetParams);
    }
    status = WdfRequestRetrieveOutputBuffer(Request, minimumSize, &buffer, &length);
    if (status < 0) {
        DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    WdfSpinLockAcquire(gPdx->ulFFQLock);
    uFrame = (PTsiiUserFrame)FrameQueuePop(&gPdx->ulFFQ);
    WdfSpinLockRelease(gPdx->ulFFQLock);
    if (uFrame == NULL) {
        DbgPrint("Null tsiiUserFrame!\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    WdfSpinLockAcquire(gPdx->BlenderLock);
    uFrame->header.audioSize = BlenderNextAudioSize();
    uFrame->header.sapSize = uFrame->header.audioSize;
    vitc = BlenderNextVitc();
    *(PULONG)&uFrame->header.vitc = vitc;
    WdfSpinLockRelease(gPdx->BlenderLock);
    outBuffer = buffer;
    index = (UCHAR)uFrame->header.hostIndex;
    if (isFrom32BitProcess) {
        ((VideoGetParams32 *)outBuffer)->handle = index;
        ((VideoGetParams32 *)outBuffer)->uFrame = (TsiiUserFrame * POINTER_32)gPdx->UserFrames[index].UserVa;
    } else {
        ((PVideoGetParams)outBuffer)->handle = index;
        ((PVideoGetParams)outBuffer)->uFrame = (PTsiiUserFrame)gPdx->UserFrames[index].UserVa;
    }
    WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
    TsiiUpdateIdleTime();
}

/* 0x16ED0 -- completes one GET parked on pendingQueue */
static VOID
BlenderServePendingGet(VOID)
{
    WDFREQUEST request;
    NTSTATUS status;

    WdfSpinLockAcquire(gPdx->PendingQLock);
    status = TsiiRetrieveRequest(gPdx->pendingQueue, IOCTL_TSII_BLENDER_GET, &request);
    WdfSpinLockRelease(gPdx->PendingQLock);
    if (status >= 0) {
        BlenderCompleteGet(request);
    } else {
        DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
    }
}

/*
 * 0x16B50 IOCTL_TSII_BLENDER_GET
 * The "not open" and "not control" checks complete the request but do not return (original):
 * processing continues with an already completed request.
 */
VOID
BlenderGet(
    _In_ WDFREQUEST Request
    )
{
    BOOLEAN empty;

    if (!gPdx->BlenderOpen) {
        DbgPrint("Blender must be opened first\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
    }
    if (TsiiCheckPermission(Request, TsiiPermissionControl) < 0) {
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
    }
    WdfSpinLockAcquire(gPdx->ulFFQLock);
    empty = FrameQueueIsEmpty(&gPdx->ulFFQ);
    WdfSpinLockRelease(gPdx->ulFFQLock);
    if (empty) {
        WdfSpinLockAcquire(gPdx->PendingQLock);
        if (WdfRequestForwardToIoQueue(Request, gPdx->pendingQueue) < 0) {
            DbgPrint("Unable to enqueue request onto PendingQueue\n");
            WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
            WdfSpinLockRelease(gPdx->PendingQLock);
        } else {
            ++gPdx->PendingGetCount;
            WdfSpinLockRelease(gPdx->PendingQLock);
        }
    } else {
        BlenderCompleteGet(Request);
    }
}

/*
 * 0x16F50 IOCTL_TSII_BLENDER_PUT -- input: UCHAR frame handle. The range check accepts 30
 * (one past the last frame), as in the original.
 */
VOID
BlenderPut(
    _In_ WDFREQUEST Request
    )
{
    UCHAR handle;
    size_t length;
    PVOID inBuffer;
    PVOID kFrame;
    NTSTATUS status;
    PVOID buffer;

    if (!gPdx->BlenderOpen) {
        DbgPrint("Blender must be opened first\n");
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = TsiiCheckPermission(Request, TsiiPermissionControl);
    if (status < 0) {
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = WdfRequestRetrieveInputBuffer(Request, 1, &buffer, &length);
    if (status < 0) {
        DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    TsiiUpdateRoundTripTime();
    inBuffer = buffer;
    handle = *(PUCHAR)buffer;
    if (*(PUCHAR)buffer > TSII_USER_FRAME_COUNT) {
        DbgPrint("Frame Handle: Out of range: %d\n", handle);
        WdfRequestCompleteWithInformation(Request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    kFrame = gPdx->UserFrames[handle].KernelVa;
    WdfSpinLockAcquire(gPdx->ulRFQLock);
    FrameQueuePush(&gPdx->ulRFQ, kFrame);
    WdfSpinLockRelease(gPdx->ulRFQLock);
    KeReleaseSemaphore(&gPdx->RenderedSemaphore, 0, 1, FALSE);
    WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
    BoardSignalPendingTimeCodes();
    UNREFERENCED_PARAMETER(inBuffer);
}

/* ------------------------------------------------------------------------------------------
 * Permissions (0x17830, 0x17970)
 * ---------------------------------------------------------------------------------------- */

/*
 * 0x17830 AddBlenderPermissions -- control access = the create asked for FILE_WRITE_DATA;
 * only one control handle at a time.
 */
NTSTATUS
AddBlenderPermissions(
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
        DbgPrint("Blender Control Access requested\n");
        if (gPdx->BlenderControl) {
            DbgPrint("Blender already granted Control access\n");
            return STATUS_UNSUCCESSFUL;
        }
        gPdx->BlenderControl = TRUE;
        context->Subdevice = TsiiSubdeviceBlender;
        context->Permission = TsiiPermissionControl;
        ++gPdx->BlenderHandles;
        DbgPrint("Blender Control Access granted\n");
    } else {
        DbgPrint("Blender Status Access granted\n");
        context->Subdevice = TsiiSubdeviceBlender;
        context->Permission = TsiiPermissionStatus;
        ++gPdx->BlenderHandles;
    }
    return STATUS_SUCCESS;
}

/* 0x17970 RemoveBlenderPermissions */
VOID
RemoveBlenderPermissions(
    _In_ WDFFILEOBJECT FileObject
    )
{
    PWDFFILEOBJECT_CONTEXT context;

    context = TsiiGetFileContext(FileObject);
    if (context->Subdevice != TsiiSubdeviceBlender) {
        DbgPrint("RemoveBlenderPermissions() invoked on wrong object!\n");
        return;
    }
    if (context->Permission == TsiiPermissionControl) {
        DbgPrint("Removing Blender Control Access\n");
        gPdx->BlenderControl = FALSE;
    } else {
        DbgPrint("Removing Blender Status Access\n");
    }
    --gPdx->BlenderHandles;
}
