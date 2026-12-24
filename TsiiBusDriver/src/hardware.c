/*
 * hardware.c -- PCI resources, Cirrus (TI DM814x) PCIe boot, DMA common buffer, power callbacks.
 *
 * The board is a TI DM8148 in PCIe endpoint boot mode (104C:B801 is TI's default endpoint ID).
 * TSII_BUS boots it itself on D0 entry:
 *   stage 1: point BAR1 at OCMC RAM (0x40300000), copy u-boot.primary (128 KB) into it and set the
 *            ARM ROM's PCIe boot flag (BAR1+0x1B7FC); the ROM clears the flag when it has started.
 *   stage 2: copy u-boot.secondary (1 MB) to DDR 0x80800000 and i2Jr.uImage (15 MB) behind it via
 *            BAR2, re-point BAR2 at the shared message area (0xA0400000), set the boot flag again and
 *            run the sync handshake in TsiiMsgq (embedded_sync/pc_sync).
 *   final:   point BAR1 at the L4 peripheral space (0x48000000) for the PCR timer; that value in
 *            IB_OFFSET(0) is also the "BARS already setup" marker checked on the next D0 entry.
 * No interrupt object is created: the interrupt resource is only logged, and upstream messages
 * are polled by a 10 ms WDFTIMER (msgq.c).
 */
#include "tsii_bus.h"

#ifdef ALLOC_PRAGMA
#pragma alloc_text(PAGE, TsiiBusEvtDevicePrepareHardware)
#pragma alloc_text(PAGE, TsiiBusEvtDeviceReleaseHardware)
#endif

#define TSII_BAR0_REG(offset)   (*(volatile ULONG *)(gPdx->Bar0VirtAddr + (offset)))
#define TSII_BAR1_REG(offset)   (*(volatile ULONG *)(gPdx->Bar1VirtAddr + (offset)))
#define TSII_BAR2_REG(offset)   (*(volatile ULONG *)(gPdx->Bar2VirtAddr + (offset)))
#define TSII_BOOTFLAG           (*(volatile UCHAR *)(gPdx->Bar1VirtAddr + TSII_BOOTFLAG_OFFSET))

/*
 * 0x24A00 TsiiBusEvtDevicePrepareHardware
 * Memory resources are assigned to Bar0/Bar1/Bar2/Bar4 in the order the PnP manager lists them
 * (the endpoint has no BAR3 -- INFERRED from the naming, BAR3 being the 64-bit upper half of BAR2
 * is not used by the binary). All four must be present.
 */
