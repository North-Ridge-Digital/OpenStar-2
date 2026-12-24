/*
 * tsii_flash.cpp - the card's NOR flash (BAR2 + 16 MB), tsii_bus.sys 1.0.9 (The 3D Crew).
 * See tsii_flash.h for the command set. Offsets are byte offsets into the 16 MB part; the layout
 * (include/tsii_hardware_registers.h) is PPC image 0x000000-0xBFFFFF, persistent config
 * 0xC00000-0xF7FFFF, U-Boot env 0xF80000, U-Boot 0xFC0000; the board info block is 32 bytes at 0x20.
 */
#include "tsii_precomp.h"

/* 0x10490 SpawnFlashJob */
NTSTATUS SpawnFlashJob(FlashOps op)
{
    NTSTATUS status;
    OBJECT_ATTRIBUTES threadObjAttrs;

    status = STATUS_SUCCESS;

    InitializeObjectAttributes(&threadObjAttrs, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);

    gPdx->board.currOp = op;

    status = PsCreateSystemThread(&gPdx->board.flashThread, THREAD_ALL_ACCESS, &threadObjAttrs,
                                  NULL, NULL, FlashThreadProc, NULL);
    if (status != STATUS_SUCCESS)
    {
        DbgPrint("Unable to create Flash Thread\n");
        return STATUS_SUCCESS;  /* original defect: the failure is reported as success */
    }

    return status;
}

/*
 * 0x10530 FlashEraseSectorsByRegionx8
 * Erases every 128 KB sector touched by [offset, offset + length): one sector-erase sequence with
 * all the sector addresses (raised to HIGH_LEVEL so the 50 us sector timeout is not missed), then
 * polls the first sector for 0xFF: 500 ms, then every 50 ms, for up to 3.5 s per sector.
 */
FlashStatus FlashEraseSectorsByRegionx8(UINT32 offset, UINT32 length)
{
    UINT32 sector_count;
    UINT32 sectorStart;
    UINT32 sectorEnd;
    KIRQL irql;
    UINT32 sector;
    UINT32 waitMs;
    LARGE_INTEGER waitNs100;

    sector_count = 0;
    sectorStart = offset & FLASH_SECTOR_MASK;
    sectorEnd = (offset + length - 1) & FLASH_SECTOR_MASK;

    KeRaiseIrql(HIGH_LEVEL, &irql);

    WRITE_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + FLASH_UNLOCK_ADDR1, 0xAA);
    WRITE_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + FLASH_UNLOCK_ADDR2, 0x55);
    WRITE_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + FLASH_UNLOCK_ADDR1, 0x80);
    WRITE_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + FLASH_UNLOCK_ADDR1, 0xAA);
    WRITE_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + FLASH_UNLOCK_ADDR2, 0x55);

    for (sector = sectorStart; sector <= sectorEnd; sector += FLASH_SECTOR_SIZE)
    {
        WRITE_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + sector, 0x30);
        sector_count++;
    }

    KeLowerIrql(irql);

    waitMs = 0;
    do
    {
        waitNs100.QuadPart = -10000LL * (waitMs ? 50 : 500);
        waitMs += (waitMs ? 50 : 500);
        KeDelayExecutionThread(KernelMode, FALSE, &waitNs100);
    } while ((READ_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + sectorStart) != 0xFF) &&
             (waitMs < (3500 * sector_count)));
    /* original defect: only the first sector is polled */

    if (waitMs >= (3500 * sector_count))
    {
        DbgPrint("Sector erase TIMEOUT! (3.5 s)\n");
        return FLASH_ERASE_TIMEOUT;
    }

    DbgPrint("Sectors erased completed in ~%d ms\n", waitMs);
    DbgPrint("Sector Erase completed...\n");

    return FLASH_SUCCESS;
}

