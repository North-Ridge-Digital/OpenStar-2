/*
 * tsii_configuration.cpp - config thread: board information, persistent configuration (key/value
 * pairs the card's PPC keeps in its flash), health-XML retrieval (tsii_encoder.sys 1.0.9).
 *
 * Authors: The 3D Crew (the in-house IntelliStar developer group, Atlanta). Reconstruction of
 * c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_encoder_driver_project\sys\tsii_configuration.cpp
 * from the 1.0.9 checked build and its PDB, functions in the original line order.
 *
 * Each IOCTL front end (tsii_encoder.cpp) moves its request to configQueue, stores the job in
 * encoder.currConfigOp and starts a system thread running ConfigThreadProc, which takes the
 * request back out of the queue by IOCTL code, does the job and completes it.
 * Messages sent: opcode CONFIG_OPCODE (10), command KVP_CMD (1) with cmd CFG_ADD/REMOVE/UPDATE/
 * INIT_CMD (0..3), and command CFG_DONE (4).
 */
#include "tsii_precomp.h"
#include "tsii_encoder_wdf.h"

/* 0x119A0 SpawnConfigJob */
NTSTATUS
SpawnConfigJob(
    ConfigOps op
    )
{
    OBJECT_ATTRIBUTES threadObjAttrs;

    InitializeObjectAttributes(&threadObjAttrs, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);
    gPdx->encoder.currConfigOp = op;
    /* original defect: the thread handle is never closed; a second job started before the
     * first thread has read currConfigOp overwrites it. */
    if (PsCreateSystemThread(&gPdx->encoder.configThread,
                             THREAD_ALL_ACCESS,
                             &threadObjAttrs,
                             NULL,
                             NULL,
                             ConfigThreadProc,
                             NULL) != STATUS_SUCCESS) {
        DbgPrint("Unable to create Config Thread\n");
    }
    return STATUS_SUCCESS;
}

/* 0x11A40 ReadBoardInfo -- the 32-byte board information block at byte 0x20 of the flash */
bool
ReadBoardInfo(
    unsigned char *pData
    )
{
    unsigned char *flashStartAddr;
    unsigned int flashLen;
    unsigned int ii;
    ULONG exceptionCode;

    flashStartAddr = (unsigned char *)gPdx->encoder.flashBaseAddress + BOARD_INFO_FLASH_OFFSET;
    flashLen = BOARD_INFO_LENGTH;
    __try {
        for (ii = 0; ii < flashLen; ii++) {
            *pData++ = READ_REGISTER_UCHAR(flashStartAddr++);
        }
    }
    __except (TSII_EXCEPTION_FILTER_CODE_IS_1(exceptionCode)) {   /* original defect, see precomp */
        DbgPrint("Memory write exception: %d\n", exceptionCode);
        return false;
    }
    return true;
}

/* 0x11B40 AddConfiguration -- KVP_CMD / CFG_ADD_CMD */
VOID
AddConfiguration(
    PKeyValueParams kv
    )
{
    TsiiKeyValueParams msg;
    char key[262];                      /* sizes as the PDB declares them */
    char kLen;
    char vLen;
    char value[260];

    /* original defect: kLen/vLen are signed chars, lengths >= 128 become negative memcpy sizes */
    memcpy(key, kv->key, kv->kLen);
    kLen = kv->kLen;
    *(key + kLen) = 0;            /* written as key[kLen] = 0 originally; pointer form avoids v143 /GS range check */
    memcpy(value, kv->value, kv->vLen);
    vLen = kv->vLen;
    *(value + vLen) = 0;
    DbgPrint("Add key: %s value: %s\n", key, value);

    msg.header.command = KVP_CMD;
    msg.header.opcode = CONFIG_OPCODE;
    msg.header.msgSize = sizeof(TsiiKeyValueParams);
    msg.header.signature = TSII_MSG_SIGNATURE_SWAPPED;
    msg.header.dmaPtr = 0;
    msg.header.dmaSize = 0;
    msg.cmd = CFG_ADD_CMD;
    msg.kLen = kLen;
    memcpy(msg.key, key, kLen);
    msg.vLen = vLen;
    memcpy(msg.value, value, vLen);
    msg.continuation = CONTINUATION_NONE;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg.header);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
}

/* 0x11CD0 RemoveConfiguration -- KVP_CMD / CFG_REMOVE_CMD */
VOID
RemoveConfiguration(
    PKeyValueParams kv
    )
{
    TsiiKeyValueParams msg;
    char key[262];
    char kLen;
    char vLen;
    char value[260];

    memcpy(key, kv->key, kv->kLen);
    kLen = kv->kLen;
    *(key + kLen) = 0;            /* written as key[kLen] = 0 originally; pointer form avoids v143 /GS range check */
    memcpy(value, kv->value, kv->vLen);
    vLen = kv->vLen;
    *(value + vLen) = 0;
    DbgPrint("Remove key: %s value: %s\n", key, value);

    msg.header.command = KVP_CMD;
    msg.header.opcode = CONFIG_OPCODE;
    msg.header.msgSize = sizeof(TsiiKeyValueParams);
    msg.header.signature = TSII_MSG_SIGNATURE_SWAPPED;
    msg.header.dmaPtr = 0;
    msg.header.dmaSize = 0;
    msg.cmd = CFG_REMOVE_CMD;
    msg.kLen = kLen;
    memcpy(msg.key, key, kLen);
    msg.vLen = vLen;
    memcpy(msg.value, value, vLen);
    msg.continuation = CONTINUATION_NONE;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg.header);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
}

