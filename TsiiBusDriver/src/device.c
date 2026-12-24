/*
 * device.c -- EvtDriverDeviceAdd, device/file-object callbacks, resource requirement filter.
 *
 * TSII_BUS creates no child PDOs of its own: the "child devices" user mode opens are names in the
 * FDO's namespace (\\.\TS_II_BUS\Board, \Blender, \Switcher, \OfflineDecoder), resolved by
 * TsiiEvtDeviceFileCreate from the file name. The static-child-list walk in D0Exit
 * (TsiiRemoveChildPdos, hardware.c) only marks missing any PDO a previous driver generation
 * attached ("Removed NDIS child PDO").
 */
#include "tsii_bus.h"

DECLARE_CONST_UNICODE_STRING(TsiiDeviceName, L"\\Device\\TS_II_BUS");          /* 0x202C0 */
DECLARE_CONST_UNICODE_STRING(TsiiSymbolicLinkName, L"\\DosDevices\\TS_II_BUS"); /* 0x20288 */

#ifdef ALLOC_PRAGMA
#pragma alloc_text(PAGE, TsiiBusEvtDeviceAdd)
#pragma alloc_text(PAGE, TsiiBusEvtDeviceContextCleanup)
#endif

/*
 * 0x24010 TsiiBusEvtDeviceAdd
 * WDF calls (in order): WdfDeviceInitSetIoType, WdfFdoInitSetEventCallbacks,
 * WdfDeviceInitSetPnpPowerEventCallbacks, WdfDeviceInitSetRequestAttributes,
 * WdfDeviceInitAssignName, WdfDeviceInitSetDeviceType, WdfDeviceInitSetFileObjectConfig,
 * WdfDeviceCreate, WdfDeviceCreateSymbolicLink, WdfObjectGetTypedContextWorker,
 * WdfDeviceWdmGetDeviceObject, (TsiiInitDma), WdfIoQueueCreate x6, WdfSpinLockCreate,
 * WdfTimerCreate.
 */
