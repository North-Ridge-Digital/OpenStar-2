/* ===========================================================================
 * TwcPrcPlayer.c -- pre-recorded clip ("PRC") player / live-splice timeshifter
 *
 * Purpose in the pipeline
 * -----------------------
 * Plays a pre-recorded video(+audio) clip over the live broadcast by splicing
 * a TwcFileDecodeBin's output pads into the corresponding TwcInputSelector
 * ports and synthesizing a continuous timeline for them ("timeshift"): the
 * pr_timeshift_probe re-stamps every buffer's PTS/DTS from a running
 * time_base (33,366,666/7 ns per video frame at 29.97fps, 32 ms per audio
 * frame = one AC-3 frame at 48 kHz), pr_blocking_probe performs the timed
 * selector switch at the clip boundary and EOS falls back with
 * TwcInputSelector_SwitchNextFrom.  One TwcPrcPlayerStream per elementary
 * stream (vid_stream/is_vid=1, aud_stream) tracks the per-pad state machine;
 * TwcPrcPlayer holds the shared decode bin and clip start/stop PTSes.
 *
 * State machines
 * --------------
 * TwcPrcPlayer_State (../I2jGstLib/prc/TwcPrcPlayer.h:98): Idle, PreRoll1,
 * PreRoll2, Playing, Stopping, Done (name table CSWTCH_44).  Per-stream
 * blocking handshake in pr_blocking_probe: state 1 -> 2 arms the timed
 * switch-on.  Switch-in/switch-out have 3 s timeouts (3000000000 ns) in
 * TwcPrcPlayerStream_GetState, with stop_forced breaking the tie.
 *
 * Key data structures
 * -------------------
 * - TwcPrcPlayer (../I2jGstLib/prc/TwcPrcPlayer.h:106, size 224): owning
 *   pipeline element + TwcPrcPlPort (selector/pad pairs) + GstClock +
 *   TwcPrcSettings + clip start_ts/stop_ts + traceFlags + the TwcFileDecodeBin
 *   + vid_stream/aud_stream.
 * - TwcPrcPlayerStream (:73, size 80): player back-pointer, prc_pad (clip
 *   side) / is_pad + is (selector side), is_vid, state, probe ids, time_base /
 *   first_ts / frames (stamp synthesis) and switch_ts/stop_forced.
 * - TwcPrcPlPort (:21, size 16): {vid_inp_sel, vid_pad, aud_inp_sel, aud_pad}.
 *
 * GstPad probe masks used (raw values as in the export): 208 on prc_pad for
 * the timeshift stamping (buffer + downstream + upstream event data), 114 for
 * the blocking switch probe; event-type constants below (20510/12814/10254/
 * 28174/48641) are the GstEventType values this build compares -- their role
 * is annotated from the parse calls (caps/stream-start/EOS/QoS, INFERRED).
 *
 * GStreamer hooks: no element of its own (TwcPrcPlayer is a plain struct);
 * it wires TwcFileDecodeBin pads into TwcInputSelector elements and uses
 * "active-pad"/TwcInputSelector_* timed switching.
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/prc/TwcPrcPlayer.c  Funcs: 15 @ 0x00433968..0x00434b5a
 * Each function keeps address + original source line + DWARF DIE locator.
 * ===========================================================================*/

#include "TwcPrcPlayer.h"
#include <emmintrin.h>
#include <windows.h>
#include <glib.h>
#include <gst/gst.h>
#include "TwcInputSelector.h"
#include "TwcFileDecodeBin.h"
#include "TwcCcQueue.h"
#include "TwcOs.h"

/* File-scope statics (IDA data symbols).  The stream label of every log line
 * ("TwcPrcPlayerStream(%s)") is "vid" (0x4990b4) or "aud" (0x4990b8), read
 * from .rdata.  CSWTCH_44 (0x499424) was GCC's lookup table for the switch in
 * TwcPrcPlayer_State_String: Idle, WtBlock, WtSwitch, Playing, Stopping, Done. */
static int msgCnt_45910;          /* upstream QoS log divider */
static int inst_45970;            /* player instance counter (bin/sfx names) */

/* pr_timeshift_probe @ 0x433968   [0x00433968 .. 0x00433e25]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:24   DWARF .debug_info+0xbaf15
 *   Buffer/event probe on the clip pad: re-stamp every buffer's PTS and DTS
 *     from the stream's synthesized time_base (29.97fps video with a 2/3-frame
 *     +1ns trim, 32 ms audio frames), pace 20 ms per buffer, log under
 *     traceFlags; on EOS switch the selector to the next pad and drop the
 *     event; swallow upstream QoS events.
 */
