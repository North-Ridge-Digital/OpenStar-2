/*
 * TWCPci.h - types of TWCPci.c.  TWCPci_s / TWCPciSettings_s from the DSP DWARF (TWCEncode
 * image); TWCPciInfo_s is opaque in the DSP DWARF - the ARM layout below is INFERRED from the
 * ARM code (TWCMalloc(52): fd, vBase, TWCMemAllocStd_t).  TWCRingInfo_t / TWCIPCInfo_t: same
 * DWARF, identical to src/ppc/apps/davinci/include/TWCDaVinciStartup.h (host side).
 */
#ifndef TWCPCI_H
#define TWCPCI_H

#include "TWCMemAllocator.h"   /* TWCMemAlloc_t, TWCMemAllocStd_t (src/ppc/apps/davinci/common) */
#include "TWCFifo.h"           /* TWCFifoInfo_t */
#include "TWCDaVinciStartup.h" /* TWCRingInfo_t, TWCIPCInfo_t (src/ppc/apps/davinci/include) */
#include "TWCMemory.h"
#include "TWCTrace.h"

struct TWCPciSettings_s {      /* size 0x4 */
    int window;                /* 0x00: ts2_davinci window index, -1 = DNUM */
};
typedef struct TWCPciSettings_s TWCPciSettings_t;

struct TWCPciInfo_s {          /* size 0x34, ARM only (INFERRED) */
    int fd;                    /* 0x00 /dev/twc_pci */
    unsigned char *vBase;      /* 0x04 mapped window */
    TWCMemAllocStd_t alloc;    /* 0x08 (0x2c bytes) */
};
typedef struct TWCPciInfo_s TWCPciInfo_t;

struct TWCPci_s {              /* size 0x14 */
    int freeSelf;              /* 0x00 */
    TWCPciInfo_t *res;         /* 0x04 */
    TWCPciSettings_t settings; /* 0x08 */
    TWCMemAlloc_t *malloc;     /* 0x0c */
    TWCFifoInfo_t *base;       /* 0x10 */
};
typedef struct TWCPci_s TWCPci_t;

TWCPci_t *TWCPciCreate(TWCPci_t *in, TWCPciSettings_t *settings);
void TWCPciDestroy(TWCPci_t *p);
void TWCPciSetDefaults(TWCPciSettings_t *settings);

#endif
