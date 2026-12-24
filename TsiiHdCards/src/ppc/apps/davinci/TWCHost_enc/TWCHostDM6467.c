/*
 * TWCHostDM6467.c (encoder revision) - attach the PPC host to one DM6467 of the encoder card.
 *
 * Reconstructed from TWCEncServer (0x10003bbc-0x100047bc) and the encoder TWCDM6467Server
 * (0x100019b4-0x100025b4), which hold the same code (gcc 4.2.2 -O2, C++ compile unit with
 * extern "C" names; no DWARF). Compared with the decoder revision (davinci/TWCHost):
 *  - the settings carry the per-DaVinci strings of TWCEncServer's config file;
 *  - an ioctl failure is reported ("Failed finding primary ring:") and aborts;
 *  - the FIFO set is the encoder's: CtrlProducer 0xABCD, StatusConsumer 0xABCE, TSFifo 0xABCF
 *    (consumer: TS comes *from* the DM6467) and VidLockProducer 0xABD0, a 2-element FIFO
 *    whose first element is kept as a shared word (p->vidLock) for the video-lock flag;
 *  - TWCHostDM6467AllocFifo creates, on request of the DM6467 (status AppAllocFifo), a FIFO
 *    whose producer is the host;
 *  - TWCHostDM6467Destroy waits for the DM6467 to clear ring->ipc before tearing down.
 *
 * Sequence (TWCHostDM6467Create):
 *  1. open /dev/dm646xpci-<decNum> (ts2_davinci.ko);
 *  2. DM646X_PCI_REMAP_BAR: point BAR4 at the 8 MB-aligned DM6467 window containing
 *     decOffset, mmap the 8 MB of BAR4 (mmap offset 4 pages selects BAR4 in the driver);
 *  3. poll (30 ms) for TWCRingInfo_t.magic == 0xDEADBEEx, then for ipc_le32 != 0
 *     (waitTime ns, -1 = forever);
 *  4. check ipc, its magic 0xF7DFE66A and the [ipcBase, ipcBase + ipcLen) window;
 *  5. TWCMemAllocStd over the window, TWCFifoMaster on it, publish the master's FIFO table
 *     offset in ipc->fifoOffset and set ipc->magic = 0x08201995;
 *  6. create the four FIFOs and the TWCStdIoMaster serving the DM6467's file I/O.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <asm/byteorder.h>

#include "TWCFifoMaster.h"
#include "TWCMemAllocator.h"
#include "TWCStdIo.h"
#include "TWCStdIoMaster.h"
#include "TWCDaVinciStartup.h"
#include "pcidrv.h"
#include "TWCHostDM6467.h"

#define DM6467_BAR_SIZE   0x800000      /* INFERRED name: BAR4 window, 8 MB */

/*
 * enc: size 0x68 (TWCHostDM6467Create: malloc(0x68)); fmaster and iomaster grew by 4 each,
 * and a word was added at +8 that no code of either program touches (INFERRED name/type).
 */
struct TWCHostDM6467Int_s {
    volatile TWCRingInfo_t *r;          /* 0x00 */
    volatile TWCIPCInfo_t *ipc;         /* 0x04 */
    int unused08;                       /* 0x08 enc: new, INFERRED */
    int dm6467Handle;                   /* 0x0c */
    unsigned char *mapped;              /* 0x10 */
    TWCMemAlloc_t *mymalloc;            /* 0x14 */
    TWCFifoMaster_t fmaster;            /* 0x18 */
    TWCStdIoMaster_t iomaster;          /* 0x44 */
};

/* FIFO ids agreed with the DM6467 side; names INFERRED */
#define TWCDM6467_CTRL_FIFO_ID     0xABCD
#define TWCDM6467_STATUS_FIFO_ID   0xABCE
#define TWCDM6467_TS_FIFO_ID       0xABCF
#define TWCDM6467_VIDLOCK_FIFO_ID  0xABD0

