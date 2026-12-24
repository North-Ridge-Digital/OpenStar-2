/*
 * flash.c -- firmware flash access (IOCTL_TSII_FLASH_*, IOCTL_TSII_GET_BOARD_INFO).
 *
 * The handlers (board.c) park the request on flashQueue and start a one-shot system thread that
 * retrieves it again and performs the operation. The flash is driven with AMD/Spansion
 * command-set byte writes (unlock 0xAA@0xAAA / 0x55@0x555, sector erase 0x80/0x30, write-buffer
 * program 0x25/0x29) on 128 KB sectors.
 *
 * In TSII_BUS 6.12 the flash window (FlashBase/FlashEnd, DEVICE_EXTENSION +1336/+1344) is never
 * assigned: these paths are carried over from the earlier board generation, whose flash was
 * memory-mapped through a BAR. On the Cirrus card FlashBase and FlashEnd are NULL, so
 * FLASH_READ/WRITE fail the range check for any non-zero offset or length (-3 -> STATUS_UNSUCCESSFUL),
 * FLASH_ERASE succeeds without doing anything, and GET_BOARD_INFO reads from virtual address 0x20
 * (a bugcheck).
 */
#include "tsii_bus.h"

#define TSII_FLASH_SECTOR_MASK  0xFE0000
#define TSII_FLASH_SECTOR_SIZE  0x20000     /* IDA shows &KeStallExecutionProcessor (IAT 0x20000) */
#define TSII_FLASH_BYTE(offset) ((PUCHAR)(gPdx->FlashBase + (offset)))


/*
 * 0x110E0 -- erases every sector touched by [Offset, Offset+Length). The command sequence is
 * issued at HIGH_LEVEL; completion is polled (500 ms, then 50 ms steps) until the first byte
 * reads 0xFF, allowing 3.5 s per sector. Returns -11 on timeout.
 */
static LONG
FlashEraseSectorByRegion(
    _In_ ULONG Offset,
    _In_ ULONG Length
    )
{
    KIRQL oldIrql;
    ULONG lastSector;
    ULONG waitedMs;
    ULONG firstSector;
    int sectors;
    ULONG sector;
    LARGE_INTEGER interval;
    int delayMs;
    int stepMs;

    sectors = 0;
    firstSector = Offset & TSII_FLASH_SECTOR_MASK;
    lastSector = (Offset + Length - 1) & TSII_FLASH_SECTOR_MASK;
    KeRaiseIrql(HIGH_LEVEL, &oldIrql);
    WRITE_REGISTER_UCHAR(TSII_FLASH_BYTE(0xAAA), 0xAA);
    WRITE_REGISTER_UCHAR(TSII_FLASH_BYTE(0x555), 0x55);
    WRITE_REGISTER_UCHAR(TSII_FLASH_BYTE(0xAAA), 0x80);
    WRITE_REGISTER_UCHAR(TSII_FLASH_BYTE(0xAAA), 0xAA);
    WRITE_REGISTER_UCHAR(TSII_FLASH_BYTE(0x555), 0x55);
    for (sector = firstSector; sector <= lastSector; sector += TSII_FLASH_SECTOR_SIZE) {
        WRITE_REGISTER_UCHAR(TSII_FLASH_BYTE(sector), 0x30);
        ++sectors;
    }
    KeLowerIrql(oldIrql);
    waitedMs = 0;
    do {
        delayMs = waitedMs ? 50 : 500;
        interval.QuadPart = -10000LL * delayMs;
        stepMs = waitedMs ? 50 : 500;
        waitedMs += stepMs;
        KeDelayExecutionThread(KernelMode, FALSE, &interval);
    } while (READ_REGISTER_UCHAR(TSII_FLASH_BYTE(firstSector)) != 0xFF && waitedMs < (ULONG)(3500 * sectors));
    if (waitedMs >= (ULONG)(3500 * sectors)) {
        DbgPrint("Sector erase TIMEOUT! (3.5 s)\n");
        return -11;
    }
    DbgPrint("Sectors erased completed in ~%d ms\n", waitedMs);
    DbgPrint("Sector Erase completed...\n");
    return 0;
}

