/*
 * TWCFifo.c - element FIFOs of the TWC common library.
 *
 * Reconstructed from the decoder TWCDM6467Server (compile unit decoder/common/TWCFifo.c,
 * .text 0x1000706c-0x1000c54c, built -O0 with DWARF). Each function carries its DWARF
 * declaration line and original address; names, parameters, locals and the goto labels
 * (TWCPFifoCreateCleanup...) are from the DWARF.
 *
 * Model. A FIFO is a ring of fifoElements element descriptors (TWCFifoElementInfo_t) over a
 * byte buffer of fifoLen bytes. A writer Alloc()s an element (one at a time: needPut), fills
 * e->user and Put()s it; a reader Get()s the oldest Put element and Free()s it. Elements are
 * carved from the buffer in 128-byte units: asz = (sz + 255) & ~127, i.e. the payload plus a
 * 64-byte guard before and after (the 16-word _TWCFIFOGUARDVAL pattern, 0xDEADBEEF), which
 * Put/Get/Free check ("Memory corrupt detected ..."). An element never wraps; when it does
 * not fit at the end, Put moves the allocation offset back to 0. Indices:
 *   allocIndx  next element to allocate (producer)
 *   getIndx    next element to read (consumer)
 *   freeIndx   last element returned to the free pool (consumer); empty ring when
 *              allocIndx == freeIndx + 1, full when allocIndx == freeIndx
 * Free retires elements in order only: freeing a later element marks it FREE, the ring
 * advances over every FREE element that follows freeIndx.
 *
 * Variants:
 *  - TWCFifoCreate: everything in local memory (TWCMalloc), one process.
 *  - TWCFifoProducerCreate / TWCFifoConsumerCreate: the two halves of a FIFO shared with the
 *    DM6467. The control block (TWCFifoCtrl_t: 0x180 bytes + 16 per element, 64-aligned) and
 *    the buffer (128-aligned) are carved from the IPC window with the TWCMemAlloc_t allocator
 *    by whichever side has needAlloc set; its offset is published in the TWCFifoInfo_t entry
 *    (finfo->offset_le32). The other side attaches by offset and checks that fifoLen,
 *    fifoElements, fixedAlloc and maxAllocSize agree. All shared fields are little-endian;
 *    the guard pattern is byte-swapped once (_ShuffleGuardValues) so that both CPUs see the
 *    same bytes. The producer half only implements Alloc/Put/Remain, the consumer half
 *    Get/Free/Avail; the rest return -1 (_TWCFifoErrFxn). The two halves do not share the
 *    process: each side's mutex/condition only orders its own threads, the peer is seen
 *    through the shared indices (so a producer waiting for room polls via its timeout).
 *
 * Timeouts (allocTimeOut, getTimeOut) are in ns: -1 waits forever, 0 fails at once.
 * Each FIFO registers a TWCTrace module ("TWCFifo", "TWCFifoProducer", "TWCFifoConsumer",
 * alias = settings name) with one console command, "dump [level]".
 */
#include <stdio.h>
#include <string.h>
#include <asm/byteorder.h>

#include "TWCFifo.h"
#include "TWCMemory.h"

/* line 31: 64-byte guard written before and after every element */
static unsigned int _TWCFIFOGUARDVAL[16] = {
    0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF,
    0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF,
};
static unsigned int _GuardLE;           /* line 36: _TWCFIFOGUARDVAL already little-endian */

static void _TWCFifoDump(void *val, const char *arg);
static void _TWCFifoConsumerDump(void *val, const char *arg);
static void _TWCFifoProducerDump(void *val, const char *arg);
static int _TWCFifoRemain(TWCFifo_t *p);
static int _TWCFifoProducerRemain(TWCFifo_t *in);
static int _TWCFifoAlloc(TWCFifo_t *p, TWCFifoElement_t *e, int sz);
static int _TWCFifoProducerAlloc(TWCFifo_t *in, TWCFifoElement_t *e, int sz);
static int _TWCFifoPut(TWCFifo_t *p, TWCFifoElement_t *e, int sz);
static int _TWCFifoProducerPut(TWCFifo_t *in, TWCFifoElement_t *e, int sz);
static int _TWCFifoGet(TWCFifo_t *p, TWCFifoElement_t *e);
static int _TWCFifoConsumerGet(TWCFifo_t *in, TWCFifoElement_t *e);
static int _TWCFifoAvail(TWCFifo_t *p);
static int _TWCFifoQueued(TWCFifo_t *p);
static int _TWCFifoConsumerAvail(TWCFifo_t *in);
static int _TWCFifoFree(TWCFifo_t *p, TWCFifoElement_t *e);
static int _TWCFifoConsumerFree(TWCFifo_t *in, TWCFifoElement_t *e);
static int _TWCFifoErrFxn(void);

/* line 38, 0x1000706c: external linkage in the original (.symtab: T) */
void _ShuffleGuardValues(void)
{
    unsigned int *buf = _TWCFIFOGUARDVAL;                              /* line 39 */
    int i;                                                             /* line 40 */

    for (i = 0; i < 16; i++)
        buf[i] = __cpu_to_le32(buf[i]);
    _GuardLE = 1;
}

/* line 66, 0x100071b0: hex dump to stdout, 16 bytes per line */
void TWCDumpMem(unsigned char *addr, int len)
{
    int i = 0;                                                         /* line 67 */

    while (i < len)
    {
        int tmp;                                                       /* line 70 */

        printf("%08x: ", (unsigned int)addr);
        for (tmp = 0; tmp < 16 && i < len; tmp++, i++)
            printf("%02x ", *addr++);
        printf("\n");
    }
}

