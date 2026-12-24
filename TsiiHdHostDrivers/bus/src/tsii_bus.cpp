/*
 * tsii_bus.cpp - driver entry, PnP/power, interrupt, file and IOCTL dispatch of tsii_bus.sys 1.0.9
 * (The 3D Crew).
 *
 * The FDO \Device\TS_II_BUS (symbolic link \DosDevices\TS_II_BUS) is opened as
 * \\.\TS_II_BUS\Blender, \Board, \OfflineDecoder or \Switcher; the file name picks the sub-device
 * and FILE_WRITE_DATA in the desired access asks for Control rights (one holder each).
 * It also enumerates one static child PDO, {9cf7c715-2e6b-48b6-8495-4f1418782ab4}\TsiiNdis, that
 * tsii_ndis.sys (the virtual NIC) loads on, and hands it GUID_BUS_NDIS_INTERFACE_TSII.
 *
 * Hardware: BAR0 = PPC shared memory (message queue admin at TSII_MSGQ_START), BAR2 = I2O registers
 * (doorbells) with the flash window at HW_FLASH_REGION_OFFSET. One common buffer holds
 * TSII_HOST_FRAME_COUNT 8 MB host frames for blender DMA.
 */
#define TSII_SOURCE_FILE TSII_ORIGINAL_SOURCE_DIR "tsii_bus.cpp"
#include "tsii_precomp.h"

/* define GUID_BUS_NDIS_INTERFACE_TSII here (C linkage: _GUID_BUS_NDIS_INTERFACE_TSII) */
#include <initguid.h>
#undef _TSII_GUIDS_H_
#include "tsii_guids.h"

/* round up to the 512-byte alignment of the frame areas */
#define TSII_ALIGN_512(x)   (((x) + 0x1FF) & ~0x1FF)

DECLARE_CONST_UNICODE_STRING(symLinkName, L"\\DosDevices\\TS_II_BUS");
DECLARE_CONST_UNICODE_STRING(tsiiDeviceName, L"\\Device\\TS_II_BUS");

PDEVICE_EXTENSION gPdx;

#ifdef ALLOC_PRAGMA
#pragma alloc_text(INIT, DriverEntry)
#pragma alloc_text(PAGE, TsiiBusEvtDeviceAdd)
#pragma alloc_text(PAGE, TsiiBusDriverCleanup)
#pragma alloc_text(PAGE, TsiiBusDeviceCleanup)
#pragma alloc_text(PAGE, TsiiBusEvtDevicePrepareHardware)
#pragma alloc_text(PAGE, TsiiBusEvtDeviceReleaseHardware)
#endif

/* 0x21B10 DriverEntry */
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
    NTSTATUS status;
    WDF_DRIVER_CONFIG config;
    WDF_OBJECT_ATTRIBUTES attributes;
    WDFDRIVER driver;

    WDF_DRIVER_CONFIG_INIT(&config, TsiiBusEvtDeviceAdd);

    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    /* original quirk: the driver object gets the "Device" cleanup and the FDO the "Driver" one */
    attributes.EvtCleanupCallback = TsiiBusDeviceCleanup;

    status = WdfDriverCreate(DriverObject, RegistryPath, &attributes, &config, &driver);
    if (!NT_SUCCESS(status))
        DbgPrint("WdfDriverCreate failed with status 0x%x\n", status);
    else
        DbgPrint("TSII Bus DriverEntry() comleted with success\n");

    return status;
}

/*
 * 0x20910 TsiiBusEvtDeviceAdd
 * FDO \Device\TS_II_BUS (FILE_DEVICE_UNKNOWN, direct I/O), the TsiiNdis child PDO, DMA, a parallel
 * default queue for IOCTLs and six manual queues where requests wait, the PPC free host frame
 * queue, the credit semaphores and the interrupt.
 */
