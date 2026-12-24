/*
 * tsii_flash.h - firmware flash access of the encoder card through BAR2 (tsii_encoder.sys 1.0.9).
 *
 * Authors: The 3D Crew. Reconstruction; enums FlashOps/FlashStatus from the PDB.
 *
 * The encoder card's flash is a 16-bit (x16) CFI/AMD-command-set part (write-buffer programming,
 * 64 Kword = 128 KB sectors), mapped at BAR2 + HW_FLASH_REGION_OFFSET (16 MB window). The card
 * is big-endian: command words are written byte-swapped (0xAA -> 0xAA00 on the host bus).
 */
#ifndef _TSII_FLASH_H_
#define _TSII_FLASH_H_

typedef enum FlashOps
{
    READ  = 0,
    WRITE = 1,
    ERASE = 2,
} FlashOps;

typedef enum FlashStatus
{
    FLASH_SUCCESS           = 0,
    FLASH_INVALID_PARAMETER = -1,
    FLASH_INVALID_LENGTH    = -2,
    FLASH_OUTSIDE_REGION    = -3,
    FLASH_ALIGNMENT_ERROR   = -4,
    FLASH_ACCESS_VIOLATION  = -5,
    FLASH_WRITE_FAILED      = -6,
    FLASH_NO_MEMORY         = -7,
    FLASH_USER_BUFFER_ERROR = -8,
    FLASH_THREAD_ERROR      = -9,
    FLASH_INTERNAL_ERROR    = -10,
    FLASH_ERASE_TIMEOUT     = -11,
    FLASH_WRITE_TIMEOUT     = -12,
} FlashStatus;

/* x16 flash geometry/commands (word addresses). INFERRED names, values from the binary. */
#define FLASH_X16_UNLOCK_ADDR1      0x555       /* 0xAAA bytes */
#define FLASH_X16_UNLOCK_ADDR2      0x2AA       /* 0x554 bytes */
#define FLASH_X16_SECTOR_MASK       0x7F0000    /* word address -> 64 Kword sector */
#define FLASH_X16_SECTOR_WORDS      0x10000
#define FLASH_X16_PAGE_WORDS        16          /* write-buffer size */
#define FLASH_CMD_UNLOCK1           0xAA
#define FLASH_CMD_UNLOCK2           0x55
#define FLASH_CMD_ERASE_SETUP       0x80
#define FLASH_CMD_SECTOR_ERASE      0x30
#define FLASH_CMD_WRITE_TO_BUFFER   0x25
#define FLASH_CMD_PROGRAM_BUFFER    0x29
#define FLASH_DQ6_TOGGLE            0x40
#define FLASH_SECTOR_ERASE_MS       3500        /* per sector */
#define FLASH_WB_TIMEOUT_US         500

extern "C" {

NTSTATUS    SpawnFlashJob(FlashOps op);
FlashStatus ValidateFlashUsingDQ6ToggleTest(ULONG flashAddr);
KSTART_ROUTINE FlashThreadProc;

}

#endif /* _TSII_FLASH_H_ */
