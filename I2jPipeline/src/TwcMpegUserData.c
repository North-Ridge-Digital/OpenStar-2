/* TwcMpegUserData.c
 * ============================================================================
 * MPEG-2 video user_data -> closed captions + VITC (TwcGstLib).
 *
 * Purpose in the pipeline: receives per-picture callbacks from the in-house
 * "mpegvideoparse" element (signal "set-callbacks", callback table type
 * GstMpegvParseCallbacks declared at the top of this file), accumulates the
 * ATSC user_data (GA94) closed captions and VITC words of the current frame
 * into TwcMpegUserData.vbi, and hands the finished VBIData_t to the master
 * caption queue (TwcCcQueueSrc_AddVbi) at the frame PTS.  The mux side
 * (mpegtsmux.c TwcCcQueueConsumer) later embeds the captions in the TS.
 *
 * Key data structures:
 *   TwcMpegUserData  (include/TwcMpegUserData.h, DWARF-exact, size 216)
 *   VBIData_t / TwcPtsAndVitc (TwcMpeg.h)
 *   GstMpegvParseCallbacks   (below; 4-byte vtable handed to the parser)
 *
 * Per-frame bookkeeping (see HandleMpegUserData):
 *   pts_last          - PTS of the frame currently being accumulated
 *   pts_next          - output PTS of that frame (half-frame adjusted when
 *                       bottom field comes first)
 *   pts_next_raw      - unadjusted PTS
 *   dur_next_raw      - frame duration
 *   pts_last_frame    - previous frame's output PTS (VITC/PTS drift base)
 *   curPtsAndVitc     - last PTS/VITC pair for TwcMpegUserData_GetPtsAndVitc
 *   num_vitc/num_cc   - totals; num_cc_in_frame - per-frame CC count
 *
 * trace_level bit flags used by HandleMpegUserData (from the recovered
 * masks): 0x1000 = per-frame one-line trace, 0x2000 = pts/dur line,
 * 0x4000 = raw VBI trace via TwcCcDebug_TraceRaw, 0x8000 = raw trace always.
 *
 * Traceability: binary I2JPipeline.exe, CU ../I2jGstLib/TwcMpegUserData.c,
 * 6 functions at 0x0040a338..0x0040a98d.  Original header:
 * TwcMpegUserData.h (DWARF decl lines 15..57).
 * ============================================================================
 */

/* The DWARF data symbols below (file-scope tables named
 * `GstMpegvParseCallbacks`/`_remove`) collide with the umbrella's typedef of
 * the same name ("redeclared as different kind of symbol"; the typedef name is
 * an IDA spelling of the anonymous table type).  Claim the typedef guard so
 * this TU keeps the DWARF variable names and spells the type
 * `struct _GstMpegvParseCallbacks` (declared below). */
#define TWCTYPE_GstMpegvParseCallbacks_DEFINED

#include <string.h>      /* memset */
#include <glib.h>
#include <gst/gst.h>
#include "TwcMpegUserData.h"
#include "TwcMpeg.h"     /* TwcMpegParseUserData, TwcPtsAndVitc */
#include "TwcCcQueue.h"  /* TwcCcQueueSrc_AddVbi */
#include "TwcCcDebug.h"  /* TwcCcDebug_Init/TraceRaw */
#include "TwcVitc.h"     /* vitcToSerialTc (TwcShm/TwcVitc.c:93) */

/* ---------------------------------------------------------------------------
 * Callback table type handed to mpegvideoparse's "set-callbacks" signal.
 * Original TwcMpegUserData.c:11 (DWARF typedef `GstMpegvParseCallbacks`,
 * "struct _anon_2f060", size 4): one function pointer -- the per-picture
 * user_data callback.  NOTE: the binary's two table data symbols render with
 * the same name as the type in the decompilation (IDA name collision); the
 * tables are declared below as `struct _GstMpegvParseCallbacks` objects
 * keeping the raw symbol spellings at their use sites.
 * ------------------------------------------------------------------------ */
struct _GstMpegvParseCallbacks {
    void (*user_data_cb)(gpointer callback_data, gpointer data,
                         GstBuffer *buf, guint8 top_field_first,
                         guint8 repeat_first_field);
};

/* The two file-scope callback tables, DWARF names _GstMpegvParseCallbacks
 * (:26, .data 0x48d160 = { 0x40a338 HandleMpegUserData }) and
 * _GstMpegvParseCallbacks_remove (:31, .bss 0x4d5110, i.e. all NULL).
 * INFERRED: const-ness (the originals are not in .rdata). */
static struct _GstMpegvParseCallbacks _GstMpegvParseCallbacks = {
    HandleMpegUserData
};
static struct _GstMpegvParseCallbacks _GstMpegvParseCallbacks_remove;

