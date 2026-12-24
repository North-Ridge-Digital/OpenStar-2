/* ===========================================================================
 * TwcPrcMgr.c - TwcPrcMgr: PRC (playout/record controller) file-player
 *              scheduler (TWC IntelliStar 2 HD I2 Pipeline, I2jGstLib/prc).
 *              Schedules file playback jobs (TwcPrcSchedItem) by transport-
 *              stream time or by VITC timecode (converted through
 *              TwcSys_GetVitcPts / vitcToNextValidSerialTc) and runs them on
 *              TwcPrcPlayer instances, with back-to-back (B2B) pre-start and
 *              stale/late-item reaping.  Driven over the TwcShm RPC "play
 *              file" requests (TwcPrcMgr_SchedByPlayRq).
 *
 * Scheduling model
 *   pend_queue : items still being built (LOAD then PLAY halves of an RPC;
 *                use_by = now + 90 s freshness, reaped every 5 s).
 *   sched_queue: ready items sorted by start_ts; state bit flags
 *                (1 = loaded, 2 = timed, 4 = scheduled/ready, 8 = playing).
 *   TwcPrcMgr_ServiceThread ("PrcMgrService", 100 ms tick) drives the
 *   TwcPrcMgrState machine {Idle, Playing, Stopping, BtoBSwitching}:
 *   start items whose start is <= 1 s away (drop when > 5 min early or late),
 *   pre-start the next flagged item 2 s before the current one ends ("PrcMgr:
 *   Starting B2B"), stop at stop_ts ("PrcMgr: Stopping"), destroy finished
 *   players ("PrcMgr: Destroy"), swap in B2B players ("PrcMgr: Destroy (b2b)").
 *
 * Key data structures (DWARF, include_raw/hd/types_twc.h:658/:676)
 *   TwcPrcSchedItem (64 B): { filePath, start_vitc, stop_vitc, start_ts,
 *     stop_ts, fmt, enc, bcstPgm, id, state, use_by }.
 *   TwcPrcMgr (112 B): pipeline, pl_ports[2] + nxt_port, settings, gstClock,
 *     vizOffset, pend/sched GQueues, sched_id, service thread, state, lock,
 *     cur_player/nxt_player, traceFlags, num_scheduled/played/dropped.
 *   TwcPrcPlayer (224 B) is built here (TwcPrcPlayer.c owns its behavior).
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/prc/TwcPrcMgr.c / TwcPrcMgr.h
 * Refined from: decomp_raw/hd/TwcPrcMgr.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <stdio.h>
#include <string.h>  /* memset/strcmp */
#include <windows.h> /* CreateThread/Sleep */
#include <glib.h>    /* GObject/glib */
#include <gst/gst.h> /* GStreamer-1.0 */
#include "TwcPrcMgr.h" /* reconstructed companion header (types) */
#include "TwcPrcPlayer.h" /* TwcPrcPlayer_Init/_Start (prc/TwcPrcPlayer.h) */

/* Original file-local helpers declared in the CU's headers. */
unsigned int vitcToNextValidSerialTc(unsigned int vitc, int dir);
void TwcSys_GetVitcPts(void *sysTs /* TwcVizGstTimestamp * */, void *unused, int useLatest);
void TwcSys_RegisterThread(const char *name, int id);
/* TwcPrcMgrState names: GCC's CSWTCH table for a switch, .rdata 0x4990a0 */
static const char *const CSWTCH_13[4] = { "Idle", "Playing", "Stopping", "BtoBSwitching" };

TwcPrcPlayer *TwcPrcMgr_StartPlayer(TwcPrcMgr *self, TwcPrcSchedItem *si_0); /* body si_0 = TwcPrcSchedItem_ */
DWORD __stdcall TwcPrcMgr_ServiceThread(LPVOID lpParam);
void TwcPrcSchedItem_Free(TwcPrcSchedItem *self);
TwcPrcSchedItem *TwcPrcMgr_Pq_Find(TwcPrcMgr *self, gint id, gint state);
TwcPrcSchedItem *TwcPrcMgr_Pq_FindOrAlloc(TwcPrcMgr *self, gint id, gint state);
void TwcPrcMgr_Pq_Remove_Stale(TwcPrcMgr *self, gint64 now);
void TwcPrcMgr_Sq_InsertByTime(TwcPrcMgr *self, TwcPrcSchedItem *it);
TwcPrcSchedItem *TwcPrcMgr_Sq_Find(TwcPrcMgr *self, gint id, gint state);
void TwcPrcMgr_Sq_Finish(TwcPrcMgr *self, TwcPrcSchedItem *si_0, const char *msg);
void TwcPrcMgr_Init(TwcPrcMgr *self);
void TwcPrcMgr_Start(TwcPrcMgr *self);
void TwcPrcMgr_SetGstClock(TwcPrcMgr *self, GstClock *plClock);
void TwcPrcMgr_SetTraceFlags(TwcPrcMgr *self, int traceFlags);
void TwcPrcMgr_PrintStatus(TwcPrcMgr *self);
int TwcPrcMgr_SchedByTs(TwcPrcMgr *self, gchar *filePath, gint64 start_ts, gint64 stop_ts, TwcShmRpcFilePlayerFmt fmt, TwcShmRpcFilePlayerEnc enc, int bcstPgm);
int TwcPrcMgr_SchedByVitc(TwcPrcMgr *self, gchar *filePath, guint32 start_vitc, guint32 stop_vitc, TwcShmRpcFilePlayerFmt fmt, TwcShmRpcFilePlayerEnc enc, int bcstPgm);
int TwcPrcMgr_SchedByPlayRq(TwcPrcMgr *self, TwcShmRpcPlayFileRqInfo *rq);
int TwcPrcMgr_Cancel(TwcPrcMgr *self, guint32 id);



