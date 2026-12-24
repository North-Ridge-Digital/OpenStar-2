/*
 * TWCMemAllocator.h - allocator interface used by the FIFO library to carve FIFO control
 * blocks and buffers out of a shared window. TWCMemAllocStd is a bump allocator over a
 * window known by both its physical/peer address (pstart) and its local mapping (start).
 */
#ifndef TWCMEMALLOCATOR_H
#define TWCMEMALLOCATOR_H

#include "TWCMutex.h"
#include "TWCTrace.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TWCMemAlloc_s TWCMemAlloc_t;                               /* line 15 */
typedef void *(*TWCMemAllocAlloc_f)(TWCMemAlloc_t *, int, int);          /* line 24: (sz, align) */
typedef void (*TWCMemAllocFree_f)(TWCMemAlloc_t *, void *);               /* line 31 */
typedef void *(*TWCMemOffToAddr_f)(TWCMemAlloc_t *, unsigned int);        /* line 39 */
typedef unsigned int (*TWCMemAddrToOff_f)(TWCMemAlloc_t *, void *);       /* line 47 */

/* line 51, size 0x10 */
struct TWCMemAlloc_s {
    TWCMemAllocAlloc_f Alloc;
    TWCMemAllocFree_f Free;
    TWCMemAddrToOff_f AddrToOff;
    TWCMemOffToAddr_f OffToAddr;
};

/* line 60, enc: size 0x2c (trace added; DWARF of the DM6467-side TWCEncode has the same) */
struct TWCMemAllocStd_s {
    TWCMemAlloc_t base;
    unsigned char *pstart;              /* 0x10 window start as the peer sees it */
    unsigned char *start;               /* 0x14 window start in this process */
    unsigned char *cur;                 /* 0x18 next free byte */
    unsigned int totLen;                /* 0x1c */
    TWCMutex_t lock;                    /* 0x20 */
    int freeMe;                         /* 0x24 allocated by Create */
    TWCModuleTrace_t *trace;            /* 0x28 enc: new */
};
typedef struct TWCMemAllocStd_s TWCMemAllocStd_t;                         /* line 68 */

TWCMemAllocStd_t *TWCMemAllocStdCreate(TWCMemAllocStd_t *in, void *pstart, void *vstart, unsigned int len);
void TWCMemAllocStdDestroy(TWCMemAllocStd_t *p);
void *_TWCMemAllocStd_Alloc(TWCMemAlloc_t *in, int sz, int align);
void _TWCMemAllocStd_Free(TWCMemAlloc_t *p, void *ptr);
unsigned int _TWCMemAllocStd_AddrToOff(TWCMemAlloc_t *in, void *ptr);
void *_TWCMemAllocStd_OffToAddr(TWCMemAlloc_t *in, unsigned int off);

#ifdef __cplusplus
}
#endif
#endif
