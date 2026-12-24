/*
 * TWCFifoMaster.c - host ("master") side of the FIFO rendezvous with a DM6467.
 *
 * Reconstructed from the decoder TWCDM6467Server (compile unit decoder/common/TWCFifoMaster.c,
 * .text 0x1000f108-0x1000ffbc); names, prototypes and locals from the DWARF.
 *
 * The master allocates, from the shared IPC window, a table of 16 TWCFifoInfo_t entries
 * (1 KB, 64-aligned) whose allocator offset the host publishes in TWCIPCInfo_t.fifoOffset
 * (TWCHostDM6467Create). Entry 0 is the system FIFO "CTRL-OUT" (id 1000, host -> DM6467),
 * entry 1 "CTRL-IN" (id 1001, DM6467 -> host), both 32 x 128-byte fixed elements created by
 * the host. The master posts a TWCSysMsg_t of type 1 (INFERRED: "contact request") on
 * CTRL-OUT; its service thread then waits on CTRL-IN for type 2 ("contact", arg0 = DSP
 * number) and afterwards only logs and drops what arrives there.
 *
 * Every other FIFO is created on demand through the TWCFifoManager_t interface
 * (TWCFifoMasterGetManager): ProducerCreate/ConsumerCreate take a free table entry, write the
 * id, create the FIFO with needAlloc = 1 (the host always allocates the shared memory) and
 * then mark the entry ready; the DM6467 finds the FIFO by id and attaches to it. An id may
 * appear only once in the table.
 *
 * Encoder revision (TWCEncServer 0x1000bec8-0x1000c960), changes marked "enc:": the
 * manager has a third method, Alloc (_TWCFifoMasterAlloc: create a FIFO from a generic
 * TWCFifoSettings_t, host = producer, the handle is not returned); the contact message is
 * logged as "from Davinci %d" with arg0 and the type byte-swapped; source lines moved.
 */
#include <pthread.h>
#include <string.h>
#include <time.h>
#include <asm/byteorder.h>

#include "TWCFifoMaster.h"
#include "TWCMemory.h"
#include "TWCSysCommon.h"

#define TWCFIFOMASTER_MAX_FIFOS  16     /* INFERRED name: 1024-byte table of TWCFifoInfo_t */
#define TWCFIFO_CTRLOUT_ID       1000   /* INFERRED names */
#define TWCFIFO_CTRLIN_ID        1001

static TWCFifoProducer_t *_TWCFifoMasterNewProd(TWCFifoManager_t *in, TWCFifoProducerSettings_t *config);
static TWCFifoConsumer_t *_TWCFifoMasterNewCons(TWCFifoManager_t *in, TWCFifoConsumerSettings_t *config);
static void *_TWCFifoServiceMain(void *arg);
static int _TWCFifoMasterAlloc(TWCFifoManager_t *in, TWCFifoSettings_t *config);   /* enc: new */