GstPadProbeReturn __cdecl pr_timeshift_probe(GstPad *pad, GstPadProbeInfo *info, gpointer user_data)
{
  TwcPrcPlayerStream *self = (TwcPrcPlayerStream *)user_data;
  GstPadProbeType v3;
  GstBuffer *buf;             /* was data (buffer probes) */
  gint64 prevBase;            /* was v26 */
  int isVid;                  /* was v9 */
  const char *v10;
  GstEvent *evt;              /* was v12/v14 */
  guint32 evType;             /* was v13 */
  int v15, v16;
  double v17;
  const char *v18;
  char *v19;
  const char *v20;
  const char *name;
  const char *v22, *v23, *v24;
  const char *from_pad_4;
  GstCaps *caps;
  GstQOSType type[4];
  gdouble proportion[2];
  GstClockTimeDiff diff[2];
  GstClockTime timestamp[5];

  v3 = info->type;
  if ( (info->type & 0x10) != 0 )         /* buffer data */
  {
    buf = (GstBuffer *)info->data;
    if ( self->frames == 0 )              /* first buffer of the clip */
    {
      self->first_ts = GST_BUFFER_PTS(buf);   /* GstBuffer PTS at +40 */
      if ( (self->player->traceFlags & 2) != 0 )
      {
        /* unsigned 64 -> double (the 2^64 correction in the asm) */
        v17 = (double)GST_BUFFER_PTS(buf);
        g_printerr("First ts=%f ms., is_vid=%d\n", v17 / 1000000.0, self->is_vid);
      }
    }
    /* re-stamp PTS and DTS from the synthesized clip timeline */
    GST_BUFFER_PTS(buf) = self->time_base;   /* +40 */
    GST_BUFFER_DTS(buf) = self->time_base;   /* +48 */
    Sleep(0x14u);                        /* 20 ms pacing of the stamp clock */
    isVid = self->is_vid;
    if ( isVid != 0 )
    {
      prevBase = self->time_base;
      self->time_base = prevBase + 33366666;
      if ( self->frames % 3 != 0 )
        self->time_base = prevBase + 33366667;
      /* 2 of 3 frames advance 33,366,667 ns: exact 29.97fps (100100000/3) */
    }
    else
    {
      self->time_base += 32000000LL;     /* one AC-3 frame = 32 ms @48 kHz */
    }
    ++self->frames;
    if ( (self->player->traceFlags & 4) != 0 )
    {
      v10 = "vid";
      if ( isVid == 0 )
        v10 = "aud";
      g_printerr("%s pts=%3.3f ms.\n", v10, (double)(*(guint64 *)((char *)buf + 40)) / 1000000000.0);
      return GST_PAD_PROBE_OK;
    }
    return GST_PAD_PROBE_OK;
  }
  if ( (v3 & 0x40) != 0 )                /* downstream event */
  {
    evt = (GstEvent *)info->data;
    if ( evt == NULL )
      return GST_PAD_PROBE_OK;
    evType = *((guint32 *)evt + 9);       /* GstEvent type at +36 */
    if ( evType == 20510 )               /* INFERRED: ignored sticky event */
      return GST_PAD_PROBE_OK;
    if ( (self->player->traceFlags & 2) != 0 )
    {
      name = (const char *)gst_event_type_get_name(*((guint32 *)evt + 9));
      v22 = "vid";
      if ( self->is_vid == 0 )
        v22 = "aud";
      g_printerr("DsEvt(%s): %s\n", v22, name);
      evType = *((guint32 *)evt + 9);
    }
    if ( evType == 12814 )               /* INFERRED: CAPS event */
    {
      if ( (self->player->traceFlags & 2) == 0 )
        return GST_PAD_PROBE_OK;
      gst_event_parse_caps(evt, &caps);
      v19 = (char *)gst_caps_to_string(caps);
      v20 = "vid";
      if ( self->is_vid == 0 )
        v20 = "aud";
      g_printerr("Caps(%s): %s\n", v20, v19);
      g_free((TwcPrcMgr *)v19);
      return GST_PAD_PROBE_OK;
    }
    else
    {
      if ( evType <= 0x320E )
      {
        if ( evType == 10254 && (self->player->traceFlags & 2) != 0 )   /* INFERRED: STREAM_START */
        {
          gst_event_parse_stream_start(evt, &caps);
          /* format string has more slots than args in the export (kept) */
          g_printerr("Stream start(%s), PSTS(), sid=%s\n", (const char *)caps, from_pad_4);
          return GST_PAD_PROBE_OK;
        }
        return GST_PAD_PROBE_OK;
      }
      if ( evType != 28174 )             /* INFERRED: EOS event */
      {
        if ( evType == 48641 && (self->player->traceFlags & 2) != 0 )   /* INFERRED: QoS event */
        {
          gst_event_parse_qos(evt, type, proportion, diff, timestamp);
          g_printerr("type=%d, prop=%3.1f, diff=3.1f, ts=3.1f\n", type[0], proportion[0]);
          return GST_PAD_PROBE_OK;
        }
        return GST_PAD_PROBE_OK;
      }
      if ( (self->player->traceFlags & 2) != 0 )
      {
        v18 = "vid";
        if ( self->is_vid == 0 )
          v18 = "aud";
        g_printerr("TwcPrcPlayerStream(%s): EOS.  Switching to next pad\n", v18);
      }
      TwcInputSelector_SwitchNextFrom(self->is, self->is_pad);
      return GST_PAD_PROBE_DROP;
    }
  }
  else
  {
    if ( (v3 & 0x80) == 0 )              /* upstream event */
      return GST_PAD_PROBE_OK;
    evt = (GstEvent *)info->data;
    if ( evt == NULL )
      return GST_PAD_PROBE_OK;
    v15 = *((guint32 *)evt + 9);
    if ( v15 != 48641 )                  /* only QoS is acted on: swallowed */
    {
      if ( (self->player->traceFlags & 2) != 0 )
      {
        v23 = (const char *)gst_event_type_get_name(*((guint32 *)evt + 9));
        v24 = "vid";
        if ( self->is_vid == 0 )
          v24 = "aud";
        g_printerr("UsEvt(%s): %s\n", v24, v23);
        v15 = *((guint32 *)evt + 9);
      }
      if ( v15 != 48641 )
        return GST_PAD_PROBE_OK;
    }
    gst_event_parse_qos(evt, type, proportion, diff, timestamp);
    v16 = msgCnt_45910++;
    if ( v16 % 100 == 0 && (self->player->traceFlags & 2) != 0 )
      g_printerr(
        "type=%d, prop=%3.1f, diff=%3.1f, ts=%3.1f\n",
        type[0],
        proportion[0],
        (double)diff[0] / 1000000000.0,
        (double)timestamp[0] / 1000000000.0);
    return GST_PAD_PROBE_DROP;
  }
}

