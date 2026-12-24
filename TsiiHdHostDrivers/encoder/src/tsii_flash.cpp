/*
 * tsii_flash.cpp - firmware flash read/write of the encoder card (tsii_encoder.sys 1.0.9).
 *
 * Authors: The 3D Crew (the in-house IntelliStar developer group, Atlanta). Reconstruction of
 * c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_encoder_driver_project\sys\tsii_flash.cpp
 * from the 1.0.9 checked build and its PDB, functions in the original line order.
 *
 * The flash is reached directly through BAR2 (encoder.flashBaseAddress = BAR2 + 16 MB, 16 MB
 * window, PUSHORT). It is a 16-bit wide AMD-command-set part: unlock cycles at word addresses
 * 0x555/0x2AA, 64 Kword (128 KB) sectors, 16-word write buffer. The card's bus is big-endian, so
 * command words go out byte-swapped. Offsets given by user mode are byte offsets into the window.
 *
 * The PDB line numbers leave gaps (54-75, 85-122, 193-271, 440-663, 695-738): code not in this
 * build (INFERRED: x8 variants as in the bus driver's tsii_flash.cpp, compiled out).
 */
#include "tsii_precomp.h"
#include "tsii_encoder_wdf.h"

/* 0x136B0 SpawnFlashJob */
NTSTATUS
SpawnFlashJob(
    FlashOps op
    )
{
    OBJECT_ATTRIBUTES threadObjAttrs;

    DbgPrint("SpawnFlashJob\n");
    InitializeObjectAttributes(&threadObjAttrs, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);
    gPdx->encoder.currFlashOp = op;
    /* original defect: thread handle never closed */
    if (PsCreateSystemThread(&gPdx->encoder.flashThread,
                             THREAD_ALL_ACCESS,
                             &threadObjAttrs,
                             NULL,
                             NULL,
                             FlashThreadProc,
                             NULL) != STATUS_SUCCESS) {
        DbgPrint("Unable to create Flash Thread\n");
    }
    return STATUS_SUCCESS;
}

/* 0x13760 FlashUnlockSeq -- AA to 0x555, 55 to 0x2AA */
void
FlashUnlockSeq(void)
{
    WRITE_REGISTER_USHORT(gPdx->encoder.flashBaseAddress + FLASH_X16_UNLOCK_ADDR1, htons(FLASH_CMD_UNLOCK1));
    WRITE_REGISTER_USHORT(gPdx->encoder.flashBaseAddress + FLASH_X16_UNLOCK_ADDR2, htons(FLASH_CMD_UNLOCK2));
}

/* 0x137C0 FlashSectorEraseCmd -- unlock, 80 to 0x555, unlock */
void
FlashSectorEraseCmd(void)
{
    FlashUnlockSeq();
    WRITE_REGISTER_USHORT(gPdx->encoder.flashBaseAddress + FLASH_X16_UNLOCK_ADDR1, htons(FLASH_CMD_ERASE_SETUP));
    FlashUnlockSeq();
}

/* 0x13800 FlashEraseProgResume -- sector erase command (30) to a sector address */
void
FlashEraseProgResume(
    unsigned int sector
    )
{
    WRITE_REGISTER_USHORT(&gPdx->encoder.flashBaseAddress[sector], htons(FLASH_CMD_SECTOR_ERASE));
}

/*
 * 0x13840 FlashEraseSectorsByRegionx16 -- erases every sector touched by [offset, offset+length)
 * with one multi-sector erase command, then polls the first sector for 0xFF.
 */