/* 0x10710 FlashRead */
FlashStatus FlashRead(UINT32 offset, UINT32 length, PUCHAR oBuff)
{
    PUCHAR flashStartAddr;
    UINT32 flashLen;
    UINT32 ii;

    flashStartAddr = (PUCHAR)gPdx->board.flashBaseAddress + offset;
    flashLen = length;

    if (flashStartAddr > (PUCHAR)gPdx->board.flashEndAddress)
    {
        DbgPrint("flashStartAddr starts past end of flash region\n");
        return FLASH_OUTSIDE_REGION;
    }

    if (flashStartAddr + flashLen > (PUCHAR)gPdx->board.flashEndAddress)
    {
        DbgPrint("flash area spans past end of flash region\n");
        return FLASH_OUTSIDE_REGION;
    }

    if ((offset & 1) || (length & 1))
    {
        DbgPrint("flashStartAddr or flashLen starts on odd boundary\n");
        return FLASH_ALIGNMENT_ERROR;
    }

    if (oBuff == NULL)
    {
        DbgPrint("null output buffer\n");
        return FLASH_INVALID_PARAMETER;
    }

    __try
    {
        for (ii = 0; ii < flashLen; ii++)
        {
            *oBuff = READ_REGISTER_UCHAR(flashStartAddr);
            flashStartAddr++;
            oBuff++;
        }
    }
    /* INFERRED: the filter's source form; the code compares the exception code with 1 */
    __except (GetExceptionCode() == EXCEPTION_EXECUTE_HANDLER)
    {
        DbgPrint("Memory write exception: %d\n", GetExceptionCode());
        return FLASH_ACCESS_VIOLATION;
    }

    return FLASH_SUCCESS;
}

/*
 * 0x108A0 FlashWritex8
 * Erases the region, then programs it 8 bytes at a time with the write-to-buffer sequence
 * (AA/55, 25 @ sector, count-1 @ sector, data, 29 @ sector) and waits on the DQ6 toggle.
 */
FlashStatus FlashWritex8(UINT32 offset, UINT32 length, PUCHAR iBuff)
{
    PUCHAR flashStartAddr;
    UINT32 flashLen;
    FlashStatus status;
    UINT32 flashAddr;
    UINT32 bytesRemaining;
    UINT32 pageStart;
    UINT32 pageEnd;
    UINT32 pageByteCount;
    UINT32 thisSector;
    UINT32 page;
    UINT32 sector;
    PUCHAR pData;

    pData = iBuff;
    flashStartAddr = (PUCHAR)gPdx->board.flashBaseAddress + offset;
    flashLen = length;

    if (flashStartAddr > (PUCHAR)gPdx->board.flashEndAddress)
    {
        DbgPrint("flashStartAddr starts past end of flash region\n");
        return FLASH_OUTSIDE_REGION;
    }

    if (flashStartAddr + flashLen > (PUCHAR)gPdx->board.flashEndAddress)
    {
        DbgPrint("flash area spans past end of flash region\n");
        return FLASH_OUTSIDE_REGION;
    }

    if ((offset & 1) || (length & 1))
    {
        DbgPrint("flashStartAddr or flashLen starts on odd boundary\n");
        return FLASH_ALIGNMENT_ERROR;
    }

    if (iBuff == NULL)
    {
        DbgPrint("null input buffer\n");
        return FLASH_INVALID_PARAMETER;
    }

    status = FlashEraseSectorsByRegionx8(offset, length);
    if (status != FLASH_SUCCESS)
    {
        DbgPrint("Flash EraseSectorByRegion Error: %d\n", status);
        return status;
    }

    flashAddr = offset;
    bytesRemaining = length;
    pageStart = offset & ~0xF;
    pageEnd = offset + length;

    /* original defect: pages are 8 bytes but alignment is taken modulo 16 */
    pageByteCount = FLASH_WRITE_BUFFER_SIZE - (offset & 0xF);
    if (pageByteCount > length)
        pageByteCount = length;

    thisSector = 0;

    for (page = pageStart; page < pageEnd; page += FLASH_WRITE_BUFFER_SIZE)
    {
        sector = page & FLASH_SECTOR_MASK;
        if (sector != thisSector)
        {
            DbgPrint("Programming Sector: 0x%08x\n", sector);
            thisSector = sector;
        }

        WRITE_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + FLASH_UNLOCK_ADDR1, 0xAA);
        WRITE_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + FLASH_UNLOCK_ADDR2, 0x55);
        WRITE_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + sector, 0x25);
        WRITE_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + sector, (UCHAR)(pageByteCount - 1));

        bytesRemaining -= pageByteCount;

        __try
        {
            do
            {
                WRITE_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + flashAddr, *pData);
                flashAddr++;
                pData++;
            } while (--pageByteCount);

            WRITE_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + sector, 0x29);
            KeStallExecutionProcessor(20);

            /* original defect: a timeout is overwritten by the next page's result */
            status = ValidateFlashUsingDQ6ToggleTestx8(flashAddr);
        }
        __except (GetExceptionCode() == STATUS_ACCESS_VIOLATION)
        {
            DbgPrint("Flash Access Violation\n");
            return FLASH_ACCESS_VIOLATION;
        }

        pageByteCount = (bytesRemaining > FLASH_WRITE_BUFFER_SIZE) ? FLASH_WRITE_BUFFER_SIZE : bytesRemaining;
    }

    DbgPrint("Writing Completed (status %d)\n", status);

    return status;
}

