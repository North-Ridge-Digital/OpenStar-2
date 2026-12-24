/*
 * TWCFifo.c - element FIFOs of the TWC common library, encoder (MISTRAL) revision.
 *
 * Reconstructed from TWCEncServer (.text 0x100047bc-0x100089e8; the encoder TWCDM6467Server
 * carries the same code 0x2208 lower), an optimised build without DWARF: names are from
 * .symtab, from the decoder revision (davinci/common/TWCFifo.c, DWARF) and from the
 * DM6467-side DWARF of the same library (decomp_native/davinci-arm/dsp/TWCEncode/types.h:
 * TWCFifo_t 0x98, producer 0xdc, consumer 0xd8). Line numbers quoted in messages and in
 * TWCMalloc/TWCFree calls are the original __LINE__ values. Each function names its address;
 * "dec" points at the decoder counterpart, "enc:" marks what differs from it.
 *
 * Model (as in the decoder). A FIFO is a ring of fifoElements element descriptors
 * (TWCFifoElementInfo_t) over a byte buffer. A writer Alloc()s an element, fills e->user and
 * Put()s it; a reader Get()s the oldest Put element and Free()s it. Elements are carved in
 * 128-byte units: asz = (sz + 255) & ~127, the payload plus a 64-byte guard
 * (_TWCFIFOGUARDVAL, 16 x 0xDEADBEEF) before and after; Put/Get/Free check the guards
 * ("Memory corrupt detected ..."). The buffer is fifoLen + 128 * fifoElements rounded up to
 * 128, plus, for variable-size FIFOs, one maximum element + 128 of slack: an element never
 * wraps, it may run past fifoLen into the slack and the next one starts at 0. Freed elements
 * are retired in order only.
 *
 * Local FIFO (TWCFifoCreate, one process), enc: rewritten bookkeeping. Separate allocIndx
 * and putIndx (Alloc and Put advance them), getIndx, freeIndx (the next element to retire),
 * flags fifoFull (no free descriptor or no room) and dataAvail (putIndx is ahead of
 * getIndx). For fixed-size FIFOs Alloc advances allocOffset itself and several Allocs may
 * precede the Puts (needPut stays 0); for variable-size FIFOs Put advances allocOffset and
 * an Alloc must be followed by its Put.
 *
 * Shared FIFO (TWCFifoProducerCreate / TWCFifoConsumerCreate), the two halves of a FIFO
 * shared with the DM6467: the control block (TWCFifoCtrl_t: 0x180 bytes + 16 per element)
 * and the buffer are carved from the IPC window (enc: both 128-aligned) by the side with
 * needAlloc; its offset goes to the TWCFifoInfo_t entry (finfo->offset_le32), the other
 * side attaches by offset and checks fifoLen, fifoElements, fixedAlloc and maxAllocSize.
 * All shared fields are little-endian (_ShuffleGuardValues swaps the guard pattern once so
 * both CPUs see the same bytes). Producer: Alloc/Put/Remain; consumer: Get/Free/Avail; the
 * rest return -1 (_TWCFifoErrFxn). Empty ring: getIndx == allocIndx; full: allocIndx ==
 * freeIndx (freeIndx is the last retired element, initially fifoElements - 1). enc: a fixed
 * FIFO takes any Alloc size up to maxAllocSize (and allocates maxAllocSize), a too large
 * Alloc fails; the consumer polls (one TWCSleep of getTimeOut, then gives up) since the
 * producer is on the other CPU and cannot signal this process's condition.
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
#include "TWCTime.h"

/* INFERRED helpers that the original repeats in place: always inlined so that the call
 * structure stays that of the original functions */
#define INLINE_HELPER static inline __attribute__((always_inline))

/* .data 0x10050130: 64-byte guard written before and after every element */
static unsigned int _TWCFIFOGUARDVAL[16] = {
    0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF,
    0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF,
};
static unsigned int _GuardLE;           /* .bss 0x10109d68: _TWCFIFOGUARDVAL already little-endian */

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

/* next ring index */
#define NEXT_INDX(i, n) (((i) + 1 == (n)) ? 0 : (i) + 1)

/* the shared control block of a producer/consumer, from its TWCFifoInfo_t entry */
#define FIFO_CTRL(p) ((TWCFifoCtrl_t *)(p)->settings.alloc->OffToAddr((p)->settings.alloc, \
                                                     __le32_to_cpu((p)->settings.finfo->offset_le32)))

/* 0x100048a8 (dec 0x1000706c); external linkage (.symtab: T) */
void _ShuffleGuardValues(void)
{
    unsigned int *buf = _TWCFIFOGUARDVAL;
    int i;

    for (i = 0; i < 16; i++)
        buf[i] = __cpu_to_le32(buf[i]);
    _GuardLE = 1;
}

/* 0x100061c0 (dec 0x100071b0): hex dump to stdout, 16 bytes per line */
void TWCDumpMem(unsigned char *addr, int len)
{
    int i = 0;

    while (i < len)
    {
        int tmp;

        printf("%08x: ", (unsigned int)addr);
        for (tmp = 0; tmp < 16 && i < len; tmp++, i++)
            printf("%02x ", *addr++);
        printf("\n");
    }
}