NTSTATUS TsiiBusEvtDeviceAdd(WDFDRIVER Driver, PWDFDEVICE_INIT DeviceInit)
{
    NTSTATUS status;
    WDF_PNPPOWER_EVENT_CALLBACKS pnpPowerCallbacks;
    WDF_OBJECT_ATTRIBUTES fdoAttributes;
    WDF_OBJECT_ATTRIBUTES fileObjectAttribs;
    WDF_FILEOBJECT_CONFIG fileObjectCfg;
    WDFDEVICE hDevice;
    PDEVICE_EXTENSION deviceExtension;
    PDEVICE_OBJECT fdoDeviceObject;
    WDF_IO_QUEUE_CONFIG tsiiQueueCfg;
    WDFQUEUE tsiiQueue;
    WDF_IO_QUEUE_CONFIG pendingQueueCfg;
    WDF_IO_QUEUE_CONFIG signalPendingQueueCfg;
    WDF_IO_QUEUE_CONFIG flashQueueCfg;
    WDF_IO_QUEUE_CONFIG configQueueCfg;
    WDF_IO_QUEUE_CONFIG healthQueueCfg;
    WDF_IO_QUEUE_CONFIG decoderQueueCfg;
    WDF_INTERRUPT_CONFIG irqCfg;
    PTsiiFrame kFrame;
    UNICODE_STRING ndisFileName;
    int jj;
    int ii;

    UNREFERENCED_PARAMETER(Driver);

    status = STATUS_SUCCESS;

    /* never used */
    RtlInitUnicodeString(&ndisFileName, L"{9cf7c715-2e6b-48b6-8495-4f1418782ab4}\\TsiiNdis");

    TSII_PAGED_CODE(158);

    DbgPrint("TsiiBusEvtDeviceAdd\n");

    WdfDeviceInitSetIoType(DeviceInit, WdfDeviceIoDirect);

    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&pnpPowerCallbacks);
    pnpPowerCallbacks.EvtDevicePrepareHardware = TsiiBusEvtDevicePrepareHardware;
    pnpPowerCallbacks.EvtDeviceReleaseHardware = TsiiBusEvtDeviceReleaseHardware;
    pnpPowerCallbacks.EvtDeviceD0Entry = TsiiBusEvtDeviceD0Entry;
    pnpPowerCallbacks.EvtDeviceD0Exit = TsiiBusEvtDeviceD0Exit;
    pnpPowerCallbacks.EvtDeviceD0EntryPostInterruptsEnabled = TsiiBusEvtDeviceD0EntryPostIrqsEnabled;
    pnpPowerCallbacks.EvtDeviceD0ExitPreInterruptsDisabled = TsiiBusEvtDeviceD0ExitPreIrqsDisabled;
    WdfDeviceInitSetPnpPowerEventCallbacks(DeviceInit, &pnpPowerCallbacks);

    WDF_OBJECT_ATTRIBUTES_INIT(&fdoAttributes);
    WDF_OBJECT_ATTRIBUTES_SET_CONTEXT_TYPE(&fdoAttributes, DEVICE_EXTENSION);

    /* original defect: every request gets a (1088-byte) DEVICE_EXTENSION context */
    WdfDeviceInitSetRequestAttributes(DeviceInit, &fdoAttributes);

    fdoAttributes.EvtCleanupCallback = TsiiBusDriverCleanup;

    status = WdfDeviceInitAssignName(DeviceInit, &tsiiDeviceName);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfDeviceInitAssignName - \\Device\\TS_II_BUS failed\n");
        return status;
    }

    WdfDeviceInitSetDeviceType(DeviceInit, FILE_DEVICE_UNKNOWN);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfDeviceInitSetDeviceType failed\n");
        return status;
    }

    WDF_OBJECT_ATTRIBUTES_INIT(&fileObjectAttribs);
    WDF_OBJECT_ATTRIBUTES_SET_CONTEXT_TYPE(&fileObjectAttribs, WDFFILEOBJECT_CONTEXT);
    fileObjectAttribs.SynchronizationScope = WdfSynchronizationScopeNone;

    WDF_FILEOBJECT_CONFIG_INIT(&fileObjectCfg, TsiiBusEvtDeviceFileCreate, TsiiBusEvtDeviceFileClose,
                               TsiiBusEvtFileCleanup);
    WdfDeviceInitSetFileObjectConfig(DeviceInit, &fileObjectCfg, &fileObjectAttribs);

    status = WdfDeviceCreate(&DeviceInit, &fdoAttributes, &hDevice);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfDeviceCreate failed\n");
        return status;
    }

    status = WdfDeviceCreateSymbolicLink(hDevice, &symLinkName);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfDeviceCreateSymbolicLink failed - \\Device\\TS_II_BUS\n");
        return status;
    }

    deviceExtension = GetDeviceExtension(hDevice);
    deviceExtension->WdfDevice = hDevice;

    fdoDeviceObject = WdfDeviceWdmGetDeviceObject(hDevice);

    status = TsiiCreateNdisMiniportPdo(hDevice, fdoDeviceObject);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("TsiiCreateNdisMiniportPdo() failed\n");
        return status;
    }

    status = TsiiInitDma(hDevice);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("TS_II_BUS: WdfDmaEnablerCreate failed!!!\n");
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&tsiiQueueCfg, WdfIoQueueDispatchParallel);
    tsiiQueueCfg.EvtIoDeviceControl = TsiiBusEvtIoDeviceControl;
    status = WdfIoQueueCreate(hDevice, &tsiiQueueCfg, WDF_NO_OBJECT_ATTRIBUTES, &tsiiQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("tsiiQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&pendingQueueCfg, WdfIoQueueDispatchManual);
    pendingQueueCfg.EvtIoCanceledOnQueue = TsiiCanceledOnQueue;
    status = WdfIoQueueCreate(hDevice, &pendingQueueCfg, WDF_NO_OBJECT_ATTRIBUTES, &deviceExtension->pendingQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("pendingQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&signalPendingQueueCfg, WdfIoQueueDispatchManual);
    signalPendingQueueCfg.EvtIoCanceledOnQueue = TsiiCanceledOnQueue;
    status = WdfIoQueueCreate(hDevice, &signalPendingQueueCfg, WDF_NO_OBJECT_ATTRIBUTES,
                              &deviceExtension->signalPendingQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("signalPendingQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&flashQueueCfg, WdfIoQueueDispatchManual);
    status = WdfIoQueueCreate(hDevice, &flashQueueCfg, WDF_NO_OBJECT_ATTRIBUTES, &deviceExtension->flashQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("flashQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&configQueueCfg, WdfIoQueueDispatchManual);
    status = WdfIoQueueCreate(hDevice, &configQueueCfg, WDF_NO_OBJECT_ATTRIBUTES, &deviceExtension->configQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("configQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&healthQueueCfg, WdfIoQueueDispatchManual);
    healthQueueCfg.EvtIoCanceledOnQueue = TsiiCanceledOnQueue;
    status = WdfIoQueueCreate(hDevice, &healthQueueCfg, WDF_NO_OBJECT_ATTRIBUTES,
                              &deviceExtension->healthPendingQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("healthPendingQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&decoderQueueCfg, WdfIoQueueDispatchManual);
    /* original defect: sets the pending queue's config instead of decoderQueueCfg */
    pendingQueueCfg.EvtIoCanceledOnQueue = TsiiCanceledOnQueue;
    status = WdfIoQueueCreate(hDevice, &decoderQueueCfg, WDF_NO_OBJECT_ATTRIBUTES, &deviceExtension->decoderQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("decoderQueue create failed 0x%x\n", status);
        return status;
    }

    status = WdfSpinLockCreate(WDF_NO_OBJECT_ATTRIBUTES, &deviceExtension->ppcFFQSpinLock);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to create ppcFFQ spin lock\n");
        return status;
    }

    deviceExtension->ppcFreeFrameQueue.Init(TSII_HOST_FRAME_COUNT + 1, sizeof(PVOID));

    KeInitializeSemaphore(&deviceExtension->frameCreditSem, 0, MAX_FRAME_HANDLES);
    KeInitializeSemaphore(&deviceExtension->freeFrameSem, 0, TSII_HOST_FRAME_COUNT);
    KeInitializeSemaphore(&deviceExtension->mpegCreditSem, 0, 3);
    deviceExtension->frameCredits = 0;

    DbgPrint("Init ppcFFQ\n");
    for (jj = 0; jj < TSII_HOST_FRAME_COUNT; jj++)
    {
        kFrame = (PTsiiFrame)(deviceExtension->commonBufferBaseVA + (jj << 23));
        deviceExtension->ppcFreeFrameQueue.Write(kFrame);
    }

    WDF_INTERRUPT_CONFIG_INIT(&irqCfg, TsiiIsr, TsiiDpc);
    irqCfg.EvtInterruptEnable = TsiiIrqEnable;
    irqCfg.EvtInterruptDisable = TsiiIrqDisable;

    status = WdfInterruptCreate(hDevice, &irqCfg, WDF_NO_OBJECT_ATTRIBUTES, &deviceExtension->wdfIrq);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("WdfInterruptCreate failed 0x%0x\n", status);
        return status;
    }

    deviceExtension->tickIncrement = KeQueryTimeIncrement();

    deviceExtension->lastFrameIdx = TSII_HOST_FRAME_COUNT - 1;
    for (ii = 0; ii < TSII_HOST_FRAME_COUNT; ii++)
    {
        deviceExtension->frameSeq[ii] = (UCHAR)ii;
        deviceExtension->lostFrameInfo[ii].idx = 0;
        deviceExtension->lostFrameInfo[ii].lost = 0;
    }

    gPdx = deviceExtension;
    deviceExtension->gotFirstVitc = FALSE;

    return status;
}

/*
 * 0x11230 TsiiInitDma
 * Scatter/gather enabler (max TSII_FRAME_SIZE) and an 80 MB common buffer whose start is moved up
 * to the next 8 MB boundary; the PPC addresses host frame n at base + n * 8 MB.
 */
NTSTATUS TsiiInitDma(WDFDEVICE device)
{
    PDEVICE_EXTENSION deviceExtension;
    WDF_DMA_ENABLER_CONFIG dmaConfig;
    WDF_COMMON_BUFFER_CONFIG commonBufferCfg;
    ULONG address;
    ULONG addressOffset;

    DbgPrint("TsiiInitDma()\n");

    deviceExtension = GetDeviceExtension(device);

    deviceExtension->maxTransferLength = TSII_FRAME_SIZE;
    deviceExtension->frameCount = TSII_HOST_FRAME_COUNT;

    WDF_DMA_ENABLER_CONFIG_INIT(&dmaConfig, WdfDmaProfileScatterGather, TSII_FRAME_SIZE);

    if (!NT_SUCCESS(WdfDmaEnablerCreate(deviceExtension->WdfDevice, &dmaConfig, WDF_NO_OBJECT_ATTRIBUTES,
                                        &deviceExtension->dmaEnabler)))
        return STATUS_INSUFFICIENT_RESOURCES;

    deviceExtension->commonBufferSize = 10 * TSII_HOST_FRAME_STRIDE;

    WDF_COMMON_BUFFER_CONFIG_INIT(&commonBufferCfg, FILE_32_BYTE_ALIGNMENT);

    if (WdfCommonBufferCreateWithConfig(deviceExtension->dmaEnabler, deviceExtension->commonBufferSize,
                                        &commonBufferCfg, WDF_NO_OBJECT_ATTRIBUTES,
                                        &deviceExtension->commonBuffer) != STATUS_SUCCESS)
        return STATUS_INSUFFICIENT_RESOURCES;

    deviceExtension->commonBufferBaseVA = (PUCHAR)WdfCommonBufferGetAlignedVirtualAddress(deviceExtension->commonBuffer);
    deviceExtension->commonBufferBaseLA = WdfCommonBufferGetAlignedLogicalAddress(deviceExtension->commonBuffer);

    /* move up to an 8 MB boundary (logical low part only) */
    address = (deviceExtension->commonBufferBaseLA.LowPart + (TSII_HOST_FRAME_STRIDE - 1)) & ~(TSII_HOST_FRAME_STRIDE - 1);
    addressOffset = address - deviceExtension->commonBufferBaseLA.LowPart;
    deviceExtension->commonBufferBaseLA.LowPart = address;
    deviceExtension->commonBufferBaseVA += addressOffset;

    InitCommonBuffer(deviceExtension->commonBufferBaseVA, deviceExtension->commonBufferBaseLA);

    return STATUS_SUCCESS;
}

/* 0x11390 InitCommonBuffer - write a TsiiFrameHeader into each host frame, fill the rest with idx + 10 */
VOID InitCommonBuffer(PUCHAR commonBufferVA, PHYSICAL_ADDRESS commonBufferLA)
{
    UCHAR idx;
    PUCHAR curFrame;
    ULONG sizeLeft;
    TsiiFrameHeader tsiiFrameHdr;

    tsiiFrameHdr.user.frameUserVirtualAddress = NULL;
    tsiiFrameHdr.user.videoSize = VIDEO_FRAME_SIZE;
    tsiiFrameHdr.user.audioSize = AUDIO_FRAME_SIZE;
    tsiiFrameHdr.user.dataSize = DATA_FRAME_SIZE;
    tsiiFrameHdr.user.bkgHorizOffset = 0;
    tsiiFrameHdr.user.bkgVertOffset = 0;
    tsiiFrameHdr.user.bkgWidth = 1920;
    tsiiFrameHdr.user.bkgHeight = 1080;
    tsiiFrameHdr.user.audioBlendChan0 = 0;
    tsiiFrameHdr.user.audioBlendChan1 = 0;
    tsiiFrameHdr.user.audioBlendChan2 = 0;
    tsiiFrameHdr.user.audioBlendChan3 = 0;
    tsiiFrameHdr.user.audioBlendChan4 = 0;
    tsiiFrameHdr.user.audioBlendChan5 = 0;

    tsiiFrameHdr.videoOffset = sizeof(TsiiFrameHeader);
    tsiiFrameHdr.audioOffset = TSII_ALIGN_512(tsiiFrameHdr.videoOffset + tsiiFrameHdr.user.videoSize);
    /* original defect: adds dataSize instead of audioSize, so dataOffset 0x7F1200 lies inside the audio */
    tsiiFrameHdr.dataOffset = TSII_ALIGN_512(tsiiFrameHdr.audioOffset + tsiiFrameHdr.user.dataSize);
    tsiiFrameHdr.videoFormat = 0;
    tsiiFrameHdr.audioFormat = 0;

    for (idx = 0; idx < TSII_HOST_FRAME_COUNT; idx++)
    {
        tsiiFrameHdr.user.hostIndex = idx;
        tsiiFrameHdr.hostFrameKernelLogicalAddress.HighPart = commonBufferLA.HighPart;
        tsiiFrameHdr.hostFrameKernelLogicalAddress.LowPart = commonBufferLA.LowPart + (idx << 23);

        curFrame = commonBufferVA + (idx << 23);
        tsiiFrameHdr.hostFrameKernelVirtualAddress = curFrame;

        *(PTsiiFrameHeader)curFrame = tsiiFrameHdr;
        curFrame += sizeof(TsiiFrameHeader);

        sizeLeft = TSII_HOST_FRAME_STRIDE - sizeof(TsiiFrameHeader);
        memset(curFrame, idx + 10, sizeLeft);
    }
}

/* 0x210A0 TsiiBusDriverCleanup - (the FDO's cleanup callback) */
VOID TsiiBusDriverCleanup(WDFOBJECT Object)
{
    UNREFERENCED_PARAMETER(Object);

    DbgPrint("TS_II_BUS Driver Cleanup\n");

    TSII_PAGED_CODE(611);
}

/* 0x21120 TsiiBusDeviceCleanup - (the driver object's cleanup callback) */
VOID TsiiBusDeviceCleanup(WDFOBJECT Object)
{
    UNREFERENCED_PARAMETER(Object);

    DbgPrint("TS_II_BUS Device Cleanup\n");

    TSII_PAGED_CODE(619);
}

/*
 * 0x11560 TsiiIsr
 * The PPC rings the host inbound doorbell (I2O 0x9C) with bit 30 (OUTBELL_MSGQ_INTR) when it has
 * queued upstream messages; clear it at 0xA0 and run the DPC.
 */
BOOLEAN TsiiIsr(WDFINTERRUPT irq, ULONG msgId)
{
    BOOLEAN irqHandled;
    BOOLEAN dpcQueued;
    ULONG irqStatus;
    PULONG irqStatusReg;
    PULONG irqClearAddr;

    UNREFERENCED_PARAMETER(msgId);

    irqHandled = FALSE;
    dpcQueued = FALSE;

    irqStatusReg = gPdx->i2oBaseAddress + (I2O_HOST_IBDB / sizeof(ULONG));
    irqClearAddr = gPdx->i2oBaseAddress + (I2O_HOST_IBDBCL / sizeof(ULONG));

    if ((irqStatus = READ_REGISTER_ULONG(irqStatusReg) & OUTBELL_REG_MASK) != 0)
    {
        if (irqStatus & OUTBELL_MSGQ_INTR)
        {
            irqHandled = TRUE;
            WRITE_REGISTER_ULONG(irqClearAddr, OUTBELL_MSGQ_INTR);
            dpcQueued = WdfInterruptQueueDpcForIsr(irq);
        }

        /* the IRQ test bit is the same bit (1 << 30), so it is cleared a second time */
        if (irqStatus & TEST_HOST_IRQ)
        {
            irqHandled = TRUE;
            WRITE_REGISTER_ULONG(irqClearAddr, TEST_HOST_IRQ);
        }
    }

    return irqHandled;
}

/* 0x11600 TsiiDpc - read the upstream queue and dispatch what came in */
VOID TsiiDpc(WDFINTERRUPT irq, WDFOBJECT device)
{
    UNREFERENCED_PARAMETER(irq);
    UNREFERENCED_PARAMETER(device);

    WdfSpinLockAcquire(gPdx->messaging.dpcSpinLock);
    if (ReceiveMessage())
        DispatchMessage();
    WdfSpinLockRelease(gPdx->messaging.dpcSpinLock);
}

/*
 * 0x11650 TsiiCreateNdisMiniportPdo
 * Child PDO for tsii_ndis.sys: device/hardware/compatible ID
 * {9cf7c715-2e6b-48b6-8495-4f1418782ab4}\TsiiNdis, text "TWC NDIS Miniport Driver" at location
 * {303ee428-8ded-4358-9cc2-8953495ef9a8}\TsiiBus (0x409), FILE_DEVICE_PHYSICAL_NETCARD,
 * removable/ejectable/surprise-removal-OK, UINumber 777.
 */
NTSTATUS TsiiCreateNdisMiniportPdo(WDFDEVICE hDevice, PDEVICE_OBJECT fdoDeviceObject)
{
    NTSTATUS status;
    PDEVICE_EXTENSION deviceExtension;
    PWDFDEVICE_INIT tsiiNdisInit;
    WDFDEVICE tsiiNdisChild;
    PCHILD_PDO_DEVICE_DATA tsiiNdisChildPdoData;
    WDF_OBJECT_ATTRIBUTES tsiiNdisPdoAttributes;
    WDF_DEVICE_PNP_CAPABILITIES pnpCaps;
    PDEVICE_OBJECT deviceObject;

    DECLARE_CONST_UNICODE_STRING(tsiiNdisDeviceId, L"{9cf7c715-2e6b-48b6-8495-4f1418782ab4}\\TsiiNdis\0");
    DECLARE_CONST_UNICODE_STRING(deviceLocation, L"{303ee428-8ded-4358-9cc2-8953495ef9a8}\\TsiiBus\0");
    DECLARE_UNICODE_STRING_SIZE(buffer, 200);

    deviceExtension = NULL;
    tsiiNdisInit = NULL;
    tsiiNdisChild = NULL;
    tsiiNdisChildPdoData = NULL;

    tsiiNdisInit = WdfPdoInitAllocate(hDevice);
    if (tsiiNdisInit == NULL)
    {
        DbgPrint("PDO WdfPdoInitAllocate failed - tsiiNdis\n");
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto Cleanup;
    }

    WdfDeviceInitSetDeviceType(tsiiNdisInit, FILE_DEVICE_PHYSICAL_NETCARD);

    status = WdfPdoInitAssignDeviceID(tsiiNdisInit, &tsiiNdisDeviceId);
    if (!NT_SUCCESS(status))
        goto Cleanup;

    status = WdfPdoInitAddHardwareID(tsiiNdisInit, &tsiiNdisDeviceId);
    if (!NT_SUCCESS(status))
        goto Cleanup;

    status = WdfPdoInitAddCompatibleID(tsiiNdisInit, &tsiiNdisDeviceId);
    if (!NT_SUCCESS(status))
        goto Cleanup;

    status = RtlUnicodeStringPrintf(&buffer, L"TWC NDIS Miniport Driver");
    if (!NT_SUCCESS(status))
        goto Cleanup;

    status = WdfPdoInitAddDeviceText(tsiiNdisInit, &buffer, &deviceLocation, 0x409);
    if (!NT_SUCCESS(status))
        goto Cleanup;

    WdfPdoInitSetDefaultLocale(tsiiNdisInit, 0x409);

    WDF_OBJECT_ATTRIBUTES_INIT(&tsiiNdisPdoAttributes);
    WDF_OBJECT_ATTRIBUTES_SET_CONTEXT_TYPE(&tsiiNdisPdoAttributes, CHILD_PDO_DEVICE_DATA);

    status = WdfDeviceCreate(&tsiiNdisInit, &tsiiNdisPdoAttributes, &tsiiNdisChild);
    if (!NT_SUCCESS(status))
    {
        WdfDeviceInitFree(tsiiNdisInit);
        tsiiNdisInit = NULL;
        DbgPrint("PDO NDIS WdfDeviceCreate() failed\n");
        goto Cleanup;
    }

    tsiiNdisChildPdoData = PdoGetChildData(tsiiNdisChild);
    tsiiNdisChildPdoData->InstanceNo = 1;

    deviceExtension = GetDeviceExtension(hDevice);

    deviceObject = WdfDeviceWdmGetDeviceObject(tsiiNdisChild);
    deviceObject->StackSize = fdoDeviceObject->StackSize + 1;

    WDF_DEVICE_PNP_CAPABILITIES_INIT(&pnpCaps);
    pnpCaps.Removable = WdfTrue;
    pnpCaps.EjectSupported = WdfTrue;
    pnpCaps.SurpriseRemovalOK = WdfTrue;
    pnpCaps.UINumber = 777;
    WdfDeviceSetPnpCapabilities(tsiiNdisChild, &pnpCaps);

    deviceExtension->ndisMpReady = FALSE;

    status = TsiiBusRegisterQueryInterface(tsiiNdisChild);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("PDO NDIS TsiiBusRegisterQueryInterface() failed\n");
        goto Cleanup;
    }

    status = WdfFdoAddStaticChild(hDevice, tsiiNdisChild);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("PDO NDIS WdoFdoAddStaticChild() failed\n");
        goto Cleanup;
    }

    DbgPrint("TSII Bus Ndis Child PDO created successfully\n");

    return status;

Cleanup:

    if (tsiiNdisInit != NULL)
    {
        DbgPrint("tsiiNdisInit cleanup\n");
        WdfDeviceInitFree(tsiiNdisInit);
    }

    /* original defect: deletes a child that may already have been added to the FDO */
    if (tsiiNdisChild != NULL)
    {
        DbgPrint("tsiiNdisChild cleanup\n");
        WdfObjectDelete(tsiiNdisChild);
    }

    return status;
}

/*
 * 0x11A60 TsiiBusRegisterQueryInterface
 * GUID_BUS_NDIS_INTERFACE_TSII on the child, imported (ImportInterface = TRUE): tsii_ndis passes in
 * its writeIpDataPacket and gets the bus functions in TsiiBusEvtDeviceProcessQueryInterfaceRequest.
 */
NTSTATUS TsiiBusRegisterQueryInterface(WDFDEVICE tsiiNdisChild)
{
    NTSTATUS status;
    TSII_BUS_NDIS_INTERFACE tsiiBusNdisInterface;
    WDF_QUERY_INTERFACE_CONFIG qiConfig;

    tsiiBusNdisInterface.writeIpDataPacket = NULL;
    tsiiBusNdisInterface.mpDriverEnabled = NULL;
    tsiiBusNdisInterface.mpDriverDisabled = NULL;

    tsiiBusNdisInterface.InterfaceHeader.Size = sizeof(TSII_BUS_NDIS_INTERFACE);
    tsiiBusNdisInterface.InterfaceHeader.Version = 1;
    tsiiBusNdisInterface.InterfaceHeader.Context = (PVOID)tsiiNdisChild;
    tsiiBusNdisInterface.InterfaceHeader.InterfaceReference = WdfDeviceInterfaceReferenceNoOp;
    tsiiBusNdisInterface.InterfaceHeader.InterfaceDereference = WdfDeviceInterfaceDereferenceNoOp;

    tsiiBusNdisInterface.queryNicConfig = TsiiNdisQueryNicConfiguration;

    WDF_QUERY_INTERFACE_CONFIG_INIT(&qiConfig, (PINTERFACE)&tsiiBusNdisInterface,
                                    &GUID_BUS_NDIS_INTERFACE_TSII, NULL);
    qiConfig.ImportInterface = TRUE;
    qiConfig.EvtDeviceProcessQueryInterfaceRequest = TsiiBusEvtDeviceProcessQueryInterfaceRequest;

    status = WdfDeviceAddQueryInterface(tsiiNdisChild, &qiConfig);
    if (!NT_SUCCESS(status))
        DbgPrint("WdfDeviceAddQueryInterface() failed\n");
    else
        DbgPrint("WdfDeviceAddQueryInterface() success\n");

    return status;
}

/* 0x11B10 TsiiBusEvtDeviceProcessQueryInterfaceRequest - swap function pointers with tsii_ndis */
NTSTATUS TsiiBusEvtDeviceProcessQueryInterfaceRequest(WDFDEVICE Device, LPGUID InterfaceType,
                                                      PINTERFACE ExposedInterface,
                                                      PVOID ExposedInterfaceSpecificData)
{
    PTSII_BUS_NDIS_INTERFACE tsiiBusNdisInterface;

    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(InterfaceType);
    UNREFERENCED_PARAMETER(ExposedInterfaceSpecificData);

    tsiiBusNdisInterface = (PTSII_BUS_NDIS_INTERFACE)ExposedInterface;

    gPdx->fnWriteIpData = tsiiBusNdisInterface->writeIpDataPacket;

    tsiiBusNdisInterface->queryNicConfig = TsiiNdisQueryNicConfiguration;
    tsiiBusNdisInterface->mpDriverEnabled = TsiiNdisMpDriverEnabled;
    tsiiBusNdisInterface->mpDriverDisabled = TsiiNdisMpDriverDisabled;

    return STATUS_SUCCESS;
}

/*
 * 0x11B60 TsiiBusEvtDeviceFileCreate
 * \Blender, \Board, \OfflineDecoder, \Switcher (case-insensitive); \OnlineDecoder and \NullDecoder
 * are set up but never compared.
 */
VOID TsiiBusEvtDeviceFileCreate(WDFDEVICE Device, WDFREQUEST Request, WDFFILEOBJECT FileObject)
{
    NTSTATUS status;
    PCUNICODE_STRING pName;
    UNICODE_STRING blender;
    UNICODE_STRING board;
    UNICODE_STRING onlineDecoder;
    UNICODE_STRING offlineDecoder;
    UNICODE_STRING nullDecoder;
    UNICODE_STRING switcher;

    UNREFERENCED_PARAMETER(Device);

    status = STATUS_SUCCESS;

    RtlInitUnicodeString(&blender, L"\\Blender");
    RtlInitUnicodeString(&board, L"\\Board");
    RtlInitUnicodeString(&onlineDecoder, L"\\OnlineDecoder");
    RtlInitUnicodeString(&offlineDecoder, L"\\OfflineDecoder");
    RtlInitUnicodeString(&nullDecoder, L"\\NullDecoder");
    RtlInitUnicodeString(&switcher, L"\\Switcher");

    pName = WdfFileObjectGetFileName(WdfRequestGetFileObject(Request));

    /* original defect: an open failure is overwritten by the permission request's status */
    if (RtlCompareUnicodeString(pName, &blender, TRUE) == 0)
    {
        if (!gPdx->blender.opened)
        {
            status = BlenderOpen();
            if (!NT_SUCCESS(status))
            {
                DbgPrint("BlenderOpen failed!!!\n");
                status = STATUS_UNSUCCESSFUL;
            }
        }

        status = RequestBlenderPermissions(Request, FileObject);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Blender already open with control permissions!!!\n");
            status = STATUS_UNSUCCESSFUL;
        }
    }
    else if (RtlCompareUnicodeString(pName, &board, TRUE) == 0)
    {
        if (!gPdx->board.opened)
        {
            status = BoardOpen();
            if (!NT_SUCCESS(status))
            {
                /* original defect: copy-paste message */
                DbgPrint("BlenderOpen failed!!!\n");
                status = STATUS_UNSUCCESSFUL;
            }
        }

        status = RequestBoardPermissions(Request, FileObject);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Board already open with control permissions!!!\n");
            status = STATUS_UNSUCCESSFUL;
        }
    }
    else if (RtlCompareUnicodeString(pName, &offlineDecoder, TRUE) == 0)
    {
        if (!gPdx->offlineDecoder.opened)
        {
            status = OfflineDecoderOpen();
            if (!NT_SUCCESS(status))
            {
                DbgPrint("OfflineDecoder failed!!!\n");
                status = STATUS_UNSUCCESSFUL;
            }
        }

        status = RequestOfflineDecoderPermissions(Request, FileObject);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("OfflineDecoder already open with control permissions!!!\n");
            status = STATUS_UNSUCCESSFUL;
        }
    }
    else if (RtlCompareUnicodeString(pName, &switcher, TRUE) == 0)
    {
        if (!gPdx->switcher.opened)
        {
            status = SwitcherOpen();
            if (!NT_SUCCESS(status))
            {
                DbgPrint("Switcher Open failed!!!\n");
                status = STATUS_UNSUCCESSFUL;
            }
        }

        status = RequestSwitcherPermissions(Request, FileObject);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Switcher already open with control permissions!!!\n");
            status = STATUS_UNSUCCESSFUL;
        }
    }
    else
    {
        /* original defect: the open still succeeds */
        DbgPrint("TS_II_BUS Device functionality not supported()\n");
    }

    WdfRequestComplete(Request, status);
}

/* 0x11DD0 TsiiBusEvtFileCleanup - drop the handle's permissions; the last one closes the sub-device */
VOID TsiiBusEvtFileCleanup(WDFFILEOBJECT FileObject)
{
    PWDFFILEOBJECT_CONTEXT fileContext;

    fileContext = GetWdfFileContext(FileObject);

    if (fileContext->object == Blender)
    {
        RemoveBlenderPermissions(FileObject);
        if (gPdx->permissionsTable.blenderRefCnt == 0)
        {
            DbgPrint("Closing Blender\n");
            if (gPdx->blender.opened)
                BlenderClose(false);
            gPdx->blender.pid = NULL;
        }
    }

    if (fileContext->object == Board)
    {
        RemoveBoardPermissions(FileObject);
        if (gPdx->permissionsTable.boardRefCnt == 0)
        {
            DbgPrint("Closing Board\n");
            if (gPdx->board.opened)
                BoardClose();
            gPdx->board.pid = NULL;
        }
    }

    if (fileContext->object == OfflineDecoder)
    {
        RemoveOfflineDecoderPermissions(FileObject);
        if (gPdx->permissionsTable.offlineDecoderRefCnt == 0)
        {
            DbgPrint("Closing Offline Decoder\n");
            if (gPdx->offlineDecoder.opened)
                gPdx->offlineDecoder.opened = FALSE;
            gPdx->offlineDecoder.pid = NULL;
        }
    }

    if (fileContext->object == Switcher)
    {
        RemoveSwitcherPermissions(FileObject);
        /* original defect: tests the Control flag, not the reference count */
        if (!gPdx->permissionsTable.switcher)
        {
            DbgPrint("Closing Switcher\n");
            if (gPdx->switcher.opened)
                gPdx->switcher.opened = FALSE;
            gPdx->switcher.pid = NULL;
        }
    }
}

/*
 * TsiiBusEvtDeviceFileClose - empty. In the original the linker folded it (/OPT:ICF) with
 * WdfDeviceInterfaceReferenceNoOp/DereferenceNoOp at 0x12B70.
 */
VOID TsiiBusEvtDeviceFileClose(WDFFILEOBJECT FileObject)
{
    UNREFERENCED_PARAMETER(FileObject);
}

/* 0x11F70 RingPpcDoorbell - write bit 30 to the given doorbell (I2O_HOST_OBDB: PPC inbound) */
VOID RingPpcDoorbell(PULONG irqRegister)
{
    WRITE_REGISTER_ULONG(irqRegister, INBELL_MSGQ_INTR);
}

/* 0x11F90 TsiiCanceledOnQueue */
VOID TsiiCanceledOnQueue(WDFQUEUE Queue, WDFREQUEST Request)
{
    DbgPrint("TsiiCanceledOnQueue()\n");

    if (Queue == gPdx->signalPendingQueue)
        DbgPrint("SignalPendingQueue cancelled request\n");
    else if (Queue == gPdx->pendingQueue)
        DbgPrint("PendingQueue cancelled request\n");
    else if (Queue == gPdx->flashQueue)
        DbgPrint("FlashQueue cancelled request\n");

    WdfRequestCompleteWithInformation(Request, STATUS_CANCELLED, 0);
}

/* 0x12020 TsiiBusEvtIoDeviceControl - 27 IOCTLs; buffers are checked by the handlers */
VOID TsiiBusEvtIoDeviceControl(WDFQUEUE Queue, WDFREQUEST Request, size_t OutputBufferLength,
                               size_t InputBufferLength, ULONG IoControlCode)
{
    NTSTATUS status;
    PTsiiMsgHeader msgHdr;
    PULONG irqRegister;
    PULONG incomingIrqRegister;
    PULONG irqClearAddr;
    ULONG irqValue;
    IP_DATA_PACKET packet;

    UNREFERENCED_PARAMETER(Queue);
    UNREFERENCED_PARAMETER(OutputBufferLength);
    UNREFERENCED_PARAMETER(InputBufferLength);

    status = STATUS_SUCCESS;
    msgHdr = NULL;

    switch (IoControlCode)
    {
    case IOCTL_TSII_FLASH_READ_FIRMWARE:
        ReadFirmware(Request);
        break;

    case IOCTL_TSII_FLASH_WRITE_FIRMWARE:
        WriteFirmware(Request);
        break;

    case IOCTL_TSII_FLASH_ERASE_FIRMWARE:
        EraseFirmware(Request);
        break;

    case IOCTL_TSII_GET_BOARD_INFO:
        GetBoardInfo(Request);
        break;

    case IOCTL_TSII_BOARD_SIGNAL_AT_TIMECODE:
        SignalAtTimeCode(Request);
        break;

    case IOCTL_TSII_BOARD_SIGNAL_IN_FRAMES:
        SignalInFrames(Request);
        break;

    case IOCTL_TSII_BOARD_CANCEL_TIMECODE:
        CancelTimeCode(Request);
        break;

    case IOCTL_TSII_BOARD_QUERY_TIMECODE:
        QueryTimeCode(Request);
        break;

    case IOCTL_TSII_BOARD_QUERY_PERFORMANCE:
        QueryPerformance(Request);
        break;

    case IOCTL_TSII_BOARD_UPDATE_TIME:
        UpdateTime(Request);
        break;

    case IOCTL_TSII_CFG_ADD:
        ConfigAdd(Request);
        break;

    case IOCTL_TSII_CFG_REMOVE:
        ConfigRemove(Request);
        break;

    case IOCTL_TSII_CFG_UPDATE:
        ConfigUpdate(Request);
        break;

    case IOCTL_TSII_CFG_INIT:
        ConfigInit(Request);
        break;

    case IOCTL_TSII_CFG_DONE:
        ConfigComplete(Request);
        break;

    case IOCTL_TSII_GET_HEALTH:
        GetHealthInfo(Request);
        break;

    case IOCTL_TSII_LISTEN_FOR_HEALTH_EVENTS:
        ListenForHealthEvents(Request);
        break;

    case IOCTL_TSII_BLENDER_START:
        BlenderStart(Request);
        break;

    case IOCTL_TSII_BLENDER_GET:
        BlenderHandleGetFrameRequest(Request);
        break;

    case IOCTL_TSII_BLENDER_PUT:
        BlenderPutTsiiFrame(Request);
        break;

    case IOCTL_TSII_DECODER_PUT_MPEG_PACKET:
        OfflineDecoderPutMpegPacket(Request);
        break;

    case IOCTL_TSII_SWITCHER_SWITCH_SOURCE:
        Switch(Request);
        break;

    case IOCTL_TSII_SWITCHER_FORCE_SWITCH_SOURCE:
        ForceSwitch(Request);
        break;

    case IOCTL_TSII_GET_TEST:
        DbgPrint("IOCTL_TSII_GET_TEST\n");
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        break;

    case IOCTL_TSII_PUT_TEST:
        DbgPrint("IOCTL_TSII_PUT_TEST\n");
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        break;

    case IOCTL_TSII_IRQ_TEST:
        DbgPrint("IRQ TEST\n");
        irqRegister = gPdx->i2oBaseAddress + (I2O_HOST_OBDB / sizeof(ULONG));
        incomingIrqRegister = gPdx->i2oBaseAddress + (I2O_HOST_IBDB / sizeof(ULONG));
        irqValue = READ_REGISTER_ULONG(incomingIrqRegister);
        irqClearAddr = gPdx->i2oBaseAddress + (I2O_HOST_IBDBCL / sizeof(ULONG));
        WRITE_REGISTER_ULONG(irqClearAddr, OUTBELL_MSGQ_INTR);
        irqValue = READ_REGISTER_ULONG(incomingIrqRegister);
        RingPpcDoorbell(irqRegister);
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        break;

    case IOCTL_TSII_MESSAGING_TEST:
        /* push a dummy 2632-byte datagram of 0x0F into tsii_ndis */
        DbgPrint("MESSAGING TEST\n");
        packet.payloadCount = sizeof(packet.payload);
        memset(packet.payload, 0x0F, sizeof(packet.payload));
        /* original defect: no check that tsii_ndis has imported the interface */
        gPdx->fnWriteIpData(packet, gPdx->mpAdapter);
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        break;

    default:
        /* original defect: unknown IOCTLs are never completed */
        status = STATUS_INVALID_DEVICE_REQUEST;
        break;
    }
}

/* 0x125D0 SendDispatcherDriverInitCmd - DISPATCHER_DRIVER_INIT_CMD with the time as Unix seconds */
VOID SendDispatcherDriverInitCmd(VOID)
{
    LARGE_INTEGER sysTime;
    TsiiDriverInitMsg msg;

    KeQuerySystemTime(&sysTime);

    msg.header.command = DISPATCHER_DRIVER_INIT_CMD;
    msg.header.opcode = DISPATCHER_OPCODE;
    msg.header.msgSize = sizeof(TsiiDriverInitMsg);
    msg.header.signature = TSII_MSG_SIGNATURE_BE;
    msg.header.dmaPtr = 0;
    msg.header.dmaSize = 0;
    /* 100 ns units since 1601 -> seconds since 1970 */
    msg.currentTime = RtlUlongByteSwap((ULONG)((sysTime.QuadPart - 116444736000000000LL) / 10000000));

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg.header);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);

    RingPpcDoorbell(gPdx->i2oBaseAddress + (I2O_HOST_OBDB / sizeof(ULONG)));
}

/* 0x126C0 SendDispatcherDriverShutdownCmd - stops the VITC updates */
VOID SendDispatcherDriverShutdownCmd(VOID)
{
    TsiiDriverShutdownMsg msg;

    msg.header.command = DISPATCHER_DRIVER_SHUTDOWN_CMD;
    msg.header.opcode = DISPATCHER_OPCODE;
    msg.header.msgSize = sizeof(TsiiDriverShutdownMsg);
    msg.header.signature = TSII_MSG_SIGNATURE_BE;
    msg.header.dmaPtr = 0;
    msg.header.dmaSize = 0;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg.header);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);

    RingPpcDoorbell(gPdx->i2oBaseAddress + (I2O_HOST_OBDB / sizeof(ULONG)));
}

