/* ===========================================================================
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
 * ===========================================================================*/

#include "I2jBuildConfig.h"
#include "I2jRpcSvr.h"
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <glib.h>
#include "I2JPipeline.h"
#include "TwcShmIpc.h"
#include "TwcShmRpc.h"
#include "TwcVitc.h"
#include "TwcSys.h"
#include "TwcTsPgmMgr.h"
#include "TwcPrcMgr.h"

/* GetProcessName -- orig ../I2jPipeline/I2jRpcSvr.c:108 (DWARF: inline, params
 *   pid, buf, bufSz; no out-of-line copy in either build).
 *   jr (I2J_HAVE_VISTA_API; inlined in I2RpcSvr_RemoteConnect 0x47f53c and
 *     I2RpcSvr_Status 0x47f6d4): buf = "?", then the full image path of pid via
 *     OpenProcess(0x1000 = PROCESS_QUERY_LIMITED_INFORMATION) +
 *     QueryFullProcessImageNameA (declared by the Jr CU itself at :21, absent
 *     from the MinGW 4.7 headers) + CloseHandle.
 *   hd: buf[0] = 0 -- the Vista body is compiled out.
 *   Both callers pass a size of 256 (INFERRED as the bufSz argument; the
 *   buffers are larger). */
static inline void GetProcessName(unsigned long pid, char *buf, int bufSz)
{
#ifdef I2J_HAVE_VISTA_API
  DWORD size = (DWORD)bufSz;
  HANDLE h;

  strcpy(buf, "?");
  h = OpenProcess(0x1000 /* PROCESS_QUERY_LIMITED_INFORMATION */, FALSE, pid);
  if ( h != NULL )
  {
    QueryFullProcessImageNameA(h, 0, buf, &size);
    CloseHandle(h);
  }
#else
  (void)pid;
  (void)bufSz;
  buf[0] = 0;
#endif
}

/* I2RpcSvr_ClientMatchFn @ 0x479a8c   [0x00479a8c .. 0x00479a9e]
 *   orig ../I2jPipeline/I2jRpcSvr.c:198   DWARF .debug_info+0x1cc288
 *   Match predicate for TwcShmRpcActiveRqMgr_FindMatchingRqs: select armed
 *     requests owned by the disconnecting client (rq.base.clientId ==
 *     userData).
 */
int __cdecl I2RpcSvr_ClientMatchFn(guint8 *userData, TwcShmRpcRqLe *rq)
{
  return rq->rq.base.clientId == userData;
}

/* I2RpcSvr_TimerThread @ 0x479aa0   [0x00479aa0 .. 0x00479c52]
 *   orig ../I2jPipeline/I2jRpcSvr.c:496   DWARF .debug_info+0x1cc2d4
 *   Win32 timer thread (noreturn): every 10 ms snapshot both VITC serial-TC
 *     counters and reply to + free every armed timer request whose time has
 *     come; serverState-style progress is exposed via self->timerState.
 */
DWORD WINAPI I2RpcSvr_TimerThread(LPVOID lpParam)
{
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
              (guint8 *)vitcSn,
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
          TwcShmPipeServerRemote_TxAsynch(clientId, (guint8 *)rsp, 28);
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
}

/* I2RpcSvr_RemoteDisconnect @ 0x479c54   [0x00479c54 .. 0x00479ccf]
 *   orig ../I2jPipeline/I2jRpcSvr.c:206   DWARF .debug_info+0x1cc4bc
 *   Pipe-server disconnect callback: log the client PID, drop all its armed
 *     requests, decrement numClients, restore state string 'Idle'.
 */
void __cdecl I2RpcSvr_RemoteDisconnect(
        guint8 *client_data,
        TwcShmPipeServer *server,
        TwcShmPipeServerRemote *remote)
{
  I2jRpcSvr *self = (I2jRpcSvr *)client_data;
  TwcShmRpcRqLe *matchingRqs;

  g_printerr("I2jRpcSvr: Disconnected PID %d\n", remote->processId);
  self->serverState = "Client Disconnecting";
  TwcLocalMutex_Lock(&self->lock);
  matchingRqs = TwcShmRpcActiveRqMgr_FindMatchingRqs(
                  &self->rqActv,
                  (guint8 *)remote,
                  I2RpcSvr_ClientMatchFn);
  TwcShmRqPool_FreeSList(&self->rqPool, matchingRqs);
  TwcLocalMutex_Unlock(&self->lock);
  --self->numClients;
  self->serverState = "Idle";
}