/* pr_blocking_probe @ 0x433e28   [0x00433e28 .. 0x00433f28]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:225   DWARF .debug_info+0xbb310
 *   Blocking probe arming the timed switch-in: on the first blocked
 *     downstream event with the stream in the pre-arm state, schedule
 *     TwcInputSelector_TimedSwitch(is, is_pad, player->start_ts) and remove
 *     the probe; logs events when tracing.
 */
GstPadProbeReturn __cdecl pr_blocking_probe(GstPad *pad, GstPadProbeInfo *info, gpointer user_data)
{
  TwcPrcPlayerStream *self = (TwcPrcPlayerStream *)user_data;
  GstEvent *evt;
  const char *v6;
  const char *v7;
  const char *name;
  const char *v9;
  gint64 switch_time;

  if ( (info->type & 0x40) != 0 )            /* downstream event */
  {
    evt = (GstEvent *)info->data;
    if ( evt != NULL && (self->player->traceFlags & 2) != 0 )
    {
      name = (const char *)gst_event_type_get_name(*((guint32 *)evt + 9));
      v9 = "vid";
      if ( self->is_vid == 0 )
        v9 = "aud";
      g_printerr("Block DsEvt(%s): %s\n", v9, name);
      if ( self->state != 1 )          /* only arm from the pre-switch state */
        return GST_PAD_PROBE_OK;
    }
    else if ( self->state != 1 )
    {
      return GST_PAD_PROBE_OK;
    }
    self->state = 2;                   /* armed: timed switch scheduled */
    switch_time = self->player->start_ts;
    self->switch_ts = switch_time;
    TwcInputSelector_TimedSwitch(self->is, self->is_pad, switch_time);
    return GST_PAD_PROBE_REMOVE;
  }
  else
  {
    if ( (info->type & 0x80) == 0 )        /* upstream event */
      return GST_PAD_PROBE_OK;
    evt = (GstEvent *)info->data;
    if ( evt == NULL || (self->player->traceFlags & 2) == 0 )
      return GST_PAD_PROBE_OK;
    v6 = (const char *)gst_event_type_get_name(*((guint32 *)evt + 9));
    v7 = "vid";
    if ( self->is_vid == 0 )
      v7 = "aud";
    g_printerr("Block UsEvt(%s): %s\n", v7, v6);
    return GST_PAD_PROBE_OK;
  }
}

