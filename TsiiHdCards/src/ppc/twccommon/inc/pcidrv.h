/*
 * pcidrv.h - DM6467 (DaVinci HD) register blocks and the ioctl interface of the PPC-side
 * DM646x PCI driver ts2_davinci.ko (ppc/modules/davinci/pcidrv.c), as seen from twccommon.
 *
 * Every type below is from the DWARF of ts2_davinci.ko (decl file
 * ppc/twccommon/inc/pcidrv.h; the line of each declaration is given). The ioctl numbers
 * are the case values of dm646x_pci_ioctl (.text+0x330); their macro names are INFERRED
 * (TI DM646x PCI boot sample naming) except DM646X_PCI_RUN_TCM_IMG, which saBootApp
 * prints. The user-space copy of the same interface is src/ppc/apps/davinci/include/pcidrv.h.
 *
 * All DM6467 registers are little-endian; the 440SPe is big-endian, so every value the
 * driver computes goes through __fswab32 (cpu_to_le32/le32_to_cpu) and every constant
 * is written pre-swapped (0x01000000 == LE bit 0).
 */
#ifndef _PCIDRV_H_
#define _PCIDRV_H_

#ifdef __KERNEL__
#include <linux/ioctl.h>
#else
#include <sys/ioctl.h>
#endif

typedef long Int32;                                                     /* line 41 */
typedef unsigned char Uint8;                                            /* line 43 */
typedef unsigned short Uint16;                                          /* line 44 */
typedef unsigned long Uint32;                                           /* line 45 */

/* PCI IDs of the DM6467 in PCI boot mode (dm646x_pci_find_devices, init+0x104) */
#define DM646X_PCI_VENDOR_ID    0x104C          /* Texas Instruments */
#define DM646X_PCI_DEVICE_ID    0xB002          /* INFERRED name */

/* DM6467 addresses as offsets into the chip MMR BAR (BAR2 maps 0x01C00000) */
#define DM646X_EDMA_CC_OFFSET   0x00000         /* EDMA3 channel controller 0x01C00000 */
#define DM646X_PCI_REGS_OFFSET  0x1A000         /* PCI controller           0x01C1A000 */
#define DM646X_SYS_REGS_OFFSET  0x40000         /* system module            0x01C40000 */

/* System module (DM6467 0x01C40000), size 0x84 */
struct DM6467PCI_devRegs_tag {                                          /* line 333 */
    volatile Uint32 PINMUX0;
    volatile Uint32 PINMUX1;
    volatile Uint32 DSPBOOTADDR;
    volatile Uint32 SUSPSRC;
    volatile Uint32 BOOTSTAT;
    volatile Uint32 BOOTCFG;
    volatile Uint32 SMTREFLEX;
    volatile Uint32 PRI_ALLOC;
    volatile Uint32 RSVD1[2];
    volatile Uint32 ARMBOOT;
    volatile Uint32 JTAG_ID;
    volatile Uint32 HDVICPBOOT;
    volatile Uint32 HPICTL;
    volatile Uint32 USBCTL;
    volatile Uint32 VIDCLKCTL;
    volatile Uint32 MSTPRI0;
    volatile Uint32 MSTPRI1;
    volatile Uint32 MSTPRI2;
    volatile Uint32 VDD3P3VPWDN;
    volatile Uint32 RSVD2;
    volatile Uint32 TSIFCTL;
    volatile Uint32 PWMCTL;
    volatile Uint8 ETCCFG;
    volatile Uint32 CLKCTL;
    volatile Uint32 DSPINT;
    volatile Uint32 DSPINTSET;
    volatile Uint32 DSPINTCLR;
    volatile Uint32 VSCLKDIS;
    volatile Uint32 ARMINT;
    volatile Uint32 ARMINTSET;
    volatile Uint32 ARMINTCLR;
    volatile Uint32 ARMWAIT;
};
typedef struct DM6467PCI_devRegs_tag DM6467PCI_devRegs;                 /* line 366 */

/* EDMA3 PaRAM entry, size 0x20 */
struct DM6467PCI_paramEntry_tags {                                      /* line 498 */
    volatile Uint32 OPTION;
    volatile Uint32 SRC;
    volatile Uint32 A_B_CNT;
    volatile Uint32 DST;
    volatile Uint32 SRC_DST_BIDX;
    volatile Uint32 LINK_BCNTRLD;
    volatile Uint32 SRC_DST_CIDX;
    volatile Uint32 CCNT;
};
typedef struct DM6467PCI_paramEntry_tags DM6467PCI_paramEntry;          /* line 507 */

