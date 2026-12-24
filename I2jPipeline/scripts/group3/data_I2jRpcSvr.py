# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jPipeline/I2jRpcSvr.c  (GROUP 3)

FILE = "I2jRpcSvr.c"
CU = "../I2jPipeline/I2jRpcSvr.c"

SRC_HEADER = r"""/* ===========================================================================
 * I2jRpcSvr.c -- out-of-process RPC / debug-command server (control plane)
 *
 * Purpose in the pipeline
 * -----------------------
 * Server side of the shared-memory RPC channel ("TwcLibTsiiPipeline") that
 * TWC.PipelineController (its PipelineProcess.cs) and other appliance-side
 * tools use to steer the running I2J pipeline: ask for status, schedule PRC
 * ("pre-recorded clip") playback, schedule VITC-timed actions and switch the
 * received broadcast program / Nielsen SID.  The wire protocol lives in the
 * not-recovered TwcShm/TwcShmRpc.h of I2JR_libtsii (see include/I2jRpcSvr.h
 * for the reconstructed request shapes).
 *
 * Key data structures
 * -------------------
 * - I2jRpcSvr (../I2jPipeline/I2jRpcSvr.h:14, size 188): server instance,
 *   embedded in/pointed from I2JPipeline.  Holds the TwcShmPipeServer, a
 *   TwcLocalMutex guarding a TwcShmRqPool (pending timer request pool) and a
 *   TwcShmRpcActiveRqMgr (armed requests), the timer thread handle/id and two
 *   volatile state strings (serverState/timerState) used as the live status
 *   shown by I2RpcSvr_Status.
 * - TwcShmRpcRqLe / TwcShmRpcRqInfo union (TwcShmRpc.h): the 28-byte request
 *   block; rq.base.fc selects the request kind (2=timer, 3=play-file,
 *   4=switch-program) and rq.base.rqType=1 marks a response.
 * - Time is the appliance serial timecode ("vitcSn", drop-frame 29.97):
 *   2589408 frames = one 24h day; deltas wrap modulo that.
 *
 * Threads / flow
 * --------------
 * - I2RpcSvr_Start runs the shm pipe server (its own RX thread calls back
 *   RemoteConnect/RemoteRx/RemoteDisconnect) and spawns I2RpcSvr_TimerThread,
 *   a Win32 thread that wakes every 10 ms, snapshots the two VITC time bases
 *   and replies to (then frees) every armed timer request whose serial TC has
 *   expired.  State strings "Sleep"/"Checking"/"Sending"/"Freeing" make that
 *   loop observable from I2RpcSvr_Status.
 * - RemoteRx is the request dispatcher into TwcPrcMgr (PRC scheduling),
 *   I2RpcSvr_SwitchProgram and I2RpcSvr_TimerRq.
 *
 * GStreamer hooks: none directly (no element/pads/properties in this CU);
 * it drives the pipeline through TwcTsPgmMgr, TwcPrcMgr and I2JPipeline.
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000), built
 *          ~Oct 2015; author string elsewhere in the binary: "Michael
 *          Rubinstein <mrubinstein@weather.com>".
 * CU     : ../I2jPipeline/I2jRpcSvr.c   (DWARF .debug_info CU)
 * Funcs  : 13, at 0x00479a8c .. 0x0047a381.  Each function below keeps its
 *          address + original source line + DWARF DIE locator.  Function
 *          bodies are the Hex-Rays export of the DWARF-annotated asm with
 *          mechanical type/name normalization; every semantic touch-up is
 *          marked INFERRED at the point of inference.
 * ===========================================================================*/"""

INCLUDES = [
    '#include "I2jRpcSvr.h"',
    "#include <windows.h>",
    "#include <string.h>",
    "#include <stdlib.h>",
    "#include <glib.h>",
    '#include "I2JPipeline.h"',
    '#include "TwcShmIpc.h"',
    '#include "TwcShmRpc.h"',
    '#include "TwcVitc.h"',
    '#include "TwcSys.h"',
    '#include "TwcTsPgmMgr.h"',
    '#include "TwcPrcMgr.h"',
]

SRC_PRELUDE = r"""/* Prototype as it stood at ../I2jPipeline/I2jRpcSvr.c:108 (defined in another
 * CU; no DWARF body in this one).  See the two INFERRED notes below. */
extern void GetProcessName(unsigned long pid, char *buf, int bufSz);"""

