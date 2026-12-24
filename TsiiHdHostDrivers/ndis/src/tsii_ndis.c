/*
 * tsii_ndis.c - DriverEntry and the NDIS 5.1 miniport handlers of tsii_ndis.sys 1.0.9.
 *
 * Written by The 3D Crew (the in-house IntelliStar developer group in Atlanta) for the
 * IntelliStar 2 HD; reconstructed from the original image and its PDB
 * (c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_ndis_driver_project\tsii_ndis_driver_project\sys\tsii_ndis.c).
 * Every function carries the address of its original. Original defects are kept and marked.
 */
#define INITGUID
#include "tsii_precomp.h"

#define TSII_THIS_FILE TSII_SRC_DIR "tsii_ndis.c"

/* The original build's __DATE__/__TIME__ (string at 0x15950); kept so the image strings match. */
#ifndef TSII_NDIS_BUILD_DATE
#define TSII_NDIS_BUILD_DATE "May 16 2012"
#define TSII_NDIS_BUILD_TIME "14:40:47"
#endif

/* .rdata 0x12DAC / 0x12DE4: declared, never referenced (the miniport has no control device) */
DECLARE_CONST_UNICODE_STRING(symLinkName, L"\\DosDevices\\TS_II_NDIS");
DECLARE_CONST_UNICODE_STRING(tsiiNdisDeviceName, L"\\Device\\TS_II_NDIS");

NDIS_HANDLE     NdisWrapperHandle;      /* .data 0x13910 */
MP_GLOBAL_DATA  GlobalData;             /* .data 0x13920 */

#pragma alloc_text(INIT, DriverEntry)
#pragma alloc_text(PAGE, MPInitialize)
#pragma alloc_text(PAGE, MPHalt)
#pragma alloc_text(PAGE, MPPnPEventNotify)
#pragma alloc_text(PAGE, MPUnload)

/* 0x15690 DriverEntry */
NTSTATUS
DriverEntry(
    IN PDRIVER_OBJECT   DriverObject,
    IN PUNICODE_STRING  RegistryPath
    )
{
    NDIS_STATUS                         Status;
    NDIS_MINIPORT_CHARACTERISTICS       mpChar;
    WDF_DRIVER_CONFIG                   config;

    DbgPrint("TS_II_NDIS DriverEntry()\n");
    DbgPrint("ts_ii_ndis sample is built with NDIS Version %d.%d\n",
             MP_NDIS_MAJOR_VERSION, MP_NDIS_MINOR_VERSION);
    DbgPrint("TS_II_NDIS DriverEntry built on " TSII_NDIS_BUILD_DATE " at " TSII_NDIS_BUILD_TIME "\n");

    if (NdisGetVersion() < ((MP_NDIS_MAJOR_VERSION << 16) | MP_NDIS_MINOR_VERSION)) {
        DbgPrint("This version of driver is not support on this OS\n");
        return NDIS_STATUS_FAILURE;
    }

    /* KMDF in miniport mode: NDIS owns the dispatch table */
    WDF_DRIVER_CONFIG_INIT(&config, WDF_NO_EVENT_CALLBACK);
    config.DriverInitFlags |= WdfDriverInitNoDispatchOverride;

    Status = WdfDriverCreate(DriverObject, RegistryPath, WDF_NO_OBJECT_ATTRIBUTES, &config, WDF_NO_HANDLE);
    if (!NT_SUCCESS(Status)) {
        DbgPrint("WdfDriverCreate failed: status: %0x08x\n", Status);
        return NDIS_STATUS_FAILURE;
    }

    NdisMInitializeWrapper(&NdisWrapperHandle, DriverObject, RegistryPath, NULL);
    if (!NdisWrapperHandle) {
        DbgPrint("NdisMInitializeWrapper failed\n");
        return NDIS_STATUS_FAILURE;
    }

    NdisZeroMemory(&mpChar, sizeof(mpChar));
    mpChar.MajorNdisVersion         = MP_NDIS_MAJOR_VERSION;
    mpChar.MinorNdisVersion         = MP_NDIS_MINOR_VERSION;
    mpChar.InitializeHandler        = MPInitialize;
    mpChar.HaltHandler              = MPHalt;
    mpChar.SetInformationHandler    = MPSetInformation;
    mpChar.QueryInformationHandler  = MPQueryInformation;
    mpChar.ResetHandler             = MPReset;
    mpChar.CheckForHangHandler      = MPCheckForHang;
    mpChar.SendPacketsHandler       = MPSendPackets;
    mpChar.ReturnPacketHandler      = MPReturnPacket;
    mpChar.CancelSendPacketsHandler = MPCancelSendPackets;
    mpChar.PnPEventNotifyHandler    = MPPnPEventNotify;
    mpChar.AdapterShutdownHandler   = MPShutdown;

    Status = NdisMRegisterMiniport(NdisWrapperHandle, &mpChar, sizeof(NDIS_MINIPORT_CHARACTERISTICS));
    if (Status != NDIS_STATUS_SUCCESS) {
        DbgPrint("Error Status = 0x%08x\n", Status);
        NdisTerminateWrapper(NdisWrapperHandle, NULL);
    } else {
        NdisAllocateSpinLock7600(&GlobalData.Lock);
        NdisInitializeListHead(&GlobalData.AdapterList);
        NdisMRegisterUnloadHandler(NdisWrapperHandle, MPUnload);
    }

    /* original defect: a failed NdisMRegisterMiniport still returns success (0x15858 xor eax,eax) */
    return NDIS_STATUS_SUCCESS;
}

