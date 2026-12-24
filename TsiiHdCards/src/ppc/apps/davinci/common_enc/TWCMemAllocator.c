/*
 * TWCMemAllocator.c - TWCMemAllocStd: a bump allocator over a fixed window (here the IPC
 * window in the DM6467's DDR2 that the DM6467 offers the host). Offsets handed to the peer
 * are relative to the window start; Free does nothing (FIFOs live until the window goes).
 *
 * Reconstructed from the decoder TWCDM6467Server (decoder/common/TWCMemAllocator.c,
 * .text 0x1000d3e8-0x1000d7bc); names and locals from the DWARF.
 * Encoder revision (TWCEncServer 0x100089e8-0x10008d38): the allocator attaches a trace
 * module "TWCStdMemAlloc" with a "dump" command (_TWCMemAllocStdDump, new) and detaches it
 * on destroy; source lines moved by one. Changes marked "enc:".
 */
#include <stdio.h>
#include <string.h>

#include "TWCMemAllocator.h"
#include "TWCMemory.h"

static void _TWCMemAllocStdDump(TWCMemAllocStd_t *p, const char *arg);   /* enc: new */

/* dec line 14, 0x1000d3e8; enc 0x10008b5c (TWCDM6467Server 0x10006954) */
TWCMemAllocStd_t *TWCMemAllocStdCreate(TWCMemAllocStd_t *in, void *pstart, void *vstart, unsigned int len)
{
    TWCMemAllocStd_t *p = in;                                          /* line 15 */

    if (p == NULL)
    {
        /* INFERRED: a TWCMalloc macro passing __FILE__/__LINE__; literal values from the binary */
        p = TWCMalloc(sizeof(TWCMemAllocStd_t), 1, 1, "TWCMemAllocator.c", 20);
        if (p == NULL)
            return NULL;
    }
    memset(p, 0, sizeof(TWCMemAllocStd_t));
    p->freeMe = (in == NULL);
    p->start = vstart;
    p->pstart = pstart;
    p->cur = vstart;
    p->totLen = len;
    if (TWCMutexCreate(&p->lock) != 0)
        return NULL;
    p->base.Alloc = _TWCMemAllocStd_Alloc;
    p->base.Free = _TWCMemAllocStd_Free;
    p->base.OffToAddr = _TWCMemAllocStd_OffToAddr;
    p->base.AddrToOff = _TWCMemAllocStd_AddrToOff;

    /* enc: new - trace module with a dump command (no alias); NULL when it fails */
    {
        TWCTraceCallback_t cback[1] = {
            { (TWCTraceCallback_f)_TWCMemAllocStdDump, "dump",
              "dump [level] - Dumps allocator information" },
        };
        TWCModuleInterface_t iface;

        iface.arg = p;
        iface.name = "TWCStdMemAlloc";
        iface.alias = NULL;
        iface.callbacks = cback;
        iface.numcallbacks = 1;
        p->trace = TWCTraceAttachModule(&iface);
        if (p->trace == NULL)
            return NULL;
    }
    return p;
}

/* enc: new, TWCEncServer 0x10008cb4: console "dump [level]" (arg not checked for NULL) */
static void _TWCMemAllocStdDump(TWCMemAllocStd_t *p, const char *arg)
{
    int level = 1;

    sscanf(arg, "%d", &level);
    if (level == 0)
        return;
    TWCTracePrintf(p->trace, "pstart                0x%08x\n", (unsigned int)p->pstart);
    TWCTracePrintf(p->trace, "len                   %u:%u\n", (unsigned int)(p->cur - p->start),
                   p->totLen);
}

/* dec line 37, 0x1000d544; enc 0x10008b04 (TWCDM6467Server 0x100068fc) */
void TWCMemAllocStdDestroy(TWCMemAllocStd_t *p)
{
    TWCTraceDetachModule(p->trace);     /* enc: new */
    TWCMutexDestroy(&p->lock);
    if (p->freeMe)
        TWCFree(p, "TWCMemAllocator.c", 55);
}

/* dec line 43, 0x1000d5a8; enc 0x10008a28 (TWCDM6467Server 0x10006820): sz bytes aligned to align (a power of two); NULL when full */
void *_TWCMemAllocStd_Alloc(TWCMemAlloc_t *in, int sz, int align)
{
    TWCMemAllocStd_t *p = (TWCMemAllocStd_t *)in;                      /* line 44 */
    unsigned char *cur;                                                /* line 45 */
    unsigned int used;                                                 /* line 46 */

    TWCMutexLock(&p->lock);
    cur = p->cur;
    if (align > 1)
    {
        while ((unsigned int)cur & (align - 1))
            cur++;
    }
    used = (cur + sz) - p->start;
    if (used > p->totLen)
    {
        TWCMutexUnlock(&p->lock);
        return NULL;
    }
    p->cur = cur + sz;
    TWCMutexUnlock(&p->lock);
    return cur;
}

/* dec line 72, 0x1000d6bc; enc 0x100089e8 (TWCDM6467Server 0x100067e0) */
void _TWCMemAllocStd_Free(TWCMemAlloc_t *p, void *ptr)
{
}

/* dec line 78, 0x1000d6e0; enc 0x100089ec (TWCDM6467Server 0x100067e4): offset from the window start, 0 when outside */
unsigned int _TWCMemAllocStd_AddrToOff(TWCMemAlloc_t *in, void *ptr)
{
    unsigned int retval;                                               /* line 79 */
    TWCMemAllocStd_t *p = (TWCMemAllocStd_t *)in;                      /* line 80 */

    if ((unsigned int)((unsigned char *)ptr - p->start) < p->totLen)
        retval = (unsigned char *)ptr - p->start;
    else
        retval = 0;
    return retval;
}

/* dec line 90, 0x1000d754; enc 0x10008a08 (TWCDM6467Server 0x10006800) */
void *_TWCMemAllocStd_OffToAddr(TWCMemAlloc_t *in, unsigned int off)
{
    TWCMemAllocStd_t *p = (TWCMemAllocStd_t *)in;                      /* line 91 */

    if (off > p->totLen)
        return NULL;
    return p->start + off;
}