H_INTRO = r"""/* ===========================================================================
 * I2jRpcSvr.h -- reconstructed interface of ../I2jPipeline/I2jRpcSvr.c
 *
 * Shared-memory RPC server ("TwcLibTsiiPipeline") that lets TWC's
 * PipelineController steer the running pipeline: status, PRC play-file
 * scheduling, VITC-timed requests and broadcast program / Nielsen SID
 * switching.  I2jRpcSvr is the per-pipeline server instance (I2jRpcSvr_Init /
 * I2RpcSvr_Start); request dispatch is I2RpcSvr_RemoteRx.
 *
 * Request wire shapes reconstructed from DWARF use-sites (original header
 * ../I2jPipeline/I2jRpcSvr.h and I2JR_libtsii/TwcShm/TwcShmRpc.h were not
 * recovered; field offsets come from .debug_info and are marked +off):
 *   rqType / fc (first dword, TwcShmRpcRqBase):  2 = timer request
 *                                                3 = play-file request
 *                                                4 = switch-program request
 *                                                1 = response (server -> client)
 * Traceability: types from .debug_info (decl lines cited per type), function
 * prototypes carry their entry addresses in I2JPipeline.exe (base 0x400000).
 * ===========================================================================*/"""

H_INCLUDES = [
    "#include <windows.h>",
    '#include "TwcShmIpc.h"',
    '#include "TwcShmRpc.h"',
]

H_DECLS = r"""/* forward decl (full type in ../I2jPipeline/I2JPipeline.h) */
typedef struct I2JPipeline_s I2JPipeline;"""

SUMMARIES = {
    "I2RpcSvr_ClientMatchFn":
        "Match predicate for TwcShmRpcActiveRqMgr_FindMatchingRqs: select armed "
        "requests owned by the disconnecting client (rq.base.clientId == userData).",
    "I2RpcSvr_TimerThread":
        "Win32 timer thread (noreturn): every 10 ms snapshot both VITC serial-TC "
        "counters and reply to + free every armed timer request whose time has "
        "come; serverState-style progress is exposed via self->timerState.",
    "I2RpcSvr_RemoteDisconnect":
        "Pipe-server disconnect callback: log the client PID, drop all its armed "
        "requests, decrement numClients, restore state string 'Idle'.",
    "I2RpcSvr_TimerCancelMatchFn":
        "Match predicate: find a pending timer request (fc == 2) by the cancel "
        "key carried in TwcShmRpcTimerRqInfo (handle, time, timeSource).",
    "I2RpcSvr_TimeExpiredMatchFn":
        "Match predicate: armed timer whose expTime has been reached by the "
        "current serial TC of its time source (deltas wrap in a 24h drop-frame "
        "day = 2589408 frames).",
    "I2RpcSvr_RemoteConnect":
        "Pipe-server connect callback: log client PID + image name, count the "
        "client (always returns 0 = accept).",
    "I2RpcSvr_Init":
        "Zero-init the server instance, attach the owning I2JPipeline, open the "
        "'TwcLibTsiiPipeline' shm pipe with the three callbacks, init mutex, "
        "request pool and active-request manager.",
    "I2RpcSvr_Start":
        "Start the shm pipe server and spawn I2RpcSvr_TimerThread (CreateThread, "
        "id saved in timerThreadID).",
    "I2RpcSvr_Status":
        "Console dump of server health: state strings, request-pool size/free/"
        "mallocs, armed request count and the PID (+image name) per client.",
    "I2RpcSvr_TimerRq":
        "Arm (timerOp 0 = absolute serial TC, 1 = time delta from the source's "
        "current VITC) or cancel (timerOp 2) a client timer request; armed "
        "requests live in the pool/active mgr until the timer thread fires them.",
    "I2RpcSvr_PlayFileRq":
        "Forward a play-file request to the PRC manager scheduler "
        "(TwcPrcMgr_SchedByPlayRq on pipeline->prc_mgr).",
    "I2RpcSvr_SwitchProgram":
        "Handle a switch-program request: convert the requested VITC into a "
        "stream PTS, optionally switch the Nielsen SID (flags&1) and/or the "
        "broadcast program via TwcTsPgmMgr (flags&2), then TX the 36-byte "
        "response (rc = OK/Error/BadPgm/NotNeeded) back to the client.",
    "I2RpcSvr_RemoteRx":
        "Pipe-server RX dispatcher on TwcShmRpcRqBase.fc: 2=timer, 3=play-file "
        "(-> PRC scheduler), 4=switch-program; counts requests and flips the "
        "state string to 'Processing Rx' while working.",
}