/* TwcPrcPlayerStream_Init @ 0x433f28   [0x00433f28 .. 0x00433f34]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:274   DWARF .debug_info+0xbb3e3
 *   Set the stream state to TwcPrcPlayer_State_Idle.
 */
void __cdecl TwcPrcPlayerStream_Init(TwcPrcPlayerStream *self)
{
  self->state = TwcPrcPlayer_State_Idle;
}

/* TwcPrcPlayerStream_GetState @ 0x433f34   [0x00433f34 .. 0x00434174]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:282   DWARF .debug_info+0xbb401
 *   Advance the per-stream state machine against the clock: PreRoll2 ->
 *     Playing once the selector really switched (3 s switch-in timeout forces
 *     it), Playing -> Done when the selector moves off the clip pad, and
 *     Stopping with a 3 s switch-out timeout (stop_forced).
 */
TwcPrcPlayer_State __cdecl TwcPrcPlayerStream_GetState(TwcPrcPlayerStream *self)
{
  gint64 time;
  TwcPrcPlayer_State state;
  gint64 v4;
  gint64 v5;
  GstPad *is_pad;
  const char *v7;
  double v8;
  const char *v9;
  const char *v10;
  GstPad *apad;

  time = gst_clock_get_time(self->player->gstClock);
  state = self->state;
  if ( state != TwcPrcPlayer_State_PreRoll2 )
  {
    if ( state != TwcPrcPlayer_State_Playing )
      goto LABEL_3;
    v4 = time;
    g_object_get(self->is, "active-pad", &apad, 0);
    time = v4;
    if ( self->is_pad != apad )
    {
      self->state = TwcPrcPlayer_State_Done;
      state = TwcPrcPlayer_State_Done;
      goto LABEL_3;
    }
LABEL_17:
    state = self->state;
    goto LABEL_3;
  }
  v5 = time;
  g_object_get(self->is, "active-pad", &apad, 0);
  is_pad = self->is_pad;
  time = v5;
  if ( is_pad == apad )
  {
    self->state = TwcPrcPlayer_State_Playing;
    if ( (self->player->traceFlags & 1) != 0 )
    {
      v8 = (double)(v5 - self->switch_ts) / 1000000000.0;   /* signed 64 -> double (movq/fild) */
      v9 = "vid";
      if ( self->is_vid == 0 )
        v9 = "aud";
      g_printerr("TwcPrcPlayerStream(%s): switched ttg=%f\n", v9, v8);
      state = self->state;
      time = v5;
    }
    else
    {
      state = TwcPrcPlayer_State_Playing;
    }
  }
  else
  {
    if ( v5 - self->switch_ts <= 3000000000LL )
      goto LABEL_17;
    g_object_set(self->is, "active-pad", is_pad, 0);
    v7 = "vid";
    if ( self->is_vid == 0 )
      v7 = "aud";
    g_printerr("TwcPrcPlayerStream(%s): switch in timeout\n", v7);
    state = self->state;
    time = v5;
  }
LABEL_3:
  if ( self->stopping != 0 && (unsigned int)(state - 1) <= 3 )
  {
    if ( time - self->switch_ts <= 3000000000LL || self->stop_forced != 0 )
    {
      return TwcPrcPlayer_State_Stopping;
    }
    else
    {
      self->stop_forced = 1;
      TwcInputSelector_SwitchNextFrom(self->is, self->is_pad);
      v10 = "vid";
      if ( self->is_vid == 0 )
        v10 = "aud";
      g_printerr("TwcPrcPlayerStream(%s): switch out timeout\n", v10);
      return TwcPrcPlayer_State_Stopping;
    }
  }
  return state;
}

/* TwcPrcPlayerStream_Block @ 0x434174   [0x00434174 .. 0x004341ab]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:357   DWARF .debug_info+0xbb5d4
 *   Arm a blocking probe (mask 114) on the clip pad for later switch-in.
 */
void __cdecl TwcPrcPlayerStream_Block(TwcPrcPlayerStream *self)
{
  self->block_id = gst_pad_add_probe(self->prc_pad, 114, pr_blocking_probe, self, 0);
}

/* TwcPrcPlayerStream_Connect @ 0x4341ac   [0x004341ac .. 0x0043427a]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:373   DWARF .debug_info+0xbb6a2
 *   Flush the selector pad, link the clip pad into it and arm both the
 *     timeshift (208) and blocking (114) probes with time_base = the player's
 *     start_ts.
 */