/* 0x100048f4 (dec 0x10007284): process-local FIFO */
TWCFifo_t *TWCFifoCreate(TWCFifo_t *in, TWCFifoSettings_t *settings)
{
    TWCFifo_t *p = in;
    int i;
    int totalMem;
    const char *name;

    if (p == NULL)
    {
        p = TWCMalloc(sizeof(TWCFifo_t), 1, 1, "TWCFifo.c", 111);
        if (p == NULL)
            return NULL;
    }
    memset(p, 0, sizeof(TWCFifo_t));
    memcpy(&p->settings, settings, sizeof(p->settings));
    p->freeSelf = (in == NULL);

    p->elements = TWCMalloc(p->settings.fifoElements * sizeof(TWCFifoElementInfo_t), 1, 1, "TWCFifo.c", 119);
    if (p->elements == NULL)
    {
        if (p->freeSelf)
            TWCFree(p, "TWCFifo.c", 122);
        return NULL;
    }
    memset(p->elements, 0, p->settings.fifoElements * sizeof(TWCFifoElementInfo_t));
    for (i = 0; i < p->settings.fifoElements; i++)
        p->elements[i].state = TWCFifoElementUnused;

    if (TWCMutexCreate(&p->offsetLock) != 0)
        goto TWCFifoCreateCleanup;                  /* INFERRED label name */
    name = settings->name ? settings->name : "TWCFifoCreate";
    if (TWCCondCreateNamed(&p->wakeup, name) != 0)  /* enc: named condition */
        goto TWCFifoCreateCleanup;
    {
        TWCModuleInterface_t modint;
        TWCTraceCallback_t callbacks[1] = {{_TWCFifoDump, "dump", "dump [level] - Dumps FIFO information"}};

        modint.arg = p;
        modint.name = "TWCFifo";
        modint.alias = p->settings.name;
        modint.callbacks = callbacks;
        modint.numcallbacks = 1;
        p->trace = TWCTraceAttachModule(&modint);
        if (p->trace == NULL)
            goto TWCFifoCreateCleanup;
    }
    /* enc: new warning */
    if ((p->settings.maxAllocSize & 127) && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Warning: element size of %d is not a multiple of cache line size %d\n",
                       p->settings.maxAllocSize, 128);

    p->settings.fifoLen = ((p->settings.fifoLen + 127 + p->settings.fifoElements * 128) / 128) * 128;
    totalMem = p->settings.fifoLen;
    if (!p->settings.fixedAlloc)
        totalMem += ((p->settings.maxAllocSize + 127) / 128) * 128 + 128;
    p->baseAddr = TWCMalloc(totalMem, 1, 128, "TWCFifo.c", 172);
    if (p->baseAddr == NULL)
        goto TWCFifoCreateCleanup;
    p->basePhyAddr = NULL;
    if ((unsigned int)p->baseAddr & 127)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Address %x does not satisfy alignment constraints\n", p->baseAddr);
        TWCFree((void *)p->baseAddr, "TWCFifo.c", 219);
        goto TWCFifoCreateCleanup;
    }
    memset((void *)p->baseAddr, 0xA5, totalMem);

    p->Alloc = _TWCFifoAlloc;
    p->Put = _TWCFifoPut;
    p->Get = _TWCFifoGet;
    p->Free = _TWCFifoFree;
    p->Avail = _TWCFifoAvail;
    p->Queued = _TWCFifoQueued;
    p->Remain = _TWCFifoRemain;
    p->allocIndx = 0;
    p->putIndx = 0;
    p->getIndx = 0;
    p->freeIndx = 0;
    p->fifoFull = 0;
    p->dataAvail = 0;
    return p;

TWCFifoCreateCleanup:
    /* the mutex, condition and trace module are not released (as in the original) */
    TWCFree(p->elements, "TWCFifo.c", 224);
    if (p->freeSelf)
        TWCFree(p, "TWCFifo.c", 225);
    return NULL;
}

/* 0x10006160 (dec 0x10007750): the shared control block and buffer stay */
void TWCFifoProducerDestroy(TWCFifoProducer_t *p)
{
    TWCTraceDetachModule(p->trace);
    TWCMutexDestroy(&p->offsetLock);
    TWCCondDestroy(&p->wakeup);
    if (p->freeSelf)
        TWCFree(p, "TWCFifo.c", 238);
}

/* 0x10006100 (dec 0x100077d4) */
void TWCFifoConsumerDestroy(TWCFifoConsumer_t *p)
{
    TWCTraceDetachModule(p->trace);
    TWCMutexDestroy(&p->offsetLock);
    TWCCondDestroy(&p->wakeup);
    if (p->freeSelf)
        TWCFree(p, "TWCFifo.c", 250);
}

/* 0x10005ff8 (dec 0x10007858) */
void TWCFifoDestroy(TWCFifo_t *p)
{
    int indx;

    TWCMutexLock(&p->offsetLock);
    indx = p->freeIndx + 1;
    TWCMutexUnlock(&p->offsetLock);
    if (indx == p->settings.fifoElements)
        indx = 0;
    /* the decoder's emptiness test, kept although freeIndx now means "next to retire" */
    if ((p->needPut || p->allocIndx != indx) && p->trace->mask)
        TWCTracePrintf(p->trace, "%s FIFO is not empty on destruction\n", p->settings.name);
    TWCFree((void *)p->baseAddr, "TWCFifo.c", 278);
    TWCTraceDetachModule(p->trace);
    TWCMutexDestroy(&p->offsetLock);
    TWCCondDestroy(&p->wakeup);
    TWCFree(p->elements, "TWCFifo.c", 287);
    if (p->freeSelf)
        TWCFree(p, "TWCFifo.c", 289);
}

/* 0x10004864 (dec 0x100079d0): timeouts 1 s */
void TWCFifoSetDefaults(TWCFifoSettings_t *settings)
{
    memset(settings, 0, sizeof(TWCFifoSettings_t));
    settings->allocTimeOut = 1000000000;
    settings->getTimeOut = 1000000000;
}

/* 0x100047bc (dec 0x10007a30) */
int TWCFifoSetPutCallback(TWCFifo_t *t, TWCFifoCallback fxn, void *arg)
{
    t->settings.onPut = fxn;
    t->settings.putArg = arg;
    return 0;
}

/* 0x100047cc (dec 0x10007a78) */
int TWCFifoSetFreeCallback(TWCFifo_t *t, TWCFifoCallback fxn, void *arg)
{
    t->settings.onFree = fxn;
    t->settings.freeArg = arg;
    return 0;
}

/* one element line of the "dump 2" listing */
INLINE_HELPER void _TWCFifoDumpElement(TWCModuleTrace_t *trace, int i, int state, int offset, int len)
{
    switch (state)
    {
    case TWCFifoElementUnused:
        TWCTracePrintf(trace, "element[%3d]          UNUSED\n", i);
        break;
    case TWCFifoElementAlloc:
        TWCTracePrintf(trace, "element[%3d]          ALLOC:%8d:%8d\n", i, offset, len);
        break;
    case TWCFifoElementPut:
        TWCTracePrintf(trace, "element[%3d]          PUT  :%8d:%8d\n", i, offset, len);
        break;
    case TWCFifoElementGet:
        TWCTracePrintf(trace, "element[%3d]          GET  :%8d:%8d\n", i, offset, len);
        break;
    case TWCFifoElementFree:
        TWCTracePrintf(trace, "element[%3d]          FREE :%8d:%8d\n", i, offset, len);
        break;
    default:
        TWCTracePrintf(trace, "element[%3d]          BAD? :%8d:%8d\n", i, offset, len);
        break;
    }
}

/*
 * 0x10005084 (dec 0x10007ac0): console "dump [level]" of a local FIFO. enc: level 1 prints
 * the bytes in use ("used/free", sum of alen over the elements not UNUSED), level 2 and up
 * the element list; remain/avail/queued at every level.
 */