/* 0x11E60 UpdateConfiguration -- KVP_CMD / CFG_UPDATE_CMD */
VOID
UpdateConfiguration(
    PKeyValueParams kv
    )
{
    TsiiKeyValueParams msg;
    char key[262];
    char kLen;
    char vLen;
    char value[260];

    memcpy(key, kv->key, kv->kLen);
    kLen = kv->kLen;
    *(key + kLen) = 0;            /* written as key[kLen] = 0 originally; pointer form avoids v143 /GS range check */
    memcpy(value, kv->value, kv->vLen);
    vLen = kv->vLen;
    *(value + vLen) = 0;
    DbgPrint("Update key: %s value: %s\n", key, value);

    msg.header.command = KVP_CMD;
    msg.header.opcode = CONFIG_OPCODE;
    msg.header.msgSize = sizeof(TsiiKeyValueParams);
    msg.header.signature = TSII_MSG_SIGNATURE_SWAPPED;
    msg.header.dmaPtr = 0;
    msg.header.dmaSize = 0;
    msg.cmd = CFG_UPDATE_CMD;
    msg.kLen = kLen;
    memcpy(msg.key, key, kLen);
    msg.vLen = vLen;
    memcpy(msg.value, value, vLen);
    msg.continuation = CONTINUATION_NONE;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg.header);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
}

/* 0x11FF0 InitConfiguration -- KVP_CMD / CFG_INIT_CMD */
VOID
InitConfiguration(
    PKeyValueParams kv
    )
{
    TsiiKeyValueParams msg;
    char key[262];
    char kLen;
    char vLen;
    char value[260];

    memcpy(key, kv->key, kv->kLen);
    kLen = kv->kLen;
    *(key + kLen) = 0;            /* written as key[kLen] = 0 originally; pointer form avoids v143 /GS range check */
    memcpy(value, kv->value, kv->vLen);
    vLen = kv->vLen;
    *(value + vLen) = 0;
    DbgPrint("Init key: %s value: %s\n", key, value);

    msg.header.command = KVP_CMD;
    msg.header.opcode = CONFIG_OPCODE;
    msg.header.msgSize = sizeof(TsiiKeyValueParams);
    msg.header.signature = TSII_MSG_SIGNATURE_SWAPPED;
    msg.header.dmaPtr = 0;
    msg.header.dmaSize = 0;
    msg.cmd = CFG_INIT_CMD;
    msg.kLen = kLen;
    memcpy(msg.key, key, kLen);
    msg.vLen = vLen;
    memcpy(msg.value, value, vLen);
    msg.continuation = CONTINUATION_NONE;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg.header);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
}

/* 0x12180 CompleteConfiguration -- CONFIG_OPCODE / CFG_DONE: end of a key/value sequence */
VOID
CompleteConfiguration(VOID)
{
    TsiiMsgHeader msg;

    DbgPrint("CompleteConfiguration()\n");
    msg.command = CFG_DONE;
    msg.opcode = CONFIG_OPCODE;
    msg.msgSize = sizeof(TsiiMsgHeader);
    msg.signature = TSII_MSG_SIGNATURE_SWAPPED;
    msg.dmaPtr = 0;
    msg.dmaSize = 0;
    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
}

/*
 * 0x121F0 ConfigThreadProc -- one job per thread (encoder.currConfigOp). None of the jobs rings
 * the doorbell itself (the IOCTL dispatcher rang it already, see there).
 */
