/*
 * tsii_configuration.cpp - persistent configuration and health report jobs, tsii_bus.sys 1.0.9
 * (The 3D Crew).
 *
 * IOCTL_TSII_CFG_ADD/REMOVE/UPDATE/INIT carry a KeyValueParams; each becomes one
 * CONFIG_OPCODE / KVP_CMD message (TsiiKeyValueStruct, 532 bytes, cmd = CFG_ADD_CMD..CFG_INIT_CMD)
 * to the PPC's board config manager. IOCTL_TSII_CFG_DONE sends CONFIG_OPCODE / CFG_DONE, which
 * makes the PPC write the set to the PERSISTENT CONFIG flash region. None of these ring the doorbell.
 * IOCTL_TSII_GET_BOARD_INFO (CFGINFO) and IOCTL_TSII_GET_HEALTH (HEALTHINFO) are answered locally.
 */
#include "tsii_precomp.h"

/* 0x19440 SpawnConfigJob */
NTSTATUS SpawnConfigJob(ConfigOps op)
{
    NTSTATUS status;
    OBJECT_ATTRIBUTES threadObjAttrs;

    status = STATUS_SUCCESS;

    InitializeObjectAttributes(&threadObjAttrs, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);

    gPdx->board.currConfigOp = op;

    status = PsCreateSystemThread(&gPdx->board.configThread, THREAD_ALL_ACCESS, &threadObjAttrs,
                                  NULL, NULL, ConfigThreadProc, NULL);
    if (status != STATUS_SUCCESS)
    {
        DbgPrint("Unable to create Config Thread\n");
        return STATUS_SUCCESS;  /* original defect: the failure is reported as success */
    }

    return status;
}

/* 0x194E0 AddConfiguration */
VOID AddConfiguration(PKeyValueParams kv)
{
    char key[256];
    char kLen;
    char vLen;
    char value[256];
    TsiiKeyValueParams msg;

    memcpy(key, kv->key, kv->kLen);
    kLen = kv->kLen;
    key[kLen] = '\0';

    memcpy(value, kv->value, kv->vLen);
    vLen = kv->vLen;
    value[vLen] = '\0';

    DbgPrint("Add key: %s value: %s\n", key, value);

    msg.header.command      = KVP_CMD;
    msg.header.opcode       = CONFIG_OPCODE;
    msg.header.msgSize      = sizeof(TsiiKeyValueParams);
    msg.header.signature    = TSII_MSG_SIGNATURE_BE;
    msg.header.dmaPtr       = 0;
    msg.header.dmaSize      = 0;
    msg.cmd                 = CFG_ADD_CMD;
    msg.kLen                = kLen;
    memcpy(msg.key, key, kLen);
    msg.vLen                = vLen;
    memcpy(msg.value, value, vLen);
    msg.continuation        = CONTINUATION_NONE;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg.header);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
}

/* 0x19670 RemoveConfiguration */
VOID RemoveConfiguration(PKeyValueParams kv)
{
    char key[256];
    char kLen;
    char vLen;
    char value[256];
    TsiiKeyValueParams msg;

    memcpy(key, kv->key, kv->kLen);
    kLen = kv->kLen;
    key[kLen] = '\0';

    memcpy(value, kv->value, kv->vLen);
    vLen = kv->vLen;
    value[vLen] = '\0';

    DbgPrint("Remove key: %s value: %s\n", key, value);

    msg.header.command      = KVP_CMD;
    msg.header.opcode       = CONFIG_OPCODE;
    msg.header.msgSize      = sizeof(TsiiKeyValueParams);
    msg.header.signature    = TSII_MSG_SIGNATURE_BE;
    msg.header.dmaPtr       = 0;
    msg.header.dmaSize      = 0;
    msg.cmd                 = CFG_REMOVE_CMD;
    msg.kLen                = kLen;
    memcpy(msg.key, key, kLen);
    msg.vLen                = vLen;
    memcpy(msg.value, value, vLen);
    msg.continuation        = CONTINUATION_NONE;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg.header);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
}