/* EDMA3 channel controller (DM6467 0x01C00000), size 0x8000 */
struct DM6467PCI_edmaRegs_tag {                                         /* line 515 */
    volatile Uint32 REV;
    volatile Uint32 CCCFG;
    volatile Uint8 RSVD0[248];
    volatile Uint32 DCHMAP[64];
    volatile Uint32 QCHMAP[8];
    volatile Uint8 RSVD1[32];
    volatile Uint32 DMAQNUM[8];
    volatile Uint32 QDMAQNUM;
    volatile Uint8 RSVD2[28];
    volatile Uint32 QUETCMAP;
    volatile Uint32 QUEPRI;
    volatile Uint8 RSVD3[120];
    volatile Uint32 EMR;
    volatile Uint32 EMRH;
    volatile Uint32 EMCR;
    volatile Uint32 EMCRH;
    volatile Uint32 QEMR;
    volatile Uint32 QEMCR;
    volatile Uint32 CCERR;
    volatile Uint32 CCERRCLR;
    volatile Uint32 EEVAL;
    volatile Uint8 RSVD4[28];
    volatile Uint8 RSVD5[64];
    volatile Uint32 QRAE[8];
    volatile Uint8 RSVD6[96];
    volatile Uint8 RSVD7[512];
    volatile Uint32 QSTAT[8];
    volatile Uint32 QWMTHRA;
    volatile Uint32 QWMTHRB;
    volatile Uint8 RSVD8[24];
    volatile Uint32 CCSTAT;
    volatile Uint8 RSVD9[188];
    volatile Uint32 AETCTL;
    volatile Uint32 AETSTAT;
    volatile Uint32 AETCMD;
    volatile Uint8 RSVD10[244];
    volatile Uint32 MPFAR;
    volatile Uint32 MPFSR;
    volatile Uint32 MPFCR;
    volatile Uint32 MPPAG;
    volatile Uint32 MPPA[8];
    volatile Uint8 RSVD11[2000];
    volatile Uint32 ER;
    volatile Uint32 ERH;
    volatile Uint32 ECR;
    volatile Uint32 ECRH;
    volatile Uint32 ESR;
    volatile Uint32 ESRH;
    volatile Uint32 CER;
    volatile Uint32 CERH;
    volatile Uint32 EER;
    volatile Uint32 EERH;
    volatile Uint32 EECR;
    volatile Uint32 EECRH;
    volatile Uint32 EESR;
    volatile Uint32 EESRH;
    volatile Uint32 SER;
    volatile Uint32 SERH;
    volatile Uint32 SECR;
    volatile Uint32 SECRH;
    volatile Uint8 RSVD12[8];
    volatile Uint32 IER;
    volatile Uint32 IERH;
    volatile Uint32 IECR;
    volatile Uint32 IECRH;
    volatile Uint32 IESR;
    volatile Uint32 IESRH;
    volatile Uint32 IPR;
    volatile Uint32 IPRH;
    volatile Uint32 ICR;
    volatile Uint32 ICRH;
    volatile Uint32 IEVAL;
    volatile Uint8 RSVD13[4];
    volatile Uint32 QER;
    volatile Uint32 QEER;
    volatile Uint32 QEECR;
    volatile Uint32 QEESR;
    volatile Uint32 QSER;
    volatile Uint32 QSECR;
    volatile Uint8 RSVD14[3944];
    volatile Uint8 RSVD15[4096];
    volatile Uint8 RSVD16[4096];
    DM6467PCI_paramEntry PARAMENTRY[512];
};
typedef struct DM6467PCI_edmaRegs_tag DM6467PCI_edmaRegs;               /* line 599 */