/* 0x12760 SendDecoderStartHealthCmd - CONFIG_OPCODE / CFGRPT_START */
VOID SendDecoderStartHealthCmd(VOID)
{
    TsiiMsgHeader msg;

    msg.command = CFGRPT_START;
    msg.opcode = CONFIG_OPCODE;
    msg.msgSize = sizeof(TsiiMsgHeader);
    msg.signature = TSII_MSG_SIGNATURE_BE;
    msg.dmaPtr = 0;
    msg.dmaSize = 0;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);

    RingPpcDoorbell(gPdx->i2oBaseAddress + (I2O_HOST_OBDB / sizeof(ULONG)));
}

/* 0x127E0 SendDecoderStopHealthCmd - CONFIG_OPCODE / CFGRPT_STOP */
VOID SendDecoderStopHealthCmd(VOID)
{
    TsiiMsgHeader msg;

    msg.command = CFGRPT_STOP;
    msg.opcode = CONFIG_OPCODE;
    msg.msgSize = sizeof(TsiiMsgHeader);
    msg.signature = TSII_MSG_SIGNATURE_BE;
    msg.dmaPtr = 0;
    msg.dmaSize = 0;

    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);

    RingPpcDoorbell(gPdx->i2oBaseAddress + (I2O_HOST_OBDB / sizeof(ULONG)));
}

