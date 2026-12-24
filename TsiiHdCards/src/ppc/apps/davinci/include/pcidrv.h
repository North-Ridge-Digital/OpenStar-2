/*
 * pcidrv.h - user-space view of ts2_davinci.ko ("DM646x PCI Boot", TI's DM646x PCI boot
 * sample driver adapted by TWC; devices /dev/dm646xpci-N, one per DM6467).
 *
 * Types: DWARF of the decoder TWCDM6467Server (decoder/pci_driver/pcidrv.h) and of
 * ts2_davinci.ko (ppc/twccommon/inc/pcidrv.h, which has the same structs two lines later).
 * Ioctl numbers: the cases of dm646x_pci_ioctl (ts2_davinci.ko .text+0x330); the macro names
 * are INFERRED (TI sample naming) except DM646X_PCI_RUN_TCM_IMG, which saBootApp prints.
 *
 * mmap offsets: the driver's mmap selects a region by page offset = BAR number (enum E_PCI_BAR
 * of the ko's DWARF, defined in saBootApp.c: 0 TCM, 1 EMIF regs, 2 chip MMRs, 3 L2, 4 DDR2-A,
 * 5 DDR2-B). TWCHostDM6467Create maps BAR4 (offset 4 * getpagesize()); TWCSerialServer and
 * saBootApp also use BAR5. BAR4/BAR5 are 8 MB DDR2 windows that DM646X_PCI_REMAP_BAR moves.
 */
#ifndef PCIDRV_H
#define PCIDRV_H

#include <sys/ioctl.h>

typedef long Int32;                     /* line 41 */
typedef unsigned char Uint8;            /* line 43 */
typedef unsigned short Uint16;          /* line 44 */
typedef unsigned long Uint32;           /* line 45 */

/* line 707 (ko), size 0x8 */
typedef struct CMD_Args_tag {
    void *buf_ptr;
    Uint32 length;
} CMD_Args;

/* line 711 (decoder TWCDM6467Server) / 713 (ko), size 0x8 */
struct DM646X_REMAP_BAR_ARGS_TAG {
    Uint32 bar_number;
    Uint32 new_window;                  /* DM6467 address the BAR window is moved to */
};
typedef struct DM646X_REMAP_BAR_ARGS_TAG DM646x_Remap_Bar_Args;

/* line 719 (ko), size 0x10 */
typedef struct DM646X_EDMA_XFER_ARGS_TAG {
    CMD_Args cmd_args;
    Uint32 ddr2_addr;
    Uint32 write_dma;
} DM646x_EDMA_Xfer_Args;

#define DM646X_PCI_IOC_MAGIC 'P'        /* INFERRED name */

/* 0x20005001: start the UBL loaded into TCM: writes the entry 0x20 to TCM+0x7E80, sets
 * BOOTSTAT.BC (0x01C40010 bit 0) and polls until the UBL clears it */
#define DM646X_PCI_RUN_TCM_IMG   _IO(DM646X_PCI_IOC_MAGIC, 1)
/* 0x20005002: raise the host->DM646x interrupt (INFERRED name) */
#define DM646X_PCI_GEN_INTR      _IO(DM646X_PCI_IOC_MAGIC, 2)
/* 0x80045003: EDMA copy between a user buffer and DDR2 (INFERRED name) */
#define DM646X_PCI_EDMA_XFER     _IOW(DM646X_PCI_IOC_MAGIC, 3, DM646x_EDMA_Xfer_Args *)
/* 0x80045004: move a BAR window (INFERRED name; args DM646x_Remap_Bar_Args) */
#define DM646X_PCI_REMAP_BAR     _IOW(DM646X_PCI_IOC_MAGIC, 4, DM646x_Remap_Bar_Args *)
/* 0x80045005: stores the address (arg by value) in the last TCM word (TCM+0x7FFC) and sets
 * BOOTSTAT.BC; no ARM boot register is written. INFERRED: a mailbox the running UBL jumps
 * through (saBootApp passes u-boot's 0x81080000). Name INFERRED. */
#define DM646X_PCI_SET_BOOT_ADDR _IOW(DM646X_PCI_IOC_MAGIC, 5, Uint32)
/* 0x40185006: read the six per-device DDR2-B base addresses (INFERRED name) */
#define DM646X_PCI_GET_DDR2B     _IOR(DM646X_PCI_IOC_MAGIC, 6, Uint32[6])

#endif