NTSTATUS
TsiiBusEvtDevicePrepareHardware(
    _In_ WDFDEVICE Device,
    _In_ WDFCMRESLIST ResourcesRaw,
    _In_ WDFCMRESLIST ResourcesTranslated
    )
{
    BOOLEAN bar4Found;
    BOOLEAN bar1Found;
    PCM_PARTIAL_RESOURCE_DESCRIPTOR descriptor;
    ULONG i;
    BOOLEAN bar2Found;
    BOOLEAN bar0Found;
    NTSTATUS status;
    int barCount;

    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(ResourcesRaw);
    barCount = 0;
    bar0Found = FALSE;
    bar1Found = FALSE;
    bar2Found = FALSE;
    bar4Found = FALSE;
    status = STATUS_SUCCESS;
    TSII_PAGED_CODE();
    DbgPrint("TS_II_BUS EvtDevicePrepareHardware\n");
    for (i = 0; i < WdfCmResourceListGetCount(ResourcesTranslated); ++i) {
        descriptor = WdfCmResourceListGetDescriptor(ResourcesTranslated, i);
        if (descriptor->Type == CmResourceTypeInterrupt) {
            if (descriptor->Flags & CM_RESOURCE_INTERRUPT_MESSAGE) {
                DbgPrint("Message Signaled Interrupt\n");
            }
            gPdx->InterruptVector = descriptor->u.Interrupt.Vector;
            gPdx->InterruptIrql = (KIRQL)descriptor->u.Interrupt.Level;
            gPdx->InterruptAffinity = descriptor->u.Interrupt.Affinity;
            DbgPrint("IRQ Resource - IRQL: %d, Vector: 0x%03x, Affinity: %x, flags: %x\n",
                     gPdx->InterruptIrql, gPdx->InterruptVector, gPdx->InterruptAffinity,
                     descriptor->Flags);
        } else if (descriptor->Type == CmResourceTypeMemory) {
            switch (barCount) {
            case 0:
                DbgPrint("Bar0 Mem Space: (0x%llx) Length: (0x%x)\n",
                         descriptor->u.Memory.Start.QuadPart, descriptor->u.Memory.Length);
                gPdx->Bar0PhysAddr = descriptor->u.Memory.Start;
                gPdx->Bar0VirtAddr = (PUCHAR)MmMapIoSpace(descriptor->u.Memory.Start,
                                                          descriptor->u.Memory.Length, MmNonCached);
                gPdx->Bar0Length = descriptor->u.Memory.Length;
                DbgPrint("Bar0 VirtAddr: 0x%llx Length: 0x%x\n", gPdx->Bar0VirtAddr, gPdx->Bar0Length);
                bar0Found = TRUE;
                break;
            case 1:
                DbgPrint("Bar1 Mem Space: (0x%llx) Length: (0x%x)\n",
                         descriptor->u.Memory.Start.QuadPart, descriptor->u.Memory.Length);
                gPdx->Bar1PhysAddr = descriptor->u.Memory.Start;
                gPdx->Bar1VirtAddr = (PUCHAR)MmMapIoSpace(descriptor->u.Memory.Start,
                                                          descriptor->u.Memory.Length, MmNonCached);
                gPdx->Bar1Length = descriptor->u.Memory.Length;
                DbgPrint("Bar1 VirtAddr: 0x%llx Length: 0x%x\n", gPdx->Bar1VirtAddr, gPdx->Bar1Length);
                bar1Found = TRUE;
                break;
            case 2:
                DbgPrint("Bar2 Mem Space: (0x%llx) Length: (0x%x)\n",
                         descriptor->u.Memory.Start.QuadPart, descriptor->u.Memory.Length);
                gPdx->Bar2PhysAddr = descriptor->u.Memory.Start;
                gPdx->Bar2VirtAddr = (PUCHAR)MmMapIoSpace(descriptor->u.Memory.Start,
                                                          descriptor->u.Memory.Length, MmNonCached);
                gPdx->Bar2Length = descriptor->u.Memory.Length;
                DbgPrint("Bar2 VirtAddr: 0x%llx Length: 0x%x\n", gPdx->Bar2VirtAddr, gPdx->Bar2Length);
                bar2Found = TRUE;
                break;
            case 3:
                DbgPrint("Bar4 Mem Space: (0x%llx) Length: (0x%x)\n",
                         descriptor->u.Memory.Start.QuadPart, descriptor->u.Memory.Length);
                gPdx->Bar4PhysAddr = descriptor->u.Memory.Start;
                gPdx->Bar4VirtAddr = (PUCHAR)MmMapIoSpace(descriptor->u.Memory.Start,
                                                          descriptor->u.Memory.Length, MmNonCached);
                gPdx->Bar4Length = descriptor->u.Memory.Length;
                DbgPrint("Bar4 VirtAddr: 0x%llx Length: 0x%x\n", gPdx->Bar4VirtAddr, gPdx->Bar4Length);
                bar4Found = TRUE;
                break;
            default:
                break;
            }
            ++barCount;
        }
    }
    DbgPrint("Total %d bars found\n", barCount);
    if (!bar0Found || !bar1Found || !bar2Found || !bar4Found) {
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    }
    return status;
}

/*
 * 0x24EB0 TsiiBusEvtDeviceReleaseHardware
 */
NTSTATUS
TsiiBusEvtDeviceReleaseHardware(
    _In_ WDFDEVICE Device,
    _In_ WDFCMRESLIST ResourcesTranslated
    )
{
    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(ResourcesTranslated);
    TSII_PAGED_CODE();
    DbgPrint("TS_II_BUS EvtDeviceReleaseHardware\n");
    if (gPdx->Bar0VirtAddr != NULL) {
        MmUnmapIoSpace(gPdx->Bar0VirtAddr, gPdx->Bar0Length);
        gPdx->Bar0VirtAddr = NULL;
    }
    if (gPdx->Bar1VirtAddr != NULL) {
        MmUnmapIoSpace(gPdx->Bar1VirtAddr, gPdx->Bar1Length);
        gPdx->Bar1VirtAddr = NULL;
    }
    if (gPdx->Bar2VirtAddr != NULL) {
        MmUnmapIoSpace(gPdx->Bar2VirtAddr, gPdx->Bar2Length);
        gPdx->Bar2VirtAddr = NULL;
    }
    if (gPdx->Bar4VirtAddr != NULL) {
        MmUnmapIoSpace(gPdx->Bar4VirtAddr, gPdx->Bar4Length);
        gPdx->Bar4VirtAddr = NULL;
    }
    return STATUS_SUCCESS;
}

/*
 * 0x139B0 -- stage-1 inbound windows: BAR1 -> 0x40300000 (OCMC RAM), BAR2 -> 0x80800000 (DDR),
 * BAR4 -> 0xA0000000. Each window: disable (IB_BAR=0), base = BAR bus address | 8 (prefetchable
 * bit as read back from config space -- INFERRED), then the device address, then enable.
 */
