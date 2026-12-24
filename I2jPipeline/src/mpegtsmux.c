/* mpegtsmux.c
 * ============================================================================
 * "twcmpegtsmux" -- TWC-enhanced MPEG-TS muxer GStreamer element
 * (Fluendo/GStreamer mpegtsmux fork, heavily extended).
 *
 * Purpose in the pipeline: multiplexes the video/audio/DPI elementary
 * streams of one broadcast output into the 188-byte-packet transport stream
 * that TwcUDPSink ships.  See include/mpegtsmux.h for the complete element
 * contract (13 properties, request-pad templates "sink_%d"/"dpi_%d", src
 * "src") and the TwcMpegTsMux / MpegTsPadData field inventories.
 *
 * Architecture (functions at their recovered addresses):
 *   collectpads glue : mpegtsmux_clip_inc_running_time (segment -> running
 *                      time clip, 0x420ac8), mpegtsmux_sink_event (caps ->
 *                      stream update, 0x424018), mpegtsmux_collected (the
 *                      scheduler, 0x4241e0)
 *   tsmux callbacks  : alloc_packet_cb / new_packet_cb / release_buffer_cb
 *                      (0x421158 / 0x421218 / 0x4213e4) -- buffer assembly,
 *                      launch-margin accounting, late-buffer drops
 *   PES scheduling   : mpegtsmux_pesh_age (0x42083c) -- walks the per-pad
 *                      MpegTsPesHist[64] ring, marks PESes whose bytes will
 *                      not all make it by their DTS as `late`, feeds the
 *                      vbv_lev drain
 *   stream setup     : mpegtsmux_create_streams / _create_stream (inlined in
 *                      mpegtsmux_collected; log sites c:1022..1127 / c:863,
 *                      caps->TsMuxStreamType mapping recovered there),
 *                      mpegtsmux_update_stream_common (caps audio fields)
 *   DPI (SCTE-35)    : mpegtsmux_handle_dpi_packet / _format_dpi_packet
 *                      (inlined; log sites c:1416..1477 / c:1647) -- splice_
 *                      insert passthrough with PTS adjustment, duplicate
 *                      debounce, dual-PID support
 *   state/property   : mpegtsmux_reset / _pad_reset / _init / _dispose /
 *                      _change_state / _request_new_pad / _release_pad,
 *                      gst_mpegtsmux_{get,set}_property (the "debug-str"
 *                      console: dump / history / trace / ratetrc)
 *   rate shaping     : mpegtsmux_set_max_{aud,vid}_tx_burst,
 *                      mpegtsmux_vid_{fixed,variable}_overhead,
 *                      mpegtsmux_set_bps, mpegtsmux_AudioAuPerPesForEsRate,
 *                      mpegtsmux_{Audio,Video}Bps{WithOverhead,ForTsBps}
 *   perf counters    : MpegTsMux_Perf{Ready,GetVideo,GetAudio} (used by
 *                      I2jPcMgr)
 *
 * RECONSTRUCTION NOTES:
 * - 64-bit fields appear in the raw as lo/hi dword pairs of mis-typed puns;
 *    the pairs are mapped to the DWARF field names (mapping proven by the
 *    offset annotations in include/mpegtsmux.h, which come from DWARF).
 * - gst_util_uint64_scale() calls are rendered by the decompiler with each
 *    64-bit argument split into two int parameters; they are rewritten to
 *    the real 3-argument form (marked at each site).
 * - mpegtsmux_collected carries the decompiler's control flow and
 *    temporaries where the semantics are not certain; renamed anchors:
 *    user_data -> mux, the collect data pointers -> pad_data, the popped
 *    buffer -> in_buf.  Picture-header parsing (fixtimestamps) and the T35
 *    "GA94" caption patch keep their raw computations verbatim.
 * - the rate-shaping helpers multiply in 64 bits via imul pairs; the
 *    expressions are written with gint64 casts (same products).
 *
 * Traceability: binary I2JPipeline.exe, CU ../I2jGstLib/mpegtsmux/mpegtsmux.c,
 * 36 functions at 0x0042083c..0x00428753.  Original headers (DWARF):
 * mpegtsmux.h, tsmux/tsmux.h, tsmux/tsmuxcommon.h, tsmux/tsmuxstream.h.
 * ============================================================================
 */

#include <string.h>
#include <stdio.h>
#include <glib.h>
#include <gst/gst.h>
#include <gst/base/gstcollectpads.h>
#include "I2jBuildConfig.h"  /* I2J_V615 */
#include "mpegtsmux.h"
#include "tsmux/tsmux.h"
#include "tsmux/tsmuxstream.h"
#include "TwcCcQueue.h"
#include "TwcCcDebug.h"
#include "TwcFrameTestData.h"
#include "TwcDpiScte35.h"
#include "TwcSys.h"
#include "TwcVitc.h"      /* serialTcToVitc */
#include "TwcShmIpc.h"    /* TwcShm_GetTicks, TwcShm_TicksToMs */

/* one category for the whole muxer (0x4d5320; tsmux.c/tsmuxstream.c and the
 * aac/ttxt helpers reference it through tsmuxcommon.h), as upstream :102 */
GST_DEBUG_CATEGORY (mpegtsmux_debug);
#define GST_CAT_DEFAULT mpegtsmux_debug

/* file-scope pad templates (DWARF data symbols; caps strings in .rdata NOT
 * recovered): request "sink_%d" (mpeg), request "dpi_%d" (twc/dpi), static
 * "src" (video/mpegts) */
/* mpegtsmux_sink_factory (mpegtsmux.c:100, .data 0x48d500) */
static GstStaticPadTemplate mpegtsmux_sink_factory = GST_STATIC_PAD_TEMPLATE("sink_%d", GST_PAD_SINK, GST_PAD_REQUEST,
    GST_STATIC_CAPS("video/mpeg, mpegversion = (int) { 1, 2, 4 }, systemstream = (boolean) false; video/x-dirac;video/x-h264,stream-format=(string)byte-stream;audio/mpeg, mpegversion = (int) { 1, 2 };audio/mpeg, mpegversion = (int) 4, stream-format = (string) { raw, adts };audio/x-lpcm, width = (int) { 16, 20, 24 }, rate = (int) { 48000, 96000 }, channels = (int) [ 1, 8 ], dynamic_range = (int) [ 0, 255 ], emphasis = (boolean) { FALSE, TRUE }, mute = (boolean) { FALSE, TRUE }; audio/x-ac3;audio/x-dts;subpicture/x-dvb;private/teletext"));
/* mpegtsmux_dpi_sink_factory (mpegtsmux.c:122, .data 0x48d540) */
static GstStaticPadTemplate mpegtsmux_dpi_sink_factory = GST_STATIC_PAD_TEMPLATE("dpi_%d", GST_PAD_SINK, GST_PAD_REQUEST,
    GST_STATIC_CAPS("twc/dpi"));
/* mpegtsmux_src_factory (mpegtsmux.c:128, .data 0x48d4a0) */
static GstStaticPadTemplate mpegtsmux_src_factory = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/mpegts, systemstream = (boolean) true, packetsize = (int) { 188, 192} "));

/* rate-shaping globals (set via the mpegtsmux_set_* hooks) */
static int max_aud_burst = 0;          /* packets per audio burst   */
static int max_vid_burst = 16;         /* packets per video burst (:85, .data 0x48d4d0) */
static int vid_fixed_overhead = 300000; /* bps (:92, .data 0x48d570) */
static int vid_variable_overhead = 0;  /* percent x 10              */
static int rate_trace_pid = -1;        /* PID traced by "ratetrc"   */
/* per-PID credit trace accumulators (report once per second) */
static double cmin_47601 = 0.0;       /* :2369, .bss 0x4d5340 (zero until the first report resets it) */
static double cmax_47602 = 0.0;
static double ctot_47603 = 0.0;
static gint64 ltot_47604 = 0;
static int vbv_max_47605 = 0;
static int n_47599 = 0;
static gint64 last_report_47600 = 0;

/* forward decls */
static gboolean plugin_init(GstPlugin *plugin);
static gboolean mpegtsmux_sink_event(GstCollectPads *pads, GstCollectData *data,
                                     GstEvent *event, gpointer user_data);
static GstFlowReturn mpegtsmux_clip_inc_running_time(GstCollectPads *pads,
    GstCollectData *cdata, GstBuffer *buf, GstBuffer **outbuf,
    gpointer user_data);
static GstFlowReturn mpegtsmux_collected(GstCollectPads *pads,
                                         gpointer user_data);
static gboolean mpegtsmux_src_query(GstPad *pad, GstObject *parent,
                                    GstQuery *query);
static gboolean mpegtsmux_src_event(GstPad *pad, GstObject *parent,
                                    GstEvent *event);
static GstStateChangeReturn mpegtsmux_change_state(GstElement *element,
                                                   GstStateChange transition);
static void mpegtsmux_release_pad(GstElement *element, GstPad *pad);
static GstPad *mpegtsmux_request_new_pad(GstElement *element,
                                         GstPadTemplate *templ,
                                         const gchar *name,
                                         const GstCaps *caps);
static void mpegtsmux_dispose(GObject *object);
static void gst_mpegtsmux_get_property(GObject *object, guint prop_id,
                                       GValue *value, GParamSpec *pspec);
static void gst_mpegtsmux_set_property(GObject *object, guint prop_id,
                                       const GValue *value, GParamSpec *pspec);
static void mpegtsmux_reset(TwcMpegTsMux *mux, gboolean alloc);
static void mpegtsmux_pad_reset(MpegTsPadData *pad_data);
static gboolean new_packet_cb(TsMuxOutBuf *buf, void *user_data,
                              gint64 new_pcr);
static void alloc_packet_cb(TsMuxOutBuf **_buf, void *user_data);
static void release_buffer_cb(guint8 *data, void *user_data);

/* prepare hooks implemented in sibling CUs (mpegtsmux_aac.c / mpegtsmux_ttxt.c) */
extern GstBuffer *mpegtsmux_prepare_aac(GstBuffer *buf, MpegTsPadData *pad_data,
                                       TwcMpegTsMux *mux);
extern GstBuffer *mpegtsmux_prepare_teletext(GstBuffer *buf,
                                            MpegTsPadData *pad_data,
                                            TwcMpegTsMux *mux);

/* mpegtsmux.c:177 -- mpegtsmux_get_type (0x4282c8), mpegtsmux_class_intern_init
 * (0x421438) and g_define_type_id__volatile (0x4d5324) all carry this line:
 * the G_DEFINE_TYPE expansion (upstream :197), type name "TwcMpegTsMux",
 * class 248 B / instance 728 B. */
G_DEFINE_TYPE (TwcMpegTsMux, mpegtsmux, GST_TYPE_ELEMENT);
#define parent_class mpegtsmux_parent_class

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_pesh_age
 * ADDRESS  : 0x0042083c .. 0x00420ac7   (IDA ea 0x42083c)
 * SOURCE   : mpegtsmux.c:2277
 * SUMMARY  : Age the per-pad PES history: every queued PES whose DTS has
 *            arrived has its payload accounted (vbv_lev -= len); those whose
 *            txlen < len at their DTS are marked late (pad_data->late,
 *            mux->vbv_lates++).  Optional trace per trace_flags 0x10/0x20
 *            ("Pop  %d ix=%2d len=%d:%d lev=%6d dts=%d now=%d").
 *            Returns the number of PESes still queued.
 * NOTES    : the ring index wrap uses LOWORD in the raw (pesh_rmv_ix is
 *            0..63); the modulo-64 arithmetic is preserved.
 * ------------------------------------------------------------------------- */
static unsigned int mpegtsmux_pesh_age(TwcMpegTsMux *self,
                                       MpegTsPadData *pad_data, gint64 dts)
{
  int rmv_ix = pad_data->pesh_rmv_ix;
  int add_ix = pad_data->pesh_add_ix;
  MpegTsPesHist *pesh = &pad_data->pesh[rmv_ix];

  if ( rmv_ix == add_ix || dts < pesh->dts )
    return (unsigned int)((add_ix - rmv_ix + 64) & 0x3F);
  do
  {
    gint txlen = pesh->txlen;
    gint len = pesh->len;
    if ( txlen < len )
    {
      pesh->late = 1;
      ++pad_data->late;
      ++self->vbv_lates;
      /* mpegtsmux_pesh_age :2295 */
      GST_INFO ("Only %d of %d bytes will arrive in time, vbv=%d, pid=%d",
          txlen,
          len,
          pad_data->vbv_lev,
          pad_data->pid);
    }
    pad_data->vbv_lev = pad_data->vbv_lev - len;
    if ( (self->trace_flags & 0x10) != 0
      && pad_data->stream->is_video_stream != 0 )
      goto trace_pop;
    if ( (self->trace_flags & 0x20) != 0 && pad_data->stream->is_video_stream == 0 )
    {
trace_pop:
      g_printerr("Pop  %d ix=%2d len=%d:%d lev=%6d dts=%d now=%d\n",
                 (int)(self->out_ts / 1000000),
                 rmv_ix,
                 8 * pesh->txlen,
                 8 * len,
                 8 * pad_data->vbv_lev,
                 (int)(pesh->dts / 1000000),
                 (int)(dts / 1000000));
    }
    if ( rmv_ix == 63 )
    {
      pesh = pad_data->pesh;
      rmv_ix = 0;
    }
    else
    {
      ++rmv_ix;
      ++pesh;
    }
    pad_data->pesh_rmv_ix = rmv_ix;
    if ( rmv_ix == add_ix || pesh->dts > dts )
      break;
  }
  while ( pesh->dts <= dts );
  return (unsigned int)((add_ix - rmv_ix + 64) & 0x3F);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_clip_inc_running_time
 * ADDRESS  : 0x00420ac8 .. 0x00421156   (IDA ea 0x420ac8)
 * SOURCE   : mpegtsmux.c:1304
 * SUMMARY  : GstCollectPads clip function: translate buffer PTS/DTS to
 *            running time via the collect data's segment (replacing them on
 *            a writable copy), clip buffers that fall outside the segment,
 *            then invoke the per-pad prepare_func (AAC/ttxt preparation).
 * ------------------------------------------------------------------------- */