/* dec line 36, 0x1000f108; enc 0x1000bf80 (TWCDM6467Server 0x10009d78) */
int TWCFifoMasterCreate(TWCFifoMaster_t *p, TWCFifoMasterSettings_t *config)
{
    memset(p, 0, sizeof(TWCFifoMaster_t));
    p->res = TWCMalloc(sizeof(TWCFifoMasterInternal_t), 1, 1, "TWCFifoMaster.c", 40);
    if (p->res == NULL)
        return -1;
    if (pthread_mutex_init(&p->res->lock, NULL) != 0)
        return -1;
    if (pthread_cond_init(&p->res->cond, NULL) != 0)
        return -1;
    p->config = *config;
    p->fifolist = p->config.malloc->Alloc(p->config.malloc, TWCFIFOMASTER_MAX_FIFOS * sizeof(TWCFifoInfo_t), 64);
    if (p->fifolist == NULL)
        return -1;
    memset(p->fifolist, 0, TWCFIFOMASTER_MAX_FIFOS * sizeof(TWCFifoInfo_t));
    {
        TWCFifoProducerSettings_t settings;                            /* line 53 */

        TWCFifoProducerSetDefaults(&settings);
        settings.allocTimeOut = 0;
        settings.maxAllocSize = sizeof(TWCSysMsg_t);
        settings.fixedAlloc = 1;
        settings.fifoElements = 32;
        settings.needAlloc = 1;
        settings.name = "CTRL-OUT";
        settings.alloc = p->config.malloc;
        settings.finfo = &p->fifolist[0];
        p->fifolist[0].id_le32 = __cpu_to_le32(TWCFIFO_CTRLOUT_ID);
        p->ctrlOut = (TWCFifo_t *)TWCFifoProducerCreate(NULL, &settings);
        if (p->ctrlOut == NULL)
            return -1;
        p->fifolist[0].ready_le32 = 1;      /* not byte-swapped in the original: only != 0 matters */
        p->numFifos++;
    }
    {
        TWCFifoConsumerSettings_t settings;                            /* line 75 */

        TWCFifoConsumerSetDefaults(&settings);
        settings.getTimeOut = 0;
        settings.maxAllocSize = sizeof(TWCSysMsg_t);
        settings.fixedAlloc = 1;
        settings.fifoElements = 32;
        settings.needAlloc = 1;
        settings.name = "CTRL-IN";
        settings.alloc = p->config.malloc;
        settings.finfo = &p->fifolist[1];
        p->fifolist[1].id_le32 = __cpu_to_le32(TWCFIFO_CTRLIN_ID);
        p->ctrlIn = (TWCFifo_t *)TWCFifoConsumerCreate(NULL, &settings);
        if (p->ctrlIn == NULL)
            return -1;
        p->numFifos++;
        p->fifolist[1].ready_le32 = 1;
        {
            TWCSysMsg_t *msg;                                          /* line 96 */
            TWCFifoElement_t e;                                        /* line 97 */

            if (p->ctrlOut->Alloc(p->ctrlOut, &e, sizeof(TWCSysMsg_t)) != 0)
                return -1;
            msg = (TWCSysMsg_t *)e.user;
            msg->type = __cpu_to_le32(1);
            msg->arg0 = 0;
            if (p->ctrlOut->Put(p->ctrlOut, &e, sizeof(TWCSysMsg_t)) != 0)
                return -1;
        }
    }
    if (pthread_create(&p->res->svcThread, NULL, _TWCFifoServiceMain, p) != 0)
        return -1;
    p->manager.Alloc = _TWCFifoMasterAlloc;                 /* enc: new */
    p->manager.ConsumerCreate = _TWCFifoMasterNewCons;
    p->manager.ProducerCreate = _TWCFifoMasterNewProd;
    return 0;
}

/* dec line 124, 0x1000f5d8; enc 0x1000bec8 (TWCDM6467Server 0x10009cc0): allocator offset of the FIFO table (for TWCIPCInfo_t.fifoOffset) */
unsigned int TWCFifoMasterGetOffset(TWCFifoMaster_t *p)
{
    return p->config.malloc->AddrToOff(p->config.malloc, p->fifolist);
}

/* dec line 129, 0x1000f63c; enc 0x1000bf1c (TWCDM6467Server 0x10009d14): stops the service thread; the FIFOs themselves are not destroyed */
void TWCFifoMasterDestroy(TWCFifoMaster_t *p)
{
    if (p->res == NULL)
        return;
    p->res->done = 1;
    pthread_join(p->res->svcThread, NULL);
    TWCFree(p->res, "TWCFifoMaster.c", 136);
    p->res = NULL;
}