/* 0x12890 TsiiIrqEnable - unmask the doorbell interrupt (I2O 0x34 = 0) */
NTSTATUS TsiiIrqEnable(WDFINTERRUPT irq, WDFDEVICE device)
{
    UNREFERENCED_PARAMETER(irq);
    UNREFERENCED_PARAMETER(device);

    DbgPrint("TS_II_BUS: TsiiIrqEnable\n");

    WRITE_REGISTER_ULONG(gPdx->i2oBaseAddress + (I2O_HOST_IRQ_MASK / sizeof(ULONG)), I2O_HOST_IBDB_IRQ_ENABLE);

    return STATUS_SUCCESS;
}

/* 0x128F0 TsiiIrqDisable - mask it (I2O 0x34 = 2) */
NTSTATUS TsiiIrqDisable(WDFINTERRUPT irq, WDFDEVICE device)
{
    UNREFERENCED_PARAMETER(irq);
    UNREFERENCED_PARAMETER(device);

    WRITE_REGISTER_ULONG(gPdx->i2oBaseAddress + (I2O_HOST_IRQ_MASK / sizeof(ULONG)), I2O_HOST_IBDB_IRQ_DISABLE);

    DbgPrint("TS_II_BUS: TsiiIrqDisable() complete\n");

    return STATUS_SUCCESS;
}

