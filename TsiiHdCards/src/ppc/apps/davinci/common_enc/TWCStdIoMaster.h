/*
 * TWCStdIoMaster.h - serves file I/O requests of the DM6467 (TWCStdIoMsg_t over a
 * consumer/producer FIFO pair) with a local TWCStdIo_t.
 */
#ifndef TWCSTDIOMASTER_H
#define TWCSTDIOMASTER_H

#include <pthread.h>
#include "TWCFifo.h"
#include "TWCStdIo.h"

#ifdef __cplusplus
extern "C" {
#endif

/* line 15, enc: size 0x18 (TWCStdIoMasterSetDefaults 0x1000c9d4 sets +0x14) */
struct TWCStdIoMasterSettings_s {
    int producerId;
    int consumerId;
    TWCFifoManager_t *fifomgr;
    int servicePeriod;
    TWCStdIo_t *baseIo;
    TWCStdIo_t *fileIo;                 /* enc: new; INFERRED name (the DM6467 side's Env_t has
                                           stdio and fileio) */
};
typedef struct TWCStdIoMasterSettings_s TWCStdIoMasterSettings_t;         /* line 21 */

typedef struct TWCStdIoMasterInternal_s TWCStdIoMasterInternal_t;         /* line 24 */

/* line 24, size 0x8 */
struct TWCStdIoMasterInternal_s {
    pthread_t svcThread;
    int done;
};

/* line 28, enc: size 0x24 (TWCStdIoMasterCreate 0x1000ca38 clears 0x24, res at +0x20) */
struct TWCStdIoMaster_s {
    TWCFifoProducer_t *out;
    TWCFifoConsumer_t *in;
    TWCStdIoMasterSettings_t config;
    TWCStdIoMasterInternal_t *res;
};
typedef struct TWCStdIoMaster_s TWCStdIoMaster_t;                         /* line 33 */

int  TWCStdIoMasterCreate(TWCStdIoMaster_t *p, TWCStdIoMasterSettings_t *config);
void TWCStdIoMasterSetDefaults(TWCStdIoMasterSettings_t *settings);
void TWCStdIoMasterDestroy(TWCStdIoMaster_t *p);

#ifdef __cplusplus
}
#endif
#endif