static VOID
TsiiSetupInboundWindows(VOID)
{
    TSII_BAR0_REG(TSII_IB_BAR(0)) = 0;
    TSII_BAR0_REG(TSII_IB_START_LO(0)) = gPdx->Bar1PhysAddr.LowPart | 8;
    TSII_BAR0_REG(TSII_IB_START_HI(0)) = (ULONG)gPdx->Bar1PhysAddr.HighPart;
    TSII_BAR0_REG(TSII_IB_OFFSET(0)) = TSII_CIRRUS_OCMC_RAM;
    TSII_BAR0_REG(TSII_IB_BAR(0)) = 1;
    TSII_BAR0_REG(TSII_IB_BAR(1)) = 0;
    TSII_BAR0_REG(TSII_IB_START_LO(1)) = gPdx->Bar2PhysAddr.LowPart | 8;
    TSII_BAR0_REG(TSII_IB_START_HI(1)) = (ULONG)gPdx->Bar2PhysAddr.HighPart;
    TSII_BAR0_REG(TSII_IB_OFFSET(1)) = TSII_CIRRUS_DDR_UBOOT;
    TSII_BAR0_REG(TSII_IB_BAR(1)) = 2;
    TSII_BAR0_REG(TSII_IB_BAR(3)) = 0;
    TSII_BAR0_REG(TSII_IB_START_LO(3)) = gPdx->Bar4PhysAddr.LowPart | 8;
    TSII_BAR0_REG(TSII_IB_START_HI(3)) = (ULONG)gPdx->Bar4PhysAddr.HighPart;
    TSII_BAR0_REG(TSII_IB_OFFSET(3)) = TSII_CIRRUS_DDR_BAR4;
    TSII_BAR0_REG(TSII_IB_BAR(3)) = 4;
}

/* Common ZwCreateFile/ZwReadFile sequence of 0x13B50 (inlined three times in the original). */
#define TSII_LOAD_FILE(_name, _buffer, _length, _format)                                     \
    InitializeObjectAttributes(&objectAttributes, (_name),                                  \
                               OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE, NULL, NULL);       \
    fileStatus = ZwCreateFile(&fileHandle, GENERIC_READ, &objectAttributes, &ioStatusBlock,     \
                          NULL, FILE_ATTRIBUTE_NORMAL, 0, FILE_OPEN,                        \
                          FILE_SYNCHRONOUS_IO_NONALERT, NULL, 0);                           \
    if (fileStatus >= 0) {                                                                  \
        fileStatus = ZwReadFile(fileHandle, NULL, NULL, NULL, &ioStatusBlock, (_buffer),        \
                            (_length), NULL, NULL);                                         \
        DbgPrint(_format, (ULONG)ioStatusBlock.Information);                                \
        ZwClose(fileHandle);                                                                \
    }

/*
 * 0x13B50 TsiiBusEvtDeviceD0Entry -- boots the Cirrus board (see the file comment), then sets up
 * the shared message queues, the Blender, sends DriverInit and starts the 10 ms poll timer.
 * When the board is already running ("reinstall"), RebootNeeded is set and D0 entry succeeds
 * without touching it; user mode sees that through QUERY_PERFORMANCE and asks for a reboot.
 */