/* line 101, 0x10007284: process-local FIFO */
TWCFifo_t *TWCFifoCreate(TWCFifo_t *in, TWCFifoSettings_t *settings)
{
    int i;                                                             /* line 102 */
    unsigned int maxAllocSize;                                         /* line 103 */
    int totalMem;                                                      /* line 104 */
    TWCFifo_t *p = in;                                                 /* line 105 */

    if (p == NULL)
    {
        p = TWCMalloc(sizeof(TWCFifo_t), 1, 1, "TWCFifo.c", 108);
        if (p == NULL)
            return NULL;
    }
    memset(p, 0, sizeof(TWCFifo_t));
    memcpy(&p->settings, settings, sizeof(p->settings));
    p->freeSelf = (in == NULL);

    p->elements = TWCMalloc(p->settings.fifoElements * sizeof(TWCFifoElementInfo_t), 1, 1, "TWCFifo.c", 116);
    if (p->elements == NULL)
    {
        if (p->freeSelf)
            TWCFree(p, "TWCFifo.c", 119);
        return NULL;
    }
    memset(p->elements, 0, p->settings.fifoElements * sizeof(TWCFifoElementInfo_t));
    for (i = 0; i < p->settings.fifoElements; i++)
        p->elements[i].state = TWCFifoElementUnused;

    if (TWCMutexCreate(&p->offsetLock) != 0)
        goto cleanup;
    if (TWCCondCreate(&p->wakeup) != 0)
        goto cleanup;
    {
        TWCModuleInterface_t modint;                                   /* line 137 */
        /* initializer copied from .rodata in the original (TWCFifoCreate: 0x10010b78) */
        TWCTraceCallback_t callbacks[1] = {{_TWCFifoDump, "dump", "dump [level] - Dumps FIFO information"}};  /* line 138 */

        modint.numcallbacks = 1;
        modint.arg = p;
        modint.name = "TWCFifo";
        modint.alias = p->settings.name;
        modint.callbacks = callbacks;
        p->trace = TWCTraceAttachModule(&modint);
        if (p->trace == NULL)
            goto cleanup;
    }

    /* every element costs 128 bytes of guards; lengths in 128-byte units */
    maxAllocSize = ((p->settings.maxAllocSize + 127) / 128) * 128;
    p->settings.fifoLen += p->settings.fifoElements * 128;
    p->settings.fifoLen = ((p->settings.fifoLen + 127) / 128) * 128;
    totalMem = p->settings.fifoLen;
    totalMem += p->settings.fixedAlloc ? 0 : maxAllocSize + 128;
    p->baseAddr = TWCMalloc(totalMem, 1, 128, "TWCFifo.c", 164);
    if (p->baseAddr == NULL)
        goto cleanup;
    p->basePhyAddr = NULL;
    if ((unsigned int)p->baseAddr & 127)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Address %x does not satisfy alignment constraints\n", p->baseAddr);
        TWCFree((void *)p->baseAddr, "TWCFifo.c", 201);
        goto cleanup;
    }
    memset((void *)p->baseAddr, 0xA5, totalMem);
    p->allocIndx = 0;
    p->getIndx = 0;
    p->freeIndx = p->settings.fifoElements - 1;
    p->Alloc = _TWCFifoAlloc;
    p->Put = _TWCFifoPut;
    p->Avail = _TWCFifoAvail;
    p->Queued = _TWCFifoQueued;
    p->Get = _TWCFifoGet;
    p->Free = _TWCFifoFree;
    p->Remain = _TWCFifoRemain;
    return p;

cleanup:    /* INFERRED label name; the original's DWARF has none for TWCFifoCreate */
    TWCFree(p->elements, "TWCFifo.c", 206);
    if (p->freeSelf)
        TWCFree(p, "TWCFifo.c", 207);
    return NULL;
}

/* line 212, 0x10007750: the shared control block and buffer stay (allocator Free is a no-op) */
void TWCFifoProducerDestroy(TWCFifoProducer_t *p)
{
    TWCTraceDetachModule(p->trace);
    TWCMutexDestroy(&p->offsetLock);
    TWCCondDestroy(&p->wakeup);
    if (p->freeSelf)
        TWCFree(p, "TWCFifo.c", 220);
}

/* line 224, 0x100077d4 */
void TWCFifoConsumerDestroy(TWCFifoConsumer_t *p)
{
    TWCTraceDetachModule(p->trace);
    TWCMutexDestroy(&p->offsetLock);
    TWCCondDestroy(&p->wakeup);
    if (p->freeSelf)
        TWCFree(p, "TWCFifo.c", 232);
}

/* line 236, 0x10007858 */
void TWCFifoDestroy(TWCFifo_t *p)
{
    int indx;                                                          /* line 237 */

    TWCMutexLock(&p->offsetLock);
    indx = p->freeIndx + 1;
    TWCMutexUnlock(&p->offsetLock);
    if (indx == p->settings.fifoElements)
        indx = 0;
    if ((p->needPut || p->allocIndx != indx) && p->trace->mask)
        TWCTracePrintf(p->trace, "%s FIFO is not empty on destruction\n", p->settings.name);
    TWCFree((void *)p->baseAddr, "TWCFifo.c", 260);
    TWCTraceDetachModule(p->trace);
    TWCMutexDestroy(&p->offsetLock);
    TWCCondDestroy(&p->wakeup);
    TWCFree(p->elements, "TWCFifo.c", 269);
    if (p->freeSelf)
        TWCFree(p, "TWCFifo.c", 271);
}

/* line 275, 0x100079d0: timeouts 1 s */
void TWCFifoSetDefaults(TWCFifoSettings_t *settings)
{
    memset(settings, 0, sizeof(TWCFifoSettings_t));
    settings->allocTimeOut = 1000000000;
    settings->getTimeOut = 1000000000;
}

/* line 282, 0x10007a30 */
int TWCFifoSetPutCallback(TWCFifo_t *t, TWCFifoCallback fxn, void *arg)
{
    t->settings.onPut = fxn;
    t->settings.putArg = arg;
    return 0;
}

/* line 289, 0x10007a78 */
int TWCFifoSetFreeCallback(TWCFifo_t *t, TWCFifoCallback fxn, void *arg)
{
    t->settings.onFree = fxn;
    t->settings.freeArg = arg;
    return 0;
}

/* line 296, 0x10007ac0: console "dump [level]" of a local FIFO */
static void _TWCFifoDump(void *val, const char *arg)
{
    TWCFifo_t *p = val;                                                /* line 297 */
    int level = 1;                                                     /* line 298 */

    sscanf(arg, "%d", &level);
    if (level == 0)
        return;
    TWCTracePrintf(p->trace, "fifoLen               %d\n", p->settings.fifoLen);
    TWCTracePrintf(p->trace, "fifoElements          %d\n", p->settings.fifoElements);
    TWCTracePrintf(p->trace, "allocIndx             %d\n", p->allocIndx);
    TWCTracePrintf(p->trace, "getIndx               %d\n", p->getIndx);
    TWCTracePrintf(p->trace, "freeIndx              %d\n", p->freeIndx);
    TWCTracePrintf(p->trace, "allocOffset           %d\n", p->allocOffset);
    TWCTracePrintf(p->trace, "freeOffset            %d\n", p->freeOffset);
    TWCTracePrintf(p->trace, "allocTimeout          %f s\n", p->settings.allocTimeOut / 1e9);
    TWCTracePrintf(p->trace, "getTimeout            %f s\n", p->settings.getTimeOut / 1e9);
    if (level > 1)
    {
        int i;                                                         /* line 303 */

        for (i = 0; i < p->settings.fifoElements; i++)
        {
            switch (p->elements[i].state)
            {
            case TWCFifoElementUnused:
                TWCTracePrintf(p->trace, "element[%3d]          UNUSED\n", i);
                break;
            case TWCFifoElementAlloc:
                TWCTracePrintf(p->trace, "element[%3d]          ALLOC:%8d:%8d\n", i,
                               p->elements[i].offset, p->elements[i].len);
                break;
            case TWCFifoElementPut:
                TWCTracePrintf(p->trace, "element[%3d]          PUT  :%8d:%8d\n", i,
                               p->elements[i].offset, p->elements[i].len);
                break;
            case TWCFifoElementGet:
                TWCTracePrintf(p->trace, "element[%3d]          GET  :%8d:%8d\n", i,
                               p->elements[i].offset, p->elements[i].len);
                break;
            case TWCFifoElementFree:
                TWCTracePrintf(p->trace, "element[%3d]          FREE :%8d:%8d\n", i,
                               p->elements[i].offset, p->elements[i].len);
                break;
            default:
                TWCTracePrintf(p->trace, "element[%3d]          BAD? :%8d:%8d\n", i,
                               p->elements[i].offset, p->elements[i].len);
                break;
            }
        }
        TWCTracePrintf(p->trace, "remain                %d\n", _TWCFifoRemain(p));
        TWCTracePrintf(p->trace, "avail                 %d\n", _TWCFifoAvail(p));
        TWCTracePrintf(p->trace, "queued                %d\n", _TWCFifoQueued(p));
    }
}

