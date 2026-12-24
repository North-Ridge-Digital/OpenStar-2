/*
 * tsii_encoder.cpp - driver entry, PnP/power, interrupt and IOCTL front ends of tsii_encoder.sys
 * 1.0.9 ("TWC TS_II ENCODER Interface", PCI\VEN_1015&DEV_0002, MISTRAL encoder card,
 * IntelliStar 2 HD).
 *
 * Authors: The 3D Crew (the in-house IntelliStar developer group, Atlanta). Reconstruction of
 * c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_encoder_driver_project\sys\tsii_encoder.cpp
 * from the 1.0.9 checked build and its PDB. Functions in the original line order; each carries
 * the original address. INFERRED marks guesses; "original defect" marks behaviour kept on purpose.
 *
 * Device: \Device\TS_II_ENCODER, symbolic link \DosDevices\TS_II_ENCODER; the only file name
 * meant to be accepted is \TS_II_Encoder (\\.\TS_II_ENCODER\TS_II_Encoder).
 */
#include "tsii_precomp.h"
#include "tsii_encoder_wdf.h"

#pragma alloc_text(INIT, DriverEntry)
#pragma alloc_text(PAGE, TsiiEncoderEvtDeviceAdd)
#pragma alloc_text(PAGE, TsiiEncoderDriverCleanup)
#pragma alloc_text(PAGE, TsiiEncoderDeviceCleanup)
#pragma alloc_text(PAGE, TsiiEncoderEvtDevicePrepareHardware)
#pragma alloc_text(PAGE, TsiiEncoderEvtDeviceReleaseHardware)

DECLARE_CONST_UNICODE_STRING(symLinkName, L"\\DosDevices\\TS_II_ENCODER");
DECLARE_CONST_UNICODE_STRING(tsiiEncoderDeviceName, L"\\Device\\TS_II_ENCODER");

PDEVICE_EXTENSION gPdx = NULL;

/* 0x17F10 DriverEntry */
NTSTATUS
DriverEntry(
    PDRIVER_OBJECT DriverObject,
    PUNICODE_STRING RegistryPath
    )
{
    NTSTATUS status;
    WDF_OBJECT_ATTRIBUTES attributes;
    WDFDRIVER driver;
    WDF_DRIVER_CONFIG config;

    WDF_DRIVER_CONFIG_INIT(&config, TsiiEncoderEvtDeviceAdd);
    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    /* original defect: the driver object gets the *device* cleanup routine and the device
     * object the *driver* one (TsiiEncoderEvtDeviceAdd); both only print. */
    attributes.EvtCleanupCallback = TsiiEncoderDeviceCleanup;
    status = WdfDriverCreate(DriverObject, RegistryPath, &attributes, &config, &driver);
    if (!NT_SUCCESS(status)) {
        DbgPrint("WdfDriverCreate failed with status 0x%x\n", status);
    } else {
        DbgPrint("TSII Encoder DriverEntry() comleted with success\n");
    }
    return status;
}

/* 0x17190 TsiiEncoderEvtDeviceAdd -- one FDO with a fixed name, a parallel default queue for
 * the IOCTLs, three manual queues the worker threads pick requests from, and the interrupt. */
