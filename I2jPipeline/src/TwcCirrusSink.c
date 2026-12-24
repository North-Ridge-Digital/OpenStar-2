/* TwcCirrusSink.c
 * ============================================================================
 * "twccirrussink" GStreamer sink -- IntelliStar 2 "Cirrus" card output.
 *
 * Purpose in the pipeline: delivers the composited video (and optionally
 * PCM audio) to the Cirrus output card via the TS_II_BUS "Blender" kernel
 * driver.  render() runs a get-frame/put-frame IOCTL round trip per buffer
 * (0x222482 / 0x222485; BlenderStart is 0x22248A), copies the mapped
 * GstBuffer payload into the driver's TsiiUserFrame buffer (691200-byte
 * video plane + 2 x 12816-byte audio planes behind a 512-byte header),
 * re-times the frame (last_pts27 in 27 MHz units -- one frame at 29.97 is
 * exactly 900900 ticks), and keeps launch-margin / skip / late statistics
 * exposed through the "debug-str" console.  See include/TwcCirrusSink.h for
 * the full element contract (properties "discard" and "debug-str").
 *
 * RECONSTRUCTION NOTE -- field access: the decompiler rendered every access
 * through GstObject/GstElement member puns of the parent structs.  The
 * mapping to the DWARF TwcCirrusSink fields is proven by the "dump" debug
 * output (each counter's print offset matches its DWARF offset) and is
 * applied below; the pun spellings are kept in the comments for
 * traceability.  The TsiiUserFrame driver buffer (tsii_user_msg_structure.h,
 * not part of this reconstruction) is accessed through byte offsets marked
 * at each site.  Two 64-bit GstObject overlays are used by the original:
 *   "object.control_rate"        -> last_launch_margin (+504)
 *   "object.control_bindings"    -> last_pts27 (+496)
 *   "object.last_sync"           -> {n_frames (+512), n_skips (+516)}
 *   "object._gst_reserved" pair  -> {n_waits (+520), n_lates (+524)}
 *   "state_lock.p/i[0]/i[1]"     -> n_too_lates (+528) / n_earlies (+532) /
 *                                   in_driver (+536, doubles as the IOCTL
 *                                   opcode word: 1=get, 2=put)
 *   "state_cond.p/i[0]/i[1]"     -> drop_frames (+540) / too_late (+544) /
 *                                   audFile (+548)
 *
 * Traceability: binary I2JPipeline.exe, CU ../I2jGstLib/TwcCirrusSink.c,
 * 13 functions at 0x0040db14..0x0040f197.  Original header: TwcCirrusSink.h.
 * The render() body also inlined the helpers twc_cirrus_sink_blender_get_frame
 * (log site c:644) and twc_cirrus_sink_blender_put_frame (log site c:676).
 * ============================================================================
 */

#include <stdio.h>
#include <string.h>
#include <glib.h>
#include <gst/gst.h>
#include <gst/base/gstbasesink.h>
#include <windows.h>
#include <emmintrin.h>   /* _mm_set1_epi32 (flash-pop pattern fills) */
#include "TwcCirrusSink.h"
#include "TwcShmIpc.h"   /* TwcShm_GetTicks, TwcShm_TicksToMs */

static gpointer parent_class_1 = NULL;   /* IDA name of the parent cache */
static GstDebugCategory *twc_cirrus_sink_debug = NULL;
static volatile gsize g_define_type_id__volatile = 0;

/* file-scope sink pad template (DWARF data symbol `sinktemplate`; caps
 * string in .rdata NOT recovered) */
/* sinktemplate (TwcCirrusSink.c:13, .data 0x48d240) */
static GstStaticPadTemplate sinktemplate = GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("twcframe/cirrus"));

/* TS_II_BUS Blender IOCTLs (values as issued in the binary) */
#define IOCTL_TWC_BLENDER_GET_FRAME   0x222482u
#define IOCTL_TWC_BLENDER_PUT_FRAME   0x222485u
#define IOCTL_TWC_BLENDER_START       0x22248Au

/* TsiiUserFrame layout landmarks (byte offsets; header file not recovered):
 *   +0    48-byte header copied from the mapped GstBuffer
 *   +8    64-bit PTS field (27 MHz scaled), adjusted by the sink latency
 *   +512  video plane, 691200 bytes ("parent[8]" pun)
 *   +691712  audio plane A, 12816 bytes ("parent[10808]")
 *   +705552  audio plane B, 12816 bytes ("parent[11024].lock.i[1]" pun)
 * Mapped-buffer landmarks: +128 video payload, +691712 / +705552 audio
 * payloads (the puns `v12 + 128`, `v12 + 172928*4`, `v12 + 176388*4`). */