void __cdecl TwcPrcPlayerStream_Connect(TwcPrcPlayerStream *self)
{
  TwcPrcPlayer *player;
  int v2;
  const char *v3;
  GstPad *prc_pad;
  int start_ts_high;

  player = self->player;
  TwcInputSelector_FlushPad(self->is, self->is_pad, 0);
  /* INFERRED (marked): the sink arg is self->is_pad -- the pair is confirmed
   * by gst_pad_unlink(self->prc_pad, self->is_pad) in Destroy2. */
  v2 = gst_pad_link(self->prc_pad, self->is_pad);
  if ( v2 != 0 )
  {
    v3 = "vid";
    if ( self->is_vid == 0 )
      v3 = "aud";
    g_printerr("TwcPrcPlayerStream_Start(%s): linkRes=%d\n", v3, v2);
  }
  else
  {
    prc_pad = self->prc_pad;
    self->time_base = player->start_ts;
    self->stamp_id = gst_pad_add_probe(prc_pad, 208, pr_timeshift_probe, self, 0);
    self->block_id = gst_pad_add_probe(self->prc_pad, 114, pr_blocking_probe, self, 0);
  }
}

/* TwcPrcPlayerStream_Stop @ 0x43427c   [0x0043427c .. 0x004342c1]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:413   DWARF .debug_info+0xbb7ff
 *   Mark the stream stopping and schedule the timed switch away at the
 *     player's stop_ts.
 */
int __cdecl TwcPrcPlayerStream_Stop(TwcPrcPlayerStream *self, gint64 stop_ts)
{
  self->stopping = 1;
  self->switch_ts = stop_ts;
  TwcInputSelector_TimedSwitch(self->is, NULL, self->player->stop_ts);
  return 0;
}

/* TwcPrcPlayerStream_Destroy1 @ 0x4342c4   [0x004342c4 .. 0x00434302]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:430   DWARF .debug_info+0xbb86a
 *   Back to Idle and re-arm the blocking probe on the clip pad.
 */
void __cdecl TwcPrcPlayerStream_Destroy1(TwcPrcPlayerStream *self)
{
  self->state = TwcPrcPlayer_State_Idle;
  self->block_id = gst_pad_add_probe(self->prc_pad, 114, pr_blocking_probe, self, 0);
}

/* TwcPrcPlayerStream_Destroy2 @ 0x434304   [0x00434304 .. 0x0043436b]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:439   DWARF .debug_info+0xbb8ee
 *   Unlink the clip pad from the selector and flush the selector pad.
 */
void __cdecl TwcPrcPlayerStream_Destroy2(TwcPrcPlayerStream *self)
{
  const char *v1;

  if ( gst_pad_unlink(self->prc_pad, self->is_pad) != 0 )
  {
    TwcInputSelector_FlushPad(self->is, self->is_pad, 1);
  }
  else
  {
    v1 = "vid";
    if ( self->is_vid == 0 )
      v1 = "aud";
    g_printerr("TwcPrcPlayerStream_Destroy2(%s): unlink failed\n", v1);
  }
}

/* TwcPrcPlayer_State_String @ 0x43436c   [0x0043436c .. 0x00434386]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:464   DWARF .debug_info+0xbb983
 *   State -> printable name via CSWTCH_44 ('?' out of range).
 */
const char *__cdecl TwcPrcPlayer_State_String(TwcPrcPlayer_State s)
{
  switch ( s )
  {
    case TwcPrcPlayer_State_Idle:     return "Idle";
    case TwcPrcPlayer_State_PreRoll1: return "WtBlock";
    case TwcPrcPlayer_State_PreRoll2: return "WtSwitch";
    case TwcPrcPlayer_State_Playing:  return "Playing";
    case TwcPrcPlayer_State_Stopping: return "Stopping";
    case TwcPrcPlayer_State_Done:     return "Done";
    default:                          return "?";
  }
}

/* TwcPrcPlayer_Init @ 0x434388   [0x00434388 .. 0x004343df]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:481   DWARF .debug_info+0xbb9a2
 *   Per-instance names ('pr_dec<N>' / '_pr<N>'), create the TwcFileDecodeBin
 *     and idle the player.
 */
int __cdecl TwcPrcPlayer_Init(TwcPrcPlayer *self)
{
  self->bin_name = (gchar *)g_strdup_printf("pr_dec%d", inst_45970);
  self->sfx_name = (gchar *)g_strdup_printf("_pr%d", inst_45970);
  self->decode_bin = (TwcFileDecodeBin *)twc_file_decode_bin_new();
  self->state = TwcPrcPlayer_State_Idle;
  ++inst_45970;
  return 0;
}