static void _TWCFifoDump(void *val, const char *arg)
{
    TWCFifo_t *p = val;
    int level = 1;
    int i;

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
        for (i = 0; i < p->settings.fifoElements; i++)
            _TWCFifoDumpElement(p->trace, i, p->elements[i].state, p->elements[i].offset, p->elements[i].len);
    }
    else
    {
        int used = 0;

        for (i = 0; i < p->settings.fifoElements; i++)
        {
            if (p->elements[i].state != TWCFifoElementUnused)
                used += p->elements[i].alen;
        }
        TWCTracePrintf(p->trace, "used/free             %d:%d\n", used, p->settings.fifoLen - used);
    }
    TWCTracePrintf(p->trace, "remain                %d\n", _TWCFifoRemain(p));
    TWCTracePrintf(p->trace, "avail                 %d\n", _TWCFifoAvail(p));
    TWCTracePrintf(p->trace, "queued                %d\n", _TWCFifoQueued(p));
}

/* the indices of a shared FIFO (first lines of the producer and consumer dumps) */
INLINE_HELPER void _TWCFifoDumpShared(TWCModuleTrace_t *trace, volatile TWCFifoCtrl_t *ctrl,
                                      int fifoLen, int fifoElements)
{
    TWCTracePrintf(trace, "fifoLen               %d\n", fifoLen);
    TWCTracePrintf(trace, "fifoElements          %d\n", fifoElements);
    TWCTracePrintf(trace, "allocIndx             %d\n", __le32_to_cpu(ctrl->allocIndx_le32));
    TWCTracePrintf(trace, "getIndx               %d\n", __le32_to_cpu(ctrl->getIndx_le32));
    TWCTracePrintf(trace, "freeIndx              %d\n", __le32_to_cpu(ctrl->freeIndx_le32));
    TWCTracePrintf(trace, "allocOffset           %d\n", __le32_to_cpu(ctrl->allocOffset_le32));
    TWCTracePrintf(trace, "freeOffset            %d\n", __le32_to_cpu(ctrl->freeOffset_le32));
}

/* used bytes (level 1) or element list (level 2+) of a shared FIFO */
INLINE_HELPER void _TWCFifoDumpSharedElements(TWCModuleTrace_t *trace, volatile TWCFifoCtrl_t *ctrl,
                                              int fifoLen, int fifoElements, int level)
{
    int i;

    if (level > 1)
    {
        for (i = 0; i < fifoElements; i++)
            _TWCFifoDumpElement(trace, i, __le32_to_cpu(ctrl->elements[i].state),
                                __le32_to_cpu(ctrl->elements[i].offset), __le32_to_cpu(ctrl->elements[i].len));
    }
    else
    {
        int used = 0;

        for (i = 0; i < fifoElements; i++)
        {
            if (__le32_to_cpu(ctrl->elements[i].state) != TWCFifoElementUnused)
                used += __le32_to_cpu(ctrl->elements[i].alen);
        }
        TWCTracePrintf(trace, "used/free             %d:%d\n", used, fifoLen - used);
    }
}

/* 0x10008470 (dec 0x10007fc4) */
static void _TWCFifoConsumerDump(void *val, const char *arg)
{
    TWCFifoConsumer_t *p = val;
    int level = 1;
    volatile TWCFifoCtrl_t *ctrl;

    sscanf(arg, "%d", &level);
    if (level == 0)
        return;
    ctrl = FIFO_CTRL(p);
    _TWCFifoDumpShared(p->trace, ctrl, p->settings.fifoLen, p->settings.fifoElements);
    TWCTracePrintf(p->trace, "getTimeout            %f s\n", p->settings.getTimeOut / 1e9);
    _TWCFifoDumpSharedElements(p->trace, ctrl, p->settings.fifoLen, p->settings.fifoElements, level);
    TWCTracePrintf(p->trace, "avail                 %d\n", _TWCFifoConsumerAvail(&p->base));   /* enc */
}

/* 0x10007ef8 (dec 0x100084f8) */
static void _TWCFifoProducerDump(void *val, const char *arg)
{
    TWCFifoProducer_t *p = val;
    int level = 1;
    volatile TWCFifoCtrl_t *ctrl;

    sscanf(arg, "%d", &level);
    if (level == 0)
        return;
    ctrl = FIFO_CTRL(p);
    _TWCFifoDumpShared(p->trace, ctrl, p->settings.fifoLen, p->settings.fifoElements);
    TWCTracePrintf(p->trace, "allocTimeout          %f s\n", p->settings.allocTimeOut / 1e9);
    _TWCFifoDumpSharedElements(p->trace, ctrl, p->settings.fifoLen, p->settings.fifoElements, level);
    TWCTracePrintf(p->trace, "remain                %d\n", _TWCFifoProducerRemain(&p->base));  /* enc */
}

/* 0x10005004 (dec 0x10008a2c): free descriptors; enc: from the indices and fifoFull */
static int _TWCFifoRemain(TWCFifo_t *p)
{
    int retval = 0;

    TWCMutexLock(&p->offsetLock);
    if (!p->fifoFull)
    {
        if (p->allocIndx >= p->freeIndx)
            retval = p->settings.fifoElements - (p->allocIndx - p->freeIndx);
        else
            retval = p->freeIndx - p->allocIndx;
    }
    TWCMutexUnlock(&p->offsetLock);
    return retval;
}

/* 0x10004efc (dec 0x10008af8) */
static int _TWCFifoProducerRemain(TWCFifo_t *in)
{
    TWCFifoProducer_t *p = (TWCFifoProducer_t *)in;
    int indx;
    volatile TWCFifoCtrl_t *ctrl = FIFO_CTRL(p);
    int retval = 0;

    TWCMutexLock(&p->offsetLock);
    for (indx = __le32_to_cpu(ctrl->allocIndx_le32); indx != (int)__le32_to_cpu(ctrl->freeIndx_le32);
         indx = NEXT_INDX(indx, p->settings.fifoElements))
        retval++;
    TWCMutexUnlock(&p->offsetLock);
    return retval;
}

/*
 * 0x10005cb8 (dec 0x10008c38). enc: fixed-size FIFOs accept any size up to maxAllocSize
 * (warning on TWCTraceStd_Warn) and allocate maxAllocSize; fifoFull is set when the ring or
 * the buffer runs full; fixed FIFOs advance allocOffset here and do not require a Put
 * before the next Alloc.
 */