/* dec line 140, 0x1000f6cc; enc 0x1000c218 (TWCDM6467Server 0x1000a010): TWCFifoManager_t.ProducerCreate */
static TWCFifoProducer_t *_TWCFifoMasterNewProd(TWCFifoManager_t *in, TWCFifoProducerSettings_t *config)
{
    int i;                                                             /* line 141 */
    TWCFifoProducer_t *retval;                                         /* line 142 */
    TWCFifoMaster_t *p = (TWCFifoMaster_t *)in;                        /* line 143 */

    if (config->id == 0)
        return NULL;
    for (i = 0; i < TWCFIFOMASTER_MAX_FIFOS; i++)
    {
        if (config->id == __le32_to_cpu(p->fifolist[i].id_le32))
            return NULL;
    }
    pthread_mutex_lock(&p->res->lock);
    for (i = 0; i < TWCFIFOMASTER_MAX_FIFOS && p->fifolist[i].id_le32 != 0; i++)
        ;
    if (i != TWCFIFOMASTER_MAX_FIFOS)
    {
        p->numFifos++;
        p->fifolist[i].id_le32 = __cpu_to_le32(config->id);
    }
    pthread_mutex_unlock(&p->res->lock);
    if (i == TWCFIFOMASTER_MAX_FIFOS)
        return NULL;
    config->alloc = p->config.malloc;
    config->finfo = &p->fifolist[i];
    config->needAlloc = 1;
    retval = TWCFifoProducerCreate(NULL, config);
    if (retval == NULL)
    {
        pthread_mutex_lock(&p->res->lock);
        p->numFifos--;
        p->fifolist[i].id_le32 = 0;
        pthread_mutex_unlock(&p->res->lock);
        return NULL;
    }
    p->fifolist[i].ready_le32 = 1;
    return retval;
}

/* dec line 194, 0x1000f948; enc 0x1000c61c (TWCDM6467Server 0x1000a414): TWCFifoManager_t.ConsumerCreate */
static TWCFifoConsumer_t *_TWCFifoMasterNewCons(TWCFifoManager_t *in, TWCFifoConsumerSettings_t *config)
{
    int i;                                                             /* line 195 */
    TWCFifoConsumer_t *retval;                                         /* line 196 */
    TWCFifoMaster_t *p = (TWCFifoMaster_t *)in;                        /* line 197 */

    if (config->id == 0)
        return NULL;
    for (i = 0; i < TWCFIFOMASTER_MAX_FIFOS; i++)
    {
        if (config->id == __le32_to_cpu(p->fifolist[i].id_le32))
            return NULL;
    }
    pthread_mutex_lock(&p->res->lock);
    for (i = 0; i < TWCFIFOMASTER_MAX_FIFOS && p->fifolist[i].id_le32 != 0; i++)
        ;
    if (i != TWCFIFOMASTER_MAX_FIFOS)
    {
        p->numFifos++;
        p->fifolist[i].id_le32 = __cpu_to_le32(config->id);
    }
    pthread_mutex_unlock(&p->res->lock);
    if (i == TWCFIFOMASTER_MAX_FIFOS)
        return NULL;
    config->alloc = p->config.malloc;
    config->finfo = &p->fifolist[i];
    config->needAlloc = 1;
    retval = TWCFifoConsumerCreate(NULL, config);
    if (retval == NULL)
    {
        pthread_mutex_lock(&p->res->lock);
        p->numFifos--;
        p->fifolist[i].id_le32 = 0;
        pthread_mutex_unlock(&p->res->lock);
        return NULL;
    }
    p->fifolist[i].ready_le32 = 1;
    return retval;
}

/*
 * enc: new, TWCEncServer 0x1000c7a4: TWCFifoManager_t.Alloc. Like _TWCFifoMasterNewProd for
 * a FIFO described by a generic TWCFifoSettings_t (id, maxAllocSize, fixedAlloc, fifoLen,
 * fifoElements; no name, no time-out); 0 or -1, the producer handle is dropped.
 */