/* the shared control block of a producer/consumer, from its TWCFifoInfo_t entry */
#define FIFO_CTRL(p) ((p)->settings.alloc->OffToAddr((p)->settings.alloc, \
                                                     __le32_to_cpu((p)->settings.finfo->offset_le32)))

/* print one shared element (states as in _TWCFifoDump); INFERRED helper: the original repeats
 * the switch in both dump functions (they are byte-for-byte the same code) */
#define DUMP_SHARED_ELEMENT(trace, ctrl, i)                                                         \
    switch (__le32_to_cpu((ctrl)->elements[i].state))                                               \
    {                                                                                               \
    case TWCFifoElementUnused:                                                                      \
        TWCTracePrintf(trace, "element[%3d]          UNUSED\n", i);                               \
        break;                                                                                      \
    case TWCFifoElementAlloc:                                                                       \
        TWCTracePrintf(trace, "element[%3d]          ALLOC:%8d:%8d\n", i,                         \
                       __le32_to_cpu((ctrl)->elements[i].offset), __le32_to_cpu((ctrl)->elements[i].len)); \
        break;                                                                                      \
    case TWCFifoElementPut:                                                                         \
        TWCTracePrintf(trace, "element[%3d]          PUT  :%8d:%8d\n", i,                         \
                       __le32_to_cpu((ctrl)->elements[i].offset), __le32_to_cpu((ctrl)->elements[i].len)); \
        break;                                                                                      \
    case TWCFifoElementGet:                                                                         \
        TWCTracePrintf(trace, "element[%3d]          GET  :%8d:%8d\n", i,                         \
                       __le32_to_cpu((ctrl)->elements[i].offset), __le32_to_cpu((ctrl)->elements[i].len)); \
        break;                                                                                      \
    case TWCFifoElementFree:                                                                        \
        TWCTracePrintf(trace, "element[%3d]          FREE :%8d:%8d\n", i,                         \
                       __le32_to_cpu((ctrl)->elements[i].offset), __le32_to_cpu((ctrl)->elements[i].len)); \
        break;                                                                                      \
    default:                                                                                        \
        TWCTracePrintf(trace, "element[%3d]          BAD? :%8d:%8d\n", i,                         \
                       __le32_to_cpu((ctrl)->elements[i].offset), __le32_to_cpu((ctrl)->elements[i].len)); \
        break;                                                                                      \
    }

/* line 352, 0x10007fc4 */
static void _TWCFifoConsumerDump(void *val, const char *arg)
{
    TWCFifoConsumer_t *p = val;                                        /* line 353 */
    int level = 1;                                                     /* line 354 */

    sscanf(arg, "%d", &level);
    if (level == 0)
        return;
    {
        int i;                                                         /* line 359 */
        TWCFifoConsumerCtrl_t *ctrl = FIFO_CTRL(p);                    /* line 360 */

        TWCTracePrintf(p->trace, "fifoLen               %d\n", p->settings.fifoLen);
        TWCTracePrintf(p->trace, "fifoElements          %d\n", p->settings.fifoElements);
        TWCTracePrintf(p->trace, "allocIndx             %d\n", __le32_to_cpu(ctrl->allocIndx_le32));
        TWCTracePrintf(p->trace, "getIndx               %d\n", __le32_to_cpu(ctrl->getIndx_le32));
        TWCTracePrintf(p->trace, "freeIndx              %d\n", __le32_to_cpu(ctrl->freeIndx_le32));
        TWCTracePrintf(p->trace, "allocOffset           %d\n", __le32_to_cpu(ctrl->allocOffset_le32));
        TWCTracePrintf(p->trace, "freeOffset            %d\n", __le32_to_cpu(ctrl->freeOffset_le32));
        TWCTracePrintf(p->trace, "getTimeout            %f s\n", p->settings.getTimeOut / 1e9);
        if (level > 1)
        {
            for (i = 0; i < p->settings.fifoElements; i++)
            {
                DUMP_SHARED_ELEMENT(p->trace, ctrl, i)
            }
        }
    }
}

/* line 417, 0x100084f8 */
static void _TWCFifoProducerDump(void *val, const char *arg)
{
    TWCFifoProducer_t *p = val;                                        /* line 418 */
    int level = 1;                                                     /* line 419 */

    sscanf(arg, "%d", &level);
    if (level == 0)
        return;
    {
        int i;                                                         /* line 424 */
        TWCFifoProducerCtrl_t *ctrl = FIFO_CTRL(p);                    /* line 425 */

        TWCTracePrintf(p->trace, "fifoLen               %d\n", p->settings.fifoLen);
        TWCTracePrintf(p->trace, "fifoElements          %d\n", p->settings.fifoElements);
        TWCTracePrintf(p->trace, "allocIndx             %d\n", __le32_to_cpu(ctrl->allocIndx_le32));
        TWCTracePrintf(p->trace, "getIndx               %d\n", __le32_to_cpu(ctrl->getIndx_le32));
        TWCTracePrintf(p->trace, "freeIndx              %d\n", __le32_to_cpu(ctrl->freeIndx_le32));
        TWCTracePrintf(p->trace, "allocOffset           %d\n", __le32_to_cpu(ctrl->allocOffset_le32));
        TWCTracePrintf(p->trace, "freeOffset            %d\n", __le32_to_cpu(ctrl->freeOffset_le32));
        TWCTracePrintf(p->trace, "allocTimeout          %f s\n", p->settings.allocTimeOut / 1e9);
        if (level > 1)
        {
            for (i = 0; i < p->settings.fifoElements; i++)
            {
                DUMP_SHARED_ELEMENT(p->trace, ctrl, i)
            }
        }
    }
}

/* line 484, 0x10008a2c: number of elements that can still be allocated */
static int _TWCFifoRemain(TWCFifo_t *p)
{
    int indx;                                                          /* line 485 */
    int retval = 0;                                                    /* line 486 */

    TWCMutexLock(&p->offsetLock);
    for (indx = p->allocIndx; indx != p->freeIndx;
         indx = (indx + 1 == p->settings.fifoElements) ? 0 : indx + 1)
        retval++;
    TWCMutexUnlock(&p->offsetLock);
    return retval;
}

/* line 502, 0x10008af8 */
static int _TWCFifoProducerRemain(TWCFifo_t *in)
{
    TWCFifoProducer_t *p = (TWCFifoProducer_t *)in;                    /* line 503 */
    int indx;                                                          /* line 504 */
    TWCFifoProducerCtrl_t *ctrl = FIFO_CTRL(p);                        /* line 505 */
    int retval = 0;                                                    /* line 506 */

    TWCMutexLock(&p->offsetLock);
    for (indx = __le32_to_cpu(ctrl->allocIndx_le32); indx != __le32_to_cpu(ctrl->freeIndx_le32);
         indx = (indx + 1 == p->settings.fifoElements) ? 0 : indx + 1)
        retval++;
    TWCMutexUnlock(&p->offsetLock);
    return retval;
}