/*
 * 0x112F0 -- copies Length bytes of flash at Offset to Buffer (byte reads). -3 range, -4 odd
 * offset/length, -1 NULL buffer.
 */
static LONG
FlashRead(
    _In_ ULONG Offset,
    _In_ ULONG Length,
    _Out_writes_bytes_(Length) PUCHAR Buffer
    )
{
    PUCHAR flash;
    ULONG i;
    PUCHAR out;

    out = Buffer;
    flash = gPdx->FlashBase + Offset;
    if (flash > gPdx->FlashEnd) {
        DbgPrint("flashStartAddr starts past end of flash region\n");
        return -3;
    }
    if (flash + Length > gPdx->FlashEnd) {
        DbgPrint("flash area spans past end of flash region\n");
        return -3;
    }
    if ((Offset & 1) || (Length & 1)) {
        DbgPrint("flashStartAddr or flashLen starts on odd boundary\n");
        return -4;
    }
    if (Buffer == NULL) {
        DbgPrint("null output buffer\n");
        return -1;
    }
    __try {
        for (i = 0; i < Length; ++i) {
            *out++ = READ_REGISTER_UCHAR(flash++);
        }
    } __except (TSII_EXCEPTION_FILTER_CODE_1) {
        DbgPrint("Memory write exception: %d\n", GetExceptionCode());
        return -5;
    }
    return 0;
}

/*
 * 0x117A0 -- toggle-bit wait (DQ6) after a write-buffer program; -12 on timeout. Two reads that
 * agree end the wait, so it effectively never waits (original).
 */
static LONG
FlashWaitWriteBuffer(
    _In_ ULONG Offset
    )
{
    ULONG i;
    UCHAR toggle;
    LONG status;

    status = 0;
    for (i = 0; i < 500; i += 10) {
        toggle = READ_REGISTER_UCHAR(TSII_FLASH_BYTE(Offset - 1LL)) & 0x40;
        if (toggle == (READ_REGISTER_UCHAR(TSII_FLASH_BYTE(Offset - 1LL)) & 0x40)) {
            break;
        }
        KeStallExecutionProcessor(10);
    }
    if (i > 500) {
        DbgPrint("WB TIMEOUT!\n");
        return -12;
    }
    return status;
}

/*
 * 0x11450 -- erases the region, then programs it 8 bytes at a time with write-buffer commands.
 * (The first chunk length is computed from Offset & 0xF, as in the original.)
 */