static int _TWCFifoMasterAlloc(TWCFifoManager_t *in, TWCFifoSettings_t *config)
{
    int i;
    TWCFifoMaster_t *p = (TWCFifoMaster_t *)in;
    TWCFifoProducerSettings_t settings;

    TWCFifoProducerSetDefaults(&settings);
    settings.id = config->id;
    settings.fixedAlloc = config->fixedAlloc;
    settings.fifoLen = config->fifoLen;
    settings.fifoElements = config->fifoElements;
    if (settings.id == 0)
        return -1;
    settings.maxAllocSize = config->maxAllocSize;
    for (i = 0; i < TWCFIFOMASTER_MAX_FIFOS; i++)
    {
        if (settings.id == __le32_to_cpu(p->fifolist[i].id_le32))
            return -1;
    }
    pthread_mutex_lock(&p->res->lock);
    for (i = 0; i < TWCFIFOMASTER_MAX_FIFOS && p->fifolist[i].id_le32 != 0; i++)
        ;
    if (i != TWCFIFOMASTER_MAX_FIFOS)
    {
        p->numFifos++;
        p->fifolist[i].id_le32 = __cpu_to_le32(settings.id);
    }
    pthread_mutex_unlock(&p->res->lock);
    if (i == TWCFIFOMASTER_MAX_FIFOS)
        return -1;
    settings.alloc = p->config.malloc;
    settings.finfo = &p->fifolist[i];
    settings.needAlloc = 1;
    if (TWCFifoProducerCreate(NULL, &settings) == NULL)
    {
        pthread_mutex_lock(&p->res->lock);
        p->numFifos--;
        p->fifolist[i].id_le32 = 0;
        pthread_mutex_unlock(&p->res->lock);
        return -1;
    }
    p->fifolist[i].ready_le32 = 1;
    return 0;
}

/* dec line 248, 0x1000fbc4; enc 0x1000c3a0 (TWCDM6467Server 0x1000a198): polls CTRL-IN every srvPeriod ms until TWCFifoMasterDestroy */
static void *_TWCFifoServiceMain(void *arg)
{
    TWCFifoMaster_t *p = arg;                                          /* line 249 */
    TWCSysMsg_t *msg;                                                  /* line 250 */
    TWCFifoElement_t e;                                                /* line 251 */
    struct timespec ts;                                                /* line 252 */
    unsigned long long ns;                                             /* line 253 */
    unsigned long long curns;                                          /* line 254 */

    ns = p->config.srvPeriod * 1000000ULL;
    while (!p->res->done)
    {
        clock_gettime(CLOCK_REALTIME, &ts);
        curns = ts.tv_nsec + ns;
        ts.tv_sec += curns / 1000000000;
        ts.tv_nsec = curns % 1000000000;
        pthread_mutex_lock(&p->res->lock);
        pthread_cond_timedwait(&p->res->cond, &p->res->lock, &ts);
        pthread_mutex_unlock(&p->res->lock);

        switch (p->res->state)
        {
        case CREATED:
            p->res->state = CONTACTWAIT;
            break;
        case CONTACTWAIT:
            if (p->ctrlIn->Get(p->ctrlIn, &e) == 0)
            {
                msg = (TWCSysMsg_t *)e.user;
                if (__le32_to_cpu(msg->type) == 2)
                {
                    /* enc: "Davinci", arg0 byte-swapped */
                    TWCTracePrintf(NULL, "Received contact message from Davinci %d\n",
                                   __le32_to_cpu(msg->arg0));
                    p->res->state = CTRLINWAIT;
                }
                else
                    TWCTracePrintf(NULL, "Ignoring unexpected message of type %d\n",
                                   __le32_to_cpu(msg->type));         /* enc: swapped */
                p->ctrlIn->Free(p->ctrlIn, &e);
            }
            break;
        case CTRLINWAIT:
            if (p->ctrlIn->Get(p->ctrlIn, &e) == 0)
            {
                TWCTracePrintf(NULL, "Processing system reqeust\n");
                p->ctrlIn->Free(p->ctrlIn, &e);
            }
            break;
        default:
            TWCTracePrintf(NULL, "Reached invalid state in TWCFifoMaster service thread? (state = %d) \n",
                           p->res->state);
            break;
        }
    }
    return NULL;
}

/* dec line 311, 0x1000ff3c; enc 0x1000bf00 (TWCDM6467Server 0x10009cf8) */
void TWCFifoMasterSetDefaults(TWCFifoMasterSettings_t *settings)
{
    memset(settings, 0, sizeof(void *));  /* sic: 4 bytes, the original wrote sizeof(settings): clears only .malloc */
    settings->timeout = 5;
    settings->srvPeriod = 100;
}

/* dec line 318, 0x1000ff94; enc 0x1000befc (TWCDM6467Server 0x10009cf4) */
TWCFifoManager_t *TWCFifoMasterGetManager(TWCFifoMaster_t *p)
{
    return &p->manager;
}