/* line 524, 0x10008c38 */
static int _TWCFifoAlloc(TWCFifo_t *p, TWCFifoElement_t *e, int sz)
{
    int asz;                                                           /* line 525 */
    int retval;                                                        /* line 526 */
    int tmpOffset;                                                     /* line 527 */

    if (p->needPut)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Multiple allocs called with no put\n");
        return -1;
    }
    if (p->settings.fixedAlloc && sz != p->settings.maxAllocSize)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Cannot allocate element size of %d on FIFO with fixed size %d\n",
                           sz, p->settings.maxAllocSize);
        return -1;
    }
    if (sz > p->settings.maxAllocSize)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Cannot allocate a buffer larger than maximum size.\n");
        sz = p->settings.maxAllocSize;
    }
    asz = (sz + 255) & ~127;

    TWCMutexLock(&p->offsetLock);
    for (;;)
    {
        /* room: a free descriptor, and the element does not run into the free point (at the
         * end of the buffer it may only wrap when the reader is not at offset 0) */
        if (p->allocIndx != p->freeIndx)
        {
            tmpOffset = p->allocOffset + asz;
            if (!(p->allocOffset > p->freeOffset && tmpOffset >= p->settings.fifoLen && p->freeOffset == 0) &&
                !(p->freeOffset > p->allocOffset && tmpOffset >= p->freeOffset))
                break;
        }
        if (p->settings.allocTimeOut == -1)
        {
            retval = TWCCondWait(&p->wakeup, &p->offsetLock, -1);
            if (retval != 0)
            {
                if (p->trace->mask & TWCTraceStd_Error)
                    TWCTracePrintf(p->trace, "Conditional wait failed with error %d at line %d\n", retval, 565);
                TWCMutexUnlock(&p->offsetLock);
                return -1;
            }
        }
        else if (p->settings.allocTimeOut == 0)
        {
            TWCMutexUnlock(&p->offsetLock);
            return -1;
        }
        else if (TWCCondWait(&p->wakeup, &p->offsetLock, p->settings.allocTimeOut) != 0)
        {
            if (p->trace->mask & TWCTraceStd_Warn)
                TWCTracePrintf(p->trace, "Conditional wait timed out at line %d\n", 575);
            TWCMutexUnlock(&p->offsetLock);
            return -1;
        }
    }
    e->user = (unsigned char *)p->baseAddr + p->allocOffset;
    memcpy(e->user, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL));
    e->user += 64;
    memcpy(e->user + sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL));
    e->id = p->allocIndx;
    e->sz = sz;
    p->elements[e->id].state = TWCFifoElementAlloc;
    p->elements[e->id].len = sz;
    p->elements[e->id].alen = asz;
    p->elements[e->id].offset = p->allocOffset;
    p->needPut = 1;
    TWCMutexUnlock(&p->offsetLock);
    return 0;
}

/* line 666, 0x100090f4: as _TWCFifoAlloc on the shared control block; reports with printf */
static int _TWCFifoProducerAlloc(TWCFifo_t *in, TWCFifoElement_t *e, int sz)
{
    TWCFifoProducer_t *p = (TWCFifoProducer_t *)in;                    /* line 667 */
    int asz;                                                           /* line 668 */
    int retval;                                                        /* line 669 */
    int tmpOffset;                                                     /* line 670 */
    volatile TWCFifoProducerCtrl_t *ctrl;                              /* line 671 */
    int allocOffset_le32;                                              /* line 672 */
    int freeOffset_le32;                                               /* line 673 */

    if (p->needPut)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Multiple allocs called with no put\n");
        return -1;
    }
    if (p->settings.fixedAlloc && sz != p->settings.maxAllocSize)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Cannot allocate element size of %d on FIFO with fixed size %d\n", sz, p->settings.maxAllocSize);
        return -1;
    }
    if (sz > p->settings.maxAllocSize)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Cannot allocate a buffer larger than maximum size.\n");
        sz = p->settings.maxAllocSize;
    }
    asz = (sz + 255) & ~127;

    TWCMutexLock(&p->offsetLock);
    ctrl = FIFO_CTRL(p);
    for (;;)
    {
        if (ctrl->allocIndx_le32 != ctrl->freeIndx_le32)
        {
            allocOffset_le32 = ctrl->allocOffset_le32;
            freeOffset_le32 = ctrl->freeOffset_le32;
            tmpOffset = __le32_to_cpu(allocOffset_le32) + asz;
            if (!(__le32_to_cpu(allocOffset_le32) > __le32_to_cpu(freeOffset_le32) &&
                  tmpOffset >= p->settings.fifoLen && freeOffset_le32 == 0) &&
                !(__le32_to_cpu(freeOffset_le32) > __le32_to_cpu(allocOffset_le32) &&
                  (unsigned int)tmpOffset >= __le32_to_cpu(freeOffset_le32)))
                break;
        }
        if (p->settings.allocTimeOut == -1)
        {
            retval = TWCCondWait(&p->wakeup, &p->offsetLock, -1);
            if (retval != 0)
            {
                if (p->trace->mask & TWCTraceStd_Error)
                    printf("Conditional wait failed with error %d at line %d\n", retval, 715);
                TWCMutexUnlock(&p->offsetLock);
                return -1;
            }
        }
        else if (p->settings.allocTimeOut == 0)
        {
            TWCMutexUnlock(&p->offsetLock);
            return -1;
        }
        else if (TWCCondWait(&p->wakeup, &p->offsetLock, p->settings.allocTimeOut) != 0)
        {
            if (p->trace->mask & TWCTraceStd_Warn)
                printf("Conditional wait timed out at line %d\n", 727);
            TWCMutexUnlock(&p->offsetLock);
            return -1;
        }
    }
    e->user = p->settings.alloc->OffToAddr(p->settings.alloc,
                                           __le32_to_cpu(ctrl->baseOffset_le32) + __le32_to_cpu(allocOffset_le32));
    memcpy(e->user, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL));
    e->user += 64;
    memcpy(e->user + sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL));
    e->id = __le32_to_cpu(ctrl->allocIndx_le32);
    e->sz = sz;
    ctrl->elements[e->id].state = __cpu_to_le32(TWCFifoElementAlloc);
    ctrl->elements[e->id].len = __cpu_to_le32(sz);
    ctrl->elements[e->id].alen = __cpu_to_le32(asz);
    ctrl->elements[e->id].offset = allocOffset_le32;
    p->needPut = 1;
    TWCMutexUnlock(&p->offsetLock);
    return 0;
}