/* 0x10003bbc (TWCEncServer), 0x100019b4 (enc TWCDM6467Server) */
void TWCHostDM6467Destroy(TWCHostDM6467_t *p)
{
    if (p->state) {
        /* the DM6467 side clears ring->ipc when it has shut down (after StopApp) */
        while (p->d->r->ipc_le32 != 0)
            usleep(10000);
        TWCFifoConsumerDestroy((TWCFifoConsumer_t *)p->ts);
        TWCFifoConsumerDestroy((TWCFifoConsumer_t *)p->status);
        TWCFifoProducerDestroy((TWCFifoProducer_t *)p->ctrl);
        TWCFifoProducerDestroy((TWCFifoProducer_t *)p->dummy);
        TWCStdIoMasterDestroy(&p->d->iomaster);
        TWCFifoMasterDestroy(&p->d->fmaster);
        TWCMemAllocStdDestroy((TWCMemAllocStd_t *)p->d->mymalloc);
        munmap(p->d->mapped, DM6467_BAR_SIZE);
        close(p->d->dm6467Handle);
        free(p->d);
    }
    p->state = 0;
}

/* 0x10003c80 (TWCEncServer), 0x10001a78 (enc TWCDM6467Server) */
void TWCHostDM6467SetDefaults(TWCHostDM6467Settings_t *settings)
{
    memset(settings, 0, sizeof(*settings));
    settings->decNum = -1;
    settings->decOffset = 0x84000000;
    settings->timeOut = 10000000;
}

/*
 * 0x10003cd0 (TWCEncServer), 0x10001ac8 (enc TWCDM6467Server). enc: new.
 * Answer to an AppAllocFifo status message: create the FIFO the DM6467 asks for, with the
 * host as producer. The producer handle is not kept (nothing in either program writes to it;
 * its entry stays in the master's FIFO table).
 */
int TWCHostDM6467AllocFifo(TWCHostDM6467_t *p, TWCDM6467StatusMsg_t *msg)
{
    TWCFifoManager_t *mgr;
    TWCFifoProducerSettings_t settings;

    if (p->state != 1)
        return -1;

    mgr = TWCFifoMasterGetManager(&p->d->fmaster);
    TWCFifoProducerSetDefaults(&settings);
    settings.id = __le32_to_cpu(msg->alloc.id);
    settings.name = "remote";
    settings.allocTimeOut = p->config.timeOut;
    settings.maxAllocSize = __le32_to_cpu(msg->alloc.maxAlloc);
    settings.fixedAlloc = __le32_to_cpu(msg->alloc.fixed);
    settings.fifoLen = __le32_to_cpu(msg->alloc.fifoLen);
    settings.fifoElements = __le32_to_cpu(msg->alloc.elements);
    if (mgr->ProducerCreate(mgr, &settings) == NULL) {
        fprintf(stderr, "Could not allocate FIFO!\n");
        return -1;
    }
    return 0;
}