/* ===========================================================================
 * FUNCTION : TwcPrcMgr_StartPlayer
 * ADDRESS  : 0x00432604 .. 0x0043273a   (IDA ea 0x432604)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:254   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb4c5a
 * STATUS   : ok (hexrays)
 * SUMMARY  : Build and start a TwcPrcPlayer for a sched item: pick videoScaleOpt/useVideoBox/downMixOpt from settings->frame_width vs the item fmt (Sd704/Sd720/Hd), h264 = enc != Mpeg2, alternate pl_ports[nxt_port ^= 1], TwcPrcPlayer_Start(start_ts, stop_ts, filePath), item state = 8 (playing).
 * ========================================================================= */
TwcPrcPlayer *TwcPrcMgr_StartPlayer(TwcPrcMgr *self, TwcPrcSchedItem_ *si_0)
{
  TwcPrcPlayer *v4; // ebp
  TwcPrcSettings *settings; // eax
  TwcShmRpcFilePlayerFmt fmt; // ecx
  int nxt_port; // edi
  int start_ts_high; // edx
  int stop_ts_high; // edx

  v4 = (TwcPrcPlayer *)g_malloc0(224);
  TwcPrcPlayer_Init(v4);
  v4->traceFlags = self->traceFlags >> 8;
  settings = self->settings;
  fmt = si_0->fmt;
  if ( settings->frame_width != 1920 )
  {
    if ( fmt == TwcShmRpcFilePlayerFmt_Sd704 )
    {
      settings->videoScaleOpt = 0;
      settings->useVideoBox = -8;
      settings->downMixOpt = 0;
      goto LABEL_5;
    }
    if ( fmt != TwcShmRpcFilePlayerFmt_Hd )
      goto LABEL_4;
LABEL_8:
    settings->videoScaleOpt = 1;
    settings->useVideoBox = 0;
    settings->downMixOpt = 1;
    goto LABEL_5;
  }
  if ( fmt == TwcShmRpcFilePlayerFmt_Sd704 || fmt == TwcShmRpcFilePlayerFmt_Sd720 )
    goto LABEL_8;
LABEL_4:
  settings->videoScaleOpt = 0;
  settings->useVideoBox = 0;
  settings->downMixOpt = 0;
LABEL_5:
  settings->h264 = si_0->enc != TwcShmRpcFilePlayerEnc_Mpeg2;
  settings->bcstPgm = si_0->bcstPgm;
  v4->pipeline = self->pipeline;
  nxt_port = self->nxt_port;
  v4->pl_port = &self->pl_ports[nxt_port];
  v4->gstClock = self->gstClock;
  v4->settings = settings;
  start_ts_high = ((guint32)(((guint64)(si_0->start_ts)) >> 32));
  v4->start_ts = (v4->start_ts & ~((guint64)0xFFFFFFFFu << 0)) | ((((guint64)(si_0->start_ts) & 0xFFFFFFFFu) & 0xFFFFFFFFu) << 0);
  v4->start_ts = (v4->start_ts & ~((guint64)0xFFFFFFFFu << 32)) | ((((guint64)(start_ts_high) & 0xFFFFFFFFu) & 0xFFFFFFFFu) << 32);
  stop_ts_high = ((guint32)(((guint64)(si_0->stop_ts)) >> 32));
  v4->stop_ts = (v4->stop_ts & ~((guint64)0xFFFFFFFFu << 0)) | ((((guint64)(si_0->stop_ts) & 0xFFFFFFFFu) & 0xFFFFFFFFu) << 0);
  v4->stop_ts = (v4->stop_ts & ~((guint64)0xFFFFFFFFu << 32)) | ((((guint64)(stop_ts_high) & 0xFFFFFFFFu) & 0xFFFFFFFFu) << 32);
  v4->sched_item = si_0;
  self->nxt_port = ((guint8)nxt_port + 1) & 1;
  TwcPrcPlayer_Start(v4, si_0->start_ts, si_0->stop_ts, si_0->filePath);
  si_0->state = 8;
  return v4;
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_ServiceThread
 * ADDRESS  : 0x0043273c .. 0x00432c9b   (IDA ea 0x43273c)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:362   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb4dd1
 * STATUS   : ok (hexrays)
 * SUMMARY  : 100 ms service thread ("PrcMgrService"): the Idle/Playing/Stopping/BtoBSwitching state machine - start due items, B2B pre-start 2 s before stop_ts, stop/drop at boundaries, destroy finished players and reap stale pend_queue items every 5 s.
 * ========================================================================= */
/* NOTE (Hex-Rays): sched items are accessed through TwcGstThreadInfo-typed
 * puns - creation_time (+16) is start_ts and user_time.dwHighDateTime
 * (+44) is id; both layouts match at those offsets.  Thresholds: start
 * when (start_ts - now)/1e6 <= 999 ms, drop when > 300 s early (0x493E0)
 * or already started (negative), B2B window = 1999 ms. */
DWORD __stdcall TwcPrcMgr_ServiceThread(LPVOID lpParam)   /* never returns */
{
  TwcPrcMgr *v1; // ebp
  long long v2; // kr00_8
  TwcPrcMgrState state; // eax
  GList *v4; // edx
  GList *v5; // eax
  TwcGstThreadInfo *v6; // ebx
  GList *v7; // eax
  TwcPrcMgr *v8; // edx
  GList *v9; // ebp
  TwcGstThreadInfo *v10; // ebx
  TwcPrcSchedItem *v11; // ebx
  TwcPrcSchedItem *v12; // ebx
  TwcPrcPlayer_State v13; // eax
  long long v14; // rax
  GQueue *v15; // ecx
  GList *head; // edx
  GList *next; // eax
  TwcGstThreadInfo *data; // ebx
  long long v19; // rax
  GQueue *sched_queue; // ecx
  TwcPrcMgr *v21; // [esp+1Ch] [ebp-30h]
  long long next_cleanup; // [esp+20h] [ebp-2Ch]
  TwcLocalMutex *lpCriticalSection; // [esp+28h] [ebp-24h]
  TwcPrcSchedItem *sched_item; // [esp+2Ch] [ebp-20h]

  TwcSys_RegisterThread("PrcMgrService", *((guint32 *)lpParam + 10));
  while ( *((guint32 *)lpParam + 3) == 0 )
    Sleep(0x64u);
  next_cleanup = 0;
  lpCriticalSection = (TwcLocalMutex *)((char *)lpParam + 48);
  v1 = (TwcPrcMgr *)lpParam;
  while ( 1 )
  {
    Sleep(0x64u);
    TwcLocalMutex_Lock(lpCriticalSection);
    v2 = v1->vizOffset + gst_clock_get_time(v1->gstClock);
    state = v1->state;
    if ( state == TwcPrcMgrState_Playing )
    {
      sched_item = v1->cur_player->sched_item;
      v13 = TwcPrcPlayer_GetState(v1->cur_player);
      if ( v13 != TwcPrcPlayer_State_Playing )
      {
        if ( (unsigned int)(v13 - 4) <= 1 )
        {
          g_printerr("PrcMgr: Stopped early %d\n", sched_item->id);
          v1->state = TwcPrcMgrState_Stopping;
        }
        goto LABEL_12;
      }
      if ( sched_item->stop_ts - v2 > 999999999 )
        goto LABEL_12;
      head = v1->sched_queue->head;
      if ( head != NULL )
      {
        next = head->next;
        data = (TwcGstThreadInfo *)head->data;
        if ( (*((guint8 *)head->data + 48) & 4) != 0 )
        {
LABEL_55:
          v19 = (*(guint64 *)&data->creation_time - v2) / 1000000;
          sched_queue = v1->sched_queue;
          if ( v19 < 0 )
          {
            if ( (v1->traceFlags & 1) != 0 )
            {
              g_printerr(
                "TwcPrcMgr finished item, %s, id=%d\n",
                "Too late (p)",
                data->user_time.dwHighDateTime);
              sched_queue = v1->sched_queue;
            }
            ++v1->num_dropped;
            g_queue_remove(sched_queue, data);
            g_free(data->name);
            g_free(data);
          }
          else if ( v19 <= 1999 )
          {
            if ( (v1->traceFlags & 1) != 0 )
              g_printerr("PrcMgr: Starting B2B %d %d\n", sched_item->id, data->user_time.dwHighDateTime);
            v1->nxt_player = TwcPrcMgr_StartPlayer(v1, (TwcPrcSchedItem_ *)data);
            v1->state = TwcPrcMgrState_BtoBSwitching;
            goto LABEL_12;
          }
        }
        else
        {
          while ( next != NULL )
          {
            data = (TwcGstThreadInfo *)next->data;
            if ( (*((guint8 *)next->data + 48) & 4) != 0 )
              goto LABEL_55;
            next = next->next;
          }
        }
      }
      if ( (v1->traceFlags & 1) != 0 )
        g_printerr("PrcMgr: Stopping %d\n", sched_item->id);
      TwcPrcPlayer_Stop(v1->cur_player, sched_item->stop_ts);
      v1->state = TwcPrcMgrState_Stopping;
    }
    else if ( state != TwcPrcMgrState_Idle )
    {
      if ( state == TwcPrcMgrState_Stopping )
      {
        v12 = v1->cur_player->sched_item;
        if ( TwcPrcPlayer_GetState(v1->cur_player) == TwcPrcPlayer_State_Done )
        {
          if ( (v1->traceFlags & 1) != 0 )
            g_printerr("PrcMgr: Destroy %d\n", v12->id);
          TwcPrcPlayer_Destroy(v1->cur_player);
          g_free(v1->cur_player);
          v1->cur_player = NULL;
          ++v1->num_played;
          g_queue_remove(v1->sched_queue, v12);
          g_free(v12->filePath);
          g_free(v12);
          v1->state = TwcPrcMgrState_Idle;
        }
      }
      else if ( state == TwcPrcMgrState_BtoBSwitching )
      {
        v11 = v1->cur_player->sched_item;
        if ( TwcPrcPlayer_GetState(v1->cur_player) == TwcPrcPlayer_State_Done )
        {
          if ( (v1->traceFlags & 1) != 0 )
            g_printerr("PrcMgr: Destroy (b2b) %d\n", v11->id);
          TwcPrcPlayer_Destroy(v1->cur_player);
          g_free(v1->cur_player);
          v1->cur_player = NULL;
          ++v1->num_played;
          g_queue_remove(v1->sched_queue, v11);
          g_free(v11->filePath);
          g_free(v11);
          v1->cur_player = v1->nxt_player;
          v1->nxt_player = NULL;
          v1->state = TwcPrcMgrState_Playing;
        }
      }
    }
    else
    {
      v4 = v1->sched_queue->head;
      if ( v4 != NULL )
      {
        v5 = v4->next;
        v6 = (TwcGstThreadInfo *)v4->data;
        if ( (*((guint8 *)v4->data + 48) & 4) != 0 )
        {
LABEL_33:
          v14 = (*(guint64 *)&v6->creation_time - v2) / 1000000;
          v15 = v1->sched_queue;
          if ( ((gint32)(((guint64)(v14)) >> 32)) > 0 )
            goto LABEL_34;
          if ( v14 < 0 )
          {
            if ( (v1->traceFlags & 1) != 0 )
            {
              g_printerr(
                "TwcPrcMgr finished item, %s, id=%d\n",
                "Too late",
                v6->user_time.dwHighDateTime);
              v15 = v1->sched_queue;
            }
            goto LABEL_36;
          }
          if ( (unsigned int)v14 > 0x493E0 )
          {
LABEL_34:
            if ( (v1->traceFlags & 1) != 0 )
            {
              g_printerr(
                "TwcPrcMgr finished item, %s, id=%d\n",
                "Too early",
                v6->user_time.dwHighDateTime);
              v15 = v1->sched_queue;
            }
LABEL_36:
            ++v1->num_dropped;
            g_queue_remove(v15, v6);
            g_free(v6->name);
            g_free(v6);
            goto LABEL_12;
          }
          if ( (unsigned int)v14 <= 0x3E7 )
          {
            if ( (v1->traceFlags & 1) != 0 )
              g_printerr("PrcMgr: Starting %d\n", v6->user_time.dwHighDateTime);
            v1->cur_player = TwcPrcMgr_StartPlayer(v1, (TwcPrcSchedItem_ *)v6);
            v1->state = TwcPrcMgrState_Playing;
          }
        }
        else
        {
          while ( v5 != NULL )
          {
            v6 = (TwcGstThreadInfo *)v5->data;
            if ( (*((guint8 *)v5->data + 48) & 4) != 0 )
              goto LABEL_33;
            v5 = v5->next;
          }
        }
      }
    }
LABEL_12:
    if ( next_cleanup < v2 )
    {
      next_cleanup = v2 + 5000000000LL;
      v7 = v1->pend_queue->head;
      if ( v7 != NULL )
      {
        v8 = v1;
        do
        {
          v9 = v7->next;
          v10 = (TwcGstThreadInfo *)v7->data;
          if ( v2 > *((guint64 *)v7->data + 7) )
          {
            v21 = v8;
            g_queue_remove(v8->pend_queue, v7->data);
            g_printerr("TwcPrcMgr: Dropped(%d) stale\n", v10->user_time.dwHighDateTime);
            g_free(v10->name);
            g_free(v10);
            v8 = v21;
          }
          v7 = v9;
        }
        while ( v9 != NULL );
        v1 = v8;
      }
    }
    TwcLocalMutex_Unlock(lpCriticalSection);
  }
}

/* ===========================================================================
 * FUNCTION : TwcPrcSchedItem_Free
 * ADDRESS  : 0x00432c9c .. 0x00432cbb   (IDA ea 0x432c9c)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:13   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb54fd
 * STATUS   : ok (hexrays)
 * SUMMARY  : Free an item's filePath and the item itself.
 * ========================================================================= */
void __cdecl TwcPrcSchedItem_Free(TwcPrcSchedItem_ *self)
{
  g_free(self->filePath);
  g_free(self);
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_Pq_Find
 * ADDRESS  : 0x00432cbc .. 0x00432cfb   (IDA ea 0x432cbc)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:28   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb552f
 * STATUS   : ok (hexrays)
 * SUMMARY  : Find a pend_queue item by id whose state bit matches (state 0 = any bit).
 * ========================================================================= */
TwcPrcSchedItem_ *__cdecl TwcPrcMgr_Pq_Find(TwcPrcMgr *self, gint id, gint state)
{
  gint v3; // ebx
  TwcPrcSchedItem_ *result; // eax
  TwcPrcSchedItem_ *start_vitc; // edx

  v3 = state;
  if ( state == 0 )
    v3 = -1;
  result = (TwcPrcSchedItem_ *)self->pend_queue->head;
  if ( result == NULL )
    return NULL;
  do
  {
    start_vitc = (TwcPrcSchedItem_ *)result->start_vitc;
    result = (TwcPrcSchedItem_ *)result->filePath;
    if ( result->id == id && (v3 & result->state) != 0 )
      break;
    result = start_vitc;
  }
  while ( start_vitc != NULL );
  return result;
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_Pq_FindOrAlloc
 * ADDRESS  : 0x00432cfc .. 0x00432d82   (IDA ea 0x432cfc)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:59   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb560b
 * STATUS   : ok (hexrays)
 * SUMMARY  : Find or allocate (g_malloc0 64 B) a pend_queue item; fresh items get use_by = clock + 90 s.
 * ========================================================================= */
TwcPrcSchedItem_ *__cdecl TwcPrcMgr_Pq_FindOrAlloc(TwcPrcMgr *self, gint id, gint state)
{
  gint v3; // esi
  GList *head; // eax
  GList *next; // edx
  TwcPrcSchedItem_ *result; // eax
  TwcPrcSchedItem_ *v7; // esi

  v3 = state;
  if ( state == 0 )
    v3 = -1;
  head = self->pend_queue->head;
  if ( head != NULL )
  {
    while ( 1 )
    {
      next = head->next;
      result = (TwcPrcSchedItem_ *)head->data;
      if ( result->id == id && (v3 & result->state) != 0 )
        break;
      head = next;
      if ( next == NULL )
        goto LABEL_9;
    }
  }
  else
  {
LABEL_9:
    v7 = (TwcPrcSchedItem_ *)g_malloc0(64);
    if ( self->gstClock != NULL )
      v7->use_by = gst_clock_get_time(self->gstClock) + 90000000000LL;
    g_queue_push_tail(self->pend_queue, v7);
    return v7;
  }
  return result;
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_Pq_Remove_Stale
 * ADDRESS  : 0x00432d84 .. 0x00432dfb   (IDA ea 0x432d84)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:110   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb5706
 * STATUS   : ok (hexrays)
 * SUMMARY  : Drop pend_queue items whose use_by has passed ("TwcPrcMgr: Dropped(%d) stale").
 * ========================================================================= */
void __cdecl TwcPrcMgr_Pq_Remove_Stale(TwcPrcMgr *self, gint64 now)
{
  GList *head; // eax
  GList *next; // esi
  TwcGstThreadInfo *data; // ebx

  head = self->pend_queue->head;
  if ( head != NULL )
  {
    do
    {
      next = head->next;
      data = (TwcGstThreadInfo *)head->data;
      if ( *((guint64 *)head->data + 7) < now )
      {
        g_queue_remove(self->pend_queue, data);
        g_printerr("TwcPrcMgr: Dropped(%d) stale\n", data->user_time.dwHighDateTime);
        g_free(data->name);
        g_free(data);
      }
      head = next;
    }
    while ( next != NULL );
  }
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_Sq_InsertByTime
 * ADDRESS  : 0x00432dfc .. 0x00432e89   (IDA ea 0x432dfc)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:140   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb580e
 * STATUS   : ok (hexrays)
 * SUMMARY  : Insert into sched_queue keeping start_ts order; bump num_scheduled.
 * ========================================================================= */
void __cdecl TwcPrcMgr_Sq_InsertByTime(TwcPrcMgr *self, TwcPrcSchedItem_ *it)
{
  /* signed 64-bit compare of start_ts (+16): jge/jg on the high word,
   * jb on the low word at 0x432e1f..0x432e49 */
  GQueue *sched_queue = self->sched_queue;
  GList *l;

  for ( l = sched_queue->head; l != NULL; l = l->next )
  {
    if ( it->start_ts < ((TwcPrcSchedItem_ *)l->data)->start_ts )
    {
      g_queue_insert_before(sched_queue, l, it);
      ++self->num_scheduled;
      return;
    }
  }
  g_queue_push_tail(sched_queue, it);
  ++self->num_scheduled;
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_Sq_Find
 * ADDRESS  : 0x00432e8c .. 0x00432eea   (IDA ea 0x432e8c)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:172   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb5890
 * STATUS   : ok (hexrays)
 * SUMMARY  : Find a sched_queue item by id (or first with matching state when id == 0).
 * ========================================================================= */
TwcPrcSchedItem_ *__cdecl TwcPrcMgr_Sq_Find(TwcPrcMgr *self, gint id, gint state)
{
  gint v3; // edx
  TwcPrcSchedItem_ *result; // eax
  TwcPrcSchedItem_ *start_vitc; // ecx
  TwcPrcSchedItem_ *v6; // ecx

  v3 = state;
  if ( state == 0 )
    v3 = -1;
  result = (TwcPrcSchedItem_ *)self->sched_queue->head;
  if ( result == NULL )
    return NULL;
  if ( id != 0 )
  {
    start_vitc = (TwcPrcSchedItem_ *)result->start_vitc;
    result = (TwcPrcSchedItem_ *)result->filePath;
    if ( id == result->id )
      goto LABEL_8;
    while ( 1 )
    {
      result = start_vitc;
      if ( start_vitc == NULL )
        break;
      start_vitc = (TwcPrcSchedItem_ *)start_vitc->start_vitc;
      result = (TwcPrcSchedItem_ *)result->filePath;
      if ( id == result->id )
      {
LABEL_8:
        if ( (v3 & result->state) != 0 )
          return result;
      }
    }
  }
  else
  {
    do
    {
      v6 = (TwcPrcSchedItem_ *)result->start_vitc;
      result = (TwcPrcSchedItem_ *)result->filePath;
      if ( (v3 & result->state) != 0 )
        break;
      result = v6;
    }
    while ( v6 != NULL );
  }
  return result;
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_Sq_Finish
 * ADDRESS  : 0x00432eec .. 0x00432f4d   (IDA ea 0x432eec)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:227   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb58e2
 * STATUS   : ok (hexrays)
 * SUMMARY  : Remove an item from sched_queue and free it; msg != NULL counts as dropped (and logs "TwcPrcMgr finished item, %s, id=%d"), else played.
 * ========================================================================= */
void __cdecl TwcPrcMgr_Sq_Finish(TwcPrcMgr *self, TwcPrcSchedItem_ *si_0, const char *msg)
{
  if ( msg != NULL )
  {
    if ( (self->traceFlags & 1) != 0 )
      g_printerr("TwcPrcMgr finished item, %s, id=%d\n", msg, si_0->id);
    ++self->num_dropped;
  }
  else
  {
    ++self->num_played;
  }
  g_queue_remove(self->sched_queue, si_0);
  g_free(si_0->filePath);
  g_free(si_0);
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_Init
 * ADDRESS  : 0x00432f50 .. 0x00432f86   (IDA ea 0x432f50)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:557   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb5972
 * STATUS   : ok (hexrays)
 * SUMMARY  : Init: two GQueues, TwcLocalMutex, traceFlags = 1, sched_id = 1000000000.
 * ========================================================================= */
void __cdecl TwcPrcMgr_Init(TwcPrcMgr *self)
{
  self->sched_queue = (GQueue *)g_queue_new();
  self->pend_queue = (GQueue *)g_queue_new();
  TwcLocalMutex_Init(&self->lock);
  self->traceFlags = 1;
  self->sched_id = 1000000000;
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_Start
 * ADDRESS  : 0x00432f88 .. 0x00432fe1   (IDA ea 0x432f88)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:569   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb59cb
 * STATUS   : ok (hexrays)
 * SUMMARY  : Spawn the service thread ("TwcPrcMgr: Can't create timer thread" on failure).
 * ========================================================================= */
void __cdecl TwcPrcMgr_Start(TwcPrcMgr *self)
{
  HANDLE Thread; // eax

  Thread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)TwcPrcMgr_ServiceThread, self, 0, &self->serviceThreadID);
  self->serviceThreadHandle = Thread;
  if ( Thread == NULL )
    g_printerr("TwcPrcMgr: Can't create timer thread\n");
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_SetGstClock
 * ADDRESS  : 0x00432fe4 .. 0x00432ff0   (IDA ea 0x432fe4)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:589   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb5a44
 * STATUS   : ok (hexrays)
 * SUMMARY  : Store the pipeline GstClock used for all scheduling math.
 * ========================================================================= */
void __cdecl TwcPrcMgr_SetGstClock(TwcPrcMgr *self, GstClock *plClock)
{
  self->gstClock = plClock;
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_SetTraceFlags
 * ADDRESS  : 0x00432ff0 .. 0x00432ffc   (IDA ea 0x432ff0)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:597   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb5a93
 * STATUS   : ok (hexrays)
 * SUMMARY  : Set traceFlags (bit 0 = verbose playout tracing).
 * ========================================================================= */
void __cdecl TwcPrcMgr_SetTraceFlags(TwcPrcMgr *self, int traceFlags)
{
  self->traceFlags = traceFlags;
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_PrintStatus
 * ADDRESS  : 0x00432ffc .. 0x0043318a   (IDA ea 0x432ffc)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:620   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb5ae0
 * STATUS   : ok (hexrays)
 * SUMMARY  : "PRC Status:" state (CSWTCH_13 names) + cur/nxt item ids + counters, then "Pend Queue:" and "Queue:" item lists (id, state, VITC start time, path).
 * ========================================================================= */
void __cdecl TwcPrcMgr_PrintStatus(TwcPrcMgr *self)
{
  TwcPrcPlayer *nxt_player; // eax
  int id; // ebp
  TwcPrcPlayer *cur_player; // eax
  TwcPrcMgrState state; // eax
  const char *v5; // eax
  GList *head; // eax
  GList *next; // edi
  const char **data; // eax
  GList *v9; // eax
  GList *v10; // ebx
  const char **v11; // eax
  int v12; // [esp+2Ch] [ebp-20h]

  TwcLocalMutex_Lock(&self->lock);
  nxt_player = self->nxt_player;
  if ( nxt_player != NULL )
    id = nxt_player->sched_item->id;
  else
    id = -1;
  cur_player = self->cur_player;
  if ( cur_player != NULL )
    v12 = cur_player->sched_item->id;
  else
    v12 = -1;
  state = self->state;
  if ( (unsigned int)state > TwcPrcMgrState_BtoBSwitching )
    v5 = "?";
  else
    v5 = CSWTCH_13[state];
  g_printerr(
    "PRC Status:\n"
                   "State      %s\n"
                   "CurItem    %d\n"
                   "NxtItem    %d\n"
                   "Scheduled  %d\n"
                   "Played     %d\n"
                   "Dropped    %d\n",
    v5,
    v12,
    id,
    self->num_scheduled,
    self->num_played,
    self->num_dropped);
  g_printerr("Pend Queue:\n");
  head = self->pend_queue->head;
  if ( head != NULL )
  {
    do
    {
      next = head->next;
      data = (const char **)head->data;
      g_printerr(
        "id=%d, state=%X, start=%02d:%02d:%02d.%02d, path=%s\n",
        data[11],
        data[12],
        (unsigned int)data[1] >> 24,
        (unsigned __int8)((guint8)(((guint32)(data[1])) >> 16)),
        (unsigned __int16)data[1] >> 8,
        (unsigned __int8)data[1],
        *data);
      head = next;
    }
    while ( next != NULL );
  }
  g_printerr("Queue:\n");
  v9 = self->sched_queue->head;
  if ( v9 != NULL )
  {
    do
    {
      v10 = v9->next;
      v11 = (const char **)v9->data;
      g_printerr(
        "id=%d, state=%X, start=%02d:%02d:%02d.%02d, path=%s\n",
        v11[11],
        v11[12],
        (unsigned int)v11[1] >> 24,
        (unsigned __int8)((guint8)(((guint32)(v11[1])) >> 16)),
        (unsigned __int16)v11[1] >> 8,
        (unsigned __int8)v11[1],
        *v11);
      v9 = v10;
    }
    while ( v10 != NULL );
  }
  TwcLocalMutex_Unlock(&self->lock);
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_SchedByTs
 * ADDRESS  : 0x0043318c .. 0x00433294   (IDA ea 0x43318c)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:649   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb5cfd
 * STATUS   : ok (hexrays)
 * SUMMARY  : Create a sched item from explicit TS timestamps and insert it sorted; returns the new id.
 * ========================================================================= */
int __cdecl TwcPrcMgr_SchedByTs(
        TwcPrcMgr *self,
        gchar *filePath,
        gint64 start_ts,
        gint64 stop_ts,
        TwcShmRpcFilePlayerFmt fmt,
        TwcShmRpcFilePlayerEnc enc,
        int bcstPgm)
{
  int v7; // ebx
  gint v8; // eax
  GList *head; // eax
  GList *next; // edx
  GList *v11; // ecx
  GQueue *sched_queue; // [esp+10h] [ebp-2Ch]

  v7 = g_malloc0(64);
  TwcLocalMutex_Lock(&self->lock);
  v8 = self->sched_id + 1;
  self->sched_id = v8;
  *(guint32 *)(v7 + 44) = v8;
  *(guint32 *)(v7 + 48) = 4;
  *(guint32 *)v7 = g_strdup(filePath);
  *(guint64 *)(v7 + 16) = start_ts;
  *(guint64 *)(v7 + 24) = stop_ts;
  *(guint32 *)(v7 + 32) = fmt;
  *(guint32 *)(v7 + 36) = enc;
  *(guint32 *)(v7 + 40) = bcstPgm;
  sched_queue = self->sched_queue;
  head = sched_queue->head;
  if ( sched_queue->head == NULL )
    goto LABEL_9;
  next = head->next;
  if ( start_ts >= *((guint64 *)head->data + 2) )
  {
    if ( next != NULL )
    {
      do
      {
        v11 = next->next;
        if ( start_ts < *((guint64 *)next->data + 2) )
          goto LABEL_5;
        next = next->next;
      }
      while ( v11 != NULL );
    }
LABEL_9:
    g_queue_push_tail(sched_queue, v7);
    goto LABEL_6;
  }
  next = sched_queue->head;
LABEL_5:
  g_queue_insert_before(sched_queue, next, v7);
LABEL_6:
  ++self->num_scheduled;
  TwcLocalMutex_Unlock(&self->lock);
  return *(guint32 *)(v7 + 44);
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_SchedByVitc
 * ADDRESS  : 0x00433294 .. 0x004334f1   (IDA ea 0x433294)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:702   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb5e4f
 * STATUS   : ok (hexrays)
 * SUMMARY  : Convert VITC start/stop to PTS via TwcSys_GetVitcPts + vitcToNextValidSerialTc (frame->ns: 2/3 + 33366666 ns per frame sn) and schedule like SchedByTs; trace "TwcPrcMgr: in %1.3f secs., play %s".
 * ========================================================================= */
int __cdecl TwcPrcMgr_SchedByVitc(
        TwcPrcMgr *self,
        gchar *filePath,
        guint32 start_vitc,
        guint32 stop_vitc,
        TwcShmRpcFilePlayerFmt fmt,
        TwcShmRpcFilePlayerEnc enc,
        int bcstPgm)
{
  unsigned int ValidSerialTc; // eax
  int v8; // ecx
  int v9; // eax
  unsigned int v10; // eax
  int v11; // ecx
  int v12; // eax
  int v13; // ebx
  gint v14; // eax
  GQueue *sched_queue; // ebp
  GList *head; // ecx
  GList *next; // edx
  GList *v18; // ecx
  int result; // eax
  int v20; // [esp+14h] [ebp-48h]
  long long v21; // [esp+18h] [ebp-44h]
  long long v22; // [esp+20h] [ebp-3Ch]
  TwcVizGstTimestamp sysTs; // [esp+30h] [ebp-2Ch] BYREF

  TwcSys_GetVitcPts(&sysTs, NULL, 1);
  ValidSerialTc = vitcToNextValidSerialTc(start_vitc, 1);
  v8 = ValidSerialTc - sysTs.vitcSn;
  v9 = ValidSerialTc - sysTs.vitcSn + 2589408;
  if ( v8 <= -1294705 )
    v8 = v9;
  v21 = sysTs.pts + 2 * v8 / 3 + 33366666LL * v8;
  v10 = vitcToNextValidSerialTc(stop_vitc, 1);
  v11 = v10 - sysTs.vitcSn;
  v12 = v10 - sysTs.vitcSn + 2589408;
  if ( v11 <= -1294705 )
    v11 = v12;
  v22 = sysTs.pts + 2 * v11 / 3 + 33366666LL * v11;
  v13 = g_malloc0(64);
  TwcLocalMutex_Lock(&self->lock);
  v14 = self->sched_id + 1;
  self->sched_id = v14;
  *(guint32 *)(v13 + 44) = v14;
  *(guint32 *)(v13 + 48) = 4;
  *(guint32 *)v13 = g_strdup(filePath);
  *(guint64 *)(v13 + 16) = v21;
  *(guint64 *)(v13 + 24) = v22;
  *(guint32 *)(v13 + 32) = fmt;
  *(guint32 *)(v13 + 36) = enc;
  *(guint32 *)(v13 + 40) = bcstPgm;
  sched_queue = self->sched_queue;
  head = sched_queue->head;
  if ( sched_queue->head != NULL )
  {
    next = head->next;
    if ( v21 < *((guint64 *)head->data + 2) )
    {
      next = sched_queue->head;
LABEL_9:
      g_queue_insert_before(sched_queue, next, v13);
      goto LABEL_10;
    }
    if ( next != NULL )
    {
      do
      {
        v18 = next->next;
        if ( v21 < *((guint64 *)next->data + 2) )
          goto LABEL_9;
        next = next->next;
      }
      while ( v18 != NULL );
    }
  }
  g_queue_push_tail(sched_queue, v13);
LABEL_10:
  ++self->num_scheduled;
  TwcLocalMutex_Unlock(&self->lock);
  result = *(guint32 *)(v13 + 44);
  if ( (self->traceFlags & 1) != 0 )
  {
    v20 = *(guint32 *)(v13 + 44);
    g_printerr(
      "TwcPrcMgr: in %1.3f secs., play %s\n",
      (double)((gint64)(((guint64)((unsigned long long)(v21 - sysTs.pts) >> 32) << 32) | (guint32)((int)v21 - ((guint32)(sysTs.pts)))))
    / 1000000000.0,
      filePath);
    return v20;
  }
  return result;
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_SchedByPlayRq
 * ADDRESS  : 0x004334f4 .. 0x00433910   (IDA ea 0x4334f4)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:738   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb6191
 * STATUS   : ok (hexrays)
 * SUMMARY  : Handle a TwcShmRpc PlayFileRq: flags bit1 = caller id, bit2 = LOAD half (path/fmt/enc/bcstPgm), bit4 = PLAY half (VITC -> timestamps); when both halves are present (state 3) promote the item into sched_queue and log "Sched(%d) in %1.3f secs." + VITC start/stop.
 * ========================================================================= */
int __cdecl TwcPrcMgr_SchedByPlayRq(TwcPrcMgr *self, TwcShmRpcPlayFileRqInfo *rq)
{
  TwcPrcMgr *v2; // ebx
  TwcShmRpcFilePlayerFlags flags; // ecx
  unsigned int id; // edx
  GList *head; // ebp
  GList *next; // eax
  const char **data; // ebp
  const char *v9; // eax
  unsigned int ValidSerialTc; // eax
  int v11; // ecx
  int v12; // eax
  unsigned int v13; // eax
  int v14; // ecx
  int v15; // eax
  GList *v16; // edx
  GList *v17; // eax
  const char *v18; // ecx
  guint32 *v19; // esi
  unsigned int v20; // edx
  unsigned int v21; // eax
  GQueue *sched_queue; // [esp+48h] [ebp-44h]
  const char *v23; // [esp+54h] [ebp-38h]
  TwcVizGstTimestamp sysTs[2]; // [esp+60h] [ebp-2Ch] BYREF

  v2 = self;
  TwcLocalMutex_Lock(&self->lock);
  flags = rq->flags;
  if ( (flags & 1) != 0 )
  {
    id = rq->id;
  }
  else
  {
    id = self->sched_id;
    if ( (flags & 2) != 0 )
      self->sched_id = ++id;
    rq->id = id;
  }
  head = self->pend_queue->head;
  if ( head == NULL )
  {
LABEL_12:
    data = (const char **)g_malloc0(64);
    if ( self->gstClock != NULL )
      *((guint64 *)data + 7) = gst_clock_get_time(self->gstClock) + 90000000000LL;
    g_queue_push_tail(self->pend_queue, data);
    flags = rq->flags;
    data[11] = (const char *)rq->id;
    if ( (flags & 2) != 0 )
      goto LABEL_15;
LABEL_9:
    if ( (flags & 4) == 0 )
      goto LABEL_10;
    goto LABEL_18;
  }
  while ( 1 )
  {
    next = head->next;
    data = (const char **)head->data;
    if ( data[11] == (const char *)id && ((guint8)data[12] & 3) != 0 )
      break;
    head = next;
    if ( next == NULL )
      goto LABEL_12;
  }
  data[11] = (const char *)id;
  if ( (flags & 2) == 0 )
    goto LABEL_9;
LABEL_15:
  data[12] = (const char *)((unsigned int)data[12] | 1);
  g_free(*data);
  v9 = (const char *)g_strdup(rq->filePath);
  *data = v9;
  data[8] = (const char *)rq->fmt;
  data[9] = (const char *)rq->enc;
  data[10] = (const char *)rq->bcstPgm;
  if ( (self->traceFlags & 1) != 0 )
    g_printerr("TwcPrcMgr: Load(%d) %s\n", data[11], v9);
  if ( (rq->flags & 4) != 0 )
  {
LABEL_18:
    data[12] = (const char *)((unsigned int)data[12] | 2);
    TwcSys_GetVitcPts(sysTs, NULL, 1);
    ValidSerialTc = vitcToNextValidSerialTc(rq->vitcStart, 1);
    v11 = ValidSerialTc - sysTs[0].vitcSn;
    v12 = ValidSerialTc - sysTs[0].vitcSn + 2589408;
    if ( v11 <= -1294705 )
      v11 = v12;
    *((guint64 *)data + 2) = sysTs[0].pts + 2 * v11 / 3 + 33366666LL * v11;
    v13 = vitcToNextValidSerialTc(rq->vitcEnd, 1);
    v14 = v13 - sysTs[0].vitcSn;
    v15 = v13 - sysTs[0].vitcSn + 2589408;
    if ( v14 <= -1294705 )
      v14 = v15;
    *((guint64 *)data + 3) = sysTs[0].pts + 2 * v14 / 3 + 33366666LL * v14;
    data[1] = (const char *)rq->vitcStart;
    data[2] = (const char *)rq->vitcEnd;
    if ( (self->traceFlags & 1) != 0 )
      g_printerr("TwcPrcMgr: Play(%d) %s\n", data[11], *data);
  }
LABEL_10:
  if ( ((unsigned int)data[12] & 3) != 3 )
    goto LABEL_11;
  g_queue_remove(self->pend_queue, data);
  data[12] = (const char *)4;
  /* TwcPrcMgr_Sq_InsertByTime (prc/TwcPrcMgr.c:140) inlined by GCC here:
   * same signed start_ts ordering and num_scheduled increment. */
  TwcPrcMgr_Sq_InsertByTime(v2, (TwcPrcSchedItem_ *)data);
  if ( (v2->traceFlags & 1) != 0 )
  {
    TwcSys_GetVitcPts(sysTs, NULL, 1);
    v20 = (unsigned int)data[2];
    v21 = (unsigned int)data[1];
    g_printerr(
      "TwcPrcMgr: Sched(%d) in %1.3f secs., play %s\n"
                     "VITC start: %02d:%02d:%02d.%02d, VITC stop: %02d:%02d:%02d.%02d\n",
      data[11],
      (double)((gint64)(((guint64)((unsigned long long)(*((guint64 *)data + 2) - sysTs[0].pts) >> 32) << 32) | (guint32)((unsigned int)&data[4][-((guint32)(sysTs[0].pts))])))
    / 1000000000.0,
      *data,
      ((guint8)(((guint32)(v21)) >> 24)),
      ((guint8)(((guint32)(v21)) >> 16)),
      ((guint8)(((guint32)(v21)) >> 8)),
      (unsigned __int8)v21,
      ((guint8)(((guint32)(v20)) >> 24)),
      ((guint8)(((guint32)(v20)) >> 16)),
      ((guint8)(((guint32)(v20)) >> 8)),
      (unsigned __int8)v20);
  }
LABEL_11:
  TwcLocalMutex_Unlock(&self->lock);
  return 0;
}

/* ===========================================================================
 * FUNCTION : TwcPrcMgr_Cancel
 * ADDRESS  : 0x00433910 .. 0x00433966   (IDA ea 0x433910)
 * SOURCE   : ../I2jGstLib/prc/TwcPrcMgr.c:835   (CU ../I2jGstLib/prc/TwcPrcMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xb656e
 * STATUS   : ok (hexrays)
 * SUMMARY  : Look for a sched-queue item by id (or any) in the playing/ready states (state & 0xC); 0 when found, -1 otherwise.
 * ========================================================================= */
int __cdecl TwcPrcMgr_Cancel(TwcPrcMgr *self, guint32 id)
{
  GList *head; // eax
  GList *next; // edx
  guint32 *data; // eax
  GList *v5; // eax
  GList *v7; // edx

  head = self->sched_queue->head;
  if ( head == NULL )
    return -1;
  if ( id != 0 )
  {
    next = head->next;
    data = head->data;
    if ( id == data[11] )
      goto LABEL_6;
    while ( 1 )
    {
      v5 = next;
      if ( next == NULL )
        break;
      next = next->next;
      data = v5->data;
      if ( id == data[11] )
      {
LABEL_6:
        if ( (data[12] & 0xC) != 0 )
          return 0;
      }
    }
    return -1;
  }
  while ( 1 )
  {
    v7 = head->next;
    if ( (*((guint8 *)head->data + 48) & 0xC) != 0 )
      break;
    head = head->next;
    if ( v7 == NULL )
      return -1;
  }
  return 0;
}