/* forward decls for the vfuncs installed by class_init */
static void twc_cirrus_sink_set_property(GObject *object, guint prop_id,
                                         const GValue *value,
                                         GParamSpec *pspec);
static void twc_cirrus_sink_get_property(GObject *object, guint prop_id,
                                         GValue *value, GParamSpec *pspec);
static void twc_cirrus_sink_finalize(GObject *obj);
static gboolean twc_cirrus_sink_event(GstBaseSink *bsink, GstEvent *event);
static gboolean twc_cirrus_sink_query(GstBaseSink *bsink, GstQuery *query);
static GstFlowReturn twc_cirrus_sink_render(GstBaseSink *bsink,
                                            GstBuffer *buf);
static GstStateChangeReturn twc_cirrus_sink_change_state(GstElement *element,
                                                         GstStateChange transition);

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_cirrus_sink_init             (GObject instance init)
 * ADDRESS  : 0x0040db14 .. 0x0040db56   (IDA ea 0x40db14)
 * SOURCE   : TwcCirrusSink.c:124
 * SUMMARY  : Blender handle closed (-1), basesink sync enabled, "too_late"
 *            threshold 500 ms.
 * ------------------------------------------------------------------------- */
static void twc_cirrus_sink_init(TwcCirrusSink *self)
{
  self->blender_handle = (HANDLE)-1;
  gst_base_sink_set_sync((GstBaseSink *)self, 1);
  self->too_late = 500;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_cirrus_sink_finalize
 * ADDRESS  : 0x0040db58 .. 0x0040db82   (IDA ea 0x40db58)
 * SOURCE   : TwcCirrusSink.c:136
 * SUMMARY  : Chain up to the GObject finalize (class slot +24).
 * ------------------------------------------------------------------------- */
static void twc_cirrus_sink_finalize(GObject *obj)
{
  GObjectClass *parent = (GObjectClass *)
      g_type_check_class_cast((GTypeClass *)parent_class_1, G_TYPE_OBJECT);
  parent->finalize(obj);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_cirrus_sink_class_intern_init (GObject class init)
 * ADDRESS  : 0x0040db84 .. 0x0040dd41   (IDA ea 0x40db84)
 * SOURCE   : TwcCirrusSink.c:41
 * SUMMARY  : Install properties 1 "discard" (boolean, default FALSE, flags
 *            227) and 2 "debug-str" (string, default "" (.rdata 0x491160),
 *            flags 2), element metadata ("Cirrus Sink" / "Sink" / "Sink for
 *            Cirrus Card" / "Michael Rubinstein"), the `sinktemplate` pad
 *            template, and the vfuncs change_state (GstElement slot +140),
 *            event (+292 of the basesink class), render (+312), query (+288).
 *            The class also carries unreferenced handoff/preroll_handoff
 *            slots (+400/+404) from its basesink template lineage.
 * ------------------------------------------------------------------------- */
static void twc_cirrus_sink_class_intern_init(gpointer klass)
{
  GObjectClass *gobject_class = (GObjectClass *)
      g_type_check_class_cast((GTypeClass *)klass, G_TYPE_OBJECT);
  GstElementClass *element_class = (GstElementClass *)
      g_type_check_class_cast((GTypeClass *)klass, gst_element_get_type());
  GstBaseSinkClass *basesink_class = (GstBaseSinkClass *)
      g_type_check_class_cast((GTypeClass *)klass, gst_base_sink_get_type());
  GParamSpec *pspec;

  parent_class_1 = g_type_class_peek_parent(klass);
  gobject_class->set_property = twc_cirrus_sink_set_property;
  gobject_class->get_property = twc_cirrus_sink_get_property;

  /* property 2 first, then 1 (order as in the binary) */
  pspec = g_param_spec_string("debug-str", "debug-str", "debug command",
                              "", 2);
  g_object_class_install_property(gobject_class, 2, pspec);
  pspec = g_param_spec_boolean("discard", "discard", "Discard output", 0, 227);
  g_object_class_install_property(gobject_class, 1, pspec);

  gobject_class->finalize = twc_cirrus_sink_finalize;

  gst_element_class_set_static_metadata(element_class, "Cirrus Sink", "Sink",
                                        "Sink for Cirrus Card",
                                        "Michael Rubinstein");
  gst_element_class_add_pad_template(element_class,
      gst_static_pad_template_get(&sinktemplate));

  _gst_debug_register_funcptr(twc_cirrus_sink_change_state,
                              "twc_cirrus_sink_change_state");
  element_class->change_state = twc_cirrus_sink_change_state;   /* +140 */
  _gst_debug_register_funcptr(twc_cirrus_sink_event,
                              "twc_cirrus_sink_event");
  basesink_class->event  = twc_cirrus_sink_event;   /* +292 */
  _gst_debug_register_funcptr(twc_cirrus_sink_render,
                              "twc_cirrus_sink_render");
  basesink_class->render = twc_cirrus_sink_render;  /* +312 */
  _gst_debug_register_funcptr(twc_cirrus_sink_query,
                              "twc_cirrus_sink_query");
  basesink_class->query  = twc_cirrus_sink_query;   /* +288 */
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_cirrus_sink_query             (GstBaseSink vfunc)
 * ADDRESS  : 0x0040dd44 .. 0x0040de3e   (IDA ea 0x40dd44)
 * SOURCE   : TwcCirrusSink.c:483
 * SUMMARY  : LATENCY queries are logged ("Latency query") and chained;
 *            SEEKING queries are answered immediately (same format, no
 *            seeking: 0 .. 0 -> -1, -1) and return TRUE; everything else is
 *            chained to the basesink query (class slot +288).
 * ------------------------------------------------------------------------- */
static gboolean twc_cirrus_sink_query(GstBaseSink *bsink, GstQuery *query)
{
  GstQueryType type = query->type;
  GstFormat format;

  if ( type == GST_QUERY_LATENCY )
  {
    if ( GST_LEVEL_INFO <= _gst_debug_min )
      gst_debug_log(twc_cirrus_sink_debug, 4,
                    "../I2jGstLib/TwcCirrusSink.c", "twc_cirrus_sink_query",
                    499, 0, "Latency query");
  }
  else if ( type == GST_QUERY_SEEKING )
  {
    gint64 start_dummy, stop_dummy;
    gboolean seekable_dummy;
    gst_query_parse_seeking(query, &format, &seekable_dummy,
                            &start_dummy, &stop_dummy);
    /* raw renders the two gint64s as dword pairs: (0,0) and (-1,-1) */
    gst_query_set_seeking(query, format, 0, 0, -1);
    return 1;
  }
  {
    GstBaseSinkClass *parent = (GstBaseSinkClass *)
        g_type_check_class_cast((GTypeClass *)parent_class_1,
                                gst_base_sink_get_type());
    return parent->query(bsink, query);
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_cirrus_sink_render            (GstBaseSink vfunc)
 * ADDRESS  : 0x0040de40 .. 0x0040e7b7   (IDA ea 0x40de40)
 * SOURCE   : TwcCirrusSink.c:294
 * SUMMARY  : Hand one frame to the Blender driver.  Pipeline:
 *            1. honor "drop N" (drop_frames countdown),
 *            2. compute the launch margin (pts + latency - clock_now) and
 *               update the late/early/too-late counters; frames later than
 *               `too_late` ms are dropped,
 *            3. GET_FRAME ioctl -> driver frame buffer; copy the buffer's
 *               48-byte header, re-base the PTS to 27 MHz and add the sink
 *               latency, count skips (PTS gap ~= 900900 ticks/frame) and
 *               waits (get-frame latency > 10 ms),
 *            4. fill/copy the video and audio planes (flashPopMode builds
 *               test patterns instead of copying),
 *            5. PUT_FRAME ioctl; optional raw-audio capture ("audfile").
 * ------------------------------------------------------------------------- */
static GstFlowReturn twc_cirrus_sink_render(GstBaseSink *bsink, GstBuffer *buf)
{
  TwcCirrusSink *self = (TwcCirrusSink *)bsink;
  GstMapInfo map;
  GstClockTime pts;
  gint64 margin, margin_ms;
  gint64 get_ticks;

  if ( GST_LEVEL_INFO <= _gst_debug_min )
    gst_debug_log(twc_cirrus_sink_debug, 4,
                  "../I2jGstLib/TwcCirrusSink.c", "twc_cirrus_sink_render",
                  298, 0, "render");

  /* 1. manual frame-drop countdown (debug-str "drop N") */
  if ( self->drop_frames != 0 )
  {
    --self->drop_frames;                       /* pun: state_cond.p */
    return GST_FLOW_OK;
  }

  /* 2. launch margin (ns) */
  pts = buf->pts;
  margin = (gint64)(pts + gst_base_sink_get_latency(bsink))
         - (gint64)gst_clock_get_time(bsink->element.clock);
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(twc_cirrus_sink_debug, 5,
                  "../I2jGstLib/TwcCirrusSink.c", "twc_cirrus_sink_render",
                  316, 0, "Launch Margin %d ns.", (int)margin);
  self->last_launch_margin = margin;           /* pun: object.control_rate */
  margin_ms = margin / 1000000;
  if ( (unsigned __int64)(margin_ms + 50) > 0x64 )   /* |margin| > 50 ms */
  {
    if ( GST_LEVEL_FIXME <= _gst_debug_min )
      gst_debug_log(twc_cirrus_sink_debug, 3,
                    "../I2jGstLib/TwcCirrusSink.c", "twc_cirrus_sink_render",
                    322, 0, "Launch Margin %d ms.", (int)margin_ms);
    if ( margin_ms > 50 )
    {
      ++self->n_earlies;                       /* pun: state_lock.i[0] */
    }
    else if ( margin_ms < -50 )
    {
      ++self->n_lates;                         /* pun: object._gst_reserved[1] */
    }
    if ( margin_ms < -(gint64)self->too_late ) /* pun: state_cond.i[0] */
    {
      ++self->n_too_lates;                     /* pun: state_lock.p */
      return GST_FLOW_OK;                      /* too late: drop the frame */
    }
  }

  /* 3..5. driver round trip (skipped when discarding or device closed) */
  if ( self->blender_handle != (HANDLE)-1 && self->discard == 0 )
  {
    DWORD bytes_returned[3];
    BOOL ok;
    guint8 *mapped;
    gint64 put_ticks;

    gst_buffer_map(buf, &map, GST_MAP_READ);
    mapped = map.data;
    get_ticks = TwcShm_GetTicks().QuadPart;
    self->in_driver = 1;                       /* pun: state_lock.i[1];
                                                * also the ioctl opcode */
    ok = DeviceIoControl(self->blender_handle,
                         IOCTL_TWC_BLENDER_GET_FRAME,
                         NULL, 0,
                         &self->in_driver, 8,
                         bytes_returned, NULL);
    self->in_driver = 0;
    if ( ok != 0 )
    {
      /* driver frame buffer: blender_frame (the prms' frame pointer is
       * copied into blender_frame -- the puns "object.parent =
       * object.name") */
      guint8 *frame = (guint8 *)self->blender_frame;
      put_ticks = TwcShm_GetTicks().QuadPart;

      /* 48-byte header copy, then re-base the 27 MHz PTS field at frame+8 */
      memcpy(frame, mapped, 0x30u);
      {
        gint64 frame_pts = *(gint64 *)(frame + 8);
        frame_pts += 27 * gst_base_sink_get_latency(bsink) / 1000;
        *(gint64 *)(frame + 8) = frame_pts;

        /* skip detection on the 27 MHz PTS progression (1 frame = 900900
         * ticks at 29.97; the raw checks |gap - 810810| > 180180) */
        {
          gint64 gap = frame_pts - self->last_pts27;  /* pun: object.control_bindings */
          ++self->n_frames;                    /* pun: object.last_sync.lo */
          if ( self->n_frames != 1 )
          {
            if ( (unsigned __int64)(gap - 810810) > 0x2BFD4 )
            {
              ++self->n_skips;                 /* pun: object.last_sync.hi */
              if ( GST_LEVEL_WARNING <= _gst_debug_min )
                gst_debug_log(twc_cirrus_sink_debug, 2,
                              "../I2jGstLib/TwcCirrusSink.c",
                              "twc_cirrus_sink_render", 383, 0,
                              "skips=%d, total frames=%d, skipped=%f frames",
                              self->n_skips, self->n_frames,
                              (double)gap / 900900.0);
            }
          }
          self->last_pts27 = frame_pts;
        }
      }

      /* wait accounting for a slow get-frame */
      {
        gint64 waited = TwcShm_TicksToMs(put_ticks - get_ticks);
        if ( waited > 10 )
        {
          ++self->n_out_waits;                     /* pun: object._gst_reserved */
          if ( GST_LEVEL_WARNING <= _gst_debug_min )
            gst_debug_log(twc_cirrus_sink_debug, 2,
                          "../I2jGstLib/TwcCirrusSink.c",
                          "twc_cirrus_sink_render", 394, 0,
                          "waits=%d, total frames=%d, waited %d ms",
                          self->n_out_waits, self->n_frames, (int)waited);
        }
      }

      /* 4. video/audio planes */
      if ( self->flashPopMode != 0 )           /* pun: GObject.ref_count */
      {
        /* "flash pop" test patterns (fills recovered from the SSE stores at
         * 0x4916C0 = 0x80108010, 0x4916D0 = 0x80F080F0, 0x4916E0 = 0x7FFFFFFF):
         * a 172800-pixel fill of the video plane; on the wrap of the 0..150
         * animation counter (flashPopFrame, pun "object.object.qdata") also
         * 4 half-row stripes of 0x80F080F0 at +346112 and a 24-dword
         * 0x7FFFFFFF marker at +694912 in audio plane A. */
        guint32 *video = (guint32 *)(frame + 512);
        guint32 *p;
        unsigned int i;

        self->flashPopFrame = (self->flashPopFrame + 1 <= 150)
                            ? self->flashPopFrame + 1 : 0;

        /* video plane: 172800 dwords of 0x80108010 (scalar prologue/
         * epilogue around an SSE fill -- the original's vectorization) */
        p = video;
        {
          unsigned int align = -(((unsigned int)p & 0xF) >> 2) & 3;
          unsigned int vec_dwords = ((172800 - align) >> 2) & ~3u;
          __m128i pat = _mm_set1_epi32((int)0x80108010);
          __m128i *v;
          unsigned int k;
          for ( i = 0; i < align; ++i )
            p[i] = 0x80108010u;
          v = (__m128i *)(p + align);
          for ( k = 0; k < vec_dwords / 4; ++k )
            v[k] = pat;
          for ( i = align + vec_dwords; i != 172800; ++i )
            p[i] = 0x80108010u;
        }
        if ( self->flashPopFrame == 0 )
        {
          /* second-field top rows: 4 x 360-dword half-row stripes of
           * 0x80F080F0 (row stride 720 dwords) at +346112 */
          guint32 *q = (guint32 *)(frame + 346112);
          unsigned int row, j;
          for ( row = 0; row < 4; ++row )
          {
            for ( j = 0; j < 360; ++j )
              q[j] = 0x80F080F0u;
            q += 720;
          }
        }
        /* audio plane A is zeroed (12816 bytes) ... */
        memset(frame + 691712, 0, 0x3210u);
        if ( self->flashPopFrame == 0 )
        {
          /* ... then a 24-dword 0x7FFFFFFF marker at +694912 */
          guint32 *a = (guint32 *)(frame + 694912);
          unsigned int j;
          for ( j = 0; j < 24; ++j )
            a[j] = 0x7FFFFFFFu;
        }
      }
      else
      {
        /* straight copies: 691200-byte video plane and both 12816-byte
         * audio planes from the mapped buffer (+512 / +691712 / +705552;
         * the mapped source offsets are the same) */
        memcpy(frame + 512, mapped + 128, 0xA8C00u);
        memcpy(frame + 691712, mapped + 691712, 0x3210u);
        memcpy(frame + 705552, mapped + 705552, 0x3210u);
      }

      /* 5. PUT_FRAME */
      self->in_driver = 2;
      ok = DeviceIoControl(self->blender_handle,
                           IOCTL_TWC_BLENDER_PUT_FRAME,
                           &self->in_driver, 8,
                           NULL, 0,
                           bytes_returned, NULL);
      self->in_driver = 0;
      self->blender_frame = NULL;
      if ( ok == 0 && GST_LEVEL_ERROR <= _gst_debug_min )
      {
        DWORD err = GetLastError();
        gst_debug_log(twc_cirrus_sink_debug, 1,
                      "../I2jGstLib/TwcCirrusSink.c",
                      "twc_cirrus_sink_blender_put_frame", 676, 0,
                      "SendVideoFrame Error : %d", err);
      }
    }
    else
    {
      if ( GST_LEVEL_ERROR <= _gst_debug_min )
      {
        DWORD err = GetLastError();
        gst_debug_log(twc_cirrus_sink_debug, 1,
                      "../I2jGstLib/TwcCirrusSink.c",
                      "twc_cirrus_sink_blender_get_frame", 644, 0,
                      "GetVideoFrame Error : %d", err);
      }
      self->blender_frame = NULL;
    }
    gst_buffer_unmap(buf, &map);
  }

  /* optional raw audio capture (debug-str "audfile") */
  if ( self->audFile == 0 )                    /* pun: state_cond.i[1] */
    return GST_FLOW_OK;
  gst_buffer_map(buf, &map, GST_MAP_READ);
  {
    guint8 *mapped = map.data;
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(twc_cirrus_sink_debug, 5,
                    "../I2jGstLib/TwcCirrusSink.c", "twc_cirrus_sink_render",
                    469, 0, "vs=%d, as=%d",
                    (int)*(guint32 *)(mapped + 28),   /* header video size  */
                    (int)*(guint32 *)(mapped + 32));  /* header audio size  */
    fwrite(mapped + 691712, 8u, (size_t)*(guint32 *)(mapped + 32),
           self->audFile);
  }
  gst_buffer_unmap(buf, &map);
  return GST_FLOW_OK;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : cirrussink_init                  (GstPlugin plugin init)
 * ADDRESS  : 0x0040e7b8 .. 0x0040e890   (IDA ea 0x40e7b8)
 * SOURCE   : TwcCirrusSink.c:689
 * SUMMARY  : Create the "twccirrussink" debug category and register the
 *            element under GstBaseSink (class size 408, instance 552).
 * ------------------------------------------------------------------------- */
static gboolean cirrussink_init(GstPlugin *plugin)
{
  if ( twc_cirrus_sink_debug == NULL )
    twc_cirrus_sink_debug = (GstDebugCategory *)
        _gst_debug_category_new("twccirrussink", 0,
                                "Sink Element for the Cirrus Card");
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    GType v = g_type_register_static_simple(
        gst_base_sink_get_type(), g_intern_static_string("TwcCirrusSink"),
        408, twc_cirrus_sink_class_intern_init,
        552, (GInstanceInitFunc)twc_cirrus_sink_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v);
  }
  return gst_element_register(plugin, "twccirrussink", 0,
                              (GType)g_define_type_id__volatile);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_cirrus_sink_event            (GstBaseSink vfunc)
 * ADDRESS  : 0x0040e890 .. 0x0040e9b0   (IDA ea 0x40e890)
 * SOURCE   : TwcCirrusSink.c:265
 * SUMMARY  : Log "Latency event" on GST_EVENT_LATENCY and chain to the
 *            basesink event handler (class slot +292).
 * ------------------------------------------------------------------------- */
static gboolean twc_cirrus_sink_event(GstBaseSink *bsink, GstEvent *event)
{
  GstBaseSinkClass *parent;

  twc_cirrus_sink_get_type();                  /* (inlined once-init) */
  if ( event->type == GST_EVENT_LATENCY && GST_LEVEL_INFO <= _gst_debug_min )
    gst_debug_log(twc_cirrus_sink_debug, 4,
                  "../I2jGstLib/TwcCirrusSink.c", "twc_cirrus_sink_event",
                  271, 0, "Latency event");
  parent = (GstBaseSinkClass *)
      g_type_check_class_cast((GTypeClass *)parent_class_1,
                              gst_base_sink_get_type());
  return parent->event(bsink, event);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_cirrus_sink_change_state     (GstElement vfunc)
 * ADDRESS  : 0x0040e9b0 .. 0x0040ec5f   (IDA ea 0x40e9b0)
 * SOURCE   : TwcCirrusSink.c:513
 * SUMMARY  : NULL->READY opens \\.\TS_II_BUS\Blender (GENERIC_READ|WRITE,
 *            share-mode 3, OPEN_EXISTING, flags 0x40000000) and issues the
 *            BlenderStart IOCTL (0x22248A); READY->NULL closes the handle.
 *            Failures log "Unable to open the Blender device. %d" /
 *            "BlenderStart() Error : %d" (helpers twc_cirrus_sink_blender_
 *            open c:572/576 and _start c:601).  Chains to the parent
 *            change_state (hard-coded transition 10 on the up-going path).
 * ------------------------------------------------------------------------- */
static GstStateChangeReturn twc_cirrus_sink_change_state(
    GstElement *element, GstStateChange transition)
{
  TwcCirrusSink *self = (TwcCirrusSink *)element;
  GstElementClass *parent;

  twc_cirrus_sink_get_type();                  /* (inlined once-init) */
  if ( transition == GST_STATE_CHANGE_NULL_TO_READY )
  {
    HANDLE h = CreateFileA("\\\\.\\TS_II_BUS\\Blender",
                           0xC0000000u, 3u, NULL, 3u, 0x40000000u, NULL);
    self->blender_handle = h;
    if ( h == (HANDLE)-1 )
    {
      if ( GST_LEVEL_ERROR <= _gst_debug_min )
        gst_debug_log(twc_cirrus_sink_debug, 1,
                      "../I2jGstLib/TwcCirrusSink.c",
                      "twc_cirrus_sink_blender_open", 572, 0,
                      "Unable to open the Blender device. %d",
                      (int)GetLastError());
    }
    else
    {
      DWORD bytes_returned[7];
      if ( GST_LEVEL_INFO <= _gst_debug_min )
        gst_debug_log(twc_cirrus_sink_debug, 4,
                      "../I2jGstLib/TwcCirrusSink.c",
                      "twc_cirrus_sink_blender_open", 576, 0,
                      "Blender device is open Successfully..");
      if ( DeviceIoControl(self->blender_handle, IOCTL_TWC_BLENDER_START,
                           NULL, 0, NULL, 0, bytes_returned, NULL) == 0
        && GST_LEVEL_ERROR <= _gst_debug_min )
        gst_debug_log(twc_cirrus_sink_debug, 1,
                      "../I2jGstLib/TwcCirrusSink.c",
                      "twc_cirrus_sink_blender_start", 601, 0,
                      "BlenderStart() Error : %d", (int)GetLastError());
    }
    parent = (GstElementClass *)
        g_type_check_class_cast((GTypeClass *)parent_class_1,
                                gst_element_get_type());
    return parent->change_state(element, 10);  /* GST_STATE_CHANGE_NULL_TO_READY */
  }
  else
  {
    GstStateChangeReturn ret;
    parent = (GstElementClass *)
        g_type_check_class_cast((GTypeClass *)parent_class_1,
                                gst_element_get_type());
    ret = parent->change_state(element, transition);
    if ( transition == GST_STATE_CHANGE_READY_TO_NULL )
    {
      if ( self->blender_handle != (HANDLE)-1 )
        CloseHandle(self->blender_handle);
      self->blender_handle = (HANDLE)-1;
    }
    return ret;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_cirrus_sink_get_property
 * ADDRESS  : 0x0040ec60 .. 0x0040ed96   (IDA ea 0x40ec60)
 * SOURCE   : TwcCirrusSink.c:236
 * SUMMARY  : Read "discard"; any other id (including "debug-str") logs the
 *            G_OBJECT_WARN_INVALID_PROPERTY_ID message (c:248).
 * ------------------------------------------------------------------------- */
static void twc_cirrus_sink_get_property(GObject *object, guint prop_id,
                                         GValue *value, GParamSpec *pspec)
{
  TwcCirrusSink *self = (TwcCirrusSink *)object;

  twc_cirrus_sink_get_type();                  /* (inlined once-init) */
  if ( prop_id == 1 )
  {
    g_value_set_boolean(value, self->discard);
  }
  else
  {
    g_log(0, 16,
          "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
          "../I2jGstLib/TwcCirrusSink.c:248",
          "property", prop_id, pspec->name,
          g_type_name(G_TYPE_FROM_INSTANCE(pspec)),
          g_type_name(G_TYPE_FROM_INSTANCE(object)));
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_cirrus_sink_set_property
 * ADDRESS  : 0x0040ed98 .. 0x0040f08d   (IDA ea 0x40ed98)
 * SOURCE   : TwcCirrusSink.c:212
 * SUMMARY  : "discard" sets the flag.  "debug-str" is the debug console:
 *              dump          print the 9-line statistics block
 *              drop <n>      drop the next n frames
 *              too_late <n>  set the late-drop threshold (ms)
 *              audfile       toggle raw PCM capture to "Audio.pcm"
 *            (else "Unknown cmd").  Invalid ids log the property warning
 *            (c:227).
 * ------------------------------------------------------------------------- */
static void twc_cirrus_sink_set_property(GObject *object, guint prop_id,
                                         const GValue *value,
                                         GParamSpec *pspec)
{
  TwcCirrusSink *self = (TwcCirrusSink *)object;

  twc_cirrus_sink_get_type();                  /* (inlined once-init) */
  if ( prop_id == 1 )
  {
    self->discard = g_value_get_boolean(value);
  }
  else if ( prop_id == 2 )
  {
    const gchar *cmd = g_value_get_string(value);
    if ( g_str_has_prefix(cmd, "dump") != 0 )
    {
      g_printerr("last_pts27:    %d\n"
                 "n_frames:      %d\n"
                 "n_skips:       %d\n"
                 "n_waits:       %d\n"
                 "n_lates:       %d\n"
                 "n_too_lates:   %d\n"
                 "n_earlies:     %d\n"
                 "launch_margin  %3.3f ms.\n"
                 "in_driver      %d\n",
                 (int)self->last_pts27,
                 self->n_frames,
                 self->n_skips,
                 self->n_out_waits,
                 self->n_lates,
                 self->n_too_lates,
                 self->n_earlies,
                 (double)self->last_launch_margin / 1000000.0,
                 self->in_driver);
    }
    else if ( g_str_has_prefix(cmd, "drop") != 0 )
    {
      int n = 1;
      sscanf(cmd + 4, "%d", &n);
      self->drop_frames = n;
    }
    else if ( g_str_has_prefix(cmd, "too_late") != 0 )
    {
      int n = 1;
      sscanf(cmd + 8, "%d", &n);
      self->too_late = n;
    }
    else if ( g_str_has_prefix(cmd, "audfile") != 0 )
    {
      FILE *stream = self->audFile;
      if ( stream != NULL )
      {
        self->audFile = NULL;
        fclose(stream);
        g_printerr("Closed\n");
      }
      else
      {
        self->audFile = fopen("Audio.pcm", "wb");
        if ( self->audFile != NULL )
          g_printerr("Opened Audio.pcm\n");
      }
    }
    else
    {
      g_printerr("Unknown cmd\n");
    }
  }
  else
  {
    g_log(0, 16,
          "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
          "../I2jGstLib/TwcCirrusSink.c:227",
          "property", prop_id, pspec->name,
          g_type_name(G_TYPE_FROM_INSTANCE(pspec)),
          g_type_name(G_TYPE_FROM_INSTANCE(object)));
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_cirrus_sink_get_type
 * ADDRESS  : 0x0040f090 .. 0x0040f119   (IDA ea 0x40f090)
 * SOURCE   : TwcCirrusSink.c:41
 * SUMMARY  : G_DEFINE_TYPE accessor: "TwcCirrusSink" under GstBaseSink,
 *            class size 408, instance size 552.
 * ------------------------------------------------------------------------- */
GType twc_cirrus_sink_get_type(void)
{
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    GType v = g_type_register_static_simple(
        gst_base_sink_get_type(), g_intern_static_string("TwcCirrusSink"),
        408, twc_cirrus_sink_class_intern_init,
        552, (GInstanceInitFunc)twc_cirrus_sink_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v);
  }
  return (GType)g_define_type_id__volatile;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcCirrusSink_SetFlashPop
 * ADDRESS  : 0x0040f11c .. 0x0040f12b   (IDA ea 0x40f11c)
 * SOURCE   : TwcCirrusSink.c:256
 * SUMMARY  : Arm/disarm the flash-pop test pattern (debug hook).
 * ------------------------------------------------------------------------- */
void TwcCirrusSink_SetFlashPop(TwcCirrusSink *self, gboolean flashPopMode)
{
  self->flashPopMode = flashPopMode;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_cirrus_sink_install
 * ADDRESS  : 0x0040f12c .. 0x0040f197   (IDA ea 0x40f12c)
 * SOURCE   : TwcCirrusSink.c:702
 * SUMMARY  : gst_plugin_register_static() wrapper for plugin "twccirrussink"
 *            ("Sink Element for the Cirrus Card").
 * ------------------------------------------------------------------------- */
void twc_cirrus_sink_install(void)
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twccirrussink",
         "Sink Element for the Cirrus Card",
         cirrussink_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install CirrusSink\n");
}