/* PCI controller (DM6467 0x01C1A000), size 0x3fc */
struct DM6467PCI_pciRegs_tag {                                          /* line 608 */
    volatile Uint32 PCIREVID;
    volatile Uint8 RSVD0[12];
    volatile Uint32 PCISTATSET;
    volatile Uint32 PCISTATCLR;
    volatile Uint8 RSVD1[8];
    volatile Uint32 PCIHINTSET;
    volatile Uint32 PCIHINTCLR;
    volatile Uint8 RSVD2[8];
    volatile Uint32 PCIBINTSET;
    volatile Uint32 PCIBINTCLR;
    volatile Uint32 PCIBCLKMGT;
    volatile Uint8 RSVD3[196];
    volatile Uint32 PCIVENDEVMIR;
    volatile Uint32 PCICSRMIR;
    volatile Uint32 PCICLREVMIR;
    volatile Uint32 PCICLINEMIR;
    volatile Uint32 PCIBAR0MSK;
    volatile Uint32 PCIBAR1MSK;
    volatile Uint32 PCIBAR2MSK;
    volatile Uint32 PCIBAR3MSK;
    volatile Uint32 PCIBAR4MSK;
    volatile Uint32 PCIBAR5MSK;
    volatile Uint8 RSVD4[4];
    volatile Uint32 PCISUBIDMIR;
    volatile Uint8 RSVD5[4];
    volatile Uint32 PCICPBPTRMIR;
    volatile Uint8 RSVD6[4];
    volatile Uint32 PCILGINTMIR;
    volatile Uint8 RSVD7[64];
    volatile Uint32 PCISLVCNTL;
    volatile Uint8 RSVD8[60];
    volatile Uint32 PCIBAR0TRL;
    volatile Uint32 PCIBAR1TRL;
    volatile Uint32 PCIBAR2TRL;
    volatile Uint32 PCIBAR3TRL;
    volatile Uint32 PCIBAR4TRL;
    volatile Uint32 PCIBAR5TRL;
    volatile Uint8 RSVD9[8];
    volatile Uint32 PCIBARMIR[6];
    volatile Uint8 RSVD10[264];
    volatile Uint32 PCIMCFGDAT;
    volatile Uint32 PCIMCFGADR;
    volatile Uint32 PCIMCFGCMD;
    volatile Uint8 RSVD11[4];
    volatile Uint32 PCIMSTCFG;
    volatile Uint32 PCIADDSUB[32];
    volatile Uint32 PCIVENDEVPRG;
    volatile Uint32 PCICMDSTATPRG;
    volatile Uint32 PCICLREVPRG;
    volatile Uint32 PCISUBIDPRG;
    volatile Uint32 PCIMAXLGPRG;
    volatile Uint32 PCILRSTREG;
    volatile Uint32 PCICFGDONE;
    volatile Uint32 PCIBAR0MPRG;
    volatile Uint32 PCIBAR1MPRG;
    volatile Uint32 PCIBAR2MPRG;
    volatile Uint32 PCIBAR3MPRG;
    volatile Uint32 PCIBAR4MPRG;
    volatile Uint32 PCIBAR5MPRG;
    volatile Uint32 PCIBAR0PRG;
    volatile Uint32 PCIBAR1PRG;
    volatile Uint32 PCIBAR2PRG;
    volatile Uint32 PCIBAR3PRG;
    volatile Uint32 PCIBAR4PRG;
    volatile Uint32 PCIBAR5PRG;
    volatile Uint32 PCIBAR0TRLPRG;
    volatile Uint32 PCIBAR1TRLPRG;
    volatile Uint32 PCIBAR2TRLPRG;
    volatile Uint32 PCIBAR3TRLPRG;
    volatile Uint32 PCIBAR4TRLPRG;
    volatile Uint32 PCIBAR5TRLPRG;
    volatile Uint32 PCIBASENPRG;
};
typedef struct DM6467PCI_pciRegs_tag DM6467PCI_pciRegs;                 /* line 681 */

/* ---- ioctl arguments ---- */

struct CMD_Args_tag {                                                   /* line 707 */
    void *buf_ptr;
    Uint32 length;
};
typedef struct CMD_Args_tag CMD_Args;                                   /* line 710 */

struct DM646X_REMAP_BAR_ARGS_TAG {                                      /* line 713 */
    Uint32 bar_number;
    Uint32 new_window;          /* DM6467 address the BAR window is moved to */
};
typedef struct DM646X_REMAP_BAR_ARGS_TAG DM646x_Remap_Bar_Args;         /* line 716 */

struct DM646X_EDMA_XFER_ARGS_TAG {                                      /* line 719 */
    CMD_Args cmd_args;          /* user buffer and byte count */
    Uint32 ddr2_addr;           /* DM6467 address */
    Uint32 write_dma;           /* != 0: user buffer -> DM6467, 0: DM6467 -> user buffer */
};
typedef struct DM646X_EDMA_XFER_ARGS_TAG DM646x_EDMA_Xfer_Args;         /* line 723 */

/* ---- ioctls (numbers from dm646x_pci_ioctl, .text+0x330; names INFERRED) ---- */
#define DM646X_PCI_IOC_MAGIC     'P'
#define DM646X_PCI_RUN_TCM_IMG   _IO(DM646X_PCI_IOC_MAGIC, 1)                           /* 0x20005001 */
#define DM646X_PCI_GEN_INTR      _IO(DM646X_PCI_IOC_MAGIC, 2)                           /* 0x20005002 */
#define DM646X_PCI_EDMA_XFER     _IOW(DM646X_PCI_IOC_MAGIC, 3, DM646x_EDMA_Xfer_Args *) /* 0x80045003 */
#define DM646X_PCI_REMAP_BAR     _IOW(DM646X_PCI_IOC_MAGIC, 4, DM646x_Remap_Bar_Args *) /* 0x80045004 */
#define DM646X_PCI_SET_BOOT_ADDR _IOW(DM646X_PCI_IOC_MAGIC, 5, Uint32)                  /* 0x80045005 */
#define DM646X_PCI_GET_DDR2B     _IOR(DM646X_PCI_IOC_MAGIC, 6, Uint32[6])               /* 0x40185006 */

#endif /* _PCIDRV_H_ */