/* I2RpcSvr_TimerCancelMatchFn @ 0x479cd0   [0x00479cd0 .. 0x00479d09]
 *   orig ../I2jPipeline/I2jRpcSvr.c:275   DWARF .debug_info+0x1cc5ba
 *   Match predicate: find a pending timer request (fc == 2) by the cancel
 *     key carried in TwcShmRpcTimerRqInfo (handle, time, timeSource).
 */
int __cdecl I2RpcSvr_TimerCancelMatchFn(guint8 *userData, TwcShmRpcRqLe *rq)
{
  return rq->rq.base.fc == 2
      && rq->rq.timer.handle == *((guint32 *)userData + 6)
      && rq->rq.timer.time == *((guint32 *)userData + 5)
      && rq->rq.timer.timeSource == userData[16];
}

/* I2RpcSvr_TimeExpiredMatchFn @ 0x479d0c   [0x00479d0c .. 0x00479d56]
 *   orig ../I2jPipeline/I2jRpcSvr.c:479   DWARF .debug_info+0x1cc615
 *   Match predicate: armed timer whose expTime has been reached by the
 *     current serial TC of its time source (deltas wrap in a 24h drop-frame
 *     day = 2589408 frames).
 */
int __cdecl I2RpcSvr_TimeExpiredMatchFn(guint8 *userData, TwcShmRpcRqLe *rq)
{
  signed int v3;

  if ( rq->rq.base.fc != 2 )
    return 0;
  /* Signed delta of serial TCs; a 29.97fps drop-frame day is 2589408 frames,
   * so deltas larger than half a day (1294704) wrap the other way. */
  v3 = rq->rq.timerExt.expTime - *(guint32 *)&userData[4 * rq->rq.timer.timeSource];
  if ( v3 > 1294704 )
    return v3 - 2589408 <= 0;
  if ( v3 <= -1294705 )
    v3 += 2589408;
  return v3 <= 0;
}

/* I2RpcSvr_RemoteConnect @ 0x479d58   [0x00479d58 .. 0x00479d9d]   (jr: 0x47f53c .. 0x47f5dd)
 *   orig ../I2jPipeline/I2jRpcSvr.c:179   DWARF .debug_info+0x1cc6b9
 *   Pipe-server connect callback: log client PID + image name, count the
 *     client (always returns 0 = accept).
 */
int __cdecl I2RpcSvr_RemoteConnect(
        guint8 *client_data,
        TwcShmPipeServer *server,
        TwcShmPipeServerRemote *remote)
{
  I2jRpcSvr *self = (I2jRpcSvr *)client_data;
  char imgName[268];

  GetProcessName(remote->processId, imgName, 256);
  g_printerr("I2jRpcSvr: Connected PID %d (%s)\n", remote->processId, imgName);
  ++self->numClients;
  return 0;
}

/* I2RpcSvr_Init @ 0x479da0   [0x00479da0 .. 0x00479e27]
 *   orig ../I2jPipeline/I2jRpcSvr.c:66   DWARF .debug_info+0x1cc753
 *   Zero-init the server instance, attach the owning I2JPipeline, open the
 *     'TwcLibTsiiPipeline' shm pipe with the three callbacks, init mutex,
 *     request pool and active-request manager.
 */
void __cdecl I2RpcSvr_Init(I2jRpcSvr *self, I2JPipeline *pipeline)
{
  memset(self, 0, sizeof(I2jRpcSvr));
  self->pipeline = pipeline;
  TwcShmPipeServer_Init(
    &self->spServer,
    "TwcLibTsiiPipeline",
    (guint8 *)self,
    I2RpcSvr_RemoteConnect,
    I2RpcSvr_RemoteDisconnect,
    I2RpcSvr_RemoteRx);
  TwcLocalMutex_Init(&self->lock);
  TwcShmRqPool_Init(&self->rqPool);
  TwcShmRpcActiveRqMgr_Init(&self->rqActv);
  self->serverState = "Initial";
  self->timerState = "Initial";
}