/* 0x13990 MPInitialize */
NDIS_STATUS
MPInitialize(
    OUT PNDIS_STATUS    OpenErrorStatus,
    OUT PUINT           SelectedMediumIndex,
    IN  PNDIS_MEDIUM    MediumArray,
    IN  UINT            MediumArraySize,
    IN  NDIS_HANDLE     MiniportAdapterHandle,
    IN  NDIS_HANDLE     WrapperConfigurationContext
    )
{
    NDIS_STATUS             ndisStatus = NDIS_STATUS_SUCCESS;
    PMP_ADAPTER             mpAdapter = NULL;
    UINT                    index;
    ULONG                   nameLength;
    NTSTATUS                ntStatus;
    WDF_OBJECT_ATTRIBUTES   attribs;
    BOOLEAN                 bFalse = FALSE;
    TSII_BUS_NDIS_INTERFACE tsiiBusNdisInterface;
    TSII_BUS_NIC_CONFIG     nicCfg;

    UNREFERENCED_PARAMETER(OpenErrorStatus);

    DbgPrint("TS_II_NDIS MPInitialize()\n");
    TSII_PAGED_CODE(177);

    do {
        for (index = 0; index < MediumArraySize; ++index) {
            if (MediumArray[index] == NIC_MEDIA_TYPE) {
                break;
            }
        }
        if (index == MediumArraySize) {
            DbgPrint("Expected media is not in MediumArray.\n");
            ndisStatus = NDIS_STATUS_UNSUPPORTED_MEDIA;
            break;
        }
        *SelectedMediumIndex = index;

        ndisStatus = NICAllocAdapter(&mpAdapter);
        if (ndisStatus != NDIS_STATUS_SUCCESS) {
            break;
        }
        MP_INC_REF(mpAdapter);

        NdisMGetDeviceProperty(MiniportAdapterHandle,
                               &mpAdapter->Pdo,
                               &mpAdapter->Fdo,
                               &mpAdapter->NextDeviceObject,
                               NULL,
                               NULL);

        /* the buffer is WCHAR[128] (256 bytes); the length passed is NIC_ADAPTER_NAME_SIZE bytes */
        ntStatus = IoGetDeviceProperty(mpAdapter->Pdo,
                                       DevicePropertyDeviceDescription,
                                       NIC_ADAPTER_NAME_SIZE,
                                       mpAdapter->AdapterDesc,
                                       &nameLength);
        if (!NT_SUCCESS(ntStatus)) {
            DbgPrint("IoGetDeviceProperty failed (0x%x)\n", ntStatus);
            ndisStatus = NDIS_STATUS_FAILURE;
            break;
        }

        mpAdapter->AdapterHandle = MiniportAdapterHandle;
        MP_SET_FLAG(mpAdapter, fMP_INIT_IN_PROGRESS);

        ndisStatus = NICReadRegParameters(mpAdapter, WrapperConfigurationContext);
        if (ndisStatus != NDIS_STATUS_SUCCESS) {
            break;
        }

        NdisMSetAttributesEx(MiniportAdapterHandle,
                             (NDIS_HANDLE)mpAdapter,
                             NIC_CHECK_FOR_HANG_SECONDS,
                             NDIS_ATTRIBUTE_DESERIALIZE,
                             NIC_INTERFACE_TYPE);

        /* KMDF device object over the NDIS-created FDO, so the WDF IO target APIs are usable */
        WDF_OBJECT_ATTRIBUTES_INIT(&attribs);
        WDF_OBJECT_ATTRIBUTES_SET_CONTEXT_TYPE(&attribs, WDF_DEVICE_INFO);
        ntStatus = WdfDeviceMiniportCreate(WdfGetDriver(),
                                           &attribs,
                                           mpAdapter->Fdo,
                                           mpAdapter->NextDeviceObject,
                                           mpAdapter->Pdo,
                                           &mpAdapter->WdfDevice);
        if (!NT_SUCCESS(ntStatus)) {
            DbgPrint("WdfDeviceMiniportCreate failed (0x%x)\n", ntStatus);
            ndisStatus = NDIS_STATUS_FAILURE;
            break;
        }
        GetWdfDeviceInfo(mpAdapter->WdfDevice)->Adapter = mpAdapter;

        ndisStatus = NICInitializeAdapter(mpAdapter, WrapperConfigurationContext);
        if (ndisStatus != NDIS_STATUS_SUCCESS) {
            ndisStatus = NDIS_STATUS_FAILURE;
            break;
        }

        /* The 3D Crew: import the tsii_bus interface from the parent (TsiiNdis child PDO) */
        ntStatus = GetPCIBusInterfaceStandard(mpAdapter->NextDeviceObject, &tsiiBusNdisInterface);
        if (!NT_SUCCESS(ntStatus)) {
            ndisStatus = NDIS_STATUS_FAILURE;
            break;
        }
        if (tsiiBusNdisInterface.queryNicConfig != NULL) {
            tsiiBusNdisInterface.queryNicConfig(&nicCfg);
            DbgPrint("Tsii Nic Config: MAC Addr: %d:%d:%d:%d:%d:%d\n",
                     nicCfg.macAddr[0], nicCfg.macAddr[1], nicCfg.macAddr[2],
                     nicCfg.macAddr[3], nicCfg.macAddr[4], nicCfg.macAddr[5]);
            *(PTSII_BUS_NIC_CONFIG)mpAdapter->PermanentAddress = nicCfg;
            *(PTSII_BUS_NIC_CONFIG)mpAdapter->CurrentAddress = nicCfg;
            mpAdapter->fnTsiiBusNdisQueryConfig = tsiiBusNdisInterface.queryNicConfig;
            mpAdapter->mpDriverEnabled = tsiiBusNdisInterface.mpDriverEnabled;
            mpAdapter->mpDriverDisabled = tsiiBusNdisInterface.mpDriverDisabled;
        }

        MP_CLEAR_FLAG(mpAdapter, fMP_DISCONNECTED);
        MP_SET_FLAG(mpAdapter, fMP_POST_WRITES);
        MP_SET_FLAG(mpAdapter, fMP_POST_READS);
    } while (bFalse);

    if (ndisStatus == NDIS_STATUS_SUCCESS) {
        NICAttachAdapter(mpAdapter);
    } else {
        if (mpAdapter) {
            DbgPrint("MPHalt()\n");
            MPHalt(mpAdapter);
        }
    }

    /* original defect: called on every path, even when mpAdapter is NULL or the bus interface
       was never obtained (mpDriverEnabled NULL); tells tsii_bus to start IP forwarding */
    mpAdapter->mpDriverEnabled(mpAdapter);

    return ndisStatus;
}

