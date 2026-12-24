/*
 * TWCHostDM6467.c - attach the PPC host to one DM6467 decoder over PCI.
 *
 * Reconstructed from the decoder TWCDM6467Server (CU decoder/TWCHost/TWCHostDM6467.c,
 * compiled as C++ by gcc 4.2.2 -O0; functions 0x10002bb8-0x10003ec0). Names and locals are
 * from the DWARF; addresses on each function.
 *
 * Sequence (TWCHostDM6467Create):
 *  1. open /dev/dm646xpci-<decNum> (ts2_davinci.ko);
 *  2. DM646X_PCI_REMAP_BAR: point BAR4 at the 8 MB-aligned DM6467 window containing
 *     decOffset, mmap the 8 MB of BAR4 (mmap offset 4 pages selects BAR4 in the driver);
 *  3. poll (30 ms) for TWCRingInfo_t.magic == 0xDEADBEEx, then for ipc_le32 != 0
 *     (waitTime ns, -1 = forever);
 *  4. check that ipc lies inside the window and has magic 0xF7DFE66A, and that
 *     [ipcBase, ipcBase + ipcLen) lies inside the window;
 *  5. build a TWCMemAllocStd over that window, start a TWCFifoMaster on it, publish the
 *     master's FIFO table offset in ipc->fifoOffset and set ipc->magic = 0x08201995;
 *  6. create the four FIFOs (ids 0xABCD..0xABD0) and the TWCStdIoMaster that serves the
 *     DM6467's file I/O.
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

/* line 20, size 0x5c */
struct TWCHostDM6467Int_s {
    volatile TWCRingInfo_t *r;
    volatile TWCIPCInfo_t *ipc;
    int dm6467Handle;
    unsigned char *mapped;
    TWCMemAlloc_t *mymalloc;
    TWCFifoMaster_t fmaster;
    TWCStdIoMaster_t iomaster;
};

/* FIFO ids and sizes agreed with the DM6467 side; names INFERRED */
#define TWCDM6467_CTRL_FIFO_ID     0xABCD
#define TWCDM6467_STATUS_FIFO_ID   0xABCE
#define TWCDM6467_TS_FIFO_ID       0xABCF
#define TWCDM6467_DATA_FIFO_ID     0xABD0

/* line 30, 0x10002cbc */
void TWCHostDM6467SetDefaults(TWCHostDM6467Settings_t *settings)
{
    memset(settings, 0, sizeof(TWCHostDM6467Settings_t));
    settings->decOffset = 0x87800000;
    settings->timeOut = 10000000;
}

/* the -O0 original repeats this tail on every error path; INFERRED helper macro */
#define FAIL_UNMAP(p)                                   \
    do {                                                \
        munmap((p)->d->mapped, DM6467_BAR_SIZE);        \
        close((p)->d->dm6467Handle);                    \
        free((p)->d);                                   \
        return -1;                                      \
    } while (0)

