/*
 * tsii_configuration.h - persistent configuration (key/value pairs kept by the card's PPC),
 * board information and health-request jobs (tsii_encoder.sys 1.0.9).
 *
 * Authors: The 3D Crew. Reconstruction; enum ConfigOps from the PDB.
 */
#ifndef _TSII_CONFIGURATION_H_
#define _TSII_CONFIGURATION_H_

typedef enum ConfigOps
{
    CFGADD     = 0,     /* IOCTL_TSII_CFG_ADD */
    CFGREMOVE  = 1,     /* IOCTL_TSII_CFG_REMOVE */
    CFGUPDATE  = 2,     /* IOCTL_TSII_CFG_UPDATE */
    CFGINIT    = 3,     /* IOCTL_TSII_CFG_INIT */
    CFGINFO    = 4,     /* IOCTL_TSII_GET_BOARD_INFO */
    CFGDONE    = 5,     /* IOCTL_TSII_CFG_DONE */
    HEALTHINFO = 6,     /* IOCTL_TSII_GET_HEALTH */
} ConfigOps;

/* Board information block: 32 bytes at byte offset 0x20 of the flash window (ReadBoardInfo) */
#define BOARD_INFO_FLASH_OFFSET     0x20
#define BOARD_INFO_LENGTH           0x20

extern "C" {

NTSTATUS SpawnConfigJob(ConfigOps op);
VOID     AddConfiguration(PKeyValueParams kv);
VOID     RemoveConfiguration(PKeyValueParams kv);
VOID     UpdateConfiguration(PKeyValueParams kv);
VOID     InitConfiguration(PKeyValueParams kv);
VOID     CompleteConfiguration(VOID);
KSTART_ROUTINE ConfigThreadProc;
VOID     SignalHealthEvent(VOID);

}

#endif /* _TSII_CONFIGURATION_H_ */
