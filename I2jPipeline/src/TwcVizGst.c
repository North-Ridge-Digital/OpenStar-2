/* ===========================================================================
 * TwcVizGst.c -- shared-memory frame client between I2jPipeline and VIZ.
 *
 * Purpose in the pipeline
 * -----------------------
 * libtsii ("TwcShm") glue used by the pipeline's visualization path: sets up
 * the "VizGst" shared memory control block and the "VizGstFrames" frame-slot
 * queue, and performs the master/slave handshake so the GStreamer side
 * (Pipeline role, frame producer) and the VIZ compositor side (Viz role,
 * consumer; Observer read-only) find each other across processes.
 *
 * Role/event naming observed in the code: the local event ("lclEvent") is
 * named "Master" for the Pipeline role and "Slave" otherwise; the remote event
 * ("rmtEvent") is named "Master" for the Viz role and "Slave" otherwise.
 *
 * Key data structures
 * -------------------
 * TwcVizGstClient, TwcVizGstShm, TwcVizGstFrameHeader (include/TwcVizGst.h);
 * TwcShm* primitives (TwcShmIpc.h of libtsii).
 *
 * GStreamer hooks
 * ---------------
 * None directly (plain libtsii module); the pipeline feeds frames into the
 * queue from its graphics/video path (see TwcFrameMux/TwcVideoMixer CUs).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcVizGst.c (Hex-Rays 9.4 export)
 * TwcVizGstClient_InitFrameIo is a __usercall (args in eax/edx in the binary:
 * GCC register-optimized file-local function) -- reconstructed as an ordinary
 * static C function.  IDA file-local labels oneViz_31721 / onePipeline_31737
 * are renamed to oneViz / onePipeline (the _NNNNN suffix disambiguates
 * same-named statics across CUs).  Functions are __cdecl (dropped) except the
 * __usercall above.
 * =========================================================================== */

#include <stdio.h>        /* puts */
#include <string.h>       /* memset */
#include <windows.h>      /* Sleep */
#include "TwcVizGst.h"

/* Cross-process single-instance guards (TwcShmMutex, file-static):
 * oneViz      -- serializes Viz-role attaches (vizConnects/vizDups counters).
 * onePipeline -- serializes Pipeline-role initialization. */
static TwcShmMutex oneViz;        /* IDA: oneViz_31721 */
static TwcShmMutex onePipeline;   /* IDA: onePipeline_31737 */

/* CU-local declaration (DWARF ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c:9;
 * register-optimized __usercall in the binary, ea 0x4036e8). */
static int TwcVizGstClient_InitFrameIo(TwcVizGstClient *m,
                                       TwcVizGstClientRole role);

/* ---------------------------------------------------------------------------
 * TwcVizGstClient_InitFrameIo  @ 0x4036e8 .. 0x40392e
 * (src ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c:9)
 * Set up the frame-slot shared memory ("VizGstFrames") and the frame queue for
 * one client role: slaves wait for the master's ready[0] flag, a Viz-role
 * attach is serialized with the "ShmOneViz" named mutex (counting connects /
 * duplicate attaches), and a re-attach restarts the queue end the role owns
 * (consumer restart for the Pipeline, producer restart for clients).
 * Returns 0 on success, 1 on failure.
 * --------------------------------------------------------------------------- */
static int TwcVizGstClient_InitFrameIo(TwcVizGstClient *m,
                                       TwcVizGstClientRole role)
{
  TwcVizGstShm *shm;
  unsigned char *frames;
  const char *lclName;     /* raw v6: local-event name */
  const char *rmtName;     /* raw v7: remote-event name */

  if ( role != TwcVizGstClientRole_Pipeline )
  {
    puts("TwcVizGstClient_Init: Slave/Client is waiting for Master.");
    for ( shm = m->shm; shm->ready[0] == 0; shm = m->shm )
      Sleep(0x3E8u);                       /* poll the master once a second */
    if ( role == TwcVizGstClientRole_Viz )
    {
      ++shm->vizConnects;
      if ( TwcShmMutex_Init(&oneViz, "ShmOneViz") != 0 )
      {
        puts("TwcVizGstClient_Init: can't create OneViz lock");
        return 1;
      }
      if ( TwcShmMutex_Lock(&oneViz, 5000) == 0 )
        goto refresh_shm;                  /* first Viz attach */
      puts("TwcVizGstClient_Init: can't lock OneViz lock");
      shm = m->shm;
      ++shm->vizDups;                      /* a Viz client is already attached */
    }
  }
refresh_shm:
  /* raw LABEL_2/LABEL_3: re-read m->shm before use (shm == m->shm on every
   * path here). */
  shm = m->shm;
  frames = TwcShmMemory_Init(&m->framesShrMem, "VizGstFrames",
                             shm->frameSize * shm->numFrames);
  m->frames = frames;
  if ( frames == NULL )
  {
    puts("TwcVizGstClient_Init: can't alloc frame shared mem");
    return 1;
  }
  TwcShmQueue_ClientInit(&m->frameQCcb, &m->shm->frameQMcb, frames);

  if ( m->shm->ready[role] == 0 )
  {
    /* first attach of this role */
    if ( role != TwcVizGstClientRole_Pipeline )
    {
      lclName = "Slave";
      goto init_events;
    }
    lclName = "Master";
    goto init_events;
  }

  /* ready[role] != 0: this role restarts its end of the queue */
  if ( role == TwcVizGstClientRole_Pipeline )
  {
    puts("TwcVizGstClient_Init: Master restart.");
    TwcShmMutex_Lock(&m->shmMutex, -1);
    TwcShmQueue_ConsumerRestart(&m->frameQCcb);
    TwcShmMutex_Unlock(&m->shmMutex);
    lclName = "Master";
  }
  else
  {
    puts("TwcVizGstClient_Init: Client restart.");
    TwcShmMutex_Lock(&m->shmMutex, -1);
    TwcShmQueue_ProducerRestart(&m->frameQCcb);
    TwcShmMutex_Unlock(&m->shmMutex);
    lclName = "Slave";
  }
init_events:
  if ( TwcShmEvent_Init(&m->lclEvent, lclName) != 0 )
  {
    puts("TwcVizGstClient_Init: can't create local event");
    return 1;
  }
  rmtName = "Master";
  if ( role != TwcVizGstClientRole_Viz )
    rmtName = "Slave";
  if ( TwcShmEvent_Init(&m->rmtEvent, rmtName) != 0 )
  {
    puts("TwcVizGstClient_Init: can't create remote event");
    return 1;
  }
  m->shm->ready[role] = 1;
  return 0;
}