/* 0x10640 MPCheckForHang */
BOOLEAN
MPCheckForHang(
    IN NDIS_HANDLE MiniportAdapterContext
    )
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    return FALSE;
}

/* 0x13D20 MPHalt */
VOID
MPHalt(
    IN NDIS_HANDLE MiniportAdapterContext
    )
{
    PMP_ADAPTER Adapter = (PMP_ADAPTER)MiniportAdapterContext;
    BOOLEAN     bDone = TRUE;
    LONG        nHaltCount = 0;
    BOOLEAN     bTrue = TRUE;

    DbgPrint("TS_II_NDIS MPHalt()-->\n");

    /* The 3D Crew: tell tsii_bus to stop IP forwarding (no NULL check) */
    Adapter->mpDriverDisabled(Adapter);

    MP_SET_FLAG(Adapter, fMP_ADAPTER_HALT_IN_PROGRESS);
    MP_CLEAR_FLAG(Adapter, fMP_POST_WRITES);
    MP_CLEAR_FLAG(Adapter, fMP_POST_READS);

    if (!MP_TEST_FLAG(Adapter, fMP_ADAPTER_SURPRISE_REMOVED)) {
        MPShutdown(MiniportAdapterContext);
    }

    MP_DEC_REF(Adapter, 438);
    DbgPrint("RefCount = %d --- waiting!\n", Adapter->RefCount);
    NdisWaitEvent(&Adapter->HaltEvent, 0);

    while (bTrue) {
        bDone = TRUE;
        if (Adapter->nBusyRecv) {
            DbgPrint("nBusyRecv = %d\n", Adapter->nBusyRecv);
            bDone = FALSE;
        }
        if (Adapter->nBusySend) {
            DbgPrint("nBusySend = %d\n", Adapter->nBusySend);
            bDone = FALSE;
        }
        if (bDone) {
            break;
        }
        if ((++nHaltCount % 100) == 0) {
            DbgPrint("Halt timed out!!!\n");
            TSII_ASSERT(FALSE, 468);
        }
        DbgPrint("MPHalt - waiting ...\n");
        NdisMSleep(100);
    }

    TSII_ASSERT(bDone, 475);

    NICDetachAdapter(Adapter);
    NICFreeRecvResources(Adapter);
    NICFreeSendResources(Adapter);
    NICFreeAdapter(Adapter);

    DbgPrint("<--TS_II_NDIS MPHalt()\n");
}