/* 0x10BD0 ValidateFlashUsingDQ6ToggleTestx8 - waits (up to 500 us) for DQ6 to stop toggling */
FlashStatus ValidateFlashUsingDQ6ToggleTestx8(UINT32 flashAddr)
{
    FlashStatus status;
    UINT32 waitUs;
    UCHAR DQ6A;

    status = FLASH_SUCCESS;

    for (waitUs = 0; waitUs < 500; waitUs += 10)
    {
        DQ6A = READ_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + flashAddr - 1) & 0x40;
        if (DQ6A == (READ_REGISTER_UCHAR((PUCHAR)gPdx->board.flashBaseAddress + flashAddr - 1) & 0x40))
            break;

        KeStallExecutionProcessor(10);
    }

    /* original defect: the loop ends at waitUs == 500, so the timeout is never reported */
    if (waitUs > 500)
    {
        DbgPrint("WB TIMEOUT!\n");
        return FLASH_WRITE_TIMEOUT;
    }

    return status;
}

/*
 * 0x10C80 FlashReadBoardInfo - the 32-byte board info block at flash offset 0x20
 * In the original, ReadBoardInfo is the same code (the linker folded the two); both are kept.
 */
bool FlashReadBoardInfo(PUCHAR pData)
{
    PUCHAR flashStartAddr;
    UINT32 flashLen;
    UINT32 ii;

    flashStartAddr = (PUCHAR)(gPdx->board.flashBaseAddress + (FLASH_BOARD_INFO_OFFSET / sizeof(USHORT)));
    flashLen = FLASH_BOARD_INFO_SIZE;

    __try
    {
        for (ii = 0; ii < flashLen; ii++)
        {
            *pData = READ_REGISTER_UCHAR(flashStartAddr);
            flashStartAddr++;
            pData++;
        }
    }
    __except (GetExceptionCode() == EXCEPTION_EXECUTE_HANDLER)
    {
        DbgPrint("Memory write exception: %d\n", GetExceptionCode());
        return false;
    }

    return true;
}

/* 0x10C80 ReadBoardInfo - INFERRED: identical to FlashReadBoardInfo (folded with it in the original) */
bool ReadBoardInfo(PUCHAR pData)
{
    PUCHAR flashStartAddr;
    UINT32 flashLen;
    UINT32 ii;

    flashStartAddr = (PUCHAR)(gPdx->board.flashBaseAddress + (FLASH_BOARD_INFO_OFFSET / sizeof(USHORT)));
    flashLen = FLASH_BOARD_INFO_SIZE;

    __try
    {
        for (ii = 0; ii < flashLen; ii++)
        {
            *pData = READ_REGISTER_UCHAR(flashStartAddr);
            flashStartAddr++;
            pData++;
        }
    }
    __except (GetExceptionCode() == EXCEPTION_EXECUTE_HANDLER)
    {
        DbgPrint("Memory write exception: %d\n", GetExceptionCode());
        return false;
    }

    return true;
}

/*
 * 0x10D80 FlashThreadProc
 * Takes the request for board.currOp back off flashQueue and serves it. All four use
 * FlashFirmwareParams {offset, length} as input; the data buffer is the output buffer, also for
 * writes (METHOD_OUT_DIRECT, so it is the caller's data).
 */