static int _TWCFifoAlloc(TWCFifo_t *p, TWCFifoElement_t *e, int sz)
{
    int asz;
    int retval;
    int tmpOffset;
    int esz;

    if (p->needPut)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "A put is required before next alloc\n");
        return -1;
    }
    if (sz > p->settings.maxAllocSize)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Cannot allocate element size %d. Maximum size is %d\n",
                           sz, p->settings.maxAllocSize);
        return -1;
    }
    if (p->settings.fixedAlloc && sz != p->settings.maxAllocSize && (p->trace->mask & TWCTraceStd_Warn))
        TWCTracePrintf(p->trace, "Allocating element of %d on FIFO with fixed size %d\n",
                       sz, p->settings.maxAllocSize);
    esz = p->settings.fixedAlloc ? p->settings.maxAllocSize : sz;
    asz = (esz + 255) & ~127;

    TWCMutexLock(&p->offsetLock);
    for (;;)
    {
        if (p->allocIndx != p->freeIndx || !p->fifoFull)
        {
            tmpOffset = p->allocOffset + asz;
            if (p->allocOffset >= p->freeOffset)
            {
                /* room up to the end (and the slack); the next element starts at 0 */
                if (tmpOffset >= p->settings.fifoLen)
                    tmpOffset = 0;
                if (tmpOffset == p->freeOffset)
                    p->fifoFull = 1;
                break;
            }
            if (tmpOffset <= p->freeOffset)
            {
                if (tmpOffset == p->freeOffset)
                    p->fifoFull = 1;
                break;
            }
            p->fifoFull = 1;            /* does not fit before the free point */
        }
        if (p->settings.allocTimeOut == -1)
        {
            retval = TWCCondWait(&p->wakeup, &p->offsetLock, -1);
            if (retval != 0)
            {
                if (p->trace->mask & TWCTraceStd_Error)
                    TWCTracePrintf(p->trace, "Conditional wait failed with error %d at line %d\n", retval, 655);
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
                TWCTracePrintf(p->trace, "Conditional wait timed out at line %d\n", 665);
            TWCMutexUnlock(&p->offsetLock);
            return -1;
        }
    }
    e->user = (unsigned char *)p->baseAddr + p->allocOffset;
    memcpy(e->user, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL));
    e->user += 64;
    memcpy(e->user + sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL));
    e->sz = sz;
    e->id = p->allocIndx;
    p->elements[e->id].len = sz;
    p->elements[e->id].alen = asz;
    p->elements[e->id].state = TWCFifoElementAlloc;
    p->elements[e->id].offset = p->allocOffset;
    p->allocIndx = (p->allocIndx + 1 < p->settings.fifoElements) ? p->allocIndx + 1 : 0;
    if (p->allocIndx == p->freeIndx)
        p->fifoFull = 1;
    if (p->settings.fixedAlloc)
        p->allocOffset = tmpOffset;
    p->needPut = !p->settings.fixedAlloc;
    TWCMutexUnlock(&p->offsetLock);
    return 0;
}

/*
 * 0x10007aac (dec 0x100090f4): Alloc on the shared control block; reports with printf.
 * allocIndx/allocOffset only move on Put.
 */
static int _TWCFifoProducerAlloc(TWCFifo_t *in, TWCFifoElement_t *e, int sz)
{
    TWCFifoProducer_t *p = (TWCFifoProducer_t *)in;
    int asz;
    int retval;
    int esz;
    volatile TWCFifoCtrl_t *ctrl;
    unsigned int allocOffset_le32;
    unsigned int freeOffset_le32;

    if (p->needPut)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Multiple allocs called with no put\n");
        return -1;
    }
    if (p->settings.fixedAlloc)
    {
        /* enc: smaller sizes are accepted, the element is maxAllocSize */
        if (sz > p->settings.maxAllocSize)
        {
            if (p->trace->mask & TWCTraceStd_Error)
                printf("Cannot allocate element size of %d on FIFO with fixed size %d\n", sz, p->settings.maxAllocSize);
            return -1;
        }
        if (sz != p->settings.maxAllocSize && (p->trace->mask & TWCTraceStd_Warn))
            printf("Allocating element of %d on FIFO with fixed size %d\n", sz, p->settings.maxAllocSize);
        esz = p->settings.maxAllocSize;
    }
    else
    {
        if (sz > p->settings.maxAllocSize)
        {
            /* enc: fails (the decoder clamped) */
            if (p->trace->mask & TWCTraceStd_Error)
                printf("Cannot allocate a buffer larger than maximum size.\n");
            return -1;
        }
        esz = sz;
    }
    asz = (esz + 255) & ~127;

    TWCMutexLock(&p->offsetLock);
    ctrl = FIFO_CTRL(p);
    for (;;)
    {
        if (ctrl->allocIndx_le32 != ctrl->freeIndx_le32)
        {
            unsigned int allocOffset;
            unsigned int freeOffset;

            allocOffset_le32 = ctrl->allocOffset_le32;
            freeOffset_le32 = ctrl->freeOffset_le32;
            allocOffset = __le32_to_cpu(allocOffset_le32);
            freeOffset = __le32_to_cpu(freeOffset_le32);
            /* at the end of the buffer it may only wrap when the reader is not at offset 0;
             * otherwise the element must end before the free point */
            if (!(allocOffset > freeOffset && (int)(allocOffset + asz) >= p->settings.fifoLen &&
                  freeOffset_le32 == 0) &&
                !(freeOffset > allocOffset && freeOffset <= allocOffset + asz))
                break;
        }
        if (p->settings.allocTimeOut == -1)
        {
            retval = TWCCondWait(&p->wakeup, &p->offsetLock, -1);
            if (retval != 0)
            {
                if (p->trace->mask & TWCTraceStd_Error)
                    printf("Conditional wait failed with error %d at line %d\n", retval, 859);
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
                printf("Conditional wait timed out at line %d\n", 871);
            TWCMutexUnlock(&p->offsetLock);
            return -1;
        }
    }
    e->user = p->settings.alloc->OffToAddr(p->settings.alloc,
                                           __le32_to_cpu(allocOffset_le32) + __le32_to_cpu(ctrl->baseOffset_le32));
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

/*
 * 0x10005984 (dec 0x10009688). enc: Put commits elements in putIndx order (on fixed FIFOs
 * several elements may be Alloc'ed ahead), advances putOffset and, for variable-size FIFOs,
 * allocOffset; sets dataAvail.
 */
static int _TWCFifoPut(TWCFifo_t *p, TWCFifoElement_t *e, int sz)
{
    int tmpOffset = 0;
    int asz;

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
    if (memcmp(e->user - 64, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected start of buffer at %d\n", 981);
    if (memcmp(e->user + e->sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected end of buffer at %d\n", 983);
    if (sz != e->sz)
        memcpy(e->user + sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL));
    if (p->settings.fixedAlloc)
    {
        asz = (p->settings.maxAllocSize + 255) & ~127;
    }
    else
    {
        asz = (sz + 255) & ~127;
        tmpOffset = (p->allocOffset + asz < p->settings.fifoLen) ? p->allocOffset + asz : 0;
    }

    if (e->id != p->putIndx)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Corrupt element information.  Expected id %d but got %d\n",
                           p->putIndx, e->id);
        return -1;
    }
    if (asz > p->elements[e->id].alen || sz > p->elements[e->id].len)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Maximum size exceeded. Max. is %d but got %d\n",
                           p->elements[e->id].len, sz);
        return -1;
    }
    TWCMutexLock(&p->offsetLock);
    if (p->settings.fixedAlloc)
        tmpOffset = p->allocOffset;     /* already advanced by Alloc */
    p->allocOffset = tmpOffset;
    p->elements[p->putIndx].len = sz;
    p->elements[p->putIndx].alen = asz;
    p->elements[p->putIndx].state = TWCFifoElementPut;
    p->putIndx = (p->putIndx + 1 < p->settings.fifoElements) ? p->putIndx + 1 : 0;
    p->putOffset = (p->putOffset + asz < p->settings.fifoLen) ? p->putOffset + asz : 0;
    p->dataAvail = 1;
    TWCCondSignal(&p->wakeup);
    TWCMutexUnlock(&p->offsetLock);
    p->needPut = 0;
    if (p->settings.onPut)
        p->settings.onPut(p->settings.putArg, 1);
    return 0;
}