static GstFlowReturn mpegtsmux_clip_inc_running_time(
    GstCollectPads *pads, GstCollectData *cdata, GstBuffer *buf,
    GstBuffer **outbuf, gpointer user_data)
{
  GstBuffer *writable = buf;
  GstClockTime pts;
  gint64 rt;

  *outbuf = buf;
  pts = buf->pts;
  if ( pts != (GstClockTime)-1 )
  {
    rt = (gint64)gst_segment_to_running_time(&cdata->segment, GST_FORMAT_TIME,
                                             pts);
    if ( rt == -1 )
    {
      /* mpegtsmux_clip_inc_running_time :1320 */
      GST_INFO_OBJECT (cdata->pad,
          "clipping buffer on pad outside segment");
      gst_mini_object_unref((GstMiniObject *)buf);
      *outbuf = NULL;
      writable = NULL;
    }
    else
    {
      /* mpegtsmux_clip_inc_running_time :1326 */
      GST_LOG_OBJECT (cdata->pad,
          "buffer pts %u:%02u:%02u.%09u -> %u:%02u:%02u.%09u"
                      " running time",
          (unsigned)(pts / 3600000000000LL),
          (unsigned)(pts / 60000000000LL % 60),
          (unsigned)(pts / 1000000000LL % 60),
          (unsigned)(pts % 1000000000LL),
          (unsigned)((guint64)rt / 3600000000000LL),
          (unsigned)((guint64)rt / 60000000000LL % 60),
          (unsigned)((guint64)rt / 1000000000LL % 60),
          (unsigned)((guint64)rt % 1000000000LL));
      writable = gst_buffer_make_writable (buf);
      *outbuf = writable;
      writable->pts = (GstClockTime)rt;
    }
  }
  if ( writable != NULL && writable->dts != (GstClockTime)-1 )
  {
    gint64 rdts = (gint64)gst_segment_to_running_time(&cdata->segment,
                     GST_FORMAT_TIME, writable->dts);
    if ( rdts == -1 )
    {
      /* mpegtsmux_clip_inc_running_time :1340 */
      GST_LOG_OBJECT (cdata->pad,
          "running dts outside segment");
    }
    else
    {
      /* mpegtsmux_clip_inc_running_time :1344 */
      GST_LOG_OBJECT (cdata->pad,
          "buffer dts %u:%02u:%02u.%09u -> %u:%02u:%02u.%09u"
                      " running time",
          (unsigned)(writable->dts / 3600000000000LL),
          (unsigned)(writable->dts / 60000000000LL % 60),
          (unsigned)(writable->dts / 1000000000LL % 60),
          (unsigned)(writable->dts % 1000000000LL),
          (unsigned)((guint64)rdts / 3600000000000LL),
          (unsigned)((guint64)rdts / 60000000000LL % 60),
          (unsigned)((guint64)rdts / 1000000000LL % 60),
          (unsigned)((guint64)rdts % 1000000000LL));
      writable = gst_buffer_make_writable (writable);
      *outbuf = writable;
      writable->dts = (GstClockTime)rdts;
    }
  }
  /* per-pad prepare hook (MpegTsPadDataPrepareFunction; e.g. AAC LATM
   * wrapping or teletext PES shaping) */
  {
    MpegTsPadData *pad_data = (MpegTsPadData *)cdata;
    if ( pad_data->prepare_func != NULL )
    {
      GstBuffer *prepared = pad_data->prepare_func(writable, pad_data,
                                                   (TwcMpegTsMux *)user_data);
      if ( prepared != NULL )
        gst_mini_object_replace((GstMiniObject **)outbuf,
                                (GstMiniObject *)prepared);
    }
  }
  return GST_FLOW_OK;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : alloc_packet_cb                   (TsMuxAllocFunc)
 * ADDRESS  : 0x00421158 .. 0x00421216   (IDA ea 0x421158)
 * SOURCE   : mpegtsmux.c:3027
 * SUMMARY  : Provide tsmux with a 188*alignment-byte output buffer.  The
 *            buffer is assembled across calls (out_buf_pkts counts 188-byte
 *            packets); a fresh GstBuffer is allocated, mapped, and stamped
 *            with the current out_ts when the previous one is complete.
 * ------------------------------------------------------------------------- */
static void alloc_packet_cb(TsMuxOutBuf **_buf, void *user_data)
{
  TwcMpegTsMux *mux = (TwcMpegTsMux *)user_data;

  /* raw 0x421158: an open buffer keeps its write pointer (new_packet_cb
   * advanced it by 188); only a new buffer starts at map.data.  (Resetting
   * it here made every packet overwrite the first one of the 7.) */
  if ( mux->out_buf == NULL )
  {
    GstBuffer *b = gst_buffer_new_allocate(NULL, 188 * mux->alignment, NULL);
    mux->out_buf = b;
    gst_buffer_map(b, &mux->out_buf_map, GST_MAP_READWRITE);
    mux->out_buf_desc.data = mux->out_buf_map.data;
    mux->out_buf_pkts = 0;
    b->dts = mux->out_ts;
    b->pts = mux->out_ts;
  }
  mux->out_buf_desc.ts = mux->out_ts;
  *_buf = &mux->out_buf_desc;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : new_packet_cb                     (TsMuxWriteFunc)
 * ADDRESS  : 0x00421218 .. 0x004213e4   (IDA ea 0x421218)
 * SOURCE   : mpegtsmux.c:2959
 * SUMMARY  : One 188-byte packet was written into out_buf_desc.  When the
 *            buffer is full (== alignment packets) it is finished: the
 *            launch margin (buffer PTS + launch_delay + my_latency - now) is
 *            tracked in 1 s windows ("Launch margin: %d, min %d ms."), the
 *            buffer is pushed on the src pad -- or dropped and out_lates++
 *            when more than 20 consecutive packets are already too late --
 *            and a new buffer is started.  out_ts advances by ns_per_ts per
 *            packet; tot_pkts++.
 * ------------------------------------------------------------------------- */
static gboolean new_packet_cb(TsMuxOutBuf *buf, void *user_data, gint64 new_pcr)
{
  TwcMpegTsMux *mux = (TwcMpegTsMux *)user_data;

  if ( ++mux->out_buf_pkts == mux->alignment )
  {
    gint64 now = (gint64)gst_clock_get_time(mux->parent.clock);  /* +116 */
    GstBuffer *out_buf = mux->out_buf;
    /* launch margin: launch_delay + buffer PTS + downstream latency - now
     * (the raw splits the 64-bit adds into dword-pair puns) */
    gint64 margin_ms = ((gint64)mux->launch_delay + (gint64)out_buf->pts
                        + (gint64)mux->latency - now) / 1000000;
    int lm = mux->lmMinMargin;

    if ( (int)margin_ms < lm )
    {
      mux->lmMinMargin = (int)margin_ms;
      lm = (int)margin_ms;
    }
    if ( now - (gint64)mux->lmLastLog > 1000000000 )
    {
      mux->lmMinMarginLast[mux->lmMinMarginLastIx] = lm;
      {
        int recent = mux->lmMinMarginLast[0];
        if ( mux->lmMinMarginLast[1] <= recent )
          recent = mux->lmMinMarginLast[1];
        mux->lmMinMarginRecent = (recent >= 0) ? recent : 0;
      }
      mux->lmMinMarginLastIx = (mux->lmMinMarginLastIx + 1) & 1;
      if ( (mux->trace_flags & 1) != 0 )
        g_printerr("Launch margin: %d, min %d ms.\n",
                   (int)margin_ms, lm);
      mux->lmLastLog = (GstClockTime)now;
      mux->lmMinMargin = 99999;   /* raw: 99999 */
    }
    gst_buffer_unmap(out_buf, &mux->out_buf_map);
    if ( margin_ms >= 0 || mux->tot_pkts <= 21 )
    {
      gst_pad_push(mux->srcpad, out_buf);
    }
    else
    {
      /* far behind: drop the assembled buffer instead of shipping it late */
      gst_mini_object_unref((GstMiniObject *)out_buf);
      ++mux->out_lates;
    }
    mux->out_buf = NULL;
  }
  else
  {
    mux->out_buf_desc.data += 188;
  }
  mux->out_ts += mux->ns_per_ts;
  ++mux->tot_pkts;
  return 1;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : release_buffer_cb                 (TsMuxStreamBufferReleaseFunc)
 * ADDRESS  : 0x004213e4 .. 0x00421438   (IDA ea 0x4213e4)
 * SOURCE   : mpegtsmux.c:770
 * SUMMARY  : tsmux finished with a queued input buffer: unmap + unref it,
 *            free the wrapper record, and account in_bufs_ready/cp_ready.
 * ------------------------------------------------------------------------- */
static void release_buffer_cb(guint8 *data, void *user_data)
{
  /* the wrapper record is {GstMapInfo map_info; GstBuffer *buffer;
   * TwcMpegTsMux *mux; MpegTsPadData *pad_data;} (DWARF
   * "struct _anon_869b0", size 64; c.f. mpegtsmux.c:169) */
  struct release_rec {
    GstMapInfo map_info;
    GstBuffer *buffer;
    TwcMpegTsMux *mux;
    MpegTsPadData *pad_data;
  } *rec = (struct release_rec *)user_data;
  TwcMpegTsMux *mux = rec->mux;
  MpegTsPadData *pad_data = rec->pad_data;

  gst_buffer_unmap(rec->buffer, &rec->map_info);
  gst_mini_object_unref((GstMiniObject *)rec->buffer);
  g_free(rec);
  if ( --pad_data->in_bufs_ready < pad_data->in_bufs_needed )
    --mux->cp_ready;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_class_intern_init -> mpegtsmux_class_init
 * ADDRESS  : 0x00421438 .. 0x004219b4   (IDA ea 0x421438)
 * SOURCE   : mpegtsmux.c:177
 * SUMMARY  : Pad templates (sink "sink_%d", dpi "dpi_%d", src "src"),
 *            metadata ("MPEG Transport Stream Muxer" / "Codec/Muxer" /
 *            "Multiplexes media streams into an MPEG Transport Stream" /
 *            "Fluendo <contact@fluendo.com>"), vfuncs
 *            (set/get_property, dispose, request_new_pad, release_pad,
 *            change_state) and the 13 properties documented in
 *            include/mpegtsmux.h.  The "bitrate" default (rendered
 *            &CcDoCheck[6912] by IDA) is 5000000 (immediate 0x4C4B40 at
 *            0x42170f).
 * ------------------------------------------------------------------------- */
/* mpegtsmux_class_init (mpegtsmux.c:216), inlined into the G_DEFINE_TYPE
 * class_intern_init above, which stores mpegtsmux_parent_class first. */
static void
mpegtsmux_class_init (TwcMpegTsMuxClass * klass)
{
  GstElementClass *element_class;
  GObjectClass *gobject_class;
  GParamSpec *pspec;

  element_class = GST_ELEMENT_CLASS (klass);
  gobject_class = G_OBJECT_CLASS (klass);

  gst_element_class_add_pad_template(element_class,
      gst_static_pad_template_get(&mpegtsmux_sink_factory));
  gst_element_class_add_pad_template(element_class,
      gst_static_pad_template_get(&mpegtsmux_dpi_sink_factory));
  gst_element_class_add_pad_template(element_class,
      gst_static_pad_template_get(&mpegtsmux_src_factory));
  gst_element_class_set_static_metadata(element_class,
      "MPEG Transport Stream Muxer", "Codec/Muxer",
      "Multiplexes media streams into an MPEG Transport Stream",
      "Fluendo <contact@fluendo.com>");

  gobject_class->set_property = GST_DEBUG_FUNCPTR (gst_mpegtsmux_set_property);
  gobject_class->get_property = GST_DEBUG_FUNCPTR (gst_mpegtsmux_get_property);
  gobject_class->dispose = mpegtsmux_dispose;
  element_class->request_new_pad = mpegtsmux_request_new_pad;
  element_class->release_pad = mpegtsmux_release_pad;
  element_class->change_state = mpegtsmux_change_state;

  pspec = g_param_spec_boxed("prog-map", "Program map",
      "A GstStructure specifies the mapping from elementary streams to "
      "programs", GST_TYPE_STRUCTURE, 227);
  g_object_class_install_property(gobject_class, 1, pspec);
  pspec = g_param_spec_uint("pat-interval", "PAT interval",
      "Set the interval (in ticks of the 90kHz clock) for writing out the "
      "PAT table", 1, 0xFFFFFFFFu, 18000, 227);
  g_object_class_install_property(gobject_class, 2, pspec);
  pspec = g_param_spec_uint("pmt-interval", "PMT interval",
      "Set the interval (in ticks of the 90kHz clock) for writing out the "
      "PMT table", 1, 0xFFFFFFFFu, 18000, 227);
  g_object_class_install_property(gobject_class, 3, pspec);
  pspec = g_param_spec_int("alignment", "packet alignment",
      "Number of packets per buffer ", -1, 0x7FFFFFFF, 7, 227);
  g_object_class_install_property(gobject_class, 4, pspec);
  pspec = g_param_spec_string("dpi-pids", "DPI pids",
      "Send DPI for, comma separated, list of PIDS", "", 3);
  g_object_class_install_property(gobject_class, 5, pspec);
  pspec = g_param_spec_uint("bitrate", "output bitrate",
      "output bit rate in bps", 1000000, 0xFFFFFFFFu, 5000000, 227);
  g_object_class_install_property(gobject_class, 6, pspec);
  pspec = g_param_spec_string("debug-str", "debug-str", "debug command",
                              "", 2);
  g_object_class_install_property(gobject_class, 7, pspec);
  pspec = g_param_spec_uint64("latency", "Latency",
      "Latency added by this element", 0, G_MAXUINT64,
      500000000, 227);
  g_object_class_install_property(gobject_class, 8, pspec);
  pspec = g_param_spec_uint64("launch-delay", "Launch Delay",
      "Time added to output packets at end of pipeline in ticks (Only used "
      "for logging)", 0, G_MAXUINT64, 1000000000, 227);
  g_object_class_install_property(gobject_class, 9, pspec);
  pspec = g_param_spec_boolean("flush-behind", "Flush behind",
      "Flush input when falling behind", 0, 227);
  g_object_class_install_property(gobject_class, 10, pspec);
  pspec = g_param_spec_boolean("dpi-immediate", "DPI immediate",
      "Convert DPI at PTS to immediate", 0, 227);
  g_object_class_install_property(gobject_class, 11, pspec);
  pspec = g_param_spec_int("dpi-duration", "DPI duration",
      "Default DPI duration in secs.", 0, 3600, 0, 227);
  g_object_class_install_property(gobject_class, 12, pspec);
  pspec = g_param_spec_boolean("do-dual-dpi", "Dual PID pids",
      "Use unique PIDs for DPI when downconverting", 0, 227);
  g_object_class_install_property(gobject_class, 13, pspec);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_update_stream_common
 * ADDRESS  : 0x004219b4 .. 0x00421ae3   (IDA ea 0x4219b4)
 * SOURCE   : mpegtsmux.c:777
 * SUMMARY  : Pull the common audio descriptor fields (rate, channels,
 *            bitrate, surround, bsmod, lang) from a caps structure into the
 *            TsMuxStream; for AC-3 (stream_type 129) derive the PES payload
 *            size (4 * bitrate * AU-per-PES).  (Alternative symbol name in
 *            the binary: _mpegtsmux_update_stream_common.isra.3.)
 * ------------------------------------------------------------------------- */
static void mpegtsmux_update_stream_common(TsMuxStream **stream_p,
                                           GstStructure *s)
{
  TsMuxStream *stream = *stream_p;

  gst_structure_get_int(s, "rate", &stream->audio_sampling);
  gst_structure_get_int(s, "channels", &stream->audio_channels);
  gst_structure_get_int(s, "bitrate", &stream->audio_bitrate);
  gst_structure_get_int(s, "surround", &stream->audio_surround);
  gst_structure_get_int(s, "bsmod", &stream->audio_bsmod);
  g_free(stream->iso_639_language_code);
  {
    const gchar *lang = gst_structure_get_string(s, "lang");
    stream->iso_639_language_code = (lang != NULL) ? g_strdup(lang) : NULL;
  }
  if ( stream->stream_type == TSMUX_ST_PS_AUDIO_AC3 )   /* 129 */
  {
    gint bps = stream->audio_bitrate;
    gint au_per_pes;
    if ( 1000 * bps == 192000 || 1000 * bps == 384000 )
      au_per_pes = 5;
    else if ( 1000 * bps == 96000 )
      au_per_pes = 6;
    else
      au_per_pes = 1;
    stream->pes_payload_size = (guint16)(4 * bps * au_per_pes);
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_pad_reset
 * ADDRESS  : 0x00421ae4 .. 0x00421b76   (IDA ea 0x421ae4)
 * SOURCE   : mpegtsmux.c:360
 * SUMMARY  : Reset one pad's mux state (collectpads destroy-notify): pid 0,
 *            prog_id -1, release prepare_data, drop codec_data, clear
 *            stream/prog, in_bufs_needed = 1.
 * ------------------------------------------------------------------------- */
static void mpegtsmux_pad_reset(MpegTsPadData *pad_data)
{
  pad_data->pid = 0;
  pad_data->prog_id = -1;
  if ( pad_data->free_func != NULL )
    pad_data->free_func(pad_data->prepare_data);
  pad_data->prepare_data = NULL;
  pad_data->prepare_func = NULL;
  pad_data->free_func = NULL;
  if ( pad_data->codec_data != NULL )
    gst_mini_object_replace((GstMiniObject **)&pad_data->codec_data, NULL);
  pad_data->stream = NULL;
  pad_data->prog = NULL;
  pad_data->in_bufs_needed = 1;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_reset
 * ADDRESS  : 0x00421b78 .. 0x00421d2c   (IDA ea 0x421b78)
 * SOURCE   : mpegtsmux.c:385
 * SUMMARY  : Reset the muxer (first/last_flow_ret/last_ts/is_delta/
 *            streamheader_sent, free the tsmux and the program table, clear
 *            the streamheader GList, and pad_reset every collect pad under
 *            the collect lock).  With `alloc`, create a fresh TsMux and wire
 *            the new_packet_cb / alloc_packet_cb callbacks.
 * ------------------------------------------------------------------------- */
static void mpegtsmux_reset(TwcMpegTsMux *mux, gboolean alloc)
{
  mux->first = 1;
  mux->last_flow_ret = GST_FLOW_OK;
  mux->last_ts = 0;
  mux->is_delta = 1;
  mux->streamheader_sent = 0;
  if ( mux->tsmux != NULL )
  {
    tsmux_free(mux->tsmux);
    mux->tsmux = NULL;
  }
  memset(mux->programs, 0, sizeof(mux->programs));
  if ( mux->streamheader != NULL )
  {
    GList *l;
    for ( l = mux->streamheader; l != NULL; l = l->next )
      gst_mini_object_unref((GstMiniObject *)l->data);
    g_list_free(mux->streamheader);
    mux->streamheader = NULL;
  }
  g_rec_mutex_lock(&mux->collect->stream_lock);
  {
    GSList *data;
    for ( data = mux->collect->data; data != NULL; data = data->next )
    {
      MpegTsPadData *pad_data = (MpegTsPadData *)data->data;
      pad_data->pid = 0;
      pad_data->prog_id = -1;
      if ( pad_data->free_func != NULL )
        pad_data->free_func(pad_data->prepare_data);
      pad_data->prepare_data = NULL;
      pad_data->prepare_func = NULL;
      pad_data->free_func = NULL;
      if ( pad_data->codec_data != NULL )
        gst_mini_object_replace((GstMiniObject **)&pad_data->codec_data, NULL);
      pad_data->stream = NULL;
      pad_data->prog = NULL;
      pad_data->in_bufs_needed = 1;
    }
  }
  g_rec_mutex_unlock(&mux->collect->stream_lock);
  if ( alloc != 0 )
  {
    mux->tsmux = tsmux_new();
    tsmux_set_write_func(mux->tsmux, new_packet_cb, mux);
    tsmux_set_alloc_func(mux->tsmux, alloc_packet_cb, mux);
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_init                    (GObject instance init)
 * ADDRESS  : 0x00421d2c .. 0x00421f34   (IDA ea 0x421d2c)
 * SOURCE   : mpegtsmux.c:316
 * SUMMARY  : Create the src pad ("src", fixed caps) with event/query
 *            functions, the GstCollectPads (collected/event/clip hooks), the
 *            TsMux engine, and the property defaults (pat/pmt interval
 *            18000, alignment 7, bitrate 5000000, latency 500 ms,
 *            launch-delay 1 s).  Also initializes the caption debug/test
 *            generators (TwcCcDebug, TwcFrameTestData).
 * ------------------------------------------------------------------------- */
static void mpegtsmux_init(TwcMpegTsMux *mux)
{
  mux->srcpad = gst_pad_new_from_static_template(&mpegtsmux_src_factory, "src");
  gst_pad_use_fixed_caps(mux->srcpad);
  gst_pad_set_event_function (mux->srcpad, GST_DEBUG_FUNCPTR (mpegtsmux_src_event));
  gst_pad_set_query_function (mux->srcpad, GST_DEBUG_FUNCPTR (mpegtsmux_src_query));
  gst_element_add_pad((GstElement *)mux, mux->srcpad);

  mux->collect = (GstCollectPads *)gst_collect_pads_new();
  gst_collect_pads_set_function(mux->collect, GST_DEBUG_FUNCPTR (mpegtsmux_collected), mux);
  gst_collect_pads_set_event_function(mux->collect, GST_DEBUG_FUNCPTR (mpegtsmux_sink_event), mux);
  gst_collect_pads_set_clip_function(mux->collect,
                                     GST_DEBUG_FUNCPTR (mpegtsmux_clip_inc_running_time), mux);

  mux->tsmux = tsmux_new();
  tsmux_set_write_func(mux->tsmux, new_packet_cb, mux);
  mux->pat_interval = 18000;
  mux->pmt_interval = 18000;
  mux->prog_map = NULL;
  mux->alignment = 7;
  mux->out_bitrate = 5000000;
  mux->my_latency = 500000000;
  mux->launch_delay = 1000000000;
  mpegtsmux_reset(mux, 1);
  mux->trace_flags = 0;
  TwcCcDebug_Init(&mux->ccDebug);
  TwcFrameTestData_Init(&mux->ccTestGen);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : plugin_init          (IDA-named plugin_init_0)
 * ADDRESS  : 0x00421f34 .. 0x0042202a   (IDA ea 0x421f34)
 * SOURCE   : mpegtsmux.c:3153
 * SUMMARY  : Register the "twcmpegtsmux" element (rank 256) and create the
 *            "mpegtsmux" debug category.
 * ------------------------------------------------------------------------- */
static gboolean plugin_init(GstPlugin *plugin)
{
  /* mpegtsmux_get_type () is inlined here (0x421f38 .. 0x421f68) */
  if ( !gst_element_register(plugin, "twcmpegtsmux", GST_RANK_PRIMARY,
                             mpegtsmux_get_type()) )
    return FALSE;

  GST_DEBUG_CATEGORY_INIT (mpegtsmux_debug, "mpegtsmux", 0,
      "MPEG Transport Stream muxer");

  return TRUE;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_src_query               (src pad query function)
 * ADDRESS  : 0x0042202c .. 0x004228e4   (IDA ea 0x42202c)
 * SOURCE   : mpegtsmux.c:1219
 * SUMMARY  : LATENCY query: forward to every sink pad's peer, aggregate
 *            min/max, add my_latency and answer live with the totals
 *            ("Calculated total latency : min ... max ...").  Other queries
 *            default.  (The raw flags "local variable allocation has
 *            failed" -- the log-time decompositions are carried verbatim.)
 * ------------------------------------------------------------------------- */
static gboolean mpegtsmux_src_query(GstPad *pad, GstObject *parent,
                                    GstQuery *query)
{
  TwcMpegTsMux *mux = GST_MPEG_TSMUX (parent);
  gboolean any = 0;
  GstIterator *it;
  GValue item = { 0, { 0 } };
  guint64 min_latency = 0, max_latency = (guint64)-1;

  if ( query->type != GST_QUERY_LATENCY )
    return gst_pad_query_default(pad, parent, query);

  it = gst_element_iterate_sink_pads((GstElement *)mux);
  for (;;)
  {
    GstIteratorResult r = gst_iterator_next(it, &item);
    if ( r == GST_ITERATOR_OK )
    {
      GstPad *spad = (GstPad *)g_value_get_object(&item);
      gboolean live;
      guint64 pmin, pmax;
      if ( gst_pad_peer_query(spad, query) != 0 )
      {
        gst_query_parse_latency(query, &live, &pmin, &pmax);
        /* mpegtsmux_src_query :1255 */
        GST_DEBUG_OBJECT (mux,
            "Peer latency for pad %s: min %u:%02u:%02u.%09u"
                        " max %u:%02u:%02u.%09u live %d",
            GST_OBJECT_NAME(spad),
            (unsigned)(pmin / 3600000000000LL),
            (unsigned)(pmin / 60000000000LL % 60),
            (unsigned)(pmin / 1000000000LL % 60),
            (unsigned)(pmin % 1000000000LL),
            (unsigned)(pmax / 3600000000000LL),
            (unsigned)(pmax / 60000000000LL % 60),
            (unsigned)(pmax / 1000000000LL % 60),
            (unsigned)(pmax % 1000000000LL),
            (int)live);
        if ( min_latency < pmin )
          min_latency = pmin;
        if ( max_latency > pmax )
          max_latency = pmax;
        any = 1;
      }
    }
    else if ( r == GST_ITERATOR_RESYNC )
    {
      gst_iterator_resync(it);
      max_latency = (guint64)-1;
      min_latency = 0;
    }
    else if ( r == GST_ITERATOR_ERROR )
    {
      /* mpegtsmux_src_query :1269 */
      GST_ERROR_OBJECT (mux,
          "Error looping sink pads");
      break;
    }
    else
    {
      break;   /* GST_ITERATOR_DONE */
    }
  }
  gst_iterator_free(it);
  if ( any != 0 )
  {
    guint64 lo = mux->my_latency + min_latency;
    guint64 hi;
    if ( ~mux->my_latency <= max_latency )
    {
      hi = (guint64)-1;
      gst_query_set_latency(query, 1, lo, hi);
    }
    else
    {
      hi = max_latency + mux->my_latency;
      gst_query_set_latency(query, 1, lo, hi);
    }
    /* mpegtsmux_src_query :1291 */
    GST_DEBUG_OBJECT (mux,
        "Calculated total latency : min %u:%02u:%02u.%09u"
                    " max %u:%02u:%02u.%09u",
        (unsigned)(lo / 3600000000000LL),
        (unsigned)(lo / 60000000000LL % 60),
        (unsigned)(lo / 1000000000LL % 60),
        (unsigned)(lo % 1000000000LL),
        (unsigned)(hi / 3600000000000LL),
        (unsigned)(hi / 60000000000LL % 60),
        (unsigned)(hi / 1000000000LL % 60),
        (unsigned)(hi % 1000000000LL));
  }
  return any;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_src_event              (src pad event function)
 * ADDRESS  : 0x004228e4 .. 0x004229d0   (IDA ea 0x4228e4)
 * SOURCE   : mpegtsmux.c:1193
 * SUMMARY  : Remember the downstream latency (GST_EVENT_LATENCY is parsed
 *            into mux->latency) and default the event onward.
 * ------------------------------------------------------------------------- */
static gboolean mpegtsmux_src_event(GstPad *pad, GstObject *parent,
                                    GstEvent *event)
{
  TwcMpegTsMux *mux = GST_MPEG_TSMUX (gst_pad_get_parent (pad));
  gboolean ret;

  if ( event->type == GST_EVENT_LATENCY )
  {
    /* GStreamer 1.0.7: gst_event_parse_latency (event, GstClockTime *latency)
     * -- the one out pointer the binary passes is &mux->latency (+656) */
    gst_event_parse_latency(event, &mux->latency);
  }
  ret = gst_pad_event_default(pad, parent, event);
  gst_object_unref((GstObject *)mux);
  return ret;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_change_state           (GstElement vfunc)
 * ADDRESS  : 0x004229d0 .. 0x00422b3c   (IDA ea 0x4229d0)
 * SOURCE   : mpegtsmux.c:3104
 * SUMMARY  : READY->PAUSED starts the collectpads; PAUSED->READY stops them
 *            and resets the muxer; everything else chains to the parent.
 * ------------------------------------------------------------------------- */
static GstStateChangeReturn mpegtsmux_change_state(GstElement *element,
                                                   GstStateChange transition)
{
  TwcMpegTsMux *mux = GST_MPEG_TSMUX (element);
  GstElementClass *parent = GST_ELEMENT_CLASS (parent_class);

  if ( transition == GST_STATE_CHANGE_READY_TO_PAUSED )
  {
    gst_collect_pads_start(mux->collect);
    return parent->change_state(element, transition);
  }
  else if ( transition == GST_STATE_CHANGE_PAUSED_TO_READY )
  {
    GstStateChangeReturn ret;
    gst_collect_pads_stop(mux->collect);
    ret = parent->change_state(element, transition);
    mpegtsmux_reset(mux, 1);
    return ret;
  }
  else
  {
    return parent->change_state(element, transition);
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_release_pad            (GstElement vfunc)
 * ADDRESS  : 0x00422b3c .. 0x00422c58   (IDA ea 0x422b3c)
 * SOURCE   : mpegtsmux.c:2942
 * SUMMARY  : Remove the pad from collectpads and the element ("Pad %p being
 *            released" at LOG level 5).
 * ------------------------------------------------------------------------- */
static void mpegtsmux_release_pad(GstElement *element, GstPad *pad)
{
  TwcMpegTsMux *mux = GST_MPEG_TSMUX (element);

  /* mpegtsmux_release_pad :2946 */
  GST_DEBUG_OBJECT (mux,
      "Pad %p being released",
      pad);
  if ( mux->collect != NULL )
    gst_collect_pads_remove_pad(mux->collect, pad);
  gst_element_remove_pad(element, pad);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_request_new_pad        (GstElement vfunc)
 * ADDRESS  : 0x00422c58 .. 0x004232da   (IDA ea 0x422c58)
 * SOURCE   : mpegtsmux.c:2856
 * SUMMARY  : Create a "sink_%d" (elementary) or "dpi_%d" (SCTE-35) request
 *            pad.  sink_%d: optional explicit PID ("sink_<pid>" names, with
 *            duplicate-PID rejection "Duplicate PID requested"), otherwise
 *            tsmux_get_new_pid(); the pad's MpegTsPadData is primed
 *            (in_bufs_needed 2 for DPI pads / 1 + is_dpi_dupe for the second
 *            DPI pad).  dpi_%d parses the PID out of the pad name.
 *            Failures post an element error ("Internal data stream error." /
 *            "Could not add pad to element" / "Could not add pad to
 *            collectpads") at the recovered message sites c:2921/2927/2935.
 * ------------------------------------------------------------------------- */
static GstPad *mpegtsmux_request_new_pad(GstElement *element,
                                         GstPadTemplate *templ,
                                         const gchar *name, const GstCaps *caps)
{
  TwcMpegTsMux *mux = GST_MPEG_TSMUX (element);
  GstPad *pad;
  MpegTsPadData *pad_data;
  gint pid = -1;
  gboolean is_dpi = (strcmp(templ->name_template, "dpi_%d") == 0);

  if ( is_dpi )
  {
    gboolean named;
    if ( name != NULL && sscanf(name, "dpi_%d", &pid) == 1 )
      named = pid > 0;
    else
    {
      pid = 0;
      named = 0;
    }
    {
      gchar *pname = g_strdup_printf("dpi_%d", pid);
      pad = gst_pad_new_from_template(templ, pname);
      g_free(pname);
    }
    pad_data = (MpegTsPadData *)gst_collect_pads_add_pad(mux->collect, pad,
                    sizeof(MpegTsPadData),
                    (GstCollectDataDestroyNotify) mpegtsmux_pad_reset, 0);
    if ( pad_data == NULL )
      goto pad_failure;
    gst_collect_pads_set_waiting(mux->collect, (GstCollectData *)pad_data, 0);
    pad_data->is_dpi = 1;              /* (raw: v11[41] = 1) */
    pad_data->is_dpi_dupe = named;     /* (raw: v11[40] = v7 -- an explicitly
                                        * named dpi_<pid> pad is the dual-DPI
                                        * duplicate) */
  }
  else
  {
    gchar *pname;
    if ( name == NULL || sscanf(name, "sink_%d", &pid) != 1 )
    {
      pid = (guint16)tsmux_get_new_pid(mux->tsmux);
    }
    else if ( tsmux_find_stream(mux->tsmux, pid) != NULL )
    {
      /* duplicate PID request -> element error at c:2921 */
      GST_ELEMENT_ERROR (element, STREAM, MUX, ("Duplicate PID requested"),
          (NULL));
      return NULL;
    }
    pname = g_strdup_printf("sink_%d", pid);
    pad = gst_pad_new_from_template(templ, pname);
    g_free(pname);
    pad_data = (MpegTsPadData *)gst_collect_pads_add_pad(mux->collect, pad,
                    sizeof(MpegTsPadData),
                    (GstCollectDataDestroyNotify) mpegtsmux_pad_reset, 1);
    if ( pad_data == NULL )
      goto pad_failure;
    pad_data->in_bufs_needed = 1;
  }

  /* shared per-pad state init (raw LABEL_12) */
  pad_data->pid = 0;
  pad_data->prog_id = -1;
  if ( pad_data->free_func != NULL )
    pad_data->free_func(pad_data->prepare_data);
  pad_data->prepare_data = NULL;
  pad_data->prepare_func = NULL;
  pad_data->free_func = NULL;
  if ( pad_data->codec_data != NULL )
    gst_mini_object_replace((GstMiniObject **)&pad_data->codec_data, NULL);
  pad_data->stream = NULL;
  pad_data->prog = NULL;
  pad_data->in_bufs_needed = 1;
  pad_data->pid = pid;

  if ( gst_element_add_pad(element, pad) == 0 )
  {
    /* "Could not add pad to element" error at c:2927 */
    GST_ELEMENT_ERROR (element, STREAM, FAILED,
        ("Internal data stream error."), ("Could not add pad to element"));
    gst_collect_pads_remove_pad(mux->collect, pad);
    gst_object_unref((GstObject *)pad);
    return NULL;
  }
  return pad;

pad_failure:
  {
    /* "Could not add pad to collectpads" error at c:2935 */
    GST_ELEMENT_ERROR (element, STREAM, FAILED,
        ("Internal data stream error."), ("Could not add pad to collectpads"));
    gst_object_unref((GstObject *)pad);
    return NULL;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_dispose
 * ADDRESS  : 0x004232dc .. 0x00423404   (IDA ea 0x4232dc)
 * SOURCE   : mpegtsmux.c:434
 * SUMMARY  : Reset (no realloc), unref collectpads, free prog_map, chain to
 *            the GObject dispose.
 * ------------------------------------------------------------------------- */
static void mpegtsmux_dispose(GObject *object)
{
  TwcMpegTsMux *mux = GST_MPEG_TSMUX (object);
  GObjectClass *parent;

  mpegtsmux_reset(mux, 0);
  if ( mux->collect != NULL )
  {
    gst_object_unref((GstObject *)mux->collect);
    mux->collect = NULL;
  }
  if ( mux->prog_map != NULL )
  {
    gst_structure_free(mux->prog_map);
    mux->prog_map = NULL;
  }
  parent = G_OBJECT_CLASS (parent_class);
  if ( parent->dispose != NULL )
    parent->dispose(object);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : gst_mpegtsmux_get_property
 * ADDRESS  : 0x00423404 .. 0x0042361a   (IDA ea 0x423404)
 * SOURCE   : mpegtsmux.c:721
 * SUMMARY  : Property reads per the contract (invalid-id warning c:764).
 * ------------------------------------------------------------------------- */
static void gst_mpegtsmux_get_property(GObject *object, guint prop_id,
                                       GValue *value, GParamSpec *pspec)
{
  TwcMpegTsMux *mux = GST_MPEG_TSMUX (object);

  switch ( prop_id )
  {
    case 1:  gst_value_set_structure(value, mux->prog_map); return;
    case 2:  g_value_set_uint(value, mux->pat_interval); return;
    case 3:  g_value_set_uint(value, mux->pmt_interval); return;
    case 4:  g_value_set_int(value, mux->alignment); return;
    case 5:  g_value_set_string(value, mux->dpi_pids.dpi_pids_string); return;
    case 6:  g_value_set_uint(value, mux->out_bitrate); return;
    case 8:  g_value_set_uint64(value, mux->my_latency); return;
    case 9:  g_value_set_uint64(value, mux->launch_delay); return;
    case 10: g_value_set_boolean(value, mux->flush_behind); return;
    case 11: g_value_set_boolean(value, mux->dpi_immediate); return;
    case 12: g_value_set_int(value, mux->dpi_duration); return;
    case 13: g_value_set_boolean(value, mux->do_dual_dpi); return;
    default:
      g_log(0, 16,
            "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
            "../I2jGstLib/mpegtsmux/mpegtsmux.c:764",
            "property", prop_id, pspec->name,
            g_type_name(G_TYPE_FROM_INSTANCE(pspec)),
            g_type_name(G_TYPE_FROM_INSTANCE(object)));
      break;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : gst_mpegtsmux_set_property
 * ADDRESS  : 0x0042361c .. 0x00424017   (IDA ea 0x42361c)
 * SOURCE   : mpegtsmux.c:634
 * SUMMARY  : Property writes; "debug-str" console (command split at spaces):
 *              dump        the 12-line TS Mux stats block + per-PID pending
 *                          frames / vbv / tb levels
 *              history <n> per-video-PID PES history table
 *                          ("ID DTS Type PTS Len Txlen VBV Late")
 *              trace <hex> <ix>  set trace_flags and the per-stream trace
 *                          flags of the ix'th video stream
 *              ratetrc <pid>     trace send credits for one PID
 *            (invalid-id warning c:715).  "dpi-pids" is parsed into
 *            dpi_num_pids + dpi_pids[8] ("%d,%d,...").
 * ------------------------------------------------------------------------- */
static void gst_mpegtsmux_set_property(GObject *object, guint prop_id,
                                       const GValue *value, GParamSpec *pspec)
{
  TwcMpegTsMux *mux = GST_MPEG_TSMUX (object);

  switch ( prop_id )
  {
    case 1:
      if ( mux->prog_map != NULL )
        gst_structure_free(mux->prog_map);
      mux->prog_map = gst_value_get_structure(value) != NULL
                    ? gst_structure_copy(gst_value_get_structure(value))
                    : NULL;
      break;
    case 2:
      mux->pat_interval = g_value_get_uint(value);
      if ( mux->tsmux != NULL )
        tsmux_set_pat_interval(mux->tsmux, mux->pat_interval);
      break;
    case 3:
      mux->pmt_interval = g_value_get_uint(value);
      {
        /* push the new interval to every program's PMT */
        GSList *l = mux->collect->data;
        for ( ; l != NULL; l = l->next )
          tsmux_set_pmt_interval(((MpegTsPadData *)l->data)->prog,
                                 mux->pmt_interval);
      }
      break;
    case 4:
      mux->alignment = g_value_get_int(value);
      break;
    case 5:
      if ( mux->dpi_pids.dpi_pids_string != NULL )
        g_free(mux->dpi_pids.dpi_pids_string);
      mux->dpi_pids.dpi_pids_string = g_value_dup_string(value);
      mux->dpi_pids.dpi_num_pids = 0;
      if ( mux->dpi_pids.dpi_pids_string != NULL )
        mux->dpi_pids.dpi_num_pids = sscanf(
            mux->dpi_pids.dpi_pids_string, "%d,%d,%d,%d,%d,%d,%d,%d",
            &mux->dpi_pids.dpi_pids[0], &mux->dpi_pids.dpi_pids[1],
            &mux->dpi_pids.dpi_pids[2], &mux->dpi_pids.dpi_pids[3],
            &mux->dpi_pids.dpi_pids[4], &mux->dpi_pids.dpi_pids[5],
            &mux->dpi_pids.dpi_pids[6], &mux->dpi_pids.dpi_pids[7]);
      break;
    case 6:
      mux->out_bitrate = g_value_get_uint(value);
      break;
    case 7:
    {
      const gchar *cmd0 = g_value_get_string(value);
      gchar *cmd = g_strdup(cmd0);
      gchar *arg = cmd;
      while ( *arg != 0 && *arg != ' ' )
        ++arg;
      *arg++ = 0;
      if ( strcmp(cmd, "dump") == 0 )
      {
        GSList *l;
        g_printerr("TS Mux\n"
                   "out_bitrate:     %d\n"
                   "tot_pkts:        %d\n"
                   "null_pkts:       %d\n"
                   "dpi_in:          %d\n"
                   "dpi_out:         %d\n"
                   "in_waits:        %d\n"
                   "out_lates:       %d\n"
                   "vbv_lates:       %d\n"
                   "max_vid_burst:   %d\n"
                   "vid_fixed_oh:    %d bps\n"
                   "vid_variable_oh: %3.1f%%\n",
                   mux->out_bitrate,
                   mux->tot_pkts,
                   mux->null_pkts,
                   mux->dpi_in,
                   mux->dpi_out,
                   mux->in_waits,
                   mux->out_lates,
                   mux->vbv_lates,
                   max_vid_burst,
                   vid_fixed_overhead,
                   (double)vid_variable_overhead / 10.0);
        mux->vbv_lates = mux->out_lates = mux->in_waits = mux->dpi_out = 0;
        mux->dpi_in = mux->null_pkts = mux->tot_pkts = 0;
        for ( l = mux->collect->data; l != NULL; l = l->next )
        {
          MpegTsPadData *pad_data = (MpegTsPadData *)l->data;
          if ( pad_data->is_dpi != 0 )
          {
            if ( mux->dpi_pids.dpi_pids_string != 0 )
              g_printerr("DPI PIDs: %s\n",
                         mux->dpi_pids.dpi_pids_string);
          }
          else
          {
            g_printerr("PID %d\n"
                       "Pending Frames:      %d\n"
                       "Pending Frames max:  %d\n"
                       "vbv_lev:             %d\n"
                       "tb_lev:              %d\n",
                       pad_data->pid,
                       (pad_data->pesh_add_ix - pad_data->pesh_rmv_ix + 64)
                           % 64,
                       pad_data->pesh_max,
                       pad_data->vbv_lev,
                       pad_data->tb_lev);
            pad_data->pesh_max = 0;
          }
        }
      }
      else if ( g_str_has_prefix(cmd, "history") != 0 )
      {
        int count = 0;
        GSList *l;
        sscanf(arg, "%d", &count);
        for ( l = mux->collect->data; l != NULL; l = l->next )
        {
          MpegTsPadData *pad_data = (MpegTsPadData *)l->data;
          if ( pad_data->stream != NULL && pad_data->is_dpi == 0 )
          {
            int ix, stop;
            gint64 vbv_run = 0;
            g_printerr("----------------------------- PID %d "
                       "---------------------------\n", pad_data->pid);
            g_printerr("now:                 %lld\n",
                       mux->out_ts / 1000000);
            g_printerr("Pending Frames:      %d\n",
                       (pad_data->pesh_add_ix - pad_data->pesh_rmv_ix + 64)
                           % 64);
            g_printerr("Pending Frames max:  %d\n", pad_data->pesh_max);
            g_printerr("vbv/tb level:        %d:%d\n",
                       pad_data->vbv_lev, pad_data->tb_lev);
            g_printerr("late:                %d\n", pad_data->late);
            g_printerr("add:cur:rmv ix       %d:%d:%d\n",
                       pad_data->pesh_add_ix, pad_data->pesh_cur_ix,
                       pad_data->pesh_rmv_ix);
            pad_data->pesh_max = 0;
            ix = pad_data->pesh_rmv_ix;
            stop = (count != 0) ? pad_data->pesh_rmv_ix
                                : pad_data->pesh_add_ix;
            g_printerr("ID        DTS Type        PTS      Len    Txlen"
                       "        VBV  Late\n");
            for (;;)
            {
              MpegTsPesHist *h = &pad_data->pesh[ix];
              char type_ch;
              vbv_run += h->txlen;
              if ( pad_data->stream->is_video_stream != 0 )
                type_ch = (h->type == 1) ? 'I' : ((h->type == 2) ? 'P' : 'B');
              else
                type_ch = '-';
              g_printerr("%2d %10d    %c %10d %8d %8d %10d  %d\n",
                         ix,
                         (int)(h->dts / 1000000),
                         type_ch,
                         (int)(h->pts / 1000000),
                         h->len, h->txlen,
                         (int)vbv_run,
                         h->late);
              if ( ++ix == 64 )
                ix = 0;
              if ( stop == ix )
                break;
            }
          }
        }
      }
      else if ( g_str_has_prefix(cmd, "trace") != 0 )
      {
        int which = 0;
        GSList *l;
        sscanf(arg, "%x %d", &mux->trace_flags, &which);
        l = mux->cp_sorted;
        {
          int n = 0;
          while ( l != NULL )
          {
            MpegTsPadData *pad_data = (MpegTsPadData *)l->data;
            if ( pad_data->stream->is_video_stream != 0 )
            {
              if ( which == n )
              {
                pad_data->stream->trace_flags =
                    (int)(guint16)(mux->trace_flags >> 16);
                break;
              }
              ++n;
            }
            l = l->next;
          }
        }
      }
      else if ( strcmp(cmd, "ratetrc") == 0 )
      {
        sscanf(arg, "%d", &rate_trace_pid);
      }
      else
      {
        g_printerr("Unknown cmd\n");
      }
      g_free(cmd);
      break;
    }
    case 8:
      mux->my_latency = g_value_get_uint64(value);
      break;
    case 9:
      mux->launch_delay = g_value_get_uint64(value);
      break;
    case 10:
      mux->flush_behind = g_value_get_boolean(value);
      break;
    case 11:
      mux->dpi_immediate = g_value_get_boolean(value);
      break;
    case 12:
      mux->dpi_duration = g_value_get_int(value);
      break;
    case 13:
      mux->do_dual_dpi = g_value_get_boolean(value);
      break;
    default:
      g_log(0, 16,
            "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
            "../I2jGstLib/mpegtsmux/mpegtsmux.c:715",
            "property", prop_id, pspec->name,
            g_type_name(G_TYPE_FROM_INSTANCE(pspec)),
            g_type_name(G_TYPE_FROM_INSTANCE(object)));
      break;
  }
}
/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_sink_event             (collectpads event function)
 * ADDRESS  : 0x00424018 .. 0x004241dd   (IDA ea 0x424018)
 * SOURCE   : mpegtsmux.c:1136
 * SUMMARY  : On GST_EVENT_CAPS per pad, refresh the pad's TsMuxStream from
 *            the caps structure (mpegtsmux_update_stream, log site c:832)
 *            and mark every program's PMT changed (so the new descriptors
 *            are re-emitted).  Default the event onward.
 * ------------------------------------------------------------------------- */
static gboolean mpegtsmux_sink_event(GstCollectPads *pads, GstCollectData *data,
                                     GstEvent *event, gpointer user_data)
{
  TwcMpegTsMux *mux = GST_MPEG_TSMUX (user_data);

  if ( event->type == GST_EVENT_CAPS )
  {
    GstCaps *caps;
    gst_event_parse_caps(event, &caps);
    {
      MpegTsPadData *pad_data = (MpegTsPadData *)data;
      if ( pad_data->stream != NULL && caps != NULL )
      {
        GstStructure *s;
        /* mpegtsmux_update_stream :832 */
        GST_DEBUG_OBJECT (data->pad,
            "Updating stream with PID 0x%04x for caps %p",
            pad_data->pid,
            caps);
        s = gst_caps_get_structure(caps, 0);
        if ( s != NULL )
          mpegtsmux_update_stream_common(&pad_data->stream, s);
        else
          g_return_if_fail_warning(0, "mpegtsmux_update_stream", "s != NULL");
      }
    }
    /* every program must re-emit its PMT (raw: pmt_changed = 1 at +4404) */
    {
      int i;
      for ( i = 0; i != 32; ++i )
        if ( mux->programs[i] != NULL )
          mux->programs[i]->pmt_changed = 1;
    }
  }
  return gst_collect_pads_event_default(pads, data, event, 0);
}

#if I2J_V615
/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_fix_aud_timestamps      (6.15.1 only, static inline)
 * ADDRESS  : inlined into mpegtsmux_collected 0x424af4 (6.15.1): body
 *            0x4279c1..0x427f5c, out-of-line pieces 0x428587..0x42868f and
 *            0x4293f0; reached from 0x424c46 (stream_id == 0xBD).
 * SOURCE   : mpegtsmux.c:2231 (DWARF inline subprogram, params self,
 *            pad_data, buf; locals p, wk, i, map, oneAc3FrameNs,
 *            onePtsTickNs, found_ph, p_SCTE20, MaxOffPtsNum, current_offset,
 *            last_pts, off_pts_cnt, last_offset, sync_threshod, frame_code).
 *            Line rows 2248..2350.
 * SUMMARY  : The audio twin of the video fixtimestamps: for AC-3 buffers it
 *            replaces the input PTS by last PTS + one AC-3 frame (32 ms,
 *            1536 samples at 48 kHz) while the input stays within one frame
 *            of that, and resynchronises to the input PTS once the input
 *            has been consistently off (same offset within +-1 90 kHz tick)
 *            for 15 frames.  State lives in the 6.15.1 MpegTsPadData
 *            members last_pts_aud / off_pts_cnt_aud / last_offset_aud /
 *            aud_frame_cnt.  trace_flags 0x100 / 0x200 enable the "Audio PTS
 *            Error" / "Audio Use local PTS" prints (every 32nd frame);
 *            "Audio Sync PTS to the input" is always printed.  For
 *            frmsizecod 12 (96 kbit/s) after the first 100 frames the
 *            in-lock window is two frames (64 ms).
 * NOTES    : the locals p, wk, i, found_ph and p_SCTE20 (copied from
 *            mpegtsmux_fix_timestamps) have no code in the binary and are
 *            left out; oneAc3FrameNs / onePtsTickNs / MaxOffPtsNum are folded
 *            constants.  INFERRED: MaxOffPtsNum = 15 used as "< MaxOffPtsNum"
 *            (binary: cmpl $0xe / jg), the exact source form of the
 *            threshold and window tests.
 * ------------------------------------------------------------------------- */
static void
mpegtsmux_fix_aud_timestamps(TwcMpegTsMux *self, MpegTsPadData *pad_data,
                             GstBuffer *buf)
{
  const gint64 oneAc3FrameNs = 32000000;   /* 0x1e84800 */
  const gint64 onePtsTickNs = 11111;       /* 1/90 kHz */
  const int MaxOffPtsNum = 15;
  GstMapInfo map;
  guint frame_code;
  gint64 last_pts;
  int off_pts_cnt;
  gint64 last_offset;
  gint64 current_offset;
  gint64 abs_offset;
  gint64 sync_threshod;

  gst_buffer_map(buf, &map, GST_MAP_READ);
  /* 0x4279e3: (p[0] << 8 | p[1]) == 0x0b77, the AC-3 syncword */
  if ( ((map.data[0] << 8) | map.data[1]) != 0x0B77 )
  {
    g_printerr("Audio tsmux fixtimestamps: didn't find AC3 sync bytes\n");
    gst_buffer_unmap(buf, &map);
    return;
  }
  frame_code = map.data[4] & 0x3F;          /* frmsizecod */
  pad_data->aud_frame_cnt = pad_data->aud_frame_cnt + 1;
  last_pts = pad_data->last_pts_aud;
  off_pts_cnt = pad_data->off_pts_cnt_aud;
  last_offset = pad_data->last_offset_aud;
  current_offset = (gint64)buf->pts - oneAc3FrameNs - last_pts;
  abs_offset = current_offset < 0 ? -current_offset : current_offset;

  if ( (self->trace_flags & 0x100) != 0
    && (pad_data->aud_frame_cnt & 0x1F) == 0
    && abs_offset > onePtsTickNs )
    g_printerr("Audio PTS Error: frame_code=0x%2x offset=%lld "
               "Last offset=%lld from=%llu to=%llu off_pts_cnt=%d\n",
               frame_code, current_offset, last_offset,
               (guint64)last_pts, (guint64)buf->pts, off_pts_cnt);

  if ( off_pts_cnt < MaxOffPtsNum && last_pts != 0 )
  {
    if ( (self->trace_flags & 0x200) != 0
      && (pad_data->aud_frame_cnt & 0x1F) == 0 )
      g_printerr("Audio Use local PTS: frame_code=0x%2x offset=%lld "
                 "input=%llu, local=%llu\n",
                 frame_code, current_offset, (guint64)buf->pts,
                 (guint64)(last_pts + oneAc3FrameNs));
    buf->pts = (GstClockTime)(last_pts + oneAc3FrameNs);
  }
  else
  {
    g_printerr("Audio Sync PTS to the input: frame_code=0x%2x offset=%lld, "
               "current=%llu, new=%llu\n",
               frame_code, current_offset,
               (guint64)(last_pts + oneAc3FrameNs), (guint64)buf->pts);
  }

  /* 0x427ec1 / 0x428611: cmpl $0xc,frame_code; cmpl $0x64,aud_frame_cnt
   * (unsigned, jbe) -> 0x3d09000 else 0x1e84800 */
  if ( frame_code == 12 && pad_data->aud_frame_cnt > 100 )
    sync_threshod = 2 * oneAc3FrameNs;
  else
    sync_threshod = oneAc3FrameNs;
  /* 0x427ed6..0x427f1a: in lock (|offset| <= threshold) or the offset moved
   * by more than one tick -> restart the count */
  if ( abs_offset <= sync_threshod
    || (guint64)(current_offset - last_offset + (onePtsTickNs - 1))
         > (guint64)(2 * (onePtsTickNs - 1)) )
    off_pts_cnt = 0;
  else
    off_pts_cnt = off_pts_cnt + 1;
  pad_data->last_offset_aud = current_offset;
  pad_data->last_pts_aud = (gint64)buf->pts;
  pad_data->off_pts_cnt_aud = off_pts_cnt;
  gst_buffer_unmap(buf, &map);
}
#endif /* I2J_V615 */

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_collected              (collectpads collected func)
 * ADDRESS  : 0x004241e0 .. 0x004282c6   (IDA ea 0x4241e0)
 * SOURCE   : mpegtsmux.c:2409
 * SUMMARY  : The mux scheduler.  First call (mux->first) runs
 *            mpegtsmux_create_streams: builds the TsMuxStream per pad from
 *            its caps (caps-name -> TSMUX_ST_* mapping recovered at
 *            c:863..983), creates the TsMuxProgram per program number (via
 *            the "prog-map" structure; negative map values mean the stream
 *            goes to a second program for the downconvert copy), sets the
 *            PCR stream per program, and pushes the video/mpegts caps +
 *            segment downstream (mpegtsmux_prepare_srcpad log site c:3099).
 *            Steady state: pop queued buffers per pad (fixtimestamps for
 *            video: picture-header PTS repair + T35 "GA94" caption patch
 *            from the TwcCcQueue consumer), feed tsmux_stream_add_data, then
 *            run the output loop -- DPI splice packets first (two slots),
 *            then one audio packet per round-robin step and one video
 *            packet per step, with per-stream tx_interval/tx_credit burst
 *            shaping (max_aud_burst / max_vid_burst), PES aging
 *            (mpegtsmux_pesh_age) and optional flush_behind draining --
 *            padding with NULL packets when nothing is due.  Collect wait
 *            accounting logs "Waited %d ms to collect" (trace_flags bit 4).
 * NOTES    : this function is the compiler merge of the recovered helpers
 *            mpegtsmux_create_streams (c:1022..1127), _create_stream (c:863),
 *            _handle_dpi_packet (c:1416..1477), _format_dpi_packet (c:1647),
 *            _fixtimestamps and _prepare_srcpad (c:3099).  The body keeps
 *            the decompiler's temporaries in the byte-level picture-header
 *            and T35 record editing (semantics not fully certain there);
 *            the named anchors carry the DWARF fields.  The
 *            gst_util_uint64_scale calls use the real 3-argument form (raw
 *            renders each 64-bit argument as two ints).
 * ------------------------------------------------------------------------- */
static GstFlowReturn mpegtsmux_collected(GstCollectPads *pads,
                                         gpointer user_data)
{
  TwcMpegTsMux *mux = (TwcMpegTsMux *)user_data;

  /* mpegtsmux_collected :2418 */
  GST_DEBUG_OBJECT (user_data,
      "Pads collected");

  /* collect-wait accounting */
  if ( mux->last_collect_ticks != 0 )
  {
    gint64 waited = TwcShm_TicksToMs(
        TwcShm_GetTicks().QuadPart - mux->last_collect_ticks);
    if ( waited > 2 )
    {
      ++mux->in_waits;
      if ( (mux->trace_flags & 4) != 0 )
        g_printerr("Waited %d ms to collect\n", (int)waited);
    }
  }

  if ( mux->first != 0 )
  {
    GSList *l;
    GSList *dupe_pads = NULL;      /* dual-DPI copies, re-mapped after loop */

    /* ============ mpegtsmux_create_streams (inlined) ================== */
    for ( l = mux->collect->data; l != NULL; l = l->next )
    {
      MpegTsPadData *pad_data = (MpegTsPadData *)l->data;
      gint prog_id;

      if ( pad_data->is_dpi != 0 )
      {
        g_print("mpegtsmux_create_streams is_dpi prog_id=%d is_dpi_dupe=%d\n",
                pad_data->prog_id, pad_data->is_dpi_dupe);
        if ( pad_data->is_dpi_dupe != 0 )
          dupe_pads = g_slist_prepend(dupe_pads, pad_data);
        continue;
      }

      /* ---- program number resolution (via the prog-map structure) ---- */
      prog_id = pad_data->prog_id;
      if ( prog_id == -1 )
      {
        const gchar *pad_name = GST_OBJECT_NAME(pad_data->collect.pad);
        if ( mux->prog_map != NULL
          && gst_structure_has_field(mux->prog_map, pad_name) != 0 )
        {
          gint v = 0;
          gboolean neg = 0;
          if ( gst_structure_get_int(mux->prog_map, pad_name, &v) != 0 )
          {
            if ( v < 0 )
            {
              v = -v;
              neg = 1;               /* stream also feeds a second program */
            }
            if ( v > 0x1F )
            {
              /* mpegtsmux_create_streams :1037 */
              GST_DEBUG_OBJECT (user_data,
                  "Program number %d associate with pad %s out of range "
                    "(max = %d); DEFAULT_PROGRAM = %d is used instead",
                  v,
                  pad_name,
                  32,
                  0);
              v = 0;
            }
            pad_data->prog_id = v;
            if ( neg )
              dupe_pads = g_slist_prepend(dupe_pads, pad_data);
          }
          else
          {
            /* TWC: posted as GST_MESSAGE_WARNING (upstream: ERROR) */
            GST_ELEMENT_WARNING (mux, STREAM, MUX,
                ("Reading program map failed. Assuming default"), (NULL));
            pad_data->prog_id = 0;
          }
        }
        else
        {
          pad_data->prog_id = 0;
        }
      }

      /* ---- per-program TsMuxProgram creation ------------------------- */
      pad_data->prog = mux->programs[pad_data->prog_id];
      if ( pad_data->prog == NULL )
      {
        TsMuxProgram *prog = tsmux_program_new(mux->tsmux);
        pad_data->prog = prog;
        if ( prog == NULL )
        {
          GST_ELEMENT_ERROR (mux, STREAM, MUX,
              ("Could not create new program"), (NULL));
          return GST_FLOW_ERROR;
        }
        prog->dpi_pids = &mux->dpi_pids;
        tsmux_set_pmt_interval(prog, mux->pmt_interval);
        mux->programs[pad_data->prog_id] = prog;
        prog->pgm_number = (guint16)pad_data->prog_id;
        /* dual-DPI: program 1 shifts its DPI output PIDs by +10 */
        prog->dpi_out_pid_adjustment =
            (mux->do_dual_dpi != 0 && pad_data->prog_id == 1) ? 10 : 0;
        g_print("do_dual_dpi=%d nb_programs=%d prog %d "
                "dpi_out_pid_adjustment=%d\n",
                mux->do_dual_dpi,
                mux->tsmux->nb_programs,
                pad_data->prog_id,
                prog->dpi_out_pid_adjustment);
      }

      /* ---- per-pad TsMuxStream creation (create_stream, c:863) -------- */
      if ( pad_data->stream != NULL || pad_data->is_dpi != 0 )
        continue;
      {
        GstCaps *caps = gst_pad_get_current_caps(pad_data->collect.pad);
        const gchar *cname;
        GstStructure *s;
        GstBuffer *codec_data = NULL;
        TsMuxStreamType stype;
        gboolean also_in_dupe_prog = 0;

        if ( caps == NULL )
          goto not_negotiated;
        /* mpegtsmux_create_stream :863 */
        GST_DEBUG_OBJECT (pad_data->collect.pad,
            "Creating stream with PID 0x%04x for caps %p",
            pad_data->pid,
            caps);
        s = gst_caps_get_structure(caps, 0);
        if ( s == NULL )
        {
          g_return_if_fail_warning(0, "mpegtsmux_create_stream", "s != NULL");
          gst_mini_object_unref((GstMiniObject *)caps);
          goto stream_error;
        }
        cname = gst_structure_get_name(s);
        if ( gst_structure_get_value(s, "codec_data") != NULL )
          codec_data = g_value_get_boxed(gst_structure_get_value(s,
                                                                "codec_data"));
        pad_data->vbv_max = 2592;               /* SD default */

        if ( strcmp(cname, "video/x-dirac") == 0 )
          stype = TSMUX_ST_VIDEO_DIRAC;
        else if ( strcmp(cname, "twc/dpi") == 0 )
          stype = TSMUX_ST_TWC_DPI;
        else if ( strcmp(cname, "audio/x-ac3") == 0 )
          stype = TSMUX_ST_PS_AUDIO_AC3;
        else if ( strcmp(cname, "audio/x-dts") == 0 )
          stype = TSMUX_ST_PS_AUDIO_DTS;
        else if ( strcmp(cname, "audio/x-lpcm") == 0 )
          stype = TSMUX_ST_PS_AUDIO_LPCM;
        else if ( strcmp(cname, "video/x-h264") == 0 )
          stype = TSMUX_ST_VIDEO_H264;
        else if ( strcmp(cname, "audio/mpeg") == 0 )
        {
          /* mpegversion selects the audio stream type; AAC keeps codec_data
           * and gets the LATM/ADTS prepare hook */
          gint ver = 0;
          if ( gst_structure_get_int(s, "mpegversion", &ver) == 0 )
          {
            /* mpegtsmux_create_stream :892 */
            GST_ERROR_OBJECT (pad_data->collect.pad,
                "caps missing mpegversion");
            goto not_negotiated;
          }
          switch ( ver )
          {
            case 1: stype = TSMUX_ST_AUDIO_MPEG1; break;
            case 2: stype = TSMUX_ST_AUDIO_MPEG2; break;
            case 4:
              if ( codec_data != NULL )
              {
                /* mpegtsmux_create_stream :909 */
                GST_DEBUG_OBJECT (pad_data->collect.pad,
                    "we have additional codec data (%u bytes)",
                    gst_buffer_get_size(codec_data));
                pad_data->codec_data =
                    (GstBuffer *)gst_mini_object_ref(
                        (GstMiniObject *)codec_data);
                pad_data->prepare_func = mpegtsmux_prepare_aac;
                stype = TSMUX_ST_AUDIO_AAC;
              }
              else
              {
                pad_data->codec_data = NULL;
                stype = TSMUX_ST_AUDIO_AAC;
              }
              break;
            default:
              /* mpegtsmux_create_stream :918 */
              GST_WARNING_OBJECT (pad_data->collect.pad,
                  "unsupported mpegversion %d",
                  ver);
              goto not_negotiated;
          }
        }
        else if ( strcmp(cname, "video/mpeg") == 0 )
        {
          gint ver = 0;
          gint height = 0;
          if ( gst_structure_get_int(s, "mpegversion", &ver) == 0 )
          {
            /* mpegtsmux_create_stream :925 */
            GST_ERROR_OBJECT (pad_data->collect.pad,
                "caps missing mpegversion");
            goto not_negotiated;
          }
          switch ( ver )
          {
            case 1: stype = TSMUX_ST_VIDEO_MPEG1; break;
            case 2: stype = TSMUX_ST_VIDEO_MPEG2; break;
            case 4: stype = TSMUX_ST_VIDEO_MPEG4; break;
            default:
              /* mpegtsmux_create_stream :940 */
              GST_WARNING_OBJECT (pad_data->collect.pad,
                  "unsupported mpegversion %d",
                  ver);
              goto not_negotiated;
          }
          /* HD (height >= 501) gets a much larger VBV budget */
          gst_structure_get_int(s, "height", &height);
          pad_data->vbv_max = (height < 501) ? 229376 : 1222656;
        }
        else if ( strcmp(cname, "subpicture/x-dvb") == 0 )
        {
          stype = TSMUX_ST_PS_DVB_SUBPICTURE;
        }
        else if ( strcmp(cname, "private/teletext") == 0 )
        {
          pad_data->prepare_func = mpegtsmux_prepare_teletext;
          stype = TSMUX_ST_PS_TELETEXT;
        }
        else
        {
          /* mpegtsmux_create_stream :965 */
          GST_DEBUG_OBJECT (pad_data->collect.pad,
              "Failed to determine stream type");
          goto not_negotiated;
        }

        pad_data->stream = tsmux_create_stream(mux->tsmux, stype,
                                               (guint16)pad_data->pid);
        if ( pad_data->stream == NULL )
        {
          gst_mini_object_unref((GstMiniObject *)caps);
          goto stream_error;
        }
        mpegtsmux_update_stream_common(&pad_data->stream, s);
        tsmux_stream_set_buffer_release_func(pad_data->stream,
                                             release_buffer_cb);
        tsmux_program_add_stream(pad_data->prog, pad_data->stream);
        gst_mini_object_unref((GstMiniObject *)caps);
        (void)also_in_dupe_prog;
      }
      continue;

not_negotiated:
      /* mpegtsmux_create_stream :983 */
      GST_DEBUG_OBJECT (pad_data->collect.pad,
          "Sink pad caps were not set before pushing");
      /* fall through */
stream_error:
      GST_ELEMENT_ERROR (mux, STREAM, MUX,
          ("Could not create handler for stream"), (NULL));
      return GST_FLOW_NOT_NEGOTIATED;
    }

    /* dual-DPI streams are added to the downconvert program as well */
    if ( dupe_pads != NULL )
    {
      GList *pl;     /* TsMux.programs is a GList */
      GSList *dl;
      for ( pl = mux->tsmux->programs; pl != NULL; pl = pl->next )
      {
        TsMuxProgram *prog = (TsMuxProgram *)pl->data;
        for ( dl = dupe_pads; dl != NULL; dl = dl->next )
        {
          MpegTsPadData *pad_data = (MpegTsPadData *)dl->data;
          if ( prog->pgm_number != pad_data->prog_id )
            tsmux_program_add_stream(prog, pad_data->stream);
        }
      }
      g_slist_free(dupe_pads);
    }

    /* ============ mpegtsmux_prepare_srcpad (inlined) ================== */
    {
      GstCaps *out_caps = gst_caps_new_simple(
          "video/mpegts", "systemstream", G_TYPE_BOOLEAN, TRUE,
          "packetsize", G_TYPE_INT, 188, NULL);
      GstSegment seg;
      GstEvent *ev;
      gst_segment_init(&seg, GST_FORMAT_TIME);
      ev = gst_event_new_segment(&seg);
      gst_pad_set_caps(mux->srcpad, out_caps);   /* gstcompat.h inline, expanded at this site */
      gst_mini_object_unref((GstMiniObject *)out_caps);
      if ( gst_pad_push_event(mux->srcpad, ev) == 0 )
        GST_WARNING_OBJECT (user_data,
            "New segment event was not handled downstream");  /* mpegtsdemux_prepare_srcpad :3099 */
    }

    /* build the scheduler lists: video round-robin ring + audio ring */
    if ( mux->cp_sorted != NULL )
      g_slist_free(mux->cp_sorted);
    mux->cp_sorted = NULL;
    mux->cp_needed = 0;
    mux->aud_last = NULL;
    mux->vid_first = NULL;
    mux->aud_n = 0;
    mux->vid_n = 0;
    mux->vid_last = NULL;
    {
      GSList *p;
      MpegTsPadData *aud_prev = NULL, *aud_head = NULL, *vid_prev = NULL, *vid_head = NULL;
      for ( p = mux->collect->data; p != NULL; p = p->next )
      {
        MpegTsPadData *pad_data = (MpegTsPadData *)p->data;
        if ( pad_data->stream != NULL
          && pad_data->stream->is_video_stream != 0 )
        {
          mux->cp_sorted = g_slist_append(mux->cp_sorted, pad_data);
          ++mux->cp_needed;
          if ( vid_prev != NULL )
            vid_prev->sched_next = pad_data;
          else
            vid_head = pad_data;
          pad_data->sched_next = vid_head;   /* circular ring */
          vid_prev = pad_data;
          mux->vid_last = pad_data;
          ++mux->vid_n;
          if ( pad_data->prog->pcr_stream == NULL )
            tsmux_program_set_pcr_stream(pad_data->prog, pad_data->stream);
          if ( mux->masterCcq != NULL )
            pad_data->ccq = g_malloc(sizeof(TwcCcQueueConsumer)),
            TwcCcQueueConsumer_Init(pad_data->ccq, mux->masterCcq);
        }
        else if ( pad_data->is_dpi == 0 )
        {
          mux->cp_sorted = g_slist_prepend(mux->cp_sorted, pad_data);
          ++mux->cp_needed;
          if ( aud_prev != NULL )
            aud_prev->sched_next = pad_data;
          else
            aud_head = pad_data;
          pad_data->sched_next = aud_head;    /* circular ring */
          aud_prev = pad_data;
          mux->aud_last = pad_data;
          ++mux->aud_n;
          pad_data->in_bufs_needed = 2;
        }
      }
      mux->vid_first = vid_head;
    }
    mux->perf_ready = 1;
    mux->ns_per_ts = (int)(1504000000000LL / mux->out_bitrate);  /* ns/byte */
    mux->first = 0;
  }

  /* =================== steady-state scheduling ======================== */
  {
    GSList *p;
    /* ---- pop and feed every pad that has queued buffers -------------- */
    for ( p = mux->collect->data; p != NULL; p = p->next )
    {
      MpegTsPadData *pad_data = (MpegTsPadData *)p->data;
      GstBuffer *in_buf;

      /* only pads whose internal queue is short get a new buffer (raw
       * :2375 `ready >= needed -> next pad`; this test was inverted, so no
       * pad was ever popped and collected spun with full queues) */
      if ( pad_data->in_bufs_ready >= pad_data->in_bufs_needed )
        continue;
      in_buf = gst_collect_pads_pop(mux->collect, (GstCollectData *)pad_data);
      if ( in_buf == NULL )
        continue;

      if ( pad_data->is_dpi != 0 )
      {
        /* ============ mpegtsmux_handle_dpi_packet (inlined) ========== */
        GstMapInfo dmap;
        guint8 *dp;
        TwcDpiScte35SpliceInfo splice;
        gint parse_rc;
        ++mux->dpi_in;
        gst_buffer_map(in_buf, &dmap, GST_MAP_READ);
        dp = dmap.data;
        /* wire header: [0..3] = pid word + pts_adjustment, [16..] = SCTE-35 */
        /* mpegtsmux_handle_dpi_packet :1416 */
        GST_INFO ("DPI rx, pid=%d, len=%d, pts_adj=%lld",
            (int)((dp[1] << 8) | dp[0]),
            (int)(dmap.size - 16),
            (gint64)*(guint32 *)(dp + 4));
        parse_rc = TwcDpiScte35_ParseSpliceInfo(&splice, dp + 16);
        if ( mpegtsmux_debug->threshold > 3 )
        {
          /* hex dump of the SCTE-35 section + splice info decode */
          int i;
          char line[140];
          char *lp = line;
          int len = (int)dmap.size - 16;
          if ( len > 0 )
          {
            lp += sprintf(lp, "%02X ", dp[16]);
            for ( i = 1; i < len; ++i )
            {
              lp += sprintf(lp, "%02X ", dp[16 + i]);
              if ( i % 32 == 31 )
              {
                g_printerr("%s\n", line);
                lp = line;
              }
            }
            if ( lp != line )
              g_printerr("%s\n", line);
          }
          TwcDpiScte35_DumpSpliceInfo(&splice);
        }
        /* filter by DPI pid list; debounce duplicates within 50 000 000
         * (27 MHz ticks? -- recovered constant 0x2FAF07F = 49999999) */
        {
          gboolean matched = 0;
          int i;
          for ( i = 0; i < mux->dpi_pids.dpi_num_pids; ++i )
            if ( (int)((dp[1] << 8) | dp[0]) == mux->dpi_pids.dpi_pids[i] )
            {
              matched = 1;
              break;
            }
          if ( matched
            && parse_rc == 0
            && splice.splice_command_type == 5
            && splice.cmd_splice_insert.splice_event_cancel_indicator == 0
            && splice.cmd_splice_insert.out_of_network_indicator != 0 )
          {
            gboolean dupe_ix = pad_data->is_dpi_dupe;
            if ( splice.cmd_splice_insert.splice_immediate_flag != 0
              || (gint64)in_buf->pts
                   - mux->dpi_last_rx_pts[dupe_ix] > 49999999LL )
            {
              mux->dpi_last_rx_pts[dupe_ix] = in_buf->pts;
              /* mpegtsmux_handle_dpi_packet :1477 */
              GST_INFO ("pts %u:%02u:%02u.%09u out %u:%02u:%02u.%09u avail_num %d ",
                  (unsigned)(mux->dpi_pts[dupe_ix] / 3600000000000LL),
                  (unsigned)(mux->dpi_pts[dupe_ix] / 60000000000LL % 60),
                  (unsigned)(mux->dpi_pts[dupe_ix] / 1000000000LL % 60),
                  (unsigned)(mux->dpi_pts[dupe_ix] % 1000000000LL),
                  (unsigned)((guint64)in_buf->pts / 3600000000000LL),
                  (unsigned)((guint64)in_buf->pts / 60000000000LL % 60),
                  (unsigned)((guint64)in_buf->pts / 1000000000LL % 60),
                  (unsigned)((guint64)in_buf->pts % 1000000000LL),
                  (int)splice.cmd_splice_insert.avail_num);
              /* schedule the splice at the (adjusted) out PTS */
              mux->dpi_pts[dupe_ix] = (gint64)in_buf->pts;
              if ( splice.cmd_splice_insert.splice_immediate_flag == 0
                && mux->dpi_immediate != 0 )
              {
                /* dpi-immediate: rewrite to splice_immediate (see the
                 * format path below) */
              }
              mux->dpi_ready_pad[dupe_ix] = pad_data;
              pad_data->dpi_buf = in_buf;
              gst_buffer_unmap(in_buf, &dmap);
              continue;
            }
            /* mpegtsmux_handle_dpi_packet :1461 */
            GST_INFO ("DPI: Dropped duplicate");
          }
        }
        gst_buffer_unmap(in_buf, &dmap);
        gst_mini_object_unref((GstMiniObject *)in_buf);
        continue;
      }

      /* ============ normal stream: fixtimestamps + queue ============== */
      {
        TsMuxProgram *prog = pad_data->prog;
        GstMapInfo bmap;
        guint8 *bp;
        gint64 pts_90k, dts_90k;
        gboolean delta;

        if ( prog->pcr_stream == NULL )
        {
          /* mpegtsmux_collected :2482 */
          GST_DEBUG_OBJECT (pad_data->collect.pad,
              "Use stream (pid=%d) from pad as PCR for program "
                "(prog_id = %d)",
              pad_data->pid,
              pad_data->prog_id);
          tsmux_program_set_pcr_stream(prog, pad_data->stream);
        }

        if ( pad_data->stream->is_video_stream != 0 )
        {
          /* ---- picture-header timestamp repair (fixtimestamps) ------- */
          gst_buffer_map(in_buf, &bmap, GST_MAP_READ);
          bp = bmap.data;
          {
            guint8 *end = bp + 188;
            guint32 code = 0;
            guint8 *cc_patch = NULL;   /* T35 "GA94" record for caption patch */
            int found_pic = 0;
            guint8 *p = bp;
            while ( p != end )
            {
              code = (code << 8) | *p++;
              if ( code == 256 )        /* picture start code 00 00 01 00 */
              {
                int pic_type;
                int tr;
                gint64 offset, want;
                /* The binary copies "0IPB4567" into a local char array here
                 * for the PicType letter; the prints below index the literal
                 * directly (an earlier strcpy to `end` wrote into the mapped
                 * video buffer). */
                tr = (4 * p[0]) | (p[1] >> 6);
                pic_type = (p[1] >> 3) & 7;
                pad_data->last_type = pic_type;
                if ( pic_type == 1 )
                  pad_data->tr_base = 0;
                else
                  pad_data->tr_base = pad_data->tr_base + 1;
#if I2J_V615
                /* 6.15.1: mpegtsmux_fix_timestamps (inlined into
                 * mpegtsmux_collected 0x424af4), 0x426cf3..0x426f24 plus
                 * the out-of-line prints 0x427058 / 0x4270d4; new local
                 * "adv" (DWARF mpegtsmux.c:2003), new MpegTsPadData
                 * frame_cnt (+2376).  The nominal frame step becomes
                 * 33366666 + adv with adv = (frame_cnt % 3 != 0), i.e.
                 * 33366667, 33366667, 33366666 ns = exactly 3 * 1001/30000 s
                 * per three pictures, so the local PTS no longer drifts
                 * 1 ns every 3 frames (~29 us/day) against the input.
                 * PicType is now printed as its letter, "Use local PTS" is
                 * printed only every 30th picture, and the off_pts_cnt
                 * test is the same as 6.14.1's binary (|offset| <= one
                 * frame, or offset moved by more than one 90 kHz tick ->
                 * restart the count). */
                {
                  gint64 adv;
                  gint64 abs_offset;
                  gint64 local_pts;

                  pad_data->frame_cnt = pad_data->frame_cnt + 1;
                  adv = (pad_data->frame_cnt % 3) != 0;
                  offset = (gint64)in_buf->pts - 33366666
                         - (gint64)pad_data->last_pts - adv;
                  abs_offset = offset < 0 ? -offset : offset;
                  if ( (mux->trace_flags & 8) != 0 && abs_offset > 11111 )
                    g_printerr("PTS Error: PicType=%c offset=%lld "
                               "Last offset=%lld from=%llu, to=%llu\n",
                               "0IPB4567"[pic_type], offset,
                               pad_data->last_offset,
                               (guint64)pad_data->last_pts,
                               (guint64)in_buf->pts);
                  local_pts = adv + (gint64)pad_data->last_pts + 33366666;
                  if ( pad_data->off_pts_cnt <= 14
                    && (gint64)pad_data->last_pts != 0 )
                  {
                    if ( (mux->trace_flags & 0x40) != 0
                      && pad_data->frame_cnt % 30 == 0 )
                      g_printerr("Use local PTS: PicType=%c, offset=%lld "
                                 "input=%llu, local=%llu\n",
                                 "0IPB4567"[pic_type], offset,
                                 (guint64)in_buf->pts, (guint64)local_pts);
                    in_buf->pts = (GstClockTime)local_pts;
                  }
                  else
                  {
                    g_printerr("Sync PTS to the input: PicType=%c, "
                               "offset=%lld, current=%llu, new=%llu\n",
                               "0IPB4567"[pic_type], offset,
                               (guint64)local_pts, (guint64)in_buf->pts);
                  }
                  if ( abs_offset <= 33366666
                    || (guint64)(offset - pad_data->last_offset + 11110)
                         > 0x56CCu )
                    pad_data->off_pts_cnt = 0;
                  else
                    pad_data->off_pts_cnt = pad_data->off_pts_cnt + 1;
                  pad_data->last_offset = offset;
                  pad_data->last_pts = in_buf->pts;
                }
#else
                /* recovered arithmetic verbatim (raw locals v282/v198/v102):
                 * offset = in_pts - 33366666 - last_pts */
                offset = (gint64)in_buf->pts - 33366666
                       - (gint64)pad_data->last_pts;
                if ( (mux->trace_flags & 8) != 0 )
                {
                  gint64 a = offset < 0 ? -offset : offset;
                  if ( a > 11111 )
                    g_printerr("PTS Error: PicType=%d offset=%lld "
                               "Last offset=%lld from=%llu, to=%llu\n",
                               pic_type, offset, pad_data->last_offset,
                               (guint64)pad_data->last_pts,
                               (guint64)in_buf->pts);
                }
                /* local PTS lock: after 15 in-lock frames trust the local
                 * clock; else snap to the input PTS */
                if ( pad_data->off_pts_cnt <= 14
                  && (gint64)pad_data->last_pts != 0 )
                {
                  if ( (mux->trace_flags & 0x40) != 0 )
                    g_printerr("Use local PTS: offset=%lld input=%llu, "
                               "local=%llu\n",
                               offset, (guint64)in_buf->pts,
                               (guint64)pad_data->last_pts + 33366666);
                  in_buf->pts = pad_data->last_pts + 33366666;
                }
                else
                {
                  g_printerr("Sync PTS to the input: offset=%lld, "
                             "current=%llu, new=%llu\n",
                             offset,
                             (guint64)pad_data->last_pts + 33366666,
                             (guint64)in_buf->pts);
                }
                /* raw (dtsb:v103 = |offset|): restart the in-lock count
                 * when |offset| <= one frame (0x1FD228A = 33366666) or the
                 * offset moved by more than one 90 kHz tick; otherwise
                 * count.  (Was a signed test that counted every in-step
                 * frame, so the PTS was re-synced to the input every 15.) */
                want = offset < 0 ? -offset : offset;
                if ( want <= 0x1FD228A
                  || (unsigned __int64)(offset - pad_data->last_offset
                                        + 11110) > 0x56CCu )
                  pad_data->off_pts_cnt = 0;
                else
                  pad_data->off_pts_cnt = pad_data->off_pts_cnt + 1;
                pad_data->last_offset = offset;
                pad_data->last_pts = in_buf->pts;
#endif /* I2J_V615 */
                /* temporal_reference based PTS increment */
                in_buf->dts = in_buf->pts;
                {
                  gint64 adj = (gint64)in_buf->pts
                             + 33366666 * ((gint64)tr
                                           - pad_data->tr_base + 1LL);
                  in_buf->pts = (GstClockTime)adj;
                  pad_data->last_corrected_pts = (GstClockTime)adj;
                }
                if ( (mux->trace_flags & 2) != 0 )
                  g_printerr("tr=%2d pct=%c adj=%2d dts=%5.3f pts=%5.3f ms. "
                             "d=%2.1f, p=%2.1f vbv_delay=%d\n",
                             tr, "0IPB4567"[pic_type],
                             (int)(tr - pad_data->tr_base),
                             (double)pad_data->last_pts / 1000000.0,
                             (double)in_buf->pts / 1000000.0,
                             (double)pad_data->last_pts / 33366666.0,
                             (double)in_buf->pts / 33366666.0,
                             (int)(((p[1] & 7) << 13)
                                   | (32 * p[2]) | (p[3] >> 3)));
                found_pic = 1;
                if ( p == end )
                  break;
              }
              else if ( code == 434 )   /* user_data 00 00 01 B2 */
              {
                /* T35 "GA94" (ATSC) record and an alternate 2-byte marker */
                static const guint8 ga94_sig[7] =
                    { 'G','A','9','4', 0x03, 0xD4, 0xFF };
                if ( memcmp(p, ga94_sig, 2) == 0 )
                  cc_patch = p;
                if ( memcmp(p, ga94_sig, 7) == 0 )
                {
                  /* patch the caption bytes from the master CC queue */
                  TwcCcQueueConsumer *ccq = pad_data->ccq;
                  VBIData_t *vbi = (ccq != NULL)
                      ? TwcCcQueueConsumer_FindVbiTsm(ccq, in_buf->pts)
                      : NULL;
                  if ( vbi != NULL && vbi->cc_count != 0 )
                  {
                    guint32 n = (vbi->cc_count <= 0x14)
                              ? 3 * vbi->cc_count : 60;
                    guint8 *cc = p + 7;
                    memcpy(cc, vbi->CCData, n);
                    if ( cc_patch != NULL
                      && (cc[0] == 0xFC || (cc[0] = cc[3], cc[3] == 0xFC)) )
                    {
                      /* marker_flag / cc_count re-encode (byte ops kept
                       * verbatim from the raw) */
                      guint8 c0 = cc[1], c1 = cc[2];
                      if ( (c0 & 0x7F) != 0 || (c1 & 0x7F) != 0 )
                      {
                        cc_patch[3] |= (guint8)(2 * (c0 & 1)) | ((c0 & 2) != 0);
                        cc_patch[4] = ((c1 & 2) != 0)
                                    | (2 * (c1 & 1))
                                    | (4 * (c0 >> 7))
                                    | ((c0 & 0x40) >> 3)
                                    | ((c0 & 0x20) >> 1)
                                    | (2 * (c0 & 0x10))
                                    | (8 * (c0 & 8))
                                    | (32 * (c0 & 4));
                        cc_patch[5] = (4 * (c1 >> 7))
                                    | 2
                                    | ((c1 & 0x40) >> 3)
                                    | ((c1 & 0x20) >> 1)
                                    | (2 * (c1 & 0x10))
                                    | (8 * (c1 & 8))
                                    | (32 * (c1 & 4));
                      }
                    }
                  }
                  break;
                }
              }
            }
            if ( found_pic == 0 )
              g_printerr("tsmux fixtimestamps: didn't find picture\n");
          }
          gst_buffer_unmap(in_buf, &bmap);
        }
#if I2J_V615
        /* 6.15.1: mpegtsmux_collected 0x424c3f "cmpb $0xbd,0x13c(%eax)",
         * mpegtsmux.c:2628 (4 new source lines 2625..2628 in collected):
         * audio on PES stream_id 0xBD (private_stream_1, the AC-3 pads) now
         * gets the same PTS regularisation as video. */
        else if ( pad_data->stream->id == 0xBD )
          mpegtsmux_fix_aud_timestamps(mux, pad_data, in_buf);
#endif

        /* ---- convert to 90 kHz ticks and queue to tsmux ------------- */
        if ( in_buf->pts == (GstClockTime)-1 )
          pts_90k = -1;
        else
          pts_90k = (gint64)gst_util_uint64_scale(in_buf->pts, 9, 100000);
        if ( in_buf->dts == (GstClockTime)-1 )
          dts_90k = -1;
        else
          dts_90k = (gint64)gst_util_uint64_scale(in_buf->dts, 9, 100000);
        if ( pts_90k == -1 && dts_90k != -1 )
          pts_90k = dts_90k;          /* "using DTS for unknown PTS" */

        delta = (pad_data->stream->is_video_stream == 0)
              || ((*(guint32 *)((char *)in_buf + 4) & 0x2000) != 0);
        /* (raw tests h->pts & 0x200000000000 on the mis-typed buffer --
         * GST_BUFFER_FLAG_DELTA_UNIT) */

        if ( pad_data->prog->pcr_stream == pad_data->stream )
          mux->last_ts = (in_buf->dts != (GstClockTime)-1)
                       ? in_buf->dts : in_buf->pts;
        {
          GstClockTime ts = (in_buf->dts != (GstClockTime)-1)
                          ? in_buf->dts : in_buf->pts;
          if ( (gint64)ts < 0 )
          {
            gst_mini_object_unref((GstMiniObject *)in_buf);
            /* mpegtsmux_collected :2545 */
            GST_INFO_OBJECT (user_data,
                "Dropped buffer with negative timestamp, PID=%d",
                pad_data->pid);
            continue;
          }
        }

        /* wrap the buffer for the release callback and hand to tsmux */
        {
          struct release_rec {
            GstMapInfo map_info;
            GstBuffer *buffer;
            TwcMpegTsMux *mux;
            MpegTsPadData *pad_data;
          } *rec = g_malloc(sizeof(struct release_rec));
          MpegTsPesHist *h;
          int add_ix = pad_data->pesh_add_ix;
          int queued;

          rec->buffer = in_buf;
          gst_buffer_map(in_buf, &rec->map_info, GST_MAP_READ);
          rec->mux = mux;
          rec->pad_data = pad_data;
          queued = ++pad_data->in_bufs_ready;
          if ( queued >= pad_data->in_bufs_needed )
            ++mux->cp_ready;

          /* PES history bookkeeping */
          {
            GstClockTime buf_ts = (in_buf->dts != (GstClockTime)-1)
                                ? in_buf->dts : in_buf->pts;
            h = &pad_data->pesh[add_ix];
            if ( (pad_data->pesh_add_ix + 1 - pad_data->pesh_rmv_ix + 64)
                 % 64 > pad_data->pesh_max )
              pad_data->pesh_max = (pad_data->pesh_add_ix + 1
                                    - pad_data->pesh_rmv_ix + 64) % 64;
            h->dts = (gint64)buf_ts;
            h->len = (gint)rec->map_info.size;
            h->txlen = 0;
            h->late = 0;
            if ( pad_data->stream->is_video_stream != 0 )
            {
              h->pts = (gint64)pad_data->last_corrected_pts;
              h->type = pad_data->last_type;
            }
            else
            {
              h->pts = (gint64)buf_ts;
              h->type = 0;
            }
            if ( (mux->trace_flags & 0x10) != 0
              && pad_data->stream->is_video_stream != 0 )
            {
              g_printerr("Push %d ix=%2d len=%6d lev=%6d dts=%d pts=%d "
                         "ttm=%d nqd=%d\n",
                         (int)(mux->out_ts / 1000000),
                         add_ix,
                         8 * (int)rec->map_info.size,
                         8 * pad_data->vbv_lev,
                         (int)(h->dts / 1000000),
                         (int)(h->pts / 1000000),
                         (int)((h->dts - (gint64)mux->out_ts) / 1000000),
                         (pad_data->pesh_add_ix + 1 - pad_data->pesh_rmv_ix
                          + 64) % 64);
            }
            pad_data->pesh_add_ix = (add_ix == 63) ? 0 : add_ix + 1;
          }
          tsmux_stream_add_data(pad_data->stream, rec->map_info.data,
                               (guint32)rec->map_info.size, rec,
                               (gint64)pts_90k, (gint64)dts_90k, !delta);
        }
      }
    }

    /* ---- output loop: DPI, then audio rounds, then video rounds ----- */
    for (;;)
    {
      int slot;
      if ( mux->cp_ready != mux->cp_needed )
        goto done_ok;

      /* -- DPI splice slots (2) -- */
      for ( slot = 0; slot < 2; ++slot )
      {
        MpegTsPadData *dpi = mux->dpi_ready_pad[slot];
        if ( dpi == NULL )
          continue;
        {
          /* ============ mpegtsmux_format_dpi_packet (inlined) ======== */
          GstMapInfo dmap;
          guint8 *dp;
          TwcDpiScte35SpliceInfo splice;
          gint64 splice_pts;
          guint8 *pkt;
          guint8 cc;

          if ( mux->out_buf == NULL )
          {
            /* start a fresh output buffer (same as alloc_packet_cb) */
            GstBuffer *b = gst_buffer_new_allocate(NULL,
                                188 * mux->alignment, NULL);
            mux->out_buf = b;
            gst_buffer_map(b, &mux->out_buf_map, GST_MAP_READWRITE);
            mux->out_buf_desc.data = mux->out_buf_map.data;
            mux->out_buf_pkts = 0;
            b->dts = mux->out_ts;
            b->pts = mux->out_ts;
          }
          mux->out_buf_desc.ts = mux->out_ts;
          gst_buffer_map(dpi->dpi_buf, &dmap, GST_MAP_READ);
          dp = dmap.data;
          g_print("mpegtsmux_format_dpi_packet for pid=%d pad_data->pid=%d "
                  "ndx=%d\n",
                  (int)((dp[1] << 8) | dp[0]) + 10 * dpi->pid, dpi->pid, slot);
          TwcDpiScte35_ParseSpliceInfo(&splice, dp + 16);
          if ( splice.cmd_splice_insert.splice_immediate_flag == 1 )
          {
            splice_pts = mux->dpi_pts[slot];
          }
          else if ( mux->dpi_immediate != 0 )
          {
            splice_pts = mux->dpi_pts[slot];
            splice.cmd_splice_insert.splice_immediate_flag = 1;
          }
          else
          {
            /* scheduled splice: adjust the command PTS from the incoming
             * pts_adjustment (raw: cmd_private_command+6/7 lo/hi puns =
             * cmd_splice_insert.pts) scaled 100 kHz -> 90 kHz */
            splice_pts = (gint64)*(guint64 *)(dp + 4)
                       + (gint64)gst_util_uint64_scale(
                             splice.cmd_splice_insert.pts, 100000, 9);
            {
              guint64 adj = gst_util_uint64_scale((guint64)splice_pts,
                                                  9, 100000) + 324000000;
              splice.cmd_splice_insert.duration = (gint64)adj;
            }
          }
          if ( splice.cmd_splice_insert.duration_flag == 0
            && mux->dpi_duration != 0 )
          {
            splice.cmd_splice_insert.duration_flag = 1;
            splice.cmd_splice_insert.auto_return = 1;
            splice.cmd_splice_insert.duration = 90000 * mux->dpi_duration;
          }
          /* TS packet header for the DPI pid */
          pkt = mux->out_buf_desc.data;
          cc = dpi->continuity_counter;
          pkt[0] = 71;                       /* sync byte           */
          pkt[1] = (guint8)((dp[1] << 8 | dp[0]) >> 8) + 96;
          pkt[2] = (guint8)((dp[1] << 8 | dp[0]));
          pkt[3] = cc + 16;                  /* adaptation + cc      */
          dpi->continuity_counter = (gint8)((cc + 1) & 0xF);
          pkt[4] = 0;
          {
            /* payload: re-encoded SCTE-35, 0xFF stuffed to 188 */
            guint8 *pl_end = pkt + 5
                           + TwcDpiScte35_FormatSpliceInfo(&splice, pkt + 5);
            memset(pl_end, 255,
                   (size_t)(mux->out_buf_desc.data - pl_end + 188));
          }
          if ( mpegtsmux_debug->threshold > 3 )
          {
            /* VITC annotation + hex dump of the packet */
            TwcVizGstTimestamp sysTs;
            int sn;
            TwcSys_GetVitcPts(&sysTs, NULL, 1);
            sn = (int)((splice_pts - (gint64)sysTs.pts) / 33366666)
               + sysTs.vitcSn;
            if ( sn > 2589407 )
              sn = sn % 2589408;
            else if ( sn < 0 )
              sn += 2589408;
            /* mpegtsmux_format_dpi_packet :1647 */
            GST_INFO ("DPI tx: VITC %02d:%02d:%02d.%02d Delay=%3.1f secs, "
                  "cur_pts=%lld",
                (serialTcToVitc((guint32)sn, 1) >> 24) & 0xFF,
                (serialTcToVitc((guint32)sn, 1) >> 16) & 0xFF,
                (serialTcToVitc((guint32)sn, 1) >> 8) & 0xFF,
                serialTcToVitc((guint32)sn, 1) & 0xFF,
                (double)(splice_pts - (gint64)mux->out_ts) / 1000000000.0,
                (gint64)(gst_util_uint64_scale((guint64)mux->out_ts,
                                                 9, 100000) + 324000000));
          }
          gst_buffer_unmap(dpi->dpi_buf, &dmap);
          gst_mini_object_unref((GstMiniObject *)dpi->dpi_buf);
          dpi->dpi_buf = NULL;
          --dpi->in_bufs_ready;
          mux->dpi_ready_pad[slot] = NULL;
          ++mux->dpi_out;
          new_packet_cb(&mux->out_buf_desc, mux, slot);
        }
      }

      /* -- audio round-robin -- */
      if ( mux->aud_n > 0 )
      {
        MpegTsPadData *a = mux->aud_last;
        int n = mux->aud_n;
        do
        {
          a = a->sched_next;
          {
            unsigned int pending = mpegtsmux_pesh_age(mux, a, mux->out_ts);
            int tb = a->tb_lev;
            if ( tb > 0 )
            {
              /* transport buffer drains at the stream rate */
              gint64 ns = (gint64)(mux->out_ts - a->ts_last_sched);
              tb -= (int)(2000000LL * ns / 0x1DCD65000LL);
              a->tb_lev = (tb >= 0) ? tb : 0;
            }
            a->ts_last_sched = mux->out_ts;
            if ( (max_aud_burst <= 0
                  || (gint64)mux->out_ts >= (gint64)a->tx_next)
              && tb <= 312
              && a->vbv_max - 199 > a->vbv_lev
              && pending <= 29 )
            {
              int cur = a->pesh_cur_ix;
              if ( (mux->trace_flags & 0x20) != 0
                && tsmux_stream_at_pes_start(a->stream) != 0 )
              {
                guint64 spts = tsmux_stream_get_pts(a->stream);
                g_printerr("Start of Audio PES: %d Avail: %d pts: %lld "
                           "len: %d\n",
                           (int)tsmux_stream_at_pes_start(a->stream),
                           8 * tsmux_stream_bytes_avail(a->stream),
                           spts / 90, 8 * a->pesh[cur].len);
              }
              if ( mux->flush_behind != 0 && a->pesh[cur].late != 0 )
              {
                /* flush the late PES payload instead of shipping it */
                guint avail = (guint)tsmux_stream_bytes_avail(a->stream);
                guint8 *tmp;
                gboolean ok;
                /* mpegtsmux_collected :2661 */
                GST_INFO ("Flushing %d bits from audio stream",
                    8 * avail);
                tmp = g_malloc(avail);
                ok = tsmux_stream_get_data(a->stream, tmp, avail);
                g_free(tmp);
                if ( ok != 0 )
                {
                  a->vbv_lev += a->pesh[cur].len - a->pesh[cur].txlen;
                  a->pesh_cur_ix = (cur == 63) ? 0 : cur + 1;
                  goto audio_next;
                }
              }
              if ( tsmux_write_stream_packet(mux->tsmux, a->stream,
                                             mux->out_ts, 0) == 0 )
                GST_ERROR_OBJECT (mux,
                    "Failed to write data packet");  /* mpegtsmux_collected :2679 */
              /* burst credit book-borrowing scheduler */
              if ( max_aud_burst > 0 )
              {
                gint64 due = (gint64)mux->out_ts - (gint64)a->tx_next;
                gint64 cap = (gint64)max_aud_burst * a->tx_interval;
                gint64 credit = a->tx_credit + due;
                gint64 grant;
                if ( cap < credit )
                  credit = (a->tx_credit + due > 0) ? a->tx_credit + due : 0;
                grant = (credit > a->tx_interval) ? a->tx_interval : credit;
                a->tx_credit = credit - grant;
                a->tx_next = (gint64)mux->out_ts + a->tx_interval - grant;
                if ( a->pid == rate_trace_pid )
                {
                  double f = (double)(credit - grant)
                           / (double)a->tx_interval;
                  if ( cmin_47601 > f ) cmin_47601 = f;
                  if ( f > cmax_47602 ) cmax_47602 = f;
                  ctot_47603 = f + ctot_47603;
                  ltot_47604 = ltot_47604 + due;
                  if ( a->vbv_lev > vbv_max_47605 )
                    vbv_max_47605 = a->vbv_lev;
                  if ( ++n_47599 > 0
                    && (gint64)mux->out_ts > last_report_47600 + 1000000000 )
                  {
                    g_printerr("%d credit: min=%6.6f, max=%6.6f, avg=%6.6f, "
                               "avglate=%6.6f, vbvmx=%d\n",
                               a->pid, cmin_47601, cmax_47602,
                               ctot_47603 / (double)n_47599,
                               (double)ltot_47604 / (double)n_47599
                                   / (double)a->tx_interval,
                               vbv_max_47605);
                    cmin_47601 = 999999.0;
                    cmax_47602 = 0.0;
                    ctot_47603 = 0.0;
                    ltot_47604 = 0;
                    vbv_max_47605 = 0;
                    n_47599 = 0;
                    last_report_47600 = (gint64)mux->out_ts;
                  }
                }
              }
              /* account the transmitted packet in the PES history */
              {
                int cur2 = a->pesh_cur_ix;
                guint plen = a->stream->payload_len;
                a->vbv_lev = plen + a->vbv_lev;
                a->tb_lev += 188;
                a->pesh[cur2].txlen += (gint)plen;
                if ( a->pesh[cur2].txlen >= a->pesh[cur2].len )
                {
                  a->pesh_cur_ix = (cur2 + 1 == 64) ? 0 : cur2 + 1;
                  a->pesh[a->pesh_cur_ix].txlen +=
                      a->pesh[cur2].txlen - a->pesh[cur2].len;
                }
              }
              mux->aud_last = a;
              if ( mux->cp_ready != mux->cp_needed )
                goto done_ok;
              goto schedule_more;
            }
          }
audio_next:
          --n;
        }
        while ( n != 0 );
      }

      /* -- video round-robin -- */
      if ( mux->vid_n > 0 )
      {
        MpegTsPadData *v = mux->vid_first;
        int n = mux->vid_n;
        do
        {
          unsigned int pending = mpegtsmux_pesh_age(mux, v, mux->out_ts);
          if ( v->vbv_max - 183 > v->vbv_lev )
          {
            gint64 hf = (gint64)mux->out_ts;
            if ( v->pesh[v->pesh_rmv_ix].dts - hf > 1000000000 )
            {
              tsmux_write_stream_packet(mux->tsmux, v->stream, hf, 1);
            }
            else if ( hf >= (gint64)v->tx_next && pending <= 29 )
            {
              int cur = v->pesh_cur_ix;
              if ( (mux->trace_flags & 0x10) != 0
                && tsmux_stream_at_pes_start(v->stream) != 0 )
              {
                guint64 spts = tsmux_stream_get_pts(v->stream);
                g_printerr("Start of Video PES: %d Avail: %d pts: %lld "
                           "len: %d\n",
                           (int)tsmux_stream_at_pes_start(v->stream),
                           8 * tsmux_stream_bytes_avail(v->stream),
                           spts / 90, 8 * v->pesh[cur].len);
              }
              if ( mux->flush_behind != 0 && v->pesh[cur].late != 0 )
              {
                guint avail = (guint)tsmux_stream_bytes_avail(v->stream);
                guint8 *tmp;
                gboolean ok;
                /* mpegtsmux_collected :2924 */
                GST_INFO ("Flushing %d bits from video stream", 8 * avail);
                tmp = g_malloc(avail);
                ok = tsmux_stream_get_data(v->stream, tmp, avail);
                g_free(tmp);
                if ( ok != 0 )
                {
                  v->vbv_lev += v->pesh[cur].len - v->pesh[cur].txlen;
                  v->pesh_cur_ix = (cur + 1 == 64) ? 0 : cur + 1;
                  v = v->sched_next;
                  if ( --n == 0 )
                    goto video_done;
                  continue;
                }
              }
              if ( tsmux_write_stream_packet(mux->tsmux, v->stream,
                                             mux->out_ts, 0) == 0 )
                GST_ERROR_OBJECT (mux,
                    "Failed to write data packet");  /* mpegtsmux_collected :2803 */
              /* burst credit scheduler (video) */
              {
                gint64 due = (gint64)mux->out_ts - (gint64)v->tx_next;
                gint64 cap = (gint64)max_vid_burst * v->tx_interval;
                gint64 credit = v->tx_credit + due;
                gint64 grant;
                if ( cap < credit )
                  credit = (v->tx_credit + due > 0) ? v->tx_credit + due : 0;
                grant = (credit > v->tx_interval) ? v->tx_interval : credit;
                v->tx_credit = credit - grant;
                v->tx_next = (gint64)mux->out_ts + v->tx_interval - grant;
                if ( v->pid == rate_trace_pid )
                {
                  double f = (double)(credit - grant)
                           / (double)v->tx_interval;
                  if ( cmin_47601 > f ) cmin_47601 = f;
                  if ( f > cmax_47602 ) cmax_47602 = f;
                  ctot_47603 = f + ctot_47603;
                  ltot_47604 = ltot_47604 + due;
                  if ( v->vbv_lev > vbv_max_47605 )
                    vbv_max_47605 = v->vbv_lev;
                  if ( ++n_47599 > 0
                    && (gint64)mux->out_ts > last_report_47600 + 1000000000 )
                  {
                    g_printerr("%d credit: min=%6.6f, max=%6.6f, avg=%6.6f, "
                               "avglate=%6.6f, vbvmx=%d\n",
                               v->pid, cmin_47601, cmax_47602,
                               ctot_47603 / (double)n_47599,
                               (double)ltot_47604 / (double)n_47599
                                   / (double)v->tx_interval,
                               vbv_max_47605);
                    cmin_47601 = 999999.0;
                    cmax_47602 = 0.0;
                    ctot_47603 = 0.0;
                    ltot_47604 = 0;
                    vbv_max_47605 = 0;
                    n_47599 = 0;
                    last_report_47600 = (gint64)mux->out_ts;
                  }
                }
              }
              {
                int cur2 = v->pesh_cur_ix;
                guint plen = v->stream->payload_len;
                v->vbv_lev = plen + v->vbv_lev;
                v->pesh[cur2].txlen += (gint)plen;
                if ( v->pesh[cur2].txlen >= v->pesh[cur2].len )
                  v->pesh_cur_ix = (cur2 + 1 == 64) ? 0 : cur2 + 1;
              }
              v->vbv_lev_pc = (v->vbv_lev > 0) ? v->vbv_lev : 1;
              mux->vid_last = v;
              goto schedule_more;
            }
          }
          else
          {
            tsmux_write_stream_packet(mux->tsmux, v->stream, mux->out_ts, 1);
          }
          v = v->sched_next;
        }
        while ( --n != 0 );
      }
video_done:

      /* -- nothing due: pad with a NULL packet ------------------------ */
      {
        GstBuffer *b;
        guint8 *pkt;
        if ( mux->out_buf == NULL )
        {
          b = gst_buffer_new_allocate(NULL, 188 * mux->alignment, NULL);
          mux->out_buf = b;
          gst_buffer_map(b, &mux->out_buf_map, GST_MAP_READWRITE);
          mux->out_buf_desc.data = mux->out_buf_map.data;
          mux->out_buf_pkts = 0;
          b->dts = mux->out_ts;
          b->pts = mux->out_ts;
        }
        mux->out_buf_desc.ts = mux->out_ts;
        pkt = mux->out_buf_desc.data;
        pkt[0] = 71;
        pkt[1] = 31;                  /* NULL packet pid 0x1FFF */
        pkt[2] = 0xFF;
        pkt[3] = 16;
        memset(pkt + 4, 255, 0xB8u);
        new_packet_cb(&mux->out_buf_desc, mux, 0);
        ++mux->null_pkts;
        goto schedule_more;
      }

schedule_more:
      continue;
    }
done_ok:
    mux->last_collect_ticks = TwcShm_GetTicks().QuadPart;
    return GST_FLOW_OK;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : MpegTsMux_PerfReady
 * ADDRESS  : 0x00428354 .. 0x0042835f   (IDA ea 0x428354)
 * SOURCE   : mpegtsmux.c:1764
 * SUMMARY  : TRUE once the scheduler lists are built (perf counters valid).
 * ------------------------------------------------------------------------- */
gboolean MpegTsMux_PerfReady(TwcMpegTsMux *self)
{
  return self->perf_ready;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : MpegTsMux_PerfGetVideo
 * ADDRESS  : 0x00428360 .. 0x0042839f   (IDA ea 0x428360)
 * SOURCE   : mpegtsmux.c:1772
 * SUMMARY  : Return the inst'th video pad (0-based) of the sorted list.
 * ------------------------------------------------------------------------- */
MpegTsPadData *MpegTsMux_PerfGetVideo(TwcMpegTsMux *mux, int inst)
{
  GSList *l;
  int n = 0;

  for ( l = mux->cp_sorted; l != NULL; l = l->next )
  {
    MpegTsPadData *pad_data = (MpegTsPadData *)l->data;
    if ( pad_data->stream->is_video_stream != 0 )
    {
      if ( n == inst )
        return pad_data;
      ++n;
    }
  }
  return NULL;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : MpegTsMux_PerfGetAudio
 * ADDRESS  : 0x004283a0 .. 0x004283df   (IDA ea 0x4283a0)
 * SOURCE   : mpegtsmux.c:1789
 * SUMMARY  : Return the inst'th audio pad (0-based) of the sorted list.
 * ------------------------------------------------------------------------- */
MpegTsPadData *MpegTsMux_PerfGetAudio(TwcMpegTsMux *mux, int inst)
{
  GSList *l;
  int n = 0;

  for ( l = mux->cp_sorted; l != NULL; l = l->next )
  {
    MpegTsPadData *pad_data = (MpegTsPadData *)l->data;
    if ( pad_data->stream->is_video_stream == 0 )
    {
      if ( n == inst )
        return pad_data;
      ++n;
    }
  }
  return NULL;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_set_max_aud_tx_burst
 * ADDRESS  : 0x004283e0 .. 0x004283ea   (IDA ea 0x4283e0)
 * SOURCE   : mpegtsmux.c:1806
 * SUMMARY  : Set the audio burst limit (packets; 0 disables shaping).
 * ------------------------------------------------------------------------- */
void mpegtsmux_set_max_aud_tx_burst(int pkts_)
{
  max_aud_burst = pkts_;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_set_max_vid_tx_burst
 * ADDRESS  : 0x004283ec .. 0x004283f6   (IDA ea 0x4283ec)
 * SOURCE   : mpegtsmux.c:1814
 * SUMMARY  : Set the video burst limit (packets).
 * ------------------------------------------------------------------------- */
void mpegtsmux_set_max_vid_tx_burst(int pkts_)
{
  max_vid_burst = pkts_;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_vid_fixed_overhead
 * ADDRESS  : 0x004283f8 .. 0x00428402   (IDA ea 0x4283f8)
 * SOURCE   : mpegtsmux.c:1822
 * SUMMARY  : Set the fixed video overhead (bps).
 * ------------------------------------------------------------------------- */
void mpegtsmux_vid_fixed_overhead(int bps)
{
  vid_fixed_overhead = bps;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_vid_variable_overhead
 * ADDRESS  : 0x00428404 .. 0x0042840e   (IDA ea 0x428404)
 * SOURCE   : mpegtsmux.c:1830
 * SUMMARY  : Set the variable video overhead (percent x 10).
 * ------------------------------------------------------------------------- */
void mpegtsmux_vid_variable_overhead(int pct10)
{
  vid_variable_overhead = pct10;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_set_bps
 * ADDRESS  : 0x00428410 .. 0x00428485   (IDA ea 0x428410)
 * SOURCE   : mpegtsmux.c:1838
 * SUMMARY  : Set one stream's explicit rate (bps) and derive its packet
 *            interval (1504000000000 / bps ns -- 188 bytes x 8 bits at 1000
 *            bps/ms scaling, matching ns_per_ts x 188).  TRUE when found.
 * ------------------------------------------------------------------------- */
gboolean mpegtsmux_set_bps(TwcMpegTsMux *self, int pid, int bps)
{
  GSList *l;

  for ( l = self->collect->data; l != NULL; l = l->next )
  {
    MpegTsPadData *pad_data = (MpegTsPadData *)l->data;
    if ( pad_data->pid == pid )
    {
      pad_data->bps = bps;
      pad_data->tx_interval = 1504000000000LL / bps;
      return 1;
    }
  }
  return 0;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_AudioAuPerPesForEsRate
 * ADDRESS  : 0x00428488 .. 0x004284b2   (IDA ea 0x428488)
 * SOURCE   : mpegtsmux.c:1861
 * SUMMARY  : Access units per PES for an audio ES rate: 5 at 192/384 kbps,
 *            6 at 96 kbps, 1 otherwise.
 * ------------------------------------------------------------------------- */
int mpegtsmux_AudioAuPerPesForEsRate(int bps_)
{
  if ( bps_ == 192000 || bps_ == 384000 )
    return 5;
  else
    return 5 * (bps_ == 96000) + 1;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_AudioBpsWithOverhead
 * ADDRESS  : 0x004284b4 .. 0x004285f7   (IDA ea 0x4284b4)
 * SOURCE   : mpegtsmux.c:1891
 * SUMMARY  : Audio ES rate -> TS rate with PES/TS overhead (the recovered
 *            arithmetic is carried verbatim in 64-bit form).
 * ------------------------------------------------------------------------- */
int mpegtsmux_AudioBpsWithOverhead(int bps_)
{
  gint64 au_bytes, pes_payload, pes_per_sec, ts_bytes;
  int au_per_pes;

  if ( bps_ == 192000 || bps_ == 384000 )
    au_per_pes = 5;
  else if ( bps_ == 96000 )
    au_per_pes = 6;
  else
    au_per_pes = 1;
  au_bytes = 1536LL * bps_ / 48000 / 8;             /* bytes per AU       */
  pes_payload = (gint64)au_per_pes * au_bytes;
  pes_payload = (pes_payload + 199) / 184;          /* TS packets per PES */
  ts_bytes = 1504LL * pes_payload;                  /* 188 * 8 x ...      */
  ts_bytes = 48000LL * ts_bytes;
  ts_bytes = ts_bytes / 1536 / (unsigned)au_per_pes;
  ts_bytes = 10000LL * ts_bytes;
  return (int)(ts_bytes / 9990);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_VideoBpsForTsBps
 * ADDRESS  : 0x004285f8 .. 0x0042865f   (IDA ea 0x4285f8)
 * SOURCE   : mpegtsmux.c:1921
 * SUMMARY  : TS rate -> video ES rate: strip the 184/188 payload ratio and
 *            the configured fixed/variable overheads.
 * ------------------------------------------------------------------------- */
int mpegtsmux_VideoBpsForTsBps(int bps_)
{
  gint64 v = (gint64)bps_ * (1000 - vid_variable_overhead) / 1000;
  return (int)(184LL * v / 188 - vid_fixed_overhead);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : mpegtsmux_VideoBpsWithOverhead
 * ADDRESS  : 0x00428660 .. 0x004286d5   (IDA ea 0x428660)
 * SOURCE   : mpegtsmux.c:1940
 * SUMMARY  : Inverse of VideoBpsForTsBps (video ES rate -> TS rate).
 * ------------------------------------------------------------------------- */
int mpegtsmux_VideoBpsWithOverhead(int bps_)
{
  gint64 v = (gint64)bps_ + vid_fixed_overhead;
  return (int)(1000 * (188LL * v / 184) / (1000 - vid_variable_overhead));
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcMpegTsMux_SetCcq
 * ADDRESS  : 0x004286d8 .. 0x004286e7   (IDA ea 0x4286d8)
 * SOURCE   : mpegtsmux.c:2221
 * SUMMARY  : Attach the master caption queue (consumers are created per
 *            video pad at stream-setup time).
 * ------------------------------------------------------------------------- */
void TwcMpegTsMux_SetCcq(TwcMpegTsMux *self, TwcCcQueue *masterCcq)
{
  self->masterCcq = masterCcq;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_mpegtsmux_install
 * ADDRESS  : 0x004286e8 .. 0x00428753   (IDA ea 0x4286e8)
 * SOURCE   : mpegtsmux.c:3167
 * SUMMARY  : gst_plugin_register_static() wrapper for plugin "twcmpegtsmux"
 *            ("mpegtsmux w/twc enhancements").
 * ------------------------------------------------------------------------- */
void twc_mpegtsmux_install(void)
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twcmpegtsmux",
         "mpegtsmux w/twc enhancements",
         plugin_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install mpegtsmux\n");
}
