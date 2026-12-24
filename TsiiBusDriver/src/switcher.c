/*
 * switcher.c -- \\.\TS_II_BUS\Switcher and \\.\TS_II_BUS\OfflineDecoder.
 *
 * Both are placeholders in 6.12: opening only tracks handles/permissions, the two Switcher
 * IOCTLs complete with success without touching the board, and the OfflineDecoder has no IOCTL
 * (IOCTL_TSII_DECODER_PUT_MPEG_PACKET is not dispatched at all, see ioctl.c).
 */
#include "tsii_bus.h"

/* Permission bookkeeping shared by the four sub-devices' Add*Permissions functions. */
#define TSII_CONTROL_REQUESTED(_request)                                                      \
    ((IoGetCurrentIrpStackLocation(WdfRequestWdmGetIrp(_request))                             \
          ->Parameters.Create.SecurityContext->DesiredAccess & FILE_WRITE_DATA) != 0)

/* 0x19100 SwitcherOpen */
NTSTATUS
SwitcherOpen(VOID)
{
    DbgPrint("SwitcherOpen()\n");
    gPdx->SwitcherHandles = 0;
    gPdx->SwitcherOpen = TRUE;
    return STATUS_SUCCESS;
}

/* 0x19140 IOCTL_TSII_SWITCHER_SWITCH_SOURCE */
VOID
SwitcherSwitchSource(
    _In_ WDFREQUEST Request
    )
{
    DbgPrint("Switch()\n");
    WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
}

/* 0x19170 IOCTL_TSII_SWITCHER_FORCE_SWITCH_SOURCE */
VOID
SwitcherForceSwitchSource(
    _In_ WDFREQUEST Request
    )
{
    WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
}

/* 0x191A0 AddSwitcherPermissions */
NTSTATUS
AddSwitcherPermissions(
    _In_ WDFREQUEST Request,
    _In_ WDFFILEOBJECT FileObject
    )
{
    BOOLEAN control;
    PWDFFILEOBJECT_CONTEXT context;

    control = TSII_CONTROL_REQUESTED(Request);
    context = TsiiGetFileContext(FileObject);
    if (control) {
        DbgPrint("Switcher Control Access requested\n");
        if (gPdx->SwitcherControl) {
            DbgPrint("Switcher already granted Control access\n");
            return STATUS_UNSUCCESSFUL;
        }
        gPdx->SwitcherControl = TRUE;
        context->Subdevice = TsiiSubdeviceSwitcher;
        context->Permission = TsiiPermissionControl;
        DbgPrint("Switcher Control Access granted\n");
    } else {
        DbgPrint("Switcher Status Access granted\n");
        context->Subdevice = TsiiSubdeviceSwitcher;
        context->Permission = TsiiPermissionStatus;
    }
    ++gPdx->SwitcherHandles;
    return STATUS_SUCCESS;
}

/* 0x192C0 RemoveSwitcherPermissions */
VOID
RemoveSwitcherPermissions(
    _In_ WDFFILEOBJECT FileObject
    )
{
    PWDFFILEOBJECT_CONTEXT context;

    context = TsiiGetFileContext(FileObject);
    if (context->Subdevice != TsiiSubdeviceSwitcher) {
        DbgPrint("RemoveSwitcherPermissions() invoked on wrong object!\n");
        return;
    }
    if (context->Permission == TsiiPermissionControl) {
        DbgPrint("Removing Switcher Control Access\n");
        gPdx->SwitcherControl = FALSE;
    } else {
        DbgPrint("Removing Switcher Status Access\n");
    }
    --gPdx->SwitcherHandles;
}

/* 0x15AE0 OfflineDecoderOpen */
NTSTATUS
OfflineDecoderOpen(VOID)
{
    DbgPrint("OfflineDecoder successfully opened\n");
    gPdx->OfflineDecoderHandles = 0;
    gPdx->OfflineDecoderOpen = TRUE;
    return STATUS_SUCCESS;
}

/* 0x15B20 AddOfflineDecoderPermissions */
NTSTATUS
AddOfflineDecoderPermissions(
    _In_ WDFREQUEST Request,
    _In_ WDFFILEOBJECT FileObject
    )
{
    BOOLEAN control;
    PWDFFILEOBJECT_CONTEXT context;

    control = TSII_CONTROL_REQUESTED(Request);
    context = TsiiGetFileContext(FileObject);
    if (control) {
        DbgPrint("OfflineDecoder Control Access requested\n");
        if (gPdx->OfflineDecoderControl) {
            DbgPrint("OfflineDecoder already granted Control access\n");
            return STATUS_UNSUCCESSFUL;
        }
        gPdx->OfflineDecoderControl = TRUE;
        context->Subdevice = TsiiSubdeviceOfflineDecoder;
        context->Permission = TsiiPermissionControl;
        DbgPrint("OfflineDecoder Control Access granted\n");
    } else {
        DbgPrint("OfflineDecoder Status Access granted\n");
        context->Subdevice = TsiiSubdeviceOfflineDecoder;
        context->Permission = TsiiPermissionStatus;
    }
    ++gPdx->OfflineDecoderHandles;
    return STATUS_SUCCESS;
}

/* 0x15C40 RemoveOfflineDecoderPermissions */
VOID
RemoveOfflineDecoderPermissions(
    _In_ WDFFILEOBJECT FileObject
    )
{
    PWDFFILEOBJECT_CONTEXT context;

    context = TsiiGetFileContext(FileObject);
    if (context->Subdevice != TsiiSubdeviceOfflineDecoder) {
        DbgPrint("RemoveOfflineDecoderPermissions() invoked on wrong object!\n");
        return;
    }
    if (context->Permission == TsiiPermissionControl) {
        DbgPrint("Removing OfflineDecoder Control Access\n");
        gPdx->OfflineDecoderControl = FALSE;
    } else {
        DbgPrint("Removing OfflineDecoder Status Access\n");
    }
    --gPdx->OfflineDecoderHandles;
}