static LONG
FlashWrite(
    _In_ ULONG Offset,
    _In_ ULONG Length,
    _In_reads_bytes_(Length) PUCHAR Buffer
    )
{
    PUCHAR in;
    ULONG chunk;
    PUCHAR flash;
    ULONG address;
    LONG status;
    ULONG currentSector;
    ULONG sector;
    ULONG remaining;
    ULONG writeOffset;
    ULONG nextChunk;

    in = Buffer;
    flash = gPdx->FlashBase + Offset;
    if (flash > gPdx->FlashEnd) {
        DbgPrint("flashStartAddr starts past end of flash region\n");
        return -3;
    }
    if (flash + Length > gPdx->FlashEnd) {
        DbgPrint("flash area spans past end of flash region\n");
        return -3;
    }
    if ((Offset & 1) || (Length & 1)) {
        DbgPrint("flashStartAddr or flashLen starts on odd boundary\n");
        return -4;
    }
    if (Buffer == NULL) {
        DbgPrint("null input buffer\n");
        return -1;
    }
    status = FlashEraseSectorByRegion(Offset, Length);
    if (status != 0) {
        DbgPrint("Flash EraseSectorByRegion Error: %d\n", status);
        return status;
    }
    writeOffset = Offset;
    remaining = Length;
    chunk = 8 - (Offset & 0xF);
    if (chunk > Length) {
        chunk = Length;
    }
    currentSector = 0;
    for (address = Offset & 0xFFFFFFF0; address < Length + Offset; address += 8) {
        sector = address & TSII_FLASH_SECTOR_MASK;
        if (sector != currentSector) {
            DbgPrint("Programming Sector: 0x%08x\n", sector);
            currentSector = sector;
        }
        WRITE_REGISTER_UCHAR(TSII_FLASH_BYTE(0xAAA), 0xAA);
        WRITE_REGISTER_UCHAR(TSII_FLASH_BYTE(0x555), 0x55);
        WRITE_REGISTER_UCHAR(TSII_FLASH_BYTE(sector), 0x25);
        WRITE_REGISTER_UCHAR(TSII_FLASH_BYTE(sector), (UCHAR)(chunk - 1));
        remaining -= chunk;
        __try {
            do {
                WRITE_REGISTER_UCHAR(TSII_FLASH_BYTE(writeOffset++), *in++);
            } while (--chunk != 0);
            WRITE_REGISTER_UCHAR(TSII_FLASH_BYTE(sector), 0x29);
            KeStallExecutionProcessor(20);
            status = FlashWaitWriteBuffer(writeOffset);
        } __except (GetExceptionCode() == STATUS_ACCESS_VIOLATION) {
            DbgPrint("Flash Access Violation\n");
            return -5;
        }
        nextChunk = remaining <= 8 ? remaining : 8;
        chunk = nextChunk;
    }
    DbgPrint("Writing Completed (status %d)\n", status);
    return status;
}

/*
 * 0x1ADD0 TsiiReadBoardInfo -- 32 bytes from flash offset 0x20.
 */
BOOLEAN
TsiiReadBoardInfo(
    _Out_writes_bytes_(32) PCHAR Buffer
    )
{
    PUCHAR flash;
    ULONG i;

    flash = gPdx->FlashBase + 32;
    __try {
        for (i = 0; i < 32; ++i) {
            *Buffer++ = READ_REGISTER_UCHAR(flash++);
        }
    } __except (TSII_EXCEPTION_FILTER_CODE_1) {
        DbgPrint("Memory write exception: %d\n", GetExceptionCode());
        return FALSE;
    }
    return TRUE;
}

/*
 * 0x11870 TsiiFlashThread -- performs gPdx->FlashOperation on the matching request from
 * flashQueue. "Flash Read Error" is printed for write failures too, and the success lines are
 * printed regardless of the result (original).
 */