/* ---------------------------------------------------------------------------
 * TwcVizGstClient_Init  @ 0x403930 .. 0x4039d8
 * (src ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c:101)
 * Client-side attach: create/open the "VizGst" control block and the
 * "ShmLock" mutex; Viz-role clients additionally bring up the frame I/O.
 * Returns 0 on success, 1 on failure.
 * --------------------------------------------------------------------------- */
int TwcVizGstClient_Init(TwcVizGstClient *m, TwcVizGstClientRole role)
{
  unsigned char *shm;

  memset(m, 0, sizeof(TwcVizGstClient));
  m->role = role;
  shm = TwcShmMemory_Init(&m->shrMem, "VizGst", 128);
  m->shm = (TwcVizGstShm *)shm;
  if ( shm == NULL )
  {
    puts("TwcVizGstClient_Init: can't alloc shared mem");
    return 1;
  }
  if ( TwcShmMutex_Init(&m->shmMutex, "ShmLock") != 0 )
  {
    puts("TwcVizGstClient_Init: can't create mutex lock");
    return 1;
  }
  if ( role == TwcVizGstClientRole_Viz )
    TwcVizGstClient_InitFrameIo(m, TwcVizGstClientRole_Viz);
  return 0;
}

/* ---------------------------------------------------------------------------
 * TwcVizGstClient_PipelineInit  @ 0x4039d8 .. 0x403b3e
 * (src ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c:135)
 * Master-side init (declared in TwcVizGst.h): serialized with the
 * "ShmOnePipeline" named mutex, publishes the frame geometry into the shared
 * control block, system-initializes the frame queue and hands over to
 * TwcVizGstClient_InitFrameIo.  Returns 0 on success, 1 on failure.
 * --------------------------------------------------------------------------- */
int TwcVizGstClient_PipelineInit(TwcVizGstClient *m, int numFrames,
                                 int frameSize, int vidWidth, int vidHeight,
                                 int vidOffset, int audOffset, int audChans)
{
  unsigned char *shm;
  TwcVizGstShm *shmp;

  if ( TwcShmMutex_Init(&onePipeline, "ShmOnePipeline") != 0 )
  {
    puts("TwcVizGstClient_Init: can't create OnePipeline lock");
    return 1;
  }
  if ( TwcShmMutex_Lock(&onePipeline, 5000) != 0 )
  {
    puts("TwcVizGstClient_Init: can't lock OnePipeline lock");
    return 1;
  }
  memset(m, 0, sizeof(TwcVizGstClient));
  shm = TwcShmMemory_Init(&m->shrMem, "VizGst", 128);
  m->shm = (TwcVizGstShm *)shm;
  if ( shm == NULL )
  {
    puts("TwcVizGstClient_Init: can't alloc shared mem");
    return 1;
  }
  if ( TwcShmMutex_Init(&m->shmMutex, "ShmLock") != 0 )
  {
    puts("TwcVizGstClient_Init: can't create mutex lock");
    return 1;
  }
  shmp = m->shm;
  shmp->numFrames = numFrames;
  shmp->frameSize = frameSize;
  shmp->vidWidth = vidWidth;
  shmp->vidHeight = vidHeight;
  shmp->vidOffset = vidOffset;
  shmp->audOffset = audOffset;
  shmp->audChans = audChans;
  TwcShmQueue_SysInit(&shmp->frameQMcb, numFrames, frameSize);
  return TwcVizGstClient_InitFrameIo(m, TwcVizGstClientRole_Pipeline);
}

/* ---------------------------------------------------------------------------
 * TwcVizGstClient_UpgradeToVizRole  @ 0x403b40 .. 0x403b77
 * (src ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c:176)
 * Promote an Observer client to the Viz role and bring up its frame I/O.
 * Returns 0 on success, 1 if the client is not an Observer.
 * --------------------------------------------------------------------------- */
int TwcVizGstClient_UpgradeToVizRole(TwcVizGstClient *m)
{
  if ( m->role == TwcVizGstClientRole_Observer )
  {
    m->role = TwcVizGstClientRole_Viz;
    return TwcVizGstClient_InitFrameIo(m, TwcVizGstClientRole_Viz);
  }
  puts("TwcVizGstClient_UpgradeToVizRole: Not observer");
  return 1;
}
