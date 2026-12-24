/*
 * TWCMemory.c - tracked, guarded heap allocator of the TWC common library.
 *
 * Reconstructed from the decoder TWCDM6467Server (compile unit TWCMemory.c, .text
 * 0x1000c54c..0x1000cfb4, gcc 4.2.2 -O0 with DWARF). Each function carries its DWARF decl
 * line ("line N") and original address; names, prototypes and locals are from the DWARF.
 *
 * Every TWCMalloc block is memalign(128, totsz) with
 *     [128 bytes 0xA5 guard][usersz bytes, zeroed][0x5A guard up to totsz]
 * totsz = usersz + 256 rounded up to a multiple of 128 (so the end guard is 128..255
 * bytes); the caller gets alloc + 128 (128-byte aligned; a larger boundary is reported and
 * ignored). A _TWCMemBuf_t record (calloc) per block - allocating file basename and line,
 * sizes - is pushed on the doubly linked list _TWCMemoryHead under _TWCMemoryLock;
 * _TWCMemCnt / _TWCPeakMemCnt count user bytes. TWCFree looks the block up (unknown
 * pointer: message, then free() of the pointer anyway), checks both guards (messages only),
 * unlinks and frees. TWCMemoryDump lists every block ("Buffer 0x<user ptr> allocated at
 * line <n> of <file> uses <usersz> bytes"), checks its guards and prints the totals;
 * TWCMemoryCheck checks all guards (-1 if any is corrupt). The CMEM (cmem) and segment
 * (segid) variants are stubs in this build: nothing sets cmem, segid is ignored.
 *
 * Encoder revision (TWCEncServer 0x10008d38-0x10009454): the same code; the -O2 build
 * inlined _TWCMemoryFindEntry into TWCFree (no symbol), hence "inline" here (enc:).
 */
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <libgen.h>

#include "TWCMemory.h"
#include "TWCMutex.h"
#include "TWCTrace.h"

/* line 24, size 0x5c */
struct _TWCMemBuf_s {
    unsigned char *alloc;                   /* 0x00 memalign'ed block (guard first) */
    int line;                               /* 0x04 */
    char file[64];                          /* 0x08 basename of the allocating file */
    unsigned int usersz;                    /* 0x48 */
    unsigned int totsz;                     /* 0x4c */
    struct _TWCMemBuf_s *next;              /* 0x50 */
    struct _TWCMemBuf_s *prev;              /* 0x54 */
    int cmem;                               /* 0x58 */
};
typedef struct _TWCMemBuf_s _TWCMemBuf_t;                                   /* line 33 */

static inline _TWCMemBuf_t *_TWCMemoryFindEntry(void *ptr);
static int _TWCMemoryCheckBuffer(_TWCMemBuf_t *cur);

static int _TWCMemoryInit;                                                  /* line 35 */
static TWCMutex_t _TWCMemoryLock;                                           /* line 36 */
static _TWCMemBuf_t *_TWCMemoryHead;                                        /* line 37 */
static unsigned long long _TWCMemCnt;                                       /* line 40 */
static unsigned long long _TWCPeakMemCnt;                                   /* line 41 */

/* dec line 44, 0x1000c54c; enc 0x100091e8 (TWCDM6467Server 0x10006fe0) */
void TWCMemoryInit(void)
{
    if (_TWCMemoryInit)
        return;
    if (TWCMutexCreate(&_TWCMemoryLock) != 0)
        TWCTracePrintf(NULL, "Could not initialize TWCMemory module\n");
    else
        _TWCMemoryInit = 1;
}

/* dec line 65, 0x1000c5c0; enc 0x10008e74 (TWCDM6467Server 0x10006c6c) */
void TWCMemoryDump(void)
{
    unsigned int userbytes = 0;                                             /* line 66 */
    unsigned int totbytes = 0;                                              /* line 67 */
    unsigned int cuserbytes = 0;                                            /* line 68 */
    unsigned int ctotbytes = 0;                                             /* line 69 */
    int bufcnt = 0;                                                         /* line 70 */
    _TWCMemBuf_t *cur = _TWCMemoryHead;                                     /* line 71 */

    /* walks the list without the lock (as in the original) */
    while (cur != NULL) {
        if (cur->cmem) {
            TWCTracePrintf(NULL, "CMEM Buffer 0x%x allocated at line %d of %s uses %d bytes\n",
                           cur->alloc + 128, cur->line, cur->file, cur->usersz);
            cuserbytes += cur->usersz;
            ctotbytes += cur->totsz;
        } else {
            TWCTracePrintf(NULL, "Buffer 0x%x allocated at line %d of %s uses %d bytes\n",
                           cur->alloc + 128, cur->line, cur->file, cur->usersz);
            userbytes += cur->usersz;
            totbytes += cur->totsz;
        }
        _TWCMemoryCheckBuffer(cur);
        cur = cur->next;
        bufcnt++;
    }
    TWCTracePrintf(NULL, "Currently %d buffers allocated\n", bufcnt);
    TWCTracePrintf(NULL, "%d user bytes used\n", userbytes);
    TWCTracePrintf(NULL, "%d user CMEM bytes used\n", cuserbytes);
    TWCTracePrintf(NULL, "%d total bytes used\n", totbytes + ctotbytes);
    /* the 64-bit counter is passed to %d: prints its high word (as in the original) */
    TWCTracePrintf(NULL, "%d user bytes used at peak\n", _TWCPeakMemCnt);
}

/* dec line 110, 0x1000c7b8; enc 0x10008e18 (TWCDM6467Server 0x10006c10) */
int TWCMemoryCheck(void)
{
    int retval = 0;                                                         /* line 111 */
    _TWCMemBuf_t *cur = _TWCMemoryHead;                                     /* line 112 */

    while (cur != NULL) {
        retval |= _TWCMemoryCheckBuffer(cur);
        cur = cur->next;
    }
    return retval;
}