/* TwcPrcPlayer_Destroy @ 0x4343e0   [0x004343e0 .. 0x0043464d]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:500   DWARF .debug_info+0xbba3b
 *   Tear down an active player: block both streams, unlink + flush them,
 *     remove the decode bin from the pipeline and set it to NULL state,
 *     deactivate the CC queue source; finally destroy the decode bin and free
 *     the names.
 */
int __cdecl TwcPrcPlayer_Destroy(TwcPrcPlayer *self)
{
  TwcFileDecodeBin *decode_bin;
  const char *v3;
  GstElement *bin;
  TwcCcQueue *type;
  int v6;
  int v7;
  TwcFileDecodeBin *v8;
  TwcCcQueueSrc *p_ccQueueSrc;
  const char *v10;

  if ( self->state != TwcPrcPlayer_State_Idle )
  {
    decode_bin = self->decode_bin;
    self->vid_stream.state = TwcPrcPlayer_State_Idle;
    self->vid_stream.block_id = gst_pad_add_probe(
                                  self->vid_stream.prc_pad,
                                  114,
                                  pr_blocking_probe,
                                  &self->vid_stream,
                                  0);
    if ( self->use_audio != 0 )
    {
      self->aud_stream.state = TwcPrcPlayer_State_Idle;
      self->aud_stream.block_id = gst_pad_add_probe(
                                    self->aud_stream.prc_pad,
                                    114,
                                    pr_blocking_probe,
                                    &self->aud_stream,
                                    0);
    }
    if ( gst_pad_unlink(self->vid_stream.prc_pad, self->vid_stream.is_pad) != 0 )
    {
      TwcInputSelector_FlushPad(self->vid_stream.is, self->vid_stream.is_pad, 1);
    }
    else
    {
      v3 = "vid";
      if ( self->vid_stream.is_vid == 0 )
        v3 = "aud";
      g_printerr("TwcPrcPlayerStream_Destroy2(%s): unlink failed\n", v3);
    }
    if ( self->use_audio != 0 )
    {
      if ( gst_pad_unlink(self->aud_stream.prc_pad, self->aud_stream.is_pad) != 0 )
      {
        TwcInputSelector_FlushPad(self->aud_stream.is, self->aud_stream.is_pad, 1);
      }
      else
      {
        v10 = "vid";
        if ( self->aud_stream.is_vid == 0 )
          v10 = "aud";
        g_printerr("TwcPrcPlayerStream_Destroy2(%s): unlink failed\n", v10);
      }
    }
    self->state = TwcPrcPlayer_State_Idle;
    bin = decode_bin->bin;
    type = (TwcCcQueue *)gst_bin_get_type();
    /* INFERRED (marked): G_TYPE_CHECK_INSTANCE_CAST(self->pipeline, GST_TYPE_BIN,
     * GstBin); Hex-Rays dropped the cast-result assignment -- v6 below is that
     * result (== self->pipeline). */
    v6 = g_type_check_instance_cast((TwcOutMgr *)self->pipeline, type);
    gst_bin_remove_many(v6, bin, 0);
    if ( (self->traceFlags & 1) != 0 )
      g_printerr("TwcPrcPlayer_Destroy: setting bin state to null\n");
    v7 = gst_element_set_state(self->decode_bin->bin, 1);
    if ( v7 == 1 )
    {
      if ( (self->traceFlags & 1) != 0 )
        g_printerr("TwcPrcPlayer_Destroy: bin state now null\n");
    }
    else
    {
      g_print("TwcPrcPlayer_Destroy: bin set null ret = %d!\n", v7);
    }
    v8 = self->decode_bin;
    if ( v8 != NULL )
      p_ccQueueSrc = &v8->esDecodeBin->ccQueueSrc;
    else
      p_ccQueueSrc = NULL;
    TwcCcQueueSrc_Deactivate(p_ccQueueSrc);
  }
  if ( self->decode_bin != NULL )
    twc_file_decode_bin_destroy(self->decode_bin);
  g_free((TwcPrcMgr *)self->bin_name);
  g_free((TwcPrcMgr *)self->sfx_name);
  TwcOs_PrintMemoryInfo(0);
  return 0;
}

/* TwcPrcPlayer_GetState @ 0x434650   [0x00434650 .. 0x00434701]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:566   DWARF .debug_info+0xbbd94
 *   Aggregate player state = min over the video and (optional) audio stream
 *     states (capped at state+1); logs transitions when tracing.
 */
