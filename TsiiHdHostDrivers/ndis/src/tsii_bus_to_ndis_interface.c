/*
 * tsii_bus_to_ndis_interface.c - import of the tsii_bus interface by tsii_ndis.sys 1.0.9
 * (The 3D Crew). Reconstructed from the original image and PDB
 * (c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_ndis_driver_project\tsii_ndis_driver_project\sys\tsii_bus_to_ndis_interface.c).
 *
 * The miniport sits on the "TsiiNdis" child PDO that tsii_bus enumerates. It sends
 * IRP_MN_QUERY_INTERFACE for GUID_BUS_NDIS_INTERFACE_TSII down its own stack; tsii_bus answers
 * from its PDO (WdfDeviceAddQueryInterface, ImportInterface = TRUE), reads writeIpDataPacket from
 * the caller's buffer and fills in queryNicConfig / mpDriverEnabled / mpDriverDisabled.
 * The function name is left over from the WDK "get PCI bus interface" example it was copied from.
 */
#include "tsii_precomp.h"

#define TSII_THIS_FILE TSII_SRC_DIR "tsii_bus_to_ndis_interface.c"

/* 0x12170 GetPCIBusInterfaceStandard */
NTSTATUS
GetPCIBusInterfaceStandard(
    IN  PDEVICE_OBJECT              DeviceObject,
    OUT PTSII_BUS_NDIS_INTERFACE    tsiiBusNdisInterface
    )
{
    KEVENT              pnpEvent;
    NTSTATUS            status;
    PIRP                irp;
    IO_STATUS_BLOCK     ioStatusBlock;
    PIO_STACK_LOCATION  irpStack;
    PDEVICE_OBJECT      targetObject;

    KeInitializeEvent(&pnpEvent, NotificationEvent, FALSE);

    targetObject = IoGetAttachedDeviceReference(DeviceObject);
    if (targetObject == DeviceObject) {
        /* original defect: status is returned uninitialised on this path */
        DbgPrint("No Devices attached!\n");
        goto End;
    }

    irp = IoBuildSynchronousFsdRequest(IRP_MJ_PNP, targetObject, NULL, 0, NULL,
                                       &pnpEvent, &ioStatusBlock);
    if (irp == NULL) {
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto End;
    }

    irpStack = IoGetNextIrpStackLocation(irp);
    irpStack->MinorFunction = IRP_MN_QUERY_INTERFACE;
    irpStack->Parameters.QueryInterface.InterfaceType = (LPGUID)&GUID_BUS_NDIS_INTERFACE_TSII;
    irpStack->Parameters.QueryInterface.Size = sizeof(TSII_BUS_NDIS_INTERFACE);
    irpStack->Parameters.QueryInterface.Version = 1;
    irpStack->Parameters.QueryInterface.Interface = (PINTERFACE)tsiiBusNdisInterface;
    irpStack->Parameters.QueryInterface.InterfaceSpecificData = NULL;

    /* exported to the bus through the interface buffer */
    tsiiBusNdisInterface->writeIpDataPacket = MPWriteIpDataPacket;

    /* PnP IRPs must start as STATUS_NOT_SUPPORTED */
    irp->IoStatus.Status = STATUS_NOT_SUPPORTED;

    status = IoCallDriver(targetObject, irp);
    if (status == STATUS_PENDING) {
        KeWaitForSingleObject(&pnpEvent, Executive, KernelMode, FALSE, NULL);
        status = ioStatusBlock.Status;
    }

End:
    ObDereferenceObject(targetObject);
    return status;
}