NTSTATUS
TsiiEncoderEvtDeviceAdd(
    WDFDRIVER Driver,
    PWDFDEVICE_INIT DeviceInit
    )
{
    NTSTATUS status = STATUS_SUCCESS;
    WDF_PNPPOWER_EVENT_CALLBACKS pnpPowerCallbacks;
    WDF_OBJECT_ATTRIBUTES fdoAttributes;
    WDF_OBJECT_ATTRIBUTES fileObjectAttribs;
    WDF_FILEOBJECT_CONFIG fileObjectCfg;
    WDFDEVICE hDevice;
    PDEVICE_EXTENSION deviceExtension;
    WDF_IO_QUEUE_CONFIG tsiiQueueCfg;
    WDFQUEUE tsiiQueue;
    WDF_IO_QUEUE_CONFIG flashQueueCfg;
    WDF_IO_QUEUE_CONFIG configQueueCfg;
    WDF_IO_QUEUE_CONFIG healthQueueCfg;
    WDF_INTERRUPT_CONFIG irqCfg;

    UNREFERENCED_PARAMETER(Driver);

    TSII_PAGED_CODE(TSII_ENCODER_CPP, 103);

    DbgPrint("TsiiEncoderEvtDeviceAdd()\n");

    WdfDeviceInitSetIoType(DeviceInit, WdfDeviceIoDirect);

    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&pnpPowerCallbacks);
    pnpPowerCallbacks.EvtDevicePrepareHardware = TsiiEncoderEvtDevicePrepareHardware;
    pnpPowerCallbacks.EvtDeviceReleaseHardware = TsiiEncoderEvtDeviceReleaseHardware;
    pnpPowerCallbacks.EvtDeviceD0Entry = TsiiEncoderEvtDeviceD0Entry;
    pnpPowerCallbacks.EvtDeviceD0Exit = TsiiEncoderEvtDeviceD0Exit;
    pnpPowerCallbacks.EvtDeviceD0EntryPostInterruptsEnabled = TsiiEncoderEvtDeviceD0EntryPostIrqsEnabled;
    pnpPowerCallbacks.EvtDeviceD0ExitPreInterruptsDisabled = TsiiEncoderEvtDeviceD0ExitPreIrqsDisabled;
    WdfDeviceInitSetPnpPowerEventCallbacks(DeviceInit, &pnpPowerCallbacks);

    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&fdoAttributes, DEVICE_EXTENSION);
    /* original defect: the device-context attributes are also used as *request* attributes,
     * so every WDFREQUEST carries an unused 224-byte DEVICE_EXTENSION context. */
    WdfDeviceInitSetRequestAttributes(DeviceInit, &fdoAttributes);
    fdoAttributes.EvtCleanupCallback = TsiiEncoderDriverCleanup;

    status = WdfDeviceInitAssignName(DeviceInit, &tsiiEncoderDeviceName);
    if (!NT_SUCCESS(status)) {
        DbgPrint("WdfDeviceInitAssignName - \\Device\\TS_II_ENCODER failed\n");
        return status;
    }

    WdfDeviceInitSetDeviceType(DeviceInit, FILE_DEVICE_UNKNOWN);
    if (!NT_SUCCESS(status)) {          /* status is unchanged here: dead test, as original */
        DbgPrint("WdfDeviceInitSetDeviceType failed\n");
        return status;
    }

    WDF_OBJECT_ATTRIBUTES_INIT(&fileObjectAttribs);
    fileObjectAttribs.SynchronizationScope = WdfSynchronizationScopeNone;
    WDF_FILEOBJECT_CONFIG_INIT(&fileObjectCfg,
                               TsiiEncoderEvtDeviceFileCreate,
                               TsiiEncoderEvtDeviceFileClose,
                               TsiiEncoderEvtFileCleanup);
    WdfDeviceInitSetFileObjectConfig(DeviceInit, &fileObjectCfg, &fileObjectAttribs);

    status = WdfDeviceCreate(&DeviceInit, &fdoAttributes, &hDevice);
    if (!NT_SUCCESS(status)) {
        DbgPrint("WdfDeviceCreate failed\n");
        return status;
    }

    status = WdfDeviceCreateSymbolicLink(hDevice, &symLinkName);
    if (!NT_SUCCESS(status)) {
        DbgPrint("WdfDeviceCreateSymbolicLink failed - \\Device\\TS_II_ENCODER\n");
        return status;
    }

    deviceExtension = GetDeviceExtension(hDevice);
    deviceExtension->WdfDevice = hDevice;

    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&tsiiQueueCfg, WdfIoQueueDispatchParallel);
    tsiiQueueCfg.EvtIoDeviceControl = TsiiEncoderEvtIoDeviceControl;
    status = WdfIoQueueCreate(hDevice, &tsiiQueueCfg, WDF_NO_OBJECT_ATTRIBUTES, &tsiiQueue);
    if (!NT_SUCCESS(status)) {
        DbgPrint("tsiiQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&flashQueueCfg, WdfIoQueueDispatchManual);
    flashQueueCfg.EvtIoCanceledOnQueue = TsiiEncoderCanceledOnQueue;
    status = WdfIoQueueCreate(hDevice, &flashQueueCfg, WDF_NO_OBJECT_ATTRIBUTES, &deviceExtension->flashQueue);
    if (!NT_SUCCESS(status)) {
        DbgPrint("flashQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&configQueueCfg, WdfIoQueueDispatchManual);
    configQueueCfg.EvtIoCanceledOnQueue = TsiiEncoderCanceledOnQueue;
    status = WdfIoQueueCreate(hDevice, &configQueueCfg, WDF_NO_OBJECT_ATTRIBUTES, &deviceExtension->configQueue);
    if (!NT_SUCCESS(status)) {
        DbgPrint("configQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_IO_QUEUE_CONFIG_INIT(&healthQueueCfg, WdfIoQueueDispatchManual);
    healthQueueCfg.EvtIoCanceledOnQueue = TsiiEncoderCanceledOnQueue;
    status = WdfIoQueueCreate(hDevice, &healthQueueCfg, WDF_NO_OBJECT_ATTRIBUTES, &deviceExtension->healthPendingQueue);
    if (!NT_SUCCESS(status)) {
        DbgPrint("healthPendingQueue create failed 0x%x\n", status);
        return status;
    }

    WDF_INTERRUPT_CONFIG_INIT(&irqCfg, TsiiEncoderIsr, TsiiEncoderDpc);
    irqCfg.EvtInterruptEnable = TsiiIrqEnable;
    irqCfg.EvtInterruptDisable = TsiiIrqDisable;
    status = WdfInterruptCreate(hDevice, &irqCfg, WDF_NO_OBJECT_ATTRIBUTES, &deviceExtension->wdfIrq);
    if (!NT_SUCCESS(status)) {
        DbgPrint("WdfInterruptCreate failed 0x%0x\n", status);
        return status;
    }

    gPdx = deviceExtension;
    DbgPrint("TS_II_ENCODER: TsiiEvtDeviceAdd Complete\n");
    return status;
}

/* 0x175F0 TsiiEncoderDriverCleanup (installed on the device object, see DriverEntry) */
VOID
TsiiEncoderDriverCleanup(
    WDFOBJECT Object
    )
{
    UNREFERENCED_PARAMETER(Object);

    DbgPrint("TS_II_ENCODER Driver Cleanup\n");
    TSII_PAGED_CODE(TSII_ENCODER_CPP, 296);
}

/* 0x17670 TsiiEncoderDeviceCleanup (installed on the driver object, see DriverEntry) */
VOID
TsiiEncoderDeviceCleanup(
    WDFOBJECT Object
    )
{
    UNREFERENCED_PARAMETER(Object);

    DbgPrint("TS_II_ENCODER Device Cleanup\n");
    TSII_PAGED_CODE(TSII_ENCODER_CPP, 303);
}

/* 0x104B0 TsiiEncoderIsr -- inbound doorbell (BAR2 + I2O_HOST_IBDB): bit 30 = the card queued an
 * upstream message. Clears it (I2O_HOST_IBDBCL) before queueing the DPC and once more after. */
BOOLEAN
TsiiEncoderIsr(
    WDFINTERRUPT irq,
    ULONG msgId
    )
{
    ULONG irqStatus;
    PULONG irqClearAddr;
    PULONG irqStatusAddr;
    BOOLEAN irqHandled;
    BOOLEAN dpcQueued;

    UNREFERENCED_PARAMETER(msgId);

    irqHandled = FALSE;
    dpcQueued = FALSE;
    irqStatusAddr = (PULONG)((PUCHAR)gPdx->i2oBaseAddress + I2O_HOST_IBDB);
    irqClearAddr = (PULONG)((PUCHAR)gPdx->i2oBaseAddress + I2O_HOST_IBDBCL);
    irqStatus = READ_REGISTER_ULONG(irqStatusAddr) & OUTBELL_REG_MASK;
    if (irqStatus != 0) {
        if (irqStatus & OUTBELL_MSGQ_INTR) {
            DbgPrint("TsiiEncoderIsr()\n");
            irqHandled = TRUE;
            WRITE_REGISTER_ULONG(irqClearAddr, OUTBELL_MSGQ_INTR);
            dpcQueued = WdfInterruptQueueDpcForIsr(irq);
        }
        /* the same bit tested and cleared a second time (INFERRED: left over from a second
         * doorbell source) */
        if (irqStatus & OUTBELL_MSGQ_INTR) {
            irqHandled = TRUE;
            WRITE_REGISTER_ULONG(irqClearAddr, OUTBELL_MSGQ_INTR);
        }
    }
    return irqHandled;
}

/* 0x10560 TsiiEncoderDpc -- copies the upstream ring and dispatches the messages */
VOID
TsiiEncoderDpc(
    WDFINTERRUPT irq,
    WDFOBJECT device
    )
{
    UNREFERENCED_PARAMETER(irq);
    UNREFERENCED_PARAMETER(device);

    WdfSpinLockAcquire(gPdx->messaging.dpcSpinLock);
    if (ReceiveMessage()) {
        DispatchMessage();
    }
    WdfSpinLockRelease(gPdx->messaging.dpcSpinLock);
}

/* 0x105A0 TsiiEncoderEvtDeviceFileCreate */
VOID
TsiiEncoderEvtDeviceFileCreate(
    WDFDEVICE Device,
    WDFREQUEST Request,
    WDFFILEOBJECT FileObject
    )
{
    NTSTATUS status;
    UNICODE_STRING board;
    UNICODE_STRING encoder;
    PCUNICODE_STRING pName;

    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(FileObject);

    status = STATUS_SUCCESS;
    RtlInitUnicodeString(&board, L"\\TS_II_Encoder");
    pName = WdfFileObjectGetFileName(WdfRequestGetFileObject(Request));
    /* original defect: "board" is initialised but the uninitialised "encoder" is compared, so
     * the outcome depends on stack garbage (normally "not supported", leaving opened FALSE and
     * every IOCTL that tests encoder.opened failing). The create itself always succeeds. */
#pragma warning(suppress: 4700)
    if (RtlCompareUnicodeString(pName, &encoder, TRUE) == 0) {
        DbgPrint("Encoder Board Open\n");
        gPdx->encoder.opened = TRUE;
    } else {
        DbgPrint("TS_II_ENCODER Device functionality not supported()\n");
    }
    WdfRequestComplete(Request, status);
}

/* 0x10630 TsiiEncoderEvtFileCleanup */
VOID
TsiiEncoderEvtFileCleanup(
    WDFFILEOBJECT FileObject
    )
{
    UNREFERENCED_PARAMETER(FileObject);

    DbgPrint("TsiiEncoderEvtFileCleanup()\n");
    gPdx->encoder.opened = FALSE;
}

/* 0x10660 TsiiEncoderEvtDeviceFileClose */
VOID
TsiiEncoderEvtDeviceFileClose(
    WDFFILEOBJECT FileObject
    )
{
    UNREFERENCED_PARAMETER(FileObject);
}

/* 0x10670 RingPpcDoorbell -- outbound doorbell to the card's PPC (BAR2 + I2O_HOST_OBDB, bit 30) */
VOID
RingPpcDoorbell(
    PULONG irqRegister
    )
{
    WRITE_REGISTER_ULONG(irqRegister, INBELL_MSGQ_INTR);
}

/* 0x10690 TsiiEncoderEvtIoDeviceControl -- 13 codes. The flash/config/health requests are moved
 * to a manual queue and served by a system thread; requests that queue a message to the card
 * ring the PPC doorbell afterwards. */
VOID
TsiiEncoderEvtIoDeviceControl(
    WDFQUEUE Queue,
    WDFREQUEST Request,
    size_t OutputBufferLength,
    size_t InputBufferLength,
    ULONG IoControlCode
    )
{
    NTSTATUS status = STATUS_SUCCESS;
    ULONG information = 0;              /* INFERRED: unused local of the original ([ebp-0Ch]) */
    BOOLEAN needDoorbell = FALSE;
    PULONG irqRegister;
    PULONG incomingIrqRegister;
    PULONG irqClearRegister;
    ULONG irqStatus;

    UNREFERENCED_PARAMETER(Queue);
    UNREFERENCED_PARAMETER(OutputBufferLength);
    UNREFERENCED_PARAMETER(InputBufferLength);
    UNREFERENCED_PARAMETER(information);

    switch (IoControlCode) {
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
        GetEncoderBoardInfo(Request);
        needDoorbell = TRUE;            /* nothing was sent to the card: harmless */
        break;
    case IOCTL_TSII_CFG_ADD:
        ConfigAdd(Request);
        needDoorbell = TRUE;
        break;
    case IOCTL_TSII_CFG_REMOVE:
        ConfigRemove(Request);
        needDoorbell = TRUE;
        break;
    case IOCTL_TSII_CFG_UPDATE:
        ConfigUpdate(Request);
        needDoorbell = TRUE;
        break;
    case IOCTL_TSII_CFG_INIT:
        ConfigInit(Request);
        needDoorbell = TRUE;
        break;
    case IOCTL_TSII_CFG_DONE:
        ConfigComplete(Request);
        needDoorbell = TRUE;
        break;
    case IOCTL_TSII_GET_HEALTH:
        GetHealthInfo(Request);
        break;
    case IOCTL_TSII_LISTEN_FOR_HEALTH_EVENTS:
        ListenForHealthEvents(Request);
        break;
    case IOCTL_TSII_IRQ_TEST:
        DbgPrint("IRQ TEST\n");
        irqRegister = (PULONG)((PUCHAR)gPdx->i2oBaseAddress + I2O_HOST_OBDB);
        incomingIrqRegister = (PULONG)((PUCHAR)gPdx->i2oBaseAddress + I2O_HOST_IBDB);
        irqStatus = READ_REGISTER_ULONG(incomingIrqRegister);
        irqClearRegister = (PULONG)((PUCHAR)gPdx->i2oBaseAddress + I2O_HOST_IBDBCL);
        WRITE_REGISTER_ULONG(irqClearRegister, TEST_HOST_IRQ);
        irqStatus = READ_REGISTER_ULONG(incomingIrqRegister);
        RingPpcDoorbell(irqRegister);
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        break;
    case IOCTL_TSII_MESSAGING_TEST:
        DbgPrint("MESSAGING TEST\n");
        WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, 0);
        break;
    default:
        /* original defect: unknown codes are never completed (the request hangs) */
        status = STATUS_INVALID_DEVICE_REQUEST;
        break;
    }

    if (needDoorbell) {
        /* original defect: the doorbell is rung right after the worker thread was *created*,
         * usually before it has queued its message to the card. */
        PULONG doorbell = (PULONG)((PUCHAR)gPdx->i2oBaseAddress + I2O_HOST_OBDB);
        RingPpcDoorbell(doorbell);
    }
}

/* 0x10910 SendEncoderStartHealthCmd -- CONFIG_OPCODE/CFGRPT_START: card starts sending health
 * and statistics key/value messages (HEALTH_OPCODE) */
void
SendEncoderStartHealthCmd(void)
{
    TsiiMsgHeader msg;
    PULONG doorbell;

    msg.command = CFGRPT_START;
    msg.opcode = CONFIG_OPCODE;
    msg.msgSize = sizeof(TsiiMsgHeader);
    msg.signature = TSII_MSG_SIGNATURE_SWAPPED;
    msg.dmaPtr = 0;
    msg.dmaSize = 0;
    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
    doorbell = (PULONG)((PUCHAR)gPdx->i2oBaseAddress + I2O_HOST_OBDB);
    RingPpcDoorbell(doorbell);
}

/* 0x10990 SendEncoderStopHealthCmd -- CONFIG_OPCODE/CFGRPT_STOP */
void
SendEncoderStopHealthCmd(void)
{
    TsiiMsgHeader msg;
    PULONG doorbell;

    msg.command = CFGRPT_STOP;
    msg.opcode = CONFIG_OPCODE;
    msg.msgSize = sizeof(TsiiMsgHeader);
    msg.signature = TSII_MSG_SIGNATURE_SWAPPED;
    msg.dmaPtr = 0;
    msg.dmaSize = 0;
    WdfSpinLockAcquire(gPdx->messaging.sendSpinLock);
    SendMessage(&msg);
    WdfSpinLockRelease(gPdx->messaging.sendSpinLock);
    doorbell = (PULONG)((PUCHAR)gPdx->i2oBaseAddress + I2O_HOST_OBDB);
    RingPpcDoorbell(doorbell);
}

/* 0x10A10 TsiiIrqEnable -- unmask the inbound doorbell interrupt (BAR2 + I2O_HOST_IRQ_MASK = 0) */
NTSTATUS
TsiiIrqEnable(
    WDFINTERRUPT irq,
    WDFDEVICE device
    )
{
    UNREFERENCED_PARAMETER(irq);
    UNREFERENCED_PARAMETER(device);

    DbgPrint("TS_II_ENCODER: TsiiIrqEnable\n");
    WRITE_REGISTER_ULONG((PULONG)((PUCHAR)gPdx->i2oBaseAddress + I2O_HOST_IRQ_MASK), I2O_HOST_IBDB_IRQ_ENABLE);
    return STATUS_SUCCESS;
}

/* 0x10A50 TsiiIrqDisable -- mask it (I2O_HOST_IRQ_MASK = 2) */
NTSTATUS
TsiiIrqDisable(
    WDFINTERRUPT irq,
    WDFDEVICE device
    )
{
    UNREFERENCED_PARAMETER(irq);
    UNREFERENCED_PARAMETER(device);

    DbgPrint("TS_II_ENCODER: TsiiIrqDisable\n");
    WRITE_REGISTER_ULONG((PULONG)((PUCHAR)gPdx->i2oBaseAddress + I2O_HOST_IRQ_MASK), I2O_HOST_IBDB_IRQ_DISABLE);
    return STATUS_SUCCESS;
}

/* 0x10A90 TsiiEncoderEvtDeviceD0EntryPostIrqsEnabled */
NTSTATUS
TsiiEncoderEvtDeviceD0EntryPostIrqsEnabled(
    WDFDEVICE device,
    WDF_POWER_DEVICE_STATE previousState
    )
{
    UNREFERENCED_PARAMETER(device);
    UNREFERENCED_PARAMETER(previousState);

    DbgPrint("TS_II_ENCODER: TsiiEncoderEvtDeviceD0EntryPostIrqsEnabled()\n");
    return STATUS_SUCCESS;
}

/* 0x10AB0 TsiiEncoderEvtDeviceD0ExitPreIrqsDisabled */
NTSTATUS
TsiiEncoderEvtDeviceD0ExitPreIrqsDisabled(
    WDFDEVICE device,
    WDF_POWER_DEVICE_STATE targetState
    )
{
    UNREFERENCED_PARAMETER(device);
    UNREFERENCED_PARAMETER(targetState);

    DbgPrint("TS_II_ENCODER: TsiiEncoderEvtDeviceD0ExitPreIrqsDisabled()\n");
    return STATUS_SUCCESS;
}

/* 0x176F0 TsiiEncoderEvtDevicePrepareHardware -- 1st memory BAR = BAR0 (shared memory, message
 * queues), 2nd = BAR2 (I2O registers, flash), one line interrupt (MSI not supported). */
NTSTATUS
TsiiEncoderEvtDevicePrepareHardware(
    WDFDEVICE Device,
    WDFCMRESLIST Resources,
    WDFCMRESLIST ResourcesTranslated
    )
{
    ULONG numberOfBars;
    NTSTATUS status;
    BOOLEAN gotBar0Resource;
    BOOLEAN gotBar2Resource;
    ULONG i;
    BOOLEAN gotIrqResource;
    PCM_PARTIAL_RESOURCE_DESCRIPTOR desc;

    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(Resources);

    numberOfBars = 0;
    gotBar0Resource = FALSE;
    gotBar2Resource = FALSE;
    gotIrqResource = FALSE;
    status = STATUS_SUCCESS;

    TSII_PAGED_CODE(TSII_ENCODER_CPP, 748);

    DbgPrint("TS_II_ENCODER EvtDevicePrepareHardware\n");

    for (i = 0; i < WdfCmResourceListGetCount(ResourcesTranslated); i++) {
        desc = WdfCmResourceListGetDescriptor(ResourcesTranslated, i);
        switch (desc->Type) {
        case CmResourceTypeMemory:
            if (numberOfBars == 0) {
                gPdx->bar0PhysAddress = desc->u.Memory.Start;
                gPdx->bar0VirtualAddress = (PULONG)MmMapIoSpace(desc->u.Memory.Start,
                                                                desc->u.Memory.Length,
                                                                MmNonCached);
                gPdx->bar0MemorySize = desc->u.Memory.Length;
                gPdx->tsiiDownstreamQAdmin = (PTsiiMsgqAdmin)((PUCHAR)gPdx->bar0VirtualAddress +
                                                              TSII_MSGQ_START + TSII_MSGQ_DS_START_OFFSET);
                gPdx->tsiiDownstreamQBufStart = (PULONG)((PUCHAR)gPdx->bar0VirtualAddress +
                                                         ntohl(gPdx->tsiiDownstreamQAdmin->start));
                gPdx->tsiiDownstreamQBufEnd = (PULONG)((PUCHAR)gPdx->bar0VirtualAddress +
                                                       ntohl(gPdx->tsiiDownstreamQAdmin->end));
                gPdx->tsiiUpstreamQAdmin = (PTsiiMsgqAdmin)((PUCHAR)gPdx->bar0VirtualAddress +
                                                            TSII_MSGQ_START + TSII_MSGQ_US_START_OFFSET);
                gPdx->tsiiUpstreamQBufStart = (PULONG)((PUCHAR)gPdx->bar0VirtualAddress +
                                                       ntohl(gPdx->tsiiUpstreamQAdmin->start));
                gPdx->tsiiUpstreamQBufEnd = (PULONG)((PUCHAR)gPdx->bar0VirtualAddress +
                                                     ntohl(gPdx->tsiiUpstreamQAdmin->end));
                DbgPrint("US Q Admin: 0x%x, Start: 0x%x End: 0x%x\n",
                         gPdx->tsiiUpstreamQAdmin,
                         gPdx->tsiiUpstreamQBufStart,
                         gPdx->tsiiUpstreamQBufEnd);
                gotBar0Resource = TRUE;
            } else if (numberOfBars == 1) {
                gPdx->bar2PhysAddress = desc->u.Memory.Start;
                gPdx->bar2VirtualAddress = (PULONG)MmMapIoSpace(desc->u.Memory.Start,
                                                                desc->u.Memory.Length,
                                                                MmNonCached);
                gPdx->bar2MemorySize = desc->u.Memory.Length;
                gPdx->i2oBaseAddress = gPdx->bar2VirtualAddress;
                gPdx->encoder.flashBaseAddress = (PUSHORT)((PUCHAR)gPdx->bar2VirtualAddress +
                                                           HW_FLASH_REGION_OFFSET);
                gPdx->encoder.flashEndAddress = (PUSHORT)((PUCHAR)gPdx->encoder.flashBaseAddress +
                                                          HW_FLASH_REGION_LEN);
                gotBar2Resource = TRUE;
            }
            numberOfBars++;
            break;

        case CmResourceTypeInterrupt:
            if (desc->Flags & CM_RESOURCE_INTERRUPT_MESSAGE) {
                DbgPrint("Messaging IRQ - Not Supported by this driver...yet!\n");
            } else {
                gPdx->irqVector = desc->u.Interrupt.Vector;
                gPdx->irqLevel = (KIRQL)desc->u.Interrupt.Level;
                gPdx->irqAffinity = (ULONG)desc->u.Interrupt.Affinity;
                gotIrqResource = TRUE;
            }
            break;

        default:
            break;
        }
    }

    if (!gotBar0Resource || !gotBar2Resource || !gotIrqResource) {
        status = STATUS_DEVICE_CONFIGURATION_ERROR;
    }
    return status;
}

/* 0x17A20 TsiiEncoderEvtDeviceReleaseHardware */
NTSTATUS
TsiiEncoderEvtDeviceReleaseHardware(
    WDFDEVICE Device,
    WDFCMRESLIST ResourcesTranslated
    )
{
    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(ResourcesTranslated);

    TSII_PAGED_CODE(TSII_ENCODER_CPP, 864);

    DbgPrint("TS_II_ENCODER EvtDeviceReleaseHardware\n");
    if (gPdx->bar0VirtualAddress != NULL) {
        MmUnmapIoSpace(gPdx->bar0VirtualAddress, gPdx->bar0MemorySize);
        gPdx->bar0VirtualAddress = NULL;
    }
    if (gPdx->bar2VirtualAddress != NULL) {
        MmUnmapIoSpace(gPdx->bar2VirtualAddress, gPdx->bar2MemorySize);
        gPdx->bar2VirtualAddress = NULL;
    }
    return STATUS_SUCCESS;
}

/* 0x10AD0 TsiiEncoderEvtDeviceD0Entry -- message buffers, health buffers, then ask the card to
 * start reporting health. */
NTSTATUS
TsiiEncoderEvtDeviceD0Entry(
    WDFDEVICE Device,
    WDF_POWER_DEVICE_STATE PreviousState
    )
{
    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(PreviousState);

    DbgPrint("TS_II_ENCODER DrvEvtDeviceD0Entry called\n");
    if (!InitSharedMessageBuffer()) {
        DbgPrint("InitSharedMessageBuffer() failed\n");
        return STATUS_UNSUCCESSFUL;
    }
    if (!InitHealth()) {
        DbgPrint("Unable to initialize health sub-system\n");
        return STATUS_UNSUCCESSFUL;
    }
    SendEncoderStartHealthCmd();
    return STATUS_SUCCESS;
}

/* 0x10B40 TsiiEncoderEvtDeviceD0Exit */
NTSTATUS
TsiiEncoderEvtDeviceD0Exit(
    WDFDEVICE Device,
    WDF_POWER_DEVICE_STATE PreviousState
    )
{
    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(PreviousState);

    SendEncoderStopHealthCmd();
    UnInitHealth();
    UninitSharedMessageBuffer();
    return STATUS_SUCCESS;
}

/* 0x10B60 ReadFirmware -- IOCTL_TSII_FLASH_READ_FIRMWARE: to flashQueue, flash thread READ */
VOID
ReadFirmware(
    WDFREQUEST request
    )
{
    NTSTATUS status;

    if (!gPdx->encoder.opened) {
        DbgPrint("Encoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    if (!NT_SUCCESS(WdfRequestForwardToIoQueue(request, gPdx->flashQueue))) {
        DbgPrint("Unable to enqueue request onto flashQueue\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = SpawnFlashJob(READ);
    if (!NT_SUCCESS(status)) {          /* never: SpawnFlashJob returns STATUS_SUCCESS */
        DbgPrint("FLASH READ FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
    }
}

/* 0x10C10 WriteFirmware -- IOCTL_TSII_FLASH_WRITE_FIRMWARE: to flashQueue, flash thread WRITE */
VOID
WriteFirmware(
    WDFREQUEST request
    )
{
    NTSTATUS status;

    DbgPrint("WriteFirmware()\n");
    if (!gPdx->encoder.opened) {
        DbgPrint("Encoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    if (!NT_SUCCESS(WdfRequestForwardToIoQueue(request, gPdx->flashQueue))) {
        DbgPrint("Unable to enqueue request onto flashQueue\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = SpawnFlashJob(WRITE);
    if (!NT_SUCCESS(status)) {
        DbgPrint("FLASH WRITE FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
    }
}

/* 0x10CD0 EraseFirmware -- IOCTL_TSII_FLASH_ERASE_FIRMWARE: to flashQueue, flash thread ERASE
 * (which completes the request without erasing anything, see FlashThreadProc) */
VOID
EraseFirmware(
    WDFREQUEST request
    )
{
    if (!gPdx->encoder.opened) {
        DbgPrint("Encoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    if (!NT_SUCCESS(WdfRequestForwardToIoQueue(request, gPdx->flashQueue))) {
        DbgPrint("Unable to enqueue request onto flashQueue\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    if (!NT_SUCCESS(SpawnFlashJob(ERASE))) {
        DbgPrint("FLASH ERASE FAILED\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }
}

/*
 * The six configuration front ends below share one shape. original defect: after moving the
 * request to configQueue and starting the config thread they complete the request themselves
 * (STATUS_SUCCESS, 0 bytes) -- the thread then tries to retrieve and complete the same request
 * (KMDF: completing a request that sits in a queue / double completion).
 */

/* 0x10D80 GetEncoderBoardInfo -- IOCTL_TSII_GET_BOARD_INFO, config thread CFGINFO */
VOID
GetEncoderBoardInfo(
    WDFREQUEST request
    )
{
    NTSTATUS status;

    if (!gPdx->encoder.opened) {
        DbgPrint("Encoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status)) {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    status = SpawnConfigJob(CFGINFO);
    if (!NT_SUCCESS(status)) {
        DbgPrint("SPAWN CONFIG JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x10E40 ConfigAdd -- IOCTL_TSII_CFG_ADD, config thread CFGADD */
VOID
ConfigAdd(
    WDFREQUEST request
    )
{
    NTSTATUS status;

    if (!gPdx->encoder.opened) {
        DbgPrint("Encoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status)) {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    status = SpawnConfigJob(CFGADD);
    if (!NT_SUCCESS(status)) {
        DbgPrint("SPAWN CONFIG JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x10F00 ConfigRemove -- IOCTL_TSII_CFG_REMOVE, config thread CFGREMOVE */
VOID
ConfigRemove(
    WDFREQUEST request
    )
{
    NTSTATUS status;

    if (!gPdx->encoder.opened) {
        DbgPrint("Encoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status)) {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    status = SpawnConfigJob(CFGREMOVE);
    if (!NT_SUCCESS(status)) {
        DbgPrint("SPAWN CONFIG JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x10FC0 ConfigUpdate -- IOCTL_TSII_CFG_UPDATE, config thread CFGUPDATE */
VOID
ConfigUpdate(
    WDFREQUEST request
    )
{
    NTSTATUS status;

    if (!gPdx->encoder.opened) {
        DbgPrint("Encoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status)) {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    status = SpawnConfigJob(CFGUPDATE);
    if (!NT_SUCCESS(status)) {
        DbgPrint("SPAWN CONFIG JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x11080 ConfigInit -- IOCTL_TSII_CFG_INIT, config thread CFGINIT */
VOID
ConfigInit(
    WDFREQUEST request
    )
{
    NTSTATUS status;

    if (!gPdx->encoder.opened) {
        DbgPrint("Encoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status)) {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    status = SpawnConfigJob(CFGINIT);
    if (!NT_SUCCESS(status)) {
        DbgPrint("SPAWN CONFIG JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x11140 ConfigComplete -- IOCTL_TSII_CFG_DONE, config thread CFGDONE */
VOID
ConfigComplete(
    WDFREQUEST request
    )
{
    NTSTATUS status;

    if (!gPdx->encoder.opened) {
        DbgPrint("Encoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status)) {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    status = SpawnConfigJob(CFGDONE);
    if (!NT_SUCCESS(status)) {
        DbgPrint("SPAWN CONFIG JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x11200 GetHealthInfo -- IOCTL_TSII_GET_HEALTH, config thread HEALTHINFO (returns the XML) */
VOID
GetHealthInfo(
    WDFREQUEST request
    )
{
    NTSTATUS status;

    if (!gPdx->encoder.opened) {
        DbgPrint("Encoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    status = WdfRequestForwardToIoQueue(request, gPdx->configQueue);
    if (!NT_SUCCESS(status)) {
        DbgPrint("Unable to enqueue request onto configQueue\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    status = SpawnConfigJob(HEALTHINFO);
    if (!NT_SUCCESS(status)) {
        DbgPrint("SPAWN HEALTHSTATUS JOB FAILED\n");
        WdfRequestCompleteWithInformation(request, status, 0);
        return;
    }
    WdfRequestCompleteWithInformation(request, STATUS_SUCCESS, 0);
}

/* 0x112C0 ListenForHealthEvents -- IOCTL_TSII_LISTEN_FOR_HEALTH_EVENTS: parked on
 * healthPendingQueue until SignalHealthEvent completes it */
VOID
ListenForHealthEvents(
    WDFREQUEST request
    )
{
    if (!gPdx->encoder.opened) {
        DbgPrint("Encoder isn't opened, or you have insufficient permissions\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
        return;
    }
    if (!NT_SUCCESS(WdfRequestForwardToIoQueue(request, gPdx->healthPendingQueue))) {
        DbgPrint("Unable to enqueue request onto healthPendingQueue\n");
        WdfRequestCompleteWithInformation(request, STATUS_UNSUCCESSFUL, 0);
    }
}

/* 0x11340 TsiiEncoderCanceledOnQueue -- for the three manual queues */
VOID
TsiiEncoderCanceledOnQueue(
    WDFQUEUE Queue,
    WDFREQUEST Request
    )
{
    DbgPrint("TsiiEncoderCanceledOnQueue()\n");
    if (Queue == gPdx->healthPendingQueue) {
        DbgPrint("healthPendingQueue cancelled request\n");
    } else if (Queue == gPdx->configQueue) {
        DbgPrint("configQueue cancelled request\n");
    } else if (Queue == gPdx->flashQueue) {
        DbgPrint("flashQueue cancelled request\n");
    }
    WdfRequestCompleteWithInformation(Request, STATUS_CANCELLED, 0);
}
