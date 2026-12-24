/*
 * TWCFifo.h - shared-memory FIFOs of the TWC common library.
 *
 * Two families share TWCFifo_t's method table (Alloc/Put/Get/Free/Avail/Queued/Remain):
 *  - TWCFifoCreate: a process-local FIFO (element table and buffer in local memory);
 *  - TWCFifoProducerCreate / TWCFifoConsumerCreate: one side of a FIFO whose control block
 *    (TWCFifoCtrl_t, all fields little-endian "_le32") and buffer live in memory shared with
 *    the peer (here: the DM6467's DDR2 seen through PCI BAR4). The producer owns allocIndx/
 *    allocOffset, the consumer getIndx/freeIndx/freeOffset; each side only reads the other's
 *    fields. TWCFifoInfo_t entries (the FIFO master's table) announce a FIFO by id/offset.
 * Types from the DWARF of the decoder TWCDM6467Server (decoder/common/TWCFifo.h), changed
 * where the encoder library (TWCEncServer / encoder TWCDM6467Server, no DWARF) differs; the
 * encoder layouts are proven by the offsets its code uses and agree with the DWARF of the
 * DM6467-side programs built from the same library revision (davinci-arm/dsp/TWCEncode
 * types.h). Every change is marked "enc:".
 */
#ifndef TWCFIFO_H
#define TWCFIFO_H

#include "TWCMutex.h"
#include "TWCCond.h"
#include "TWCTrace.h"
#include "TWCMemAllocator.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*TWCFifoCallback)(void *, int);                             /* line 53 */
typedef struct TWCFifo_s TWCFifo_t;                                       /* line 56 */
typedef struct TWCFifoElement_s TWCFifoElement_t;                         /* line 59 */
typedef struct TWCFifoElementInfo_s TWCFifoElementInfo_t;                 /* line 62 */

/* line 65 */
enum TWCFifoElementState_e {
    TWCFifoElementUnused = 0,
    TWCFifoElementAlloc = 1,
    TWCFifoElementPut = 2,
    TWCFifoElementGet = 3,
    TWCFifoElementFree = 4,
};
typedef enum TWCFifoElementState_e TWCFifoElementState_t;                 /* line 72 */

/* line 77, size 0x10 (in shared control blocks every field is little-endian) */
struct TWCFifoElementInfo_s {
    TWCFifoElementState_t state;
    int offset;                         /* from the FIFO buffer base */
    int len;                            /* bytes Put */
    int alen;                           /* bytes Alloc'ed (padded) */
};

typedef int (*TWCFifoAlloc_f)(TWCFifo_t *, TWCFifoElement_t *, int);      /* line 96 */
typedef int (*TWCFifoPut_f)(TWCFifo_t *, TWCFifoElement_t *, int);        /* line 108 */
typedef int (*TWCFifoGet_f)(TWCFifo_t *, TWCFifoElement_t *);             /* line 120 */
typedef int (*TWCFifoFree_f)(TWCFifo_t *, TWCFifoElement_t *);            /* line 130 */
typedef int (*TWCFifoAvail_f)(TWCFifo_t *);                               /* line 137 */
typedef int (*TWCFifoQueued_f)(TWCFifo_t *);                              /* line 144 */
typedef int (*TWCFifoRemain_f)(TWCFifo_t *);                              /* line 151 */

/* line 156, enc: size 0x34 (id added in front; TWCFifoSetDefaults 0x10004864 clears 0x34
 * bytes and sets +4/+8, TWCFifoCreate 0x100048f4 reads name at +0x20) */
struct TWCFifoSettings_s {
    unsigned int id;                    /* enc: new */
    int allocTimeOut;
    int getTimeOut;
    int maxAllocSize;
    int fixedAlloc;                     /* every element maxAllocSize bytes */
    int CMEMBuf;
    int fifoLen;                        /* buffer bytes */
    int fifoElements;
    const char *name;
    TWCFifoCallback onPut;
    void *putArg;
    TWCFifoCallback onFree;
    void *freeArg;
};
typedef struct TWCFifoSettings_s TWCFifoSettings_t;                       /* line 169 */

/* line 173, size 0xc */
struct TWCFifoElement_s {
    unsigned char *user;                /* element data */
    int sz;                             /* Alloc: bytes available / Get: bytes Put */
    int id;                             /* element index */
};