NTSTATUS
TsiiBusEvtDeviceD0Entry(
    _In_ WDFDEVICE Device,
    _In_ WDF_POWER_DEVICE_STATE PreviousState
    )
{
    LONGLONG dueTime;
    ULONG stage1Wait;
    ULONG stage2Wait;
    ULONG stage2Wait2;
    BOOLEAN bootNeeded;
    NTSTATUS status;
    UNICODE_STRING fileName;
    NTSTATUS fileStatus;
    WCHAR fileNameBuffer[512];
    OBJECT_ATTRIBUTES objectAttributes;
    IO_STATUS_BLOCK ioStatusBlock;
    HANDLE fileHandle;
    LARGE_INTEGER stage1Interval;
    LARGE_INTEGER stage2Interval;
    LARGE_INTEGER stage2Interval2;
    UNICODE_STRING printName;
    UNICODE_STRING printName2;

    UNREFERENCED_PARAMETER(Device);
    UNREFERENCED_PARAMETER(PreviousState);
    status = STATUS_SUCCESS;
    bootNeeded = TRUE;
    DbgPrint("TS_II_BUS DrvEvtDeviceD0Entry called\n");
    DbgPrint("Bar0 PhysAddr: 0x%llx VirtAddr: 0x%llx\n", gPdx->Bar0PhysAddr.QuadPart, gPdx->Bar0VirtAddr);
    DbgPrint("Bar1 PhysAddr: 0x%llx VirtAddr: 0x%llx\n", gPdx->Bar1PhysAddr.QuadPart, gPdx->Bar1VirtAddr);
    DbgPrint("Bar2 PhysAddr: 0x%llx VirtAddr: 0x%llx\n", gPdx->Bar2PhysAddr.QuadPart, gPdx->Bar2VirtAddr);
    DbgPrint("Bar4 PhysAddr: 0x%llx VirtAddr: 0x%llx\n", gPdx->Bar4PhysAddr.QuadPart, gPdx->Bar4VirtAddr);

    if (TSII_BAR0_REG(TSII_IB_OFFSET(0)) == TSII_CIRRUS_L4_PERIPH) {
        DbgPrint("BARS already setup. Must be a reinstall\n");
        bootNeeded = FALSE;
    } else {
        TsiiSetupInboundWindows();
    }
    DbgPrint("Current value at start of BAR1 = 0x%x\n", TSII_BAR1_REG(0));
    DbgPrint("BAR1 currently mapped to 0x%x\n", TSII_BAR0_REG(TSII_IB_OFFSET(0)));
    if (TSII_BAR1_REG(0) == 0xFFFFFFFF) {
        DbgPrint("Looks like this is a re-install. We will reboot shortly so don't worry that BAR1 and BAR2 are not mapped properly\n");
        bootNeeded = FALSE;
    }
    if (TSII_BAR1_REG(0) == TSII_BAR1_BOOTED_MAGIC && TSII_BAR1_REG(TSII_BOOTFLAG_OFFSET) != 0) {
        DbgPrint("Looks like Cirrus card is already booted, skipping stage1 and stage2\n");
        bootNeeded = FALSE;
    }
    if (!bootNeeded) {
        DbgPrint("Cirrus reboot needed, returning early from TsiiBusEvtDeviceD0Entry()\n");
        gPdx->RebootNeeded = TRUE;
        return STATUS_SUCCESS;
    }
    if (KeGetCurrentIrql() != PASSIVE_LEVEL) {
        DbgPrint("Not at PASSIVE_LEVEL so can not open file\n");
        return STATUS_INVALID_DEVICE_STATE;
    }

    /* ---- stage 1: u-boot.primary into OCMC RAM through BAR1 ---- */
    if (g_szwUbootPrimaryPath != NULL) {
        RtlInitEmptyUnicodeString(&fileName, fileNameBuffer, 511);          /* 0x150E0 */
        RtlAppendUnicodeToString(&fileName, L"\\DosDevices\\C:\\I2Jr\\");
        RtlAppendUnicodeToString(&fileName, g_szwUbootPrimaryPath);
        printName = fileName;
        DbgPrint("Got MLO name from registry = %wZ\n", &printName);
    } else {
        DbgPrint("g_szwUbootPrimaryPath NULL\n");
        RtlInitUnicodeString(&fileName, L"\\DosDevices\\C:\\Program Files\\TWC\\cirrusFirmware\\u-boot.primary");
    }
    printName2 = fileName;
    DbgPrint("Loading Uboot primary = %wZ\n", &printName2);
    TSII_LOAD_FILE(&fileName, gPdx->Bar1VirtAddr, 0x20000, "Read %d bytes\n");
    DbgPrint("Final value at start of BAR1 = 0x%x\n", TSII_BAR1_REG(0));
    DbgPrint("setting ARM ROM PCIE bootflag to one, current value=0x%x\n", TSII_BOOTFLAG);
    TSII_BOOTFLAG = 1;
    DbgPrint("ARM ROM PCIE bootflag current value=0x%x\n", TSII_BOOTFLAG);
    stage1Wait = 0;
    while (TSII_BOOTFLAG != 0) {
        DbgPrint("Stage1 waiting for zero\n");
        if (stage1Wait > 30) {
            DbgPrint("timeout waiting for board to set flag to zero\n");
            break;
        }
        stage1Interval.QuadPart = -10000000;                                /* 1 s */
        KeDelayExecutionThread(KernelMode, FALSE, &stage1Interval);
        DbgPrint("ARM ROM PCIE bootflag current value=0x%x\n", TSII_BOOTFLAG);
        ++stage1Wait;
    }

    /* ---- stage 2: u-boot.secondary and the kernel image into DDR through BAR2 ---- */
    /* (The second value printed is BAR2[0]+1, not BAR2[1], in the original.) */
    DbgPrint("Current values at start of BAR2 = 0x%x 0x%x  offset0x100000 = 0x%x 0x%x\n",
             TSII_BAR2_REG(0), TSII_BAR2_REG(0) + 1, TSII_BAR2_REG(0x100000), TSII_BAR2_REG(0x100004));
    RtlInitUnicodeString(&fileName, L"\\DosDevices\\C:\\Program Files\\TWC\\cirrusFirmware\\u-boot.secondary");
    TSII_LOAD_FILE(&fileName, gPdx->Bar2VirtAddr, 0x100000, "Read %d bytes into BAR2 at offset 0\n");
    RtlInitUnicodeString(&fileName, L"\\DosDevices\\C:\\Program Files\\TWC\\cirrusFirmware\\i2Jr.uImage");
    TSII_LOAD_FILE(&fileName, gPdx->Bar2VirtAddr + 0x100000, 0xF00000,
                   "Read %d bytes into BAR2 at offset 0x100000\n");
    /* file errors are ignored (the board then times out in stage 2) */

    /* BAR2 now addresses the shared message area (TsiiMsgq at offset 0) */
    TSII_BAR0_REG(TSII_IB_BAR(1)) = 0;
    TSII_BAR0_REG(TSII_IB_START_LO(1)) = gPdx->Bar2PhysAddr.LowPart | 8;
    TSII_BAR0_REG(TSII_IB_START_HI(1)) = (ULONG)gPdx->Bar2PhysAddr.HighPart;
    TSII_BAR0_REG(TSII_IB_OFFSET(1)) = TSII_CIRRUS_DDR_MSGQ;
    TSII_BAR0_REG(TSII_IB_BAR(1)) = 2;
    DbgPrint("setting ARM ROM PCIE bootflag current value=0x%x\n", TSII_BOOTFLAG);
    TSII_BOOTFLAG = 1;

    stage2Wait = 0;
    while (TSII_BAR2_REG(FIELD_OFFSET(TsiiMsgq, embedded_sync)) != 0 &&
           TSII_BAR2_REG(FIELD_OFFSET(TsiiMsgq, pc_sync)) != 0) {
        if (stage2Wait > 3000) {
            DbgPrint("timeout waiting for board to set flag to zero\n");
            return STATUS_DEVICE_CONFIGURATION_ERROR;
        }
        stage2Interval.QuadPart = -1000;                                    /* 100 us */
        KeDelayExecutionThread(KernelMode, FALSE, &stage2Interval);
        if (stage2Wait % 100 == 0) {
            DbgPrint("Stage2.1 waiting for zero, currently 0x%x 0x%x\n", TSII_BAR2_REG(0), TSII_BAR2_REG(4));
        }
        ++stage2Wait;
    }
    DbgPrint("Stage2.2 currently 0x%x 0x%x 0x%x\n", TSII_BAR2_REG(0), TSII_BAR2_REG(4), TSII_BAR2_REG(8));
    DbgPrint("Stage2.2 again 0x%x 0x%x 0x%x\n", TSII_BAR2_REG(0), TSII_BAR2_REG(4), TSII_BAR2_REG(8));
    stage2Wait2 = 0;
    while (TSII_BAR2_REG(FIELD_OFFSET(TsiiMsgq, embedded_sync)) != 1) {
        if (stage2Wait2 > 3000) {
            DbgPrint("timeout waiting for board to set flag to one\n");
            return STATUS_DEVICE_CONFIGURATION_ERROR;
        }
        stage2Interval2.QuadPart = -1000;
        KeDelayExecutionThread(KernelMode, FALSE, &stage2Interval2);
        if (stage2Wait2 % 100 == 0) {
            DbgPrint("Stage2.3 waiting for one, currently 0x%x 0x%x 0x%x\n",
                     TSII_BAR2_REG(0), TSII_BAR2_REG(4), TSII_BAR2_REG(8));
        }
        ++stage2Wait2;
    }
    DbgPrint("Stage2.4 currently 0x%x 0x%x\n", TSII_BAR2_REG(0), TSII_BAR2_REG(4));

    /* BAR1 now addresses the L4 peripherals (PCR timer); also the "already set up" marker */
    TSII_BAR0_REG(TSII_IB_BAR(0)) = 0;
    TSII_BAR0_REG(TSII_IB_START_LO(0)) = gPdx->Bar1PhysAddr.LowPart | 8;
    TSII_BAR0_REG(TSII_IB_START_HI(0)) = (ULONG)gPdx->Bar1PhysAddr.HighPart;
    TSII_BAR0_REG(TSII_IB_OFFSET(0)) = TSII_CIRRUS_L4_PERIPH;
    TSII_BAR0_REG(TSII_IB_BAR(0)) = 1;
    TSII_BAR2_REG(FIELD_OFFSET(TsiiMsgq, pc_sync)) = 1;
    gPdx->BoardBooted = TRUE;
    DbgPrint("Cirrus board handshake complete\n");

    /* ---- shared message queues ---- */
    gPdx->tsiiDownstreamQAdmin = (PTsiiMsgqAdmin)(gPdx->Bar2VirtAddr + FIELD_OFFSET(TsiiMsgq, queues[MSGQ_FROM_PC]));
    DbgPrint("Bar2 tsiiDownstreamQAdmin 0x%llx\n", gPdx->tsiiDownstreamQAdmin);
    DbgPrint("Bar2 gPdx->tsiiDownstreamQAdmin->start = 0x%llx\n", (ULONG64)gPdx->tsiiDownstreamQAdmin->start);
    DbgPrint("Bar2 gPdx->tsiiDownstreamQAdmin->end = 0x%llx\n", (ULONG64)gPdx->tsiiDownstreamQAdmin->end);
    gPdx->tsiiDownstreamQStart = gPdx->Bar2VirtAddr + gPdx->tsiiDownstreamQAdmin->start;
    gPdx->tsiiDownstreamQEnd = gPdx->Bar2VirtAddr + gPdx->tsiiDownstreamQAdmin->end;
    DbgPrint("DS Q Admin: 0x%x, Start: 0x%x End: 0x%x\n", gPdx->tsiiDownstreamQAdmin,
             gPdx->tsiiDownstreamQStart, gPdx->tsiiDownstreamQEnd);
    gPdx->tsiiUpstreamQAdmin = (PTsiiMsgqAdmin)(gPdx->Bar2VirtAddr + FIELD_OFFSET(TsiiMsgq, queues[MSGQ_TO_PC]));
    gPdx->tsiiUpstreamQStart = gPdx->Bar2VirtAddr + gPdx->tsiiUpstreamQAdmin->start;
    gPdx->tsiiUpstreamQEnd = gPdx->Bar2VirtAddr + gPdx->tsiiUpstreamQAdmin->end;
    DbgPrint("US Q Admin: 0x%x, Start: 0x%x End: 0x%x\n", gPdx->tsiiUpstreamQAdmin,
             gPdx->tsiiUpstreamQStart, gPdx->tsiiUpstreamQEnd);

    if (InitSharedMessageBuffer()) {
        status = BlenderInit();
        if (status < 0) {
            DbgPrint("Unable to initialize Blender!\n");
            return STATUS_DEVICE_CONFIGURATION_ERROR;
        }
        gPdx->BlenderInited = TRUE;
        DbgPrint("TSII: About to send DriverInit\n");
        TsiiSendDriverInitMsg();
        DbgPrint("TSII: Sent DriverInit\n");
        dueTime = WDF_REL_TIMEOUT_IN_MS(10);                                /* 0x15090 */
        WdfTimerStart(gPdx->Timer, dueTime);
        gPdx->BoardReady = TRUE;
    }
    if (!InitHealth()) {
        DbgPrint("Unable to initialize health sub-system\n");
        return STATUS_UNSUCCESSFUL;
    }
    DbgPrint("TS_II_BUS DrvEvtDeviceD0Entry complete\n");
    return status;
}

