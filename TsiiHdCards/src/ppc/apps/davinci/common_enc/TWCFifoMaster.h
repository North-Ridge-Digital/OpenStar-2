/*
 * TWCFifoMaster.h - the host ("master") side of the FIFO rendezvous with a DM6467: owns the
 * table of TWCFifoInfo_t entries in shared memory, publishes its offset through the IPC
 * block, and implements TWCFifoManager_t (create a producer/consumer by id).
 */
#ifndef TWCFIFOMASTER_H
#define TWCFIFOMASTER_H

#include <pthread.h>
#include "TWCFifo.h"

#ifdef __cplusplus
extern "C" {
#endif

/* line 18, size 0xc */
struct TWCFifoMasterSettings_s {
    TWCMemAlloc_t *malloc;
    unsigned int timeout;
    unsigned int srvPeriod;
};
typedef struct TWCFifoMasterSettings_s TWCFifoMasterSettings_t;           /* line 22 */

/* TWCFifoMaster.c line 11 */
enum _TWCFifoMasterState_e {
    CREATED = 0,
    CONTACTWAIT = 1,
    CTRLINWAIT = 2,
};
typedef enum _TWCFifoMasterState_e _TWCFifoMasterState_t;                 /* TWCFifoMaster.c line 15 */

typedef struct TWCFifoMasterInternal_s TWCFifoMasterInternal_t;           /* line 26 */

/* line 26, size 0x60 */
struct TWCFifoMasterInternal_s {
    int done;                           /* 0x00 */
    pthread_mutex_t lock;               /* 0x04 */
    pthread_cond_t cond;                /* 0x20 */
    int numFifos;                       /* 0x50 */
    _TWCFifoMasterState_t state;        /* 0x54 */
    pthread_t svcThread;                /* 0x58 */
};

/* line 30, enc: size 0x2c (TWCFifoMasterCreate 0x1000bf80 clears 0x2c; manager grew by Alloc) */
struct TWCFifoMaster_s {
    TWCFifoManager_t manager;           /* 0x00 */
    TWCFifoInfo_t *fifolist;            /* 0x0c */
    TWCFifo_t *ctrlOut;                 /* 0x10 */
    TWCFifo_t *ctrlIn;                  /* 0x14 */
    TWCFifoMasterSettings_t config;     /* 0x18 */
    int numFifos;                       /* 0x24 */
    TWCFifoMasterInternal_t *res;       /* 0x28 */
};
typedef struct TWCFifoMaster_s TWCFifoMaster_t;                           /* line 38 */

int  TWCFifoMasterCreate(TWCFifoMaster_t *p, TWCFifoMasterSettings_t *config);
unsigned int TWCFifoMasterGetOffset(TWCFifoMaster_t *p);
void TWCFifoMasterDestroy(TWCFifoMaster_t *p);
void TWCFifoMasterSetDefaults(TWCFifoMasterSettings_t *settings);
TWCFifoManager_t *TWCFifoMasterGetManager(TWCFifoMaster_t *p);

#ifdef __cplusplus
}
#endif
#endif