/* line 181, enc: size 0x98 (TWCFifoCreate 0x100048f4 allocates/clears 0x98 bytes) */
struct TWCFifo_s {
    TWCFifoAlloc_f Alloc;               /* 0x00 */
    TWCFifoPut_f Put;                   /* 0x04 */
    TWCFifoGet_f Get;                   /* 0x08 */
    TWCFifoFree_f Free;                 /* 0x0c */
    TWCFifoAvail_f Avail;               /* 0x10 */
    TWCFifoQueued_f Queued;             /* 0x14 */
    TWCFifoRemain_f Remain;             /* 0x18 */
    int freeSelf;                       /* 0x1c */
    TWCFifoSettings_t settings;         /* 0x20 */
    const unsigned char *baseAddr;      /* 0x54 */
    const unsigned char *basePhyAddr;   /* 0x58 */
    TWCFifoElementInfo_t *elements;     /* 0x5c */
    int allocIndx;                      /* 0x60 */
    int putIndx;                        /* 0x64 enc: new */
    int getIndx;                        /* 0x68 */
    int freeIndx;                       /* 0x6c */
    int allocOffset;                    /* 0x70 */
    int putOffset;                      /* 0x74 enc: new */
    int getOffset;                      /* 0x78 enc: new */
    int freeOffset;                     /* 0x7c */
    int fifoFull;                       /* 0x80 enc: new */
    int dataAvail;                      /* 0x84 enc: new */
    int needPut;                        /* 0x88 */
    TWCMutex_t offsetLock;              /* 0x8c */
    TWCCond_t wakeup;                   /* 0x90 */
    TWCModuleTrace_t *trace;            /* 0x94 */
};

/* line 250, size 0x180 + elements: the shared control block (both sides' view) */
struct TWCFifoCtrl_s {
    unsigned int id_le32;               /* 0x000 */
    unsigned int numElements_le32;      /* 0x004 */
    int maxAllocSize_le32;              /* 0x008 */
    int fixedAlloc_le32;                /* 0x00c */
    int fifoLen_le32;                   /* 0x010 */
    unsigned int baseOffset_le32;       /* 0x014 buffer, as allocator offset */
    int pad1[26];
    unsigned int allocIndx_le32;        /* 0x080 producer cache line */
    int allocOffset_le32;               /* 0x084 */
    int pad2[30];
    unsigned int getIndx_le32;          /* 0x100 consumer cache line */
    unsigned int freeIndx_le32;         /* 0x104 */
    int freeOffset_le32;                /* 0x108 */
    int pad3[29];
    TWCFifoElementInfo_t elements[];    /* 0x180 */
};
typedef struct TWCFifoCtrl_s TWCFifoCtrl_t;                               /* line 269 */

/* line 277: the producer's view (consumer fields read-only) */
struct TWCFifoProducerCtrl_s {
    const unsigned int id_le32;
    const unsigned int numElements_le32;
    const int maxAllocSize_le32;
    const int fixedAlloc_le32;
    const int fifoLen_le32;
    const unsigned int baseOffset_le32;
    int pad1[26];
    unsigned int allocIndx_le32;
    int allocOffset_le32;
    int pad2[30];
    const unsigned int getIndx_le32;
    const unsigned int freeIndx_le32;
    const int freeOffset_le32;
    int pad3[29];
    TWCFifoElementInfo_t elements[];
};
typedef struct TWCFifoProducerCtrl_s TWCFifoProducerCtrl_t;               /* line 296 */

/* line 304: the consumer's view (producer fields read-only) */
struct TWCFifoConsumerCtrl_s {
    const unsigned int id_le32;
    const unsigned int numElements_le32;
    const int maxAllocSize_le32;
    const int fixedAlloc_le32;
    const int fifoLen_le32;
    const unsigned int baseOffset_le32;
    int pad1[26];
    const unsigned int allocIndx_le32;
    const int allocOffset_le32;
    int pad2[30];
    unsigned int getIndx_le32;
    unsigned int freeIndx_le32;
    int freeOffset_le32;
    int pad3[29];
    TWCFifoElementInfo_t elements[];
};
typedef struct TWCFifoConsumerCtrl_s TWCFifoConsumerCtrl_t;               /* line 323 */

/* line 327, size 0x40: one entry of the FIFO master's table */
struct TWCFifoInfo_s {
    unsigned int id_le32;               /* 0 = free entry */
    unsigned int offset_le32;           /* TWCFifoCtrl_t, as allocator offset */
    unsigned int ready_le32;
    unsigned int pad[13];
};
typedef struct TWCFifoInfo_s TWCFifoInfo_t;                               /* line 332 */