/* ---------------------------------------------------------------------------
 * FUNCTION : HandleMpegUserData
 * ADDRESS  : 0x0040a338 .. 0x0040a842   (IDA ea 0x40a338)
 * SOURCE   : TwcMpegUserData.c:105
 * SUMMARY  : Per-picture user_data callback.  On a new PTS: finalize the
 *            previous frame (push VBI to the CC queue, update PTS/VITC drift
 *            stats, choose output PTS with bottom-field-first half-frame
 *            adjustment) and start accumulating; on a repeated PTS just fold
 *            more user_data into the current vbi.  `data_` is the raw
 *            user_data byte string of the picture.
 * NOTES    : The 64-bit fields are carried in lo/hi DWORD pairs in the raw
 *            output (pts/pts_high, v7, v15...); they are re-labeled to the
 *            DWARF struct members they alias.  vitc_err = pts_delta -
 *            100100000/3 ns * VITC-frame delta (one 29.97 frame is exactly
 *            100100000/3 ns).
 * ------------------------------------------------------------------------- */
void HandleMpegUserData(
        gpointer callback_data,       /* TwcMpegUserData *self */
        gpointer data_,               /* raw user_data bytes */
        GstBuffer *buf,
        guint8 top_field_first,
        guint8 repeat_first_field)
{
  TwcMpegUserData *self = (TwcMpegUserData *)callback_data;
  GstClockTime pts = buf->pts;
  guint32 vitc;
  gint64 dur;               /* running frame PTS (== pts_next) */
  gint64 pts_delta;
  gint64 vitc_err;
  int vitc_delta = 0;       /* serial-TC frame delta vs previous VITC */

  if ( self->pts_last != pts )
  {
    /* ---------------- new picture: close out the previous one ---------- */
    vitc = self->vbi.vitc[0];
    dur = (gint64)self->pts_next;
    pts_delta = dur - (gint64)self->pts_last_frame;
    if ( self->vbi.vitc_count != 0 )
    {
      guint32 last_vitc = self->curPtsAndVitc.vitc;
      int serial_now = vitcToSerialTc(self->vbi.vitc[0], 1);
      vitc_delta = serial_now - vitcToSerialTc(last_vitc, 1);
      /* drift between measured PTS delta and VITC frame count (100100000/3
       * ns per 29.97 frame) */
      vitc_err = pts_delta + 100100000LL * vitc_delta / -3;
      ++self->num_vitc;
      g_mutex_lock(self->lock);
      self->curPtsAndVitc.pts = (GstClockTime)dur;
      self->curPtsAndVitc.vitc = vitc;
      g_mutex_unlock(self->lock);
    }
    else
    {
      vitc_err = 0;
      vitc_delta = 0;
    }
    if ( self->vbi.cc_count != 0 )
      ++self->num_cc;

    if ( (self->trace_level & 0x2000) != 0 )
      g_printerr("pts=%4d, dur=%4d, %c%c\n",
                 (int)((self->pts_next_raw / 1000000) % 10000),
                 (int)((self->dur_next_raw / 1000000) % 10000),
                 self->top_field_first == 0 ? 'B' : 'T',
                 self->repeat_first_field == 0 ? ' ' : 'R');

    if ( self->num_cc_in_frame > 1 )
      g_printerr("HandleMpegUserData: too many cc\n");

    /* deliver the accumulated VBI of the frame that just ended */
    TwcCcQueueSrc_AddVbi(self->ccQueueSrc, (gint64)dur, &self->vbi);

    if ( (self->trace_level & 0x8000) != 0 )
      TwcCcDebug_TraceRaw(&self->vbi, (gint64)self->pts_next_raw);
    if ( (self->trace_level & 0x1000) != 0 )
      g_printerr(
          "HandleMpegUserData: tff=%d,rff=%d,ptsd=%4d,vd=%2d,"
          "vitc=%02d:%02d:%02d.%02d, err=%d us, pts=%llu\n",
          self->top_field_first,
          self->repeat_first_field,
          (int)(pts_delta / 1000000),
          vitc_delta,
          (int)(vitc >> 24) & 0xFF, (int)(vitc >> 16) & 0xFF,
          (int)(vitc >> 8) & 0xFF, (int)(vitc & 0xFF),
          (int)vitc_err / 1000,
          dur);

    /* ---------------- start the new picture ---------------------------- */
    self->pts_last_frame = (GstClockTime)dur;
    self->pts_last = pts;
    self->pts_next_raw = pts;
    self->dur_next_raw = buf->duration;
    if ( top_field_first != 0 )
    {
      self->pts_next = pts;
    }
    else
    {
      /* bottom field first: the displayed frame starts half a frame early */
      self->pts_next = pts - buf->duration / 2;
    }
    self->top_field_first = top_field_first;
    self->repeat_first_field = repeat_first_field;
    self->vbi.cc_count = 0;
    self->vbi.vitc_count = 0;
    self->num_cc_in_frame = 0;
    self->vbi.top_field_first = top_field_first;
    self->vbi.repeat_first_field = repeat_first_field;

    if ( (TwcMpegParseUserData(&self->vbi, (unsigned char *)data_, 0)
          & TwcMpegParseUserDataFlags_Cc) != 0 )
      ++self->num_cc_in_frame;
    if ( (self->trace_level & 0x4000) == 0 )
      return;
    TwcCcDebug_TraceRaw(&self->vbi, (gint64)pts);
    return;
  }

  /* ---------------- same PTS: extra user_data for the current frame ---- */
  {
    guint8 prev_cc_count = self->vbi.cc_count;
    GstClockTime same_pts = self->pts_last;
    if ( (TwcMpegParseUserData(&self->vbi, (unsigned char *)data_, 0)
          & TwcMpegParseUserDataFlags_Cc) != 0 )
      ++self->num_cc_in_frame;
    if ( (self->trace_level & 0x4000) != 0 && prev_cc_count == 0
      && self->vbi.cc_count != 0 )
    {
      /* first CC of the frame arrived late: trace it with the frame PTS */
      TwcCcDebug_TraceRaw(&self->vbi, (gint64)same_pts);
    }
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcMpegUserData_Init
 * ADDRESS  : 0x0040a844 .. 0x0040a87d   (IDA ea 0x40a844)
 * SOURCE   : TwcMpegUserData.c:49
 * SUMMARY  : Zero the state, create the curPtsAndVitc mutex, remember the
 *            caption queue fan-in and init the CC debug tracer.
 * ------------------------------------------------------------------------- */
void TwcMpegUserData_Init(TwcMpegUserData *self, TwcCcQueueSrc *ccQueueSrc)
{
  memset(self, 0, sizeof(TwcMpegUserData));
  self->lock = g_mutex_new();
  self->ccQueueSrc = ccQueueSrc;
  TwcCcDebug_Init(&self->ccDebug);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcMpegUserData_Destroy
 * ADDRESS  : 0x0040a880 .. 0x0040a8a9   (IDA ea 0x40a880)
 * SOURCE   : TwcMpegUserData.c:62
 * SUMMARY  : Free the mutex (TwcH264Sei_Destroy-style teardown partner of
 *            Init).
 * ------------------------------------------------------------------------- */
void TwcMpegUserData_Destroy(TwcMpegUserData *self)
{
  if ( self->lock != NULL )
  {
    g_mutex_free(self->lock);
    self->lock = NULL;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcMpegUserData_Start
 * ADDRESS  : 0x0040a8ac .. 0x0040a8e5   (IDA ea 0x40a8ac)
 * SOURCE   : TwcMpegUserData.c:74
 * SUMMARY  : Hook mpegvideoparse: emit "set-callbacks" with our table and
 *            `self` as callback_data.  (`nu[4]` is the signal's return-value
 *            slot in the raw output.)
 * ------------------------------------------------------------------------- */
void TwcMpegUserData_Start(TwcMpegUserData *self, GstElement *videoParser)
{
  guint nu[4];

  self->videoParser = videoParser;
  g_signal_emit_by_name(videoParser, "set-callbacks",
                        &_GstMpegvParseCallbacks, self, nu);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcMpegUserData_Stop
 * ADDRESS  : 0x0040a8e8 .. 0x0040a931   (IDA ea 0x40a8e8)
 * SOURCE   : TwcMpegUserData.c:88
 * SUMMARY  : Unhook mpegvideoparse (remove-sentinel table + NULL user data)
 *            and forget the parser.
 * ------------------------------------------------------------------------- */
void TwcMpegUserData_Stop(TwcMpegUserData *self)
{
  guint nu[4];

  if ( self->videoParser != NULL )
  {
    g_signal_emit_by_name(self->videoParser, "set-callbacks",
                          &_GstMpegvParseCallbacks_remove, NULL, nu);
    self->videoParser = NULL;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcMpegUserData_GetPtsAndVitc
 * ADDRESS  : 0x0040a934 .. 0x0040a98d   (IDA ea 0x40a934)
 * SOURCE   : TwcMpegUserData.c:231
 * SUMMARY  : Snapshot the current PTS/VITC pair under the lock.  Returns
 *            TRUE once at least 3 VITC words have been seen (i.e. the time
 *            source is trustworthy).
 * ------------------------------------------------------------------------- */
gboolean TwcMpegUserData_GetPtsAndVitc(TwcMpegUserData *self,
                                       TwcPtsAndVitc *curPtsAndVitc)
{
  if ( self->lock == NULL )
    return 0;
  g_mutex_lock(self->lock);
  *curPtsAndVitc = self->curPtsAndVitc;
  g_mutex_unlock(self->lock);
  return self->num_vitc > 2;
}