/* 0x100075f4 (dec 0x10009bec) */
static int _TWCFifoProducerPut(TWCFifo_t *in, TWCFifoElement_t *e, int sz)
{
    TWCFifoProducer_t *p = (TWCFifoProducer_t *)in;
    int indx;
    unsigned int tmpOffset;
    unsigned int asz;
    int aindx;
    volatile TWCFifoCtrl_t *ctrl;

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
    /* enc: only a too large size is reported (cannot happen after the clamp above) */
    if (p->settings.fixedAlloc && sz > p->settings.maxAllocSize)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Cannot commit element size of %d on FIFO with fixed size %d\n", sz, p->settings.maxAllocSize);
        sz = p->settings.maxAllocSize;
    }
    /* not gated by the trace mask */
    if (memcmp(e->user - 64, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0)
        printf("Memory corrupt detected start of buffer at %d\n", 1124);
    if (memcmp(e->user + e->sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0)
        printf("Memory corrupt detected end of buffer at %d\n", 1126);
    if (sz != e->sz)
        memcpy(e->user + sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL));
    /* enc: a fixed element keeps its full size */
    asz = ((p->settings.fixedAlloc ? p->settings.maxAllocSize : sz) + 255) & ~127;

    ctrl = FIFO_CTRL(p);
    if (!p->needPut)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Cannot call put without matching alloc\n");
        return -1;
    }
    aindx = __le32_to_cpu(ctrl->allocIndx_le32);
    if (e->id != aindx)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Corrupt element information.  Expected id %d but got %d\n", aindx, e->id);
        return -1;
    }
    if (asz > __le32_to_cpu(ctrl->elements[aindx].alen) ||
        (unsigned int)sz > __le32_to_cpu(ctrl->elements[aindx].len))
    {
        if (p->trace->mask & TWCTraceStd_Error)
            printf("Maximum size exceeded. Max. is %d but got %d\n", __le32_to_cpu(ctrl->elements[aindx].len), sz);
        return -1;
    }
    TWCMutexLock(&p->offsetLock);
    tmpOffset = __le32_to_cpu(ctrl->allocOffset_le32) + asz;
    if ((int)tmpOffset >= p->settings.fifoLen)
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

