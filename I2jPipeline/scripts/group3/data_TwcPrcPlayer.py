# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/prc/TwcPrcPlayer.c  (GROUP 3)

FILE = "TwcPrcPlayer.c"
CU = "../I2jGstLib/prc/TwcPrcPlayer.c"

SRC_HEADER = r"""/* ===========================================================================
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
 * ===========================================================================*/"""

INCLUDES = [
    '#include "TwcPrcPlayer.h"',
    "#include <emmintrin.h>",
    "#include <windows.h>",
    "#include <glib.h>",
    "#include <gst/gst.h>",
    '#include "TwcInputSelector.h"',
    '#include "TwcFileDecodeBin.h"',
    '#include "TwcCcQueue.h"',
    '#include "TwcOs.h"',
]

SRC_PRELUDE = r"""/* File-scope statics (IDA data symbols).  unk_4990B4/unk_4990B8 are the two
 * stream labels printed by every log line ("TwcPrcPlayerStream(%s)"); INFERRED
 * to be "vid"/"aud" (values live in .rodata). */
extern const char unk_4990B4[];   /* label when is_vid != 0 */
extern const char unk_4990B8[];   /* label when is_vid == 0 */
extern const char *const CSWTCH_44[];   /* TwcPrcPlayer_State name table */
static int msgCnt_45910;          /* upstream QoS log divider */
static int inst_45970;            /* player instance counter (bin/sfx names) */"""

H_INTRO = r"""/* ===========================================================================
 * TwcPrcPlayer.h -- reconstructed interface of ../I2jGstLib/prc/TwcPrcPlayer.c
 *
 * Pre-recorded clip player: splices TwcFileDecodeBin pads into the live
 * TwcInputSelector path and synthesizes a clip-local timeline (29.97fps video
 * / 32 ms audio frames).  Types reconstructed from .debug_info (original
 * ../I2jGstLib/prc/TwcPrcPlayer.h not recovered; +off = DWARF offsets).
 * ===========================================================================*/"""

H_INCLUDES = [
    "#include <glib.h>",
    "#include <gst/gst.h>",
]

SUMMARIES = {
    "pr_timeshift_probe":
        "Buffer/event probe on the clip pad: re-stamp every buffer's PTS and "
        "DTS from the stream's synthesized time_base (29.97fps video with a "
        "2/3-frame +1ns trim, 32 ms audio frames), pace 20 ms per buffer, log "
        "under traceFlags; on EOS switch the selector to the next pad and drop "
        "the event; swallow upstream QoS events.",
    "pr_blocking_probe":
        "Blocking probe arming the timed switch-in: on the first blocked "
        "downstream event with the stream in the pre-arm state, schedule "
        "TwcInputSelector_TimedSwitch(is, is_pad, player->start_ts) and remove "
        "the probe; logs events when tracing.",
    "TwcPrcPlayerStream_Init":
        "Set the stream state to TwcPrcPlayer_State_Idle.",
    "TwcPrcPlayerStream_GetState":
        "Advance the per-stream state machine against the clock: PreRoll2 -> "
        "Playing once the selector really switched (3 s switch-in timeout "
        "forces it), Playing -> Done when the selector moves off the clip pad, "
        "and Stopping with a 3 s switch-out timeout (stop_forced).",
    "TwcPrcPlayerStream_Block":
        "Arm a blocking probe (mask 114) on the clip pad for later switch-in.",
    "TwcPrcPlayerStream_Connect":
        "Flush the selector pad, link the clip pad into it and arm both the "
        "timeshift (208) and blocking (114) probes with time_base = the "
        "player's start_ts.",
    "TwcPrcPlayerStream_Stop":
        "Mark the stream stopping and schedule the timed switch away at the "
        "player's stop_ts.",
    "TwcPrcPlayerStream_Destroy1":
        "Back to Idle and re-arm the blocking probe on the clip pad.",
    "TwcPrcPlayerStream_Destroy2":
        "Unlink the clip pad from the selector and flush the selector pad.",
    "TwcPrcPlayer_State_String":
        "State -> printable name via CSWTCH_44 ('?' out of range).",
    "TwcPrcPlayer_Init":
        "Per-instance names ('pr_dec<N>' / '_pr<N>'), create the "
        "TwcFileDecodeBin and idle the player.",
    "TwcPrcPlayer_Destroy":
        "Tear down an active player: block both streams, unlink + flush them, "
        "remove the decode bin from the pipeline and set it to NULL state, "
        "deactivate the CC queue source; finally destroy the decode bin and "
        "free the names.",
    "TwcPrcPlayer_GetState":
        "Aggregate player state = min over the video and (optional) audio "
        "stream states (capped at state+1); logs transitions when tracing.",
    "TwcPrcPlayer_Start":
        "Configure the TwcFileDecodeBin from TwcPrcSettings (frame/aspect/"
        "caps/opts) for the clip file, open it, activate CC queuing with the "
        "clip start/stop PTSes, add the bin to the pipeline, wire + probe the "
        "video (and optional audio) stream pads and set the bin to PLAYING.",
    "TwcPrcPlayer_Stop":
        "Schedule the timed switch-away for both streams at stop_ts.",
}