/* dec line 123, 0x1000c834; enc 0x100091a8 (TWCDM6467Server 0x10006fa0) */
void TWCMemoryDestroy(void)
{
    if (_TWCMemoryInit) {
        _TWCMemoryInit = 0;
        TWCMutexDestroy(&_TWCMemoryLock);
    }
}

/* dec line 135, 0x1000c888; enc 0x10009270 (TWCDM6467Server 0x10007068) */
void *TWCMalloc(size_t nmemb, size_t size, size_t boundary, char *file, int line)
{
    _TWCMemBuf_t *cur;                                                      /* line 136 */

    if (!_TWCMemoryInit)
        TWCMemoryInit();

    if (boundary > 128)
        TWCTracePrintf(NULL, "Cannot guarantee alignment to %d, maximum buffer alignment is %d\n",
                       boundary, 128);

    cur = calloc(1, sizeof(_TWCMemBuf_t));
    if (cur == NULL)
        return NULL;
    cur->line = line;
    strncpy(cur->file, basename(file), sizeof(cur->file) - 1);
    cur->totsz = nmemb * size + 256;
    cur->totsz = (cur->totsz + 127) & ~127;
    cur->usersz = nmemb * size;

    cur->alloc = memalign(128, cur->totsz);
    if (cur->alloc == NULL) {
        free(cur);
        return NULL;
    }
    memset(cur->alloc, 0xa5, 128);
    memset(cur->alloc + 128, 0, cur->usersz);
    memset(cur->alloc + 128 + cur->usersz, 0x5a, cur->totsz - cur->usersz - 128);

    TWCMutexLock(&_TWCMemoryLock);
    cur->next = _TWCMemoryHead;
    if (cur->next != NULL)
        cur->next->prev = cur;
    _TWCMemoryHead = cur;
    _TWCMemCnt += cur->usersz;
    if (_TWCMemCnt > _TWCPeakMemCnt)
        _TWCPeakMemCnt = _TWCMemCnt;
    TWCMutexUnlock(&_TWCMemoryLock);

    return cur->alloc + 128;
}

/* dec line 183, 0x1000cb98; enc 0x10009448 (TWCDM6467Server 0x10007240) */
void *TWCSegMalloc(size_t nmemb, size_t size, size_t boundary, int segid, char *file, int line)
{
    return TWCMalloc(nmemb, size, boundary, file, line);
}

/* dec line 235, 0x1000cbfc; enc 0x1000919c (TWCDM6467Server 0x10006f94) */
void TWCSegFree(void *ptr, int segid, char *file, int line)
{
    TWCFree(ptr, file, line);
}

/* dec line 270, 0x1000cc48; enc 0x1000902c (TWCDM6467Server 0x10006e24) */
void TWCFree(void *ptr, char *file, int line)
{
    _TWCMemBuf_t *cur;                                                      /* line 271 */

    cur = _TWCMemoryFindEntry((unsigned char *)ptr - 128);
    if (cur == NULL) {
        TWCTracePrintf(NULL, "%d is not a valid pointer or has already been freed\n", ptr);
    } else {
        _TWCMemoryCheckBuffer(cur);
        if (cur->cmem) {
            TWCTracePrintf(NULL, "Cannot free CMEM with system free");
            return;
        }
        ptr = cur->alloc;
        TWCMutexLock(&_TWCMemoryLock);
        _TWCMemCnt -= cur->usersz;
        if (cur == _TWCMemoryHead)
            _TWCMemoryHead = cur->next;
        if (cur->prev != NULL)
            cur->prev->next = cur->next;
        if (cur->next != NULL)
            cur->next->prev = cur->prev;
        free(cur);
        TWCMutexUnlock(&_TWCMemoryLock);
    }
    /* an unknown pointer is handed to free() as it is */
    free(ptr);
}

/* dec line 383, 0x1000cdc0; enc: inlined, no symbol: the record whose block starts at ptr */
static inline _TWCMemBuf_t *_TWCMemoryFindEntry(void *ptr)    /* enc: inlined */
{
    _TWCMemBuf_t *retval = _TWCMemoryHead;                                  /* line 384 */

    while (retval != NULL) {
        if (retval->alloc == ptr)
            break;
        retval = retval->next;
    }
    return retval;
}

/* dec line 394, 0x1000ce24; enc 0x10008d38 (TWCDM6467Server 0x10006b30): 0, or -1 if a guard is overwritten */
static int _TWCMemoryCheckBuffer(_TWCMemBuf_t *cur)
{
    int retval = 0;                                                         /* line 395 */
    unsigned char *ptr;                                                     /* line 396 */
    int cnt;                                                                /* line 397 */

    ptr = cur->alloc;
    for (cnt = 0; cnt < 128; cnt++) {
        if (*ptr != 0xa5) {
            TWCTracePrintf(NULL, "Start of buffer 0x%x allocated at %d of %s is corrupt\n",
                           cur->alloc + 128, cur->line, cur->file);
            retval = -1;
            break;
        }
        ptr++;
    }

    ptr = cur->alloc + 128 + cur->usersz;
    for (cnt = 0; cnt < cur->totsz - cur->usersz - 128; cnt++) {
        if (*ptr != 0x5a) {
            TWCTracePrintf(NULL, "End of buffer 0x%x allocated at %d of %s is corrupt\n",
                           cur->alloc + 128, cur->line, cur->file);
            retval = -1;
            break;
        }
        ptr++;
    }
    return retval;
}