/* line 815, 0x10009688 */
static int _TWCFifoPut(TWCFifo_t *p, TWCFifoElement_t *e, int sz)
{
    int indx;                                                          /* line 816 */
    int tmpOffset;                                                     /* line 817 */
    int asz;                                                           /* line 818 */

    if (sz > p->settings.maxAllocSize)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Cannot commit a buffer larger than maximum size. Discarding extra\n");
        sz = p->settings.maxAllocSize;
    }
    if (sz > e->sz)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Cannot commit a buffer larger than allocated size. Discarding extra\n");
        sz = e->sz;
    }
    if (p->settings.fixedAlloc && sz != p->settings.maxAllocSize)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Cannot commit element size of %d on FIFO with fixed size %d\n",
                           sz, p->settings.maxAllocSize);
        sz = p->settings.maxAllocSize;
    }
    if (memcmp(e->user - 64, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected start of buffer at %d\n", 841);
    if (memcmp(e->user + e->sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected end of buffer at at %d\n", 843);
    if (sz != e->sz)
        memcpy(e->user + sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL));
    asz = (sz + 255) & ~127;

    if (!p->needPut)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Cannot call put without matching alloc\n");
        return -1;
    }
    if (e->id != p->allocIndx)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Corrupt element information.  Expected id %d but got %d\n",
                           p->allocIndx, e->id);
        return -1;
    }
    if (asz > p->elements[p->allocIndx].alen || sz > p->elements[p->allocIndx].len)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Maximum size exceeded. Max. is %d but got %d\n",
                           p->elements[p->allocIndx].len, sz);
        return -1;
    }
    TWCMutexLock(&p->offsetLock);
    tmpOffset = (p->allocOffset + asz >= p->settings.fifoLen) ? 0 : p->allocOffset + asz;
    indx = (p->allocIndx + 1 >= p->settings.fifoElements) ? 0 : p->allocIndx + 1;
    p->elements[p->allocIndx].state = TWCFifoElementPut;
    p->elements[p->allocIndx].len = sz;
    p->elements[p->allocIndx].alen = asz;
    p->allocOffset = tmpOffset;
    p->allocIndx = indx;
    TWCCondSignal(&p->wakeup);
    p->needPut = 0;
    TWCMutexUnlock(&p->offsetLock);
    if (p->settings.onPut)
        p->settings.onPut(p->settings.putArg, 1);
    return 0;
}

/* line 904, 0x10009bec */
static int _TWCFifoProducerPut(TWCFifo_t *in, TWCFifoElement_t *e, int sz)
{
    TWCFifoProducer_t *p = (TWCFifoProducer_t *)in;                    /* line 905 */
    int indx;                                                          /* line 906 */
    int tmpOffset;                                                     /* line 907 */
    int asz;                                                           /* line 908 */
    int aindx;                                                         /* line 909 */
    volatile TWCFifoProducerCtrl_t *ctrl;                              /* line 910 */

    if (sz > p->settings.maxAllocSize)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Cannot commit a buffer larger than maximum size. Discarding extra\n");
        sz = p->settings.maxAllocSize;
    }
    if (sz > e->sz)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Cannot commit a buffer larger than allocated size. Discarding extra\n");
        sz = e->sz;
    }
    if (p->settings.fixedAlloc && sz != p->settings.maxAllocSize)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Cannot commit element size of %d on FIFO with fixed size %d\n", sz, p->settings.maxAllocSize);
        sz = p->settings.maxAllocSize;
    }
    /* unlike _TWCFifoPut, not gated by the trace mask */
    if (memcmp(e->user - 64, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0)
        printf("Memory corrupt detected start of buffer at %d\n", 935);
    if (memcmp(e->user + e->sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0)
        printf("Memory corrupt detected end of buffer at at %d\n", 937);
    if (sz != e->sz)
        memcpy(e->user + sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL));
    asz = (sz + 255) & ~127;

    ctrl = FIFO_CTRL(p);
    aindx = __le32_to_cpu(ctrl->allocIndx_le32);
    if (!p->needPut)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Cannot call put without matching alloc\n");
        return -1;
    }
    if (e->id != aindx)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Corrupt element information.  Expected id %d but got %d\n", aindx, e->id);
        return -1;
    }
    if ((unsigned int)asz > __le32_to_cpu(ctrl->elements[aindx].alen) ||
        (unsigned int)sz > __le32_to_cpu(ctrl->elements[aindx].len))
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Maximum size exceeded. Max. is %d but got %d\n", __le32_to_cpu(ctrl->elements[aindx].len), sz);
        return -1;
    }
    TWCMutexLock(&p->offsetLock);
    tmpOffset = __le32_to_cpu(ctrl->allocOffset_le32) + asz;
    if (tmpOffset >= p->settings.fifoLen)
        tmpOffset = 0;
    indx = (aindx + 1 >= p->settings.fifoElements) ? 0 : aindx + 1;
    ctrl->elements[aindx].state = __cpu_to_le32(TWCFifoElementPut);
    ctrl->elements[aindx].len = __cpu_to_le32(sz);
    ctrl->elements[aindx].alen = __cpu_to_le32(asz);
    ctrl->allocOffset_le32 = __cpu_to_le32(tmpOffset);
    ctrl->allocIndx_le32 = __cpu_to_le32(indx);
    TWCCondSignal(&p->wakeup);
    p->needPut = 0;
    TWCMutexUnlock(&p->offsetLock);
    /* the base FIFO's callback (TWCFifoSetPutCallback), not settings.onPut of the producer */
    if (p->base.settings.onPut)
        p->base.settings.onPut(p->base.settings.putArg, 1);
    return 0;
}