EDITS = [
    # ---- pr_timeshift_probe: typed rewrite of the offset soup ----
    (r"""  GstPadProbeType v3; // edx
  unsigned __int64 *data; // edi
  unsigned int v5; // eax
  signed int v6; // edx
  int v7; // eax
  int v8; // edx
  int v9; // ebp
  const char *v10; // eax
  _DWORD *v12; // ebx
  unsigned int v13; // eax
  _DWORD *v14; // ebx
  int v15; // eax
  int v16; // eax
  double v17; // st7
  const char *v18; // eax
  char *v19; // ebx
  const char *v20; // edx
  const char *name; // eax
  const char *v22; // edx
  const char *v23; // eax
  const char *v24; // edx
  const char *from_pad_4; // [esp+8h] [ebp-A4h]
  __int64 v26; // [esp+20h] [ebp-8Ch]
  GstCaps *caps; // [esp+4Ch] [ebp-60h] BYREF
  GstQOSType type[4]; // [esp+50h] [ebp-5Ch] BYREF
  gdouble proportion[2]; // [esp+60h] [ebp-4Ch] BYREF
  GstClockTimeDiff diff[2]; // [esp+70h] [ebp-3Ch] BYREF
  GstClockTime timestamp[5]; // [esp+80h] [ebp-2Ch] BYREF

  v3 = info->type;
  if ( (info->type & 0x10) != 0 )
  {
    data = (unsigned __int64 *)info->data;
    if ( *((_DWORD *)user_data + 14) == 0 )
    {
      v5 = *((_DWORD *)data + 10);
      v6 = *((_DWORD *)data + 11);
      *((_DWORD *)user_data + 12) = v5;
      *((_DWORD *)user_data + 13) = v6;
      if ( (*(_BYTE *)(*(_DWORD *)user_data + 32) & 2) != 0 )
      {
        v17 = (double)_mm_unpacklo_epi32(_mm_cvtsi32_si128(v5), _mm_cvtsi32_si128(v6)).m128i_i64[0];
        if ( v6 < 0 )
          v17 = v17 + 1.8446744e19;
        g_printerr((I2JPipeline *)"First ts=%f ms., is_vid=%d\n", v17 / 1000000.0, *((_DWORD *)user_data + 4));
      }
    }
    v7 = *((_DWORD *)user_data + 10);
    v8 = *((_DWORD *)user_data + 11);
    *((_DWORD *)data + 10) = v7;
    *((_DWORD *)data + 11) = v8;
    *((_DWORD *)data + 12) = v7;
    *((_DWORD *)data + 13) = v8;
    Sleep(0x14u);
    v9 = *((_DWORD *)user_data + 4);
    if ( v9 != 0 )
    {
      v26 = *((_QWORD *)user_data + 5);
      *((_QWORD *)user_data + 5) = v26 + 33366666;
      if ( *((_DWORD *)user_data + 14) % 3 != 0 )
        *((_QWORD *)user_data + 5) = v26 + 33366667;
    }
    else
    {
      *((_QWORD *)user_data + 5) += 32000000LL;
    }
    ++*((_DWORD *)user_data + 14);
    if ( (*(_BYTE *)(*(_DWORD *)user_data + 32) & 4) != 0 )
    {
      v10 = (const char *)&unk_4990B4;
      if ( v9 == 0 )
        v10 = (const char *)&unk_4990B8;
      g_printerr((I2JPipeline *)"%s pts=%3.3f ms.\n", v10, (double)data[5] / 1000000000.0);
      return GST_PAD_PROBE_OK;
    }
    return GST_PAD_PROBE_OK;
  }
  if ( (v3 & 0x40) != 0 )
  {
    v12 = info->data;
    if ( v12 == nullptr )
      return GST_PAD_PROBE_OK;
    v13 = v12[9];
    if ( v13 == 20510 )
      return GST_PAD_PROBE_OK;
    if ( (*(_BYTE *)(*(_DWORD *)user_data + 32) & 2) != 0 )
    {
      name = (const char *)gst_event_type_get_name(v12[9]);
      v22 = (const char *)&unk_4990B4;
      if ( *((_DWORD *)user_data + 4) == 0 )
        v22 = (const char *)&unk_4990B8;
      g_printerr((I2JPipeline *)"DsEvt(%s): %s\n", v22, name);
      v13 = v12[9];
    }
    if ( v13 == 12814 )
    {
      if ( (*(_BYTE *)(*(_DWORD *)user_data + 32) & 2) == 0 )
        return GST_PAD_PROBE_OK;
      gst_event_parse_caps(v12, &caps);
      v19 = (char *)gst_caps_to_string(caps);
      v20 = (const char *)&unk_4990B4;
      if ( *((_DWORD *)user_data + 4) == 0 )
        v20 = (const char *)&unk_4990B8;
      g_printerr((I2JPipeline *)"Caps(%s): %s\n", v20, v19);
      g_free((TwcPrcMgr *)v19);
      return GST_PAD_PROBE_OK;
    }
    else
    {
      if ( v13 <= 0x320E )
      {
        if ( v13 == 10254 && (*(_BYTE *)(*(_DWORD *)user_data + 32) & 2) != 0 )
        {
          gst_event_parse_stream_start(v12, &caps);
          g_printerr((I2JPipeline *)"Stream start(%s), PSTS(), sid=%s\n", (const char *)caps, from_pad_4);
          return GST_PAD_PROBE_OK;
        }
        return GST_PAD_PROBE_OK;
      }
      if ( v13 != 28174 )
      {
        if ( v13 == 48641 && (*(_BYTE *)(*(_DWORD *)user_data + 32) & 2) != 0 )
        {
          gst_event_parse_qos(v12, type, proportion, diff, timestamp);
          g_printerr((I2JPipeline *)"type=%d, prop=%3.1f, diff=3.1f, ts=3.1f\n", type[0], proportion[0]);
          return GST_PAD_PROBE_OK;
        }
        return GST_PAD_PROBE_OK;
      }
      if ( (*(_BYTE *)(*(_DWORD *)user_data + 32) & 2) != 0 )
      {
        v18 = (const char *)&unk_4990B4;
        if ( *((_DWORD *)user_data + 4) == 0 )
          v18 = (const char *)&unk_4990B8;
        g_printerr((I2JPipeline *)"TwcPrcPlayerStream(%s): EOS.  Switching to next pad\n", v18);
      }
      TwcInputSelector_SwitchNextFrom(*((GstElement **)user_data + 3), *((GstPad **)user_data + 2));
      return GST_PAD_PROBE_DROP;
    }
  }
  else
  {
    if ( (v3 & 0x80) == 0 )
      return GST_PAD_PROBE_OK;
    v14 = info->data;
    if ( v14 == nullptr )
      return GST_PAD_PROBE_OK;
    v15 = v14[9];
    if ( v15 != 48641 )
    {
      if ( (*(_BYTE *)(*(_DWORD *)user_data + 32) & 2) != 0 )
      {
        v23 = (const char *)gst_event_type_get_name(v14[9]);
        v24 = (const char *)&unk_4990B4;
        if ( *((_DWORD *)user_data + 4) == 0 )
          v24 = (const char *)&unk_4990B8;
        g_printerr((I2JPipeline *)"UsEvt(%s): %s\n", v24, v23);
        v15 = v14[9];
      }
      if ( v15 != 48641 )
        return GST_PAD_PROBE_OK;
    }
    gst_event_parse_qos(v14, type, proportion, diff, timestamp);
    v16 = msgCnt_45910++;
    if ( v16 % 100 == 0 && (*(_BYTE *)(*(_DWORD *)user_data + 32) & 2) != 0 )
      g_printerr(
        (I2JPipeline *)"type=%d, prop=%3.1f, diff=%3.1f, ts=%3.1f\n",
        type[0],
        proportion[0],
        (double)diff[0] / 1000000000.0,
        (double)timestamp[0] / 1000000000.0);
    return GST_PAD_PROBE_DROP;
  }""",
     r"""  TwcPrcPlayerStream *self = (TwcPrcPlayerStream *)user_data;
  GstPadProbeType v3;
  GstBuffer *buf;             /* was data (buffer probes) */
  guint32 ptsLo, ptsHi;       /* was v5/v6 */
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
      ptsLo = *((_DWORD *)buf + 10);      /* GstBuffer PTS at +40 */
      ptsHi = *((_DWORD *)buf + 11);
      *((_DWORD *)&self->first_ts + 0) = ptsLo;
      *((_DWORD *)&self->first_ts + 1) = ptsHi;
      if ( (self->player->traceFlags & 2) != 0 )
      {
        /* uint64 -> double (the export used an MSVC __m128i member view) */
        v17 = (double)__PAIR64__(ptsHi, ptsLo);
        if ( ptsHi < 0 )
          v17 = v17 + 1.8446744e19;
        g_printerr((I2JPipeline *)"First ts=%f ms., is_vid=%d\n", v17 / 1000000.0, self->is_vid);
      }
    }
    /* re-stamp PTS and DTS from the synthesized clip timeline */
    *((_DWORD *)buf + 10) = *((_DWORD *)&self->time_base + 0);   /* PTS  +40 */
    *((_DWORD *)buf + 11) = *((_DWORD *)&self->time_base + 1);
    *((_DWORD *)buf + 12) = *((_DWORD *)&self->time_base + 0);   /* DTS  +48 */
    *((_DWORD *)buf + 13) = *((_DWORD *)&self->time_base + 1);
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
      v10 = (const char *)&unk_4990B4;
      if ( isVid == 0 )
        v10 = (const char *)&unk_4990B8;
      g_printerr((I2JPipeline *)"%s pts=%3.3f ms.\n", v10, (double)(*(guint64 *)((char *)buf + 40)) / 1000000000.0);
      return GST_PAD_PROBE_OK;
    }
    return GST_PAD_PROBE_OK;
  }
  if ( (v3 & 0x40) != 0 )                /* downstream event */
  {
    evt = (GstEvent *)info->data;
    if ( evt == nullptr )
      return GST_PAD_PROBE_OK;
    evType = *((_DWORD *)evt + 9);       /* GstEvent type at +36 */
    if ( evType == 20510 )               /* INFERRED: ignored sticky event */
      return GST_PAD_PROBE_OK;
    if ( (self->player->traceFlags & 2) != 0 )
    {
      name = (const char *)gst_event_type_get_name(*((guint32 *)evt + 9));
      v22 = (const char *)&unk_4990B4;
      if ( self->is_vid == 0 )
        v22 = (const char *)&unk_4990B8;
      g_printerr((I2JPipeline *)"DsEvt(%s): %s\n", v22, name);
      evType = *((_DWORD *)evt + 9);
    }
    if ( evType == 12814 )               /* INFERRED: CAPS event */
    {
      if ( (self->player->traceFlags & 2) == 0 )
        return GST_PAD_PROBE_OK;
      gst_event_parse_caps(evt, &caps);
      v19 = (char *)gst_caps_to_string(caps);
      v20 = (const char *)&unk_4990B4;
      if ( self->is_vid == 0 )
        v20 = (const char *)&unk_4990B8;
      g_printerr((I2JPipeline *)"Caps(%s): %s\n", v20, v19);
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
          g_printerr((I2JPipeline *)"Stream start(%s), PSTS(), sid=%s\n", (const char *)caps, from_pad_4);
          return GST_PAD_PROBE_OK;
        }
        return GST_PAD_PROBE_OK;
      }
      if ( evType != 28174 )             /* INFERRED: EOS event */
      {
        if ( evType == 48641 && (self->player->traceFlags & 2) != 0 )   /* INFERRED: QoS event */
        {
          gst_event_parse_qos(evt, type, proportion, diff, timestamp);
          g_printerr((I2JPipeline *)"type=%d, prop=%3.1f, diff=3.1f, ts=3.1f\n", type[0], proportion[0]);
          return GST_PAD_PROBE_OK;
        }
        return GST_PAD_PROBE_OK;
      }
      if ( (self->player->traceFlags & 2) != 0 )
      {
        v18 = (const char *)&unk_4990B4;
        if ( self->is_vid == 0 )
          v18 = (const char *)&unk_4990B8;
        g_printerr((I2JPipeline *)"TwcPrcPlayerStream(%s): EOS.  Switching to next pad\n", v18);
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
    if ( evt == nullptr )
      return GST_PAD_PROBE_OK;
    v15 = *((_DWORD *)evt + 9);
    if ( v15 != 48641 )                  /* only QoS is acted on: swallowed */
    {
      if ( (self->player->traceFlags & 2) != 0 )
      {
        v23 = (const char *)gst_event_type_get_name(*((guint32 *)evt + 9));
        v24 = (const char *)&unk_4990B4;
        if ( self->is_vid == 0 )
          v24 = (const char *)&unk_4990B8;
        g_printerr((I2JPipeline *)"UsEvt(%s): %s\n", v24, v23);
        v15 = *((_DWORD *)evt + 9);
      }
      if ( v15 != 48641 )
        return GST_PAD_PROBE_OK;
    }
    gst_event_parse_qos(evt, type, proportion, diff, timestamp);
    v16 = msgCnt_45910++;
    if ( v16 % 100 == 0 && (self->player->traceFlags & 2) != 0 )
      g_printerr(
        (I2JPipeline *)"type=%d, prop=%3.1f, diff=%3.1f, ts=%3.1f\n",
        type[0],
        proportion[0],
        (double)diff[0] / 1000000000.0,
        (double)timestamp[0] / 1000000000.0);
    return GST_PAD_PROBE_DROP;
  }"""),

    # ---- pr_blocking_probe: typed rewrite ----
    (r"""  _DWORD *data; // eax
  _DWORD *v5; // eax
  const char *v6; // eax
  const char *v7; // edx
  const char *name; // eax
  const char *v9; // edx
  gint64 switch_time; // rax

  if ( (info->type & 0x40) != 0 )
  {
    data = info->data;
    if ( data != nullptr && (*(_BYTE *)(*(_DWORD *)user_data + 32) & 2) != 0 )
    {
      name = (const char *)gst_event_type_get_name(data[9]);
      v9 = (const char *)&unk_4990B4;
      if ( *((_DWORD *)user_data + 4) == 0 )
        v9 = (const char *)&unk_4990B8;
      g_printerr((I2JPipeline *)"Block DsEvt(%s): %s\n", v9, name);
      if ( *((_DWORD *)user_data + 6) != 1 )
        return GST_PAD_PROBE_OK;
    }
    else if ( *((_DWORD *)user_data + 6) != 1 )
    {
      return GST_PAD_PROBE_OK;
    }
    *((_DWORD *)user_data + 6) = 2;
    switch_time = *(_QWORD *)(*(_DWORD *)user_data + 16);
    *((_QWORD *)user_data + 8) = switch_time;
    TwcInputSelector_TimedSwitch(*((GstElement **)user_data + 3), *((GstPad **)user_data + 2), switch_time);
    return GST_PAD_PROBE_REMOVE;
  }
  else
  {
    if ( (info->type & 0x80) == 0 )
      return GST_PAD_PROBE_OK;
    v5 = info->data;
    if ( v5 == nullptr || (*(_BYTE *)(*(_DWORD *)user_data + 32) & 2) == 0 )
      return GST_PAD_PROBE_OK;
    v6 = (const char *)gst_event_type_get_name(v5[9]);
    v7 = (const char *)&unk_4990B4;
    if ( *((_DWORD *)user_data + 4) == 0 )
      v7 = (const char *)&unk_4990B8;
    g_printerr((I2JPipeline *)"Block UsEvt(%s): %s\n", v7, v6);
    return GST_PAD_PROBE_OK;
  }""",
     r"""  TwcPrcPlayerStream *self = (TwcPrcPlayerStream *)user_data;
  GstEvent *evt;
  const char *v6;
  const char *v7;
  const char *name;
  const char *v9;
  gint64 switch_time;

  if ( (info->type & 0x40) != 0 )            /* downstream event */
  {
    evt = (GstEvent *)info->data;
    if ( evt != nullptr && (self->player->traceFlags & 2) != 0 )
    {
      name = (const char *)gst_event_type_get_name(*((guint32 *)evt + 9));
      v9 = (const char *)&unk_4990B4;
      if ( self->is_vid == 0 )
        v9 = (const char *)&unk_4990B8;
      g_printerr((I2JPipeline *)"Block DsEvt(%s): %s\n", v9, name);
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
    if ( evt == nullptr || (self->player->traceFlags & 2) == 0 )
      return GST_PAD_PROBE_OK;
    v6 = (const char *)gst_event_type_get_name(*((guint32 *)evt + 9));
    v7 = (const char *)&unk_4990B4;
    if ( self->is_vid == 0 )
      v7 = (const char *)&unk_4990B8;
    g_printerr((I2JPipeline *)"Block UsEvt(%s): %s\n", v7, v6);
    return GST_PAD_PROBE_OK;
  }"""),

    # ---- gst_pad_link sites: 2nd argument recovered (cf. unlink sites) ----
    ("""  v2 = gst_pad_link(self->prc_pad);""",
     """  /* INFERRED (marked): the sink arg is self->is_pad -- the pair is confirmed
   * by gst_pad_unlink(self->prc_pad, self->is_pad) in Destroy2. */
  v2 = gst_pad_link(self->prc_pad, self->is_pad);"""),
    ("""  v15 = gst_pad_link(self->vid_stream.prc_pad);""",
     """  v15 = gst_pad_link(self->vid_stream.prc_pad, self->vid_stream.is_pad);"""),
    ("""  v23 = gst_pad_link(self->aud_stream.prc_pad);""",
     """  v23 = gst_pad_link(self->aud_stream.prc_pad, self->aud_stream.is_pad);"""),

    # ---- 64-bit time_base copies ----
    ("""    prc_pad = self->prc_pad;
    start_ts_high = HIDWORD(player->start_ts);
    LODWORD(self->time_base) = player->start_ts;
    HIDWORD(self->time_base) = start_ts_high;""",
     """    prc_pad = self->prc_pad;
    self->time_base = player->start_ts;"""),
    ("""  prc_pad = self->vid_stream.prc_pad;
  start_ts_high = HIDWORD(self->start_ts);
  LODWORD(self->vid_stream.time_base) = self->start_ts;
  HIDWORD(self->vid_stream.time_base) = start_ts_high;""",
     """  prc_pad = self->vid_stream.prc_pad;
  self->vid_stream.time_base = self->start_ts;"""),
    ("""      v25 = self->aud_stream.prc_pad;
      v26 = HIDWORD(self->start_ts);
      LODWORD(self->aud_stream.time_base) = self->start_ts;
      HIDWORD(self->aud_stream.time_base) = v26;""",
     """      v25 = self->aud_stream.prc_pad;
      self->aud_stream.time_base = self->start_ts;"""),

    # ---- G_TYPE_CHECK_INSTANCE_CAST lost assignments (bin add/remove) ----
    ("""    type = (TwcCcQueue *)gst_bin_get_type();
    g_type_check_instance_cast((TwcOutMgr *)self->pipeline, type);
    gst_bin_remove_many(v6, bin, 0);""",
     """    type = (TwcCcQueue *)gst_bin_get_type();
    /* INFERRED (marked): G_TYPE_CHECK_INSTANCE_CAST(self->pipeline, GST_TYPE_BIN,
     * GstBin); Hex-Rays dropped the cast-result assignment -- v6 below is that
     * result (== self->pipeline). */
    v6 = g_type_check_instance_cast((TwcOutMgr *)self->pipeline, type);
    gst_bin_remove_many(v6, bin, 0);"""),
    ("""  type = (TwcCcQueue *)gst_bin_get_type();
  g_type_check_instance_cast((TwcOutMgr *)self->pipeline, type);
  gst_bin_add_many(v11, bin, 0);""",
     """  type = (TwcCcQueue *)gst_bin_get_type();
  /* INFERRED (marked): see the twin note in TwcPrcPlayer_Destroy; v11 below
   * is the dropped G_TYPE_CHECK_INSTANCE_CAST result. */
  v11 = g_type_check_instance_cast((TwcOutMgr *)self->pipeline, type);
  gst_bin_add_many(v11, bin, 0);"""),
]