/* 0x10003e6c (TWCEncServer), 0x10001c64 (enc TWCDM6467Server) */
int TWCHostDM6467Create(TWCHostDM6467_t *p, TWCHostDM6467Settings_t *insettings, long long waitTime)
{
    char dev_name[128] = "/dev/";
    unsigned int baseAddr, baseOffset, ipc, ipcbase, ipclen;
    DM646x_Remap_Bar_Args remap_bar_args;
    struct timespec curTime;
    unsigned long long endTimeNs, curTimeNs;
    TWCFifoManager_t *mgr;
    TWCFifoMasterSettings_t msettings;
    TWCFifoProducerSettings_t psettings;
    TWCFifoConsumerSettings_t csettings;
    TWCStdIoMasterSettings_t iosettings;
    TWCFifoElement_t e;

    memset(p, 0, sizeof(*p));
    p->d = (TWCHostDM6467Int_t *)malloc(sizeof(TWCHostDM6467Int_t));
    if (p->d == NULL)
        return -1;
    memcpy(&p->config, insettings, sizeof(p->config));

    snprintf(dev_name, 128, "/dev/%s-%d", "dm646xpci", insettings->decNum);
    p->d->dm6467Handle = open(dev_name, O_RDWR);
    if (p->d->dm6467Handle == -1) {
        perror("Failed opening PCI driver:");
        free(p->d);
        return -1;
    }

    baseAddr = p->config.decOffset & ~(DM6467_BAR_SIZE - 1);
    baseOffset = p->config.decOffset & (DM6467_BAR_SIZE - 1);
    remap_bar_args.bar_number = 4;
    remap_bar_args.new_window = baseAddr;
    if (ioctl(p->d->dm6467Handle, DM646X_PCI_REMAP_BAR, &remap_bar_args) != 0) {
        perror("Failed finding primary ring:");
        goto fail_close;
    }
    p->d->mapped = (unsigned char *)mmap(NULL, DM6467_BAR_SIZE, PROT_READ | PROT_WRITE,
                                         MAP_SHARED | MAP_LOCKED, p->d->dm6467Handle,
                                         4 * getpagesize());
    if (p->d->mapped == MAP_FAILED) {
        perror("Failed mapping primary ring:");
        goto fail_close;
    }
    p->d->r = (volatile TWCRingInfo_t *)(p->d->mapped + baseOffset);

    clock_gettime(CLOCK_REALTIME, &curTime);
    curTimeNs = curTime.tv_sec * 1000000000LL + curTime.tv_nsec;
    endTimeNs = curTimeNs + waitTime;
    while ((waitTime == -1 || endTimeNs > curTimeNs) &&
           (__le32_to_cpu(p->d->r->magic_le32) & TWC_RING_MAGIC_MASK) != TWC_RING_MAGIC) {
        usleep(30000);
        clock_gettime(CLOCK_REALTIME, &curTime);
        curTimeNs = curTime.tv_sec * 1000000000LL + curTime.tv_nsec;
    }
    if (waitTime != -1 && curTimeNs > endTimeNs) {
        fprintf(stderr, "Timed out waiting for DM6467 connection\n");
        goto fail_unmap;
    }

    while ((waitTime == -1 || endTimeNs > curTimeNs) && p->d->r->ipc_le32 == 0) {
        usleep(30000);
        clock_gettime(CLOCK_REALTIME, &curTime);
        curTimeNs = curTime.tv_sec * 1000000000LL + curTime.tv_nsec;
    }
    if (waitTime != -1 && curTimeNs > endTimeNs) {
        fprintf(stderr, "Timed out waiting for DM6467 decoder IPC\n");
        goto fail_unmap;
    }

    ipc = __le32_to_cpu(p->d->r->ipc_le32);
    if (ipc > baseAddr + DM6467_BAR_SIZE || ipc < baseAddr) {
        fprintf(stderr, "IPC pointer 0x%x is out of allowable range\n", ipc);
        goto fail_unmap;
    }
    p->d->ipc = (volatile TWCIPCInfo_t *)(p->d->mapped + ipc - baseAddr);
    if (__le32_to_cpu(p->d->ipc->magic_le32) != TWC_IPC_MAGIC_DSP) {
        fprintf(stderr, "Bad magic number in IPC\n");
        goto fail_unmap;
    }
    ipcbase = __le32_to_cpu(p->d->ipc->ipcBase_le32);
    ipclen = __le32_to_cpu(p->d->ipc->ipcLen_le32);
    if (ipcbase + ipclen > baseAddr + DM6467_BAR_SIZE || ipcbase < baseAddr) {
        fprintf(stderr, "Data corruption in IPC\n");
        goto fail_unmap;
    }
    p->d->mymalloc = (TWCMemAlloc_t *)TWCMemAllocStdCreate(NULL, (void *)ipcbase,
                                                           p->d->mapped + ipcbase - baseAddr, ipclen);

    TWCFifoMasterSetDefaults(&msettings);
    msettings.malloc = p->d->mymalloc;
    if (TWCFifoMasterCreate(&p->d->fmaster, &msettings) != 0) {
        fprintf(stderr, "Could not start FIFO master\n");
        goto fail_alloc;
    }
    p->d->ipc->fifoOffset_le32 = __cpu_to_le32(TWCFifoMasterGetOffset(&p->d->fmaster));
    p->d->ipc->magic_le32 = __cpu_to_le32(TWC_IPC_MAGIC_HOST);

    mgr = TWCFifoMasterGetManager(&p->d->fmaster);

    TWCFifoProducerSetDefaults(&psettings);
    psettings.id = TWCDM6467_CTRL_FIFO_ID;
    psettings.name = "CtrlProducer";
    psettings.allocTimeOut = p->config.timeOut;
    psettings.maxAllocSize = sizeof(TWCDM6467CtrlMsg_t);
    psettings.fixedAlloc = 1;
    psettings.fifoLen = 2048;
    psettings.fifoElements = 16;
    p->ctrl = (TWCFifo_t *)mgr->ProducerCreate(mgr, &psettings);
    if (p->ctrl == NULL) {
        fprintf(stderr, "Could not create CTRL fifo\n");
        goto fail_master;
    }

    TWCFifoConsumerSetDefaults(&csettings);
    csettings.id = TWCDM6467_STATUS_FIFO_ID;
    csettings.name = "StatusConsumer";
    csettings.getTimeOut = 10000000;
    csettings.maxAllocSize = sizeof(TWCDM6467StatusMsg_t);
    csettings.fixedAlloc = 1;
    csettings.fifoLen = 2048;
    csettings.fifoElements = 16;
    p->status = (TWCFifo_t *)mgr->ConsumerCreate(mgr, &csettings);
    if (p->status == NULL) {
        fprintf(stderr, "Could not create STATUS fifo\n");
        TWCFifoProducerDestroy((TWCFifoProducer_t *)p->ctrl);
        goto fail_master;
    }

    /* TS bundles: 128-byte header + 504 packets of 192 bytes (ATS + 188), 8 elements */
    TWCFifoConsumerSetDefaults(&csettings);
    csettings.id = TWCDM6467_TS_FIFO_ID;
    csettings.name = "TSFifo";
    csettings.getTimeOut = 10000000;
    csettings.maxAllocSize = 96896;
    csettings.fixedAlloc = 1;
    csettings.fifoLen = 8 * 96896;
    csettings.fifoElements = 8;
    p->ts = (TWCFifo_t *)mgr->ConsumerCreate(mgr, &csettings);
    if (p->ts == NULL) {
        fprintf(stderr, "Could not create TS fifo\n");
        TWCFifoProducerDestroy((TWCFifoProducer_t *)p->ctrl);
        TWCFifoConsumerDestroy((TWCFifoConsumer_t *)p->status);
        goto fail_master;
    }

    TWCFifoProducerSetDefaults(&psettings);
    psettings.id = TWCDM6467_VIDLOCK_FIFO_ID;
    psettings.name = "VidLockProducer";
    psettings.allocTimeOut = p->config.timeOut;
    psettings.maxAllocSize = 128;
    psettings.fixedAlloc = 1;
    psettings.fifoLen = 256;
    psettings.fifoElements = 2;
    p->dummy = (TWCFifo_t *)mgr->ProducerCreate(mgr, &psettings);
    if (p->dummy == NULL) {
        fprintf(stderr, "Could not create DUMMY fifo\n");
        goto fail_master;               /* the other FIFOs are left as they are */
    }
    /* one element, put once and then used as a shared word: the DM6467 reads the flag the
     * host keeps writing into it (TWCEncServer main: FPGA video lock) */
    if (p->dummy->Alloc(p->dummy, &e, 4) == 0) {
        *(unsigned int *)e.user = 0;
        p->vidLock = (volatile unsigned int *)e.user;
        p->dummy->Put(p->dummy, &e, 4);
    }

    TWCStdIoMasterSetDefaults(&iosettings);
    iosettings.baseIo = TWCStdIoGetStd();
    iosettings.fifomgr = TWCFifoMasterGetManager(&p->d->fmaster);
    if (TWCStdIoMasterCreate(&p->d->iomaster, &iosettings) == 0) {
        p->state = 1;
        return 0;
    }
    fprintf(stderr, "Could not start IO provider\n");
    TWCFifoConsumerDestroy((TWCFifoConsumer_t *)p->status);
    TWCFifoProducerDestroy((TWCFifoProducer_t *)p->ctrl);

fail_master:
    TWCFifoMasterDestroy(&p->d->fmaster);
fail_alloc:
    TWCMemAllocStdDestroy((TWCMemAllocStd_t *)p->d->mymalloc);
fail_unmap:
    munmap(p->d->mapped, DM6467_BAR_SIZE);
fail_close:
    close(p->d->dm6467Handle);
    free(p->d);
    return -1;
}
