/* twcvizgst.c -- original: i2jr\pc\src\i2jr_libtsii\twcshm\twcvizgst.c (compiled as C).
 * Addresses: libtsii-jr.dll. Evidence: decomp_native/libtsii-jr/by_module/TwcVizGst.c;
 * cross-reference G:\I2jPipeline\src\TwcVizGst.c.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "twcvizgst.h"

static TwcShmMutex oneViz;
static TwcShmMutex onePipeline;

static int TwcVizGstClient_InitFrameIo(_TwcVizGstClient* m, TwcVizGstClientRole role);

/* 0x10015980. Maps the control block; a Viz client also attaches to the frame queue. */
int TwcVizGstClient_Init(_TwcVizGstClient* m, TwcVizGstClientRole role)
{
    memset(m, 0, sizeof(_TwcVizGstClient));
    m->role = role;
    m->shm = (TwcVizGstShm*)TwcShmMemory_Init(&m->shrMem, "VizGst", 128);
    if (m->shm == NULL)
    {
        printf("TwcVizGstClient_Init: can't alloc shared mem\n");
        return 1;
    }
    if (TwcShmMutex_Init(&m->shmMutex, "ShmLock") != 0)
    {
        printf("TwcVizGstClient_Init: can't create mutex lock\n");
        return 1;
    }
    if (role == TwcVizGstClientRole_Viz)
        TwcVizGstClient_InitFrameIo(m, TwcVizGstClientRole_Viz);
    return 0;
}

/* 0x10015AA0. Non-pipeline roles block (1 s polls) until the pipeline has set ready[0]. */
static int TwcVizGstClient_InitFrameIo(_TwcVizGstClient* m, TwcVizGstClientRole role)
{
    const char* name;
    if (role != TwcVizGstClientRole_Pipeline)
    {
        printf("TwcVizGstClient_Init: Slave/Client is waiting for Master.\n");
        while (m->shm->ready[0] == 0)
            Sleep(1000);
    }
    if (role == TwcVizGstClientRole_Viz)
    {
        ++m->shm->vizConnects;
        if (TwcShmMutex_Init(&oneViz, "ShmOneViz") != 0)
        {
            printf("TwcVizGstClient_Init: can't create OneViz lock\n");
            return 1;
        }
        if (TwcShmMutex_Lock(&oneViz, 5000) != 0)
        {
            printf("TwcVizGstClient_Init: can't lock OneViz lock\n");
            ++m->shm->vizDups;
        }
    }
    m->frames = TwcShmMemory_Init(&m->framesShrMem, "VizGstFrames", m->shm->frameSize * m->shm->numFrames);
    if (m->frames == NULL)
    {
        printf("TwcVizGstClient_Init: can't alloc frame shared mem\n");
        return 1;
    }
    TwcShmQueue_ClientInit(&m->frameQCcb, &m->shm->frameQMcb, m->frames);
    if (m->shm->ready[role] != 0)
    {
        if (role != TwcVizGstClientRole_Pipeline)
        {
            printf("TwcVizGstClient_Init: Client restart.\n");
            TwcShmMutex_Lock(&m->shmMutex, -1);
            TwcShmQueue_ProducerRestart(&m->frameQCcb);
        }
        else
        {
            printf("TwcVizGstClient_Init: Master restart.\n");
            TwcShmMutex_Lock(&m->shmMutex, -1);
            TwcShmQueue_ConsumerRestart(&m->frameQCcb);
        }
        TwcShmMutex_Unlock(&m->shmMutex);
    }
    name = (role != TwcVizGstClientRole_Pipeline) ? "Slave" : "Master";
    if (TwcShmEvent_Init(&m->lclEvent, name) != 0)
    {
        printf("TwcVizGstClient_Init: can't create local event\n");
        return 1;
    }
    name = (role == TwcVizGstClientRole_Viz) ? "Master" : "Slave";
    if (TwcShmEvent_Init(&m->rmtEvent, name) != 0)
    {
        printf("TwcVizGstClient_Init: can't create remote event\n");
        return 1;
    }
    m->shm->ready[role] = 1;
    return 0;
}

/* 0x10015E50. Pipeline side (I2JPipeline); unused by libtsii-jr itself. */
int TwcVizGstClient_PipelineInit(_TwcVizGstClient* m, int numFrames, int frameSize, int vidWidth,
                                 int vidHeight, int vidOffset, int audOffset, int audChans)
{
    int rc;
    if (TwcShmMutex_Init(&onePipeline, "ShmOnePipeline") != 0)
    {
        printf("TwcVizGstClient_Init: can't create OnePipeline lock\n");
        return 1;
    }
    if (TwcShmMutex_Lock(&onePipeline, 5000) != 0)
    {
        printf("TwcVizGstClient_Init: can't lock OnePipeline lock\n");
        return 1;
    }
    rc = TwcVizGstClient_Init(m, TwcVizGstClientRole_Pipeline);
    if (rc != 0)
        return rc;
    m->shm->numFrames = numFrames;
    m->shm->frameSize = frameSize;
    m->shm->vidWidth = vidWidth;
    m->shm->vidHeight = vidHeight;
    m->shm->vidOffset = vidOffset;
    m->shm->audOffset = audOffset;
    m->shm->audChans = audChans;
    TwcShmQueue_SysInit(&m->shm->frameQMcb, numFrames, frameSize);
    return TwcVizGstClient_InitFrameIo(m, TwcVizGstClientRole_Pipeline);
}

/* 0x10015FF0 */
int TwcVizGstClient_UpgradeToVizRole(_TwcVizGstClient* m)
{
    if (m->role != TwcVizGstClientRole_Observer)
    {
        printf("TwcVizGstClient_UpgradeToVizRole: Not observer\n");
        return 1;
    }
    m->role = TwcVizGstClientRole_Viz;
    return TwcVizGstClient_InitFrameIo(m, TwcVizGstClientRole_Viz);
}