VOID
ConfigThreadProc(
    PVOID pContext
    )
{
    NTSTATUS status;
    ULONG returnLen;
    ULONG minHealthLen;                 /* INFERRED name: [ebp-38h], always 0 */
    WDFREQUEST request;
    PVOID iBuff;
    BOOLEAN gotRequest;
    size_t iLen;
    PKeyValueParams kvp;
    PUCHAR outputBuffer;
    BOOLEAN initHealth;
    PVOID oBuff;
    size_t oLen;
    int buffSize;
    bool boardInfoRead;

    UNREFERENCED_PARAMETER(pContext);

    status = STATUS_SUCCESS;
    gotRequest = FALSE;
    initHealth = FALSE;
    minHealthLen = 0;
    returnLen = 0;

    if (gPdx->encoder.currConfigOp == CFGINFO) {
        DbgPrint("Get Board Info\n");
        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_GET_BOARD_INFO, &request);
        if (!NT_SUCCESS(status)) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;     /* original defect: returns without PsTerminateSystemThread */
        }
        gotRequest = TRUE;
        status = WdfRequestRetrieveOutputBuffer(request, 0, &oBuff, &oLen);
        if (!NT_SUCCESS(status)) {
            DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        } else {
            /* original defect: minimum size 0 -- the 32 bytes are written to whatever buffer
             * the caller gave, however short */
            outputBuffer = (PUCHAR)oBuff;
            boardInfoRead = ReadBoardInfo(outputBuffer);
            if (!boardInfoRead) {
                DbgPrint("Error Reading Board Info: %d\n", boardInfoRead);
                status = STATUS_UNSUCCESSFUL;
            } else {
                status = STATUS_SUCCESS;    /* original defect: Information stays 0 */
            }
        }
    } else if (gPdx->encoder.currConfigOp == CFGADD) {
        DbgPrint("Config Add\n");
        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_CFG_ADD, &request);
        if (!NT_SUCCESS(status)) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;
        status = WdfRequestRetrieveInputBuffer(request, sizeof(KeyValueParams), &iBuff, &iLen);
        if (!NT_SUCCESS(status)) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        } else {
            kvp = (PKeyValueParams)iBuff;
            AddConfiguration(kvp);
            status = STATUS_SUCCESS;
        }
    } else if (gPdx->encoder.currConfigOp == CFGREMOVE) {
        DbgPrint("Remove Configuration\n");
        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_CFG_REMOVE, &request);
        if (!NT_SUCCESS(status)) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;
        status = WdfRequestRetrieveInputBuffer(request, sizeof(KeyValueParams), &iBuff, &iLen);
        if (!NT_SUCCESS(status)) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        } else {
            kvp = (PKeyValueParams)iBuff;
            RemoveConfiguration(kvp);
            status = STATUS_SUCCESS;
        }
    } else if (gPdx->encoder.currConfigOp == CFGUPDATE) {
        DbgPrint("Update Configuration\n");
        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_CFG_UPDATE, &request);
        if (!NT_SUCCESS(status)) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;
        status = WdfRequestRetrieveInputBuffer(request, sizeof(KeyValueParams), &iBuff, &iLen);
        if (!NT_SUCCESS(status)) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        } else {
            kvp = (PKeyValueParams)iBuff;
            UpdateConfiguration(kvp);
            status = STATUS_SUCCESS;
        }
    } else if (gPdx->encoder.currConfigOp == CFGINIT) {
        DbgPrint("Remove Configuration\n");     /* sic: copy of the CFGREMOVE text */
        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_CFG_INIT, &request);
        if (!NT_SUCCESS(status)) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;
        status = WdfRequestRetrieveInputBuffer(request, sizeof(KeyValueParams), &iBuff, &iLen);
        if (!NT_SUCCESS(status)) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        } else {
            kvp = (PKeyValueParams)iBuff;
            InitConfiguration(kvp);
            status = STATUS_SUCCESS;
        }
    } else if (gPdx->encoder.currConfigOp == CFGDONE) {
        DbgPrint("Completing Configuration\n");
        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_CFG_DONE, &request);
        if (!NT_SUCCESS(status)) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;
        CompleteConfiguration();
        status = STATUS_SUCCESS;
    } else if (gPdx->encoder.currConfigOp == HEALTHINFO) {
        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_GET_HEALTH, &request);
        if (!NT_SUCCESS(status)) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;
        status = WdfRequestRetrieveOutputBuffer(request, minHealthLen, &oBuff, &oLen);
        if (!NT_SUCCESS(status)) {
            DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        } else {
            /* original defect: copies the whole XML (up to 16 KB) without comparing it with the
             * output buffer length */
            outputBuffer = (PUCHAR)oBuff;
            WdfSpinLockAcquire(gPdx->healthInfo.dpcSpinLock);
            FinalizeHealthBuffer();
            gPdx->healthInfo.infoBuffer.NullTerminate();
            buffSize = gPdx->healthInfo.infoBuffer.Size();
            gPdx->healthInfo.infoBuffer.Read((char *)outputBuffer, buffSize);
            oLen = buffSize;
            returnLen = (ULONG)oLen;
            WdfSpinLockRelease(gPdx->healthInfo.dpcSpinLock);
            initHealth = TRUE;
            status = STATUS_SUCCESS;
        }
    }

CompleteRequest:
    if (gotRequest) {
        WdfRequestCompleteWithInformation(request, status, returnLen);
    }
    if (initHealth) {
        InitHealthBuffer();
    }
    PsTerminateSystemThread(STATUS_SUCCESS);
}

/* 0x12780 SignalHealthEvent -- completes every request parked by LISTEN_FOR_HEALTH_EVENTS */
VOID
SignalHealthEvent(VOID)
{
    NTSTATUS status;
    BOOLEAN done;
    WDFREQUEST request;

    if (gPdx->encoder.opened) {
        done = FALSE;
        while (!done) {
            status = WdfIoQueueRetrieveNextRequest(gPdx->healthPendingQueue, &request);
            if (!NT_SUCCESS(status)) {
                done = TRUE;
            } else {
                DbgPrint("Encoder Signal Health Event Fired!\n");
                WdfRequestCompleteWithInformation(request, status, 0);
            }
        }
    }
}