VOID FlashThreadProc(PVOID pContext)
{
    NTSTATUS status;
    UINT32 flashLen;
    UCHAR gotRequest;
    WDFREQUEST request;
    PVOID iBuff;
    size_t iLen;
    PFlashFirmwareParams fwp;
    PVOID oBuff;
    size_t oLen;
    PUCHAR outputBuffer;
    FlashStatus rc;
    bool infoRc;

    UNREFERENCED_PARAMETER(pContext);

    status = STATUS_SUCCESS;
    flashLen = 0;
    gotRequest = FALSE;

    if (gPdx->board.currOp == READ)
    {
        DbgPrint("Looking for read request\n");

        status = TsiiGetPendingIoctlRequest(gPdx->flashQueue, IOCTL_TSII_FLASH_READ_FIRMWARE, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;     /* original defect: returns from a system thread without PsTerminateSystemThread */
        }
        gotRequest = TRUE;

        status = WdfRequestRetrieveInputBuffer(request, sizeof(FlashFirmwareParams), &iBuff, &iLen);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        }
        else
        {
            fwp = (PFlashFirmwareParams)iBuff;

            status = WdfRequestRetrieveOutputBuffer(request, fwp->length, &oBuff, &oLen);
            if (!NT_SUCCESS(status))
            {
                DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
                status = STATUS_UNSUCCESSFUL;
                goto CompleteRequest;
            }
            else
            {
                outputBuffer = (PUCHAR)oBuff;

                rc = FlashRead(fwp->offset, fwp->length, outputBuffer);
                if (rc != FLASH_SUCCESS)
                {
                    DbgPrint("Flash Read Error: %d\n", rc);
                    status = STATUS_UNSUCCESSFUL;
                }
                else
                {
                    flashLen = fwp->length;
                    status = STATUS_SUCCESS;
                }

                DbgPrint("FlashRead Success\n");    /* original defect: printed on failure too */
            }
        }
    }
    else if (gPdx->board.currOp == WRITE)
    {
        DbgPrint("Looking for write request\n");

        status = TsiiGetPendingIoctlRequest(gPdx->flashQueue, IOCTL_TSII_FLASH_WRITE_FIRMWARE, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;

        status = WdfRequestRetrieveInputBuffer(request, sizeof(FlashFirmwareParams), &iBuff, &iLen);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfRequestRetrieveInputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        }
        else
        {
            fwp = (PFlashFirmwareParams)iBuff;

            status = WdfRequestRetrieveOutputBuffer(request, fwp->length, &oBuff, &oLen);
            if (!NT_SUCCESS(status))
            {
                DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
                status = STATUS_UNSUCCESSFUL;
                goto CompleteRequest;
            }
            else
            {
                outputBuffer = (PUCHAR)oBuff;

                rc = FlashWritex8(fwp->offset, fwp->length, outputBuffer);
                if (rc != FLASH_SUCCESS)
                {
                    DbgPrint("Flash Read Error: %d\n", rc);     /* original defect: says Read */
                    status = STATUS_UNSUCCESSFUL;
                }
                else
                {
                    flashLen = fwp->length;
                    status = STATUS_SUCCESS;
                }

                DbgPrint("FlashWrite Success\n");
            }
        }
    }
    else if (gPdx->board.currOp == ERASE)
    {
        DbgPrint("Erase Firmware\n");

        status = TsiiGetPendingIoctlRequest(gPdx->flashQueue, IOCTL_TSII_FLASH_ERASE_FIRMWARE, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;

        /* original defect: nothing is erased, the request just completes */
    }
    else if (gPdx->board.currOp == INFO)
    {
        DbgPrint("Get Board Info\n");

        status = TsiiGetPendingIoctlRequest(gPdx->flashQueue, IOCTL_TSII_GET_BOARD_INFO, &request);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("Unable to retrieve request from pending queue! 0x%08x\n", status);
            return;
        }
        gotRequest = TRUE;

        status = WdfRequestRetrieveOutputBuffer(request, 0, &oBuff, &oLen);
        if (!NT_SUCCESS(status))
        {
            DbgPrint("WdfRequestRetrieveOutputBuffer failed %x\n", status);
            status = STATUS_UNSUCCESSFUL;
            goto CompleteRequest;
        }
        else
        {
            outputBuffer = (PUCHAR)oBuff;

            infoRc = FlashReadBoardInfo(outputBuffer);
            if (!infoRc)
            {
                DbgPrint("Error Reading Board Info: %d\n", infoRc);
                status = STATUS_UNSUCCESSFUL;
            }
            else
            {
                status = STATUS_SUCCESS;
            }
            /* original defect: Information stays 0, so the 32 bytes are not reported as returned */
        }
    }

CompleteRequest:
    if (gotRequest)
        WdfRequestCompleteWithInformation(request, status, flashLen);

    PsTerminateSystemThread(STATUS_SUCCESS);
}