NTSTATUS
TsiiBusEvtDeviceAdd(
    _In_ WDFDRIVER Driver,
    _Inout_ PWDFDEVICE_INIT DeviceInit
    )
{
    WDFDEVICE device;
    WDFQUEUE queue;
    WDF_IO_QUEUE_CONFIG tsiiQueueConfig;
    PVOID kFrame;
    WDF_IO_QUEUE_CONFIG configQueueConfig;
    WDF_IO_QUEUE_CONFIG healthQueueConfig;
    WDF_FDO_EVENT_CALLBACKS fdoEventCallbacks;
    PDEVICE_EXTENSION pdx;
    WDF_OBJECT_ATTRIBUTES attributes;
    WDF_FILEOBJECT_CONFIG fileObjectConfig;
    WDF_IO_QUEUE_CONFIG flashQueueConfig;
    WDF_IO_QUEUE_CONFIG pendingQueueConfig;
    PDEVICE_OBJECT deviceObject;
    NTSTATUS status;
    WDF_PNPPOWER_EVENT_CALLBACKS pnpPowerCallbacks;
    WDF_OBJECT_ATTRIBUTES fileObjectAttributes;
    WDF_IO_QUEUE_CONFIG decoderQueueConfig;
    WDF_IO_QUEUE_CONFIG signalQueueConfig;
    int i;
    int j;
    WDF_TIMER_CONFIG timerConfig;
    NTSTATUS timerStatus;
    WDF_OBJECT_ATTRIBUTES timerAttributes;

    UNREFERENCED_PARAMETER(Driver);
    status = STATUS_SUCCESS;
    TSII_PAGED_CODE();
    DbgPrint("TsiiBusEvtDeviceAdd\n");

    WdfDeviceInitSetIoType(DeviceInit, WdfDeviceIoDirect);

    WDF_FDO_EVENT_CALLBACKS_INIT(&fdoEventCallbacks);                         /* 0x15870 */
    fdoEventCallbacks.EvtDeviceFilterAddResourceRequirements = NULL;
    fdoEventCallbacks.EvtDeviceFilterRemoveResourceRequirements = TsiiBusEvtDeviceFilterRemoveResourceRequirements;
    fdoEventCallbacks.EvtDeviceRemoveAddedResources = NULL;
    WdfFdoInitSetEventCallbacks(DeviceInit, &fdoEventCallbacks);

    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&pnpPowerCallbacks);                    /* 0x15810 */
    pnpPowerCallbacks.EvtDevicePrepareHardware = TsiiBusEvtDevicePrepareHardware;
    pnpPowerCallbacks.EvtDeviceReleaseHardware = TsiiBusEvtDeviceReleaseHardware;
    pnpPowerCallbacks.EvtDeviceD0Entry = TsiiBusEvtDeviceD0Entry;
    pnpPowerCallbacks.EvtDeviceD0Exit = TsiiBusEvtDeviceD0Exit;
    pnpPowerCallbacks.EvtDeviceD0EntryPostInterruptsEnabled = TsiiBusEvtDeviceD0EntryPostIrqsEnabled;
    pnpPowerCallbacks.EvtDeviceD0ExitPreInterruptsDisabled = TsiiBusEvtDeviceD0ExitPreIrqsDisabled;
    WdfDeviceInitSetPnpPowerEventCallbacks(DeviceInit, &pnpPowerCallbacks);

    /* One attributes block serves twice, as in the original: first as the *request* attributes
     * (so every WDFREQUEST carries a DEVICE_EXTENSION-sized context), then -- with the cleanup
     * callback added -- as the device attributes. */
    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);                                  /* 0x15A30 */
    WDF_OBJECT_ATTRIBUTES_SET_CONTEXT_TYPE(&attributes, DEVICE_EXTENSION);
    WdfDeviceInitSetRequestAttributes(DeviceInit, &attributes);
    attributes.EvtCleanupCallback = TsiiBusEvtDeviceContextCleanup;

    status = WdfDeviceInitAssignName(DeviceInit, &TsiiDeviceName);
    if (status < 0) {
        DbgPrint("WdfDeviceInitAssignName - \\Device\\TS_II_BUS failed\n");
        return status;
    }
    WdfDeviceInitSetDeviceType(DeviceInit, FILE_DEVICE_UNKNOWN);
    if (status < 0) {
        DbgPrint("WdfDeviceInitSetDeviceType failed\n");
        return status;
    }

    WDF_OBJECT_ATTRIBUTES_INIT(&fileObjectAttributes);
    WDF_OBJECT_ATTRIBUTES_SET_CONTEXT_TYPE(&fileObjectAttributes, WDFFILEOBJECT_CONTEXT);
    fileObjectAttributes.SynchronizationScope = WdfSynchronizationScopeNone;
    WDF_FILEOBJECT_CONFIG_INIT(&fileObjectConfig, TsiiEvtDeviceFileCreate,   /* 0x156E0 */
                               TsiiEvtFileClose, TsiiEvtFileCleanup);
    WdfDeviceInitSetFileObjectConfig(DeviceInit, &fileObjectConfig, &fileObjectAttributes);

    status = WdfDeviceCreate(&DeviceInit, &attributes, &device);
    if (status < 0) {
        DbgPrint("WdfDeviceCreate failed\n");
        return status;
    }
    status = WdfDeviceCreateSymbolicLink(device, &TsiiSymbolicLinkName);
    if (status < 0) {
        DbgPrint("WdfDeviceCreateSymbolicLink failed - \\Device\\TS_II_BUS\n");
        return status;
    }

    pdx = TsiiGetDeviceContext(device);
    pdx->Device = device;
    deviceObject = WdfDeviceWdmGetDeviceObject(device);
    UNREFERENCED_PARAMETER(deviceObject);

    status = TsiiInitDma(device);
    if (status < 0) {
        DbgPrint("TS_II_BUS: WdfDmaEnablerCreate failed!!!\n");
        return status;
    }

    /* tsiiQueue: default parallel queue, all IOCTLs */
    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&tsiiQueueConfig, WdfIoQueueDispatchParallel);  /* 0x15590 */
    tsiiQueueConfig.EvtIoDeviceControl = TsiiEvtIoDeviceControl;
    status = WdfIoQueueCreate(device, &tsiiQueueConfig, WDF_NO_OBJECT_ATTRIBUTES, &queue);
    if (status < 0) {
        DbgPrint("tsiiQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&pendingQueueConfig, WdfIoQueueDispatchManual);     /* 0x154E0 */
    pendingQueueConfig.EvtIoCanceledOnQueue = TsiiEvtIoCanceledOnQueue;
    status = WdfIoQueueCreate(device, &pendingQueueConfig, WDF_NO_OBJECT_ATTRIBUTES, &pdx->pendingQueue);
    if (status < 0) {
        DbgPrint("pendingQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&signalQueueConfig, WdfIoQueueDispatchManual);
    signalQueueConfig.EvtIoCanceledOnQueue = TsiiEvtIoCanceledOnQueue;
    status = WdfIoQueueCreate(device, &signalQueueConfig, WDF_NO_OBJECT_ATTRIBUTES, &pdx->signalPendingQueue);
    if (status < 0) {
        DbgPrint("signalPendingQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&flashQueueConfig, WdfIoQueueDispatchManual);
    status = WdfIoQueueCreate(device, &flashQueueConfig, WDF_NO_OBJECT_ATTRIBUTES, &pdx->flashQueue);
    if (status < 0) {
        DbgPrint("flashQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&configQueueConfig, WdfIoQueueDispatchManual);
    status = WdfIoQueueCreate(device, &configQueueConfig, WDF_NO_OBJECT_ATTRIBUTES, &pdx->configQueue);
    if (status < 0) {
        DbgPrint("configQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&healthQueueConfig, WdfIoQueueDispatchManual);
    healthQueueConfig.EvtIoCanceledOnQueue = TsiiEvtIoCanceledOnQueue;
    status = WdfIoQueueCreate(device, &healthQueueConfig, WDF_NO_OBJECT_ATTRIBUTES, &pdx->healthPendingQueue);
    if (status < 0) {
        DbgPrint("healthPendingQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&decoderQueueConfig, WdfIoQueueDispatchManual);
    /* As in the original: the cancel callback is stored into the pendingQueue's (already used)
     * config block, so decoderQueue gets none. */
    pendingQueueConfig.EvtIoCanceledOnQueue = TsiiEvtIoCanceledOnQueue;
    status = WdfIoQueueCreate(device, &decoderQueueConfig, WDF_NO_OBJECT_ATTRIBUTES, &pdx->decoderQueue);
    if (status < 0) {
        DbgPrint("decoderQueue create failed 0x%x\n", status);
        return status;
    }

    status = WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &pdx->ppcFFQLock);
    if (status < 0) {
        DbgPrint("Unable to create ppcFFQ spin lock\n");
        return status;
    }
    FrameQueueInit(&pdx->ppcFFQ, TSII_PPC_FFQ_CAPACITY, sizeof(PVOID));
    KeInitializeSemaphore(&pdx->ppcFFQSemaphore, 0, TSII_KERNEL_FRAME_COUNT);
    pdx->Flag1672 = FALSE;
    DbgPrint("Init ppcFFQ\n");
    for (i = 0; i < TSII_KERNEL_FRAME_COUNT; ++i) {
        kFrame = pdx->CommonBufferVa + TSII_KERNEL_FRAME_STRIDE * i;
        DbgPrint("kFrame=0x%p\n", kFrame);
        FrameQueuePush(&pdx->ppcFFQ, kFrame);
    }
    pdx->TimeIncrement = KeQueryTimeIncrement();
    DbgPrint("KeQueryTimeIncrement() %d\n", pdx->TimeIncrement);
    pdx->ExpectedFrameIndex = 7;
    for (j = 0; j < TSII_KERNEL_FRAME_COUNT; ++j) {
        pdx->KernelFrameIndex[j] = (UCHAR)j;
        pdx->KernelFrameState[j][0] = 0;
        pdx->KernelFrameState[j][1] = 0;
    }
    gPdx = pdx;
    pdx->Flag268 = TRUE;
    gPdx->BoardReady = FALSE;

    /* 10 ms message-poll timer, parented to the device */
    WDF_TIMER_CONFIG_INIT(&timerConfig, TsiiEvtTimerFunc);                      /* 0x15450 */
    timerConfig.Period = 10;
    timerConfig.TolerableDelay = 10;
    timerConfig.AutomaticSerialization = FALSE;
    WDF_OBJECT_ATTRIBUTES_INIT(&timerAttributes);
    timerAttributes.ParentObject = pdx->Device;
    timerStatus = WdfTimerCreate(&timerConfig, &timerAttributes, &gPdx->Timer);
    if (timerStatus < 0) {
        DbgPrint("WdfTimerCreate failed 0x%0x\n", timerStatus);
        return timerStatus;
    }
    DbgPrint("TS_II_BUS: TsiiEvtDeviceAdd Complete. Returning status=%d\n", status);
    return status;
}

/*
 * 0x24920 -- EvtCleanupCallback of the device object (attributes in TsiiBusEvtDeviceAdd).
 */
VOID
TsiiBusEvtDeviceContextCleanup(
    _In_ WDFOBJECT Object
    )
{
    UNREFERENCED_PARAMETER(Object);
    DbgPrint("TS_II_BUS Driver Cleanup\n");
    TSII_PAGED_CODE();
}

/*
 * 0x11F30 TsiiBusEvtDeviceFilterRemoveResourceRequirements
 * In the first alternative list that has one, the first memory requirement with Length 0 is
 * rewritten to Length 0x1000 / Alignment 0x1000 (a BAR the DM814x endpoint reports with size 0
 * before it is configured -- INFERRED reason).
 */
NTSTATUS
TsiiBusEvtDeviceFilterRemoveResourceRequirements(
    _In_ WDFDEVICE Device,
    _In_ WDFIORESREQLIST IoResourceRequirementsList
    )
{
    ULONG count;
    ULONG index;
    BOOLEAN modified;
    ULONG resCount;
    ULONG i;
    WDFIORESLIST resourceList;
    PIO_RESOURCE_DESCRIPTOR descriptor;
    IO_RESOURCE_DESCRIPTOR newDescriptor;

    UNREFERENCED_PARAMETER(Device);
    DbgPrint("TsiiBusEvtDeviceFilterRemoveResourceRequirements\n");
    modified = FALSE;
    count = WdfIoResourceRequirementsListGetCount(IoResourceRequirementsList);
    for (index = 0; index < count && !modified; ++index) {
        resourceList = WdfIoResourceRequirementsListGetIoResList(IoResourceRequirementsList, index);
        resCount = WdfIoResourceListGetCount(resourceList);
        DbgPrint("BEFORE resCount = %d\n", resCount);
        for (i = 0; i < resCount; ++i) {
            descriptor = WdfIoResourceListGetDescriptor(resourceList, i);
            if (descriptor->Type == CmResourceTypeMemory) {
                DbgPrint("Resource %d:%d 0x%x 0x%x 0x%x 0x%x\n", index, i,
                         descriptor->u.Memory.Alignment, descriptor->u.Memory.Length,
                         descriptor->u.Memory.MaximumAddress.QuadPart,
                         descriptor->u.Memory.MinimumAddress.QuadPart);
                if (descriptor->u.Memory.Length == 0) {
                    modified = TRUE;
                    newDescriptor = *descriptor;
                    newDescriptor.u.Memory.Length = 0x1000;
                    newDescriptor.u.Memory.Alignment = 0x1000;
                    WdfIoResourceListUpdateDescriptor(resourceList, &newDescriptor, i);
                    DbgPrint("MODIFIED zero length resource\n");
                    break;
                }
            } else {
                DbgPrint("Resource %d:%d Type=0x%x\n", index, i, descriptor->Type);
            }
        }
        resCount = WdfIoResourceListGetCount(resourceList);
        DbgPrint("AFTER resCount = %d\n", resCount);
    }
    return STATUS_SUCCESS;
}

/*
 * 0x126B0 TsiiEvtDeviceFileCreate
 * Dispatches on the file name relative to \Device\TS_II_BUS. "\OnlineDecoder" and "\NullDecoder"
 * are initialised but never compared; any other name prints "not supported" and still completes
 * with STATUS_SUCCESS. Open failures of a sub-device are overwritten by the permission result.
 */
VOID
TsiiEvtDeviceFileCreate(
    _In_ WDFDEVICE Device,
    _In_ WDFREQUEST Request,
    _In_ WDFFILEOBJECT FileObject
    )
{
    UNICODE_STRING blenderName;
    UNICODE_STRING switcherName;
    UNICODE_STRING onlineDecoderName;
    UNICODE_STRING boardName;
    UNICODE_STRING nullDecoderName;
    PCUNICODE_STRING fileName;
    NTSTATUS status;
    UNICODE_STRING offlineDecoderName;

    UNREFERENCED_PARAMETER(Device);
    status = STATUS_SUCCESS;
    RtlInitUnicodeString(&blenderName, L"\\Blender");
    RtlInitUnicodeString(&boardName, L"\\Board");
    RtlInitUnicodeString(&onlineDecoderName, L"\\OnlineDecoder");
    RtlInitUnicodeString(&offlineDecoderName, L"\\OfflineDecoder");
    RtlInitUnicodeString(&nullDecoderName, L"\\NullDecoder");
    RtlInitUnicodeString(&switcherName, L"\\Switcher");
    fileName = WdfFileObjectGetFileName(WdfRequestGetFileObject(Request));

    if (RtlCompareUnicodeString(fileName, &blenderName, TRUE) == 0) {
        if (!gPdx->BlenderOpen) {
            status = BlenderOpen();
            if (status < 0) {
                DbgPrint("BlenderOpen failed!!!\n");
                status = STATUS_UNSUCCESSFUL;
            }
        }
        status = AddBlenderPermissions(Request, FileObject);
        if (status < 0) {
            DbgPrint("Blender already open with control permissions!!!\n");
            status = STATUS_UNSUCCESSFUL;
        }
    } else if (RtlCompareUnicodeString(fileName, &boardName, TRUE) == 0) {
        if (!gPdx->BoardOpen) {
            status = BoardOpen();
            if (status < 0) {
                DbgPrint("BlenderOpen failed!!!\n");
                status = STATUS_UNSUCCESSFUL;
            }
        }
        status = AddBoardPermissions(Request, FileObject);
        if (status < 0) {
            DbgPrint("Board already open with control permissions!!!\n");
            status = STATUS_UNSUCCESSFUL;
        }
    } else if (RtlCompareUnicodeString(fileName, &offlineDecoderName, TRUE) == 0) {
        if (!gPdx->OfflineDecoderOpen) {
            status = OfflineDecoderOpen();
            if (status < 0) {
                DbgPrint("OfflineDecoder failed!!!\n");
                status = STATUS_UNSUCCESSFUL;
            }
        }
        status = AddOfflineDecoderPermissions(Request, FileObject);
        if (status < 0) {
            DbgPrint("OfflineDecoder already open with control permissions!!!\n");
            status = STATUS_UNSUCCESSFUL;
        }
    } else if (RtlCompareUnicodeString(fileName, &switcherName, TRUE) == 0) {
        if (!gPdx->SwitcherOpen) {
            status = SwitcherOpen();
            if (status < 0) {
                DbgPrint("Switcher Open failed!!!\n");
                status = STATUS_UNSUCCESSFUL;
            }
        }
        status = AddSwitcherPermissions(Request, FileObject);
        if (status < 0) {
            DbgPrint("Switcher already open with control permissions!!!\n");
            status = STATUS_UNSUCCESSFUL;
        }
    } else {
        DbgPrint("TS_II_BUS Device functionality not supported()\n");
    }
    WdfRequestComplete(Request, status);
}

/*
 * 0x1AE80 TsiiEvtFileClose -- empty. The linker folded it (identical code) with the empty
 * one-argument config handler that TsiiConfigThread calls (config.c).
 */
VOID
TsiiEvtFileClose(
    _In_ WDFFILEOBJECT FileObject
    )
{
    UNREFERENCED_PARAMETER(FileObject);
}

/*
 * 0x129A0 TsiiEvtFileCleanup -- drops the handle's permissions; the last handle closes the
 * sub-device. For the Switcher the original tests SwitcherControl (+1854), not SwitcherHandles.
 */
VOID
TsiiEvtFileCleanup(
    _In_ WDFFILEOBJECT FileObject
    )
{
    PWDFFILEOBJECT_CONTEXT context;

    context = TsiiGetFileContext(FileObject);
    if (context->Subdevice == TsiiSubdeviceBlender) {
        RemoveBlenderPermissions(FileObject);
        if (gPdx->BlenderHandles == 0) {
            DbgPrint("Closing Blender\n");
            if (gPdx->BlenderOpen) {
                BlenderClose(FALSE);
            }
            gPdx->BlenderOwner = NULL;
        }
    }
    if (context->Subdevice == TsiiSubdeviceBoard) {
        RemoveBoardPermissions(FileObject);
        if (gPdx->BoardHandles == 0) {
            DbgPrint("Closing Board\n");
            if (gPdx->BoardOpen) {
                BoardClose();
            }
            gPdx->BoardOwner = NULL;
        }
    }
    if (context->Subdevice == TsiiSubdeviceOfflineDecoder) {
        RemoveOfflineDecoderPermissions(FileObject);
        if (gPdx->OfflineDecoderHandles == 0) {
            DbgPrint("Closing Offline Decoder\n");
            if (gPdx->OfflineDecoderOpen) {
                gPdx->OfflineDecoderOpen = FALSE;
            }
            gPdx->OfflineDecoderOwner = NULL;
        }
    }
    if (context->Subdevice == TsiiSubdeviceSwitcher) {
        RemoveSwitcherPermissions(FileObject);
        if (!gPdx->SwitcherControl) {
            DbgPrint("Closing Switcher\n");
            if (gPdx->SwitcherOpen) {
                gPdx->SwitcherOpen = FALSE;
            }
            gPdx->SwitcherOwner = NULL;
        }
    }
}

/*
 * 0x13870 -- empty function called from D0Exit ("Turning off Health Updates" / "Turning off VITC
 * Updates") and from the config thread ("Completing Configuration").
 */
VOID
TsiiNop(VOID)
{
}