/*
 * 0x148B0 -- marks every static child PDO missing. TSII_BUS never adds one; this is left over
 * from the NDIS-over-PCIe design of earlier generations ("Removed NDIS child PDO").
 */
static VOID
TsiiRemoveChildPdos(VOID)
{
    WDFDEVICE child;
    int count;
    NTSTATUS status;

    count = 0;
    DbgPrint("Removing child PDOs...\r\n");
    child = NULL;
    WdfFdoLockStaticChildListForIteration(gPdx->Device);
    for (;;) {
        child = WdfFdoRetrieveNextStaticChild(gPdx->Device, child,
                                              WdfRetrievePresentChildren | WdfRetrievePendingChildren);
        if (child == NULL) {
            break;
        }
        status = WdfPdoMarkMissing(child);
        if (status < 0) {
            DbgPrint("WdfPdoMarkMissing failed 0x%x\n", status);
            break;
        }
        DbgPrint("Removed NDIS child PDO...\n");
        if (++count > 1) {
            DbgPrint("There are more than one child PDOs attached to the bus driver!\r\n");
        }
    }
    WdfFdoUnlockStaticChildListFromIteration(gPdx->Device);
}

/*
 * 0x14980 TsiiBusEvtDeviceD0Exit
 */
NTSTATUS
TsiiBusEvtDeviceD0Exit(
    _In_ WDFDEVICE Device,
    _In_ WDF_POWER_DEVICE_STATE TargetState
    )
{
    UNREFERENCED_PARAMETER(Device);
    TsiiPrintPowerState(TargetState);
    gPdx->RebootNeeded = TRUE;
    DbgPrint("TS_II_BUS DrvEvtDeviceD0Exit called\n");
    DbgPrint("Turning off Ip spiggot\n");
    WdfTimerStop(gPdx->Timer, TRUE);
    DbgPrint("Cleaning up child PDOs\n");
    TsiiRemoveChildPdos();
    if (gPdx->BoardReady) {
        DbgPrint("Turning off Health Updates\n");
        TsiiNop();
        UninitHealth();
        DbgPrint("Turning off VITC Updates\n");
        TsiiNop();
        BlenderUninit();
        UninitSharedMessageBuffer();
        FrameQueueUninit(&gPdx->ppcFFQ);
    }
    DbgPrint("freeing gPdx->commonBuffer\n");
    WdfObjectDelete(gPdx->commonBuffer);
    gPdx->commonBuffer = NULL;
    DbgPrint("TS_II_BUS DrvEvtDeviceD0Exit complete\n");
    return STATUS_SUCCESS;
}

