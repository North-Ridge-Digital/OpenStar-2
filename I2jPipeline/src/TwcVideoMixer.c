/* ===========================================================================
 * TwcVideoMixer.c - "twcvideomixer" / "Video mixer 2": TWC-enhanced fork of
 *              the gst-plugins-bad videomixer2 element (TWC IntelliStar 2 HD
 *              I2 Pipeline, I2jGstLib).  Composites N request "sink_%u" pads
 *              (TwcVideoMixerPad: xpos/ypos/zorder/alpha) onto one "src"
 *              stream over a selectable background (checker/black/white/
 *              transparent), using per-format blend/overlay/fill function
 *              tables from TwcVideoMixerBlend.c and a GstCollectPads-based
 *              frame pump with QoS accounting.
 *
 * ELEMENT INVENTORY (from gst_videomixer2_class_intern_init / install)
 *   Element name : "twcvideomixer" (gst_element_register, rank 128; also
 *                  gst_plugin_register_static "twcvideomixer" v0.0.1, LGPL,
 *                  "Twc", http://weather.com/, description
 *                  "VideoMixer w/twc enhancements"; the failure message
 *                  reads "Failed to install AudioMixer\n" - kept faithful)
 *   GType name   : "TwcVideoMixer" (parent gst_element_get_type(); class
 *                  248 B / instance 592 B) + GstChildProxy interface
 *                  (children = the request pads).
 *   Pad GType    : "TwcVideoMixerPad" (parent gst_pad_get_type(); class
 *                  116 B / instance 448 B)
 *   Klass        : "Filter/Editor/Video"
 *   Description  : "Mix multiple video streams"
 *   Properties (element):
 *     1 "debug-str"  string, default "", G_PARAM_WRITABLE ("debug command":
 *                    "dump" prints "Video mixer:\n", "dp %d %d" arms the
 *                    pixel-probe dump at (dp_x, dp_y))
 *     2 "background" enum "TwcVideoMixer2Background" { CHECKER=0, BLACK=1,
 *                    WHITE=2, TRANSPARENT=3 }, default CHECKER (set in init),
 *                    G_PARAM_READWRITE
 *     3 "log-perf"   uint [0..G_MAXUINT], default 0, G_PARAM_READWRITE
 *   Properties (request pad):
 *     1 "zorder" uint [0..10000], default 0   (re-sorts mix->sinkpads)
 *     2 "xpos"   int [G_MININT..G_MAXINT], default 0
 *     3 "ypos"   int [G_MININT..G_MAXINT], default 0
 *     4 "alpha"  double [0.0..1.0], default 1.0
 *   Pads         : static "src" (src_factory_3); request "sink_%u"
 *                  (sink_factory_4).
 *   Debug class  : "twcvideomixer" ("video mixer")
 *
 * Pump: gst_videomixer2_collected (GstCollectPads collected callback) picks
 * the output frame span from the queued per-pad buffers, calls
 * gst_videomixer2_blend_buffers (background fill, then blend/overlay each
 * input at xpos/ypos with its alpha; pad 0 at 0,0 with matching geometry is
 * memcpy'd as the base), and pushes the result.  QoS state (proportion,
 * earliest_time, qos_processed/qos_dropped) comes from the src QoS event.
 *
 * Key data structures (DWARF, include_raw/hd/types_twc.h:1073-1131)
 *   TwcVideoMixer (592 B) / TwcVideoMixerPad (448 B) /
 *   GstVideoMixer2Collect (176 B, .c:144): collect data + mixpad + queued/
 *     buffer + start_time/end_time.  Blend/fill vtables from
 *     ../I2jGstLib/TwcVideoMixerBlend.h (BlendFunction etc.).
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcVideoMixer.c / TwcVideoMixer.h
 * Refined from: decomp_raw/hd/TwcVideoMixer.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <stdio.h>   /* sscanf */
#include <string.h>  /* memcpy/memset/strcmp/strlen */
#include <glib.h>    /* GObject/glib */
#include <gst/gst.h> /* GStreamer-1.0 */
#include <gst/video/video.h>
#include "TwcVideoMixer.h" /* reconstructed companion header (types) */
#include "TwcVideoMixerBlend.h" /* TwcVideoMixerBlend_GetFunctions */

/* G_OBJECT_WARN_INVALID_PROPERTY_ID as expanded in the original build, with
 * its G_STRLOC string literal kept verbatim (it names the original path). */
#define TWC_WARN_INVALID_PROPERTY_ID(loc, object, prop_id, pspec) \
  g_log(NULL, G_LOG_LEVEL_WARNING, "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'", \
        (loc), "property", (guint)(prop_id), (pspec)->name, \
        G_PARAM_SPEC_TYPE_NAME(pspec), G_OBJECT_TYPE_NAME(object))

static gpointer parent_class_14;        /* raw name (mixer parent class) */
static gpointer gst_videomixer2_pad_parent_class;
static GType twc_video_mixer_type_id;     /* raw: g_define_type_id__volatile_17348 */
static GType twc_video_mixer_pad_type_id; /* raw: g_define_type_id__volatile_17170 */
static GType background_enum_type;        /* raw: video_mixer_background_type_17335 */
/* video_mixer_background (:603, .rdata 0x4a1b60), values read from the exe */
static const GEnumValue background_enum_values[] = {
  { 0, "Checker pattern", "checker" },
  { 1, "Black", "black" },
  { 2, "White", "white" },
  { 3, "Transparent Background to enable further mixing", "transparent" },
  { 0, NULL, NULL }
};
static GstDebugCategory *gst_videomixer2_debug;
/* src_factory (TwcVideoMixer.c:125, .data 0x48dc20) */
static GstStaticPadTemplate src_factory_3 = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/x-raw, format = (string)  { AYUV, BGRA, ARGB, RGBA, ABGR, Y444, Y42B, YUY2, UYVY,    YVYU, I420, YV12, NV12, NV21, Y41B, RGB, BGR, xRGB, xBGR,    RGBx, BGRx } , width = (int) [ 1, max ], height = (int) [ 1, max ], framerate = (fraction) [ 0, max ]"));
/* sink_factory (TwcVideoMixer.c:131, .data 0x48dc60) */
static GstStaticPadTemplate sink_factory_4 = GST_STATIC_PAD_TEMPLATE("sink_%u", GST_PAD_SINK, GST_PAD_REQUEST,
    GST_STATIC_CAPS("video/x-raw, format = (string)  { AYUV, BGRA, ARGB, RGBA, ABGR, Y444, Y42B, YUY2, UYVY,    YVYU, I420, YV12, NV12, NV21, Y41B, RGB, BGR, xRGB, xBGR,    RGBx, BGRx } , width = (int) [ 1, max ], height = (int) [ 1, max ], framerate = (fraction) [ 0, max ]"));

int pad_zorder_compare(const TwcVideoMixerPad *pad1, const TwcVideoMixerPad *pad2);
void gst_videomixer2_pad_init(TwcVideoMixerPad *mixerpad);
void gst_videomixer2_child_proxy_init(gpointer g_iface, gpointer iface_data);
GstFlowReturn gst_videomixer2_blend_buffers(TwcVideoMixer *mix, GstClockTime output_start_time, GstClockTime output_end_time, GstBuffer **outbuf);
gboolean gst_videomixer2_push_sink_event(TwcVideoMixer *mix, GstEvent *event);
static gboolean forward_event_func(GValue *item, GValue *ret, GstEvent *event); /* body forward_event_func_0 */
void gst_videomixer2_pad_class_intern_init(gpointer klass);
void gst_videomixer2_collect_free(GstCollectData *data);
void gst_videomixer2_reset_qos(TwcVideoMixer *mix);
void gst_videomixer2_reset(TwcVideoMixer *mix);
void gst_videomixer2_init(TwcVideoMixer *mix);
GstFlowReturn gst_videomixer2_sink_clip(GstCollectPads *pads, GstCollectData *data, GstBuffer *buf, GstBuffer **outbuf, TwcVideoMixer *mix);
gboolean gst_videomixer2_sink_query(GstCollectPads *pads, GstCollectData *cdata, GstQuery *query, TwcVideoMixer *mix);
void gst_videomixer2_class_intern_init(gpointer klass);
void gst_videomixer2_pad_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec);
void gst_videomixer2_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec);
void gst_videomixer2_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec);
void gst_videomixer2_finalize(GObject *o);
static gboolean plugin_init(GstPlugin *plugin); /* body plugin_init_4 */
guint gst_videomixer2_child_proxy_get_children_count(GstChildProxy *child_proxy);
GObject *gst_videomixer2_child_proxy_get_child_by_index(GstChildProxy *child_proxy, guint index);
gboolean gst_videomixer2_src_query(GstPad *pad, GstObject *parent, GstQuery *query);
GstStateChangeReturn gst_videomixer2_change_state(GstElement *element, GstStateChange transition);
GstPad *gst_videomixer2_request_new_pad(GstElement *element, GstPadTemplate *templ, const gchar *req_name, const GstCaps *caps);
void gst_videomixer2_pad_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec);
GstFlowReturn gst_videomixer2_collected(GstCollectPads *pads, TwcVideoMixer *mix);
gboolean gst_videomixer2_update_src_caps(TwcVideoMixer *mix);
gboolean gst_videomixer2_sink_event(GstCollectPads *pads, GstCollectData *cdata, GstEvent *event, TwcVideoMixer *mix);
gboolean gst_videomixer2_src_event(GstPad *pad, GstObject *parent, GstEvent *event);
GType gst_videomixer2_pad_get_type(void);
GType gst_videomixer2_get_type(void);
void gst_videomixer2_release_pad(GstElement *element, GstPad *pad);
void twc_video_mixer_install(void);



/* ===========================================================================
 * FUNCTION : pad_zorder_compare
 * ADDRESS  : 0x0044a27c .. 0x0044a291   (IDA ea 0x44a27c)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:513   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x134a34
 * STATUS   : ok (hexrays)
 * SUMMARY  : GCompareFunc over two pads' zorder (used to keep mix->sinkpads back-to-front).
 * ========================================================================= */