/* 0x13F60 MPPnPEventNotify */
VOID
MPPnPEventNotify(
    IN NDIS_HANDLE              MiniportAdapterContext,
    IN NDIS_DEVICE_PNP_EVENT    PnPEvent,
    IN PVOID                    InformationBuffer,
    IN ULONG                    InformationBufferLength
    )
{
    PMP_ADAPTER Adapter = (PMP_ADAPTER)MiniportAdapterContext;
    PULONG      pulPowerProfile;

    TSII_PAGED_CODE(515);

    switch (PnPEvent) {
    case NdisDevicePnPEventQueryRemoved:
        DbgPrint("MPPnPEventNotify: NdisDevicePnPEventQueryRemoved\n");
        break;
    case NdisDevicePnPEventRemoved:
        DbgPrint("MPPnPEventNotify: NdisDevicePnPEventRemoved\n");
        break;
    case NdisDevicePnPEventSurpriseRemoved:
        MP_SET_FLAG(Adapter, fMP_ADAPTER_SURPRISE_REMOVED);
        DbgPrint("MPPnPEventNotify: NdisDevicePnPEventSurpriseRemoved\n");
        break;
    case NdisDevicePnPEventQueryStopped:
        DbgPrint("MPPnPEventNotify: NdisDevicePnPEventQueryStopped\n");
        break;
    case NdisDevicePnPEventStopped:
        DbgPrint("MPPnPEventNotify: NdisDevicePnPEventStopped\n");
        break;
    case NdisDevicePnPEventPowerProfileChanged:
        DbgPrint("MPPnPEventNotify: NdisDevicePnPEventPowerProfileChanged\n");
        if (InformationBufferLength == sizeof(ULONG)) {
            pulPowerProfile = (PULONG)InformationBuffer;
            if (*pulPowerProfile == NdisPowerProfileBattery) {
                DbgPrint("The host system is running on battery power\n");
            }
            if (*pulPowerProfile == NdisPowerProfileAcOnLine) {
                DbgPrint("The host system is running on AC power\n");
            }
        }
        break;
    default:
        DbgPrint("MPPnPEventNotify: unknown PnP event %x \n", PnPEvent);
        break;
    }
}

/* 0x10650 MPCancelSendPackets */
VOID
MPCancelSendPackets(
    IN NDIS_HANDLE  MiniportAdapterContext,
    IN PVOID        CancelId
    )
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    UNREFERENCED_PARAMETER(CancelId);
    DbgPrint("TS_II_NDIS MPCancelSendPackets()\n");
}

/* 0x10680 MPReset */
NDIS_STATUS
MPReset(
    OUT PBOOLEAN    AddressingReset,
    IN  NDIS_HANDLE MiniportAdapterContext
    )
{
    PMP_ADAPTER Adapter = (PMP_ADAPTER)MiniportAdapterContext;

    DbgPrint("TS_II_NDIS MPReset()-->\n");

    /* original defect: a reset turns IP forwarding off in tsii_bus and nothing turns it back on */
    Adapter->mpDriverDisabled(Adapter);

    *AddressingReset = FALSE;
    DbgPrint("<--TS_II_NDIS MPReset()\n");
    return NDIS_STATUS_SUCCESS;
}

/* 0x140B0 MPUnload */
VOID
MPUnload(
    IN PDRIVER_OBJECT DriverObject
    )
{
    UNREFERENCED_PARAMETER(DriverObject);

    DbgPrint("TS_II_NDIS MPUnload()\n");
    TSII_PAGED_CODE(664);

    WdfDriverMiniportUnload(WdfGetDriver());

    TSII_ASSERT(IsListEmpty(&GlobalData.AdapterList), 671);
}

/* 0x10710 MPShutdown */
VOID
MPShutdown(
    IN NDIS_HANDLE MiniportAdapterContext
    )
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    DbgPrint("TS_II_NDIS MPShutdown()-->\n");
    DbgPrint("<--TS_II_NDIS MPShutdown()\n");
}