FlashStatus
FlashEraseSectorsByRegionx16(
    unsigned int offset,
    unsigned int length
    )
{
    LARGE_INTEGER waitNs100;
    unsigned int sector;
    unsigned int sector_count;
    unsigned int sectorStart;
    unsigned int waitMs;
    unsigned int sectorEnd;
    KIRQL irql;

    sector_count = 0;
    DbgPrint("FlashEraseSectorsByRegionx16()\n");
    sectorStart = (offset >> 1) & FLASH_X16_SECTOR_MASK;
    sectorEnd = ((offset + length - 1) >> 1) & FLASH_X16_SECTOR_MASK;

    /* the sector addresses must follow the command within the 50 us sector-erase window */
    KeRaiseIrql(HIGH_LEVEL, &irql);
    FlashSectorEraseCmd();
    for (sector = sectorStart; sector <= sectorEnd; sector += FLASH_X16_SECTOR_WORDS) {
        sector_count++;
        FlashEraseProgResume(sector);
    }
    KeLowerIrql(irql);

    waitMs = 0;
    do {
        /* first wait 500 ms, then 50 ms steps */
        waitNs100.QuadPart = (LONGLONG)(waitMs ? 50 : 500) * -10000LL;
        waitMs += waitMs ? 50 : 500;
        KeDelayExecutionThread(KernelMode, FALSE, &waitNs100);
        if (READ_REGISTER_UCHAR((PUCHAR)&gPdx->encoder.flashBaseAddress[sectorStart]) == 0xFF) {
            break;
        }
    } while (waitMs < FLASH_SECTOR_ERASE_MS * sector_count);

    if (waitMs < FLASH_SECTOR_ERASE_MS * sector_count) {
        DbgPrint("Sector Erase completed in ~%d ms\n", waitMs);
    } else {
        DbgPrint("Sector erase TIMEOUT! (3.5 s)\n");
        return FLASH_ERASE_TIMEOUT;
    }
    DbgPrint("Sector Erase completed...\n");
    return FLASH_SUCCESS;
}

/* 0x139A0 FlashRead -- byte reads from the flash window */
FlashStatus
FlashRead(
    unsigned int offset,
    unsigned int length,
    unsigned char *oBuff
    )
{
    unsigned char *flashStartAddr;
    unsigned int flashLen;
    unsigned int ii;
    ULONG exceptionCode;

    flashStartAddr = (unsigned char *)gPdx->encoder.flashBaseAddress + offset;
    flashLen = length;
    if (flashStartAddr > (unsigned char *)gPdx->encoder.flashEndAddress) {
        DbgPrint("flashStartAddr starts past end of flash region\n");
        return FLASH_OUTSIDE_REGION;
    }
    if (flashStartAddr + flashLen > (unsigned char *)gPdx->encoder.flashEndAddress) {
        DbgPrint("flash area spans past end of flash region\n");
        return FLASH_OUTSIDE_REGION;
    }
    if ((offset & 1) || (length & 1)) {
        DbgPrint("flashStartAddr or flashLen starts on odd boundary\n");
        return FLASH_ALIGNMENT_ERROR;
    }
    if (oBuff == NULL) {
        DbgPrint("null output buffer\n");
        return FLASH_INVALID_PARAMETER;
    }
    __try {
        for (ii = 0; ii < flashLen; ii++) {
            *oBuff++ = READ_REGISTER_UCHAR(flashStartAddr++);
        }
    }
    __except (TSII_EXCEPTION_FILTER_CODE_IS_1(exceptionCode)) {   /* original defect, see precomp */
        DbgPrint("Memory write exception: %d\n", exceptionCode);
        return FLASH_ACCESS_VIOLATION;
    }
    return FLASH_SUCCESS;
}

/*
 * 0x13B30 FlashWritex16 -- erase the touched sectors, then program 16-word pages with the
 * write-buffer sequence: unlock, 25 to the sector, word count - 1, the data words, 29, then
 * poll DQ6. The data words are written as they come (the caller supplies them in card order).
 */