/*
 * 0x13880 -- prints a WDF_POWER_DEVICE_STATE (the leading blank of the D1 line is original).
 */
VOID
TsiiPrintPowerState(
    _In_ WDF_POWER_DEVICE_STATE State
    )
{
    switch (State) {
    case WdfPowerDeviceInvalid:             DbgPrint("previous power state: DeviceInvalid\n"); break;
    case WdfPowerDeviceD0:                  DbgPrint("previous power state: D0\n"); break;
    case WdfPowerDeviceD1:                  DbgPrint(" previous power state: D1\n"); break;
    case WdfPowerDeviceD2:                  DbgPrint("previous power state: D2\n"); break;
    case WdfPowerDeviceD3:                  DbgPrint("previous power state: D3\n"); break;
    case WdfPowerDeviceD3Final:             DbgPrint("previous power state: D3Final\n"); break;
    case WdfPowerDevicePrepareForHibernation: DbgPrint("previous power state: PrepareForHibernation\n"); break;
    case WdfPowerDeviceMaximum:             DbgPrint("previous power state: Maximum\n"); break;
    default: break;
    }
}

/* 0x13950 */
NTSTATUS
TsiiBusEvtDeviceD0EntryPostIrqsEnabled(
    _In_ WDFDEVICE Device,
    _In_ WDF_POWER_DEVICE_STATE PreviousState
    )
{
    UNREFERENCED_PARAMETER(Device);
    DbgPrint("TS_II_BUS: TsiiBusEvtDeviceD0EntryPostIrqsEnabled()\n");
    TsiiPrintPowerState(PreviousState);
    return STATUS_SUCCESS;
}