/* 0x10005730 (dec 0x1000a174): enc: waits on putIndx/dataAvail, clears dataAvail */
static int _TWCFifoGet(TWCFifo_t *p, TWCFifoElement_t *e)
{
    int indx;
    int retval;

    TWCMutexLock(&p->offsetLock);
    while (p->getIndx == p->putIndx && !p->dataAvail)
    {
        if (p->settings.getTimeOut == -1)
        {
            retval = TWCCondWait(&p->wakeup, &p->offsetLock, -1);
            if (retval != 0)
            {
                if (p->trace->mask & TWCTraceStd_Error)
                    TWCTracePrintf(p->trace, "Conditional wait failed with error %d at line %d\n", retval, 1206);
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
                TWCTracePrintf(p->trace, "Conditional wait timed out at line %d\n", 1216);
            TWCMutexUnlock(&p->offsetLock);
            return -1;
        }
    }
    indx = p->getIndx;
    e->id = indx;
    e->sz = p->elements[indx].len;
    e->user = (unsigned char *)p->baseAddr + 64 + p->elements[indx].offset;
    p->elements[indx].state = TWCFifoElementGet;
    p->getIndx = NEXT_INDX(indx, p->settings.fifoElements);
    if (p->getIndx == p->putIndx)
        p->dataAvail = 0;
    if (memcmp(e->user - 64, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected start of buffer at %d\n", 1251);
    if (memcmp(e->user + e->sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected end of buffer at %d\n", 1253);
    TWCMutexUnlock(&p->offsetLock);
    return 0;
}

/*
 * 0x100072c4 (dec 0x1000a4fc). enc: with a finite getTimeOut the empty FIFO is polled: the
 * lock is dropped, TWCSleep(getTimeOut), one more look, then "timed out" (the producer is
 * the DM6467 and never signals this process's condition).
 */
static int _TWCFifoConsumerGet(TWCFifo_t *in, TWCFifoElement_t *e)
{
    TWCFifoConsumer_t *p = (TWCFifoConsumer_t *)in;
    int indx;
    int retval;
    int slept = 0;
    volatile TWCFifoCtrl_t *ctrl = FIFO_CTRL(p);

    TWCMutexLock(&p->offsetLock);
    while (ctrl->getIndx_le32 == ctrl->allocIndx_le32)
    {
        if (p->settings.getTimeOut == -1)
        {
            retval = TWCCondWait(&p->wakeup, &p->offsetLock, -1);
            if (retval != 0)
            {
                if (p->trace->mask & TWCTraceStd_Error)
                    TWCTracePrintf(p->trace, "Conditional wait failed with error %d at line %d\n", retval, 1281);
                TWCMutexUnlock(&p->offsetLock);
                return -1;
            }
        }
        else if (p->settings.getTimeOut == 0)
        {
            TWCMutexUnlock(&p->offsetLock);
            return -1;
        }
        else
        {
            TWCMutexUnlock(&p->offsetLock);
            if (slept)
            {
                if (p->trace->mask & TWCTraceStd_Warn)
                    TWCTracePrintf(p->trace, "Conditional wait timed out at line %d\n", 1292);
                return -1;
            }
            slept = 1;
            TWCSleep(p->settings.getTimeOut);
            TWCMutexLock(&p->offsetLock);
        }
    }
    indx = __le32_to_cpu(ctrl->getIndx_le32);
    e->id = indx;
    e->sz = __le32_to_cpu(ctrl->elements[indx].len);
    e->user = p->settings.alloc->OffToAddr(p->settings.alloc, __le32_to_cpu(ctrl->elements[indx].offset) +
                                           __le32_to_cpu(ctrl->baseOffset_le32) + 64);
    ctrl->elements[indx].state = __cpu_to_le32(TWCFifoElementGet);
    ctrl->getIndx_le32 = __cpu_to_le32(NEXT_INDX(indx, p->settings.fifoElements));
    if (memcmp(e->user - 64, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected start of buffer at %d\n", 1334);
    if (memcmp(e->user + e->sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected end of buffer at %d\n", 1336);
    TWCMutexUnlock(&p->offsetLock);
    return 0;
}

/* 0x10004e7c (dec 0x1000a954): elements ready to Get; enc: from the indices and dataAvail */
static int _TWCFifoAvail(TWCFifo_t *p)
{
    int retval = 0;

    TWCMutexLock(&p->offsetLock);
    if (p->dataAvail)
    {
        if (p->getIndx >= p->putIndx)
            retval = p->settings.fifoElements - (p->getIndx - p->putIndx);
        else
            retval = p->putIndx - p->getIndx;
    }
    TWCMutexUnlock(&p->offsetLock);
    return retval;
}

/*
 * 0x10004dac (dec 0x1000aa20): bytes ready to Get. sic: once data is available it adds the
 * len of every descriptor of the ring (from getIndx all the way round), not only the Put
 * ones.
 */
static int _TWCFifoQueued(TWCFifo_t *p)
{
    int retval = 0;
    int indx;

    TWCMutexLock(&p->offsetLock);
    if (p->dataAvail)
    {
        retval = p->elements[p->getIndx].len;
        for (indx = NEXT_INDX(p->getIndx, p->settings.fifoElements); indx != p->getIndx;
             indx = NEXT_INDX(indx, p->settings.fifoElements))
            retval += p->elements[indx].len;
    }
    TWCMutexUnlock(&p->offsetLock);
    return retval;
}

/* 0x10004ca4 (dec 0x1000ab04) */
static int _TWCFifoConsumerAvail(TWCFifo_t *in)
{
    TWCFifoConsumer_t *p = (TWCFifoConsumer_t *)in;
    int indx;
    volatile TWCFifoCtrl_t *ctrl = FIFO_CTRL(p);
    int retval = 0;

    TWCMutexLock(&p->offsetLock);
    for (indx = __le32_to_cpu(ctrl->getIndx_le32); indx != (int)__le32_to_cpu(ctrl->allocIndx_le32);
         indx = NEXT_INDX(indx, p->settings.fifoElements))
        retval++;
    TWCMutexUnlock(&p->offsetLock);
    return retval;
}

/*
 * 0x10005434 (dec 0x1000ac44). enc: freeIndx is the next element to retire: only freeing
 * that one retires it and every FREE element after it; clears fifoFull. Debug output on
 * mask bit 0x1000 (TWCTraceStd_User).
 */
static int _TWCFifoFree(TWCFifo_t *p, TWCFifoElement_t *e)
{
    int indx;
    int cnt = 0;
    int tmpOffset = 0;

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
    if (p->trace->mask & TWCTraceStd_User)
        TWCTracePrintf(p->trace, "Freeing e->id=%d current freeIndx=%d\n", e->id, p->freeIndx);
    TWCMutexLock(&p->offsetLock);
    p->elements[e->id].state = TWCFifoElementFree;
    if (memcmp(e->user - 64, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected start of buffer at %d\n", 1484);
    if (memcmp(e->user + e->sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected end of buffer at %d\n", 1486);
    if (e->id != p->freeIndx)
    {
        TWCMutexUnlock(&p->offsetLock);
        return 0;
    }
    indx = p->freeIndx;
    while (p->elements[indx].state == TWCFifoElementFree)
    {
        cnt++;
        if (p->trace->mask & TWCTraceStd_User)
            TWCTracePrintf(p->trace, "Setting elements[%d].state to Unused\n", indx);
        tmpOffset = p->elements[indx].offset + p->elements[indx].alen;
        if (tmpOffset >= p->settings.fifoLen)
            tmpOffset = 0;
        p->elements[indx].state = TWCFifoElementUnused;
        indx = NEXT_INDX(indx, p->settings.fifoElements);
    }
    p->freeOffset = tmpOffset;
    p->fifoFull = 0;
    p->freeIndx = indx;
    if (p->trace->mask & TWCTraceStd_User)
        TWCTracePrintf(p->trace, "Setting p->freeIndx=%d num set to Unused=%d\n", indx, cnt);
    if (cnt == 0)
    {
        TWCMutexUnlock(&p->offsetLock);
        return 0;
    }
    TWCCondSignal(&p->wakeup);
    TWCMutexUnlock(&p->offsetLock);
    if (p->settings.onFree)
        p->settings.onFree(p->settings.freeArg, cnt);
    return 0;
}

/* 0x10006f14 (dec 0x1000b038): retires the FREE elements after freeIndx (shared FIFO) */
static int _TWCFifoConsumerFree(TWCFifo_t *in, TWCFifoElement_t *e)
{
    TWCFifoConsumer_t *p = (TWCFifoConsumer_t *)in;
    int indx;
    int cnt;
    unsigned int tmpOffset;
    volatile TWCFifoCtrl_t *ctrl = FIFO_CTRL(p);

    if (e->id < 0 || e->id >= p->settings.fifoElements)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Corrupt element id=%d\n", e->id);
        return -1;
    }
    if (__le32_to_cpu(ctrl->elements[e->id].state) != TWCFifoElementGet)
    {
        if (p->trace->mask & TWCTraceStd_Error)
            TWCTracePrintf(p->trace, "Tried to free element in state %d\n", __le32_to_cpu(ctrl->elements[e->id].state));
        return -1;
    }
    TWCMutexLock(&p->offsetLock);
    ctrl->elements[e->id].state = __cpu_to_le32(TWCFifoElementFree);
    if (memcmp(e->user - 64, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected start of buffer at %d\n", 1575);
    if (memcmp(e->user + e->sz, _TWCFIFOGUARDVAL, sizeof(_TWCFIFOGUARDVAL)) != 0 && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Memory corrupt detected end of buffer at %d\n", 1577);
    indx = NEXT_INDX((int)__le32_to_cpu(ctrl->freeIndx_le32), p->settings.fifoElements);
    for (cnt = 0; __le32_to_cpu(ctrl->elements[indx].state) == TWCFifoElementFree; cnt++)
    {
        tmpOffset = __le32_to_cpu(ctrl->elements[indx].offset) + __le32_to_cpu(ctrl->elements[indx].alen);
        ctrl->elements[indx].state = __cpu_to_le32(TWCFifoElementUnused);
        if ((int)tmpOffset >= p->settings.fifoLen)
            tmpOffset = 0;
        ctrl->freeOffset_le32 = __cpu_to_le32(tmpOffset);
        ctrl->freeIndx_le32 = __cpu_to_le32(indx);
        indx = NEXT_INDX(indx, p->settings.fifoElements);
    }
    if (cnt == 0)
    {
        TWCMutexUnlock(&p->offsetLock);
        return 0;
    }
    TWCCondSignal(&p->wakeup);
    TWCMutexUnlock(&p->offsetLock);
    /* the base FIFO's callback (TWCFifoSetFreeCallback) */
    if (p->base.settings.onFree)
        p->base.settings.onFree(p->base.settings.freeArg, cnt);
    return 0;
}

/* 0x10004824 (dec 0x1000b4f8): alloc timeout 1 s */
void TWCFifoProducerSetDefaults(TWCFifoProducerSettings_t *settings)
{
    memset(settings, 0, sizeof(TWCFifoProducerSettings_t));
    settings->allocTimeOut = 1000000000;
}

/* 0x100047e4 (dec 0x1000b548): get timeout 1 s */
void TWCFifoConsumerSetDefaults(TWCFifoConsumerSettings_t *settings)
{
    memset(settings, 0, sizeof(TWCFifoConsumerSettings_t));
    settings->getTimeOut = 1000000000;
}

/*
 * The shared-memory part of TWCFifoProducerCreate/TWCFifoConsumerCreate (the original
 * repeats it in both). Creates (needAlloc) or checks (attach) the control block and buffer.
 * Returns 0; -1 control block failed; -2 parameters differ; -3 buffer failed (*pctrl and
 * *paddr hold what has to be given back).
 */
INLINE_HELPER int _TWCFifoSharedSetup(int *maxAllocSize, int *fixedAlloc, int *fifoLen, int *fifoElements,
                                      int needAlloc, TWCMemAlloc_t *alloc, TWCFifoInfo_t *finfo,
                                      TWCFifoCtrl_t **pctrl, unsigned char **paddr)
{
    int i;
    int totalMem;
    TWCFifoCtrl_t *ctrl;
    unsigned char *addr;

    if (!needAlloc)
    {
        /* attach to the FIFO the peer created */
        ctrl = alloc->OffToAddr(alloc, __le32_to_cpu(finfo->offset_le32));
        *fifoLen = ((*fifoLen + 127 + *fifoElements * 128) / 128) * 128;
        if ((unsigned int)*fifoElements != __le32_to_cpu(ctrl->numElements_le32) ||
            (unsigned int)*fifoLen != __le32_to_cpu(ctrl->fifoLen_le32) ||
            (unsigned int)*fixedAlloc != __le32_to_cpu(ctrl->fixedAlloc_le32) ||
            (unsigned int)*maxAllocSize != __le32_to_cpu(ctrl->maxAllocSize_le32))
        {
            TWCTracePrintf(NULL, "Producer/consumer parameters do not match\n");
            return -2;
        }
        return 0;
    }

    /* create the shared FIFO: control block, then buffer */
    ctrl = alloc->Alloc(alloc, sizeof(TWCFifoCtrl_t) + *fifoElements * sizeof(TWCFifoElementInfo_t),
                        128);                                   /* enc: 128 (dec 64) */
    if (ctrl == NULL)
    {
        TWCTracePrintf(NULL, "Insufficient memory for control structure\n");
        return -1;
    }
    *pctrl = ctrl;
    memset(ctrl, 0, sizeof(TWCFifoCtrl_t) + *fifoElements * sizeof(TWCFifoElementInfo_t));
    finfo->offset_le32 = __cpu_to_le32(alloc->AddrToOff(alloc, ctrl));
    ctrl->id_le32 = finfo->id_le32;
    ctrl->numElements_le32 = __cpu_to_le32(*fifoElements);
    *fifoLen = ((*fifoLen + 127 + *fifoElements * 128) / 128) * 128;
    ctrl->fifoLen_le32 = __cpu_to_le32(*fifoLen);
    ctrl->fixedAlloc_le32 = __cpu_to_le32(*fixedAlloc);
    ctrl->maxAllocSize_le32 = __cpu_to_le32(*maxAllocSize);
    for (i = 0; i < *fifoElements; i++)
        ctrl->elements[i].state = __cpu_to_le32(TWCFifoElementUnused);
    totalMem = *fifoLen;
    if (!*fixedAlloc)
        totalMem += ((*maxAllocSize + 127) / 128) * 128 + 128;
    addr = alloc->Alloc(alloc, totalMem, 128);
    if (addr == NULL)
    {
        TWCTracePrintf(NULL, "Insufficient memory for FIFO\n");
        return -3;
    }
    *paddr = addr;
    ctrl->baseOffset_le32 = __cpu_to_le32(alloc->AddrToOff(alloc, addr));
    if ((unsigned int)addr & 127)
    {
        TWCTracePrintf(NULL, "Address %x does not satisfy alignment constraints\n", addr);
        return -3;
    }
    memset(addr, 0xA5, totalMem);
    ctrl->getIndx_le32 = 0;
    ctrl->allocIndx_le32 = 0;
    ctrl->freeIndx_le32 = __cpu_to_le32(*fifoElements - 1);
    return 0;
}

/*
 * 0x100068d0 (dec 0x1000b598). The original's three releases of the handle are at lines
 * 1648 (control block failed), 1713 (parameters differ) and 1762 (common cleanup).
 */
TWCFifoProducer_t *TWCFifoProducerCreate(TWCFifoProducer_t *in, TWCFifoProducerSettings_t *settings)
{
    TWCFifoProducer_t *p = in;
    TWCFifoCtrl_t *ctrl = NULL;
    unsigned char *addr = NULL;
    const char *name;

    if (p == NULL)
    {
        p = TWCMalloc(sizeof(TWCFifoProducer_t), 1, 1, "TWCFifo.c", 1626);
        if (p == NULL)
            return NULL;
    }
    memset(p, 0, sizeof(TWCFifoProducer_t));
    memcpy(&p->settings, settings, sizeof(p->settings));
    p->freeSelf = (in == NULL);
    if (!_GuardLE)
        _ShuffleGuardValues();

    switch (_TWCFifoSharedSetup(&p->settings.maxAllocSize, &p->settings.fixedAlloc, &p->settings.fifoLen,
                                &p->settings.fifoElements, p->settings.needAlloc, p->settings.alloc,
                                p->settings.finfo, &ctrl, &addr))
    {
    case 0:
        break;
    case -1:
        if (p->freeSelf)
            TWCFree(p, "TWCFifo.c", 1648);
        return NULL;
    case -2:
        if (p->freeSelf)
            TWCFree(p, "TWCFifo.c", 1713);
        return NULL;
    default:
        goto TWCPFifoCreateCleanup;
    }
    p->base.Alloc = _TWCFifoProducerAlloc;
    p->base.Put = _TWCFifoProducerPut;
    p->base.Remain = _TWCFifoProducerRemain;
    p->base.Get = (TWCFifoGet_f)_TWCFifoErrFxn;
    p->base.Free = (TWCFifoFree_f)_TWCFifoErrFxn;
    p->base.Avail = (TWCFifoAvail_f)_TWCFifoErrFxn;
    if (TWCMutexCreate(&p->offsetLock) != 0)
        goto TWCPFifoCreateCleanup;
    name = settings->name ? settings->name : "TWCFifoProducerCreate";
    if (TWCCondCreateNamed(&p->wakeup, name) != 0)              /* enc: named condition */
        goto TWCPFifoCreateCleanup;
    {
        TWCModuleInterface_t modint;
        TWCTraceCallback_t callbacks[1] = {{_TWCFifoProducerDump, "dump", "dump [level] - Dumps FIFO information"}};

        modint.arg = p;
        modint.name = "TWCFifoProducer";
        modint.alias = p->settings.name;
        modint.callbacks = callbacks;
        modint.numcallbacks = 1;
        p->trace = TWCTraceAttachModule(&modint);
        if (p->trace == NULL)
            goto TWCPFifoCreateCleanup;
    }
    /* enc: new warning */
    if ((p->settings.maxAllocSize & 127) && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Warning: element size of %d is not a multiple of cache line size %d\n",
                       p->settings.maxAllocSize, 128);
    return p;

TWCPFifoCreateCleanup:
    if (p->settings.needAlloc)
    {
        p->settings.alloc->Free(p->settings.alloc, addr);
        p->settings.alloc->Free(p->settings.alloc, ctrl);
    }
    if (p->freeSelf)
        TWCFree(p, "TWCFifo.c", 1762);
    return NULL;
}

/* 0x10006290 (dec 0x1000bd60): mirror of TWCFifoProducerCreate (lines 1798, 1863, 1912) */
TWCFifoConsumer_t *TWCFifoConsumerCreate(TWCFifoConsumer_t *in, TWCFifoConsumerSettings_t *settings)
{
    TWCFifoConsumer_t *p = in;
    TWCFifoCtrl_t *ctrl = NULL;
    unsigned char *addr = NULL;
    const char *name;

    if (p == NULL)
    {
        p = TWCMalloc(sizeof(TWCFifoConsumer_t), 1, 1, "TWCFifo.c", 1776);
        if (p == NULL)
            return NULL;
    }
    memset(p, 0, sizeof(TWCFifoConsumer_t));
    memcpy(&p->settings, settings, sizeof(p->settings));
    p->freeSelf = (in == NULL);
    if (!_GuardLE)
        _ShuffleGuardValues();

    switch (_TWCFifoSharedSetup(&p->settings.maxAllocSize, &p->settings.fixedAlloc, &p->settings.fifoLen,
                                &p->settings.fifoElements, p->settings.needAlloc, p->settings.alloc,
                                p->settings.finfo, &ctrl, &addr))
    {
    case 0:
        break;
    case -1:
        if (p->freeSelf)
            TWCFree(p, "TWCFifo.c", 1798);
        return NULL;
    case -2:
        if (p->freeSelf)
            TWCFree(p, "TWCFifo.c", 1863);
        return NULL;
    default:
        goto TWCCFifoCreateCleanup;
    }
    p->base.Get = _TWCFifoConsumerGet;
    p->base.Free = _TWCFifoConsumerFree;
    p->base.Avail = _TWCFifoConsumerAvail;
    p->base.Remain = (TWCFifoRemain_f)_TWCFifoErrFxn;
    p->base.Alloc = (TWCFifoAlloc_f)_TWCFifoErrFxn;
    p->base.Put = (TWCFifoPut_f)_TWCFifoErrFxn;
    if (TWCMutexCreate(&p->offsetLock) != 0)
        goto TWCCFifoCreateCleanup;
    name = settings->name ? settings->name : "TWCFifoConsumerCreate";
    if (TWCCondCreateNamed(&p->wakeup, name) != 0)              /* enc: named condition */
        goto TWCCFifoCreateCleanup;
    {
        TWCModuleInterface_t modint;
        TWCTraceCallback_t callbacks[1] = {{_TWCFifoConsumerDump, "dump", "dump [level] - Dumps FIFO information"}};

        modint.arg = p;
        modint.name = "TWCFifoConsumer";
        modint.alias = p->settings.name;
        modint.callbacks = callbacks;
        modint.numcallbacks = 1;
        p->trace = TWCTraceAttachModule(&modint);
        if (p->trace == NULL)
            goto TWCCFifoCreateCleanup;
    }
    if ((p->settings.maxAllocSize & 127) && (p->trace->mask & TWCTraceStd_Error))
        TWCTracePrintf(p->trace, "Warning: element size of %d is not a multiple of cache line size %d\n",
                       p->settings.maxAllocSize, 128);
    return p;

TWCCFifoCreateCleanup:
    if (p->settings.needAlloc)
    {
        p->settings.alloc->Free(p->settings.alloc, addr);
        p->settings.alloc->Free(p->settings.alloc, ctrl);
    }
    if (p->freeSelf)
        TWCFree(p, "TWCFifo.c", 1912);
    return NULL;
}

/* 0x100047dc (dec 0x1000c528): the methods a half-FIFO does not implement */
static int _TWCFifoErrFxn(void)
{
    return -1;
}
