/* ===========================================================================
 * TwcTsPgmMgr.c - TwcTsPgmMgr: transport-stream program manager (TWC
 *              IntelliStar 2 HD I2 Pipeline, I2jGstLib).  Owns the per-program
 *              decode front end: one TwcTsEsSrc per TS input feeding per-
 *              program video/audio/DPI pads through two input-selectors
 *              ("pm_vid_selector" / "pm_aud_selector") into the shared
 *              TwcEsDecodeBin, and performs seamless-ish program switching
 *              keyed on video keyframes (twc_ts_pgm_mgr_dump is the debug
 *              console entry).
 *
 * How switching works (VidPadProbe + twc_ts_pgm_mgr_OneHz + _open)
 *   twc_ts_pgm_mgr_switch_pgm() arms a switch (state WaitKey immediately or
 *   WaitTime at a given PTS).  VidPadProbe (buffer probe on each program's
 *   selector pad) watches PTS/DTS and keyframes (H.264 NAL 7/8 = "SPS"/"PPS",
 *   buffer flag 0x20); on a keyframe >= swTime (WaitTime) or after the 5 s
 *   swTimer (WaitKey, ticked by OneHz) it flips the selectors' "active-pad"
 *   properties and logs "TwcTsPgmMgr: Switched to pgm=%d, key=%d, evt=%s
 *   after %d, pts=%d, dts=%d ms."  OneHz also computes each program's
 *   vidFrameRate and force-switches a WaitTime whose target has 0 fps
 *   ("Switched on low frame rate") or a timed-out WaitKey ("Switched after
 *   timeout").
 *
 * ELEMENT/PROPERTY inventory
 *   Not a GStreamer element itself (plain GObject, GType "TwcTsPgmMgr",
 *   parent G_TYPE_OBJECT(80), class 72 B / instance 160 B, vfunc open at
 *   class +68).  It instantiates: "input-selector" x2 (properties
 *   "sync-streams"/"sync-mode" set, "always-ok" set on the request sink_%u
 *   pads), "h264parse" or "mpegvideoparse" per program (named
 *   "pm_vid_parser<N>").
 *
 * Key data structures (DWARF, include_raw/hd/types_twc.h:2075)
 *   TwcTsPgmMgr (160 B): bin/name/sfx + pgmPrms[20 B each] + tsPrms +
 *     esDecodeBin + client_cb/client_ptr + tss[16 B per TS] + pgms[64 B per
 *     program] + selectors + switch state (swState/swTimer/swTime/curPgm/
 *     nxtPgm/swLastPts/swLastDts/swWkeyPts/swWkeyDts) + sw counters.
 *   TwcTsPgmMgrPgmPrms (20 B): { tsIx, pgmKey, pgmNo, vidPid, audPid }.
 *   TwcTsPgmMgrPgm (64 B): runtime per-program pads/pids/parser/frame stats.
 *   TwcTsPgmMgrTs (16 B): per-TS backlink (pgmMgr, tsEsSrc, numPgms).
 *   Enums: TwcTsPgmMgrSs { Idle=0, WaitTime=1, WaitKey=2 },
 *          TwcTsPgmMgrRc { OK=0, NotNeeded=1 }.
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcTsPgmMgr.c / TwcTsPgmMgr.h
 * Refined from: decomp_raw/hd/TwcTsPgmMgr.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <stdio.h>   /* g_print/g_printerr via glib */
#include <string.h>  /* strcmp/memset */
#include <glib.h>    /* GObject/glib */
#include <gst/gst.h> /* GStreamer-1.0 */
#include "TwcTsPgmMgr.h" /* reconstructed companion header (types) */
#include "TwcTsEsSrc.h"   /* twc_ts_es_src_get_pad */
#include "I2jBuildConfig.h" /* I2J_V615 */

static gpointer twc_ts_pgm_mgr_parent_class;
static GType twc_ts_pgm_mgr_type_id;   /* raw: g_define_type_id__volatile_46413 */
static guint32 dummy_stats;            /* raw: dummy0_46431 (stats are stubbed) */
/* swState names (DWARF :248, .rdata 0x4a443c -> 0x4a4425/2a/33) */
static const char *const SwStateStrings[] = { "Idle", "WaitTime", "WaitKey" };

void decode_bin_cb(unsigned char *client_ptr, int reason, int p1); /* body name decode_bin_cb_1 */
void twc_ts_pgm_mgr_init(TwcTsPgmMgr *self);
void twc_ts_pgm_mgr_class_intern_init(gpointer klass);
void twc_ts_pgm_mgr_finalize(GObject *object);
void twc_ts_pgm_mgr_dispose(GObject *object);
GstPadProbeReturn VidPadProbe(GstPad *pad, GstPadProbeInfo *info, gpointer user_data);
void TsEsSrcCallBack(unsigned char *client_ptr, TwcTsEsSrc *tses, int reason, TwcTsEsSrcCbp *prms); /* body TsEsSrcCallBack_0, DWARF _TsEsSrcCallBack */
static gboolean _open(TwcTsPgmMgr *self); /* body open_12 (local symbol) */
GType twc_ts_pgm_mgr_get_type(void);
TwcTsPgmMgr *twc_ts_pgm_mgr_new(void);
void twc_ts_pgm_mgr_destroy(TwcTsPgmMgr *self);
gboolean twc_ts_pgm_mgr_open(TwcTsPgmMgr *self);
guint32 *twc_ts_pgm_mgr_get_stats_ptr(TwcTsPgmMgr *self, TwcTsPgmMgrStatsIx ix);
TwcTsPgmMgrPgm *twc_ts_pgm_mgr_get_prog_by_index(TwcTsPgmMgr *self, int ix);
TwcTsPgmMgrPgm *twc_ts_pgm_mgr_get_prog_by_key(TwcTsPgmMgr *self, int pgmKey);
TwcTsPgmMgrPgm *twc_ts_pgm_mgr_get_prog_cur(TwcTsPgmMgr *self);
TwcTsPgmMgrRc twc_ts_pgm_mgr_switch_pgm(TwcTsPgmMgr *self, TwcTsPgmMgrPgm *pgm, gint64 switchTime);
void twc_ts_pgm_mgr_dump(TwcTsPgmMgr *self, int level);
void twc_ts_pgm_mgr_OneHz(TwcTsPgmMgr *self);