# Semantic cleanups (applied to the raw export before mechanical transforms).
EDITS = [
    # ---- I2RpcSvr_RemoteConnect: typed self + missing GetProcessName note ----
    ("""{
  char imgName[268]; // [esp+10h] [ebp-10Ch] BYREF

  imgName[0] = 0;
  g_printerr((I2JPipeline *)"I2jRpcSvr: Connected PID %d (%s)\\n", remote->processId, imgName);
  ++*((_DWORD *)client_data + 45);
  return 0;
}""",
     """{
  I2jRpcSvr *self = (I2jRpcSvr *)client_data;
  char imgName[268];

  imgName[0] = 0;
  /* INFERRED (marked): the original filled imgName with the client's process
   * image name via GetProcessName(remote->processId, imgName, sizeof(imgName))
   * (prototype at ../I2jPipeline/I2jRpcSvr.c:108). The call is absent from the
   * Hex-Rays output although imgName is printed below. */
  g_printerr((I2JPipeline *)"I2jRpcSvr: Connected PID %d (%s)\\n", remote->processId, imgName);
  ++self->numClients;
  return 0;
}"""),

    # ---- I2RpcSvr_RemoteDisconnect: field access via typed self ----
    ("""{
  TwcShmRpcRqLe *MatchingRqs; // eax

  g_printerr((I2JPipeline *)"I2jRpcSvr: Disconnected PID %d\\n", remote->processId);
  *((_DWORD *)client_data + 28) = "Client Disconnecting";
  TwcLocalMutex_Lock((TwcLocalMutex *)(client_data + 116));
  MatchingRqs = TwcShmRpcActiveRqMgr_FindMatchingRqs(
                  (TwcShmRpcActiveRqMgr *)client_data + 20,
                  (unsigned __int8 *)remote,
                  I2RpcSvr_ClientMatchFn);
  TwcShmRqPool_FreeSList((TwcShmRqPool *)(client_data + 148), MatchingRqs);
  TwcLocalMutex_Unlock((TwcLocalMutex *)(client_data + 116));
  --*((_DWORD *)client_data + 45);
  *((_DWORD *)client_data + 28) = "Idle";
}""",
     """{
  I2jRpcSvr *self = (I2jRpcSvr *)client_data;
  TwcShmRpcRqLe *matchingRqs;

  g_printerr((I2JPipeline *)"I2jRpcSvr: Disconnected PID %d\\n", remote->processId);
  self->serverState = "Client Disconnecting";
  TwcLocalMutex_Lock(&self->lock);
  matchingRqs = TwcShmRpcActiveRqMgr_FindMatchingRqs(
                  &self->rqActv,
                  (unsigned __int8 *)remote,
                  I2RpcSvr_ClientMatchFn);
  TwcShmRqPool_FreeSList(&self->rqPool, matchingRqs);
  TwcLocalMutex_Unlock(&self->lock);
  --self->numClients;
  self->serverState = "Idle";
}"""),

    # ---- I2RpcSvr_TimeExpiredMatchFn: explain the DF-day wrap constants ----
    ("""  if ( rq->rq.base.fc != 2 )
    return 0;
  v3 = rq->rq.timerExt.expTime - *(_DWORD *)&userData[4 * rq->rq.timer.timeSource];""",
     """  if ( rq->rq.base.fc != 2 )
    return 0;
  /* Signed delta of serial TCs; a 29.97fps drop-frame day is 2589408 frames,
   * so deltas larger than half a day (1294704) wrap the other way. */
  v3 = rq->rq.timerExt.expTime - *(_DWORD *)&userData[4 * rq->rq.timer.timeSource];"""),

    # ---- I2RpcSvr_TimerThread: whole prologue + loop cleaned to typed fields ----
    ("""{
  int v1; // esi
  int v2; // ebx
  int v3; // eax
  int v4; // eax
  TwcShmRpcRqLe *i; // ebx
  TwcShmPipeServerRemote *clientId; // eax
  int v7; // [esp+18h] [ebp-174h]
  TwcLocalMutex *lpCriticalSection; // [esp+1Ch] [ebp-170h]
  TwcShmRpcRqLe *rqs; // [esp+20h] [ebp-16Ch]
  int v10; // [esp+24h] [ebp-168h]
  _DWORD vitcSn[5]; // [esp+30h] [ebp-15Ch] BYREF
  _DWORD rsp[82]; // [esp+44h] [ebp-148h] BYREF

  TwcSys_RegisterThread("I2RpcSvr", *((_DWORD *)lpParam + 43));
  v1 = -1;
  v2 = -1;
  lpCriticalSection = (TwcLocalMutex *)((char *)lpParam + 116);
  while ( 1 )
  {
    *((_DWORD *)lpParam + 44) = "Sleep";
    Sleep(0xAu);
    v3 = *(_DWORD *)(*(_DWORD *)lpParam + 1524);
    v7 = *(_DWORD *)(v3 + 52);
    vitcSn[0] = v7;
    v4 = *(_DWORD *)(v3 + 68);
    v10 = v4;
    vitcSn[1] = v4;
    if ( v7 != v2 || v4 != v1 )
    {
      *((_DWORD *)lpParam + 44) = "Checking";
      TwcLocalMutex_Lock(lpCriticalSection);
      rqs = TwcShmRpcActiveRqMgr_FindMatchingRqs(
              (TwcShmRpcActiveRqMgr *)lpParam + 20,
              (unsigned __int8 *)vitcSn,
              I2RpcSvr_TimeExpiredMatchFn);
      TwcLocalMutex_Unlock(lpCriticalSection);
      if ( rqs != nullptr )
      {
        *((_DWORD *)lpParam + 44) = "Sending";
        for ( i = rqs; i != nullptr; i = (TwcShmRpcRqLe *)i->links.next )
        {
          clientId = (TwcShmPipeServerRemote *)i->rq.base.clientId;
          qmemcpy(rsp, &i->rq, 0x1Cu);
          rsp[1] = 1;
          TwcShmPipeServerRemote_TxAsynch(clientId, (unsigned __int8 *)rsp, 28);
        }
        *((_DWORD *)lpParam + 44) = "Freeing";
        TwcLocalMutex_Lock(lpCriticalSection);
        TwcShmRqPool_FreeSList((TwcShmRqPool *)((char *)lpParam + 148), rqs);
        TwcLocalMutex_Unlock(lpCriticalSection);
      }
    }
    v1 = v10;
    v2 = v7;
  }
}""",
     """{
  I2jRpcSvr *self = (I2jRpcSvr *)lpParam;
  gint32 prevTs1;                /* was v1: last seen timestamp[1].vitcSn */
  gint32 prevTs0;                /* was v2: last seen timestamp[0].vitcSn */
  TwcVizGstShm *vizShm;          /* was v3 */
  gint32 ts0;                    /* was v7 */
  gint32 ts1;                    /* was v10 */
  TwcShmRpcRqLe *i;
  TwcShmPipeServerRemote *clientId;
  TwcLocalMutex *lpCriticalSection;
  TwcShmRpcRqLe *rqs;
  guint32 vitcSn[5];             /* match key {ts0,ts1} for timeSource 0/1 (rest unused) */
  guint32 rsp[82];               /* 28-byte TwcShmRpcRqInfo response copy */

  TwcSys_RegisterThread("I2RpcSvr", self->timerThreadID);
  prevTs1 = -1;
  prevTs0 = -1;
  lpCriticalSection = &self->lock;
  while ( 1 )
  {
    self->timerState = "Sleep";
    Sleep(0xAu);
    vizShm = self->pipeline->vizGstClient.shm;
    ts0 = vizShm->timestamp[0].vitcSn;   /* raw *(shm+52) */
    vitcSn[0] = ts0;
    ts1 = vizShm->timestamp[1].vitcSn;   /* raw *(shm+68) */
    vitcSn[1] = ts1;
    if ( ts0 != prevTs0 || ts1 != prevTs1 )
    {
      self->timerState = "Checking";
      TwcLocalMutex_Lock(lpCriticalSection);
      rqs = TwcShmRpcActiveRqMgr_FindMatchingRqs(
              &self->rqActv,
              (unsigned __int8 *)vitcSn,
              I2RpcSvr_TimeExpiredMatchFn);
      TwcLocalMutex_Unlock(lpCriticalSection);
      if ( rqs != NULL )
      {
        self->timerState = "Sending";
        for ( i = rqs; i != NULL; i = (TwcShmRpcRqLe *)i->links.next )
        {
          clientId = (TwcShmPipeServerRemote *)i->rq.base.clientId;
          memcpy(rsp, &i->rq, 0x1Cu);
          rsp[1] = 1;            /* base.rqType = 1: this is the response */
          TwcShmPipeServerRemote_TxAsynch(clientId, (unsigned __int8 *)rsp, 28);
        }
        self->timerState = "Freeing";
        TwcLocalMutex_Lock(lpCriticalSection);
        TwcShmRqPool_FreeSList(&self->rqPool, rqs);
        TwcLocalMutex_Unlock(lpCriticalSection);
      }
    }
    prevTs1 = ts1;
    prevTs0 = ts0;
  }
}"""),

    # ---- I2RpcSvr_Status: GetProcessName note ----
    ("""      imgName[0] = 0;
      g_print("PID: %d (%s)\\n", pids[v4++], imgName);""",
     """      imgName[0] = 0;
      /* INFERRED (marked): the original filled imgName via
       * GetProcessName(pids[i], imgName, ...) (prototype at
       * ../I2jPipeline/I2jRpcSvr.c:108); the call is not in the Hex-Rays
       * output although imgName is printed below. */
      g_print("PID: %d (%s)\\n", pids[v4++], imgName);"""),

    # ---- I2RpcSvr_TimerRq: timerOp semantics ----
    ("""  if ( tmrRq->timerOp == 2 )
  {""",
     """  if ( tmrRq->timerOp == 2 )   /* 2 = cancel: drop matching armed request(s) */
  {"""),
    ("""      if ( timerOp != 0 )
      {
        if ( timerOp == 1 )
          v3->rq.timerExt.expTime = vitcToNextValidSerialTc(""",
     """      if ( timerOp != 0 )
      {
        if ( timerOp == 1 )   /* 1: time is a delta from the source's current VITC */
          v3->rq.timerExt.expTime = vitcToNextValidSerialTc("""),
    ("""      else
      {
        v3->rq.timerExt.expTime = vitcToNextValidSerialTc(time, 1);
      }""",
     """      else
      {
        /* 0: time is the absolute serial TC to expire at */
        v3->rq.timerExt.expTime = vitcToNextValidSerialTc(time, 1);
      }"""),

    # ---- I2RpcSvr_SwitchProgram: flag bits + frame->PTS math ----
    ("""  if ( (flags & 4) != 0 )
  {""",
     """  if ( (flags & 4) != 0 )   /* &4: switch 'now' (no switchTime given) */
  {"""),
    ("""    sw_ts = sysTs.pts + 2 * v11 / 3 + 33366666LL * v11;""",
     """    /* frame delta -> stream PTS: 33,366,666 ns per 29.97fps frame + 2/3 ns
     * per frame fine trim; 2589408 frames = one drop-frame day. */
    sw_ts = sysTs.pts + 2 * v11 / 3 + 33366666LL * v11;"""),
    ("""  if ( (flags & 1) != 0 )
  {
    I2jPipeline_AnfSwitchNielsenSid(pipeline, swRq->nielId != 0, sw_ts);""",
     """  if ( (flags & 1) != 0 )   /* &1: also switch the ANF/Nielsen SID */
  {
    I2jPipeline_AnfSwitchNielsenSid(pipeline, swRq->nielId != 0, sw_ts);"""),
    ("""  if ( (flags & 2) != 0 )
  {
    pgm_mgr = pipeline->pgm_mgr;""",
     """  if ( (flags & 2) != 0 )   /* &2: switch the received broadcast program */
  {
    pgm_mgr = pipeline->pgm_mgr;"""),

    # ---- I2RpcSvr_RemoteRx: dispatcher cleanup ----
    ("""{
  int v5; // eax

  *((_DWORD *)client_data + 28) = "Processing Rx";
  v5 = *(_DWORD *)data;
  if ( *(_DWORD *)data == 3 )
  {
    TwcPrcMgr_SchedByPlayRq((TwcPrcMgr *)(*(_DWORD *)client_data + 840), (TwcShmRpcPlayFileRqInfo *)data);
  }
  else if ( v5 == 4 )
  {
    I2RpcSvr_SwitchProgram((I2jRpcSvr *)client_data, remote, (TwcShmRpcSwitchProgramRqInfo *)data);
  }
  else if ( v5 == 2 )
  {
    I2RpcSvr_TimerRq((I2jRpcSvr *)client_data, remote, (TwcShmRpcTimerRqInfo *)data);
  }
  ++*((_DWORD *)client_data + 46);
  *((_DWORD *)client_data + 28) = "Idle";
}""",
     """{
  I2jRpcSvr *self = (I2jRpcSvr *)client_data;
  guint32 fc;

  self->serverState = "Processing Rx";
  fc = *(_DWORD *)data;             /* TwcShmRpcRqBase.fc = request function code */
  if ( *(_DWORD *)data == 3 )       /* 3 = play-file -> PRC scheduler */
  {
    TwcPrcMgr_SchedByPlayRq(&self->pipeline->prc_mgr, (TwcShmRpcPlayFileRqInfo *)data);
  }
  else if ( fc == 4 )               /* 4 = switch-program */
  {
    I2RpcSvr_SwitchProgram(self, remote, (TwcShmRpcSwitchProgramRqInfo *)data);
  }
  else if ( fc == 2 )               /* 2 = timer request */
  {
    I2RpcSvr_TimerRq(self, remote, (TwcShmRpcTimerRqInfo *)data);
  }
  ++self->numRequests;
  self->serverState = "Idle";
}"""),
]