/* I2RpcSvr_Start @ 0x479e28   [0x00479e28 .. 0x00479e91]
 *   orig ../I2jPipeline/I2jRpcSvr.c:86   DWARF .debug_info+0x1cc816
 *   Start the shm pipe server and spawn I2RpcSvr_TimerThread (CreateThread,
 *     id saved in timerThreadID).
 */
void __cdecl I2RpcSvr_Start(I2jRpcSvr *self)
{
  HANDLE Thread;

  TwcShmPipeServer_Start(&self->spServer);
  Thread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)I2RpcSvr_TimerThread, self, 0, &self->timerThreadID);
  self->timerThreadHandle = Thread;
  if ( Thread == NULL )
    g_printerr("I2jRpcSvr: Can't create timer thread\n");
}

/* I2RpcSvr_Status @ 0x479e94   [0x00479e94 .. 0x00479f6c]   (jr: 0x47f6d4 .. 0x47f819)
 *   orig ../I2jPipeline/I2jRpcSvr.c:131   DWARF .debug_info+0x1cc8a2
 *   Console dump of server health: state strings, request-pool
 *     size/free/mallocs, armed request count and the PID (+image name) per
 *     client.
 */
void __cdecl I2RpcSvr_Status(I2jRpcSvr *self)
{
  int FreeSize;
  int mallocs;
  int RemotePids;
  int v4;
  int Size;
  unsigned int *pids;
  char imgName[284];

  TwcLocalMutex_Lock(&self->lock);
  FreeSize = TwcShmRqPool_GetFreeSize(&self->rqPool);
  mallocs = self->rqPool.mallocs;
  Size = TwcShmRpcActiveRqMgr_GetSize(&self->rqActv);
  TwcLocalMutex_Unlock(&self->lock);
  g_print(
    "\n"
    "Server State:         %s\n"
    "Timer State:          %s\n"
    "Pool Size:            %d\n"
    "Pool Free:            %d\n"
    "Active:               %d\n",
    (const char *)self->serverState,
    (const char *)self->timerState,
    mallocs,
    FreeSize,
    Size);
  RemotePids = TwcShmPipeServer_GetRemotePids(&self->spServer, &pids);
  if ( RemotePids > 0 )
  {
    v4 = 0;
    do
    {
      GetProcessName(pids[v4], imgName, 256);
      g_print("PID: %d (%s)\n", pids[v4++], imgName);
    }
    while ( v4 != RemotePids );
  }
  if ( pids != NULL )
    free(pids);
}

/* I2RpcSvr_TimerRq @ 0x479f6c   [0x00479f6c .. 0x0047a08a]
 *   orig ../I2jPipeline/I2jRpcSvr.c:292   DWARF .debug_info+0x1cca19
 *   Arm (timerOp 0 = absolute serial TC, 1 = time delta from the source's
 *     current VITC) or cancel (timerOp 2) a client timer request; armed
 *     requests live in the pool/active mgr until the timer thread fires them.
 */