/* 0x12950 TsiiPrintPowerState */
VOID TsiiPrintPowerState(WDF_POWER_DEVICE_STATE state)
{
    switch (state)
    {
    case WdfPowerDeviceInvalid:
        DbgPrint("previous power state: DeviceInvalid\n");
        break;
    case WdfPowerDeviceD0:
        DbgPrint("previous power state: D0\n");
        break;
    case WdfPowerDeviceD1:
        DbgPrint(" previous power state: D1\n");
        break;
    case WdfPowerDeviceD2:
        DbgPrint("previous power state: D2\n");
        break;
    case WdfPowerDeviceD3:
        DbgPrint("previous power state: D3\n");
        break;
    case WdfPowerDeviceD3Final:
        DbgPrint("previous power state: D3Final\n");
        break;
    case WdfPowerDevicePrepareForHibernation:
        DbgPrint("previous power state: PrepareForHibernation\n");
        break;
    case WdfPowerDeviceMaximum:
        DbgPrint("previous power state: Maximum\n");
        break;
    default:
        break;
    }
}

/* 0x12A20 TsiiBusEvtDeviceD0EntryPostIrqsEnabled */
NTSTATUS TsiiBusEvtDeviceD0EntryPostIrqsEnabled(WDFDEVICE device, WDF_POWER_DEVICE_STATE previousState)
{
    UNREFERENCED_PARAMETER(device);

    DbgPrint("TS_II_BUS: TsiiBusEvtDeviceD0EntryPostIrqsEnabled()\n");
    TsiiPrintPowerState(previousState);

    return STATUS_SUCCESS;
}

