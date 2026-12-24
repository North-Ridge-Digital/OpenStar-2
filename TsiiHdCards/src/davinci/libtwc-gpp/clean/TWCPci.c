/*
 * TWCPci.c (DaVinci ARM build) - map the host's PCI window of this DM6467 and attach to the
 * host's FIFO table.  Hand reconstruction of TWCEncode_gpp 0x14520..0x14900 (identical code in
 * TWCAudEnc_gpp / TWCPreproc_gpp; the encoder DSP images contain the C64x+ build of the same
 * file: TWCPci.c lines 26..156 TWCPciCreate, 159..173 TWCPciDestroy, 175..179 TWCPciSetDefaults).
 * Names/prototypes/struct members: DSP DWARF.  The __LINE__ values passed to TWCMalloc/TWCFree
 * in the ARM code (36, 41, 169, 172) fall inside those DWARF ranges, i.e. one source with
 * #ifdefs.  Statement order follows the ARM code; comments are not original.
 *
 * Protocol (cf. src/ppc/apps/davinci/include/TWCDaVinciStartup.h, the host side):
 *   page 0 of the mapped window : TWCRingInfo_t, magic 0xDEADBEEx once the host has set it up
 *   ring->ipc_le32              : DM6467 address of the TWCIPCInfo_t (magic 0x08201995 = host ready)
 *   ipc->ipcBase/ipcLen         : the shared region the TWC allocators work in
 *   ipc->fifoOffset             : the host's TWCFifoInfo_t table (TWCFifoMaster)
 * DM6467 addresses are turned into window offsets by subtracting 0x84000000 (the code adds
 * 0x7C000000): the window starts at DM6467 DDR2 address 0x84000000, the CMEM pool start of the
 * encoder (runME.sh: cmemk phys_start=0x84000000).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#include "TWCPci.h"

#define TWC_PCI_WINDOW_SIZE     0x00800000      /* one ts2_davinci window (8 MiB) */
#define TWC_DDR_WINDOW_BASE     0x84000000u     /* DM6467 address of window offset 0 (INFERRED name) */
#define TWC_RING_MAGIC          0xDEADBEE0u
#define TWC_RING_MAGIC_MASK     0xFFFFFFF0u
#define TWC_IPC_MAGIC_HOST      0x08201995u

/* DNUM=<n> from the kernel command line (u-boot bootargs of DM6467 #n).  The same parser is
 * inlined in stdmain.c main() and TWCPciCreate (INFERRED: a static inline helper or a macro). */
static inline int TWCGetDNum(void)
{
    char buf[256];
    FILE *fp = fopen("/proc/cmdline", "rb");

    if (fp == NULL) {
        fprintf(stderr, "Could not open proc/cmdline.\n");
        return -1;
    }
    fread(buf, 1, sizeof(buf), fp);
    fclose(fp);
    if (strncmp(buf, "DNUM=", 5) != 0) {
        fprintf(stderr, "Could not parse %s\n", buf);
        return -1;
    }
    return strtol(buf + 5, NULL, 10);
}

/* 0x14520..0x1482c; DSP TWCPci.c:26..156 */
TWCPci_t *TWCPciCreate(TWCPci_t *in, TWCPciSettings_t *settings)
{
    TWCPci_t *p = in;
    TWCPciInfo_t *res;
    TWCRingInfo_t *ring;
    TWCIPCInfo_t *ipc;
    unsigned char *vBase;

    if (p == NULL) {
        p = TWCMalloc(sizeof(*p), 1, 1, "TWCPci.c", 36);
        if (p == NULL)
            return NULL;
    }
    memset(p, 0, sizeof(*p));
    p->freeSelf = (in == NULL);
    res = p->res = TWCMalloc(sizeof(*res), 1, 1, "TWCPci.c", 41);
    if (res == NULL)
        return NULL;
    p->settings = *settings;
    res->fd = open("/dev/twc_pci", O_RDWR);
    if (res->fd < 0) {
        perror("open");
        return NULL;
    }
    if (p->settings.window == -1)
        p->settings.window = TWCGetDNum();       /* default window = this DM6467's number */

    vBase = mmap(NULL, TWC_PCI_WINDOW_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, res->fd,
                 getpagesize() * p->settings.window);
    res->vBase = vBase;
    if (vBase == MAP_FAILED) {
        TWCTracePrintf(0, "Could not map simulated PCI memory.");
        close(res->fd);
        return NULL;
    }
    if (vBase == NULL) {
        TWCTracePrintf(0, "vBase = NULL");
        return NULL;
    }
    ring = (TWCRingInfo_t *)vBase;
    if ((ring->magic_le32 & TWC_RING_MAGIC_MASK) != TWC_RING_MAGIC) {
        TWCTracePrintf(0, "TWCTSTMAGIC FAILED found 0x%08x instead.", ring->magic_le32);
        return NULL;
    }
    ipc = (TWCIPCInfo_t *)(vBase + ring->ipc_le32 - TWC_DDR_WINDOW_BASE);
    if (ipc->magic_le32 != TWC_IPC_MAGIC_HOST) {
        TWCTracePrintf(0, "ERROR ipc->magic_le32 = 0x%08x instead of 0x%08x", ipc->magic_le32,
                       TWC_IPC_MAGIC_HOST);
        return NULL;
    }
    if (TWCMemAllocStdCreate(&res->alloc, (void *)(ipc->ipcBase_le32 - TWC_DDR_WINDOW_BASE),
                             vBase + ipc->ipcBase_le32 - TWC_DDR_WINDOW_BASE, ipc->ipcLen_le32) == NULL) {
        TWCTracePrintf(0, "ERROR TWCMemAllocStdCreate FAILED");
        return NULL;
    }
    p->base = (TWCFifoInfo_t *)(vBase + ipc->ipcBase_le32 + ipc->fifoOffset_le32 - TWC_DDR_WINDOW_BASE);
    p->malloc = &res->alloc.base;
    /* INFERRED intent: the DaVinci side only translates addresses in the host-owned region;
     * allocation is done by the host (TWCFifoMaster), so Alloc/Free are cleared. */
    p->malloc->Free = NULL;
    p->malloc->Alloc = NULL;
    return p;
}

/* 0x14864..0x148f4; DSP TWCPci.c:159..173 */
void TWCPciDestroy(TWCPci_t *p)
{
    TWCPciInfo_t *res = p->res;

    if (res != NULL) {
        TWCMemAllocStdDestroy(&res->alloc);
        if (res->vBase != MAP_FAILED)
            munmap(res->vBase, TWC_PCI_WINDOW_SIZE);
        close(res->fd);
        TWCFree(p->res, "TWCPci.c", 169);
    }
    if (p->freeSelf)
        TWCFree(p, "TWCPci.c", 172);
}

/* 0x148f4..0x14900; DSP TWCPci.c:175..179 (DSP: memset; ARM: one store) */
void TWCPciSetDefaults(TWCPciSettings_t *settings)
{
    settings->window = -1;
}
