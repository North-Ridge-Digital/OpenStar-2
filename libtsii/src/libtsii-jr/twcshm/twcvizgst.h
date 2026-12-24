/* twcvizgst.h -- original: i2jr\pc\src\i2jr_libtsii\twcshm\twcvizgst.h.
 * The frame bridge between the renderer (Viz, via libtsii-jr's Blender) and I2JPipeline:
 *   Global\TwcShmMemVizGst        128-byte TwcVizGstShm control block
 *   Global\TwcShmMemVizGstFrames  numFrames * frameSize frame slots (TwcShmQueue)
 *   Global\TwcShmMtxShmLock       guards timestamps and the queue
 *   Global\TwcShmEvtMaster/Slave  wake-ups in each direction
 *   Global\TwcShmMtxShmOneViz / ShmOnePipeline  single-instance locks
 * Layouts: libtsii-jr PDB UDTs; names as in G:\I2jPipeline\include\TwcVizGst.h.
 */
#ifndef TWCVIZGST_H
#define TWCVIZGST_H

#include "twcshmipc.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum TwcVizGstClientRole {
    TwcVizGstClientRole_Pipeline = 0,
    TwcVizGstClientRole_Viz = 1,
    TwcVizGstClientRole_Observer = 2
} TwcVizGstClientRole;

typedef enum TwcVizGstAudFmt {
    TwcVizGstAudFmt_22 = 0,         /* 2 ch in, 2 ch out */
    TwcVizGstAudFmt_62_lr = 1,      /* 6 ch rendered, take L/R */
    TwcVizGstAudFmt_62_dmx = 2,     /* 6 ch rendered, down-mix to 2 */
    TwcVizGstAudFmt_66 = 3,         /* 6 ch in, 6 ch out */
    TwcVizGstAudFmt_26 = 4,
    TwcVizGstAudFmt_ = 5
} TwcVizGstAudFmt;

typedef struct TwcVizGstTimestamp {     /* 16 */
    __int64 pts;                        /* GStreamer clock, ns (one 29.97 fps frame = 33366666) */
    int vitc;                           /* packed vitc int */
    int vitcSn;                         /* drop-frame serial time code */
} TwcVizGstTimestamp;

typedef struct __declspec(align(8)) TwcVizGstShm {     /* 128 */
    int numFrames;
    int frameSize;
    int vidWidth;
    int vidHeight;
    int vidOffset;                      /* video offset inside a frame slot */
    int audOffset;                      /* audio offset inside a frame slot */
    int audChans;
    volatile int ready[2];              /* [Pipeline], [Viz] */
    TwcVizGstTimestamp timestamp[2];    /* [0] pipeline output time, [1] renderer time */
    TwcShmQueueMcb frameQMcb;
    int fastMode;
    int totVizFrames;
    int vizConnects;
    int vizDups;
} TwcVizGstShm;

typedef struct __declspec(align(8)) TwcVizGstFrameHeader {   /* 48, at the start of each slot */
    TwcVizGstTimestamp timeStamp;
    __int64 timeDur;
    TwcVizGstAudFmt audFmt;
    int audSamples;
    unsigned char audLevel[8];
    int fillFrame;
} TwcVizGstFrameHeader;

typedef struct _TwcVizGstClient {       /* 80 */
    TwcVizGstClientRole role;
    TwcVizGstShm* shm;
    TwcShmMemory shrMem;
    TwcShmMutex shmMutex;
    TwcShmEvent lclEvent;
    TwcShmEvent rmtEvent;
    unsigned char* frames;
    TwcShmMemory framesShrMem;
    TwcShmQueueCcb frameQCcb;
} _TwcVizGstClient;

int TwcVizGstClient_Init(_TwcVizGstClient* m, TwcVizGstClientRole role);
int TwcVizGstClient_PipelineInit(_TwcVizGstClient* m, int numFrames, int frameSize, int vidWidth,
                                 int vidHeight, int vidOffset, int audOffset, int audChans);
int TwcVizGstClient_UpgradeToVizRole(_TwcVizGstClient* m);

#ifdef __cplusplus
}
#endif

#endif /* TWCVIZGST_H */