/* 0x19800 UpdateConfiguration */
VOID UpdateConfiguration(PKeyValueParams kv)
{
    char key[256];
    char kLen;
    char vLen;
    char value[256];
    TsiiKeyValueParams msg;

    memcpy(key, kv->key, kv->kLen);
    kLen = kv->kLen;
    key[kLen] = '\0';

    memcpy(value, kv->value, kv->vLen);
    vLen = kv->vLen;
    value[vLen] = '\0';

    DbgPrint("Update key: %s value: %s\n", key, value);

    msg.header.command      = KVP_CMD;
    msg.header.opcode       = CONFIG_OPCODE;
    msg.header.msgSize      = sizeof(TsiiKeyValueParams);
    msg.header.signature    = TSII_MSG_SIGNATURE_BE;
    msg.header.dmaPtr       = 0;
    msg.header.dmaSize      = 0;
    msg.cmd                 = CFG_UPDATE_CMD;
    msg.kLen                = kLen;
    memcpy(msg.key, key, kLen);
    msg.vLen                = vLen;
    memcpy(msg.value, value, vLen);
    msg.continuation        = CONTINUATION_NONE;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg.header);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
}

/* 0x19990 InitConfiguration */
VOID InitConfiguration(PKeyValueParams kv)
{
    char key[256];
    char kLen;
    char vLen;
    char value[256];
    TsiiKeyValueParams msg;

    memcpy(key, kv->key, kv->kLen);
    kLen = kv->kLen;
    key[kLen] = '\0';

    memcpy(value, kv->value, kv->vLen);
    vLen = kv->vLen;
    value[vLen] = '\0';

    DbgPrint("Init key: %s value: %s\n", key, value);

    msg.header.command      = KVP_CMD;
    msg.header.opcode       = CONFIG_OPCODE;
    msg.header.msgSize      = sizeof(TsiiKeyValueParams);
    msg.header.signature    = TSII_MSG_SIGNATURE_BE;
    msg.header.dmaPtr       = 0;
    msg.header.dmaSize      = 0;
    msg.cmd                 = CFG_INIT_CMD;
    msg.kLen                = kLen;
    memcpy(msg.key, key, kLen);
    msg.vLen                = vLen;
    memcpy(msg.value, value, vLen);
    msg.continuation        = CONTINUATION_NONE;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg.header);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
}

/* 0x19B20 CompleteConfiguration */
VOID CompleteConfiguration(VOID)
{
    TsiiMsgHeader msg;

    DbgPrint("CompleteConfiguration()\n");

    msg.command     = CFG_DONE;
    msg.opcode      = CONFIG_OPCODE;
    msg.msgSize     = sizeof(TsiiMsgHeader);
    msg.signature   = TSII_MSG_SIGNATURE_BE;
    msg.dmaPtr      = 0;
    msg.dmaSize     = 0;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
}

/*
 * 0x19BA0 ConfigThreadProc
 * Takes the request for board.currConfigOp back off configQueue and serves it.
 */
