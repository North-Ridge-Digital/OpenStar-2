/*
 * tsii_flash.h - the card's NOR flash, as tsii_bus.sys 1.0.9 (The 3D Crew) drives it.
 *
 * The flash is mapped in BAR2 at HW_FLASH_REGION_OFFSET (16 MB in), 16 MB long
 * (Board.flashBaseAddress .. flashEndAddress). It is programmed in x8 mode with the AMD/Spansion
 * command set: unlock AA@0xAAA / 55@0x555, sector erase 80/AA/55/30 per 128 KB sector, "write to
 * buffer" 25 / count-1 / data / 29 confirm, completion by DQ6 toggle. The firmware IOCTLs run in a
 * system thread (SpawnFlashJob -> FlashThreadProc) that takes its request back off flashQueue.
 */
#ifndef _TSII_FLASH_H_
#define _TSII_FLASH_H_

#define FLASH_SECTOR_SIZE       0x20000         /* 128 KB */
#define FLASH_SECTOR_MASK       0x00FE0000      /* sector base within the 16 MB part */
#define FLASH_UNLOCK_ADDR1      0xAAA
#define FLASH_UNLOCK_ADDR2      0x555
#define FLASH_WRITE_BUFFER_SIZE 8               /* bytes per "write to buffer" page as used here */
#define FLASH_BOARD_INFO_OFFSET 0x20            /* board info block: 32 bytes at flash offset 0x20 */
#define FLASH_BOARD_INFO_SIZE   0x20

/* PDB: enum FlashOps */
typedef enum FlashOps
{
    READ    = 0,
    WRITE   = 1,
    ERASE   = 2,
    INFO    = 3,
} FlashOps;

/* PDB: enum FlashStatus */
typedef enum FlashStatus
{
    FLASH_SUCCESS               = 0,
    FLASH_INVALID_PARAMETER     = -1,
    FLASH_INVALID_LENGTH        = -2,
    FLASH_OUTSIDE_REGION        = -3,
    FLASH_ALIGNMENT_ERROR       = -4,
    FLASH_ACCESS_VIOLATION      = -5,
    FLASH_WRITE_FAILED          = -6,
    FLASH_NO_MEMORY             = -7,
    FLASH_USER_BUFFER_ERROR     = -8,
    FLASH_THREAD_ERROR          = -9,
    FLASH_INTERNAL_ERROR        = -10,
    FLASH_ERASE_TIMEOUT         = -11,
    FLASH_WRITE_TIMEOUT         = -12,
} FlashStatus;

extern "C" {
NTSTATUS SpawnFlashJob(FlashOps op);
FlashStatus ValidateFlashUsingDQ6ToggleTestx8(UINT32 flashAddr);
VOID FlashThreadProc(PVOID pContext);
}

/* C++ linkage in the original (?FlashRead@@YG?AW4FlashStatus@@IIPAE@Z etc.) */
FlashStatus FlashEraseSectorsByRegionx8(UINT32 offset, UINT32 length);
FlashStatus FlashRead(UINT32 offset, UINT32 length, PUCHAR oBuff);
FlashStatus FlashWritex8(UINT32 offset, UINT32 length, PUCHAR iBuff);
bool FlashReadBoardInfo(PUCHAR pData);
bool ReadBoardInfo(PUCHAR pData);

#endif /* _TSII_FLASH_H_ */