int __cdecl pad_zorder_compare(const TwcVideoMixerPad *pad1, const TwcVideoMixerPad *pad2)
{
  return pad1->zorder - pad2->zorder;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_pad_init
 * ADDRESS  : 0x0044a294 .. 0x0044a2bf   (IDA ea 0x44a294)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:579   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x134a8c
 * STATUS   : ok (hexrays)
 * SUMMARY  : Request-pad defaults: zorder 0, xpos 0, ypos 0, alpha 1.0.
 * ========================================================================= */
void __cdecl gst_videomixer2_pad_init(TwcVideoMixerPad *mixerpad)
{
  mixerpad->zorder = 0;
  mixerpad->xpos = 0;
  mixerpad->ypos = 0;
  mixerpad->alpha = 1.0;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_child_proxy_init
 * ADDRESS  : 0x0044a2c0 .. 0x0044a321   (IDA ea 0x44a2c0)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2292   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x134acf
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstChildProxy interface init: get_child_by_index + get_children_count vfuncs (children = request pads).
 * ========================================================================= */
void __cdecl gst_videomixer2_child_proxy_init(gpointer g_iface, gpointer iface_data)
{
  if ( GST_LEVEL_INFO <= _gst_debug_min )
    gst_debug_log(
      gst_videomixer2_debug,
      4,
      "../I2jGstLib/TwcVideoMixer.c",
      "gst_videomixer2_child_proxy_init",
      2296,
      0,
      "intializing child proxy interface");
  *((guint32 *)g_iface + 3) = gst_videomixer2_child_proxy_get_child_by_index;
  *((guint32 *)g_iface + 4) = gst_videomixer2_child_proxy_get_children_count;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_blend_buffers
 * ADDRESS  : 0x0044a324 .. 0x0044a8a8   (IDA ea 0x44a324)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:910   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x134c75
 * STATUS   : ok (hexrays)
 * SUMMARY  : Compose one output frame: take a buffer from "...Pool"/bufferPool, stamp pts/duration, fill the background (black 16/128/128, white 240/128/128, checker, or transparent -> overlay blend), then blend each queued input at xpos/ypos/alpha (pad 0 at 0,0 full-size is memcpy'd as base; dp_queued arms the yuva pixel-probe "vm: x=%d, y=%d ..." dump).
 * ========================================================================= */
/* NOTE (Hex-Rays): the blend call passes pad->alpha as a COERCE'd double
 * in two dwords; pix/pix_0 are the mapped frame row pointers (GstVideoFrame
 * at outframe/frame, with v39/v40 = out and v43/v44 = in geometry). */
GstFlowReturn gst_videomixer2_blend_buffers(
        TwcVideoMixer *mix,
        GstClockTime output_start_time,
        GstClockTime output_end_time,
        GstBuffer **outbuf)
{
  gsize size = mix->info.size;
  GstBuffer *buf = NULL;
  GstVideoFrame outframe;
  GstVideoFrame frame;
  BlendFunction composite;
  GSList *l;
  int i;

  if ( mix->bufferPool == NULL )
  {
    /* lazily created private pool (0x44a7d0..0x44a890) */
    GstStructure *config;
    GstCaps *caps;
    GstAllocationParams params;

    mix->bufferPool = gst_buffer_pool_new();
    config = gst_buffer_pool_get_config(mix->bufferPool);
    caps = gst_pad_get_current_caps(mix->srcpad);
    gst_buffer_pool_config_set_params(config, caps, size, 1, 0);
    if ( caps != NULL )
      gst_caps_unref(caps);
    gst_allocation_params_init(&params);
    params.align = 15;
    params.prefix = 0;
    params.padding = 0;
    params.flags = 0;
    gst_buffer_pool_config_set_allocator(config, NULL, &params);
    gst_buffer_pool_set_config(mix->bufferPool, config);
    gst_buffer_pool_set_active(mix->bufferPool, TRUE);   /* 0x44a87f */
  }
  gst_buffer_pool_acquire_buffer(mix->bufferPool, &buf, NULL);
  *outbuf = buf;
  GST_BUFFER_PTS(buf) = output_start_time;
  GST_BUFFER_DURATION(buf) = output_end_time - output_start_time;
  gst_video_frame_map(&outframe, &mix->info, buf, GST_MAP_READWRITE);

  composite = mix->blend;
  switch ( mix->background )
  {
    case VIDEO_MIXER2_BACKGROUND_CHECKER:
      mix->fill_checker(&outframe);
      break;
    case VIDEO_MIXER2_BACKGROUND_BLACK:
      mix->fill_color(&outframe, 16, 128, 128);
      break;
    case VIDEO_MIXER2_BACKGROUND_WHITE:
      mix->fill_color(&outframe, 240, 128, 128);
      break;
    case VIDEO_MIXER2_BACKGROUND_TRANSPARENT:
      composite = mix->overlay;
      break;
    default:
      break;
  }

  for ( l = mix->sinkpads, i = 0; l != NULL; l = l->next, i++ )
  {
    TwcVideoMixerPad *pad = (TwcVideoMixerPad *)l->data;
    GstVideoMixer2Collect *mixcol = pad->mixcol;
    GstClockTime timestamp;
    gint64 stream_time;
    guint32 *pix, *opix;

    if ( mixcol->buffer == NULL )
      continue;
    timestamp = GST_BUFFER_PTS(mixcol->buffer);
    if ( i <= 3 )
      mix->pts[i] = timestamp;
    stream_time = gst_segment_to_stream_time(&mixcol->collect.segment, GST_FORMAT_TIME, timestamp);
    if ( GST_CLOCK_TIME_IS_VALID(stream_time) )
      gst_object_sync_values(GST_OBJECT(pad), stream_time);

    if ( !gst_video_frame_map(&frame, &pad->info, mixcol->buffer, GST_MAP_READ) )
    {
      if ( GST_LEVEL_WARNING <= _gst_debug_min )
        gst_debug_log(gst_videomixer2_debug, GST_LEVEL_WARNING, "../I2jGstLib/TwcVideoMixer.c",
                      "gst_videomixer2_blend_buffers", 1007, (GObject *)mix, "Can't map input frame.");
      continue;
    }
    pix  = (guint32 *)GST_VIDEO_FRAME_PLANE_DATA(&frame, 0);
    opix = (guint32 *)GST_VIDEO_FRAME_PLANE_DATA(&outframe, 0);

    if ( mix->dp_queued )
    {
      if ( i > 3 )
        goto blend;
      mix->dp_in[i] = pix[mix->dp_x + GST_VIDEO_FRAME_WIDTH(&frame) * mix->dp_y];
    }
    if ( i == 0 )
    {
      /* first pad at the origin with the output geometry: plain copy as base */
      if ( pad->xpos == 0 && pad->ypos == 0
        && GST_VIDEO_FRAME_WIDTH(&frame) == GST_VIDEO_FRAME_WIDTH(&outframe)
        && GST_VIDEO_FRAME_HEIGHT(&frame) == GST_VIDEO_FRAME_HEIGHT(&outframe) )
      {
        memcpy(opix, pix, 4 * GST_VIDEO_FRAME_HEIGHT(&frame) * GST_VIDEO_FRAME_WIDTH(&frame));
        gst_video_frame_unmap(&frame);
        continue;
      }
      mix->fill_color(&outframe, 16, 128, 128);
    }
blend:
    composite(&frame, pad->xpos, pad->ypos, pad->alpha, &outframe);
    gst_video_frame_unmap(&frame);
  }

  if ( mix->dp_queued )
  {
    guint32 in0 = mix->dp_in[0];
    guint32 in1 = mix->dp_in[1];
    guint32 out = ((guint32 *)GST_VIDEO_FRAME_PLANE_DATA(&outframe, 0))
                    [mix->dp_x + mix->dp_y * GST_VIDEO_FRAME_WIDTH(&outframe)];
    g_printerr(
      "vm: x=%d, y=%d yuva(%d,%d,%d %d) + yuva(%d,%d,%d %d) = yuva(%d,%d,%d %d)\n",
      mix->dp_x, mix->dp_y,
      (guint8)(in0 >> 8), (guint8)(in0 >> 16), (guint8)(in0 >> 24), (guint8)in0,
      (guint8)(in1 >> 8), (guint8)(in1 >> 16), (guint8)(in1 >> 24), (guint8)in1,
      (guint8)(out >> 8), (guint8)(out >> 16), (guint8)(out >> 24), (guint8)out);
    mix->dp_queued = 0;
  }
  gst_video_frame_unmap(&outframe);
  return GST_FLOW_OK;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_push_sink_event
 * ADDRESS  : 0x0044a8a8 .. 0x0044a979   (IDA ea 0x44a8a8)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2029   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13519f
 * STATUS   : ok (hexrays)
 * SUMMARY  : Forward an event to all sink pads via gst_iterator_fold(forward_event_func); returns the AND of the per-pad results.
 * ========================================================================= */
gboolean gst_videomixer2_push_sink_event(TwcVideoMixer *mix, GstEvent *event)
{
  const char *name; // eax
  int v5; // ebp
  GValue vret; // [esp+38h] [ebp-34h] BYREF

  memset(&vret, 0, sizeof(vret));
  if ( GST_LEVEL_LOG <= _gst_debug_min )
  {
    name = (const char *)gst_event_type_get_name(event->type);
    gst_debug_log(
      gst_videomixer2_debug,
      6,
      "../I2jGstLib/TwcVideoMixer.c",
      "gst_videomixer2_push_sink_event",
      2035,
      mix,
      "Forwarding event %p (%s)",
      event,
      name);
  }
  g_value_init(&vret, 20);
  g_value_set_boolean((GObject *)&vret, 1u);
  v5 = gst_element_iterate_sink_pads(mix);
  gst_iterator_fold(v5, forward_event_func, &vret, event);
  gst_iterator_free(v5);
  gst_mini_object_unref(event);
  return g_value_get_boolean(&vret);
}

/* ===========================================================================
 * FUNCTION : forward_event_func
 * ADDRESS  : 0x0044a97c .. 0x0044aad0   (IDA ea 0x44a97c)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2012   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1353a3
 * STATUS   : ok (hexrays)
 * SUMMARY  : Iterator fold step: ref + gst_pad_push_event the event to one sink pad, clear the result GValue on failure.
 * ========================================================================= */
static gboolean forward_event_func(GValue *item, GValue *ret, GstEvent *event)
{
  GstPad *object; // esi
  const char *name; // eax
  const char *v5; // eax
  const char *v7; // eax

  object = (GstPad *)g_value_get_object(item);
  gst_mini_object_ref(event);
  if ( GST_LEVEL_LOG <= _gst_debug_min )
  {
    name = (const char *)gst_event_type_get_name(event->type);
    gst_debug_log(
      gst_videomixer2_debug,
      6,
      "../I2jGstLib/TwcVideoMixer.c",
      "forward_event_func",
      2016,
      object,
      "About to send event %s",
      name);
  }
  if ( gst_pad_push_event(object, (GstObject *)event) != 0 )
  {
    if ( GST_LEVEL_LOG <= _gst_debug_min )
    {
      v5 = (const char *)gst_event_type_get_name(event->type);
      gst_debug_log(
        gst_videomixer2_debug,
        6,
        "../I2jGstLib/TwcVideoMixer.c",
        "forward_event_func",
        2023,
        object,
        "Sent event  %p (%s).",
        event,
        v5);
    }
    return 1;
  }
  g_value_set_boolean((GObject *)ret, 0);
  if ( _gst_debug_min < GST_LEVEL_WARNING )
    return 1;
  v7 = (const char *)gst_event_type_get_name(event->type);
  gst_debug_log(
    gst_videomixer2_debug,
    2,
    "../I2jGstLib/TwcVideoMixer.c",
    "forward_event_func",
    2020,
    object,
    "Sending event  %p (%s) failed.",
    event,
    v7);
  return 1;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_pad_class_intern_init
 * ADDRESS  : 0x0044aad0 .. 0x0044ac30   (IDA ea 0x44aad0)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:170   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13563e
 * STATUS   : ok (hexrays)
 * SUMMARY  : Request-pad class init: set/get_property + install "zorder"/"xpos"/"ypos"/"alpha" (flags 739 = READWRITE|LAX_VALIDATION|...).
 * ========================================================================= */
void __cdecl gst_videomixer2_pad_class_intern_init(gpointer klass)
{
  int v1; // eax
  int v2; // eax
  int v3; // eax
  int v4; // eax

  gst_videomixer2_pad_parent_class = (gpointer)g_type_class_peek_parent(klass);
  *((guint32 *)klass + 3) = gst_videomixer2_pad_set_property;
  *((guint32 *)klass + 4) = gst_videomixer2_pad_get_property;
  v1 = g_param_spec_uint("zorder", "Z-Order", "Z Order of the picture", 0, 10000, 0, 739);
  g_object_class_install_property(klass, 1, v1);
  v2 = g_param_spec_int("xpos", "X Position", "X Position of the picture", 0x80000000, 0x7FFFFFFF, 0, 739);
  g_object_class_install_property(klass, 2, v2);
  v3 = g_param_spec_int("ypos", "Y Position", "Y Position of the picture", 0x80000000, 0x7FFFFFFF, 0, 739);
  g_object_class_install_property(klass, 3, v3);
  v4 = g_param_spec_double(
         "alpha",
         "Alpha",
         "Alpha of the picture",
         0.0,
         1.0,
         1.0,
         739);
  g_object_class_install_property(klass, 4, v4);
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_collect_free
 * ADDRESS  : 0x0044ac30 .. 0x0044ac50   (IDA ea 0x44ac30)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:173   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13587a
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstCollectPads destroy-notify: drop the collect data's queued buffer.
 * ========================================================================= */
void __cdecl gst_videomixer2_collect_free(GstCollectData *data)
{
  gst_mini_object_replace(&data[1].buffer, 0);
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_reset_qos
 * ADDRESS  : 0x0044ac50 .. 0x0044ad5e   (IDA ea 0x44ac50)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:650   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1359d1
 * STATUS   : ok (hexrays)
 * SUMMARY  : Reset QoS accounting: proportion = 0.5, earliest_time = -1, qos_dropped/processed = 0 (logs the "Updating QoS: ..." line).
 * ========================================================================= */
void gst_videomixer2_reset_qos(TwcVideoMixer *mix)
{
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      gst_videomixer2_debug,
      5,
      "../I2jGstLib/TwcVideoMixer.c",
      "gst_videomixer2_update_qos",
      632,
      mix,
      "Updating QoS: proportion %lf, diff %s%u:%02u:%02u.%09u, timestamp %u:%02u:%02u.%09u",
      0.5,
      "",
      0,
      0,
      0,
      0,
      99,
      99,
      99,
      999999999);
  g_mutex_lock(&mix->element.object.lock);
  mix->proportion = 0.5;   /* stored as dwords 0, 0x3FE00000 */
  mix->earliest_time = ((guint64)(guint32)(-1) << 32) | (guint32)(-1);
  g_mutex_unlock(&mix->element.object.lock);
  mix->qos_dropped = ((guint64)(guint32)(0) << 32) | (guint32)(0);
  mix->qos_processed = ((guint64)(guint32)(0) << 32) | (guint32)(0);
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_reset
 * ADDRESS  : 0x0044ad60 .. 0x0044af4b   (IDA ea 0x44ad60)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:667   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x135afb
 * STATUS   : ok (hexrays)
 * SUMMARY  : Full reset: vinfo/segment/ts_offset/nframes, QoS reset, per-pad collect state cleared, newseg_pending = 1, flush_stop_pending = 0.
 * ========================================================================= */
void gst_videomixer2_reset(TwcVideoMixer *mix)
{
  GSList *i; // ebx
  char *data; // edi
  guint32 *v4; // esi

  gst_video_info_init(&mix->info);
  mix->ts_offset = 0;
  mix->nframes = 0;
  gst_segment_init(&mix->segment, 3);
  mix->segment.position = -1;
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      gst_videomixer2_debug,
      5,
      "../I2jGstLib/TwcVideoMixer.c",
      "gst_videomixer2_update_qos",
      632,
      mix,
      "Updating QoS: proportion %lf, diff %s%u:%02u:%02u.%09u, timestamp %u:%02u:%02u.%09u",
      0.5,
      "",
      0,
      0,
      0,
      0,
      99,
      99,
      99,
      999999999);
  g_mutex_lock(&mix->element.object.lock);
  mix->proportion = 0.5;   /* stored as dwords 0, 0x3FE00000 */
  mix->earliest_time = ((guint64)(guint32)(-1) << 32) | (guint32)(-1);
  g_mutex_unlock(&mix->element.object.lock);
  mix->qos_dropped = ((guint64)(guint32)(0) << 32) | (guint32)(0);
  mix->qos_processed = ((guint64)(guint32)(0) << 32) | (guint32)(0);
  for ( i = mix->sinkpads; i != NULL; i = i->next )
  {
    data = (char *)i->data;
    v4 = *((guint32 **)i->data + 110);
    gst_mini_object_replace(v4 + 38, 0);
    v4[40] = -1;
    v4[41] = -1;
    v4[42] = -1;
    v4[43] = -1;
    gst_video_info_init(data + 304);
  }
  mix->newseg_pending = 1;
  mix->flush_stop_pending = 0;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_init
 * ADDRESS  : 0x0044af4c .. 0x0044b0ef   (IDA ea 0x44af4c)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2349   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x135d1e
 * STATUS   : ok (hexrays)
 * SUMMARY  : Instance init: "src" pad (query/event funcs), GstCollectPads with collected/sink_event/sink_query/sink_clip hooks, background CHECKER, lock + setcaps_lock mutexes, reset.
 * ========================================================================= */
void __cdecl gst_videomixer2_init(TwcVideoMixer *mix)
{
  int pad_template; // eax
  TwcCcQueue *type; // eax
  int v4; // eax
  TwcCcQueue *v5; // eax
  int v6; // eax
  GstPad *srcpad; // esi
  TwcCcQueue *v8; // eax
  int v9; // eax

  pad_template = gst_element_class_get_pad_template(mix->element.object.object.g_type_instance.g_class, "src");
  mix->srcpad = (GstPad *)gst_pad_new_from_template(pad_template, "src");
  GST_DEBUG_REGISTER_FUNCPTR(gst_videomixer2_src_query);
  type = (TwcCcQueue *)gst_pad_get_type();
  v4 = (int)g_type_check_instance_cast((GTypeInstance *)(mix->srcpad), type);
  gst_pad_set_query_function_full(v4, gst_videomixer2_src_query, 0, 0);
  GST_DEBUG_REGISTER_FUNCPTR(gst_videomixer2_src_event);
  v5 = (TwcCcQueue *)gst_pad_get_type();
  v6 = (int)g_type_check_instance_cast((GTypeInstance *)(mix->srcpad), v5);
  gst_pad_set_event_function_full(v6, gst_videomixer2_src_event, 0, 0);
  srcpad = mix->srcpad;
  v8 = (TwcCcQueue *)gst_element_get_type();
  v9 = (int)g_type_check_instance_cast((GTypeInstance *)(mix), v8);
  gst_element_add_pad(v9, srcpad);
  mix->collect = (GstCollectPads *)gst_collect_pads_new();
  mix->background = VIDEO_MIXER2_BACKGROUND_CHECKER;
  GST_DEBUG_REGISTER_FUNCPTR(gst_videomixer2_collected);
  gst_collect_pads_set_function(mix->collect, gst_videomixer2_collected, mix);
  gst_collect_pads_set_event_function(mix->collect, gst_videomixer2_sink_event, mix);
  gst_collect_pads_set_query_function(mix->collect, gst_videomixer2_sink_query, mix);
  gst_collect_pads_set_clip_function(mix->collect, gst_videomixer2_sink_clip, mix);
  g_mutex_init(&mix->lock);
  g_mutex_init(&mix->setcaps_lock);
  gst_videomixer2_reset(mix);
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_sink_clip
 * ADDRESS  : 0x0044b0f0 .. 0x0044b409   (IDA ea 0x44b0f0)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:1905   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x135fb2
 * STATUS   : ok (hexrays)
 * SUMMARY  : CollectPads clip function: require timestamps ("Timestamped buffers required!"), synthesize missing duration from the pad framerate, convert to running time (rate scaling when |rate| != 1), drop buffers before the pad's segment position (late-drop QoS path).
 * ========================================================================= */
GstFlowReturn __cdecl gst_videomixer2_sink_clip(
        GstCollectPads *pads,
        GstCollectData *data,
        GstBuffer *buf,
        GstBuffer **outbuf,
        TwcVideoMixer *mix)
{
  TwcVideoMixerPad *pad = G_TYPE_CHECK_INSTANCE_CAST(data->pad, gst_videomixer2_pad_get_type(), TwcVideoMixerPad);
  GstVideoMixer2Collect *mixcol = pad->mixcol;
  GstClockTime start_time, end_time;
  gdouble rate;

  start_time = GST_BUFFER_PTS(buf);
  if ( start_time == GST_CLOCK_TIME_NONE )
  {
    if ( GST_LEVEL_ERROR <= _gst_debug_min )
      gst_debug_log(gst_videomixer2_debug, GST_LEVEL_ERROR, "../I2jGstLib/TwcVideoMixer.c",
                    "gst_videomixer2_sink_clip", 1915, (GObject *)pad, "Timestamped buffers required!");
    gst_buffer_unref(buf);
    return GST_FLOW_ERROR;
  }

  end_time = GST_BUFFER_DURATION(buf);
  if ( end_time == GST_CLOCK_TIME_NONE )
    end_time = gst_util_uint64_scale_int(GST_SECOND, GST_VIDEO_INFO_FPS_D(&pad->info),
                                         GST_VIDEO_INFO_FPS_N(&pad->info));
  if ( end_time == GST_CLOCK_TIME_NONE )
  {
    *outbuf = buf;
    return GST_FLOW_OK;
  }

  start_time = MAX(start_time, mixcol->collect.segment.start);
  /* result unused in the binary (call kept, value dead) */
  start_time = gst_segment_to_running_time(&mixcol->collect.segment, GST_FORMAT_TIME, start_time);

  end_time += GST_BUFFER_PTS(buf);
  if ( mixcol->collect.segment.stop != GST_CLOCK_TIME_NONE )
    end_time = MIN(end_time, mixcol->collect.segment.stop);
  end_time = gst_segment_to_running_time(&mixcol->collect.segment, GST_FORMAT_TIME, end_time);

  /* Convert to the output segment rate */
  rate = mix->segment.rate;
  if ( ABS(rate) != 1.0 )
    end_time *= ABS(rate);

  if ( mixcol->buffer != NULL && end_time < mixcol->end_time )
  {
    gst_buffer_unref(buf);
    *outbuf = NULL;
    return GST_FLOW_OK;
  }
  *outbuf = buf;
  return GST_FLOW_OK;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_sink_query
 * ADDRESS  : 0x0044b40c .. 0x0044b9b0   (IDA ea 0x44b40c)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:452   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13635c
 * STATUS   : ok (hexrays)
 * SUMMARY  : Per-pad CAPS/ACCEPT_CAPS: answer from the srcpad's current (or template) caps with "width" relaxed to the 1..G_MAXINT range, intersected with the filter for ACCEPT_CAPS.
 * ========================================================================= */
gboolean __cdecl gst_videomixer2_sink_query(
        GstCollectPads *pads,
        GstCollectData *cdata,
        GstQuery *query,
        TwcVideoMixer *mix)
{
  TwcOutMgr *v4; // eax
  TwcOutMgr *v5; // edi
  GstQueryType v6; // edx
  TwcCcQueue *v8; // eax
  int v9; // eax
  TwcCcQueue *v10; // eax
  int v11; // eax
  int current_caps; // eax
  const void *writable; // eax
  int v14; // ebx
  int structure; // esi
  int v16; // eax
  int can_intersect; // ebx
  const char *v18; // eax
  TwcCcQueue *v19; // eax
  int v20; // eax
  TwcCcQueue *v21; // eax
  int v22; // eax
  int pad_template_caps; // eax
  int v24; // ebx
  int v25; // esi
  int v26; // eax
  int v27; // edi
  int type; // eax
  int v29; // eax
  TwcCcQueue *v30; // eax
  int v31; // eax
  TwcCcQueue *v32; // eax
  int v33; // eax
  const void *v34; // [esp+40h] [ebp-3Ch]
  const void *v35; // [esp+40h] [ebp-3Ch]
  int size; // [esp+44h] [ebp-38h]
  int v37; // [esp+44h] [ebp-38h]
  GstCaps *v38; // [esp+48h] [ebp-34h]
  int v39; // [esp+48h] [ebp-34h]
  int v40; // [esp+4Ch] [ebp-30h]
  GstCaps *filter; // [esp+5Ch] [ebp-20h] BYREF

  v4 = (TwcOutMgr *)g_type_check_instance_cast((GTypeInstance *)(cdata->pad), gst_videomixer2_pad_get_type());
  v5 = v4;
  v6 = query->type;
  if ( v6 == GST_QUERY_ACCEPT_CAPS )
  {
    gst_query_parse_accept_caps(query, &filter);
    v38 = filter;
    v8 = (TwcCcQueue *)gst_pad_get_type();
    v9 = (int)g_type_check_instance_cast((GTypeInstance *)(v5), v8);
    v40 = v9;
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        gst_videomixer2_debug,
        5,
        "../I2jGstLib/TwcVideoMixer.c",
        "gst_videomixer2_pad_sink_acceptcaps",
        419,
        v9,
        "%p",
        v38);
    v10 = (TwcCcQueue *)gst_pad_get_type();
    v11 = (int)g_type_check_instance_cast((GTypeInstance *)(mix->srcpad), v10);
    current_caps = gst_pad_get_current_caps(v11);
    if ( current_caps == 0 )
    {
      v30 = (TwcCcQueue *)gst_pad_get_type();
      v31 = (int)g_type_check_instance_cast((GTypeInstance *)(mix->srcpad), v30);
      current_caps = gst_pad_get_pad_template_caps(v31);
    }
    writable = (const void *)gst_mini_object_make_writable(current_caps);
    v34 = writable;
    if ( GST_LEVEL_LOG <= _gst_debug_min )
    {
      gst_debug_log(
        gst_videomixer2_debug,
        6,
        "../I2jGstLib/TwcVideoMixer.c",
        "gst_videomixer2_pad_sink_acceptcaps",
        426,
        v40,
        "src caps %p",
        writable);
      writable = v34;
    }
    size = gst_caps_get_size(writable);
    v14 = 0;
    if ( size > 0 )
    {
      do
      {
        structure = gst_caps_get_structure(v34, v14);
        /* 44b53e..44b5c0 */
        gst_structure_set(structure, "width", GST_TYPE_INT_RANGE, 1, 0x7FFFFFFF,
                          "height", GST_TYPE_INT_RANGE, 1, 0x7FFFFFFF,
                          "framerate", GST_TYPE_FRACTION_RANGE, 0, 1, 0x7FFFFFFF, 1, NULL);
        ++v14;
      }
      while ( size != v14 );
    }
    can_intersect = gst_caps_can_intersect(v38, v34);
    if ( GST_LEVEL_INFO <= _gst_debug_min )
    {
      v18 = "not ";
      if ( can_intersect != 0 )
        v18 = "";
      gst_debug_log(
        gst_videomixer2_debug,
        4,
        "../I2jGstLib/TwcVideoMixer.c",
        "gst_videomixer2_pad_sink_acceptcaps",
        444,
        v40,
        "%saccepted caps %p",
        v18,
        v38);
      if ( GST_LEVEL_INFO <= _gst_debug_min )
        gst_debug_log(
          gst_videomixer2_debug,
          4,
          "../I2jGstLib/TwcVideoMixer.c",
          "gst_videomixer2_pad_sink_acceptcaps",
          445,
          v40,
          "acceptable caps are %p",
          v34);
    }
    gst_mini_object_unref(v34);
    gst_query_set_accept_caps_result(query, can_intersect);
    return 1;
  }
  else if ( v6 == GST_QUERY_CAPS )
  {
    gst_query_parse_caps(query, &filter);
    v19 = (TwcCcQueue *)gst_pad_get_type();
    v20 = (int)g_type_check_instance_cast((GTypeInstance *)(v5), v19);
    v39 = v20;
    v21 = (TwcCcQueue *)gst_pad_get_type();
    v22 = (int)g_type_check_instance_cast((GTypeInstance *)(mix->srcpad), v21);
    pad_template_caps = gst_pad_get_current_caps(v22);
    if ( pad_template_caps == 0 )
    {
      v32 = (TwcCcQueue *)gst_pad_get_type();
      v33 = (int)g_type_check_instance_cast((GTypeInstance *)(mix->srcpad), v32);
      pad_template_caps = gst_pad_get_pad_template_caps(v33);
    }
    v35 = (const void *)gst_mini_object_make_writable(pad_template_caps);
    v37 = gst_caps_get_size(v35);
    v24 = 0;
    if ( v37 > 0 )
    {
      do
      {
        v25 = gst_caps_get_structure(v35, v24);
        /* 44b752..44b7d4 */
        gst_structure_set(v25, "width", GST_TYPE_INT_RANGE, 1, 0x7FFFFFFF,
                          "height", GST_TYPE_INT_RANGE, 1, 0x7FFFFFFF,
                          "framerate", GST_TYPE_FRACTION_RANGE, 0, 1, 0x7FFFFFFF, 1, NULL);
        ++v24;
      }
      while ( v37 != v24 );
    }
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        gst_videomixer2_debug,
        5,
        "../I2jGstLib/TwcVideoMixer.c",
        "gst_videomixer2_pad_sink_getcaps",
        405,
        v39,
        "Returning %p",
        v35);
    gst_query_set_caps_result(query, v35);
    gst_mini_object_unref(v35);
    return 1;
  }
  else
  {
    return gst_collect_pads_query_default(pads, cdata, query, 0);
  }
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_class_intern_init
 * ADDRESS  : 0x0044b9b0 .. 0x0044bc11   (IDA ea 0x44b9b0)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:623   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x136c3b
 * STATUS   : ok (hexrays)
 * SUMMARY  : Element class init: finalize/set/get_property, "debug-str"/"background"/"log-perf" properties, request_new_pad/release_pad/change_state vfuncs, pad templates, metadata, and ref of the pad GType.
 * ========================================================================= */
void __cdecl gst_videomixer2_class_intern_init(gpointer klass)
{
  int v1; // eax
  int v2; // eax
  int v3; // eax
  int v4; // eax
  int v5; // eax
  int v6; // eax
  int v7; // ebx
  int type; // eax
  int v9; // eax

  parent_class_14 = (gpointer)g_type_class_peek_parent(klass);
  *((guint32 *)klass + 6) = gst_videomixer2_finalize;
  *((guint32 *)klass + 4) = gst_videomixer2_get_property;
  *((guint32 *)klass + 3) = gst_videomixer2_set_property;
  v1 = g_param_spec_string("debug-str", "debug-str", "debug command", "", 2);
  g_object_class_install_property(klass, 1, v1);
  v2 = background_enum_type;
  if ( background_enum_type == 0 )
  {
    v2 = g_enum_register_static("TwcVideoMixer2Background", background_enum_values);
    background_enum_type = v2;
  }
  v3 = g_param_spec_enum("background", "Background", "Background type", v2, 0, 227);
  g_object_class_install_property(klass, 2, v3);
  v4 = g_param_spec_uint("log-perf", "log-perf", "Log Performance", 0, -1, 0, 739);
  g_object_class_install_property(klass, 3, v4);
  GST_DEBUG_REGISTER_FUNCPTR(gst_videomixer2_request_new_pad);
  *((guint32 *)klass + 31) = gst_videomixer2_request_new_pad;
  GST_DEBUG_REGISTER_FUNCPTR(gst_videomixer2_release_pad);
  *((guint32 *)klass + 32) = gst_videomixer2_release_pad;
  GST_DEBUG_REGISTER_FUNCPTR(gst_videomixer2_change_state);
  *((guint32 *)klass + 35) = gst_videomixer2_change_state;
  v5 = gst_static_pad_template_get(&src_factory_3);
  gst_element_class_add_pad_template(klass, v5);
  v6 = gst_static_pad_template_get(&sink_factory_4);
  gst_element_class_add_pad_template(klass, v6);
  gst_element_class_set_static_metadata(
    klass,
    "Video mixer 2",
    "Filter/Editor/Video",
    "Mix multiple video streams",
    "Wim Taymans <wim@fluendo.com>, Sebastian Dr\xc3\xb6ge <sebastian.droege@collabora.co.uk>"   /* .rdata 0x4A0E08 */);
  g_type_class_ref((gpointer)gst_videomixer2_pad_get_type());
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_pad_get_property
 * ADDRESS  : 0x0044bc14 .. 0x0044bda2   (IDA ea 0x44bc14)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:488   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13701d
 * STATUS   : ok (hexrays)
 * SUMMARY  : Request-pad getter: xpos (+416), ypos (+420), zorder (+424, uint), alpha (+432, double).
 * ========================================================================= */
void __cdecl gst_videomixer2_pad_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec)
{
  TwcVideoMixerPad *pad = G_TYPE_CHECK_INSTANCE_CAST(object, gst_videomixer2_pad_get_type(), TwcVideoMixerPad);

  switch ( prop_id )
  {
    case 1:   /* zorder */
      g_value_set_uint(value, pad->zorder);
      break;
    case 2:   /* xpos */
      g_value_set_int(value, pad->xpos);
      break;
    case 3:   /* ypos */
      g_value_set_int(value, pad->ypos);
      break;
    case 4:   /* alpha */
      g_value_set_double(value, pad->alpha);
      break;
    default:
      TWC_WARN_INVALID_PROPERTY_ID("../I2jGstLib/TwcVideoMixer.c:507", object, prop_id, pspec);
      break;
  }
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_set_property
 * ADDRESS  : 0x0044bda4 .. 0x0044bfeb   (IDA ea 0x44bda4)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2242   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x137316
 * STATUS   : ok (hexrays)
 * SUMMARY  : Element setter: "background" (+344), "log-perf" (+348), "debug-str" command parser ("dump", "dp %d %d" => dp_x/dp_y/dp_queued).
 * ========================================================================= */
void __cdecl gst_videomixer2_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec)
{
  TwcVideoMixer *mix = G_TYPE_CHECK_INSTANCE_CAST(object, gst_videomixer2_get_type(), TwcVideoMixer);

  switch ( prop_id )
  {
    case 2:   /* background */
      mix->background = g_value_get_enum(value);
      break;
    case 3:
      mix->log_perf = g_value_get_uint(value);
      break;
    case 1:   /* debug-str: "<cmd> [args]" */
    {
      char *cmd = g_strdup(g_value_get_string(value));
      char *args = cmd;

      /* split at the first space run: cmd NUL-terminated, args -> rest */
      while ( *args != 0 && *args != ' ' )
        args++;
      while ( *args == ' ' )
        *args++ = 0;
      if ( strcmp(cmd, "dump") == 0 )
      {
        g_printerr("Video mixer:\n");
      }
      else if ( strcmp(cmd, "dp") == 0 )
      {
        sscanf(args, "%d %d", &mix->dp_x, &mix->dp_y);
        mix->dp_queued = 1;
      }
      else
      {
        g_printerr("Unknown cmd\n");
      }
      g_free(cmd);
      break;
    }
    default:
      TWC_WARN_INVALID_PROPERTY_ID("../I2jGstLib/TwcVideoMixer.c:2258", object, prop_id, pspec);
      break;
  }
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_get_property
 * ADDRESS  : 0x0044bfec .. 0x0044c177   (IDA ea 0x44bfec)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2198   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x137641
 * STATUS   : ok (hexrays)
 * SUMMARY  : Element getter: "background" and "log-perf".
 * ========================================================================= */
void __cdecl gst_videomixer2_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec)
{
  int v4; // eax
  const char *v5; // esi
  const char *v6; // eax
  int v7; // ebp
  int type; // eax
  int v9; // ebp
  int v10; // eax
  guint32 v11[10]; // [esp+34h] [ebp-28h] BYREF

  v4 = (int)g_type_check_instance_cast((GTypeInstance *)(object), gst_videomixer2_get_type());
  if ( prop_id == 2 )
  {
    g_value_set_enum((GObject *)value, *(guint32 *)(v4 + 344));
  }
  else if ( prop_id == 3 )
  {
    g_value_set_uint((GObject *)value, *(guint32 *)(v4 + 348));
  }
  else
  {
    v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
    v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
    g_log(
      0,
      16,
      "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
      "../I2jGstLib/TwcVideoMixer.c:2211",
      "property",
      prop_id,
      pspec->name,
      v6,
      v5);
  }
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_finalize
 * ADDRESS  : 0x0044c178 .. 0x0044c28f   (IDA ea 0x44c178)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2186   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1378a5
 * STATUS   : ok (hexrays)
 * SUMMARY  : Finalize: unref collect (+208), clear both mutexes, chain up GObject finalize.
 * ========================================================================= */
void __cdecl gst_videomixer2_finalize(GObject *o)
{
  TwcVideoMixer *mix = G_TYPE_CHECK_INSTANCE_CAST(o, gst_videomixer2_get_type(), TwcVideoMixer);

  gst_object_unref(mix->collect);
  g_mutex_clear(&mix->lock);
  g_mutex_clear(&mix->setcaps_lock);
  G_OBJECT_CLASS(parent_class_14)->finalize(o);
}

/* ===========================================================================
 * FUNCTION : plugin_init
 * ADDRESS  : 0x0044c290 .. 0x0044c39b   (IDA ea 0x44c290)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2383   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x137a87
 * STATUS   : ok (hexrays)
 * SUMMARY  : Plugin init: create the "twcvideomixer" debug category and register the "twcvideomixer" element (rank 128).
 * ========================================================================= */
static gboolean plugin_init(GstPlugin *plugin)
{
  int v2; // ebx
  int type; // eax
  int v4; // ebx
  int v5; // eax
  guint32 v6[6]; // [esp+24h] [ebp-18h] BYREF

  if ( gst_videomixer2_debug == NULL )
    gst_videomixer2_debug = (GstDebugCategory *)_gst_debug_category_new("twcvideomixer", 0, "video mixer");
  return gst_element_register(plugin, "twcvideomixer", 128, gst_videomixer2_get_type());
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_child_proxy_get_children_count
 * ADDRESS  : 0x0044c39c .. 0x0044c673   (IDA ea 0x44c39c)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2279   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x137c35
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstChildProxy: numpads (+216) under the element lock.
 * ========================================================================= */
guint __cdecl gst_videomixer2_child_proxy_get_children_count(GstChildProxy *child_proxy)
{
  TwcOutMgr *v1; // eax
  TwcOutMgr *v2; // ebx
  int v3; // eax
  guint qdata; // esi
  int v5; // eax
  int v7; // ebx
  int type; // eax
  int v9; // ebx
  int v10; // eax
  int v11; // esi
  int v12; // eax
  int v13; // esi
  int v14; // eax
  int v15; // edi
  int v16; // eax
  int v17; // edi
  int v18; // eax
  void (__cdecl *v19)(gpointer, gpointer); // [esp+24h] [ebp-18h] BYREF
  int v20; // [esp+28h] [ebp-14h]
  int v21; // [esp+2Ch] [ebp-10h]

  v1 = (TwcOutMgr *)g_type_check_instance_cast((GTypeInstance *)(child_proxy), gst_videomixer2_get_type());
  v2 = v1;
  v3 = (int)g_type_check_instance_cast((GTypeInstance *)(v2), gst_videomixer2_get_type());
  g_mutex_lock(v3 + 192);
  qdata = (guint)v2[13].base.qdata;
  v5 = (int)g_type_check_instance_cast((GTypeInstance *)(v2), gst_videomixer2_get_type());
  g_mutex_unlock((TwcA52MetaQueueSrc *)(v5 + 192));
  if ( GST_LEVEL_INFO <= _gst_debug_min )
    gst_debug_log(
      gst_videomixer2_debug,
      4,
      "../I2jGstLib/TwcVideoMixer.c",
      "gst_videomixer2_child_proxy_get_children_count",
      2287,
      v2,
      "Children Count: %d",
      qdata);
  return qdata;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_child_proxy_get_child_by_index
 * ADDRESS  : 0x0044c674 .. 0x0044c923   (IDA ea 0x44c674)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2265   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x138107
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstChildProxy: g_slist_nth_data on sinkpads, ref'd (NULL past the end).
 * ========================================================================= */
GObject *__cdecl gst_videomixer2_child_proxy_get_child_by_index(GstChildProxy *child_proxy, guint index)
{
  TwcOutMgr *v2; // eax
  TwcOutMgr *v3; // esi
  int v4; // eax
  int v5; // eax
  GObject *v6; // ebx
  int v7; // eax
  int v9; // ebx
  int type; // eax
  int v11; // ebx
  int v12; // eax
  int v13; // ebx
  int v14; // eax
  int v15; // ebx
  int v16; // eax
  int v17; // edi
  int v18; // eax
  int v19; // edi
  int v20; // eax
  void (__cdecl *v21)(gpointer, gpointer); // [esp+24h] [ebp-18h] BYREF
  int v22; // [esp+28h] [ebp-14h]
  int v23; // [esp+2Ch] [ebp-10h]

  v2 = (TwcOutMgr *)g_type_check_instance_cast((GTypeInstance *)(child_proxy), gst_videomixer2_get_type());
  v3 = v2;
  v4 = (int)g_type_check_instance_cast((GTypeInstance *)(v3), gst_videomixer2_get_type());
  g_mutex_lock(v4 + 192);
  v5 = g_slist_nth_data(v3[13].base.ref_count, index);
  v6 = (GObject *)v5;
  if ( v5 != 0 )
    g_object_ref(v5);
  v7 = (int)g_type_check_instance_cast((GTypeInstance *)(v3), gst_videomixer2_get_type());
  g_mutex_unlock((TwcA52MetaQueueSrc *)(v7 + 192));
  return v6;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_src_query
 * ADDRESS  : 0x0044c924 .. 0x0044d4c5   (IDA ea 0x44c924)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:1532   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x138746
 * STATUS   : ok (hexrays)
 * SUMMARY  : Src pad queries: DURATION = max over sink peer durations, POSITION = segment position as stream time, LATENCY = aggregate of per-pad peer latency queries (max min-latin, min max-latin... kept as computed), CAPS = relaxed src caps (width range; framerate 0/1 when +284 set).
 * ========================================================================= */
gboolean __cdecl gst_videomixer2_src_query(GstPad *pad, GstObject *parent, GstQuery *query)
{
  TwcVideoMixer *v3; // eax
  GstQueryType v4; // eax
  gboolean v5; // ebx
  long long v7; // rax
  int v8; // eax
  int v9; // ebp
  int current_caps; // eax
  int size; // ebx
  int structure; // esi
  int v13; // eax
  int v14; // eax
  guint8 *v15; // esi
  int v16; // edi
  int v17; // eax
  int v18; // ebp
  int v19; // edi
  int v20; // esi
  int v21; // ecx
  unsigned long long v22; // rax
  int new_latency; // ebp
  int v24; // eax
  int v25; // ebp
  int v26; // edi
  int v27; // esi
  int v28; // edx
  const char *name; // eax
  int object; // eax
  int v31; // ebp
  int v32; // esi
  int type; // eax
  int v34; // esi
  int v35; // eax
  int v36; // esi
  int v37; // eax
  int v38; // esi
  int v39; // eax
  int v40; // [esp+0h] [ebp-FCh]
  int v41; // [esp+44h] [ebp-B8h]
  int v42; // [esp+44h] [ebp-B8h]
  int writable; // [esp+48h] [ebp-B4h]
  unsigned long long v44; // [esp+48h] [ebp-B4h]
  unsigned long long v45; // [esp+48h] [ebp-B4h]
  TwcVideoMixer *mix; // [esp+54h] [ebp-A8h]
  unsigned long long v47; // [esp+58h] [ebp-A4h]
  BOOL v48; // [esp+60h] [ebp-9Ch]
  int v49; // [esp+64h] [ebp-98h]
  int v50; // [esp+68h] [ebp-94h]
  int v51; // [esp+6Ch] [ebp-90h]
  guint32 v52[4]; // [esp+70h] [ebp-8Ch] BYREF
  GstFormat format; // [esp+80h] [ebp-7Ch] BYREF
  guint8 v54[4]; // [esp+84h] [ebp-78h] BYREF
  unsigned long long v55; // [esp+88h] [ebp-74h] BYREF
  guint64 v56[2]; // [esp+90h] [ebp-6Ch] BYREF
  void (__cdecl *v57)(gpointer, gpointer); // [esp+A4h] [ebp-58h] BYREF
  int v58; // [esp+A8h] [ebp-54h]
  int v59; // [esp+ACh] [ebp-50h]
  guint8 v60[24]; // [esp+B0h] [ebp-4Ch] BYREF
  guint8 v61[52]; // [esp+C8h] [ebp-34h] BYREF

  v3 = (TwcVideoMixer *)g_type_check_instance_cast((GTypeInstance *)(parent), gst_videomixer2_get_type());
  mix = v3;
  v4 = query->type;
  if ( v4 == GST_QUERY_DURATION )
  {
    v15 = v60;
    memset(v60, 0, sizeof(v60));
    gst_query_parse_duration(query, &format, 0);
    v16 = gst_element_iterate_sink_pads(mix);
    v45 = -1;
    v5 = 1;
    while ( 1 )
    {
      while ( 1 )
      {
        v24 = gst_iterator_next(v16, v60);
        if ( v24 == 1 )
          break;
        if ( v24 == 0 )
          goto LABEL_40;
        if ( v24 != 2 )
        {
LABEL_33:
          g_value_unset(v15);
          gst_iterator_free(v16);
          return 0;
        }
        gst_iterator_resync(v16);
        v45 = -1;
        v5 = 1;
      }
      object = g_value_get_object(v60);
      v5 &= gst_pad_peer_query_duration(object, format, v56);
      if ( v5 != 0 )
      {
        if ( (((guint32)(((guint64)(v56[0])) >> 32)) & v56[0]) == -1 )
        {
          v45 = v56[0];
          v31 = 1;
          goto LABEL_52;
        }
        if ( v56[0] > (long long)v45 )
          v45 = v56[0];
      }
      v31 = 0;
LABEL_52:
      g_value_reset(v60);
      if ( v31 != 0 )
      {
LABEL_40:
        g_value_unset(v60);
        gst_iterator_free(v16);
        if ( v5 != 0 )
        {
          if ( GST_LEVEL_DEBUG <= _gst_debug_min )
          {
            if ( (((guint32)(((guint64)(v45)) >> 32)) & (unsigned int)v45) == 0xFFFFFFFF )
            {
              v25 = 999999999;
              v26 = 99;
              v27 = 99;
              v28 = 99;
            }
            else
            {
              v25 = v45 % 0x3B9ACA00;
              v26 = v45 / 0x3B9ACA00 % 0x3C;
              v27 = v45 / 0xDF8475800LL % 0x3C;
              v28 = v45 / 0x34630B8A000LL;
            }
            v42 = v28;
            name = (const char *)gst_format_get_name(format);
            gst_debug_log(
              gst_videomixer2_debug,
              5,
              "../I2jGstLib/TwcVideoMixer.c",
              "gst_videomixer2_query_duration",
              1443,
              mix,
              "Total duration in format %s: %u:%02u:%02u.%09u",
              name,
              v42,
              v27,
              v26,
              v25);
          }
          gst_query_set_duration(query, format, v45);
          return v5;
        }
        return v5;
      }
    }
  }
  if ( (unsigned int)v4 <= GST_QUERY_DURATION )
  {
    if ( v4 == GST_QUERY_POSITION )
    {
      gst_query_parse_position(query, &format, 0);
      if ( format == GST_FORMAT_TIME )
      {
        v7 = gst_segment_to_stream_time(&mix->segment, 3, mix->segment.position);
        gst_query_set_position(query, format, v7);
        return 1;
      }
    }
    return 0;
  }
  if ( v4 == GST_QUERY_LATENCY )
  {
    v15 = v61;
    memset(v61, 0, 0x18u);
    v16 = gst_element_iterate_sink_pads(mix);
    v48 = 0;
    v44 = -1;
    v47 = 0;
    v5 = 1;
    while ( 1 )
    {
      while ( 1 )
      {
        v17 = gst_iterator_next(v16, v61);
        if ( v17 != 1 )
          break;
        v41 = g_value_get_object(v61);
        new_latency = gst_query_new_latency();
        v5 &= gst_pad_peer_query(v41, new_latency);
        if ( v5 != 0 )
        {
          gst_query_parse_latency(new_latency, v52, &v55, v56);
          if ( v47 < v55 )
            v47 = v55;
          if ( (((guint32)(((guint64)(v56[0])) >> 32)) & v56[0]) != -1 && ((((guint32)(((guint64)(v44)) >> 32)) & (unsigned int)v44) == 0xFFFFFFFF || v44 < v56[0]) )
            v44 = v56[0];
          v48 = v48 != 0 || v52[0] != 0;
        }
        gst_mini_object_unref(new_latency);
        g_value_reset(v61);
      }
      if ( v17 == 0 )
        break;
      if ( v17 != 2 )
        goto LABEL_33;
      gst_iterator_resync(v16);
      v5 = 1;
      v48 = 0;
      v44 = -1;
      v47 = 0;
    }
    g_value_unset(v61);
    gst_iterator_free(v16);
    if ( v5 != 0 )
    {
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      {
        if ( (((guint32)(((guint64)(v44)) >> 32)) & (unsigned int)v44) == 0xFFFFFFFF )
        {
          v18 = 999999999;
          v19 = 99;
          v20 = 99;
          v21 = 99;
        }
        else
        {
          v18 = v44 % 0x3B9ACA00;
          v19 = v44 / 0x3B9ACA00 % 0x3C;
          v20 = v44 / 0xDF8475800LL % 0x3C;
          v21 = v44 / 0x34630B8A000LL;
        }
        if ( v47 == -1 )
        {
          v51 = 999999999;
          v50 = 99;
          v49 = 99;
          v22 = (v22 & ~((guint64)0xFFFFFFFFu << 0)) | ((((guint64)(99) & 0xFFFFFFFFu) & 0xFFFFFFFFu) << 0);
        }
        else
        {
          v51 = v47 % 0x3B9ACA00;
          v50 = v47 / 0x3B9ACA00 % 0x3C;
          v49 = v47 / 0xDF8475800LL % 0x3C;
          v22 = v47 / 0x34630B8A000LL;
        }
        v22 = (v22 & ~((guint64)0xFFFFFFFFu << 32)) | ((((guint64)("no") & 0xFFFFFFFFu) & 0xFFFFFFFFu) << 32);
        if ( v48 != 0 )
          v22 = (v22 & ~((guint64)0xFFFFFFFFu << 32)) | ((((guint64)("yes") & 0xFFFFFFFFu) & 0xFFFFFFFFu) << 32);
        gst_debug_log(
          gst_videomixer2_debug,
          5,
          "../I2jGstLib/TwcVideoMixer.c",
          "gst_videomixer2_query_latency",
          1524,
          mix,
          "Calculated total latency: live %s, min %u:%02u:%02u.%09u, max %u:%02u:%02u.%09u",
          (const char *)((guint32)(((guint64)(v22)) >> 32)),
          (guint32)v22,
          v49,
          v50,
          v51,
          v21,
          v20,
          v19,
          v18);
      }
      gst_query_set_latency(query, v48, v47, v44);
      return v5;
    }
    return v5;
  }
  if ( v4 != GST_QUERY_CAPS )
    return 0;
  v8 = (int)g_type_check_instance_cast((GTypeInstance *)(parent), gst_videomixer2_get_type());
  v9 = v8;
  gst_query_parse_caps(query, v54);
  v40 = *(guint32 *)(v9 + 184);
  if ( **(guint32 **)(v9 + 224) != 0 )
    current_caps = gst_pad_get_current_caps(v40);
  else
    current_caps = gst_pad_get_pad_template_caps(v40);
  writable = gst_mini_object_make_writable(current_caps);
  size = gst_caps_get_size(writable);
  while ( --size >= 0 )
  {
    while ( 1 )
    {
      structure = gst_caps_get_structure(writable, size);
      /* 44cac9..44cb0c */
      gst_structure_set(structure, "width", GST_TYPE_INT_RANGE, 1, 0x7FFFFFFF,
                        "height", GST_TYPE_INT_RANGE, 1, 0x7FFFFFFF, NULL);
      if ( *(guint32 *)(v9 + 284) == 0 )
        break;
      /* 44cb20..44cb57 */
      gst_structure_set(structure, "framerate", GST_TYPE_FRACTION_RANGE, 0, 1, 0x7FFFFFFF, 1, NULL);
      if ( --size < 0 )
        goto LABEL_18;
    }
  }
LABEL_18:
  gst_query_set_caps_result(query, writable);
  gst_mini_object_unref(writable);
  return 1;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_change_state
 * ADDRESS  : 0x0044d4c8 .. 0x0044d6ef   (IDA ea 0x44d4c8)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2050   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x139106
 * STATUS   : ok (hexrays)
 * SUMMARY  : State change: start collectpads on READY->PAUSED, stop + reset on PAUSED->READY, chain up otherwise.
 * ========================================================================= */
GstStateChangeReturn __cdecl gst_videomixer2_change_state(GstElement *element, GstStateChange transition)
{
  TwcVideoMixer *v2; // eax
  TwcVideoMixer *v3; // edi
  int v4; // eax
  int v5; // eax
  int v7; // eax
  int v8; // eax
  int v9; // eax
  int v10; // eax
  GstStateChangeReturn v11; // ebx
  int v12; // edi
  int type; // eax
  int v14; // edi
  int v15; // eax
  guint32 v16[6]; // [esp+24h] [ebp-18h] BYREF

  v2 = (TwcVideoMixer *)g_type_check_instance_cast((GTypeInstance *)(element), gst_videomixer2_get_type());
  v3 = v2;
  if ( transition == GST_STATE_CHANGE_READY_TO_PAUSED )
  {
    if ( GST_LEVEL_LOG <= _gst_debug_min )
      gst_debug_log(
        gst_videomixer2_debug,
        6,
        "../I2jGstLib/TwcVideoMixer.c",
        "gst_videomixer2_change_state",
        2057,
        v2,
        "starting collectpads");
    gst_collect_pads_start(v3->collect);
    v7 = gst_element_get_type();
    v8 = g_type_check_class_cast(parent_class_14, v7);
    return (*(GstStateChangeReturn (__cdecl **)(GstElement *, int))(v8 + 140))(element, 19);
  }
  else if ( transition == GST_STATE_CHANGE_PAUSED_TO_READY )
  {
    if ( GST_LEVEL_LOG <= _gst_debug_min )
      gst_debug_log(
        gst_videomixer2_debug,
        6,
        "../I2jGstLib/TwcVideoMixer.c",
        "gst_videomixer2_change_state",
        2061,
        v2,
        "stopping collectpads");
    gst_collect_pads_stop(v3->collect);
    v9 = gst_element_get_type();
    v10 = g_type_check_class_cast(parent_class_14, v9);
    v11 = (*(int (__cdecl **)(GstElement *, int))(v10 + 140))(element, 26);
    gst_videomixer2_reset(v3);
    return v11;
  }
  else
  {
    v4 = gst_element_get_type();
    v5 = g_type_check_class_cast(parent_class_14, v4);
    return (*(GstStateChangeReturn (__cdecl **)(GstElement *, GstStateChange))(v5 + 140))(element, transition);
  }
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_request_new_pad
 * ADDRESS  : 0x0044d6f0 .. 0x0044dc83   (IDA ea 0x44d6f0)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2082   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x139443
 * STATUS   : ok (hexrays)
 * SUMMARY  : Request a "sink_%u" pad (name honored/allocated via next_sinkpad at +220): g_object_new the TwcVideoMixerPad, defaults xpos/ypos 0 / zorder 0 / alpha 1.0, add to collectpads (176-byte collect data + gst_videomixer2_collect_free), append to sinkpads, child-proxy child_added.
 * ========================================================================= */
GstPad *__cdecl gst_videomixer2_request_new_pad(
        GstElement *element,
        GstPadTemplate *templ,
        const gchar *req_name,
        const GstCaps *caps)
{
  GstElementClass *klass = GST_ELEMENT_GET_CLASS(element);
  TwcVideoMixer *mix = G_TYPE_CHECK_INSTANCE_CAST(element, gst_videomixer2_get_type(), TwcVideoMixer);
  TwcVideoMixerPad *mixpad;
  GstVideoMixer2Collect *mixcol;
  guint serial;
  gchar *name;

  if ( templ != gst_element_class_get_pad_template(klass, "sink_%u") )
    return NULL;

  g_mutex_lock(&mix->lock);
  if ( req_name != NULL && strlen(req_name) > 5 && g_str_has_prefix(req_name, "sink_") )
  {
    serial = (guint)g_ascii_strtoull(req_name + 5, NULL, 10);
    if ( serial >= mix->next_sinkpad )
      mix->next_sinkpad = serial + 1;
  }
  else
  {
    serial = mix->next_sinkpad++;
  }
  name = g_strdup_printf("sink_%u", serial);
  /* 0x44d7d7: "name", name, "direction", templ->direction, "template", templ, NULL */
  mixpad = g_object_new(gst_videomixer2_pad_get_type(),
                        "name", name, "direction", templ->direction, "template", templ, NULL);
  g_free(name);

  mixpad->zorder = mix->numpads;
  mixpad->xpos = 0;
  mixpad->ypos = 0;
  mixpad->alpha = 1.0;

  mixcol = (GstVideoMixer2Collect *)gst_collect_pads_add_pad(
             mix->collect, GST_PAD(mixpad), sizeof(GstVideoMixer2Collect),
             (GstCollectDataDestroyNotify)gst_videomixer2_collect_free, TRUE);
  mixcol->mixpad = mixpad;
  mixpad->mixcol = mixcol;
  mixcol->start_time = GST_CLOCK_TIME_NONE;
  mixcol->end_time = GST_CLOCK_TIME_NONE;

  mix->sinkpads = g_slist_append(mix->sinkpads, mixpad);
  mix->numpads++;
  g_mutex_unlock(&mix->lock);

  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(gst_videomixer2_debug, GST_LEVEL_DEBUG, "../I2jGstLib/TwcVideoMixer.c",
                  "gst_videomixer2_request_new_pad", 2138, (GObject *)element,
                  "Adding pad %s", GST_PAD_NAME(mixpad));

  gst_element_add_pad(element, GST_PAD(mixpad));
  gst_child_proxy_child_added(GST_CHILD_PROXY(mix), G_OBJECT(mixpad), GST_OBJECT_NAME(mixpad));
  return GST_PAD(mixpad);
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_pad_set_property
 * ADDRESS  : 0x0044dc84 .. 0x0044e0f7   (IDA ea 0x44dc84)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:520   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x139c26
 * STATUS   : ok (hexrays)
 * SUMMARY  : Request-pad setter: xpos/ypos/alpha stored (+416/+420/+432); "zorder" (+424) re-sorts mix->sinkpads under the element lock.
 * ========================================================================= */
void __cdecl gst_videomixer2_pad_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec)
{
  TwcVideoMixerPad *pad = G_TYPE_CHECK_INSTANCE_CAST(object, gst_videomixer2_pad_get_type(), TwcVideoMixerPad);
  TwcVideoMixer *mix = G_TYPE_CHECK_INSTANCE_CAST(gst_pad_get_parent(GST_PAD(pad)),
                                                  gst_videomixer2_get_type(), TwcVideoMixer);

  switch ( prop_id )
  {
    case 1:   /* zorder: resort the mix list */
      g_mutex_lock(&mix->lock);
      pad->zorder = g_value_get_uint(value);
      mix->sinkpads = g_slist_sort(mix->sinkpads, pad_zorder_compare);
      g_mutex_unlock(&mix->lock);
      break;
    case 2:
      pad->xpos = g_value_get_int(value);
      break;
    case 3:
      pad->ypos = g_value_get_int(value);
      break;
    case 4:
      pad->alpha = g_value_get_double(value);
      break;
    default:
      TWC_WARN_INVALID_PROPERTY_ID("../I2jGstLib/TwcVideoMixer.c:545", object, prop_id, pspec);
      break;
  }
  gst_object_unref(mix);
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_collected
 * ADDRESS  : 0x0044e0f8 .. 0x00450608   (IDA ea 0x44e0f8)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:1125   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13a5ea
 * STATUS   : ok (hexrays)
 * SUMMARY  : The frame pump: flush-stop/newsegment housekeeping, choose the output time span from the queued per-pad buffers (QoS early-drop against earliest_time), acquire + blend via gst_videomixer2_blend_buffers, push the output buffer, and every log_perf frames log the mix timing.
 * ========================================================================= */
GstFlowReturn __cdecl gst_videomixer2_collected(GstCollectPads *pads, TwcVideoMixer *mix)
{
  /* function statics, DWARF TwcVideoMixer.c:1195/1220/1232-1233
   * (.bss 0x4D55E0 f, 0x4D55F0 drops, 0x4D5610 n, 0x4D5600 tot).
   * INFERRED types from use (int counters; tot is a 64-bit ns sum). */
  static int f;
  static int drops;
  static int n;
  static gint64 tot;
  GstObject *v2; // eax
  int v3; // eax
  GstObject *v4; // eax
  gboolean v5; // cc
  unsigned int ts_offset; // ebx
  unsigned int ts_offset_high; // esi
  GSList *sinkpads; // esi
  int v9; // eax
  GstFlowReturn v10; // ebp
  GstBuffer *buf;   /* Hex-Rays merged this buffer with v10 (same ebp) */
  int v11; // eax
  int v12; // ebx
  GstBuffer *buf_peek; // eax
  int v14; // eax
  GstObject *v15; // eax
  int v16; // eax
  unsigned int v18; // edx
  unsigned int v19; // eax
  unsigned long long v20; // kr00_8
  int v21; // ebp
  unsigned long long v22; // rax
  int v23; // ecx
  unsigned int v24; // ecx
  signed long long v25; // rax
  long long v26; // rax
  guint v27; // esi
  int v28; // eax
  GstBuffer *v29; // ebx
  GstClockTime v30; // kr08_8
  guint v31; // eax
  unsigned int duration; // ebp
  unsigned int duration_high; // esi
  unsigned int pts; // esi
  unsigned int pts_high; // ebx
  int v36; // ebp
  unsigned long long v37; // rax
  int v38; // ecx
  int v39; // eax
  unsigned long long v40; // rax
  gdouble rate; // st7
  gboolean v42; // zf
  double v43; // st6
  double v44; // st5
  double v45; // st6
  gdouble v46; // st6
  int v47; // eax
  int v48; // ebx
  int v49; // ebx
  int v50; // eax
  int v51; // ebx
  int v52; // eax
  int v53; // ebx
  int type; // eax
  int v55; // ebx
  int v56; // eax
  double v57; // st5
  int v58; // esi
  int v59; // ebx
  GSList *i; // ebx
  unsigned long long *v61; // eax
  long long timestamp; // kr10_8
  long long v63; // rax
  guint log_perf; // ecx
  int v65; // ebx
  int v66; // eax
  int v67; // ebx
  int v68; // eax
  int v69; // ebx
  int v70; // eax
  int v71; // ebx
  int v72; // eax
  GstBuffer *buf_drop; // [esp+0h] [ebp-ECh]
  guint64 qos_processed; // [esp+8h] [ebp-E4h]
  double v75; // [esp+60h] [ebp-8Ch]
  gpointer adj; // [esp+70h] [ebp-7Ch]
  GstClockTime adja; // [esp+70h] [ebp-7Ch]
  long long adjb; // [esp+70h] [ebp-7Ch]
  long long adjc; // [esp+70h] [ebp-7Ch]
  int adjd; // [esp+70h] [ebp-7Ch]
  unsigned long long now; // [esp+78h] [ebp-74h]
  int nowa; // [esp+78h] [ebp-74h]
  int nowb; // [esp+78h] [ebp-74h]
  int nowc; // [esp+78h] [ebp-74h]
  unsigned long long nowd; // [esp+78h] [ebp-74h]
  long long nowe; // [esp+78h] [ebp-74h]
  unsigned long long v87; // [esp+80h] [ebp-6Ch]
  unsigned long long v88; // [esp+80h] [ebp-6Ch]
  long long v89; // [esp+80h] [ebp-6Ch]
  int v90; // [esp+80h] [ebp-6Ch]
  GstClockTime v91; // [esp+80h] [ebp-6Ch]
  int v92; // [esp+80h] [ebp-6Ch]
  int v93; // [esp+8Ch] [ebp-60h]
  int v94; // [esp+8Ch] [ebp-60h]
  int v95; // [esp+8Ch] [ebp-60h]
  GstClockTime output_start_time; // [esp+90h] [ebp-5Ch]
  int output_start_timea; // [esp+90h] [ebp-5Ch]
  guint64 output_end_time; // [esp+98h] [ebp-54h]
  int v99; // [esp+A0h] [ebp-4Ch]
  unsigned long long v100; // [esp+A8h] [ebp-44h]
  unsigned int v101; // [esp+A8h] [ebp-44h]
  GstBuffer *outbuf; // [esp+C0h] [ebp-2Ch] BYREF
  void (__cdecl *v103)(gpointer, gpointer); // [esp+C4h] [ebp-28h] BYREF
  int v104; // [esp+C8h] [ebp-24h]
  int v105; // [esp+CCh] [ebp-20h]

  outbuf = NULL;
  if ( mix->info.finfo->format == GST_VIDEO_FORMAT_UNKNOWN )
    return GST_FLOW_NOT_NEGOTIATED;
  if ( g_atomic_int_compare_and_exchange(&mix->flush_stop_pending, 1, 0) != 0 )
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        gst_videomixer2_debug,
        5,
        "../I2jGstLib/TwcVideoMixer.c",
        "gst_videomixer2_collected",
        1138,
        mix,
        "pending flush stop");
    v2 = (GstObject *)gst_event_new_flush_stop(1);
    gst_pad_push_event(mix->srcpad, v2);
  }
  v3 = (int)g_type_check_instance_cast((GTypeInstance *)(mix), gst_videomixer2_get_type());
  g_mutex_lock(v3 + 192);
  if ( mix->newseg_pending != 0 )
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        gst_videomixer2_debug,
        5,
        "../I2jGstLib/TwcVideoMixer.c",
        "gst_videomixer2_collected",
        1145,
        mix,
        "Sending NEWSEGMENT event");
    v4 = (GstObject *)gst_event_new_segment(&mix->segment);
    if ( gst_pad_push_event(mix->srcpad, v4) == 0 )
    {
LABEL_46:
      v10 = GST_FLOW_ERROR;
      goto done;
    }
    mix->newseg_pending = 0;
  }
  output_start_time = mix->segment.position;
  if ( (((guint32)(((guint64)(output_start_time)) >> 32)) & (unsigned int)output_start_time) == 0xFFFFFFFF )
  {
    output_start_time = mix->segment.start;
    v5 = ((guint32)(((guint64)(output_start_time)) >> 32)) <= ((guint32)(((guint64)(mix->segment.stop)) >> 32));
    if ( ((guint32)(((guint64)(output_start_time)) >> 32)) < ((guint32)(((guint64)(mix->segment.stop)) >> 32)) )
      goto LABEL_14;
  }
  else
  {
    v5 = ((guint32)(((guint64)(output_start_time)) >> 32)) <= ((guint32)(((guint64)(mix->segment.stop)) >> 32));
    if ( ((guint32)(((guint64)(output_start_time)) >> 32)) < ((guint32)(((guint64)(mix->segment.stop)) >> 32)) )
      goto LABEL_14;
  }
  if ( !v5 || (unsigned int)output_start_time >= ((guint32)(mix->segment.stop)) )
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        gst_videomixer2_debug,
        5,
        "../I2jGstLib/TwcVideoMixer.c",
        "gst_videomixer2_collected",
        1160,
        mix,
        "Segment done");
    goto LABEL_40;
  }
LABEL_14:
  ts_offset = mix->ts_offset;
  ts_offset_high = ((guint32)(((guint64)(mix->ts_offset)) >> 32));
  output_end_time = (((guint64)(ts_offset_high) << 32) | (guint32)(ts_offset))
                  + gst_util_uint64_scale(mix->nframes + 1, GST_SECOND * (guint64)mix->info.fps_d,
                                          mix->info.fps_n);
  if ( (((guint32)(((guint64)(mix->segment.stop)) >> 32)) & mix->segment.stop) != -1 && output_end_time > mix->segment.stop )
    output_end_time = mix->segment.stop;
  sinkpads = mix->sinkpads;
  if ( sinkpads == NULL )
  {
LABEL_172:
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        gst_videomixer2_debug,
        5,
        "../I2jGstLib/TwcVideoMixer.c",
        "gst_videomixer2_collected",
        1181,
        mix,
        "All sinkpads are EOS -- forwarding");
LABEL_40:
    v15 = (GstObject *)gst_event_new_eos();
    gst_pad_push_event(mix->srcpad, v15);
    v10 = GST_FLOW_EOS;
    goto done;
  }
  v99 = 1;
  v93 = 0;
  do
  {
    while ( 1 )
    {
      adj = sinkpads->data;
      v12 = *((guint32 *)sinkpads->data + 110);
      buf_peek = gst_collect_pads_peek(mix->collect, (GstCollectData *)v12);
      buf = buf_peek;
      if ( buf_peek == 0 )
      {
        if ( (*(guint32 *)(v12 + 172) & *(guint32 *)(v12 + 168)) != -1 )
        {
          if ( output_start_time < *(guint64 *)(v12 + 168) )
          {
            v99 = 0;
          }
          else
          {
            gst_buffer_replace((GstBuffer **)(v12 + 152), NULL);
            *(guint32 *)(v12 + 168) = -1;
            *(guint32 *)(v12 + 172) = -1;
            *(guint32 *)(v12 + 160) = -1;
            *(guint32 *)(v12 + 164) = -1;
            v42 = (*(guint8 *)(v12 + 120) & 1) == 0;
            v48 = 1;
            if ( !v42 )
              v48 = v93;
            v93 = v48;
          }
        }
        goto LABEL_29;
      }
      /* GST_BUFFER_PTS (+40).  Was `*(guint64 *)(buf_peek + 40)` on a
       * GstBuffer pointer, i.e. 40 * sizeof(GstBuffer) bytes past it. */
      v100 = GST_BUFFER_PTS(buf_peek);
      if ( (((guint32)(((guint64)(v100)) >> 32)) & (unsigned int)v100) == 0xFFFFFFFF )
      {
        gst_buffer_unref(buf_peek);
        if ( GST_LEVEL_ERROR <= _gst_debug_min )
        {
          gst_debug_log(
            gst_videomixer2_debug,
            1,
            "../I2jGstLib/TwcVideoMixer.c",
            "gst_videomixer2_fill_queues",
            721,
            adj,
            "Need timestamped buffers!");
          gst_debug_log(
            gst_videomixer2_debug,
            1,
            "../I2jGstLib/TwcVideoMixer.c",
            "gst_videomixer2_collected",
            1186,
            mix,
            "Error collecting buffers");
        }
        goto LABEL_46;
      }
      v14 = *(guint32 *)(v12 + 152);
      if ( v14 != 0 && v100 < *(guint64 *)(v14 + 40) )
      {
LABEL_34:
        if ( GST_LEVEL_WARNING <= _gst_debug_min )
          gst_debug_log(
            gst_videomixer2_debug,
            2,
            "../I2jGstLib/TwcVideoMixer.c",
            "gst_videomixer2_fill_queues",
            730,
            adj,
            "Buffer from the past, dropping");
        gst_buffer_unref(buf);
        goto LABEL_28;
      }
      v9 = *(guint32 *)(v12 + 148);
      if ( v9 == 0 )
        goto LABEL_116;
      now = *(guint64 *)(v9 + 40);
      if ( v100 < now )
        goto LABEL_34;
      gst_buffer_unref(buf);
      buf = gst_buffer_ref(*(GstBuffer **)(v12 + 148));
      if ( (((guint32)(((guint64)(now)) >> 32)) & (unsigned int)now) == 0xFFFFFFFF
        || (v87 = v100 - now, (((v100 - now) >> 32) & (unsigned int)(v100 - now)) == 0xFFFFFFFF) )
      {
        g_assertion_message_expr(
          0,
          "../I2jGstLib/TwcVideoMixer.c",
          753,
          "gst_videomixer2_fill_queues",
          "start_time != -1 && end_time != -1");
LABEL_116:
        /* GST_BUFFER_DURATION (+56); the same pointer-arithmetic slip as
         * above read a heap word, so every frame got a bogus duration, the
         * mixer kept one buffer "until" a far time and dropped the rest as
         * "Buffer from the past" (the encoder then saw repeated
         * timestamps and stalled). */
        v87 = GST_BUFFER_DURATION(buf);
        if ( (((guint32)(((guint64)(v87)) >> 32)) & (unsigned int)v87) == 0xFFFFFFFF )
        {
          *(guint32 *)(v12 + 148) = buf;
          v93 = 1;
          goto LABEL_29;
        }
        now = v100;
      }
      v88 = now + v87;
      if ( (*(guint32 *)(v12 + 172) & *(guint32 *)(v12 + 168)) == -1 || v88 >= *(guint64 *)(v12 + 168) )
        break;
      if ( GST_LEVEL_WARNING <= _gst_debug_min )
        gst_debug_log(
          gst_videomixer2_debug,
          2,
          "../I2jGstLib/TwcVideoMixer.c",
          "gst_videomixer2_fill_queues",
          757,
          adj,
          "Buffer from the past, dropping");
      buf_drop = buf;
      if ( *(guint32 *)(v12 + 148) == buf )
        goto LABEL_56;
LABEL_27:
      gst_buffer_unref(buf_drop);
LABEL_28:
      v11 = gst_collect_pads_pop(mix->collect, v12);
      gst_mini_object_unref(v11);
      v93 = 1;
LABEL_29:
      sinkpads = sinkpads->next;
      if ( sinkpads == NULL )
        goto LABEL_57;
    }
    v18 = *(guint32 *)(v12 + 72);
    v19 = *(guint32 *)(v12 + 76);
    if ( (((guint64)(v19) << 32) | (guint32)(v18)) > now && v88 >= *(guint64 *)(v12 + 64) )
    {
      v101 = now;
      nowc = ((guint32)(((guint64)(now)) >> 32));
      if ( (((guint64)(((guint32)(((guint64)(now)) >> 32))) << 32) | (guint32)(v101)) < *(guint64 *)(v12 + 64) )
      {
        v101 = *(guint32 *)(v12 + 64);
        nowc = *(guint32 *)(v12 + 68);
      }
      if ( (v19 & v18) != 0xFFFFFFFF && v88 > (((guint64)(v19) << 32) | (guint32)(v18)) )
        v88 = *(guint64 *)(v12 + 72);
      nowd = gst_segment_to_running_time((GstSegment *)(v12 + 16), GST_FORMAT_TIME, ((guint64)(guint32)nowc << 32) | (guint32)v101);
      v40 = gst_segment_to_running_time((GstSegment *)(v12 + 16), GST_FORMAT_TIME, v88);
      v91 = v40;
      if ( (((guint32)(((guint64)(nowd)) >> 32)) & (unsigned int)nowd) == 0xFFFFFFFF || (((guint32)(((guint64)(v40)) >> 32)) & (unsigned int)v40) == 0xFFFFFFFF )
      {
        g_assertion_message_expr(
          0,
          "../I2jGstLib/TwcVideoMixer.c",
          796,
          "gst_videomixer2_fill_queues",
          "start_time != -1 && end_time != -1");
        goto LABEL_130;
      }
      rate = mix->segment.rate;
      if ( rate < 0.0 )
        v42 = rate == -1.0;
      else
        v42 = rate == 1.0;
      if ( !v42 )
      {
        v43 = (double)nowd;
        if ( rate < 0.0 )
        {
          v57 = v43 * -rate;
          rate = -rate;
          if ( v57 >= 9.223372e18 )
          {
            nowd = (long long)(v57 - 9.223372e18);
            nowd = (nowd & ~((guint64)0xFFFFFFFFu << 32)) | ((((((guint64)(nowd) >> 32) & 0xFFFFFFFFu) + (0x80000000)) & 0xFFFFFFFFu) << 32);
          }
          else
          {
            nowd = (long long)v57;
          }
          v45 = (double)v40;
        }
        else
        {
          v44 = v43 * rate;
          if ( v44 >= 9.223372e18 )
          {
            nowd = (long long)(v44 - 9.223372e18);
            nowd = (nowd & ~((guint64)0xFFFFFFFFu << 32)) | ((((((guint64)(nowd) >> 32) & 0xFFFFFFFFu) + (0x80000000)) & 0xFFFFFFFFu) << 32);
          }
          else
          {
            nowd = (long long)v44;
          }
          v45 = (double)v40;
          if ( rate < 0.0 )
            rate = -rate;
        }
        v46 = rate * v45;
        if ( v46 >= 9.223372e18 )
        {
          v91 = (long long)(v46 - 9.223372e18);
          v91 = (v91 & ~((guint64)0xFFFFFFFFu << 32)) | ((((((guint64)(v91) >> 32) & 0xFFFFFFFFu) + (0x80000000)) & 0xFFFFFFFFu) << 32);
        }
        else
        {
          v91 = (long long)v46;
        }
      }
      if ( output_start_time <= v91 )
      {
        if ( output_end_time > nowd )
        {
          if ( GST_LEVEL_DEBUG <= _gst_debug_min )
          {
            if ( (((guint32)(((guint64)(nowd)) >> 32)) & (unsigned int)nowd) == 0xFFFFFFFF )
              gst_debug_log(
                gst_videomixer2_debug,
                5,
                "../I2jGstLib/TwcVideoMixer.c",
                "gst_videomixer2_fill_queues",
                807,
                adj,
                "Taking new buffer with start time %u:%02u:%02u.%09u",
                99,
                99,
                99,
                999999999);
            else
              gst_debug_log(
                gst_videomixer2_debug,
                5,
                "../I2jGstLib/TwcVideoMixer.c",
                "gst_videomixer2_fill_queues",
                807,
                adj,
                "Taking new buffer with start time %u:%02u:%02u.%09u",
                (unsigned int)(nowd / 0x34630B8A000LL),
                (unsigned int)(nowd / 0xDF8475800LL % 0x3C),
                (unsigned int)(nowd / 0x3B9ACA00 % 0x3C),
                (unsigned int)(nowd % 0x3B9ACA00));
          }
          gst_buffer_replace((GstBuffer **)(v12 + 152), buf);
          *(guint64 *)(v12 + 160) = nowd;
          *(guint64 *)(v12 + 168) = v91;
          if ( buf == *(guint32 *)(v12 + 148) )
          {
            gst_buffer_unref(buf);
            gst_buffer_replace((GstBuffer **)(v12 + 148), NULL);
          }
          else
          {
            gst_buffer_unref(buf);
            v47 = gst_collect_pads_pop(mix->collect, v12);
            gst_mini_object_unref(v47);
          }
          v99 = 0;
          goto LABEL_29;
        }
LABEL_121:
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        {
          if ( (((guint32)(((guint64)(nowd)) >> 32)) & (unsigned int)nowd) == 0xFFFFFFFF )
            gst_debug_log(
              gst_videomixer2_debug,
              5,
              "../I2jGstLib/TwcVideoMixer.c",
              "gst_videomixer2_fill_queues",
              823,
              adj,
              "Keeping buffer until %u:%02u:%02u.%09u",
              99,
              99,
              99,
              999999999);
          else
            gst_debug_log(
              gst_videomixer2_debug,
              5,
              "../I2jGstLib/TwcVideoMixer.c",
              "gst_videomixer2_fill_queues",
              823,
              adj,
              "Keeping buffer until %u:%02u:%02u.%09u",
              (unsigned int)(nowd / 0x34630B8A000LL),
              (unsigned int)(nowd / 0xDF8475800LL % 0x3C),
              (unsigned int)(nowd / 0x3B9ACA00 % 0x3C),
              (unsigned int)(nowd % 0x3B9ACA00));
        }
        gst_buffer_unref(buf);
        v99 = 0;
        goto LABEL_29;
      }
      if ( output_end_time <= nowd )
        goto LABEL_121;
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          gst_videomixer2_debug,
          5,
          "../I2jGstLib/TwcVideoMixer.c",
          "gst_videomixer2_fill_queues",
          827,
          adj,
          "Too old buffer -- dropping");
    }
    else if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    {
      gst_debug_log(
        gst_videomixer2_debug,
        5,
        "../I2jGstLib/TwcVideoMixer.c",
        "gst_videomixer2_fill_queues",
        773,
        adj,
        "Buffer outside the segment");
    }
    buf_drop = buf;
    if ( buf != *(guint32 *)(v12 + 148) )
      goto LABEL_27;
LABEL_56:
    gst_buffer_unref(buf_drop);
    gst_buffer_replace((GstBuffer **)(v12 + 148), NULL);
    v93 = 1;
    sinkpads = sinkpads->next;
  }
  while ( sinkpads != NULL );
LABEL_57:
  if ( v93 == 0 )
  {
    if ( v99 != 0 )
      goto LABEL_172;
    if ( (((guint32)(((guint64)(output_start_time)) >> 32)) & (unsigned int)output_start_time) == 0xFFFFFFFF )
    {
      if ( GST_LEVEL_LOG <= _gst_debug_min )
        gst_debug_log(
          gst_videomixer2_debug,
          6,
          "../I2jGstLib/TwcVideoMixer.c",
          "gst_videomixer2_do_qos",
          1093,
          mix,
          "invalid timestamp, can't do QoS, process frame");
    }
    else
    {
      g_mutex_lock(&mix->element.object.lock);
      adja = mix->earliest_time;
      g_mutex_unlock(&mix->element.object.lock);
      if ( (((guint32)(((guint64)(adja)) >> 32)) & (unsigned int)adja) != 0xFFFFFFFF )
      {
        v20 = gst_segment_to_running_time(&mix->segment, 3, output_start_time);
        if ( _gst_debug_min < GST_LEVEL_LOG )
        {
          v24 = _gst_debug_min;
        }
        else
        {
          if ( v20 == -1 )
          {
            nowa = 999999999;
            v21 = 99;
            v23 = 99;
            v22 = (v22 & ~((guint64)0xFFFFFFFFu << 0)) | ((((guint64)(99) & 0xFFFFFFFFu) & 0xFFFFFFFFu) << 0);
          }
          else
          {
            nowa = v20 % 0x3B9ACA00;
            v21 = v20 / 0x3B9ACA00 % 0x3C;
            v22 = v20 / 0x34630B8A000LL;
            v23 = v20 / 0xDF8475800LL % 0x3C;
          }
          gst_debug_log(
            gst_videomixer2_debug,
            6,
            "../I2jGstLib/TwcVideoMixer.c",
            "gst_videomixer2_do_qos",
            1112,
            mix,
            "qostime %u:%02u:%02u.%09u, earliest %u:%02u:%02u.%09u",
            (guint32)v22,
            v23,
            v21,
            nowa,
            (unsigned int)(adja / 0x34630B8A000LL),
            (unsigned int)(adja / 0xDF8475800LL % 0x3C),
            (unsigned int)(adja / 0x3B9ACA00 % 0x3C),
            (unsigned int)(adja % 0x3B9ACA00));
          v24 = _gst_debug_min;
        }
        v25 = adja - v20;
        adjb = adja - v20;
        if ( (((guint32)(((guint64)(v20)) >> 32)) & (unsigned int)v20) != 0xFFFFFFFF && v25 >= 0 && (((gint32)(((guint64)(v25)) >> 32)) > 0 || (guint32)adjb != 0) )
        {
          if ( v24 > 4 )
            gst_debug_log(
              gst_videomixer2_debug,
              5,
              "../I2jGstLib/TwcVideoMixer.c",
              "gst_videomixer2_do_qos",
              1116,
              mix,
              "we are late, drop frame");
        }
        else if ( v24 > 5 )
        {
          gst_debug_log(
            gst_videomixer2_debug,
            6,
            "../I2jGstLib/TwcVideoMixer.c",
            "gst_videomixer2_do_qos",
            1120,
            mix,
            "process frame");
        }
LABEL_70:
        if ( ++f <= 29 )
          goto LABEL_174;
        nowe = gst_clock_get_time(mix->element.clock);
        f = 0;
        if ( GST_LEVEL_INFO <= _gst_debug_min )
        {
          if ( (((guint32)(((guint64)(output_end_time)) >> 32)) & (unsigned int)output_end_time) == 0xFFFFFFFF )
          {
            v58 = 99;
            v92 = 99;
            v95 = 999999999;
            v59 = 99;
          }
          else
          {
            v95 = output_end_time % 0x3B9ACA00;
            v92 = output_end_time / 0x3B9ACA00 % 0x3C;
            v58 = output_end_time / 0xDF8475800LL % 0x3C;
            v59 = output_end_time / 0x34630B8A000LL;
          }
          if ( output_start_time == -1 )
            gst_debug_log(
              gst_videomixer2_debug,
              4,
              "../I2jGstLib/TwcVideoMixer.c",
              "gst_videomixer2_collected",
              1207,
              0,
              "Jitter %d ms., st %u:%02u:%02u.%09u,et %u:%02u:%02u.%09u, delay %d ms., ts_offset=%d ms.",
              (unsigned int)(adjb / 1000000),
              99,
              99,
              99,
              999999999,
              v59,
              v58,
              v92,
              v95,
              (unsigned int)((long long)(nowe - output_start_time) / 1000000),
              (unsigned int)((signed long long)mix->ts_offset / 1000000));
          else
            gst_debug_log(
              gst_videomixer2_debug,
              4,
              "../I2jGstLib/TwcVideoMixer.c",
              "gst_videomixer2_collected",
              1207,
              0,
              "Jitter %d ms., st %u:%02u:%02u.%09u,et %u:%02u:%02u.%09u, delay %d ms., ts_offset=%d ms.",
              (unsigned int)(adjb / 1000000),
              (unsigned int)(output_start_time / 0x34630B8A000LL),
              (unsigned int)(output_start_time / 0xDF8475800LL % 0x3C),
              (unsigned int)(output_start_time / 0x3B9ACA00 % 0x3C),
              (unsigned int)(output_start_time % 0x3B9ACA00),
              v59,
              v58,
              v92,
              v95,
              (unsigned int)((long long)(nowe - output_start_time) / 1000000),
              (unsigned int)((signed long long)mix->ts_offset / 1000000));
        }
        if ( adjb <= 1000000000 )
        {
LABEL_174:
          if ( adjb > 0 )
            goto LABEL_72;
          if ( (int)((gst_clock_get_time(mix->element.clock) - output_start_time) >> 32) >= 1 )
          {
            if ( ++drops % 1024 != 1 || _gst_debug_min < GST_LEVEL_WARNING )
            {
              adjb = 1;
            }
            else
            {
              gst_debug_log(
                gst_videomixer2_debug,
                2,
                "../I2jGstLib/TwcVideoMixer.c",
                "gst_videomixer2_collected",
                1226,
                0,
                "Mixer catch up");
              adjb = 1;
            }
            goto LABEL_72;
          }
          timestamp = gst_util_get_timestamp();
          mix->pts[0] = 0;
          v10 = gst_videomixer2_blend_buffers(mix, output_start_time, output_end_time, &outbuf);
          v63 = tot + gst_util_get_timestamp() - timestamp;
          tot = v63;
          if ( ++n == 300 )
          {
            log_perf = mix->log_perf;
            if ( (log_perf & 1) != 0 )
            {
              g_print((TwcTsMpeUdp *)"Videomixer took %d us.\n", (unsigned int)(v63 / 300 / 1000));
              log_perf = mix->log_perf;
            }
            if ( (log_perf & 2) != 0 )
              g_print(
                (TwcTsMpeUdp *)"Videomixer l1=%4.1f, l2=%4.1f\n",
                (double)((gint64)(((guint64)((mix->pts[0] - output_start_time) >> 32) << 32) | (guint32)(((guint32)(mix->pts[0])) - (int)output_start_time)))
              / 1000000.0,
                (double)((gint64)(((guint64)((mix->pts[1] - output_start_time) >> 32) << 32) | (guint32)(((guint32)(mix->pts[1])) - (int)output_start_time)))
              / 1000000.0);
            n = 0;
            tot = 0;
          }
          ++mix->qos_processed;
        }
        else
        {
          if ( GST_LEVEL_ERROR <= _gst_debug_min )
            gst_debug_log(
              gst_videomixer2_debug,
              1,
              "../I2jGstLib/TwcVideoMixer.c",
              "gst_videomixer2_collected",
              1209,
              0,
              "Jitter > 1 sec.  Resetting QOS");
          gst_videomixer2_reset_qos(mix);
LABEL_72:
          ++mix->qos_dropped;
          v89 = gst_segment_to_stream_time(&mix->segment, 3, output_start_time);
          v26 = gst_segment_to_running_time(&mix->segment, 3, output_start_time);
          v27 = (int)gst_message_new_qos(GST_OBJECT(mix), FALSE, v26, v89, output_start_time,
                                         output_end_time - output_start_time);
          gst_message_set_qos_values((GstMessage *)v27, adjb, mix->proportion, 1000000);
          /* 0x44ec62: processed (+488), dropped (+496) */
          gst_message_set_qos_stats((GstMessage *)v27, GST_FORMAT_BUFFERS, mix->qos_processed, mix->qos_dropped);
          gst_element_post_message(GST_ELEMENT(mix), (GstMessage *)v27);
          v10 = GST_FLOW_OK;
        }
        mix->segment.position = output_end_time;
        ++mix->nframes;
        v28 = (int)g_type_check_instance_cast((GTypeInstance *)(mix), gst_videomixer2_get_type());
        g_mutex_unlock((TwcA52MetaQueueSrc *)(v28 + 192));
        v29 = outbuf;
        if ( outbuf != NULL )
        {
          v30 = mix->pts[0];
          if ( v30 != 0 )
          {
            adjc = v30 - outbuf->pts;
            if ( (unsigned long long)adjc > 0x2160EBF )
            {
              ++mix->pts_skip;
            }
            else
            {
              outbuf->pts = v30;
              ++mix->pts_ovr;
            }
            v31 = mix->log_perf;
            if ( (v31 & 4) != 0 )
            {
              mix->log_perf = v31 & 0xFFFFFFFB;
              v75 = (double)adjc / 1000000.0;
              g_print((TwcTsMpeUdp *)"Videomixer adj=%5.3f, ovr=%d, skip=%d\n", v75, mix->pts_ovr, mix->pts_skip);
              g_print((TwcTsMpeUdp *)"Videomixer adj=%5.3f\n", v75);
              g_print(
                (TwcTsMpeUdp *)"--base=%5.3f, off=%5.3f, start=%5.3f, stop=%5.3f, time=%5.3f\n",
                (double)mix->segment.base / 1000000.0,
                (double)mix->segment.offset / 1000000.0,
                (double)mix->segment.start / 1000000.0,
                (double)mix->segment.stop / 1000000.0,
                (double)mix->segment.time / 1000000.0);
              for ( i = mix->sinkpads; i != NULL; i = i->next )
              {
                v61 = *((unsigned long long **)i->data + 110);
                g_print(
                  (TwcTsMpeUdp *)"  base=%5.3f, off=%5.3f, start=%5.3f, stop=%5.3f, time=%5.3f\n",
                  (double)v61[6] / 1000000.0,
                  (double)v61[7] / 1000000.0,
                  (double)v61[8] / 1000000.0,
                  (double)v61[9] / 1000000.0,
                  (double)v61[10] / 1000000.0);
              }
              v29 = outbuf;
            }
          }
          if ( GST_LEVEL_LOG <= _gst_debug_min )
          {
            duration = v29->duration;
            duration_high = ((guint32)(((guint64)(v29->duration)) >> 32));
            if ( (duration_high & duration) == 0xFFFFFFFF )
            {
              nowb = 99;
              output_start_timea = 99;
              v90 = 999999999;
              adjd = 99;
            }
            else
            {
              v90 = (((guint64)(duration_high) << 32) | (guint32)(duration)) % 0x3B9ACA00;
              output_start_timea = (((guint64)(duration_high) << 32) | (guint32)(duration)) / 0x3B9ACA00 % 0x3C;
              nowb = (((guint64)(duration_high) << 32) | (guint32)(duration)) / 0xDF8475800LL % 0x3C;
              adjd = (((guint64)(duration_high) << 32) | (guint32)(duration)) / 0x34630B8A000LL;
            }
            pts = v29->pts;
            pts_high = ((guint32)(((guint64)(v29->pts)) >> 32));
            if ( pts_high == -1 && pts == -1 )
            {
              v36 = 99;
              v38 = 99;
              v94 = 999999999;
              v37 = (v37 & ~((guint64)0xFFFFFFFFu << 0)) | ((((guint64)(99) & 0xFFFFFFFFu) & 0xFFFFFFFFu) << 0);
            }
            else
            {
              v94 = (((guint64)(pts_high) << 32) | (guint32)(pts)) % 0x3B9ACA00;
              v36 = (((guint64)(pts_high) << 32) | (guint32)(pts)) / 0xDF8475800LL % 0x3C;
              v37 = (((guint64)(pts_high) << 32) | (guint32)(pts)) / 0x34630B8A000LL;
              v38 = (((guint64)(pts_high) << 32) | (guint32)(pts)) / 0x3B9ACA00 % 0x3C;
            }
            gst_debug_log(
              gst_videomixer2_debug,
              6,
              "../I2jGstLib/TwcVideoMixer.c",
              "gst_videomixer2_collected",
              1334,
              mix,
              "Pushing buffer with ts %u:%02u:%02u.%09u and duration %u:%02u:%02u.%09u",
              (guint32)v37,
              v36,
              v38,
              v94,
              adjd,
              nowb,
              output_start_timea,
              v90);
            v29 = outbuf;
          }
          v10 = gst_pad_push(mix->srcpad, v29);
        }
        v39 = (int)g_type_check_instance_cast((GTypeInstance *)(mix), gst_videomixer2_get_type());
        g_mutex_lock(v39 + 192);
        goto done;
      }
      if ( GST_LEVEL_LOG <= _gst_debug_min )
        gst_debug_log(
          gst_videomixer2_debug,
          6,
          "../I2jGstLib/TwcVideoMixer.c",
          "gst_videomixer2_do_qos",
          1102,
          mix,
          "no observation yet, process frame");
    }
    adjb = -1;
    goto LABEL_70;
  }
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      gst_videomixer2_debug,
      5,
      "../I2jGstLib/TwcVideoMixer.c",
      "gst_videomixer2_collected",
      1177,
      mix,
      "Need more data for decisions");
  v10 = GST_FLOW_OK;
done:
  if ( g_atomic_pointer_get(&twc_video_mixer_type_id) == 0 )
  {
LABEL_130:
    if ( g_once_init_enter(&twc_video_mixer_type_id) != 0 )
    {
      v49 = g_intern_static_string("TwcVideoMixer");
      v50 = gst_element_get_type();
      v51 = g_type_register_static_simple(
              v50,
              v49,
              248,
              gst_videomixer2_class_intern_init,
              592,
              gst_videomixer2_init,
              0);
      v103 = gst_videomixer2_child_proxy_init;
      v104 = 0;
      v105 = 0;
      v52 = gst_child_proxy_get_type();
      g_type_add_interface_static(v51, v52, &v103);
      g_once_init_leave(&twc_video_mixer_type_id, v51);
    }
  }
  v16 = (int)g_type_check_instance_cast((GTypeInstance *)(mix), twc_video_mixer_type_id);
  g_mutex_unlock((TwcA52MetaQueueSrc *)(v16 + 192));
  return v10;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_update_src_caps
 * ADDRESS  : 0x00450608 .. 0x004514e7   (IDA ea 0x450608)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:184   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13bda2
 * STATUS   : ok (hexrays)
 * SUMMARY  : Negotiate the output format from the sink pads' common caps (largest geometry wins; see raw for the per-pad iteration) and push/fix the srcpad caps + update mix->info.
 * ========================================================================= */
/* gst_videomixer2_src_setcaps (DWARF TwcVideoMixer.c:1706): inlined into
 * gst_videomixer2_update_src_caps in the binary (no out-of-line copy);
 * reconstructed from that inlined body (0x450608..0x4514e7). */
static gboolean gst_videomixer2_src_setcaps(GstPad *pad, TwcVideoMixer *mix, GstCaps *caps)
{
  GstVideoInfo info;

  if ( GST_LEVEL_INFO <= _gst_debug_min )
    gst_debug_log(gst_videomixer2_debug, GST_LEVEL_INFO, "../I2jGstLib/TwcVideoMixer.c",
                  "gst_videomixer2_src_setcaps", 1711, (GObject *)pad, "set src caps: %p", caps);
  if ( !gst_video_info_from_caps(&info, caps) )
    return FALSE;

  g_mutex_lock(&mix->lock);
  mix->blend = NULL;
  mix->overlay = NULL;
  mix->fill_checker = NULL;
  mix->fill_color = NULL;
  if ( GST_VIDEO_INFO_FPS_N(&mix->info) != GST_VIDEO_INFO_FPS_N(&info)
    || GST_VIDEO_INFO_FPS_D(&mix->info) != GST_VIDEO_INFO_FPS_D(&info) )
  {
    if ( mix->segment.position != GST_CLOCK_TIME_NONE )
    {
      mix->ts_offset = mix->segment.position - mix->segment.start;
      mix->nframes = 0;
    }
    gst_videomixer2_reset_qos(mix);
  }
  mix->info = info;
  TwcVideoMixerBlend_GetFunctions(GST_VIDEO_INFO_FORMAT(&mix->info), &mix->blend, &mix->overlay,
                                  &mix->fill_checker, &mix->fill_color);
  g_mutex_unlock(&mix->lock);

  return gst_pad_set_caps(pad, caps);
}

gboolean gst_videomixer2_update_src_caps(TwcVideoMixer *mix)
{
  GSList *l;
  gint best_width = -1, best_height = -1;
  gdouble best_fps = -1.0, cur_fps;
  gint best_fps_n = -1, best_fps_d = -1;
  gboolean ret = TRUE;

  g_mutex_lock(&mix->setcaps_lock);
  g_mutex_lock(&mix->lock);

  for ( l = mix->sinkpads; l != NULL; l = l->next )
  {
    TwcVideoMixerPad *mpad = (TwcVideoMixerPad *)l->data;
    gint fps_n = GST_VIDEO_INFO_FPS_N(&mpad->info);
    gint fps_d = GST_VIDEO_INFO_FPS_D(&mpad->info);
    gint width = GST_VIDEO_INFO_WIDTH(&mpad->info);
    gint height = GST_VIDEO_INFO_HEIGHT(&mpad->info);
    gint this_width, this_height;

    if ( fps_n == 0 || fps_d == 0 || width == 0 || height == 0 )
      continue;
    this_width = width + MAX(mpad->xpos, 0);
    this_height = height + MAX(mpad->ypos, 0);
    if ( best_width < this_width )
      best_width = this_width;
    if ( best_height < this_height )
      best_height = this_height;
    gst_util_fraction_to_double(fps_n, fps_d, &cur_fps);
    if ( best_fps < cur_fps )
    {
      best_fps = cur_fps;
      best_fps_n = fps_n;
      best_fps_d = fps_d;
    }
  }

  if ( best_fps_n <= 0 && best_fps_d <= 0 )
  {
    best_fps_n = 25;
    best_fps_d = 1;
    best_fps = 25.0;
  }

  if ( best_width > 0 && best_height > 0 && best_fps > 0.0 )
  {
    GstCaps *caps, *peercaps;
    GstStructure *st;
    GstVideoInfo info;

    if ( GST_VIDEO_INFO_FPS_N(&mix->info) != best_fps_n || GST_VIDEO_INFO_FPS_D(&mix->info) != best_fps_d )
    {
      if ( mix->segment.position != GST_CLOCK_TIME_NONE )
      {
        mix->ts_offset = mix->segment.position - mix->segment.start;
        mix->nframes = 0;
      }
    }
    gst_video_info_init(&info);
    gst_video_info_set_format(&info, GST_VIDEO_INFO_FORMAT(&mix->info), best_width, best_height);
    info.fps_n = best_fps_n;
    info.fps_d = best_fps_d;
    info.par_n = GST_VIDEO_INFO_PAR_N(&mix->info);
    info.par_d = GST_VIDEO_INFO_PAR_D(&mix->info);

    caps = gst_video_info_to_caps(&info);
    peercaps = gst_pad_peer_query_caps(mix->srcpad, NULL);
    if ( peercaps != NULL )
    {
      GstCaps *tmp;

      st = gst_caps_get_structure(caps, 0);
      gst_structure_set(st,
                        "width", GST_TYPE_INT_RANGE, 1, G_MAXINT,
                        "height", GST_TYPE_INT_RANGE, 1, G_MAXINT,
                        "framerate", GST_TYPE_FRACTION_RANGE, 0, 1, G_MAXINT, 1,
                        NULL);
      tmp = gst_caps_intersect(caps, peercaps);
      gst_caps_unref(caps);
      gst_caps_unref(peercaps);
      if ( gst_caps_is_empty(tmp) )
      {
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
          gst_debug_log(gst_videomixer2_debug, GST_LEVEL_DEBUG, "../I2jGstLib/TwcVideoMixer.c",
                        "gst_videomixer2_update_src_caps", 271, (GObject *)mix, "empty caps");
        /* INFERRED: the binary leaks tmp here (no unref on this path), kept as is */
        g_mutex_unlock(&mix->lock);
        ret = FALSE;
        goto done;
      }
      caps = gst_caps_truncate(tmp);
      st = gst_caps_get_structure(caps, 0);
      gst_structure_fixate_field_nearest_int(st, "width", best_width);
      gst_structure_fixate_field_nearest_int(st, "height", best_height);
      gst_structure_fixate_field_nearest_fraction(st, "framerate", best_fps_n, best_fps_d);
      gst_structure_get_int(st, "width", &info.width);
      gst_structure_get_int(st, "height", &info.height);
      gst_structure_get_fraction(st, "fraction", &info.fps_n, &info.fps_d);
    }
    gst_caps_unref(caps);

    caps = gst_video_info_to_caps(&info);
    /* TWC: strip fields the downstream elements do not accept */
    gst_structure_remove_fields(gst_caps_get_structure(caps, 0), "interlace-mode", "colorimetry", NULL);
    g_mutex_unlock(&mix->lock);
    ret = gst_videomixer2_src_setcaps(mix->srcpad, mix, caps);
    gst_caps_unref(caps);
  }
  else
  {
    g_mutex_unlock(&mix->lock);
  }
done:
  g_mutex_unlock(&mix->setcaps_lock);
  return ret;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_sink_event
 * ADDRESS  : 0x004514e8 .. 0x00451e6a   (IDA ea 0x4514e8)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:1959   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13d226
 * STATUS   : ok (hexrays)
 * SUMMARY  : CollectPads sink event: CAPS -> per-pad GstVideoInfo + gst_videomixer2_update_src_caps, SEGMENT handling (newseg_pending/flush_stop_pending), FLUSH_STOP, EOS per pad.
 * ========================================================================= */
gboolean __cdecl gst_videomixer2_sink_event(
        GstCollectPads *pads,
        GstCollectData *cdata,
        GstEvent *event,
        TwcVideoMixer *mix)
{
  const void *v4; // esi
  TwcOutMgr *v5; // edi
  int v6; // eax
  TwcOutMgr *v7; // ebp
  const char *v8; // edx
  int v9; // ecx
  const char *v10; // ecx
  const char *name; // eax
  GstEventType v12; // edx
  guint32 *qdata; // eax
  TwcCcQueue *v15; // eax
  TwcOutMgr *v16; // eax
  TwcCcQueue *v17; // eax
  int v18; // eax
  TwcOutMgr *v19; // eax
  TwcOutMgr *v20; // ebp
  int v21; // eax
  gboolean updated; // eax
  int v23; // eax
  GType g_type; // eax
  int v25; // eax
  int v26; // ebp
  int type; // eax
  int v28; // eax
  int v29; // eax
  int v30; // esi
  int v31; // eax
  int v32; // esi
  int v33; // eax
  int v34; // ebp
  int v35; // eax
  int v36; // ebp
  int v37; // eax
  int v38; // eax
  int v39; // eax
  int v40; // eax
  int v41; // esi
  int v42; // eax
  int v43; // esi
  int v44; // eax
  int v45; // [esp+4h] [ebp-168h]
  const char *v46; // [esp+50h] [ebp-11Ch]
  int v47; // [esp+50h] [ebp-11Ch]
  int v48; // [esp+50h] [ebp-11Ch]
  const char *ret; // [esp+54h] [ebp-118h]
  gboolean reta; // [esp+54h] [ebp-118h]
  TwcOutMgr *v51; // [esp+58h] [ebp-114h]
  int v52; // [esp+58h] [ebp-114h]
  int v53; // [esp+5Ch] [ebp-110h]
  GstCaps *caps; // [esp+68h] [ebp-104h] BYREF
  void (__cdecl *v55)(gpointer, gpointer); // [esp+6Ch] [ebp-100h] BYREF
  int v56; // [esp+70h] [ebp-FCh]
  int v57; // [esp+74h] [ebp-F8h]
  GstSegment seg; // [esp+78h] [ebp-F4h] BYREF (Hex-Rays split it: seg.format at +0x18 was 'v59')
  guint32 v60[35]; // [esp+E0h] [ebp-8Ch] BYREF

  v4 = cdata;
  v5 = (TwcOutMgr *)mix;
  v6 = (int)g_type_check_instance_cast((GTypeInstance *)(cdata->pad), gst_videomixer2_pad_get_type());
  v7 = (TwcOutMgr *)v6;
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
  {
    if ( v6 != 0 )
    {
      v8 = *(const char **)(v6 + 20);
      if ( v8 == NULL )
        v8 = "(NULL)";
      v9 = *(guint32 *)(v6 + 24);
      if ( v9 != 0 )
      {
        v10 = *(const char **)(v9 + 20);
        if ( v10 == NULL )
          v10 = "(NULL)";
      }
      else
      {
        v10 = "''";
      }
    }
    else
    {
      v8 = "''";
      v10 = "''";
    }
    v46 = v8;
    ret = v10;
    name = (const char *)gst_event_type_get_name(event->type);
    gst_debug_log(
      gst_videomixer2_debug,
      5,
      "../I2jGstLib/TwcVideoMixer.c",
      "gst_videomixer2_sink_event",
      1966,
      v7,
      "Got %s event on pad %s:%s",
      name,
      ret,
      v46);
  }
  v12 = event->type;
  if ( v12 == GST_EVENT_CAPS )
  {
    gst_event_parse_caps(event, &caps);
    v4 = caps;
    v15 = (TwcCcQueue *)gst_object_get_type();
    v16 = (TwcOutMgr *)g_type_check_instance_cast((GTypeInstance *)(mix), v15);
    v51 = v16;
    v17 = (TwcCcQueue *)gst_pad_get_type();
    v18 = (int)g_type_check_instance_cast((GTypeInstance *)(v7), (GType)v17);
    v5 = (TwcOutMgr *)v18;
    if ( _gst_debug_min < GST_LEVEL_DEBUG )
      goto LABEL_20;
  }
  else
  {
    if ( v12 != GST_EVENT_SEGMENT )
    {
      if ( v12 == GST_EVENT_FLUSH_STOP )
      {
        mix->newseg_pending = 1;
        mix->flush_stop_pending = 0;
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
          gst_debug_log(
            gst_videomixer2_debug,
            5,
            "../I2jGstLib/TwcVideoMixer.c",
            "gst_videomixer2_update_qos",
            632,
            mix,
            "Updating QoS: proportion %lf, diff %s%u:%02u:%02u.%09u, timestamp %u:%02u:%02u.%09u",
            0.5,
            "",
            0,
            0,
            0,
            0,
            99,
            99,
            99,
            999999999);
        g_mutex_lock(&mix->element.object.lock);
        mix->proportion = 0.5;
        mix->earliest_time = -1;
        g_mutex_unlock(&mix->element.object.lock);
        mix->qos_dropped = 0;
        mix->qos_processed = 0;
        gst_mini_object_replace((char *)v7[27].base.qdata + 152, 0);
        qdata = v7[27].base.qdata;
        qdata[40] = -1;
        qdata[41] = -1;
        qdata[42] = -1;
        qdata[43] = -1;
        gst_segment_init(&mix->segment, 3);
        mix->segment.position = -1;
        mix->ts_offset = 0;
        mix->nframes = 0;
      }
      return gst_collect_pads_event_default(pads, cdata, event, 0);
    }
    gst_event_copy_segment(event, &seg);
    if ( seg.format == GST_FORMAT_TIME )
      return gst_collect_pads_event_default(pads, cdata, event, 0);
    /* g_assert (seg.format == GST_FORMAT_TIME): noreturn */
    g_assertion_message_expr(NULL, "../I2jGstLib/TwcVideoMixer.c", 1985, "gst_videomixer2_sink_event",
                             "seg.format == GST_FORMAT_TIME");
  }
  gst_debug_log(
    gst_videomixer2_debug,
    4,
    "../I2jGstLib/TwcVideoMixer.c",
    "gst_videomixer2_pad_sink_setcaps",
    320,
    v18,
    "Setting caps %p",
    v4);
LABEL_20:
  v19 = (TwcOutMgr *)g_type_check_instance_cast((GTypeInstance *)(v51), gst_videomixer2_get_type());
  v20 = v19;
  v21 = (int)g_type_check_instance_cast((GTypeInstance *)(v5), gst_videomixer2_pad_get_type());
  v52 = v21;
  updated = gst_video_info_from_caps(v60, v4);
  if ( updated != 0 )
  {
    v23 = (int)g_type_check_instance_cast((GTypeInstance *)(v20), gst_videomixer2_get_type());
    g_mutex_lock(v23 + 192);
    g_type = v20[14].base.g_type_instance.g_class->g_type;
    if ( g_type == 0
      || g_type == *(guint32 *)v60[0]
      && v20[17].base.g_type_instance.g_class == (GTypeClass *)v60[12]
      && v20[17].base.ref_count == v60[13] )
    {
      memcpy(&v20[14], v60, 112);
      memcpy((void *)(v52 + 304), v60, 112);
      v29 = (int)g_type_check_instance_cast((GTypeInstance *)(v20), gst_videomixer2_get_type());
      g_mutex_unlock((TwcA52MetaQueueSrc *)(v29 + 192));
      updated = gst_videomixer2_update_src_caps(v20);
    }
    else
    {
      if ( GST_LEVEL_ERROR <= _gst_debug_min )
        gst_debug_log(
          gst_videomixer2_debug,
          1,
          "../I2jGstLib/TwcVideoMixer.c",
          "gst_videomixer2_pad_sink_setcaps",
          335,
          v5,
          "Caps not compatible with other pads' caps");
      v25 = (int)g_type_check_instance_cast((GTypeInstance *)(v20), gst_videomixer2_get_type());
      g_mutex_unlock((TwcA52MetaQueueSrc *)(v25 + 192));
      updated = 0;
    }
  }
  else if ( GST_LEVEL_ERROR <= _gst_debug_min )
  {
    gst_debug_log(
      gst_videomixer2_debug,
      1,
      "../I2jGstLib/TwcVideoMixer.c",
      "gst_videomixer2_pad_sink_setcaps",
      326,
      v5,
      "Failed to parse caps");
    updated = 0;
  }
  reta = updated;
  gst_mini_object_unref(event);
  return reta;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_src_event
 * ADDRESS  : 0x00451e6c .. 0x00452c9e   (IDA ea 0x451e6c)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:1575   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13deca
 * STATUS   : ok (hexrays)
 * SUMMARY  : Src event: QoS handling (proportion/earliest_time update with the "Updating QoS: ..." logging math), SEEK forwarded to all sink pads, FLUSH_START/STOP bookkeeping.
 * ========================================================================= */
gboolean __cdecl gst_videomixer2_src_event(GstPad *pad, GstObject *parent, GstEvent *event)
{
  int v3; // eax
  int v4; // ebp
  GstEventType v5; // eax
  gboolean v6; // ebx
  unsigned int v8; // ebx
  int v9; // esi
  gdouble v10; // st7
  int v11; // eax
  int *v12; // ebx
  int v13; // esi
  double v14; // st6
  double v15; // rt1
  double v16; // st6
  double v17; // st7
  gboolean v18; // zf
  int v19; // eax
  double v20; // st5
  double v21; // st4
  double v22; // st5
  double v23; // st5
  int v24; // eax
  double v25; // st5
  double v26; // st5
  int v27; // eax
  GstObject *v28; // eax
  int v29; // ecx
  guint32 *v30; // eax
  double v31; // rt0
  double v32; // rt0
  double v33; // st5
  double v34; // st4
  double v35; // rt2
  double v36; // st5
  double v37; // st6
  double v38; // st7
  double v39; // st5
  double v40; // rt2
  int v41; // ebx
  int v42; // eax
  int v43; // ebx
  int v44; // eax
  GstObject *v45; // eax
  double v46; // rt0
  long long v47; // rax
  int v48; // edx
  const char *v49; // eax
  int v50; // ebx
  int v51; // eax
  int v52; // ebx
  int v53; // eax
  int v54; // ebx
  int v55; // eax
  int v56; // ebx
  int v57; // eax
  long long v58; // [esp+70h] [ebp-DCh]
  int v59; // [esp+78h] [ebp-D4h]
  int v60; // [esp+7Ch] [ebp-D0h]
  double v61; // [esp+80h] [ebp-CCh]
  int v62; // [esp+88h] [ebp-C4h]
  int v63; // [esp+8Ch] [ebp-C0h]
  int v64; // [esp+98h] [ebp-B4h]
  int v65; // [esp+9Ch] [ebp-B0h]
  int v66; // [esp+A0h] [ebp-ACh]
  int v67; // [esp+A4h] [ebp-A8h]
  GstFormat fmt[4]; // [esp+B0h] [ebp-9Ch] BYREF
  GstSeekFlags flags[4]; // [esp+C0h] [ebp-8Ch] BYREF
  GstSeekType start_type[4]; // [esp+D0h] [ebp-7Ch] BYREF
  GstSeekType stop_type[3]; // [esp+E0h] [ebp-6Ch] BYREF
  GstQOSType type; // [esp+ECh] [ebp-60h] BYREF
  unsigned int start; // [esp+F0h] [ebp-5Ch] BYREF
  int v74; // [esp+F4h] [ebp-58h]
  gint64 start64;   /* parse_seek start / parse_qos diff; Hex-Rays split it into start (lo) / v74 (hi) at esp+0xF0/0xF4 */
  guint64 stop[2]; // [esp+100h] [ebp-4Ch] BYREF
  gdouble rate; // [esp+110h] [ebp-3Ch] BYREF
  void (__cdecl *v77)(gpointer, gpointer); // [esp+124h] [ebp-28h] BYREF
  int v78; // [esp+128h] [ebp-24h]
  int v79; // [esp+12Ch] [ebp-20h]

  v3 = (int)g_type_check_instance_cast((GTypeInstance *)(parent), gst_videomixer2_get_type());
  v4 = v3;
  v5 = event->type;
  if ( v5 == GST_EVENT_SEEK )
  {
    gst_event_parse_seek(event, &rate, fmt, flags, start_type, &start64, stop_type, (gint64 *)stop);
    start = (guint32)start64;
    v74 = (int)(start64 >> 32);
    if ( rate <= 0.0 )
    {
      if ( GST_LEVEL_ERROR <= _gst_debug_min )
        gst_debug_log(
          gst_videomixer2_debug,
          1,
          "../I2jGstLib/TwcVideoMixer.c",
          "gst_videomixer2_src_event",
          1610,
          v4,
          "Negative rates not supported yet");
      goto LABEL_17;
    }
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        gst_videomixer2_debug,
        5,
        "../I2jGstLib/TwcVideoMixer.c",
        "gst_videomixer2_src_event",
        1616,
        v4,
        "Handling SEEK event");
    if ( (flags[0] & 1) != 0 )
    {
      v45 = (GstObject *)gst_event_new_flush_start();
      gst_pad_push_event(*(GstPad **)(v4 + 184), v45);
      gst_collect_pads_set_flushing(*(guint32 *)(v4 + 208), 1);
    }
    g_rec_mutex_lock(*(guint32 *)(v4 + 208) + 68);
    v10 = rate;
    if ( rate < 0.0 )
      v10 = -rate;
    v11 = (int)g_type_check_instance_cast((GTypeInstance *)(v4), gst_videomixer2_get_type());
    g_mutex_lock(v11 + 192);
    v12 = *(int **)(v4 + 212);
    if ( v12 == NULL )
    {
LABEL_50:
      v27 = (int)g_type_check_instance_cast((GTypeInstance *)(v4), gst_videomixer2_get_type());
      g_mutex_unlock((TwcA52MetaQueueSrc *)(v27 + 192));
      gst_segment_do_seek((GstSegment *)(v4 + 352), rate, fmt[0], flags[0],
                          start_type[0], start64, stop_type[0], stop[0], NULL);
      *(guint32 *)(v4 + 424) = -1;
      *(guint32 *)(v4 + 428) = -1;
      *(guint32 *)(v4 + 456) = 0;
      *(guint32 *)(v4 + 460) = 0;
      *(guint32 *)(v4 + 464) = 0;
      *(guint32 *)(v4 + 468) = 0;
      *(guint32 *)(v4 + 336) = 1;
      if ( (flags[0] & 1) != 0 )
      {
        gst_collect_pads_set_flushing(*(guint32 *)(v4 + 208), 0);
        *(guint32 *)(v4 + 340) = 1;
      }
      g_rec_mutex_unlock(*(guint32 *)(v4 + 208) + 68);
      gst_videomixer2_reset_qos((TwcVideoMixer *)v4);
      v6 = gst_videomixer2_push_sink_event((TwcVideoMixer *)v4, event);
      if ( g_atomic_int_compare_and_exchange((gint *)(v4 + 340), 1, 0) == 0 )   /* flush_stop_pending */
        return v6;
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          gst_videomixer2_debug,
          5,
          "../I2jGstLib/TwcVideoMixer.c",
          "gst_videomixer2_src_event",
          1685,
          v4,
          "pending flush stop");
      v28 = (GstObject *)gst_event_new_flush_stop(1);
      gst_pad_push_event(*(GstPad **)(v4 + 184), v28);
      return v6;
    }
    while ( 1 )
    {
      v13 = *v12;
      if ( (flags[0] & 1) != 0 )
      {
        gst_mini_object_replace(*(guint32 *)(v13 + 440) + 152, 0);
        v30 = *(guint32 **)(v13 + 440);
        v30[42] = -1;
        v30[43] = -1;
        v30[40] = -1;
        v30[41] = -1;
      }
      else
      {
        v14 = *(double *)(v4 + 360);
        if ( v14 < 0.0 )
        {
          if ( v10 != -v14 )
          {
            v31 = v14;
            v16 = v10;
            v17 = v31;
LABEL_62:
            v18 = v17 == -1.0;
LABEL_31:
            if ( v18 )
            {
              v10 = v16;
            }
            else
            {
              v19 = *(guint32 *)(v13 + 440);
              if ( *(guint32 *)(v19 + 152) != 0 )
              {
                v20 = (double)*(unsigned long long *)(v19 + 160);
                if ( v17 < 0.0 )
                {
                  v32 = v20;
                  v33 = -v17;
                  v34 = v32 / -v17;
                  if ( v34 >= 9.223372e18 )
                  {
                    *(guint64 *)(v19 + 160) = (long long)(v34 - 9.223372e18);
                    v46 = v16;
                    v37 = v33;
                    v38 = v46;
                    *(guint32 *)(v19 + 164) += 0x80000000;
                  }
                  else
                  {
                    v35 = v33;
                    v36 = v16;
                    v37 = v35;
                    v38 = v36;
                    *(guint64 *)(v19 + 160) = (long long)v34;
                  }
                  v39 = v38;
                  v17 = v37;
                  v40 = v39;
                  v22 = (double)*(unsigned long long *)(v19 + 168);
                  v16 = v40;
                }
                else
                {
                  v21 = v20 / v17;
                  if ( v21 >= 9.223372e18 )
                  {
                    *(guint64 *)(v19 + 160) = (long long)(v21 - 9.223372e18);
                    *(guint32 *)(v19 + 164) += 0x80000000;
                  }
                  else
                  {
                    *(guint64 *)(v19 + 160) = (long long)v21;
                  }
                  v22 = (double)*(unsigned long long *)(v19 + 168);
                  if ( v17 < 0.0 )
                    v17 = -v17;
                }
                v23 = v22 / v17;
                v10 = v16;
                if ( v23 >= 9.223372e18 )
                {
                  *(guint64 *)(v19 + 168) = (long long)(v23 - 9.223372e18);
                  *(guint32 *)(v19 + 172) += 0x80000000;
                }
                else
                {
                  *(guint64 *)(v19 + 168) = (long long)v23;
                }
              }
              else
              {
                v10 = v16;
              }
            }
            if ( v10 != 1.0 )
            {
              v24 = *(guint32 *)(v13 + 440);
              if ( *(guint32 *)(v24 + 152) != 0 )
              {
                v25 = (double)*(unsigned long long *)(v24 + 160) * v10;
                if ( v25 >= 9.223372e18 )
                {
                  *(guint64 *)(v24 + 160) = (long long)(v25 - 9.223372e18);
                  *(guint32 *)(v24 + 164) += 0x80000000;
                }
                else
                {
                  *(guint64 *)(v24 + 160) = (long long)v25;
                }
                v26 = (double)*(unsigned long long *)(v24 + 168) * v10;
                if ( v26 >= 9.223372e18 )
                {
                  *(guint64 *)(v24 + 168) = (long long)(v26 - 9.223372e18);
                  *(guint32 *)(v24 + 172) += 0x80000000;
                }
                else
                {
                  *(guint64 *)(v24 + 168) = (long long)v26;
                }
              }
            }
          }
        }
        else
        {
          v15 = v14;
          v16 = v10;
          v17 = v15;
          if ( v16 != v15 )
          {
            if ( v17 < 0.0 )
              goto LABEL_62;
            v18 = v17 == 1.0;
            goto LABEL_31;
          }
          v10 = v16;
        }
      }
      v12 = (int *)v12[1];
      if ( v12 == NULL )
        goto LABEL_50;
    }
  }
  if ( v5 == GST_EVENT_NAVIGATION )
  {
LABEL_17:
    gst_mini_object_unref(event);
    return 0;
  }
  if ( v5 != GST_EVENT_QOS )
    return gst_videomixer2_push_sink_event((TwcVideoMixer *)v4, event);
  /* diff is a GstClockTimeDiff at esp+0xF0 (start = lo, v74 = hi): parse
   * into the 64-bit start64 and split it as the seek path does */
  gst_event_parse_qos(event, &type, &rate, &start64, stop);
  start = (guint32)start64;
  v74 = (int)(start64 >> 32);
  v58 = stop[0];
  v8 = start;
  v9 = v74;
  v61 = rate;
  if ( _gst_debug_min < GST_LEVEL_DEBUG )
  {
    v62 = ~((guint32)(((guint64)(stop[0])) >> 32));
    v60 = ~((guint32)(stop[0]));
  }
  else
  {
    v62 = ~((guint32)(((guint64)(stop[0])) >> 32));
    v60 = ~((guint32)(stop[0]));
    if ( stop[0] == -1 )
    {
      v64 = 999999999;
      v63 = 99;
      v59 = 99;
      v29 = 99;
    }
    else
    {
      v64 = stop[0] % 0x3B9ACA00uLL;
      v63 = stop[0] / 0x3B9ACA00uLL % 0x3C;
      v59 = stop[0] / 0xDF8475800uLL % 0x3C;
      v29 = stop[0] / 0x34630B8A000uLL;
    }
    v47 = (v47 & ~((guint64)0xFFFFFFFFu << 32)) | ((((guint64)(v74 >> 31) & 0xFFFFFFFFu) & 0xFFFFFFFFu) << 32);
    v47 = (v47 & ~((guint64)0xFFFFFFFFu << 0)) | ((((guint64)(v74 >> 31) & 0xFFFFFFFFu) & 0xFFFFFFFFu) << 0);
    v65 = ((((guint64)(v74 ^ (unsigned int)(v74 >> 31)) << 32) | (guint32)(start ^ (v74 >> 31))) - v47) % 0x3B9ACA00;
    v66 = ((((guint64)(v74 ^ (unsigned int)(v74 >> 31)) << 32) | (guint32)(start ^ (v74 >> 31))) - v47) / 0x3B9ACA00 % 0x3C;
    v67 = ((((guint64)(v74 ^ (unsigned int)(v74 >> 31)) << 32) | (guint32)(start ^ (v74 >> 31))) - v47) / 0xDF8475800LL % 0x3C;
    v48 = ((((guint64)(v74 ^ (unsigned int)(v74 >> 31)) << 32) | (guint32)(start ^ (v74 >> 31))) - v47) / 0x34630B8A000LL;
    v49 = "";
    if ( v74 < 0 )
      v49 = "-";
    gst_debug_log(
      gst_videomixer2_debug,
      5,
      "../I2jGstLib/TwcVideoMixer.c",
      "gst_videomixer2_update_qos",
      632,
      v4,
      "Updating QoS: proportion %lf, diff %s%u:%02u:%02u.%09u, timestamp %u:%02u:%02u.%09u",
      rate,
      v49,
      v48,
      v67,
      v66,
      v65,
      v29,
      v59,
      v63,
      v64);
  }
  g_mutex_lock(v4 + 12);
  *(double *)(v4 + 472) = v61;
  if ( (v60 | v62) != 0 )
  {
    if ( v9 >= 0 && (v9 > 0 || v8 != 0) )
      *(guint64 *)(v4 + 480) = v58
                            + 2 * (((guint64)(v9) << 32) | (guint32)(v8))
                            + gst_util_uint64_scale_int(GST_SECOND, *(guint32 *)(v4 + 284), *(guint32 *)(v4 + 280));
    else
      *(guint64 *)(v4 + 480) = (((guint64)(v9) << 32) | (guint32)(v8)) + v58;
  }
  else
  {
    *(guint32 *)(v4 + 480) = -1;
    *(guint32 *)(v4 + 484) = -1;
  }
  g_mutex_unlock((TwcA52MetaQueueSrc *)(v4 + 12));
  return gst_videomixer2_push_sink_event((TwcVideoMixer *)v4, event);
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_pad_get_type
 * ADDRESS  : 0x00452ca0 .. 0x00452d29   (IDA ea 0x452ca0)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:170   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13e893
 * STATUS   : ok (hexrays)
 * SUMMARY  : G_DEFINE_TYPE getter: register "TwcVideoMixerPad" (class 116 B / instance 448 B) once.
 * ========================================================================= */
GType gst_videomixer2_pad_get_type(void)
{
  /* G_DEFINE_TYPE (TwcVideoMixerPad, gst_videomixer2_pad, GST_TYPE_PAD) as
   * compiled at 0x452ca0: storage 0x4d55c0, name "TwcVideoMixerPad"
   * (0x4a0caa), class 0x74, instance 0x1c0. */
  /* storage shared with the inlined copies of this getter (file scope) */

  if (g_once_init_enter(&twc_video_mixer_pad_type_id)) {
    GType g_define_type_id = g_type_register_static_simple(gst_pad_get_type(),
        g_intern_static_string("TwcVideoMixerPad"), 0x74,
        (GClassInitFunc) gst_videomixer2_pad_class_intern_init, 0x1c0,
        (GInstanceInitFunc) gst_videomixer2_pad_init, (GTypeFlags) 0);
    g_once_init_leave(&twc_video_mixer_pad_type_id, g_define_type_id);
  }
  return twc_video_mixer_pad_type_id;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_get_type
 * ADDRESS  : 0x00452d2c .. 0x00452deb   (IDA ea 0x452d2c)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:623   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13e97b
 * STATUS   : ok (hexrays)
 * SUMMARY  : G_DEFINE_TYPE getter: register "TwcVideoMixer" + GstChildProxy interface (class 248 B / instance 592 B) once.
 * ========================================================================= */
GType gst_videomixer2_get_type(void)
{
  /* G_DEFINE_TYPE_WITH_CODE (TwcVideoMixer, gst_videomixer2, GST_TYPE_ELEMENT,
   *     G_IMPLEMENT_INTERFACE (GST_TYPE_CHILD_PROXY,
   *         gst_videomixer2_child_proxy_init)) as compiled at 0x452d2c:
   * storage 0x4d55c4, name "TwcVideoMixer" (0x4a0f46), class 0xf8,
   * instance 0x250, interface info {0x44a2c0, NULL, NULL}. */
  /* storage shared with the inlined copies of this getter (file scope) */

  if (g_once_init_enter(&twc_video_mixer_type_id)) {
    GType g_define_type_id = g_type_register_static_simple(gst_element_get_type(),
        g_intern_static_string("TwcVideoMixer"), 0xf8,
        (GClassInitFunc) gst_videomixer2_class_intern_init, 0x250,
        (GInstanceInitFunc) gst_videomixer2_init, (GTypeFlags) 0);
    {
      const GInterfaceInfo g_implement_interface_info = {
        (GInterfaceInitFunc) gst_videomixer2_child_proxy_init, NULL, NULL
      };
      g_type_add_interface_static(g_define_type_id, gst_child_proxy_get_type(),
                                  &g_implement_interface_info);
    }
    g_once_init_leave(&twc_video_mixer_type_id, g_define_type_id);
  }
  return twc_video_mixer_type_id;
}

/* ===========================================================================
 * FUNCTION : gst_videomixer2_release_pad
 * ADDRESS  : 0x00452dec .. 0x00453217   (IDA ea 0x452dec)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2149   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13eaa1
 * STATUS   : ok (hexrays)
 * SUMMARY  : Release a request pad: remove from collectpads + sinkpads (zorder-sorted list) + element, child-proxy child_removed, unref.
 * ========================================================================= */
void __cdecl gst_videomixer2_release_pad(GstElement *element, GstPad *pad)
{
  int v2; // eax
  int v3; // ebx
  int v4; // eax
  TwcOutMgr *v5; // eax
  TwcOutMgr *v6; // ebp
  volatile guint ref_count; // edi
  int v8; // eax
  int v9; // ebp
  TwcCcQueue *v10; // eax
  int v11; // eax
  int v12; // ebp
  int v13; // eax
  TwcCcQueue *v14; // eax
  int v15; // eax
  int v16; // ebx
  int type; // eax
  int v18; // ebx
  int v19; // eax
  int v20; // ebp
  int v21; // eax
  int v22; // ebp
  int v23; // eax
  int v24; // ebp
  int v25; // eax
  int v26; // eax
  int v27; // eax
  int v28; // [esp+4h] [ebp-58h]
  int v29; // [esp+28h] [ebp-34h]
  int v30; // [esp+2Ch] [ebp-30h]
  void (__cdecl *v31)(gpointer, gpointer); // [esp+34h] [ebp-28h] BYREF
  int v32; // [esp+38h] [ebp-24h]
  int v33; // [esp+3Ch] [ebp-20h]

  v2 = (int)g_type_check_instance_cast((GTypeInstance *)(element), gst_videomixer2_get_type());
  v3 = v2;
  v4 = (int)g_type_check_instance_cast((GTypeInstance *)(v3), gst_videomixer2_get_type());
  g_mutex_lock(v4 + 192);
  if ( g_slist_find(*(guint32 *)(v3 + 212), pad) != 0 )
  {
    v5 = (TwcOutMgr *)g_type_check_instance_cast((GTypeInstance *)(pad), gst_videomixer2_pad_get_type());
    v6 = v5;
    *(guint32 *)(v3 + 212) = g_slist_remove(*(guint32 *)(v3 + 212), pad);
    ref_count = v6[1].base.ref_count;
    v8 = (int)g_type_check_instance_cast((GTypeInstance *)(v6), 0x50);
    v9 = v8;
    v10 = (TwcCcQueue *)gst_child_proxy_get_type();
    v11 = (int)g_type_check_instance_cast((GTypeInstance *)(v3), v10);
    gst_child_proxy_child_removed(v11, v9, ref_count);
    --*(guint32 *)(v3 + 216);
    v12 = **(guint32 **)(v3 + 224);
    v13 = (int)g_type_check_instance_cast((GTypeInstance *)(v3), gst_videomixer2_get_type());
    g_mutex_unlock((TwcA52MetaQueueSrc *)(v13 + 192));
    gst_collect_pads_remove_pad(*(GstElement **)(v3 + 208), pad);
    if ( v12 != 0 )
      gst_videomixer2_update_src_caps((TwcVideoMixer *)v3);
    gst_element_remove_pad(element, pad);
  }
  else
  {
    g_log(0, 16, "Unknown pad %s", pad->object.name);
    v14 = (TwcCcQueue *)gst_videomixer2_get_type();
    v15 = (int)g_type_check_instance_cast((GTypeInstance *)(v3), v14);
    g_mutex_unlock((TwcA52MetaQueueSrc *)(v15 + 192));
  }
}

/* ===========================================================================
 * FUNCTION : twc_video_mixer_install
 * ADDRESS  : 0x00453218 .. 0x00453283   (IDA ea 0x453218)
 * SOURCE   : ../I2jGstLib/TwcVideoMixer.c:2396   (CU ../I2jGstLib/TwcVideoMixer.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x13f12f
 * STATUS   : ok (hexrays)
 * SUMMARY  : gst_plugin_register_static("twcvideomixer", 0.0.1, LGPL, Twc, weather.com); "Failed to install AudioMixer\n" on failure (string kept faithful - it is the AudioMixer text in the binary).
 * ========================================================================= */
void twc_video_mixer_install()
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twcvideomixer",
         "VideoMixer w/twc enhancements",
         plugin_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install AudioMixer\n");
}