/* ===========================================================================
 * FUNCTION : decode_bin_cb
 * ADDRESS  : 0x0045e72c .. 0x0045e72d   (IDA ea 0x45e72c)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:74   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17ac33
 * STATUS   : ok (hexrays)
 * SUMMARY  : Default no-op client callback (installed by twc_ts_pgm_mgr_init).
 * ========================================================================= */
void __cdecl decode_bin_cb(unsigned __int8 *client_ptr, int reason, int p1)
{
  ;
}

#if I2J_V615
/* ===========================================================================
 * FUNCTION : _FindPgmFromTs                  (static, always inlined)
 * ADDRESS  : none -- inlined twice into _TsEsSrcCallBack (6.15.1 0x4608b3..
 *            0x460a14 pad-added, 0x460946..0x4609f0 pad-removed)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:81 (DWARF decl_line 81 in both
 *            builds; abstract-origin DIE only, params self/ts/pgmNo)
 * SUMMARY  : Find the program with this program number carried by this TS.
 *            6.14.1 had the same function (lines 86/90/91 inlined, no
 *            prints; reconstructed there as the open-coded loops in
 *            TsEsSrcCallBack).  6.15.1 adds three g_print traces (lines 90,
 *            96, 102) and the file grows by 3 lines here.
 * 6.15.1   : line 86 loop, 88 pgm = &self->pgms[i], 90 trace, 91/92
 *            pgmNo/ts compare, 96 "found", 102 "not found" (the binary passes
 *            pgmNo as a surplus argument, 0x4608bc).  INFERRED: the
 *            statement layout between those lines and the local names.
 * ========================================================================= */
static TwcTsPgmMgrPgm *_FindPgmFromTs(TwcTsPgmMgr *self, TwcTsPgmMgrTs *ts,
                                      int pgmNo)
{
  int i;
  TwcTsPgmMgrPgm *pgm;

  for ( i = 0; i < self->numPgms; i++ )
  {
    pgm = &self->pgms[i];
    g_print("_FindPgmFromTs: i=%d ts=0x%x pgmNo=%d\n", i,
            (unsigned int)(gsize)pgm->ts, pgm->pgmPrms->pgmNo);
    if ( pgmNo == pgm->pgmPrms->pgmNo
      && ts == pgm->ts )
    {
      g_print("_FindPgmFromTs: found pgm=0x%x\n", (unsigned int)(gsize)pgm);
      return pgm;
    }
  }
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-extra-args"
  g_print("_FindPgmFromTs: pgmNo not found\n", pgmNo);   /* surplus arg as in the binary */
#pragma GCC diagnostic pop
  return NULL;
}
#endif /* I2J_V615 */

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_init
 * ADDRESS  : 0x0045e730 .. 0x0045e75a   (IDA ea 0x45e730)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:901   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17ac82
 * STATUS   : ok (hexrays)
 * SUMMARY  : Instance init: name "Unnamed", empty sfx, no-op client_cb, create the GMutex.
 * ========================================================================= */