void __cdecl I2RpcSvr_TimerRq(I2jRpcSvr *self, TwcShmPipeServerRemote *remote, TwcShmRpcTimerRqInfo *tmrRq)
{
  TwcShmRpcRqLe *v3;
  TwcShmRpcRqLe *v4;
  unsigned int time;
  guint8 timerOp;
  TwcShmRpcRqLe *MatchingRqs;
  I2JPipeline *pipeline;

  TwcLocalMutex_Lock(&self->lock);
  if ( tmrRq->timerOp == 2 )   /* 2 = cancel: drop matching armed request(s) */
  {
    tmrRq->base.clientId = (guint8 *)remote;
    MatchingRqs = TwcShmRpcActiveRqMgr_FindMatchingRqs(
                    &self->rqActv,
                    (guint8 *)tmrRq,
                    I2RpcSvr_TimerCancelMatchFn);
    TwcShmRqPool_FreeSList(&self->rqPool, MatchingRqs);
  }
  else
  {
    pipeline = self->pipeline;
    v3 = TwcShmRqPool_Alloc(&self->rqPool);
    v4 = v3;
    if ( v3 != NULL )
    {
      memcpy(&v3->rq, tmrRq, 0x1Cu);
      v3->rq.base.clientId = (guint8 *)remote;
      time = v3->rq.timer.time;
      timerOp = v3->rq.timer.timerOp;
      if ( timerOp != 0 )
      {
        if ( timerOp == 1 )   /* 1: time is a delta from the source's current VITC */
          v3->rq.timerExt.expTime = vitcToNextValidSerialTc(
                                      pipeline->vizGstClient.shm->timestamp[v3->rq.timer.timeSource].vitc,
                                      1)
                                  + time;
      }
      else
      {
        /* 0: time is the absolute serial TC to expire at */
        v3->rq.timerExt.expTime = vitcToNextValidSerialTc(time, 1);
      }
      TwcShmRpcActiveRqMgr_ActivateRq(&self->rqActv, v4);
    }
    else
    {
      g_printerr("I2jRpcSvr: Can't allocate request from pool\n");
    }
  }
  TwcLocalMutex_Unlock(&self->lock);
}

/* I2RpcSvr_PlayFileRq @ 0x47a08c   [0x0047a08c .. 0x0047a0a8]
 *   orig ../I2jPipeline/I2jRpcSvr.c:354   DWARF .debug_info+0x1ccbec
 *   Forward a play-file request to the PRC manager scheduler
 *     (TwcPrcMgr_SchedByPlayRq on pipeline->prc_mgr).
 */
void __cdecl I2RpcSvr_PlayFileRq(I2jRpcSvr *self, TwcShmPipeServerRemote *remote, TwcShmRpcPlayFileRqInfo *playRq)
{
  TwcPrcMgr_SchedByPlayRq(&self->pipeline->prc_mgr, playRq);
}

/* I2RpcSvr_SwitchProgram @ 0x47a0a8   [0x0047a0a8 .. 0x0047a302]
 *   orig ../I2jPipeline/I2jRpcSvr.c:383   DWARF .debug_info+0x1ccc2d
 *   Handle a switch-program request: convert the requested VITC into a
 *     stream PTS, optionally switch the Nielsen SID (flags&1) and/or the
 *     broadcast program via TwcTsPgmMgr (flags&2), then TX the 36-byte
 *     response (rc = OK/Error/BadPgm/NotNeeded) back to the client.
 */
  /* NOTE: Hex-Rays reports 'local variable allocation has failed': the register/stack locals in this function may be misattributed. */