VOID ConfigThreadProc(PVOID pContext)
{
    NTSTATUS status;
    UCHAR gotRequest;
    UCHAR initHealth;
    size_t dontCare;
    size_t returnLen;
    WDFREQUEST request;
    PVOID iBuff;
    size_t iLen;
    PKeyValueParams kvp;
    PUCHAR outputBuffer;
    PVOID oBuff;
    size_t oLen;
    bool rc;
    int buffSize;

    UNREFERENCED_PARAMETER(pContext);

    status = STATUS_SUCCESS;
    gotRequest = FALSE;
    initHealth = FALSE;
    dontCare = 0;
    returnLen = 0;

    if (gPdx->board.currConfigOp == CFGINFO)
    {
        DbgPrint("Get Board Info\n");

        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_GET_BOARD_INFO, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;     /* original defect: returns from a system thread without PsTerminateSystemThread */
        }
        gotRequest = TRUE;

        status = WdfRequestRetrieveOutputBuffer(request, 0, &oBuff, &oLen);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        }
        else
        {
            outputBuffer = (PUCHAR)oBuff;
            rc = FlashReadBoardInfo(outputBuffer);
            if (!rc)
            {
                DbgPrint("Error Reading Board Info: %d\n", rc);
                status = STATUS_UNSUCCESSFUL;
            }
            else
            {
                status = STATUS_SUCCESS;
            }
        }
    }
    else if (gPdx->board.currConfigOp == CFGADD)
    {
        DbgPrint("Config Add\n");

        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_CFG_ADD, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;

        status = WdfRequestRetrieveInputBuffer(request, sizeof(KeyValueParams), &iBuff, &iLen);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        }
        else
        {
            kvp = (PKeyValueParams)iBuff;
            AddConfiguration(kvp);
            status = STATUS_SUCCESS;
        }
    }
    else if (gPdx->board.currConfigOp == CFGREMOVE)
    {
        DbgPrint("Remove Configuration\n");

        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_CFG_REMOVE, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;

        status = WdfRequestRetrieveInputBuffer(request, sizeof(KeyValueParams), &iBuff, &iLen);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        }
        else
        {
            kvp = (PKeyValueParams)iBuff;
            RemoveConfiguration(kvp);
            status = STATUS_SUCCESS;
        }
    }
    else if (gPdx->board.currConfigOp == CFGUPDATE)
    {
        DbgPrint("Update Configuration\n");

        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_CFG_UPDATE, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;

        status = WdfRequestRetrieveInputBuffer(request, sizeof(KeyValueParams), &iBuff, &iLen);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        }
        else
        {
            kvp = (PKeyValueParams)iBuff;
            UpdateConfiguration(kvp);
            status = STATUS_SUCCESS;
        }
    }
    else if (gPdx->board.currConfigOp == CFGINIT)
    {
        DbgPrint("Remove Configuration\n");     /* original defect: copy-paste message for CFGINIT */

        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_CFG_INIT, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;

        status = WdfRequestRetrieveInputBuffer(request, sizeof(KeyValueParams), &iBuff, &iLen);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        }
        else
        {
            kvp = (PKeyValueParams)iBuff;
            InitConfiguration(kvp);
            status = STATUS_SUCCESS;
        }
    }
    else if (gPdx->board.currConfigOp == CFGDONE)
    {
        DbgPrint("Completing Configuration\n");

        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_CFG_DONE, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;

        CompleteConfiguration();
        status = STATUS_SUCCESS;
    }
    else if (gPdx->board.currConfigOp == HEALTHINFO)
    {
        DbgPrint("Get Health Info\n");

        status = TsiiGetPendingIoctlRequest(gPdx->configQueue, IOCTL_TSII_GET_HEALTH, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;

        status = WdfRequestRetrieveOutputBuffer(request, dontCare, &oBuff, &oLen);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        }
        else
        {
            outputBuffer = (PUCHAR)oBuff;

            WdfSpinLockAcquire(gPdx->healthInfo.dpcSpinLock);
            FinalizeHealthBuffer();
            gPdx->healthInfo.infoBuffer.NullTerminate();
            buffSize = gPdx->healthInfo.infoBuffer.Size();
            gPdx->healthInfo.infoBuffer.Read((char *)outputBuffer, buffSize);
            oLen = buffSize;
            returnLen = oLen;
            WdfSpinLockRelease(gPdx->healthInfo.dpcSpinLock);

            initHealth = TRUE;
            status = STATUS_SUCCESS;
        }
    }

CompleteRequest:
    if (gotRequest)
    {
        /* original defect: Information is 0 even for the health report (returnLen is computed) */
        WdfRequestCompleteWithInformation(request, status, 0);
    }

    if (initHealth)
        InitHealthBuffer();

    PsTerminateSystemThread(STATUS_SUCCESS);
}

/* 0x1A150 SignalHealthEvent - completes every parked IOCTL_TSII_LISTEN_FOR_HEALTH_EVENTS */
VOID SignalHealthEvent(VOID)
{
    NTSTATUS status;
    UCHAR done;
    WDFREQUEST request;

    if (gPdx->board.opened)
    {
        done = FALSE;
        while (!done)
        {
            status = WdfIoQueueRetrieveNextRequest(gPdx->healthPendingQueue, &request);
            if (!NT_SUCCESS(status))
            {
                done = TRUE;
            }
            else
            {
                DbgPrint("Decoder Signal Health Event Fired!\n");
                WdfRequestCompleteWithInformation(request, status, 0);
            }
        }
    }
}