FlashStatus
FlashWritex16(
    unsigned int offset,
    unsigned int length,
    unsigned char *iBuff
    )
{
    unsigned int flashStart16;
    unsigned int length16;
    unsigned short *pData;
    FlashStatus status;
    unsigned char *flashStartAddr;
    unsigned int flashLen;
    unsigned int flashAddr;
    unsigned int wordsRemaining;
    unsigned int firstPage;
    unsigned int lastPage;
    unsigned int pageWordCount;
    unsigned int thisSector;
    unsigned int page;
    unsigned int sector;
    ULONG exceptionCode;

    flashStart16 = offset >> 1;
    length16 = length >> 1;
    pData = (unsigned short *)iBuff;
    status = FLASH_SUCCESS;
    flashStartAddr = (unsigned char *)gPdx->encoder.flashBaseAddress + offset;
    flashLen = length;
    if (flashStartAddr > (unsigned char *)gPdx->encoder.flashEndAddress) {
        DbgPrint("flashStartAddr starts past end of flash region\n");
        return FLASH_OUTSIDE_REGION;
    }
    if (flashStartAddr + flashLen > (unsigned char *)gPdx->encoder.flashEndAddress) {
        DbgPrint("flash area spans past end of flash region\n");
        return FLASH_OUTSIDE_REGION;
    }
    if ((offset & 1) || (length & 1)) {
        DbgPrint("flashStartAddr or flashLen starts on odd boundary\n");
        return FLASH_ALIGNMENT_ERROR;
    }
    if (iBuff == NULL) {
        DbgPrint("null input buffer\n");
        return FLASH_INVALID_PARAMETER;
    }

    status = FlashEraseSectorsByRegionx16(offset, length);
    if (status != FLASH_SUCCESS) {
        DbgPrint("Flash EraseSectorByRegion Error: %d\n", status);
        return status;
    }

    flashAddr = flashStart16;
    wordsRemaining = length16;
    firstPage = flashStart16 & ~(FLASH_X16_PAGE_WORDS - 1);
    lastPage = (flashStart16 + length16 - 1) & ~(FLASH_X16_PAGE_WORDS - 1);
    pageWordCount = FLASH_X16_PAGE_WORDS - (flashStart16 & (FLASH_X16_PAGE_WORDS - 1));
    if (pageWordCount > length16) {
        pageWordCount = length16;
    }
    thisSector = 0;
    for (page = firstPage; page <= lastPage; page += FLASH_X16_PAGE_WORDS) {
        sector = page & FLASH_X16_SECTOR_MASK;
        if (sector != thisSector) {
            DbgPrint("Programming Sector: 0x%08x\n", sector);
            thisSector = sector;
        }
        FlashUnlockSeq();
        WRITE_REGISTER_USHORT(&gPdx->encoder.flashBaseAddress[sector], htons(FLASH_CMD_WRITE_TO_BUFFER));
        WRITE_REGISTER_USHORT(&gPdx->encoder.flashBaseAddress[sector], htons(pageWordCount - 1));
        wordsRemaining -= pageWordCount;
        __try {
            do {
                WRITE_REGISTER_USHORT(&gPdx->encoder.flashBaseAddress[flashAddr++], *pData++);
            } while (--pageWordCount);
            WRITE_REGISTER_USHORT(&gPdx->encoder.flashBaseAddress[sector], htons(FLASH_CMD_PROGRAM_BUFFER));
            KeStallExecutionProcessor(20);
            /* original defect: the result of every page but the last is overwritten */
            status = ValidateFlashUsingDQ6ToggleTest(flashAddr);
        }
        __except ((exceptionCode = GetExceptionCode()) == STATUS_ACCESS_VIOLATION) {
            DbgPrint("Flash Access Violation\n");
            return FLASH_ACCESS_VIOLATION;
        }
        pageWordCount = (wordsRemaining > FLASH_X16_PAGE_WORDS) ? FLASH_X16_PAGE_WORDS : wordsRemaining;
    }
    DbgPrint("Writing Completed (status %d)\n", status);
    return status;
}

/*
 * 0x13E70 ValidateFlashUsingDQ6ToggleTest -- waits (10 us steps, 500 us) until DQ6 of the last
 * programmed word stops toggling. original defect: both reads are compared with each other
 * correctly, but the timeout test is "> 500" after a loop that stops at 500, so
 * FLASH_WRITE_TIMEOUT is never returned.
 */
FlashStatus
ValidateFlashUsingDQ6ToggleTest(
    ULONG flashAddr
    )
{
    FlashStatus status;
    unsigned int waitUs;
    unsigned short DQ6A;
    unsigned short DQ6B;

    status = FLASH_SUCCESS;
    waitUs = 0;
    do {
        DQ6A = ntohs(READ_REGISTER_USHORT(&gPdx->encoder.flashBaseAddress[flashAddr - 1])) & FLASH_DQ6_TOGGLE;
        DQ6B = ntohs(READ_REGISTER_USHORT(&gPdx->encoder.flashBaseAddress[flashAddr - 1])) & FLASH_DQ6_TOGGLE;
        if (DQ6A == DQ6B) {
            break;
        }
        waitUs += 10;
        KeStallExecutionProcessor(10);
    } while (waitUs < FLASH_WB_TIMEOUT_US);

    if (waitUs > FLASH_WB_TIMEOUT_US) {
        DbgPrint("WB TIMEOUT!\n");
        status = FLASH_WRITE_TIMEOUT;
    }
    return status;
}