/* 0x13980 */
NTSTATUS
TsiiBusEvtDeviceD0ExitPreIrqsDisabled(
    _In_ WDFDEVICE Device,
    _In_ WDF_POWER_DEVICE_STATE TargetState
    )
{
    UNREFERENCED_PARAMETER(Device);
    DbgPrint("TS_II_BUS: TsiiBusEvtDeviceD0ExitPreIrqsDisabled()\n");
    TsiiPrintPowerState(TargetState);
    return STATUS_SUCCESS;
}

/*
 * 0x12410 -- writes a TsiiFrameHeader into each of the 8 DMA frames of the common buffer and
 * fills the rest of each frame with the byte (index + 10).
 */
static VOID
TsiiInitCommonBuffer(
    _In_ PUCHAR CommonBufferVa,
    _In_ PHYSICAL_ADDRESS CommonBufferLa
    )
{
    UCHAR i;
    TsiiFrameHeader header;
    PUCHAR curFrame;
    PULONG dump;
    int j;

    header.user.videoSize = VIDEO_FRAME_SIZE;
    header.user.audioSize = AUDIO_FRAME_SIZE;
    header.user.dataSize = DATA_FRAME_SIZE;
    header.user.sapSize = SAP_AUDIO_FRAME_SIZE;
    header.videoOffset = FIELD_OFFSET(TsiiFrame, video);
    header.audioOffset = FIELD_OFFSET(TsiiFrame, audio);
    header.dataOffset = FIELD_OFFSET(TsiiFrame, data);
    header.sapOffset = FIELD_OFFSET(TsiiFrame, sap);
    header.videoFormat = 0;
    header.audioFormat = 0;
    for (i = 0; i < TSII_KERNEL_FRAME_COUNT; ++i) {
        header.user.hostIndex = i;    /* the other header fields keep stack contents, as in the original */
        header.hostFrameKernelLogicalAddress = CommonBufferLa.QuadPart + TSII_KERNEL_FRAME_STRIDE * i;
        curFrame = CommonBufferVa + TSII_KERNEL_FRAME_STRIDE * i;
        DbgPrint("TsiiFrameHeader size = %d  curFrame=0x%p\n", (int)sizeof(TsiiFrameHeader), curFrame);
        memcpy(curFrame, &header, sizeof(TsiiFrameHeader));
        dump = (PULONG)curFrame;
        DbgPrint("InitCommonBuffer idx %d [ ", i);
        for (j = 0; j < 8; ++j) {
            DbgPrint("%08x ", *dump++);
        }
        DbgPrint("]\n");
        memset(curFrame + sizeof(TsiiFrameHeader), i + 10, TSII_KERNEL_FRAME_STRIDE - sizeof(TsiiFrameHeader));
    }
}