TwcPrcPlayer_State __cdecl TwcPrcPlayer_GetState(TwcPrcPlayer *self)
{
  TwcPrcPlayer_State state;
  TwcPrcPlayer_State v2;
  TwcPrcPlayer_State v3;
  const char *v4;
  TwcPrcPlayer_State v6;

  state = self->state;
  if ( (unsigned int)(state - 1) > 3 )
    return state;
  v2 = state + 1;
  v3 = TwcPrcPlayerStream_GetState(&self->vid_stream);
  if ( v3 <= state + 1 )
    v2 = v3;
  if ( self->use_audio != 0 )
  {
    v6 = TwcPrcPlayerStream_GetState(&self->aud_stream);
    if ( v2 > v6 )
      v2 = v6;
  }
  self->state = v2;
  if ( state == v2 )
    return state;
  if ( (self->traceFlags & 1) != 0 )
  {
    /* TwcPrcPlayer_State_String inlined twice (CSWTCH_44 lookups) */
    g_printerr("Player state changed from %s to %s\n",
               TwcPrcPlayer_State_String(state), TwcPrcPlayer_State_String(v2));
    return self->state;
  }
  return v2;
}

/* TwcPrcPlayer_Start @ 0x434704   [0x00434704 .. 0x00434ac2]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:655   DWARF .debug_info+0xbbe50
 *   Configure the TwcFileDecodeBin from TwcPrcSettings
 *     (frame/aspect/caps/opts) for the clip file, open it, activate CC queuing
 *     with the clip start/stop PTSes, add the bin to the pipeline, wire +
 *     probe the video (and optional audio) stream pads and set the bin to
 *     PLAYING.
 */
