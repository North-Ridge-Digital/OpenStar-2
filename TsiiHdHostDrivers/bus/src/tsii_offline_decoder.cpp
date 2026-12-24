/*
 * tsii_offline_decoder.cpp - the \OfflineDecoder sub-device, tsii_bus.sys 1.0.9 (The 3D Crew).
 *
 * IOCTL_TSII_DECODER_PUT_MPEG_PACKET (METHOD_IN_DIRECT; the data is the request's "output"
 * buffer, at most MPEG_FRAME_SIZE = 0x7FFE00 bytes) is parked on decoderQueue and a system thread
 * copies it into a free host frame (after the 512-byte TsiiFrameHeader) and sends
 * OFFLINE_DECODER_OPCODE / OFFLINE_DECODER_MPEG_SEND_CMD (TsiiFrameMsg, dmaPtr = the frame's bus
 * address, dmaSize = 8 MB) without ringing the doorbell. The card returns MPEG credits with
 * OFFLINE_DECODER_MPEG_CREDIT_CMD and the frame with BLENDER_FRAME_FREE_CMD.
 */
#include "tsii_precomp.h"

/* 0x13B60 OfflineDecoderOpen */
NTSTATUS OfflineDecoderOpen(VOID)
{
    DbgPrint("OfflineDecoder successfully opened\n");

    gPdx->permissionsTable.offlineDecoderRefCnt = 0;
    gPdx->offlineDecoder.opened = TRUE;

    return STATUS_SUCCESS;
}