/* 0x12A50 TsiiBusEvtDeviceD0ExitPreIrqsDisabled */
NTSTATUS TsiiBusEvtDeviceD0ExitPreIrqsDisabled(WDFDEVICE device, WDF_POWER_DEVICE_STATE targetState)
{
    UNREFERENCED_PARAMETER(device);

    DbgPrint("TS_II_BUS: TsiiBusEvtDeviceD0ExitPreIrqsDisabled()\n");
    TsiiPrintPowerState(targetState);

    return STATUS_SUCCESS;
}

/*
 * 0x211A0 TsiiBusEvtDevicePrepareHardware
 * First memory BAR = BAR0 (shared memory; message queue admin blocks at TSII_MSGQ_START, downstream
 * then upstream, offsets big-endian), second = BAR2 (I2O registers, flash at +16 MB, 16 MB long).
 */
NTSTATUS TsiiBusEvtDevicePrepareHardware(WDFDEVICE Device, WDFCMRESLIST Resources,
                                         WDFCMRESLIST ResourcesTranslated)
{
    NTSTATUS status;
    ULONG i;
    ULONG numberOfBars;
    BOOLEAN gotBar0Resource;
    BOOLEAN gotBar2Resource;
    BOOLEAN gotIrqResource;
    PCM_PARTIAL_RESOURCE_DESCRIPTOR desc;

    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(Resources);

    numberOfBars = 0;
    gotBar0Resource = FALSE;
    gotBar2Resource = FALSE;
    gotIrqResource = FALSE;
    status = STATUS_SUCCESS;

    TSII_PAGED_CODE(1700);

    DbgPrint("TS_II_BUS EvtDevicePrepareHardware\n");

    for (i = 0; i < WdfCmResourceListGetCount(ResourcesTranslated); i++)
    {
        desc = WdfCmResourceListGetDescriptor(ResourcesTranslated, i);

        switch (desc->Type)
        {
        case CmResourceTypeMemory:
            if (numberOfBars == 0)
            {
                gPdx->bar0PhysAddress = desc->u.Memory.Start;
                gPdx->bar0VirtualAddress = (PULONG)MmMapIoSpace(desc->u.Memory.Start, desc->u.Memory.Length,
                                                                MmNonCached);
                gPdx->bar0MemorySize = desc->u.Memory.Length;

                gPdx->tsiiDownstreamQAdmin = (PTsiiMsgqAdmin)((PUCHAR)gPdx->bar0VirtualAddress + TSII_MSGQ_START
                                                              + TSII_MSGQ_DS_START_OFFSET);
                gPdx->tsiiDownstreamQBufStart = (PULONG)((PUCHAR)gPdx->bar0VirtualAddress
                                                         + RtlUlongByteSwap(gPdx->tsiiDownstreamQAdmin->start));
                gPdx->tsiiDownstreamQBufEnd = (PULONG)((PUCHAR)gPdx->bar0VirtualAddress
                                                       + RtlUlongByteSwap(gPdx->tsiiDownstreamQAdmin->end));

                gPdx->tsiiUpstreamQAdmin = (PTsiiMsgqAdmin)((PUCHAR)gPdx->bar0VirtualAddress + TSII_MSGQ_START
                                                            + TSII_MSGQ_US_START_OFFSET);
                gPdx->tsiiUpstreamQBufStart = (PULONG)((PUCHAR)gPdx->bar0VirtualAddress
                                                       + RtlUlongByteSwap(gPdx->tsiiUpstreamQAdmin->start));
                gPdx->tsiiUpstreamQBufEnd = (PULONG)((PUCHAR)gPdx->bar0VirtualAddress
                                                     + RtlUlongByteSwap(gPdx->tsiiUpstreamQAdmin->end));

                DbgPrint("US Q Admin: 0x%x, Start: 0x%x End: 0x%x\n", gPdx->tsiiUpstreamQAdmin,
                         gPdx->tsiiUpstreamQBufStart, gPdx->tsiiUpstreamQBufEnd);

                gotBar0Resource = TRUE;
            }
            else if (numberOfBars == 1)
            {
                gPdx->bar2PhysAddress = desc->u.Memory.Start;
                gPdx->bar2VirtualAddress = (PULONG)MmMapIoSpace(desc->u.Memory.Start, desc->u.Memory.Length,
                                                                MmNonCached);
                gPdx->bar2MemorySize = desc->u.Memory.Length;

                gPdx->i2oBaseAddress = gPdx->bar2VirtualAddress;

                gPdx->board.flashBaseAddress = (PUSHORT)((PUCHAR)gPdx->bar2VirtualAddress + HW_FLASH_REGION_OFFSET);
                gPdx->board.flashEndAddress = gPdx->board.flashBaseAddress + (HW_FLASH_REGION_LEN / sizeof(USHORT));

                gotBar2Resource = TRUE;
            }

            numberOfBars++;
            break;

        case CmResourceTypeInterrupt:
            if (desc->Flags & CM_RESOURCE_INTERRUPT_MESSAGE)
            {
                DbgPrint("Messaging IRQ - Not Supported by this driver...yet!\n");
            }
            else
            {
                gPdx->irqVector = desc->u.Interrupt.Vector;
                gPdx->irqLevel = (UCHAR)desc->u.Interrupt.Level;
                gPdx->irqAffinity = desc->u.Interrupt.Affinity;
                gotIrqResource = TRUE;
            }
            break;

        default:
            break;
        }
    }

    if (!gotBar0Resource || !gotBar2Resource || !gotIrqResource)
        return STATUS_DEVICE_CONFIGURATION_ERROR;

    return status;
}