VOID
TsiiFlashThread(
    _In_ PVOID StartContext
    )
{
    size_t outLength;
    PVOID outBuffer;
    PVOID out;
    ULONG information;
    size_t inLength;
    BOOLEAN haveRequest;
    PVOID inBuffer;
    WDFREQUEST request;
    NTSTATUS status;
    PFlashFirmwareParams params;
    LONG readResult;
    LONG writeResult;
    BOOLEAN infoResult;

    UNREFERENCED_PARAMETER(StartContext);
    status = STATUS_SUCCESS;
    information = 0;
    haveRequest = FALSE;
    /*
     * if/else-if chain (not a switch) with every error exit written out in place, as laid out
     * in the original. A failed queue lookup returns without PsTerminateSystemThread.
     */
    if (gPdx->FlashOperation == READ_FLASH) {
        DbgPrint("Looking for read request\n");
        status = TsiiRetrieveRequest(gPdx->flashQueue, IOCTL_TSII_FLASH_READ_FIRMWARE, &request);
        if (status < 0) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        haveRequest = TRUE;
        status = WdfRequestRetrieveInputBuffer(request, sizeof(FlashFirmwareParams), &inBuffer, &inLength);
        if (status < 0) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto Complete;
        }
        params = (PFlashFirmwareParams)inBuffer;
        status = WdfRequestRetrieveOutputBuffer(request, params->length, &outBuffer, &outLength);
        if (status < 0) {
            DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto Complete;
        }
        out = outBuffer;
        readResult = FlashRead(params->offset, params->length, (PUCHAR)out);
        if (readResult != 0) {
            DbgPrint("Flash Read Error: %d\n", readResult);
            status = STATUS_UNSUCCESSFUL;
        } else {
            information = params->length;
            status = STATUS_SUCCESS;
        }
        DbgPrint("FlashRead Success\n");
    } else if (gPdx->FlashOperation == WRITE_FLASH) {
        DbgPrint("Looking for write request\n");
        status = TsiiRetrieveRequest(gPdx->flashQueue, IOCTL_TSII_FLASH_WRITE_FIRMWARE, &request);
        if (status < 0) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        haveRequest = TRUE;
        status = WdfRequestRetrieveInputBuffer(request, sizeof(FlashFirmwareParams), &inBuffer, &inLength);
        if (status < 0) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto Complete;
        }
        params = (PFlashFirmwareParams)inBuffer;
        /* the data to program comes in the (METHOD_OUT_DIRECT) output buffer */
        status = WdfRequestRetrieveOutputBuffer(request, params->length, &outBuffer, &outLength);
        if (status < 0) {
            DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto Complete;
        }
        out = outBuffer;
        writeResult = FlashWrite(params->offset, params->length, (PUCHAR)out);
        if (writeResult != 0) {
            DbgPrint("Flash Read Error: %d\n", writeResult);
            status = STATUS_UNSUCCESSFUL;
        } else {
            information = params->length;
            status = STATUS_SUCCESS;
        }
        DbgPrint("FlashWrite Success\n");
    } else if (gPdx->FlashOperation == ERASE_FLASH) {   /* completes with success without erasing */
        DbgPrint("Erase Firmware\n");
        status = TsiiRetrieveRequest(gPdx->flashQueue, IOCTL_TSII_FLASH_ERASE_FIRMWARE, &request);
        if (status < 0) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        haveRequest = TRUE;
    } else if (gPdx->FlashOperation == 3) {             /* GET_BOARD_INFO */
        DbgPrint("Get Board Info\n");
        status = TsiiRetrieveRequest(gPdx->flashQueue, IOCTL_TSII_GET_BOARD_INFO, &request);
        if (status < 0) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        haveRequest = TRUE;
        status = WdfRequestRetrieveOutputBuffer(request, 0, &outBuffer, &outLength);
        if (status < 0) {
            DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto Complete;
        }
        out = outBuffer;
        infoResult = TsiiReadBoardInfo((PCHAR)out);
        if (infoResult) {
            status = STATUS_SUCCESS;
        } else {
            DbgPrint("Error Reading Board Info: %d\n", 0);
            status = STATUS_UNSUCCESSFUL;
        }
    }

Complete:
    if (haveRequest) {
        WdfRequestCompleteWithInformation(request, status, information);
    }
    PsTerminateSystemThread(STATUS_SUCCESS);
}

/*
 * 0x11010 TsiiSpawnFlashJob -- always returns STATUS_SUCCESS, even when the thread cannot be
 * created (the parked request then stays on flashQueue).
 */
NTSTATUS
TsiiSpawnFlashJob(
    _In_ ULONG Operation
    )
{
    OBJECT_ATTRIBUTES objectAttributes;
    NTSTATUS status;

    status = STATUS_SUCCESS;
    InitializeObjectAttributes(&objectAttributes, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);
    gPdx->FlashOperation = Operation;
    status = PsCreateSystemThread(&gPdx->FlashThread, THREAD_ALL_ACCESS, &objectAttributes, NULL, NULL,
                                  TsiiFlashThread, NULL);
    if (status != STATUS_SUCCESS) {
        DbgPrint("Unable to create Flash Thread\n");
    }
    return STATUS_SUCCESS;
}