/* 0x13BA0 OfflineDecoderPutMpegPacket - IOCTL_TSII_DECODER_PUT_MPEG_PACKET */
VOID OfflineDecoderPutMpegPacket(WDFREQUEST request)
{
    NTSTATUS status;

    if (!gPdx->offlineDecoder.opened)
    {
        DbgPrint("Offline Decoder must be opened first\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    if (!NT_SUCCESS(CheckPermissions(request, Control)))
    {
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    if (!NT_SUCCESS(WdfRequestForwardToIoQueue(request, gPdx->decoderQueue)))
    {
        DbgPrint("Unable to enqueue request onto DecoderQueue\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    if (!NT_SUCCESS(SpawnDecoderJob()))
    {
        DbgPrint("Unable to spawn decoder job!\n");

        status = TsiiGetPendingIoctlRequest(gPdx->decoderQueue, IOCTL_TSII_DECODER_PUT_MPEG_PACKET, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }

        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
}

/* 0x13CB0 SpawnDecoderJob */
NTSTATUS SpawnDecoderJob(VOID)
{
    NTSTATUS status;
    OBJECT_ATTRIBUTES threadObjAttrs;

    status = STATUS_SUCCESS;

    InitializeObjectAttributes(&threadObjAttrs, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);

    status = PsCreateSystemThread(&gPdx->board.decoderThread, THREAD_ALL_ACCESS, &threadObjAttrs,
                                  NULL, NULL, DecoderThreadProc, NULL);
    if (status != STATUS_SUCCESS)
    {
        DbgPrint("Unable to create Decoder Thread\n");
        return STATUS_SUCCESS;  /* original defect: the failure is reported as success */
    }

    return status;
}

/*
 * 0x13D40 DecoderThreadProc
 * One thread per MPEG chunk: waits for an MPEG credit and a free host frame, then sends the chunk.
 */
VOID DecoderThreadProc(PVOID pContext)
{
    NTSTATUS status;
    PVOID sems[2];
    WDFREQUEST request;
    PVOID buffer;
    size_t length;
    PMpegFrame mpegFrame;
    TsiiFrameMsg mpegMsg;

    UNREFERENCED_PARAMETER(pContext);

    status = STATUS_SUCCESS;

    sems[0] = &gPdx->mpegCreditSem;
    sems[1] = &gPdx->freeFrameSem;

    status = KeWaitForMultipleObjects(2, sems, WaitAll, Executive, KernelMode, FALSE, NULL, NULL);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("KeWaitForMultipleObjects() failed: %d\n", status);

        status = TsiiGetPendingIoctlRequest(gPdx->decoderQueue, IOCTL_TSII_DECODER_PUT_MPEG_PACKET, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            /* original defect: gives back a credit and a frame it never took */
            KeReleaseSemaphore(&gPdx->mpegCreditSem, 0, 1, FALSE);
            KeReleaseSemaphore(&gPdx->freeFrameSem, 0, 1, FALSE);
            goto Exit;
        }

        KeReleaseSemaphore(&gPdx->mpegCreditSem, 0, 1, FALSE);
        KeReleaseSemaphore(&gPdx->freeFrameSem, 0, 1, FALSE);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        goto Exit;
    }

    status = TsiiGetPendingIoctlRequest(gPdx->decoderQueue, IOCTL_TSII_DECODER_PUT_MPEG_PACKET, &request);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
        KeReleaseSemaphore(&gPdx->mpegCreditSem, 0, 1, FALSE);
        KeReleaseSemaphore(&gPdx->freeFrameSem, 0, 1, FALSE);
        goto Exit;
    }

    status = WdfRequestRetrieveOutputBuffer(request, 0, &buffer, &length);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
        KeReleaseSemaphore(&gPdx->mpegCreditSem, 0, 1, FALSE);
        KeReleaseSemaphore(&gPdx->freeFrameSem, 0, 1, FALSE);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;     /* original defect: returns from a system thread without PsTerminateSystemThread */
    }

    if (length > MPEG_FRAME_SIZE)
    {
        DbgPrint("MPEG Buffer too large! 0x%08x\n", length);
        KeReleaseSemaphore(&gPdx->mpegCreditSem, 0, 1, FALSE);
        KeReleaseSemaphore(&gPdx->freeFrameSem, 0, 1, FALSE);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    WdfSpinLockAcquire(gPdx->ppcFFQSpinLock);
    mpegFrame = (PMpegFrame)gPdx->ppcFreeFrameQueue.Read();
    WdfSpinLockRelease(gPdx->ppcFFQSpinLock);

    if (mpegFrame == NULL)
    {
        DbgPrint("Invalid kernel Frame\n");
        KeReleaseSemaphore(&gPdx->mpegCreditSem, 0, 1, FALSE);
        KeReleaseSemaphore(&gPdx->freeFrameSem, 0, 1, FALSE);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        goto Exit;
    }
    else
    {
        DbgPrint("mpegFrame: 0x%x mpegBuff: 0x%x ChunkSize: 0x%x\n", mpegFrame->mpeg, buffer, length);

        memcpy(mpegFrame->mpeg, buffer, length);
        mpegFrame->header.user.mpegSize = (UINT32)length;

        mpegMsg.hostIndex           = mpegFrame->header.user.hostIndex;
        mpegMsg.header.command      = OFFLINE_DECODER_MPEG_SEND_CMD;
        mpegMsg.header.opcode       = OFFLINE_DECODER_OPCODE;
        mpegMsg.header.msgSize      = sizeof(TsiiFrameMsg);
        mpegMsg.header.signature    = TSII_MSG_SIGNATURE_BE;
        mpegMsg.header.dmaPtr       = RtlUlongByteSwap(mpegFrame->header.hostFrameKernelLogicalAddress.LowPart);
        mpegMsg.header.dmaSize      = RtlUlongByteSwap(TSII_HOST_FRAME_STRIDE);
        /* original defect: boardIndex and reserved are sent uninitialised */

        WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
        if (!SendMessage(&mpegMsg.header))
        {
            WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
            DbgPrint("Failed to send Rendered Frame Message Cmd\n");
            KeReleaseSemaphore(&gPdx->mpegCreditSem, 0, 1, FALSE);
            KeReleaseSemaphore(&gPdx->freeFrameSem, 0, 1, FALSE);
            WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
            goto Exit;
        }
        else
        {
            WdfSpinLockRelease(gPdx->messaging.sendSpinLock);

            /* original defect: subtracts the byte length from the (UCHAR) credit count */
            gPdx->mpegCredits -= (UCHAR)length;

            WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
        }
    }

Exit:
    PsTerminateSystemThread(STATUS_SUCCESS);
}

/* 0x141A0 RequestOfflineDecoderPermissions */
NTSTATUS RequestOfflineDecoderPermissions(WDFREQUEST request, WDFFILEOBJECT fileObject)
{
    bool WriteAccess;
    PWDFFILEOBJECT_CONTEXT fileContext;

    WriteAccess = (IoGetCurrentIrpStackLocation(WdfRequestWdmGetIrp(request))->
                       Parameters.Create.SecurityContext->DesiredAccess & FILE_WRITE_DATA) != 0;

    fileContext = GetWdfFileContext(fileObject);

    if (WriteAccess)
    {
        DbgPrint("OfflineDecoder Control Access requested\n");

        if (gPdx->permissionsTable.offlineDecoder)
        {
            DbgPrint("OfflineDecoder already granted Control access\n");
            return STATUS_UNSUCCESSFUL;
        }

        gPdx->permissionsTable.offlineDecoder = true;
        fileContext->object = OfflineDecoder;
        fileContext->permissions = Control;
        DbgPrint("OfflineDecoder Control Access granted\n");
    }
    else
    {
        DbgPrint("OfflineDecoder Status Access granted\n");
        fileContext->object = OfflineDecoder;
        fileContext->permissions = Status;
    }

    gPdx->permissionsTable.offlineDecoderRefCnt++;

    return STATUS_SUCCESS;
}

/* 0x142A0 RemoveOfflineDecoderPermissions */
VOID RemoveOfflineDecoderPermissions(WDFFILEOBJECT fileObject)
{
    PWDFFILEOBJECT_CONTEXT fileContext;

    fileContext = GetWdfFileContext(fileObject);

    if (fileContext->object == OfflineDecoder)
    {
        if (fileContext->permissions == Control)
        {
            DbgPrint("Removing OfflineDecoder Control Access\n");
            gPdx->permissionsTable.offlineDecoder = false;
        }
        else
        {
            DbgPrint("Removing OfflineDecoder Status Access\n");
        }

        gPdx->permissionsTable.offlineDecoderRefCnt--;
    }
    else
    {
        DbgPrint("RemoveOfflineDecoderPermissions() invoked on wrong object!\n");
    }
}