int __cdecl TwcPrcPlayer_Start(TwcPrcPlayer *self, gint64 start_ts, gint64 stop_ts, gchar *filePath)
{
  TwcFileDecodeBin *decode_bin;
  TwcPrcSettings *settings;
  int bcstAudio;
  TwcFileDecodeBin *v7;
  TwcCcQueueSrc *p_ccQueueSrc;
  GstElement *bin;
  TwcCcQueue *type;
  int v11;
  TwcPrcPlPort *pl_port;
  GstElement *vid_inp_sel;
  GstPad *pad_;
  int v15;
  const char *v16;
  GstPad *prc_pad;
  int start_ts_high;
  TwcPrcPlPort *v20;
  GstElement *aud_inp_sel;
  GstPad *aud_pad;
  int v23;
  const char *v24;
  GstPad *v25;
  int v26;

  decode_bin = self->decode_bin;
  decode_bin->name = self->bin_name;
  decode_bin->sfx = self->sfx_name;
  settings = self->settings;
  decode_bin->frame_width = settings->frame_width;
  decode_bin->frame_height = settings->frame_height;
  decode_bin->aspectNum = settings->aspectNum;
  decode_bin->aspectDen = settings->aspectDen;
  decode_bin->opts = settings->decOpts;
  decode_bin->use = 2;
  decode_bin->filePath = filePath;
  decode_bin->bcstPgm = settings->bcstPgm;
  decode_bin->useFilmMode = 1;
  decode_bin->videoScaleOpt = settings->videoScaleOpt;
  decode_bin->useVideoBox = settings->useVideoBox;
  bcstAudio = settings->bcstAudio;
  decode_bin->bcstAudio = bcstAudio;
  self->use_audio = bcstAudio != 0;
  decode_bin->downMixOpt = settings->downMixOpt;
  decode_bin->h264 = settings->h264;
  decode_bin->vid_out_caps = settings->vid_out_caps;
  decode_bin->aud_out_caps = settings->aud_caps;
  decode_bin->traceFlags = 0;
  decode_bin->ccQueue = settings->ccQueue;
  if ( twc_file_decode_bin_open(decode_bin) == 0 )
  {
    g_printerr("TwcPrcPlayer: TwcDecodeBin open failed\n");
    return -1;
  }
  v7 = self->decode_bin;
  if ( v7 != NULL )
    p_ccQueueSrc = &v7->esDecodeBin->ccQueueSrc;
  else
    p_ccQueueSrc = NULL;
  p_ccQueueSrc->start_ts = start_ts;
  p_ccQueueSrc->stop_ts = stop_ts;
  TwcCcQueueSrc_Activate(p_ccQueueSrc);
  bin = decode_bin->bin;
  type = (TwcCcQueue *)gst_bin_get_type();
  /* INFERRED (marked): see the twin note in TwcPrcPlayer_Destroy; v11 below
   * is the dropped G_TYPE_CHECK_INSTANCE_CAST result. */
  v11 = g_type_check_instance_cast((TwcOutMgr *)self->pipeline, type);
  gst_bin_add_many(v11, bin, 0);
  self->vid_stream.state = TwcPrcPlayer_State_PreRoll1;
  self->vid_stream.player = self;
  self->vid_stream.prc_pad = self->decode_bin->vid_out_pad;
  pl_port = self->pl_port;
  vid_inp_sel = pl_port->vid_inp_sel;
  self->vid_stream.is = pl_port->vid_inp_sel;
  pad_ = pl_port->vid_pad;
  self->vid_stream.is_pad = pad_;
  self->vid_stream.is_vid = 1;
  TwcInputSelector_FlushPad(vid_inp_sel, pad_, 0);
  v15 = gst_pad_link(self->vid_stream.prc_pad, self->vid_stream.is_pad);
  if ( v15 != 0 )
  {
    v16 = "vid";
    if ( self->vid_stream.is_vid == 0 )
      v16 = "aud";
    g_printerr("TwcPrcPlayerStream_Start(%s): linkRes=%d\n", v16, v15);
    if ( self->use_audio == 0 )
      goto LABEL_8;
    goto LABEL_11;
  }
  prc_pad = self->vid_stream.prc_pad;
  self->vid_stream.time_base = self->start_ts;
  self->vid_stream.stamp_id = gst_pad_add_probe(prc_pad, 208, pr_timeshift_probe, &self->vid_stream, 0);
  self->vid_stream.block_id = gst_pad_add_probe(self->vid_stream.prc_pad, 114, pr_blocking_probe, &self->vid_stream, 0);
  if ( self->use_audio != 0 )
  {
LABEL_11:
    self->aud_stream.state = TwcPrcPlayer_State_PreRoll1;
    self->aud_stream.player = self;
    self->aud_stream.prc_pad = self->decode_bin->aud_out_pad;
    v20 = self->pl_port;
    aud_inp_sel = v20->aud_inp_sel;
    self->aud_stream.is = aud_inp_sel;
    aud_pad = v20->aud_pad;
    self->aud_stream.is_pad = aud_pad;
    self->aud_stream.is_vid = 0;
    TwcInputSelector_FlushPad(aud_inp_sel, aud_pad, 0);
    v23 = gst_pad_link(self->aud_stream.prc_pad, self->aud_stream.is_pad);
    if ( v23 != 0 )
    {
      v24 = "vid";
      if ( self->aud_stream.is_vid == 0 )
        v24 = "aud";
      g_printerr("TwcPrcPlayerStream_Start(%s): linkRes=%d\n", v24, v23);
    }
    else
    {
      v25 = self->aud_stream.prc_pad;
      self->aud_stream.time_base = self->start_ts;
      self->aud_stream.stamp_id = gst_pad_add_probe(v25, 208, pr_timeshift_probe, &self->aud_stream, 0);
      self->aud_stream.block_id = gst_pad_add_probe(
                                    self->aud_stream.prc_pad,
                                    114,
                                    pr_blocking_probe,
                                    &self->aud_stream,
                                    0);
    }
  }
LABEL_8:
  self->state = TwcPrcPlayer_State_PreRoll1;
  if ( gst_element_set_state(self->decode_bin->bin, 4) != 0 )
    return 0;
  g_printerr("TwcPrcPlayer: Can't set bin to play state\n");
  self->vid_stream.state = TwcPrcPlayer_State_Done;
  self->aud_stream.state = TwcPrcPlayer_State_Done;
  return -1;
}

/* TwcPrcPlayer_Stop @ 0x434ac4   [0x00434ac4 .. 0x00434b5a]
 *   orig ../I2jGstLib/prc/TwcPrcPlayer.c:758   DWARF .debug_info+0xbc24b
 *   Schedule the timed switch-away for both streams at stop_ts.
 */
int __cdecl TwcPrcPlayer_Stop(TwcPrcPlayer *self, gint64 stop_ts)
{
  self->vid_stream.stopping = 1;
  self->vid_stream.switch_ts = stop_ts;
  TwcInputSelector_TimedSwitch(self->vid_stream.is, NULL, self->vid_stream.player->stop_ts);
  if ( self->use_audio != 0 )
  {
    self->aud_stream.stopping = 1;
    self->aud_stream.switch_ts = stop_ts;
    TwcInputSelector_TimedSwitch(self->aud_stream.is, NULL, self->aud_stream.player->stop_ts);
  }
  return 0;
}