/* line 37, 0x10002d18 */
int TWCHostDM6467Create(TWCHostDM6467_t *p, TWCHostDM6467Settings_t *insettings, long long waitTime)
{
    TWCIPCInfo_t *ipc;                                                 /* line 39 */
    char dev_name[128] = "/dev/";                                      /* line 40 */
    unsigned int baseAddr;                                             /* line 41 */
    unsigned int baseOffset;                                           /* line 42 */
    unsigned int bar_number, bar_size;                                 /* line 43 (unused) */
    DM646x_Remap_Bar_Args remap_bar_args;                              /* line 44 */
    struct timespec curTime;                                           /* line 45 */
    unsigned long long endTimeNs;                                      /* line 46 */
    unsigned long long curTimeNs;                                      /* line 47 */
    unsigned int ipcbase;                                              /* line 48 */
    unsigned int ipclen;                                               /* line 49 */
    TWCFifoManager_t *mgr;                                             /* line 50 */

    (void)bar_number;
    (void)bar_size;
    memset(p, 0, sizeof(TWCHostDM6467_t));
    p->d = (TWCHostDM6467Int_t *)malloc(sizeof(TWCHostDM6467Int_t));
    if (p->d == NULL)
        return -1;
    p->config = *insettings;
    snprintf(dev_name, sizeof(dev_name), "/dev/%s-%d", "dm646xpci", insettings->decNum);
    p->d->dm6467Handle = open(dev_name, O_RDWR);
    if (p->d->dm6467Handle == -1)
    {
        perror("Failed opening PCI driver:");
        free(p->d);
        return -1;
    }

    baseAddr = p->config.decOffset;
    baseOffset = baseAddr % DM6467_BAR_SIZE;
    baseAddr = (baseAddr / DM6467_BAR_SIZE) * DM6467_BAR_SIZE;
    remap_bar_args.bar_number = 4;
    remap_bar_args.new_window = baseAddr;
    if (ioctl(p->d->dm6467Handle, DM646X_PCI_REMAP_BAR, &remap_bar_args) != 0)
    {
        perror("Failed finding primary ring:");
        close(p->d->dm6467Handle);
        free(p->d);
        return -1;
    }
    p->d->mapped = (unsigned char *)mmap(NULL, DM6467_BAR_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_LOCKED /* 0x81 */,
                                         p->d->dm6467Handle, 4 * getpagesize());
    if (p->d->mapped == (unsigned char *)-1)
    {
        perror("Failed mapping primary ring:");
        close(p->d->dm6467Handle);
        free(p->d);
        return -1;
    }
    p->d->r = (volatile TWCRingInfo_t *)(p->d->mapped + baseOffset);

    /* wait for the DM6467 side to come up */
    clock_gettime(CLOCK_REALTIME, &curTime);
    curTimeNs = curTime.tv_sec * 1000000000LL + curTime.tv_nsec;
    endTimeNs = curTimeNs + waitTime;
    while ((waitTime == -1 || curTimeNs < endTimeNs) &&
           (__le32_to_cpu(p->d->r->magic_le32) & TWC_RING_MAGIC_MASK) != TWC_RING_MAGIC)
    {
        usleep(30000);
        clock_gettime(CLOCK_REALTIME, &curTime);
        curTimeNs = curTime.tv_sec * 1000000000LL + curTime.tv_nsec;
    }
    if (waitTime != -1 && curTimeNs > endTimeNs)
    {
        fprintf(stderr, "Timed out waiting for DM6467 connection\n");
        FAIL_UNMAP(p);
    }
    while ((waitTime == -1 || curTimeNs < endTimeNs) && p->d->r->ipc_le32 == 0)
    {
        usleep(30000);
        clock_gettime(CLOCK_REALTIME, &curTime);
        curTimeNs = curTime.tv_sec * 1000000000LL + curTime.tv_nsec;
    }
    if (waitTime != -1 && curTimeNs > endTimeNs)
    {
        fprintf(stderr, "Timed out waiting for DM6467 decoder IPC\n");
        FAIL_UNMAP(p);
    }

    ipc = (TWCIPCInfo_t *)__le32_to_cpu(p->d->r->ipc_le32);
    if ((unsigned int)ipc > baseAddr + DM6467_BAR_SIZE || (unsigned int)ipc < baseAddr)
    {
        fprintf(stderr, "IPC pointer 0x%x is out of allowable range\n", (unsigned int)ipc);
        FAIL_UNMAP(p);
    }
    p->d->ipc = (volatile TWCIPCInfo_t *)(p->d->mapped + ((unsigned int)ipc - baseAddr));
    if (__le32_to_cpu(p->d->ipc->magic_le32) != TWC_IPC_MAGIC_DSP)
    {
        fprintf(stderr, "Bad magic number in IPC\n");
        FAIL_UNMAP(p);
    }
    ipcbase = __le32_to_cpu(p->d->ipc->ipcBase_le32);
    ipclen = __le32_to_cpu(p->d->ipc->ipcLen_le32);
    if (ipcbase + ipclen > baseAddr + DM6467_BAR_SIZE || ipcbase < baseAddr)
    {
        fprintf(stderr, "Data corruption in IPC\n");
        FAIL_UNMAP(p);
    }
    p->d->mymalloc = (TWCMemAlloc_t *)TWCMemAllocStdCreate(NULL, (void *)ipcbase,
                                                           p->d->mapped + (ipcbase - baseAddr), ipclen);
    {
        TWCFifoMasterSettings_t settings;                              /* line 184 */

        TWCFifoMasterSetDefaults(&settings);
        settings.malloc = p->d->mymalloc;
        if (TWCFifoMasterCreate(&p->d->fmaster, &settings) != 0)
        {
            fprintf(stderr, "Could not start FIFO master\n");
            TWCMemAllocStdDestroy((TWCMemAllocStd_t *)p->d->mymalloc);
            FAIL_UNMAP(p);
        }
    }
    p->d->ipc->fifoOffset_le32 = __cpu_to_le32(TWCFifoMasterGetOffset(&p->d->fmaster));
    p->d->ipc->magic_le32 = __cpu_to_le32(TWC_IPC_MAGIC_HOST);
    mgr = TWCFifoMasterGetManager(&p->d->fmaster);
    {
        TWCFifoProducerSettings_t settings;                            /* line 205 */

        TWCFifoProducerSetDefaults(&settings);
        settings.id = TWCDM6467_CTRL_FIFO_ID;
        settings.name = "CtrlProducer";
        settings.maxAllocSize = sizeof(TWCDM6467CtrlMsg_t);
        settings.fixedAlloc = 1;
        settings.fifoLen = 2048;
        settings.fifoElements = 16;
        settings.allocTimeOut = p->config.timeOut;
        p->ctrl = (TWCFifo_t *)mgr->ProducerCreate(mgr, &settings);
        if (p->ctrl == NULL)
        {
            fprintf(stderr, "Could not create CTRL fifo\n");
            TWCFifoMasterDestroy(&p->d->fmaster);
            TWCMemAllocStdDestroy((TWCMemAllocStd_t *)p->d->mymalloc);
            FAIL_UNMAP(p);
        }
    }
    {
        TWCFifoConsumerSettings_t settings;                            /* line 229 */

        TWCFifoConsumerSetDefaults(&settings);
        settings.id = TWCDM6467_STATUS_FIFO_ID;
        settings.name = "StatusConsumer";
        settings.maxAllocSize = sizeof(TWCDM6467StatusMsg_t);
        settings.fixedAlloc = 1;
        settings.fifoLen = 2048;
        settings.fifoElements = 16;
        settings.getTimeOut = 0;
        p->status = (TWCFifo_t *)mgr->ConsumerCreate(mgr, &settings);
        if (p->status == NULL)
        {
            fprintf(stderr, "Could not create STATUS fifo\n");
            TWCFifoProducerDestroy((TWCFifoProducer_t *)p->ctrl);
            TWCFifoMasterDestroy(&p->d->fmaster);
            TWCMemAllocStdDestroy((TWCMemAllocStd_t *)p->d->mymalloc);
            FAIL_UNMAP(p);
        }
    }
    {
        TWCFifoProducerSettings_t settings;                            /* line 254 */

        TWCFifoProducerSetDefaults(&settings);
        settings.id = TWCDM6467_TS_FIFO_ID;
        settings.name = "TSProducer";
        settings.maxAllocSize = 3584 * 188;     /* 673792: 3584 TS packets */
        settings.fixedAlloc = 0;
        settings.fifoLen = 4 * 3584 * 188;      /* 2695168 */
        settings.fifoElements = 8;
        settings.allocTimeOut = p->config.timeOut;
        p->ts = (TWCFifo_t *)mgr->ProducerCreate(mgr, &settings);
        if (p->ts == NULL)
        {
            fprintf(stderr, "Could not create TS fifo\n");
            TWCFifoConsumerDestroy((TWCFifoConsumer_t *)p->status);
            TWCFifoProducerDestroy((TWCFifoProducer_t *)p->ctrl);
            TWCFifoMasterDestroy(&p->d->fmaster);
            TWCMemAllocStdDestroy((TWCMemAllocStd_t *)p->d->mymalloc);
            FAIL_UNMAP(p);
        }
    }
    {
        TWCFifoConsumerSettings_t settings;                            /* line 280 */

        TWCFifoConsumerSetDefaults(&settings);
        settings.id = TWCDM6467_DATA_FIFO_ID;
        settings.name = "TWCDataConsumer";
        settings.maxAllocSize = 2632;           /* 14 x 188 */
        settings.fixedAlloc = 0;
        settings.fifoLen = 289520;              /* 110 x 2632 */
        settings.fifoElements = 110;
        settings.getTimeOut = 0;
        p->twcdata = (TWCFifo_t *)mgr->ConsumerCreate(mgr, &settings);
        if (p->twcdata == NULL)
        {
            fprintf(stderr, "Could not create DATA fifo\n");
            TWCFifoProducerDestroy((TWCFifoProducer_t *)p->ts);
            TWCFifoConsumerDestroy((TWCFifoConsumer_t *)p->status);
            TWCFifoProducerDestroy((TWCFifoProducer_t *)p->ctrl);
            TWCFifoMasterDestroy(&p->d->fmaster);
            TWCMemAllocStdDestroy((TWCMemAllocStd_t *)p->d->mymalloc);
            FAIL_UNMAP(p);
        }
    }
    {
        TWCStdIoMasterSettings_t iosettings;                           /* line 307 */

        TWCStdIoMasterSetDefaults(&iosettings);
        iosettings.baseIo = TWCStdIoGetStd();
        iosettings.fifomgr = TWCFifoMasterGetManager(&p->d->fmaster);
        if (TWCStdIoMasterCreate(&p->d->iomaster, &iosettings) != 0)
        {
            fprintf(stderr, "Could not start IO provider\n");
            TWCFifoConsumerDestroy((TWCFifoConsumer_t *)p->twcdata);
            TWCFifoProducerDestroy((TWCFifoProducer_t *)p->ts);
            TWCFifoConsumerDestroy((TWCFifoConsumer_t *)p->status);
            TWCFifoProducerDestroy((TWCFifoProducer_t *)p->ctrl);
            TWCFifoMasterDestroy(&p->d->fmaster);
            TWCMemAllocStdDestroy((TWCMemAllocStd_t *)p->d->mymalloc);
            FAIL_UNMAP(p);
        }
    }
    p->state = 1;
    return 0;
}

/* line 331, 0x10002bb8 */
void TWCHostDM6467Destroy(TWCHostDM6467_t *p)
{
    if (p->state)
    {
        TWCFifoConsumerDestroy((TWCFifoConsumer_t *)p->twcdata);
        TWCFifoProducerDestroy((TWCFifoProducer_t *)p->ts);
        TWCFifoConsumerDestroy((TWCFifoConsumer_t *)p->status);
        TWCFifoProducerDestroy((TWCFifoProducer_t *)p->ctrl);
        TWCStdIoMasterDestroy(&p->d->iomaster);
        TWCFifoMasterDestroy(&p->d->fmaster);
        TWCMemAllocStdDestroy((TWCMemAllocStd_t *)p->d->mymalloc);
        munmap(p->d->mapped, DM6467_BAR_SIZE);
        close(p->d->dm6467Handle);
        free(p->d);
    }
    p->state = 0;
}