/*
 * 0x12120 TsiiInitDma
 * DMA enabler (WdfDmaProfileScatterGather, max length TSII_FRAME_SIZE) and one 7.5 MB common
 * buffer; the logical address is rounded up to 8 MB by hand (the WDF alignment requirement
 * 0x7FFFFF is passed too but the code does not rely on it).
 * The status checks are as in the original: "< 0" after the enabler, "!= 0" after the buffer.
 */
NTSTATUS
TsiiInitDma(
    _In_ WDFDEVICE Device
    )
{
    WDF_COMMON_BUFFER_CONFIG commonBufferConfig;
    PDEVICE_EXTENSION pdx;
    LONGLONG delta;
    WDF_DMA_ENABLER_CONFIG dmaConfig;
    NTSTATUS status;
    LONGLONG alignedLa;

    status = STATUS_SUCCESS;
    DbgPrint("TsiiInitDma()\n");
    pdx = TsiiGetDeviceContext(Device);
    pdx->MaximumTransferLength = TSII_FRAME_SIZE;
    pdx->KernelFrameCount = TSII_KERNEL_FRAME_COUNT;
    WDF_DMA_ENABLER_CONFIG_INIT(&dmaConfig, WdfDmaProfileScatterGather, TSII_FRAME_SIZE);  /* 0x153C0 */
    status = WdfDmaEnablerCreate(pdx->Device, &dmaConfig, WDF_NO_OBJECT_ATTRIBUTES, &pdx->DmaEnabler);
    if (!NT_SUCCESS(status)) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    pdx->commonBufferSize = TSII_COMMON_BUFFER_SIZE;
    DbgPrint("commonBufferSize = 0x%x\n", TSII_COMMON_BUFFER_SIZE);
    DbgPrint("TSII_FRAME_SIZE = 0x%x\n", TSII_FRAME_SIZE);
    WDF_COMMON_BUFFER_CONFIG_INIT(&commonBufferConfig, TSII_COMMON_BUFFER_ALIGN);         /* 0x15330 */
    status = WdfCommonBufferCreateWithConfig(pdx->DmaEnabler, pdx->commonBufferSize, &commonBufferConfig,
                                             WDF_NO_OBJECT_ATTRIBUTES, &pdx->commonBuffer);
    if (status != STATUS_SUCCESS) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    pdx->CommonBufferVa = (PUCHAR)WdfCommonBufferGetAlignedVirtualAddress(pdx->commonBuffer);
    pdx->CommonBufferLa = WdfCommonBufferGetAlignedLogicalAddress(pdx->commonBuffer);
    DbgPrint("CommonBufferLA  High: 0x%x Low 0x%x\n", pdx->CommonBufferLa.HighPart, pdx->CommonBufferLa.LowPart);
    DbgPrint("CommonBufferLA Quad: 0x%llx\n", pdx->CommonBufferLa.QuadPart);
    DbgPrint("Common Buffer LA Unaligned:   0x%llx\n", pdx->CommonBufferLa.QuadPart);
    DbgPrint("Common Buffer VA Unaligned:   0x%p\n", pdx->CommonBufferVa);
    if (pdx->CommonBufferLa.QuadPart & TSII_COMMON_BUFFER_ALIGN) {
        alignedLa = (pdx->CommonBufferLa.QuadPart + TSII_COMMON_BUFFER_ALIGN) & ~(LONGLONG)TSII_COMMON_BUFFER_ALIGN;
        DbgPrint("Common Buffer LA Frame Aligned: 0x%x\n", (ULONG)alignedLa);
        delta = alignedLa - pdx->CommonBufferLa.QuadPart;
        pdx->CommonBufferLa.QuadPart = alignedLa;
        pdx->CommonBufferVa += delta;
        DbgPrint("Common Buffer VA Frame Aligned: 0x%llx\n", pdx->CommonBufferVa);
    }
    TsiiInitCommonBuffer(pdx->CommonBufferVa, pdx->CommonBufferLa);
    return status;
}