/* line 997, 0x1000a174 */
static int _TWCFifoGet(TWCFifo_t *p, TWCFifoElement_t *e)
{
    int indx;                                                          /* line 998 */
    int retval;                                                        /* line 999 */

    TWCMutexLock(&p->offsetLock);
    while (p->getIndx == p->allocIndx)
    {
        if (p->settings.getTimeOut == -1)
        {
            retval = TWCCondWait(&p->wakeup, &p->offsetLock, -1);
            if (retval != 0)
            {
                if (p->trace->mask & TWCTraceStd_Error)
                    TWCTracePrintf(p->trace, "Conditional wait failed with error %d at line %d\n", retval, 1013);
                TWCMutexUnlock(&p->offsetLock);
                return -1;
            }
        }
        else if (p->settings.getTimeOut == 0)
        {
            TWCMutexUnlock(&p->offsetLock);
            return -1;
        }
        else if (TWCCondWait(&p->wakeup, &p->offsetLock, p->settings.getTimeOut) != 0)
        {
            if (p->trace->mask & TWCTraceStd_Warn)
                TWCTracePrintf(p->trace, "Conditional wait timed out at line %d\n", 1023);
            TWCMutexUnlock(&p->offsetLock);
            return -1;
        }
    }
    indx = p->getIndx;
    e->id = indx;
    e->sz = p->elements[indx].len;
    e->user = (unsigned char *)p->baseAddr + p->elements[indx].offset + 64;
    p->elements[indx].state = TWCFifoElementGet;
    indx++;
    p->getIndx = (indx == p->settings.fifoElements) ? 0 : indx;
    if (memcmp(e->user - 64, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected start of buffer at %d\n", 1049);
    if (memcmp(e->user + e->sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected end of buffer at at %d\n", 1051);
    TWCMutexUnlock(&p->offsetLock);
    return 0;
}

/* line 1059, 0x1000a4fc */
static int _TWCFifoConsumerGet(TWCFifo_t *in, TWCFifoElement_t *e)
{
    TWCFifoConsumer_t *p = (TWCFifoConsumer_t *)in;                    /* line 1060 */
    int indx;                                                          /* line 1061 */
    int retval;                                                        /* line 1062 */
    TWCFifoConsumerCtrl_t *ctrl = FIFO_CTRL(p);                        /* line 1063 */

    TWCMutexLock(&p->offsetLock);
    while (ctrl->getIndx_le32 == ctrl->allocIndx_le32)
    {
        if (p->settings.getTimeOut == -1)
        {
            retval = TWCCondWait(&p->wakeup, &p->offsetLock, -1);
            if (retval != 0)
            {
                if (p->trace->mask & TWCTraceStd_Error)
                    TWCTracePrintf(p->trace, "Conditional wait failed with error %d at line %d\n", retval, 1078);
                TWCMutexUnlock(&p->offsetLock);
                return -1;
            }
        }
        else if (p->settings.getTimeOut == 0)
        {
            TWCMutexUnlock(&p->offsetLock);
            return -1;
        }
        else if (TWCCondWait(&p->wakeup, &p->offsetLock, p->settings.getTimeOut) != 0)
        {
            if (p->trace->mask & TWCTraceStd_Warn)
                TWCTracePrintf(p->trace, "Conditional wait timed out at line %d\n", 1088);
            TWCMutexUnlock(&p->offsetLock);
            return -1;
        }
    }
    indx = __le32_to_cpu(ctrl->getIndx_le32);
    e->id = indx;
    e->sz = __le32_to_cpu(ctrl->elements[indx].len);
    e->user = p->settings.alloc->OffToAddr(p->settings.alloc, __le32_to_cpu(ctrl->baseOffset_le32) +
                                           __le32_to_cpu(ctrl->elements[indx].offset) + 64);
    ctrl->elements[indx].state = __cpu_to_le32(TWCFifoElementGet);
    indx++;
    ctrl->getIndx_le32 = __cpu_to_le32((indx == p->settings.fifoElements) ? 0 : indx);
    if (memcmp(e->user - 64, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected start of buffer at %d\n", 1118);
    if (memcmp(e->user + e->sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected end of buffer at at %d\n", 1120);
    TWCMutexUnlock(&p->offsetLock);
    return 0;
}

/* line 1129, 0x1000a954: number of elements ready to Get */
static int _TWCFifoAvail(TWCFifo_t *p)
{
    int retval = 0;                                                    /* line 1130 */
    int indx;                                                          /* line 1131 */

    TWCMutexLock(&p->offsetLock);
    for (indx = p->getIndx; indx != p->allocIndx;
         indx = (indx + 1 == p->settings.fifoElements) ? 0 : indx + 1)
        retval++;
    TWCMutexUnlock(&p->offsetLock);
    return retval;
}

/* line 1146, 0x1000aa20: bytes ready to Get */
static int _TWCFifoQueued(TWCFifo_t *p)
{
    int retval = 0;                                                    /* line 1147 */
    int indx;                                                          /* line 1148 */

    TWCMutexLock(&p->offsetLock);
    for (indx = p->getIndx; indx != p->allocIndx;
         indx = (indx + 1 == p->settings.fifoElements) ? 0 : indx + 1)
        retval += p->elements[indx].len;
    TWCMutexUnlock(&p->offsetLock);
    return retval;
}

/* line 1163, 0x1000ab04 */
static int _TWCFifoConsumerAvail(TWCFifo_t *in)
{
    TWCFifoConsumer_t *p = (TWCFifoConsumer_t *)in;                    /* line 1164 */
    int indx;                                                          /* line 1165 */
    int retval;                                                        /* line 1166 */
    TWCFifoConsumerCtrl_t *ctrl = FIFO_CTRL(p);                        /* line 1167 */

    retval = 0;
    TWCMutexLock(&p->offsetLock);
    for (indx = __le32_to_cpu(ctrl->getIndx_le32); indx != __le32_to_cpu(ctrl->allocIndx_le32);
         indx = (indx + 1 == p->settings.fifoElements) ? 0 : indx + 1)
        retval++;
    TWCMutexUnlock(&p->offsetLock);
    return retval;
}

/* line 1184, 0x1000ac44 */
static int _TWCFifoFree(TWCFifo_t *p, TWCFifoElement_t *e)
{
    int indx;                                                          /* line 1185 */
    int tmpOffset;                                                     /* line 1186 */
    int numUnused;                                                     /* line 1187 */

    if (e->id < 0 || e->id >= p->settings.fifoElements)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Corrupt element id=%d\n", e->id);
        return -1;
    }
    if (p->elements[e->id].state != TWCFifoElementGet)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Tried to free element in state %d\n", p->elements[e->id].state);
        return -1;
    }
    numUnused = 0;
    TWCMutexLock(&p->offsetLock);
    p->elements[e->id].state = TWCFifoElementFree;
    if (memcmp(e->user - 64, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected start of buffer at %d\n", 1208);
    if (memcmp(e->user + e->sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected end of buffer at at %d\n", 1210);
    /* retire every FREE element that follows freeIndx, in order */
    for (indx = (p->freeIndx + 1 == p->settings.fifoElements) ? 0 : p->freeIndx + 1;
         p->elements[indx].state == TWCFifoElementFree;
         indx = (indx + 1 == p->settings.fifoElements) ? 0 : indx + 1)
    {
        p->elements[indx].state = TWCFifoElementUnused;
        numUnused++;
        tmpOffset = p->elements[indx].offset + p->elements[indx].alen;
        p->freeOffset = (tmpOffset >= p->settings.fifoLen) ? 0 : tmpOffset;
        p->freeIndx = indx;
    }
    if (numUnused)
        TWCCondSignal(&p->wakeup);
    TWCMutexUnlock(&p->offsetLock);
    if (numUnused && p->settings.onFree)
        p->settings.onFree(p->settings.freeArg, numUnused);
    return 0;
}

/* line 1237, 0x1000b038 */
static int _TWCFifoConsumerFree(TWCFifo_t *in, TWCFifoElement_t *e)
{
    TWCFifoConsumer_t *p = (TWCFifoConsumer_t *)in;                    /* line 1238 */
    int indx;                                                          /* line 1239 */
    int tmpOffset;                                                     /* line 1240 */
    int numUnused;                                                     /* line 1241 */
    TWCFifoConsumerCtrl_t *ctrl = FIFO_CTRL(p);                        /* line 1242 */

    if (e->id < 0 || e->id >= p->settings.fifoElements)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Corrupt element id=%d\n", e->id);
        return -1;
    }
    if (__le32_to_cpu(ctrl->elements[e->id].state) != TWCFifoElementGet)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Tried to free element in state %d\n",
                           __le32_to_cpu(ctrl->elements[e->id].state));
        return -1;
    }
    numUnused = 0;
    TWCMutexLock(&p->offsetLock);
    ctrl->elements[e->id].state = __cpu_to_le32(TWCFifoElementFree);
    if (memcmp(e->user - 64, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected start of buffer at %d\n", 1265);
    if (memcmp(e->user + e->sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected end of buffer at at %d\n", 1267);
    indx = __le32_to_cpu(ctrl->freeIndx_le32) + 1;
    for (indx = (indx == p->settings.fifoElements) ? 0 : indx;
         __le32_to_cpu(ctrl->elements[indx].state) == TWCFifoElementFree;
         indx = (indx + 1 == p->settings.fifoElements) ? 0 : indx + 1)
    {
        ctrl->elements[indx].state = __cpu_to_le32(TWCFifoElementUnused);
        numUnused++;
        tmpOffset = __le32_to_cpu(ctrl->elements[indx].offset) + __le32_to_cpu(ctrl->elements[indx].alen);
        ctrl->freeOffset_le32 = __cpu_to_le32((tmpOffset >= p->settings.fifoLen) ? 0 : tmpOffset);
        ctrl->freeIndx_le32 = __cpu_to_le32(indx);
    }
    if (numUnused)
        TWCCondSignal(&p->wakeup);
    TWCMutexUnlock(&p->offsetLock);
    /* the base FIFO's callback (TWCFifoSetFreeCallback) */
    if (numUnused && p->base.settings.onFree)
        p->base.settings.onFree(p->base.settings.freeArg, numUnused);
    return 0;
}

/* line 1295, 0x1000b4f8: alloc timeout 1 s */
void TWCFifoProducerSetDefaults(TWCFifoProducerSettings_t *settings)
{
    memset(settings, 0, sizeof(TWCFifoProducerSettings_t));
    settings->allocTimeOut = 1000000000;
}

/* line 1301, 0x1000b548: get timeout 1 s */
void TWCFifoConsumerSetDefaults(TWCFifoConsumerSettings_t *settings)
{
    memset(settings, 0, sizeof(TWCFifoConsumerSettings_t));
    settings->getTimeOut = 1000000000;
}

/* line 1307, 0x1000b598 */
TWCFifoProducer_t *TWCFifoProducerCreate(TWCFifoProducer_t *in, TWCFifoProducerSettings_t *settings)
{
    int i;                                                             /* line 1308 */
    unsigned int maxAllocSize;                                         /* line 1309 */
    int totalMem;                                                      /* line 1310 */
    TWCFifoProducer_t *p = in;                                         /* line 1311 */
    TWCFifoCtrl_t *ctrl = NULL;                                        /* line 1312 */
    unsigned char *addr = NULL;                                        /* line 1313 */

    if (p == NULL)
    {
        p = TWCMalloc(sizeof(TWCFifoProducer_t), 1, 1, "TWCFifo.c", 1316);
        if (p == NULL)
            return NULL;
    }
    memset(p, 0, sizeof(TWCFifoProducer_t));
    memcpy(&p->settings, settings, sizeof(p->settings));
    p->freeSelf = (in == NULL);
    if (!_GuardLE)
        _ShuffleGuardValues();
    maxAllocSize = ((p->settings.maxAllocSize + 127) / 128) * 128;

    if (p->settings.needAlloc)
    {
        /* create the shared FIFO: control block, then buffer */
        ctrl = p->settings.alloc->Alloc(p->settings.alloc,
                                        sizeof(TWCFifoCtrl_t) + p->settings.fifoElements * sizeof(TWCFifoElementInfo_t),
                                        64);
        if (ctrl == NULL)
        {
            TWCTracePrintf(NULL, "Insufficient memory for control structure\n");
            if (p->freeSelf)
                TWCFree(p, "TWCFifo.c", 1338);
            return NULL;
        }
        memset(ctrl, 0, sizeof(TWCFifoCtrl_t) + p->settings.fifoElements * sizeof(TWCFifoElementInfo_t));
        p->settings.finfo->offset_le32 = __cpu_to_le32(p->settings.alloc->AddrToOff(p->settings.alloc, ctrl));
        ctrl->id_le32 = p->settings.finfo->id_le32;
        ctrl->numElements_le32 = __cpu_to_le32(p->settings.fifoElements);
        p->settings.fifoLen += p->settings.fifoElements * 128;
        p->settings.fifoLen = ((p->settings.fifoLen + 127) / 128) * 128;
        ctrl->fifoLen_le32 = __cpu_to_le32(p->settings.fifoLen);
        ctrl->fixedAlloc_le32 = __cpu_to_le32(p->settings.fixedAlloc);
        ctrl->maxAllocSize_le32 = __cpu_to_le32(p->settings.maxAllocSize);
        for (i = 0; i < p->settings.fifoElements; i++)
            ctrl->elements[i].state = __cpu_to_le32(TWCFifoElementUnused);
        totalMem = p->settings.fifoLen;
        totalMem += p->settings.fixedAlloc ? 0 : maxAllocSize + 128;
        addr = p->settings.alloc->Alloc(p->settings.alloc, totalMem, 128);
        if (addr == NULL)
        {
            TWCTracePrintf(NULL, "Insufficient memory for FIFO\n");
            goto TWCPFifoCreateCleanup;
        }
        ctrl->baseOffset_le32 = __cpu_to_le32(p->settings.alloc->AddrToOff(p->settings.alloc, addr));
        if ((unsigned int)addr & 127)
        {
            TWCTracePrintf(NULL, "Address %x does not satisfy alignment constraints\n", addr);
            goto TWCPFifoCreateCleanup1;
        }
        memset(addr, 0xA5, totalMem);
        ctrl->allocIndx_le32 = 0;
        ctrl->getIndx_le32 = 0;
        ctrl->freeIndx_le32 = __cpu_to_le32(p->settings.fifoElements - 1);
    }
    else
    {
        /* attach to the FIFO the peer created */
        TWCFifoCtrl_t *ctrl = FIFO_CTRL(p);                            /* line 1388 */
        int match;                                                     /* line 1389 */

        p->settings.fifoLen += p->settings.fifoElements * 128;
        p->settings.fifoLen = ((p->settings.fifoLen + 127) / 128) * 128;
        match = ((unsigned int)p->settings.fifoLen == __le32_to_cpu(ctrl->fifoLen_le32));
        if ((unsigned int)p->settings.fifoElements != __le32_to_cpu(ctrl->numElements_le32))
            match = 0;
        if ((unsigned int)p->settings.fixedAlloc != __le32_to_cpu(ctrl->fixedAlloc_le32))
            match = 0;
        if ((unsigned int)p->settings.maxAllocSize != __le32_to_cpu(ctrl->maxAllocSize_le32))
            match = 0;
        if (!match)
        {
            TWCTracePrintf(NULL, "Producer/consumer parameters do not match\n");
            if (p->freeSelf)
                TWCFree(p, "TWCFifo.c", 1403);
            return NULL;
        }
    }
    p->base.Alloc = _TWCFifoProducerAlloc;
    p->base.Put = _TWCFifoProducerPut;
    p->base.Remain = _TWCFifoProducerRemain;
    p->base.Get = (TWCFifoGet_f)_TWCFifoErrFxn;
    p->base.Free = (TWCFifoFree_f)_TWCFifoErrFxn;
    p->base.Avail = (TWCFifoAvail_f)_TWCFifoErrFxn;
    if (TWCMutexCreate(&p->offsetLock) != 0)
        goto TWCPFifoCreateCleanup1;
    if (TWCCondCreate(&p->wakeup) != 0)
        goto TWCPFifoCreateCleanup1;
    {
        TWCModuleInterface_t modint;                                   /* line 1425 */
        /* initializer copied from .rodata in the original (TWCFifoCreate: 0x10010b78) */
        TWCTraceCallback_t callbacks[1] = {{_TWCFifoProducerDump, "dump", "dump [level] - Dumps FIFO information"}};  /* line 1426 */

        modint.numcallbacks = 1;
        modint.arg = p;
        modint.name = "TWCFifoProducer";
        modint.alias = p->settings.name;
        modint.callbacks = callbacks;
        p->trace = TWCTraceAttachModule(&modint);
        if (p->trace == NULL)
            goto TWCPFifoCreateCleanup1;
    }
    return p;

TWCPFifoCreateCleanup1:
    if (p->settings.needAlloc)
        p->settings.alloc->Free(p->settings.alloc, addr);
TWCPFifoCreateCleanup:
    if (p->settings.needAlloc)
        p->settings.alloc->Free(p->settings.alloc, ctrl);
    if (p->freeSelf)
        TWCFree(p, "TWCFifo.c", 1449);
    return NULL;
}

/* line 1454, 0x1000bd60: mirror of TWCFifoProducerCreate */
TWCFifoConsumer_t *TWCFifoConsumerCreate(TWCFifoConsumer_t *in, TWCFifoConsumerSettings_t *settings)
{
    int i;                                                             /* line 1455 */
    unsigned int maxAllocSize;                                         /* line 1456 */
    int totalMem;                                                      /* line 1457 */
    TWCFifoConsumer_t *p = in;                                         /* line 1458 */
    TWCFifoCtrl_t *ctrl = NULL;                                        /* line 1459 */
    unsigned char *addr = NULL;                                        /* line 1460 */

    if (p == NULL)
    {
        p = TWCMalloc(sizeof(TWCFifoConsumer_t), 1, 1, "TWCFifo.c", 1463);
        if (p == NULL)
            return NULL;
    }
    memset(p, 0, sizeof(TWCFifoConsumer_t));
    memcpy(&p->settings, settings, sizeof(p->settings));
    p->freeSelf = (in == NULL);
    if (!_GuardLE)
        _ShuffleGuardValues();
    maxAllocSize = ((p->settings.maxAllocSize + 127) / 128) * 128;

    if (p->settings.needAlloc)
    {
        ctrl = p->settings.alloc->Alloc(p->settings.alloc,
                                        sizeof(TWCFifoCtrl_t) + p->settings.fifoElements * sizeof(TWCFifoElementInfo_t),
                                        64);
        if (ctrl == NULL)
        {
            TWCTracePrintf(NULL, "Insufficient memory for control structure\n");
            if (p->freeSelf)
                TWCFree(p, "TWCFifo.c", 1485);
            return NULL;
        }
        memset(ctrl, 0, sizeof(TWCFifoCtrl_t) + p->settings.fifoElements * sizeof(TWCFifoElementInfo_t));
        p->settings.finfo->offset_le32 = __cpu_to_le32(p->settings.alloc->AddrToOff(p->settings.alloc, ctrl));
        ctrl->id_le32 = p->settings.finfo->id_le32;
        ctrl->numElements_le32 = __cpu_to_le32(p->settings.fifoElements);
        p->settings.fifoLen += p->settings.fifoElements * 128;
        p->settings.fifoLen = ((p->settings.fifoLen + 127) / 128) * 128;
        ctrl->fifoLen_le32 = __cpu_to_le32(p->settings.fifoLen);
        ctrl->fixedAlloc_le32 = __cpu_to_le32(p->settings.fixedAlloc);
        ctrl->maxAllocSize_le32 = __cpu_to_le32(p->settings.maxAllocSize);
        for (i = 0; i < p->settings.fifoElements; i++)
            ctrl->elements[i].state = __cpu_to_le32(TWCFifoElementUnused);
        totalMem = p->settings.fifoLen;
        totalMem += p->settings.fixedAlloc ? 0 : maxAllocSize + 128;
        addr = p->settings.alloc->Alloc(p->settings.alloc, totalMem, 128);
        if (addr == NULL)
        {
            TWCTracePrintf(NULL, "Insufficient memory for FIFO\n");
            goto TWCCFifoCreateCleanup;
        }
        ctrl->baseOffset_le32 = __cpu_to_le32(p->settings.alloc->AddrToOff(p->settings.alloc, addr));
        if ((unsigned int)addr & 127)
        {
            TWCTracePrintf(NULL, "Address %x does not satisfy alignment constraints\n", addr);
            goto TWCCFifoCreateCleanup1;
        }
        memset(addr, 0xA5, totalMem);
        ctrl->allocIndx_le32 = 0;
        ctrl->getIndx_le32 = 0;
        ctrl->freeIndx_le32 = __cpu_to_le32(p->settings.fifoElements - 1);
    }
    else
    {
        TWCFifoCtrl_t *ctrl = FIFO_CTRL(p);                            /* line 1535 */
        int match;                                                     /* line 1536 */

        p->settings.fifoLen += p->settings.fifoElements * 128;
        p->settings.fifoLen = ((p->settings.fifoLen + 127) / 128) * 128;
        match = ((unsigned int)p->settings.fifoLen == __le32_to_cpu(ctrl->fifoLen_le32));
        if ((unsigned int)p->settings.fifoElements != __le32_to_cpu(ctrl->numElements_le32))
            match = 0;
        if ((unsigned int)p->settings.fixedAlloc != __le32_to_cpu(ctrl->fixedAlloc_le32))
            match = 0;
        if ((unsigned int)p->settings.maxAllocSize != __le32_to_cpu(ctrl->maxAllocSize_le32))
            match = 0;
        if (!match)
        {
            TWCTracePrintf(NULL, "Producer/consumer parameters do not match\n");
            if (p->freeSelf)
                TWCFree(p, "TWCFifo.c", 1550);
            return NULL;
        }
    }
    p->base.Get = _TWCFifoConsumerGet;
    p->base.Free = _TWCFifoConsumerFree;
    p->base.Avail = _TWCFifoConsumerAvail;
    p->base.Alloc = (TWCFifoAlloc_f)_TWCFifoErrFxn;
    p->base.Put = (TWCFifoPut_f)_TWCFifoErrFxn;
    p->base.Remain = (TWCFifoRemain_f)_TWCFifoErrFxn;
    if (TWCMutexCreate(&p->offsetLock) != 0)
        goto TWCCFifoCreateCleanup1;
    if (TWCCondCreate(&p->wakeup) != 0)
        goto TWCCFifoCreateCleanup1;
    {
        TWCModuleInterface_t modint;                                   /* line 1572 */
        /* initializer copied from .rodata in the original (TWCFifoCreate: 0x10010b78) */
        TWCTraceCallback_t callbacks[1] = {{_TWCFifoConsumerDump, "dump", "dump [level] - Dumps FIFO information"}};  /* line 1573 */

        modint.numcallbacks = 1;
        modint.arg = p;
        modint.name = "TWCFifoConsumer";
        modint.alias = p->settings.name;
        modint.callbacks = callbacks;
        p->trace = TWCTraceAttachModule(&modint);
        if (p->trace == NULL)
            goto TWCCFifoCreateCleanup1;
    }
    return p;

TWCCFifoCreateCleanup1:
    if (p->settings.needAlloc)
        p->settings.alloc->Free(p->settings.alloc, addr);
TWCCFifoCreateCleanup:
    if (p->settings.needAlloc)
        p->settings.alloc->Free(p->settings.alloc, ctrl);
    if (p->freeSelf)
        TWCFree(p, "TWCFifo.c", 1596);
    return NULL;
}

/* line 1601, 0x1000c528: the methods a half-FIFO does not implement */
static int _TWCFifoErrFxn(void)
{
    return -1;
}