/* line 336, size 0x30 */
struct TWCFifoProducerSettings_s {
    unsigned int id;
    const char *name;
    int allocTimeOut;
    TWCFifoCallback onPut;
    void *putArg;
    int maxAllocSize;
    int fixedAlloc;
    int fifoLen;
    int fifoElements;
    int needAlloc;                      /* create the control block (else attach to finfo) */
    TWCMemAlloc_t *alloc;
    TWCFifoInfo_t *finfo;
};
typedef struct TWCFifoProducerSettings_s TWCFifoProducerSettings_t;       /* line 349 */

/* line 353, size 0x30 */
struct TWCFifoConsumerSettings_s {
    unsigned int id;
    const char *name;
    int getTimeOut;
    TWCFifoCallback onFree;
    void *freeArg;
    int maxAllocSize;
    int fixedAlloc;
    int fifoLen;
    int fifoElements;
    int needAlloc;
    TWCMemAlloc_t *alloc;
    TWCFifoInfo_t *finfo;
};
typedef struct TWCFifoConsumerSettings_s TWCFifoConsumerSettings_t;       /* line 366 */

/* line 370, enc: size 0xdc (TWCFifo_t grew by 0x18) */
struct TWCFifoProducer_s {
    TWCFifo_t base;                     /* 0x00 (base.elements etc. point into shared ctrl) */
    int freeSelf;                       /* 0x98 */
    TWCFifoProducerSettings_t settings; /* 0x9c */
    TWCMutex_t offsetLock;              /* 0xcc */
    TWCCond_t wakeup;                   /* 0xd0 */
    int needPut;                        /* 0xd4 */
    TWCModuleTrace_t *trace;            /* 0xd8 */
};
typedef struct TWCFifoProducer_s TWCFifoProducer_t;                       /* line 378 */

/* line 382, enc: size 0xd8 (TWCFifoConsumerCreate 0x10006290: TWCMalloc(216)) */
struct TWCFifoConsumer_s {
    TWCFifo_t base;
    int freeSelf;                       /* 0x98 */
    TWCFifoConsumerSettings_t settings; /* 0x9c */
    TWCMutex_t offsetLock;              /* 0xcc */
    TWCCond_t wakeup;                   /* 0xd0 */
    TWCModuleTrace_t *trace;            /* 0xd4 */
};
typedef struct TWCFifoConsumer_s TWCFifoConsumer_t;                       /* line 389 */

typedef struct TWCFifoManager_s TWCFifoManager_t;                         /* line 450 */
typedef TWCFifoConsumer_t *(*TWCFifoConsumerCreate_f)(TWCFifoManager_t *, TWCFifoConsumerSettings_t *); /* line 459 */
typedef TWCFifoProducer_t *(*TWCFifoProducerCreate_f)(TWCFifoManager_t *, TWCFifoProducerSettings_t *); /* line 468 */
/* enc: new; allocate a FIFO whose producer side lives with the peer (_TWCFifoMasterAlloc) */
typedef int (*TWCFifoAllocGeneric_f)(TWCFifoManager_t *, TWCFifoSettings_t *);

/* line 471, enc: size 0xc: implemented by TWCFifoMaster */
struct TWCFifoManager_s {
    TWCFifoConsumerCreate_f ConsumerCreate;
    TWCFifoProducerCreate_f ProducerCreate;
    TWCFifoAllocGeneric_f Alloc;        /* enc: new (TWCFifoMasterCreate 0x1000bf80 sets +8) */
};

void TWCDumpMem(unsigned char *addr, int len);
TWCFifo_t *TWCFifoCreate(TWCFifo_t *in, TWCFifoSettings_t *settings);
void TWCFifoDestroy(TWCFifo_t *p);
void TWCFifoSetDefaults(TWCFifoSettings_t *settings);
int  TWCFifoSetPutCallback(TWCFifo_t *t, TWCFifoCallback fxn, void *arg);
int  TWCFifoSetFreeCallback(TWCFifo_t *t, TWCFifoCallback fxn, void *arg);
void TWCFifoProducerSetDefaults(TWCFifoProducerSettings_t *settings);
void TWCFifoConsumerSetDefaults(TWCFifoConsumerSettings_t *settings);
TWCFifoProducer_t *TWCFifoProducerCreate(TWCFifoProducer_t *in, TWCFifoProducerSettings_t *settings);
TWCFifoConsumer_t *TWCFifoConsumerCreate(TWCFifoConsumer_t *in, TWCFifoConsumerSettings_t *settings);
void TWCFifoProducerDestroy(TWCFifoProducer_t *p);
void TWCFifoConsumerDestroy(TWCFifoConsumer_t *p);

#ifdef __cplusplus
}
#endif
#endif
