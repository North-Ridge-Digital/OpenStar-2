/*
 * tsii_switcher.cpp - the \Switcher sub-device, tsii_bus.sys 1.0.9 (The 3D Crew).
 *
 * IOCTL_TSII_SWITCHER_SWITCH_SOURCE (SwitcherParams: start/end time code and source) and
 * IOCTL_TSII_SWITCHER_FORCE_SWITCH_SOURCE (InputSourceParams) become SWITCHER_OPCODE messages
 * (SWITCHER_SWITCH_CMD / SWITCHER_FORCE_SWITCH_CMD, 33 bytes); no doorbell. Sources:
 * TSII_NULL_INPUT_SOURCE 0, HD-SDI 1, online decoder 2, flush offline decoder 4, default config 255.
 */
#include "tsii_precomp.h"

/* 0x16F60 SwitcherOpen */
NTSTATUS SwitcherOpen(VOID)
{
    DbgPrint("SwitcherOpen()\n");

    gPdx->permissionsTable.switcherRefCnt = 0;
    gPdx->switcher.opened = TRUE;

    return STATUS_SUCCESS;
}

/* 0x16FA0 Switch - IOCTL_TSII_SWITCHER_SWITCH_SOURCE */
VOID Switch(WDFREQUEST request)
{
    NTSTATUS status;
    PVOID buffer;
    size_t length;
    PSwitcherParams sp;
    TsiiSwitcherParams tsiiSp;

    DbgPrint("Switch()\n");

    if (!gPdx->switcher.opened)
    {
        DbgPrint("Switcher must be opened first\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = CheckPermissions(request, Control);
    if (!NT_SUCCESS(status))
    {
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    /* original defect: only 4 bytes are required of a 20-byte SwitcherParams */
    status = WdfRequestRetrieveInputBuffer(request, sizeof(TSII_VITC), &buffer, &length);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    sp = (PSwitcherParams)buffer;

    tsiiSp.startTime        = sp->startTime;
    tsiiSp.endTime          = sp->endTime;
    tsiiSp.source.inputSrc  = sp->source.input;
    tsiiSp.source.videoPid  = sp->source.videoPid;
    tsiiSp.source.audioPid  = sp->source.audioPid;

    tsiiSp.header.command   = SWITCHER_SWITCH_CMD;
    tsiiSp.header.opcode    = SWITCHER_OPCODE;
    tsiiSp.header.msgSize   = sizeof(TsiiSwitcherParams);
    tsiiSp.header.signature = TSII_MSG_SIGNATURE_BE;
    tsiiSp.header.dmaPtr    = 0;
    tsiiSp.header.dmaSize   = 0;

    DbgPrint("InputSrc: %d VideoPid: %d AudioPid: %d\n", sp->source.input, sp->source.videoPid,
             sp->source.audioPid);

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    if (!SendMessage(&tsiiSp.header))
    {
        WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
        DbgPrint("Failed to send Switch() Message Cmd\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x17180 ForceSwitch - IOCTL_TSII_SWITCHER_FORCE_SWITCH_SOURCE: switch now */
VOID ForceSwitch(WDFREQUEST request)
{
    NTSTATUS status;
    PVOID buffer;
    size_t length;
    TsiiForceSwitcherParams tsiiFsp;

    DbgPrint("ForceSwitch()\n");

    if (!gPdx->switcher.opened)
    {
        DbgPrint("Switcher must be opened first\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = CheckPermissions(request, Control);
    if (!NT_SUCCESS(status))
    {
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    /* original defect: only 4 bytes are required of the input */
    status = WdfRequestRetrieveInputBuffer(request, sizeof(TSII_VITC), &buffer, &length);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    tsiiFsp.source.inputSrc = ((PInputSourceParams)buffer)->input;
    tsiiFsp.source.videoPid = ((PInputSourceParams)buffer)->videoPid;
    tsiiFsp.source.audioPid = ((PInputSourceParams)buffer)->audioPid;

    tsiiFsp.header.command   = SWITCHER_FORCE_SWITCH_CMD;
    tsiiFsp.header.opcode    = SWITCHER_OPCODE;
    tsiiFsp.header.msgSize   = sizeof(TsiiSwitcherParams);  /* original defect: 33, the message is 25 */
    tsiiFsp.header.signature = TSII_MSG_SIGNATURE_BE;
    tsiiFsp.header.dmaPtr    = 0;
    tsiiFsp.header.dmaSize   = 0;

    DbgPrint("InputSrc: %d VideoPid: %d AudioPid: %d\n", ((PInputSourceParams)buffer)->input,
             ((PInputSourceParams)buffer)->videoPid, ((PInputSourceParams)buffer)->audioPid);

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    if (!SendMessage(&tsiiFsp.header))
    {
        WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
        DbgPrint("Failed to send ForceSwitch() Message Cmd\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x17320 RequestSwitcherPermissions */
NTSTATUS RequestSwitcherPermissions(WDFREQUEST request, WDFFILEOBJECT fileObject)
{
    bool WriteAccess;
    PWDFFILEOBJECT_CONTEXT fileContext;

    WriteAccess = (IoGetCurrentIrpStackLocation(WdfRequestWdmGetIrp(request))->
                       Parameters.Create.SecurityContext->DesiredAccess & FILE_WRITE_DATA) != 0;

    fileContext = GetWdfFileContext(fileObject);

    if (WriteAccess)
    {
        DbgPrint("Switcher Control Access requested\n");

        if (gPdx->permissionsTable.switcher)
        {
            DbgPrint("Switcher already granted Control access\n");
            return STATUS_UNSUCCESSFUL;
        }

        gPdx->permissionsTable.switcher = true;
        fileContext->object = Switcher;
        fileContext->permissions = Control;
        DbgPrint("Switcher Control Access granted\n");
    }
    else
    {
        DbgPrint("Switcher Status Access granted\n");
        fileContext->object = Switcher;
        fileContext->permissions = Status;
    }

    gPdx->permissionsTable.switcherRefCnt++;

    return STATUS_SUCCESS;
}

/* 0x17420 RemoveSwitcherPermissions */
VOID RemoveSwitcherPermissions(WDFFILEOBJECT fileObject)
{
    PWDFFILEOBJECT_CONTEXT fileContext;

    fileContext = GetWdfFileContext(fileObject);

    if (fileContext->object == Switcher)
    {
        if (fileContext->permissions == Control)
        {
            DbgPrint("Removing Switcher Control Access\n");
            gPdx->permissionsTable.switcher = false;
        }
        else
        {
            DbgPrint("Removing Switcher Status Access\n");
        }

        gPdx->permissionsTable.switcherRefCnt--;
    }
    else
    {
        DbgPrint("RemoveSwitcherPermissions() invoked on wrong object!\n");
    }
}