void __cdecl I2RpcSvr_SwitchProgram(
        I2jRpcSvr *self,
        TwcShmPipeServerRemote *remote,
        TwcShmRpcSwitchProgramRqInfo *swRq)
{
  I2JPipeline *pipeline;
  TwcShmRpcSwitchProgramFlags flags;
  unsigned int switchTime;
  TwcTsPgmMgr *pgm_mgr;
  TwcTsPgmMgrPgm *prog_by_key;
  TwcTsPgmMgrRc v8;
  TwcShmRpcSwitchProgramRc v9;
  unsigned int ValidSerialTc;
  int v11;
  int v12;
  gint64 sw_ts;
  TwcVizGstTimestamp sysTs;
  TwcShmRpcSwitchProgramRqInfo rsp;

  pipeline = self->pipeline;
  flags = swRq->flags;
  if ( (flags & 4) != 0 )   /* &4: switch 'now' (no switchTime given) */
  {
    switchTime = 0;
    sw_ts = 0;
  }
  else
  {
    TwcSys_GetVitcPts(&sysTs, NULL, 1);
    switchTime = swRq->switchTime;
    ValidSerialTc = vitcToNextValidSerialTc(switchTime, 1);
    v11 = ValidSerialTc - sysTs.vitcSn;
    v12 = ValidSerialTc - sysTs.vitcSn + 2589408;
    if ( v11 <= -1294705 )
      v11 = v12;
    /* frame delta -> stream PTS: 33,366,666 ns per 29.97fps frame + 2/3 ns
     * per frame fine trim; 2589408 frames = one drop-frame day. */
    sw_ts = sysTs.pts + 2 * v11 / 3 + 33366666LL * v11;
    flags = swRq->flags;
  }
  if ( (flags & 1) != 0 )   /* &1: also switch the ANF/Nielsen SID */
  {
    I2jPipeline_AnfSwitchNielsenSid(pipeline, swRq->nielId != 0, sw_ts);
    flags = swRq->flags;
  }
  if ( (flags & 2) != 0 )   /* &2: switch the received broadcast program */
  {
    pgm_mgr = pipeline->pgm_mgr;
    if ( pgm_mgr != NULL )
    {
      prog_by_key = twc_ts_pgm_mgr_get_prog_by_key(pgm_mgr, swRq->bcstId);
      if ( prog_by_key != NULL )
      {
        v8 = twc_ts_pgm_mgr_switch_pgm(pgm_mgr, prog_by_key, sw_ts);
        if ( v8 != TwcTsPgmMgrRc_OK )
        {
          if ( v8 == TwcTsPgmMgrRc_NotNeeded )
          {
            g_printerr(
              "I2jRpcSvr: SP Already at program %d rq at %02d:%02d:%02d.%02d\n",
              swRq->bcstId,
              (guint8)(switchTime >> 24),
              (guint8)(switchTime >> 16),
              (guint8)(switchTime >> 8),
              (guint8)switchTime);
            v9 = TwcShmRpcSwitchProgramRc_NotNeeded;
          }
          else
          {
            g_printerr("I2jRpcSvr_SwitchProgram: unknown rc %d\n", v8);
            v9 = TwcShmRpcSwitchProgramRc_Error;
          }
        }
        else
        {
          g_printerr(
            "I2jRpcSvr: SP Switching to program %d at %02d:%02d:%02d.%02d\n",
            swRq->bcstId,
            (guint8)(switchTime >> 24),
            (guint8)(switchTime >> 16),
            (guint8)(switchTime >> 8),
            (guint8)switchTime);
          v9 = TwcShmRpcSwitchProgramRc_OK;
        }
      }
      else
      {
        g_printerr("I2jRpcSvr: SP Program %d not found\n", swRq->bcstId);
        v9 = TwcShmRpcSwitchProgramRc_BadPgm;
      }
    }
    else
    {
      g_printerr("I2jRpcSvr: No pgm_mgr\n");
      v9 = TwcShmRpcSwitchProgramRc_Error;
    }
  }
  else
  {
    v9 = TwcShmRpcSwitchProgramRc_OK;
  }
  rsp = *swRq;
  rsp.base.rqType = 1;
  rsp.rc = v9;
  TwcShmPipeServerRemote_TxAsynch(remote, (guint8 *)&rsp, 36);
}

/* I2RpcSvr_RemoteRx @ 0x47a304   [0x0047a304 .. 0x0047a381]
 *   orig ../I2jPipeline/I2jRpcSvr.c:235   DWARF .debug_info+0x1ccebc
 *   Pipe-server RX dispatcher on TwcShmRpcRqBase.fc: 2=timer, 3=play-file
 *     (-> PRC scheduler), 4=switch-program; counts requests and flips the
 *     state string to 'Processing Rx' while working.
 */
void __cdecl I2RpcSvr_RemoteRx(
        guint8 *client_data,
        TwcShmPipeServer *server,
        TwcShmPipeServerRemote *remote,
        guint8 *data,
        int dataLen)
{
  I2jRpcSvr *self = (I2jRpcSvr *)client_data;
  guint32 fc;

  self->serverState = "Processing Rx";
  fc = *(guint32 *)data;             /* TwcShmRpcRqBase.fc = request function code */
  if ( *(guint32 *)data == 3 )       /* 3 = play-file -> PRC scheduler */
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
}