void __cdecl twc_ts_pgm_mgr_init(TwcTsPgmMgr *self)
{
  self->name = "Unnamed";
  self->sfx = "";   /* .rdata 0x4a40a4 */
  self->client_cb = decode_bin_cb;
  self->lock = (GMutex *)g_mutex_new();
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_class_intern_init
 * ADDRESS  : 0x0045e75c .. 0x0045e79b   (IDA ea 0x45e75c)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:22   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17ad1a
 * STATUS   : ok (hexrays)
 * SUMMARY  : Class init: install the open vfunc (+68) and chain GObject dispose/finalize to the parent class.
 * ========================================================================= */
void __cdecl twc_ts_pgm_mgr_class_intern_init(gpointer klass)
{
  int v1; // eax

  twc_ts_pgm_mgr_parent_class = (gpointer)g_type_class_peek_parent(klass);
  v1 = g_type_check_class_cast(klass, 80);
  *((guint32 *)klass + 17) = _open;
  *(guint32 *)(v1 + 20) = twc_ts_pgm_mgr_dispose;
  *(guint32 *)(v1 + 24) = twc_ts_pgm_mgr_finalize;
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_finalize
 * ADDRESS  : 0x0045e79c .. 0x0045e7c6   (IDA ea 0x45e79c)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:876   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17adb8
 * STATUS   : ok (hexrays)
 * SUMMARY  : GObject finalize: chain up to the parent implementation (+24).
 * ========================================================================= */
void __cdecl twc_ts_pgm_mgr_finalize(GObject *object)
{
  int v1; // eax

  v1 = g_type_check_class_cast(twc_ts_pgm_mgr_parent_class, 80);
  (*(void (__cdecl **)(GObject *))(v1 + 24))(object);
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_dispose
 * ADDRESS  : 0x0045e7c8 .. 0x0045e7f2   (IDA ea 0x45e7c8)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:865   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17ae16
 * STATUS   : ok (hexrays)
 * SUMMARY  : GObject dispose: chain up to the parent implementation (+20).
 * ========================================================================= */
void __cdecl twc_ts_pgm_mgr_dispose(GObject *object)
{
  int v1; // eax

  v1 = g_type_check_class_cast(twc_ts_pgm_mgr_parent_class, 80);
  (*(void (__cdecl **)(GObject *))(v1 + 20))(object);
}

/* ===========================================================================
 * FUNCTION : VidPadProbe
 * ADDRESS  : 0x0045e7f4 .. 0x0045ebe4   (IDA ea 0x45e7f4)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:513   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17aea3
 * STATUS   : ok (hexrays)
 * SUMMARY  : Buffer probe driving program switches: track last PTS/DTS (+112..+124), keyframe events (H.264 NAL 7/8 => "SPS"/"PPS", flag 0x20), frame counting, and the WaitTime/WaitKey state transitions (selectors' "active-pad" flip + "TwcTsPgmMgr: Switched to ..." log).
 * ========================================================================= */
GstPadProbeReturn __cdecl VidPadProbe(GstPad *pad, GstPadProbeInfo *info, gpointer user_data)
{
  /* Rewritten from the disassembly (0x45e7f4..0x45ebe4); the Hex-Rays text
   * used raw offsets.  user_data is the TwcTsPgmMgrPgm, (%edi); self = pgm->pgmMgr. */
  TwcTsPgmMgrPgm *pgm = (TwcTsPgmMgrPgm *)user_data;
  TwcTsPgmMgr *self = pgm->pgmMgr;
  GstBuffer *buf;
  gint64 pts, dts;
  GstPadProbeReturn ret;
  const char *evt;
  GstMapInfo map;
  int frames, ptsMs, dtsMs;
  guint8 nal;

  if ( (info->type & GST_PAD_PROBE_TYPE_BUFFER) == 0 )
    return GST_PAD_PROBE_OK;
  buf = GST_PAD_PROBE_INFO_BUFFER(info);
  if ( buf == NULL )
    return GST_PAD_PROBE_OK;
  pts = (gint64)GST_BUFFER_PTS(buf);          /* +0x28, signed compares */
  dts = (gint64)GST_BUFFER_DTS(buf);          /* +0x30 */
  if ( pts > 0 )
    self->swLastPts = pts;
  if ( dts > 0 )
    self->swLastDts = dts;
  ++pgm->vidFrames;
  g_mutex_lock(self->lock);
  if ( pgm != self->nxtPgm )
  {
    ret = GST_PAD_PROBE_OK;
    goto done;
  }
  if ( self->swState == TwcTsPgmMgrSs_WaitTime )      /* 0x45eaf4 */
  {
    if ( !((dts > 0 && dts >= self->swTime) || (pts > 0 && pts >= self->swTime)) )
    {
      ret = GST_PAD_PROBE_DROP;
      goto done;
    }
    self->swState = TwcTsPgmMgrSs_WaitKey;             /* 0x45eb24 */
    self->swWkeyPts = 0;
    self->swWkeyDts = 0;
  }
  else if ( self->swState != TwcTsPgmMgrSs_WaitKey )
  {
    ret = GST_PAD_PROBE_OK;
    goto done;
  }

  /* WaitKey (0x45e8b5) */
  if ( GST_BUFFER_FLAG_IS_SET(buf, GST_BUFFER_FLAG_DELTA_UNIT) )   /* testb $0x20,0xd(buf) */
    goto not_key;
  if ( !pgm->isH264 )
  {
    evt = "NA";
  }
  else
  {
    gst_buffer_map(buf, &map, GST_MAP_READ);
    nal = map.data[4] & 0x1F;                           /* first NAL after the 00 00 00 01 start code */
    if ( nal == 7 )
      evt = "SPS";
    else if ( nal == 8 )
      evt = "PPS";
    else
    {
      gst_buffer_unmap(buf, &map);
      goto not_key;
    }
    gst_buffer_unmap(buf, &map);
  }

  /* switch now (0x45e8d2) */
  self->swState = TwcTsPgmMgrSs_Idle;
  self->curPgm = pgm;
  self->nxtPgm = NULL;
  ++self->swOk;
  g_mutex_unlock(self->lock);
  g_object_set(self->vidInSel, "active-pad", pgm->vidIsPad, NULL);
  if ( self->audInSel != NULL )
    g_object_set(self->audInSel, "active-pad", pgm->audIsPad, NULL);
  g_mutex_lock(self->lock);
  frames = self->swFrames;
  if ( frames != 0 )
  {
    if ( self->swLastPts > 0 && self->swWkeyPts > 0 )
      ptsMs = (self->swLastPts - self->swWkeyPts) / 1000000;
    else
      ptsMs = -1;
    if ( self->swLastDts > 0 && self->swWkeyDts > 0 )
      dtsMs = (self->swLastDts - self->swWkeyDts) / 1000000;
    else
      dtsMs = -1;
  }
  else
  {
    ptsMs = 0;
    dtsMs = 0;
  }
  g_printerr(
    "TwcTsPgmMgr: Switched to pgm=%d, key=%d, evt=%s after %d, pts=%d, dts=%d ms.\n",
    (int)(pgm - self->pgms),
    pgm->pgmPrms->pgmKey,
    evt,
    frames,
    ptsMs,
    dtsMs);
  ret = GST_PAD_PROBE_OK;
  goto done;

not_key:                                                /* 0x45ea9c */
  ++self->swFrames;
  if ( self->swWkeyPts == 0 && self->swLastPts != 0 )
    self->swWkeyPts = self->swLastPts;
  if ( self->swWkeyDts == 0 && self->swLastDts != 0 )
    self->swWkeyDts = self->swLastDts;
  ret = GST_PAD_PROBE_DROP;

done:
  g_mutex_unlock(self->lock);
  return ret;
}

/* ===========================================================================
 * FUNCTION : _TsEsSrcCallBack
 * ADDRESS  : 0x0045ebe4 .. 0x0045efa7   (IDA ea 0x45ebe4)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:333   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17b122
 * STATUS   : ok (hexrays)
 * SUMMARY  : TwcTsEsSrc pad-added/removed callback: match the program (pgm number + client_ptr), link audio pads to the audio selector, video pads through a fresh "pm_vid_parser<N>" (h264parse for video/x-h264, else mpegvideoparse) into the video selector, record DPI pid; report reasons 0=vid 1=aud 2=dpi 3=removed to client_cb for the primary program.
 * ========================================================================= */
/* NOTE (Hex-Rays): gst_pad_link() shows one argument - the pad pair (es
 * src pad -> selector/parser pad) was partially recovered; likewise
 * gst_object_unref()'s odd second operand is decompiler noise. */
void __cdecl TsEsSrcCallBack(unsigned __int8 *client_ptr, TwcTsEsSrc *tses, int reason, TwcTsEsSrcCbp *prms)
{
  /* Rewritten from the disassembly (0x45ebe4..0x45efa8).  client_ptr is the
   * TwcTsPgmMgrTs registered for this TwcTsEsSrc; a program matches when
   * pgm->ts == client_ptr and pgm->pgmPrms->pgmNo == prms->pgm. */
  TwcTsPgmMgrTs *ts = (TwcTsPgmMgrTs *)client_ptr;
  TwcTsPgmMgr *self = ts->pgmMgr;
  TwcTsPgmMgrPgm *pgm;
  GstCaps *caps;
  const char *name;
  const char *parser;
  gchar *pname;
  GstPad *src, *sink;
  GstPadLinkReturn lr;
  gboolean isPrimary;
  int i, pid, cbReason;

  if ( reason == TwcTsEsSrcCbe_PadAdded )
  {
    pid = prms->PadAdded.pid;
#if I2J_V615
    /* 6.15.1 0x4608b3 (TwcTsPgmMgr.c:358 -> inlined :86..:102): the search
     * is the traced _FindPgmFromTs; same result. */
    pgm = _FindPgmFromTs(self, ts, prms->PadAdded.pgm);
    if ( pgm == NULL )
    {
      g_printerr("TwcTsPgmMgr: Pad added, program not found\n");
      return;
    }
#else
    for ( i = 0, pgm = self->pgms; ; ++i, ++pgm )
    {
      if ( i >= self->numPgms )
      {
        g_printerr("TwcTsPgmMgr: Pad added, program not found\n");
        return;
      }
      if ( prms->PadAdded.pgm == pgm->pgmPrms->pgmNo && (TwcTsPgmMgrTs *)client_ptr == pgm->ts )
        break;
    }
#endif
    isPrimary = pgm == self->pgms;
    switch ( prms->PadAdded.padType )
    {
      case TwcDecodeBinPt_Video:
        if ( pgm->vidInPad != NULL )
          return;
        if ( pgm->pgmPrms->vidPid != 0 && pid != pgm->pgmPrms->vidPid )
          return;
        caps = gst_pad_get_current_caps(prms->PadAdded.pad);
        if ( caps == NULL )
        {
          g_printerr("TwcTsPgmMgr: video pad added but no caps\n");
          return;
        }
        name = gst_structure_get_name(gst_caps_get_structure(caps, 0));
        gst_caps_unref(caps);
        pgm->isH264 = strcmp(name, "video/x-h264") == 0;
        parser = pgm->isH264 ? "h264parse" : "mpegvideoparse";
        pname = g_strdup_printf("%s_%d", "pm_vid_parser", self->numParsers++);
        pgm->vidParser = gst_element_factory_make(parser, pname);
        g_free(pname);
        gst_bin_add(GST_BIN(self->bin), pgm->vidParser);
        gst_element_set_state(pgm->vidParser, GST_STATE_PLAYING);
        src = twc_ts_es_src_get_pad(tses, prms->PadAdded.pad, pid);
        sink = gst_element_get_static_pad(pgm->vidParser, "sink");
        lr = gst_pad_link(src, sink);
        gst_object_unref(sink);
        if ( lr != GST_PAD_LINK_OK )
        {
          g_printerr("TwcTsPgmMgr: %s Error: %s\n", self->name, "Can't link to parser");
          return;
        }
        src = gst_element_get_static_pad(pgm->vidParser, "src");
        lr = gst_pad_link(src, pgm->vidIsPad);
        gst_object_unref(src);
        if ( lr != GST_PAD_LINK_OK )
        {
          g_printerr("TwcTsPgmMgr: Video link failed\n");
          return;
        }
        pgm->vidInPad = src;
        pgm->vidLinkedPid = pid;
        cbReason = 0;
        break;

      case TwcDecodeBinPt_Audio:
        if ( !self->bcstAudio )
          return;
        if ( pgm->pgmPrms->audPid != 0 && pid != pgm->pgmPrms->audPid )
          return;
        src = twc_ts_es_src_get_pad(tses, prms->PadAdded.pad, pid);
#if I2J_V615
        /* 6.15.1 0x460c3c..0x460d05, TwcTsPgmMgr.c:446..477 (6.14.1 :436
         * single printerr): trace the audio link, warn when either pad is
         * already linked (gst_pad_is_linked, a new import), and report the
         * link result and both pads on failure.  The link is still attempted
         * when a pad is already linked. */
        sink = pgm->audIsPad;
        g_print("TwcTsPgmMgr: bcstAudio=%d audPid=%d pid=%d srcPad=0x%x sinkPad=0x%x\n",
                self->bcstAudio, pgm->pgmPrms->audPid, pid,
                (unsigned int)(gsize)src, (unsigned int)(gsize)sink);
        if ( gst_pad_is_linked(src) )
          g_print("TWCTsPgmMgr: srcPad already linked\n");
        if ( gst_pad_is_linked(sink) )
          g_print("TWCTsPgmMgr: sinkPad already linked\n");
        lr = gst_pad_link(src, sink);
        if ( lr != GST_PAD_LINK_OK )
        {
          g_printerr("TwcTsPgmMgr: Audio link failed plr=%d pid=%d srcPad=0x%x sinkPad=0x%x\n",
                     (int)lr, pid, (unsigned int)(gsize)src,
                     (unsigned int)(gsize)sink);
          return;
        }
#else
        if ( gst_pad_link(src, pgm->audIsPad) != GST_PAD_LINK_OK )
        {
          g_printerr("TwcTsPgmMgr: Audio link failed\n");
          return;
        }
#endif
        pgm->audInPad = src;
        pgm->audLinkedPid = pid;
        cbReason = 1;
        break;

      case TwcDecodeBinPt_Dpi:
        pgm->dpiLinkedPid = pid;
        cbReason = 2;
        break;

      default:
        return;
    }
    if ( isPrimary )
      self->client_cb(self->client_ptr, cbReason, pid);
  }
  else if ( reason == TwcTsEsSrcCbe_PadRemoved )
  {
    pid = prms->PadRemoved.pid;
#if I2J_V615
    /* 6.15.1 0x460946 (TwcTsPgmMgr.c:504 -> inlined :86..:102) */
    pgm = _FindPgmFromTs(self, ts, prms->PadRemoved.pgm);
    if ( pgm == NULL )
    {
      g_printerr("TwcTsPgmMgr: Pad removed prog not found\n");
      return;
    }
#else
    for ( i = 0, pgm = self->pgms; ; ++i, ++pgm )
    {
      if ( i >= self->numPgms )
      {
        g_printerr("TwcTsPgmMgr: Pad removed prog not found\n");
        return;
      }
      if ( prms->PadRemoved.pgm == pgm->pgmPrms->pgmNo && (TwcTsPgmMgrTs *)client_ptr == pgm->ts )
        break;
    }
#endif
    if ( (pgm->vidLinkedPid == pid || pgm->audLinkedPid == pid || pgm->dpiLinkedPid == pid)
      && pgm == self->pgms )
      self->client_cb(self->client_ptr, 3, 0);
  }
}

/* ===========================================================================
 * FUNCTION : _open
 * ADDRESS  : 0x0045efa8 .. 0x0045f31d   (IDA ea 0x45efa8)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:712   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17b598
 * STATUS   : ok (hexrays)
 * SUMMARY  : TwcTsPgmMgrClass.open: allocate the tss/pgms tables, create the two input-selectors and link them to the esDecodeBin, request a sink_%u pad per program (always-ok + VidPadProbe), wire TsEsSrcCallBack per TS, and reset the switch state machine (swState = WaitKey, swTimer = 5).
 * ========================================================================= */
static gboolean __cdecl _open(TwcTsPgmMgr *self)
{
  GstElement *bin; // edi
  GstElement *v2; // esi
  GstPad *static_pad; // esi
  int v6; // ebp
  int numPgms; // eax
  TwcTsEsSrc *tsEsSrc; // edx
  TwcTsPgmMgrPgmPrms *v9; // ebp
  TwcTsPgmMgrPgm *v10; // edi
  TwcTsPgmMgrTs *v11; // esi
  GstPad *request_pad; // eax
  GstPad *v13; // eax
  TwcTsPgmMgrPgm *pgms; // eax
  GstElement *v16; // esi
  GstPad *v19; // esi
  int v20; // edi
  GstPad *v24; // [esp+20h] [ebp-2Ch]
  int i; // [esp+24h] [ebp-28h]
  int v26; // [esp+28h] [ebp-24h]
  int v27; // [esp+2Ch] [ebp-20h]

  bin = self->bin;
  self->tss = (TwcTsPgmMgrTs *)g_malloc0_n(self->numTsEs, 16);
  self->pgms = (TwcTsPgmMgrPgm *)g_malloc0_n(self->numPgms, 64);
  v2 = (GstElement *)gst_element_factory_make("input-selector", "pm_vid_selector");
  self->vidInSel = v2;
  g_object_set(v2, "sync-streams", 0, "sync-mode", 1, NULL);   /* 0x45effb */
  gst_bin_add(GST_BIN(bin), v2);
  static_pad = gst_element_get_static_pad(v2, "src");
  v6 = gst_pad_link(static_pad, self->esDecodeBin->vid_in_pad);
  gst_object_unref(static_pad);
  if ( v6 != 0 )
    goto LABEL_12;
  if ( self->bcstAudio == 0 )
    goto LABEL_3;
  v16 = (GstElement *)gst_element_factory_make("input-selector", "pm_aud_selector");
  self->audInSel = v16;
  g_object_set(v16, "sync-streams", 0, "sync-mode", 1, NULL);  /* 0x45f271 */
  gst_bin_add(GST_BIN(bin), v16);
  v19 = gst_element_get_static_pad(v16, "src");
  v20 = gst_pad_link(v19, self->esDecodeBin->aud_in_pad);
  gst_object_unref(v19);
  if ( v20 != 0 )
  {
LABEL_12:
    g_printerr("TwcTsPgmMgr: %s Error: %s\n", self->name, "Can't link sel to dec");
    return 0;
  }
  else
  {
LABEL_3:
    if ( self->numPgms > 0 )
    {
      v27 = 0;
      v26 = 0;
      i = 0;
      do
      {
        v9 = &self->pgmPrms[v26];
        v10 = &self->pgms[v27];
        v11 = &self->tss[v9->tsIx];
        v10->pgmMgr = self;
        v10->pgmPrms = v9;
        v10->ts = v11;
        request_pad = gst_element_get_request_pad(self->vidInSel, "sink_%u");
        v10->vidIsPad = request_pad;
        v24 = request_pad;
        g_object_set(request_pad, "always-ok", 1, NULL);
        v10->vidProbe = gst_pad_add_probe(v24, GST_PAD_PROBE_TYPE_BUFFER, VidPadProbe, v10, NULL);
        if ( self->bcstAudio != 0 )
        {
          v13 = gst_element_get_request_pad(self->audInSel, "sink_%u");
          v10->audIsPad = v13;
          g_object_set(v13, "always-ok", 1, NULL);
        }
        numPgms = v11->numPgms;
        if ( numPgms == 0 )
        {
          v11->pgmMgr = self;
          tsEsSrc = self->tsPrms[v9->tsIx].tsEsSrc;
          v11->tsEsSrc = tsEsSrc;
          tsEsSrc->client_cb = TsEsSrcCallBack;
          tsEsSrc->client_ptr = (unsigned __int8 *)v11;
        }
        v11->numPgms = numPgms + 1;
        ++i;
        ++v26;
        ++v27;
      }
      while ( self->numPgms > i );
    }
    g_mutex_lock(self->lock);
    self->swOk = -1;
    pgms = self->pgms;
    self->swTimer = 5;
    self->swFrames = 0;
    self->swWkeyPts = 0;
    self->swWkeyDts = 0;
    self->swLastPts = 0;
    self->swLastDts = 0;
    self->nxtPgm = pgms;
    self->swState = TwcTsPgmMgrSs_WaitKey;
    self->swTime = 0;
    g_mutex_unlock(self->lock);
    return 1;
  }
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_get_type
 * ADDRESS  : 0x0045f320 .. 0x0045f3a2   (IDA ea 0x45f320)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:22   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17ba0a
 * STATUS   : ok (hexrays)
 * SUMMARY  : G_DEFINE_TYPE getter: register "TwcTsPgmMgr" (parent G_TYPE_OBJECT, class 72 B / instance 160 B) once.
 * ========================================================================= */
gsize twc_ts_pgm_mgr_get_type()
{
  int v1; // eax
  int v2; // eax

  if ( g_atomic_pointer_get(&twc_ts_pgm_mgr_type_id) == 0
    && g_once_init_enter(&twc_ts_pgm_mgr_type_id) != 0 )
  {
    v1 = g_intern_static_string("TwcTsPgmMgr");
    v2 = g_type_register_static_simple(80, v1, 72, twc_ts_pgm_mgr_class_intern_init, 160, twc_ts_pgm_mgr_init, 0);
    g_once_init_leave(&twc_ts_pgm_mgr_type_id, v2);
  }
  return twc_ts_pgm_mgr_type_id;
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_new
 * ADDRESS  : 0x0045f3a4 .. 0x0045f436   (IDA ea 0x45f3a4)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:29   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17bae8
 * STATUS   : ok (hexrays)
 * SUMMARY  : g_object_new() a TwcTsPgmMgr (DWARF return type TwcTsPgmMgr *; raw shows TwcBarAvBin * from IDA typing).
 * ========================================================================= */
TwcTsPgmMgr *twc_ts_pgm_mgr_new(void)
{
  int v1; // eax
  int v2; // eax

  if ( g_atomic_pointer_get(&twc_ts_pgm_mgr_type_id) == 0
    && g_once_init_enter(&twc_ts_pgm_mgr_type_id) != 0 )
  {
    v1 = g_intern_static_string("TwcTsPgmMgr");
    v2 = g_type_register_static_simple(80, v1, 72, twc_ts_pgm_mgr_class_intern_init, 160, twc_ts_pgm_mgr_init, 0);
    g_once_init_leave(&twc_ts_pgm_mgr_type_id, v2);
  }
  return g_object_new(twc_ts_pgm_mgr_type_id, 0);
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_destroy
 * ADDRESS  : 0x0045f438 .. 0x0045f43d   (IDA ea 0x45f438)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:39   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17bc15
 * STATUS   : ok (hexrays)
 * SUMMARY  : g_object_unref the manager (thin thunk).
 * ========================================================================= */
// attributes: thunk
void __cdecl twc_ts_pgm_mgr_destroy(TwcTsPgmMgr *self)
{
  g_object_unref((TwcBarAvBin *)self);
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_open
 * ADDRESS  : 0x0045f440 .. 0x0045f44b   (IDA ea 0x45f440)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:47   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17bc63
 * STATUS   : ok (hexrays)
 * SUMMARY  : Invoke the class open vfunc through the vtable (class+68).
 * ========================================================================= */
gboolean __cdecl twc_ts_pgm_mgr_open(TwcTsPgmMgr *self)
{
  /* 0x45f440: tail-jump through class+68 with self still on the stack */
  return ((TwcTsPgmMgrClass *)G_OBJECT_GET_CLASS(self))->open(self);
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_get_stats_ptr
 * ADDRESS  : 0x0045f44c .. 0x0045f452   (IDA ea 0x45f44c)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:55   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17bcae
 * STATUS   : ok (hexrays)
 * SUMMARY  : Stats accessor stub: always &dummy_stats (perf counters are disabled in this build).
 * ========================================================================= */
guint32 *__cdecl twc_ts_pgm_mgr_get_stats_ptr(TwcTsPgmMgr *self, TwcTsPgmMgrStatsIx ix)
{
  return &dummy_stats;
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_get_prog_by_index
 * ADDRESS  : 0x0045f454 .. 0x0045f46b   (IDA ea 0x45f454)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:150   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17bd14
 * STATUS   : ok (hexrays)
 * SUMMARY  : Return &pgms[ix] or NULL when out of range.
 * ========================================================================= */
TwcTsPgmMgrPgm *__cdecl twc_ts_pgm_mgr_get_prog_by_index(TwcTsPgmMgr *self, int ix)
{
  if ( self->numPgms <= ix )
    return NULL;
  else
    return &self->pgms[ix];
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_get_prog_by_key
 * ADDRESS  : 0x0045f46c .. 0x0045f4a1   (IDA ea 0x45f46c)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:160   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17bd6b
 * STATUS   : ok (hexrays)
 * SUMMARY  : Linear lookup of the program whose pgmPrms->pgmKey matches.
 * ========================================================================= */
TwcTsPgmMgrPgm *__cdecl twc_ts_pgm_mgr_get_prog_by_key(TwcTsPgmMgr *self, int pgmKey)
{
  TwcTsPgmMgrPgm *result; // eax
  int numPgms; // ebx
  int v4; // edx

  result = self->pgms;
  numPgms = self->numPgms;
  if ( numPgms > 0 )
  {
    if ( result->pgmPrms->pgmKey == pgmKey )
      return result;
    v4 = 0;
    while ( 1 )
    {
      ++v4;
      ++result;
      if ( v4 == numPgms )
        break;
      if ( result->pgmPrms->pgmKey == pgmKey )
        return result;
    }
  }
  return NULL;
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_get_prog_cur
 * ADDRESS  : 0x0045f4a4 .. 0x0045f4ac   (IDA ea 0x45f4a4)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:176   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17bde1
 * STATUS   : ok (hexrays)
 * SUMMARY  : Return curPgm (the program currently on air).
 * ========================================================================= */
TwcTsPgmMgrPgm *__cdecl twc_ts_pgm_mgr_get_prog_cur(TwcTsPgmMgr *self)
{
  return self->curPgm;
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_switch_pgm
 * ADDRESS  : 0x0045f4ac .. 0x0045f61c   (IDA ea 0x45f4ac)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:212   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17be25
 * STATUS   : ok (hexrays)
 * SUMMARY  : Request a switch under the lock: same-program cancels a pending switch (swCanceled) or is ignored (swIgnored); otherwise arm WaitTime (switchTime > 0) or WaitKey with fresh key-PTS/DTS trackers.
 * ========================================================================= */
TwcTsPgmMgrRc __cdecl twc_ts_pgm_mgr_switch_pgm(TwcTsPgmMgr *self, TwcTsPgmMgrPgm *pgm, gint64 switchTime)
{
  TwcTsPgmMgrPgm *curPgm; // esi
  TwcTsPgmMgrRc v5; // esi
  GstElement *audInSel; // edx

  g_mutex_lock(self->lock);
  ++self->swRqs;
  curPgm = self->curPgm;
  if ( curPgm == pgm )
  {
    if ( self->nxtPgm != NULL )
    {
      self->swState = TwcTsPgmMgrSs_Idle;
      self->nxtPgm = NULL;
      ++self->swOk;
      g_mutex_unlock(self->lock);
      g_object_set(self->vidInSel, "active-pad", curPgm->vidIsPad, 0);
      audInSel = self->audInSel;
      if ( audInSel != NULL )
        g_object_set(audInSel, "active-pad", curPgm->audIsPad, 0);
      g_mutex_lock(self->lock);
      ++self->swCanceled;
      v5 = TwcTsPgmMgrRc_OK;
    }
    else
    {
      ++self->swIgnored;
      v5 = TwcTsPgmMgrRc_NotNeeded;
    }
  }
  else
  {
    self->swTimer = 5;
    self->swFrames = 0;
    self->swWkeyPts = 0;
    self->swWkeyDts = 0;
    self->swLastPts = 0;
    self->swLastDts = 0;
    self->nxtPgm = pgm;
    if ( switchTime > 0 )
    {
      self->swState = TwcTsPgmMgrSs_WaitTime;
      self->swTime = switchTime;
    }
    else
    {
      self->swState = TwcTsPgmMgrSs_WaitKey;
      self->swTime = 0;
    }
    v5 = TwcTsPgmMgrRc_OK;
  }
  g_mutex_unlock(self->lock);
  return v5;
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_dump
 * ADDRESS  : 0x0045f61c .. 0x0045f793   (IDA ea 0x45f61c)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:255   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17bf47
 * STATUS   : ok (hexrays)
 * SUMMARY  : Debug console dump: "PgmMgr:" state (SwStateStrings) + cur/nxt program + sw counters; level > 1 adds per-TS numPgms and per-program key/no/pids/frame rate.
 * ========================================================================= */
void __cdecl twc_ts_pgm_mgr_dump(TwcTsPgmMgr *self, int level)
{
  TwcTsPgmMgrPgm *curPgm; // eax
  signed int v3; // esi
  TwcTsPgmMgrPgm *nxtPgm; // eax
  signed int v5; // edi
  int pgmKey; // ebp
  int v7; // edi
  int v8; // esi
  int v9; // esi
  int v10; // edi
  TwcTsPgmMgrPgm *v11; // edx
  int curPgmKey; // [esp+3Ch] [ebp-20h]

  g_mutex_lock(self->lock);
  curPgm = self->curPgm;
  if ( curPgm != NULL )
  {
    v3 = curPgm - self->pgms;
    curPgmKey = curPgm->pgmPrms->pgmKey;
    nxtPgm = self->nxtPgm;
    if ( nxtPgm != NULL )
    {
LABEL_3:
      v5 = nxtPgm - self->pgms;
      pgmKey = nxtPgm->pgmPrms->pgmKey;
      goto LABEL_4;
    }
  }
  else
  {
    curPgmKey = -1;
    v3 = -1;
    nxtPgm = self->nxtPgm;
    if ( nxtPgm != NULL )
      goto LABEL_3;
  }
  pgmKey = -1;
  v5 = -1;
LABEL_4:
  g_mutex_unlock(self->lock);
  g_print(
    (TwcTsMpeUdp *)"PgmMgr:\n"
                   "State:         %s\n"
                   "curPgm:        %2d, key: %2d\n"
                   "nxtPgm:        %2d, key: %2d\n"
                   "swRqs:         %d\n"
                   "swOk:          %d\n"
                   "swIgnored:     %d\n"
                   "swCanceled:    %d\n",
    SwStateStrings[self->swState],
    v3,
    curPgmKey,
    v5,
    pgmKey,
    self->swRqs,
    self->swOk,
    self->swIgnored,
    self->swCanceled);
  if ( level > 1 )
  {
    if ( self->numTsEs > 0 )
    {
      v7 = 0;
      v8 = 0;
      do
#if I2J_V615
      {
        /* 6.15.1 0x461108, TwcTsPgmMgr.c:301..303 (6.14.1 :300): also print
         * the TwcTsPgmMgrTs address (matches the ts=0x%x of _FindPgmFromTs). */
        g_print("TS:        %d\nts ptr     0x%x\nnumPgms:   %d\n", v8++,
                (unsigned int)(gsize)&self->tss[v7], self->tss[v7].numPgms);
        ++v7;
      }
#else
        g_print((TwcTsMpeUdp *)"TS:        %d\nnumPgms:   %d\n", v8++, self->tss[v7++].numPgms);
#endif
      while ( self->numTsEs > v8 );
    }
    if ( self->numPgms > 0 )
    {
      v9 = 0;
      v10 = 0;
      do
      {
        v11 = &self->pgms[v9];
        g_print(
          (TwcTsMpeUdp *)"Pgm ix:    %d\n"
                         "pgmKey:    %d\n"
                         "pgmNo:     %d\n"
                         "vidPid:    %d (%d)\n"
                         "audPid:    %d (%d)\n"
                         "vidRate:   %d\n",
          v10++,
          v11->pgmPrms->pgmKey,
          v11->pgmPrms->pgmNo,
          v11->pgmPrms->vidPid,
          v11->vidLinkedPid,
          v11->pgmPrms->audPid,
          v11->audLinkedPid,
          v11->vidFrameRate);
        ++v9;
      }
      while ( self->numPgms > v10 );
    }
  }
}

/* ===========================================================================
 * FUNCTION : twc_ts_pgm_mgr_OneHz
 * ADDRESS  : 0x0045f794 .. 0x0045f915   (IDA ea 0x45f794)
 * SOURCE   : ../I2jGstLib/TwcTsPgmMgr.c:662   (CU ../I2jGstLib/TwcTsPgmMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17c0b9
 * STATUS   : ok (hexrays)
 * SUMMARY  : Per-second tick: recompute each program's vidFrameRate; force a WaitTime switch whose target has 0 fps ("Switched on low frame rate") or expire the WaitKey 5-second timer ("Switched after timeout").
 * ========================================================================= */
void __cdecl twc_ts_pgm_mgr_OneHz(TwcTsPgmMgr *self)
{
  TwcTsPgmMgrPgm *pgms; // eax
  int numPgms; // esi
  int v3; // edx
  int vidFrames; // ecx
  TwcTsPgmMgrPgm *nxtPgm; // ebx
  TwcTsPgmMgrSs swState; // eax
  GstElement *v8; // eax
  GstElement *audInSel; // eax

  g_mutex_lock(self->lock);
  pgms = self->pgms;
  numPgms = self->numPgms;
  v3 = 0;
  if ( numPgms > 0 )
  {
    do
    {
      vidFrames = pgms->vidFrames;
      pgms->vidFrameRate = vidFrames - pgms->vidFramesLast;
      pgms->vidFramesLast = vidFrames;
      ++v3;
      ++pgms;
    }
    while ( v3 != numPgms );
  }
  nxtPgm = self->nxtPgm;
  if ( nxtPgm != NULL )
  {
    swState = self->swState;
    if ( swState == TwcTsPgmMgrSs_WaitTime )
    {
      if ( nxtPgm->vidFrameRate == 0 )
      {
        self->swState = TwcTsPgmMgrSs_Idle;
        self->curPgm = nxtPgm;
        self->nxtPgm = NULL;
        ++self->swOk;
        g_mutex_unlock(self->lock);
        g_object_set(self->vidInSel, "active-pad", nxtPgm->vidIsPad, 0);
        audInSel = self->audInSel;
        if ( audInSel != NULL )
          g_object_set(audInSel, "active-pad", nxtPgm->audIsPad, 0);
        g_mutex_lock(self->lock);
        g_printerr("TwcTsPgmMgr: Switched on low frame rate\n");
      }
    }
    else if ( swState == TwcTsPgmMgrSs_WaitKey && self->swTimer-- == 1 )
    {
      self->swState = TwcTsPgmMgrSs_Idle;
      self->curPgm = nxtPgm;
      self->nxtPgm = NULL;
      ++self->swOk;
      g_mutex_unlock(self->lock);
      g_object_set(self->vidInSel, "active-pad", nxtPgm->vidIsPad, 0);
      v8 = self->audInSel;
      if ( v8 != NULL )
        g_object_set(v8, "active-pad", nxtPgm->audIsPad, 0);
      g_mutex_lock(self->lock);
      g_printerr("TwcTsPgmMgr: Switched after timeout\n");
    }
  }
  g_mutex_unlock(self->lock);
}