/* 0x214D0 TsiiBusEvtDeviceReleaseHardware */
NTSTATUS TsiiBusEvtDeviceReleaseHardware(WDFDEVICE Device, WDFCMRESLIST ResourcesTranslated)
{
    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(ResourcesTranslated);

    TSII_PAGED_CODE(1816);

    DbgPrint("TS_II_BUS EvtDeviceReleaseHardware\n");

    if (gPdx->bar0VirtualAddress != NULL)
    {
        MmUnmapIoSpace(gPdx->bar0VirtualAddress, gPdx->bar0MemorySize);
        gPdx->bar0VirtualAddress = NULL;
    }

    if (gPdx->bar2VirtualAddress != NULL)
    {
        MmUnmapIoSpace(gPdx->bar2VirtualAddress, gPdx->bar2MemorySize);
        gPdx->bar2VirtualAddress = NULL;
    }

    return STATUS_SUCCESS;
}

/* 0x12B80 TsiiBusEvtDeviceD0Entry - messaging, blender, DRIVER_INIT to the PPC, health reports on */
NTSTATUS TsiiBusEvtDeviceD0Entry(WDFDEVICE Device, WDF_POWER_DEVICE_STATE PreviousState)
{
    NTSTATUS status;

    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(PreviousState);

    status = STATUS_SUCCESS;

    /* original defect: a messaging init failure is ignored */
    if (InitSharedMessageBuffer())
    {
        status = BlenderInit();
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to initialize Blender!\n");
            return STATUS_DEVICE_CONFIGURATION_ERROR;
        }

        SendDispatcherDriverInitCmd();
    }

    if (!InitHealth())
    {
        DbgPrint("Unable to initialize health sub-system\n");
        return STATUS_UNSUCCESSFUL;
    }

    SendDecoderStartHealthCmd();

    return status;
}

