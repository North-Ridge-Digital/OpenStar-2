/* TwcPrcMgr.h - types for the TwcPrcMgr (PRC file-player scheduler) CU,
 * ../I2jGstLib/prc/TwcPrcMgr.c.  DWARF-derived from I2JPipeline.exe
 * (see src/TwcPrcMgr.c header for provenance). */
#ifndef TWCPRCMGR_H
#define TWCPRCMGR_H

#include <glib.h>
#include <gst/gst.h>
#include <windows.h> /* HANDLE/DWORD */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */


/* DWARF enums (types_enums.h:58/:65/:370/:389); local copies guarded by the
 * umbrella's TWCTYPE macros (F1 dedupe -- same enumerators live in
 * TwcDwarfTypes.h and TwcShmRpc.h). */
#ifndef TWCTYPE_TwcShmRpcFilePlayerFmt_DEFINED
#define TWCTYPE_TwcShmRpcFilePlayerFmt_DEFINED
typedef enum { TwcShmRpcFilePlayerFmt_Default = 0, TwcShmRpcFilePlayerFmt_Sd704 = 1,
               TwcShmRpcFilePlayerFmt_Sd720 = 2, TwcShmRpcFilePlayerFmt_Hd = 3 } TwcShmRpcFilePlayerFmt;
#endif /* TWCTYPE_TwcShmRpcFilePlayerFmt_DEFINED */
#ifndef TWCTYPE_TwcShmRpcFilePlayerEnc_DEFINED
#define TWCTYPE_TwcShmRpcFilePlayerEnc_DEFINED
typedef enum { TwcShmRpcFilePlayerEnc_Default = 0, TwcShmRpcFilePlayerEnc_Mpeg2 = 1,
               TwcShmRpcFilePlayerEnc_H264 = 2 } TwcShmRpcFilePlayerEnc;
#endif /* TWCTYPE_TwcShmRpcFilePlayerEnc_DEFINED */
#ifndef TWCTYPE_TwcPrcPlayer_State_DEFINED
#define TWCTYPE_TwcPrcPlayer_State_DEFINED
typedef enum { TwcPrcPlayer_State_Idle = 0, TwcPrcPlayer_State_PreRoll1 = 1,
               TwcPrcPlayer_State_PreRoll2 = 2, TwcPrcPlayer_State_Playing = 3,
               TwcPrcPlayer_State_Stopping = 4, TwcPrcPlayer_State_Done = 5 } TwcPrcPlayer_State;
#endif /* TWCTYPE_TwcPrcPlayer_State_DEFINED */
#ifndef TWCTYPE_TwcPrcMgrState_DEFINED
#define TWCTYPE_TwcPrcMgrState_DEFINED
typedef enum { TwcPrcMgrState_Idle = 0, TwcPrcMgrState_Playing = 1,
               TwcPrcMgrState_Stopping = 2, TwcPrcMgrState_BtoBSwitching = 3 } TwcPrcMgrState;
#endif /* TWCTYPE_TwcPrcMgrState_DEFINED */

/* TwcLocalMutex and its functions: ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h
 * (DWARF decl_file :95; the TwcPrcMgr.c CU line table lists that header). */
#include "TwcShmIpc.h"

/* TwcShm RPC play-file request (../../../../I2JR_libtsii/TwcShm).  Fields
 * used in this CU: flags, id, filePath, fmt, enc, bcstPgm, vitcStart,
 * vitcEnd (opaque here). */

/* DWARF: ../I2jGstLib/prc/TwcPrcMgr.h:33 (size 64) - one playback job
 * (typedef TwcPrcSchedItem / _-suffixed alias TwcPrcSchedItem_ in DWARF). */
#ifndef TWCTYPE_TwcPrcSchedItem__DEFINED
#define TWCTYPE_TwcPrcSchedItem__DEFINED
typedef TwcPrcSchedItem TwcPrcSchedItem_;
#endif /* TWCTYPE_TwcPrcSchedItem__DEFINED */

/* DWARF: ../I2jGstLib/prc/TwcPrcMgr.h:76 (size 112) */
#ifndef TWCTAG_TwcPrcMgr_s_DEFINED
#define TWCTAG_TwcPrcMgr_s_DEFINED
struct TwcPrcMgr_s {
    GstElement     *pipeline;    /* +0 */
    TwcPrcPlPort   *pl_ports;    /* +4  2-entry port table */
    TwcPrcSettings *settings;    /* +8 */
    GstClock       *gstClock;    /* +12 */
    gint64          vizOffset;   /* +16 added to gst_clock_get_time */
    GQueue         *pend_queue;  /* +24 items being built (LOAD/PLAY) */
    GQueue         *sched_queue; /* +28 ready items sorted by start_ts */
    gint            sched_id;    /* +32 next id (starts 1000000000) */
    HANDLE          serviceThreadHandle; /* +36 */
    DWORD           serviceThreadID;     /* +40 */
    TwcPrcMgrState  state;       /* +44 */
    TwcLocalMutex   lock;        /* +48 (32 B) */
    TwcPrcPlayer   *cur_player;  /* +80 */
    TwcPrcPlayer   *nxt_player;  /* +84 B2B pre-started player */
    int             nxt_port;    /* +88 alternates 0/1 */
    int             traceFlags;  /* +92 bit 0 = verbose */
    int             num_scheduled; /* +96 */
    int             num_played;    /* +100 */
    int             num_dropped;   /* +104 */
};
#endif /* TWCTAG_TwcPrcMgr_s_DEFINED */

/* ---- prototypes: DWARF declaration DIEs, decl_file ../I2jGstLib/Prc/TwcPrcMgr.h ---- */
void TwcPrcMgr_Init(TwcPrcMgr *self);                                 /* :111 */
void TwcPrcMgr_Start(TwcPrcMgr *self);                                /* :114 */
void TwcPrcMgr_SetGstClock(TwcPrcMgr *self, GstClock *clock);         /* :117 */
void TwcPrcMgr_SetTraceFlags(TwcPrcMgr *self, int traceFlags);        /* :120 */
void TwcPrcMgr_PrintStatus(TwcPrcMgr *self);                          /* :123 */
int  TwcPrcMgr_SchedByPlayRq(TwcPrcMgr *self, TwcShmRpcPlayFileRqInfo *rq); /* :150 */

#endif /* TWCPRCMGR_H */