/*
 * 0x13F30 FlashThreadProc -- serves the request the front end put on flashQueue.
 * Input buffer: FlashFirmwareParams {offset, length} (byte offsets into the 16 MB window).
 * READ:  output buffer (at least length bytes) receives the flash bytes; Information = length.
 * WRITE: the *output* buffer (METHOD_OUT_DIRECT, at least length bytes) holds the data to
 *        program; Information = length.
 * ERASE: original defect -- only retrieves and completes the request (STATUS_SUCCESS), nothing
 *        is erased (writes erase the sectors they touch themselves).
 */
VOID
FlashThreadProc(
    PVOID pContext
    )
{
    NTSTATUS status;
    ULONG flashLen;
    BOOLEAN gotRequest;
    WDFREQUEST request;
    PVOID iBuff;
    size_t iLen;
    PVOID oBuff;
    size_t oLen;
    PFlashFirmwareParams fwp;
    PUCHAR outputBuffer;
    FlashStatus rc;

    UNREFERENCED_PARAMETER(pContext);

    status = STATUS_SUCCESS;
    flashLen = 0;
    gotRequest = FALSE;
    DbgPrint("FlashThreadProc()\n");

    if (gPdx->encoder.currFlashOp == READ) {
        DbgPrint("Looking for read request\n");
        status = TsiiGetPendingIoctlRequest(gPdx->flashQueue, IOCTL_TSII_FLASH_READ_FIRMWARE, &request);
        if (!NT_SUCCESS(status)) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;     /* original defect: returns without PsTerminateSystemThread */
        }
        gotRequest = TRUE;
        DbgPrint("Retrieving InputBuffer for request\n");
        status = WdfRequestRetrieveInputBuffer(request, sizeof(FlashFirmwareParams), &iBuff, &iLen);
        if (!NT_SUCCESS(status)) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        } else {
            fwp = (PFlashFirmwareParams)iBuff;
            DbgPrint("Retrieving OutputBuffer for request\n");
            status = WdfRequestRetrieveOutputBuffer(request, fwp->length, &oBuff, &oLen);
            if (!NT_SUCCESS(status)) {
                DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
                status = STATUS_UNSUCCESSFUL;
                goto CompleteRequest;
            } else {
                outputBuffer = (PUCHAR)oBuff;
                rc = FlashRead(fwp->offset, fwp->length, outputBuffer);
                if (rc != FLASH_SUCCESS) {
                    DbgPrint("Flash Read Error: %d\n", rc);
                    status = STATUS_UNSUCCESSFUL;
                } else {
                    DbgPrint("FlashRead Success\n");
                    flashLen = fwp->length;
                    status = STATUS_SUCCESS;
                }
            }
        }
    } else if (gPdx->encoder.currFlashOp == WRITE) {
        DbgPrint("Looking for write request\n");
        status = TsiiGetPendingIoctlRequest(gPdx->flashQueue, IOCTL_TSII_FLASH_WRITE_FIRMWARE, &request);
        if (!NT_SUCCESS(status)) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;
        DbgPrint("Retrieving InputBuffer for request\n");
        status = WdfRequestRetrieveInputBuffer(request, sizeof(FlashFirmwareParams), &iBuff, &iLen);
        if (!NT_SUCCESS(status)) {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        } else {
            fwp = (PFlashFirmwareParams)iBuff;
            DbgPrint("Retrieving OutputBuffer for request\n");
            status = WdfRequestRetrieveOutputBuffer(request, fwp->length, &oBuff, &oLen);
            if (!NT_SUCCESS(status)) {
                DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
                status = STATUS_UNSUCCESSFUL;
                goto CompleteRequest;
            } else {
                outputBuffer = (PUCHAR)oBuff;
                rc = FlashWritex16(fwp->offset, fwp->length, outputBuffer);
                if (rc != FLASH_SUCCESS) {
                    DbgPrint("Flash Read Error: %d\n", rc);     /* sic */
                    status = STATUS_UNSUCCESSFUL;
                } else {
                    DbgPrint("FlashWrite Success\n");
                    flashLen = fwp->length;
                    status = STATUS_SUCCESS;
                }
            }
        }
    } else if (gPdx->encoder.currFlashOp == ERASE) {
        DbgPrint("Erase Firmware\n");
        status = TsiiGetPendingIoctlRequest(gPdx->flashQueue, IOCTL_TSII_FLASH_ERASE_FIRMWARE, &request);
        if (!NT_SUCCESS(status)) {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;
    }

CompleteRequest:
    if (gotRequest) {
        WdfRequestCompleteWithInformation(request, status, flashLen);
    }
    PsTerminateSystemThread(STATUS_SUCCESS);
}