/* 0x12C00 CleanupPdos - report the TsiiNdis child missing */
VOID CleanupPdos(VOID)
{
    NTSTATUS status;
    WDFDEVICE hChild;
    int childCnt;

    childCnt = 0;

    DbgPrint("Removing child PDOs...\r\n");

    hChild = NULL;

    WdfFdoLockStaticChildListForIteration(gPdx->WdfDevice);

    while ((hChild = WdfFdoRetrieveNextStaticChild(gPdx->WdfDevice, hChild, WdfRetrieveAddedChildren)) != NULL)
    {
        status = WdfPdoMarkMissing(hChild);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfPdoMarkMissing failed 0x%x\n", status);
            break;
        }

        DbgPrint("Removed NDIS child PDO...\n");

        childCnt++;
        if (childCnt > 1)
            DbgPrint("There are more than one child PDOs attached to the bus driver!\r\n");
    }

    WdfFdoUnlockStaticChildListFromIteration(gPdx->WdfDevice);
}

/* 0x12CC0 TsiiBusEvtDeviceD0Exit */
NTSTATUS TsiiBusEvtDeviceD0Exit(WDFDEVICE Device, WDF_POWER_DEVICE_STATE PreviousState)
{
    UNREFERENCED_PARAMETER(Device);

    TsiiPrintPowerState(PreviousState);

    DbgPrint("Turning off Ip spiggot\n");
    SendOfflineDecoderIpShutdownCmd();

    DbgPrint("Cleaning up child PDOs\n");
    CleanupPdos();

    DbgPrint("Turning off Health Updates\n");
    SendDecoderStopHealthCmd();
    UnInitHealth();

    DbgPrint("Turning off VITC Updates\n");
    SendDispatcherDriverShutdownCmd();

    BlenderUninit();
    UninitSharedMessageBuffer();

    gPdx->ppcFreeFrameQueue.Uninit();

    /* original defect: the common buffer handle is dropped, not deleted (WDF frees it with the device) */
    gPdx->commonBuffer = NULL;

    return STATUS_SUCCESS;
}

/*
 * 0x12D60 ConfigAdd - IOCTL_TSII_CFG_ADD: park on configQueue for the config thread.
 * original defect (all Config* and GetHealthInfo): after forwarding the request to configQueue and
 * spawning the job, it is completed here too, and the config thread completes it again.
 */
VOID ConfigAdd(WDFREQUEST request)
{
    NTSTATUS status;

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    status = SpawnConfigJob(CFGADD);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("SPAWN CONFIG JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x12E20 ConfigRemove - IOCTL_TSII_CFG_REMOVE */
VOID ConfigRemove(WDFREQUEST request)
{
    NTSTATUS status;

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    status = SpawnConfigJob(CFGREMOVE);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("SPAWN CONFIG JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x12EE0 ConfigUpdate - IOCTL_TSII_CFG_UPDATE */
VOID ConfigUpdate(WDFREQUEST request)
{
    NTSTATUS status;

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    status = SpawnConfigJob(CFGUPDATE);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("SPAWN CONFIG JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x12FA0 ConfigInit - IOCTL_TSII_CFG_INIT */
VOID ConfigInit(WDFREQUEST request)
{
    NTSTATUS status;

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    status = SpawnConfigJob(CFGINIT);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("SPAWN CONFIG JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x13080 ConfigComplete - IOCTL_TSII_CFG_DONE */
VOID ConfigComplete(WDFREQUEST request)
{
    NTSTATUS status;

    if (!gPdx->board.opened)
    {
        DbgPrint("Board isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    status = SpawnConfigJob(CFGDONE);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("SPAWN CONFIG JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x131C0 GetHealthInfo - IOCTL_TSII_GET_HEALTH */
VOID GetHealthInfo(WDFREQUEST request)
{
    NTSTATUS status;

    if (!gPdx->board.opened)
    {
        DbgPrint("Decoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    status = SpawnConfigJob(HEALTHINFO);
    if (!NT_SUCCESS(status))
    {
        DbgPrint("SPAWN HEALTHSTATUS JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }

    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x13280 ListenForHealthEvents - IOCTL_TSII_LISTEN_FOR_HEALTH_EVENTS: parked until SignalHealthEvent */
VOID ListenForHealthEvents(WDFREQUEST request)
{
    if (!gPdx->board.opened)
    {
        DbgPrint("Decoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }

    if (!NT_SUCCESS(WdfRequestForwardToIoQueue(request, gPdx->healthPendingQueue)))
    {
        DbgPrint("Unable to enqueue request onto healthPendingQueue\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }
}
