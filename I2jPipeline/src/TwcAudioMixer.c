/* ===========================================================================
 * TwcAudioMixer.c -- 'twcaudiomixer' element (GstLiveAdder): live audio mixer
 *
 * Purpose in the pipeline
 * -----------------------
 * TWC's fork of Collabora's GstLiveAdder ("Live Adder"): mixes several live,
 * discontinuous audio streams (broadcast program, PRC clip, test tone, EM
 * audio) into one continuous output timeline.  Each request sink pad buffers
 * into a shared GQueue (gst_live_live_adder_chain normalizes the incoming
 * timestamps into the element's timeline, tracking per-pad segments and
 * expected timestamps), and the src pad loop (gst_live_adder_loop) waits for
 * the configured buffer latency ("latency" ms) and sums the queued samples
 * with the per-sample-format mix kernels (add_int8..add_float64) into one
 * output buffer per tick, pacing next_timestamp against the pipeline clock.
 * A 'debug-str' property provides runtime commands and there is an optional
 * raw PCM capture ("Audio.pcm").
 *
 * ELEMENT / PROPERTY INVENTORY (reconstructed contract)
 * -----------------------------------------------------
 * Element "twcaudiomixer" (GType "TwcAudioMixer" == struct _GstLiveAdder, a
 * GstElement subclass; class size 248, instance size 576).  Registered by
 * twc_audio_mixer_install (gst_plugin_register_static v"0.0.1", "LGPL",
 * "Twc", "http://weather.com/") and plugin_init (gst_element_register).
 * Debug category "liveadder" ("Live Adder").
 * Metadata (gst_element_class_set_static_metadata):
 *   long name  : "Live Adder element"
 *   class      : "Generic/Audio"
 *   description: "Mixes live/discontinuous audio streams"
 *   author     : "Olivier Crete <olivier.crete@collabora.co.uk>"  (upstream)
 * Pad templates (static, contents in .data): gst_live_adder_src_template
 * ("src") and gst_live_adder_sink_template (request sink pads, "sink_%u" per
 * gst_live_adder_request_new_pad).
 * Properties:
 *   1 "latency"            guint   "Buffer latency in ms" -- "Amount of data
 *                                  to buffer" [0..G_MAXUINT, default 60,
 *                                  flags 227]
 *   2 "current-level-time" guint64 "Length of queue in ticks" -- "Amount of
 *                                  data buffered" [RO, flags 225; returns
 *                                  tsOld - tsNew]
 *   3 "debug-str"          string  "debug command" (flags 2): split
 *                                  'cmd [arg]' at the first space --
 *                                  "audfile" toggles the "Audio.pcm" raw PCM
 *                                  capture (audFile), "trace <n>" sets
 *                                  trace_flags; "dump" is matched first but
 *                                  has no body in the export (INFERRED: like
 *                                  the other lost-statement sites, its body
 *                                  did not survive decompilation).
 * GObjectClass slots: set_property (+12), get_property (+16), finalize (+24);
 * GstElementClass: request_new_pad (+124), release_pad (+128), change_state
 * (+140).
 *
 * Key data structures
 * -------------------
 * - TwcAudioMixer = struct _GstLiveAdder (../I2jGstLib/TwcAudioMixer.h:58,
 *   size 576): srcpad, padcount + sinkpads list, srcresult, clock_id, the
 *   shared buffers GQueue + not_empty_cond, next_timestamp, negotiated
 *   GstAudioInfo, the selected mix kernel (func: GstLiveAdderFunction),
 *   latency_ms/peer_latency, segment_pending/playing, tsOld/tsNew level
 *   bookkeeping, audFile (PCM capture) and trace_flags.
 * - GstLiveAdderPadPrivate (../I2jGstLib/TwcAudioMixer.c:98, size 120):
 *   per-sinkpad GstSegment (+0), eos (+104) and expected_timestamp (+112).
 * - The add_* family (c:174-181) are the eight GstLiveAdderFunction mix
 *   kernels, one per sample format.
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcAudioMixer.c  Funcs: 31 @ 0x00418f10 .. 0x0041e5xx
 * Each function keeps address + original source line + DWARF DIE locator.
 * ===========================================================================*/

#include "TwcAudioMixer.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <glib.h>
#include <gst/gst.h>
#include <gst/audio/audio.h>
#include "TwcAudioMixMeta.h"   /* twc_audio_mix_meta_api_get_type */

/* File-scope statics (IDA data symbols) and TU externals. */
static GstDebugCategory *live_adder_debug;           /* "liveadder" */
static GType g_define_type_id__volatile_45926;       /* G_DEFINE_TYPE_ONCE */
static gpointer gst_live_adder_parent_class;         /* cached parent class */
/* gst_live_adder_src_template (TwcAudioMixer.c:73, .data 0x48d3c0) */
static GstStaticPadTemplate gst_live_adder_src_template = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("audio/x-raw, format = (string) { S8, U8, S16LE,U16LE,S32LE,U32LE,F32LE,F64LE}, rate = (int) [ 1, max ], channels = (int) [ 1, max ]"));
/* gst_live_adder_sink_template (TwcAudioMixer.c:63, .data 0x48d400) */
static GstStaticPadTemplate gst_live_adder_sink_template = GST_STATIC_PAD_TEMPLATE("sink_%u", GST_PAD_SINK, GST_PAD_REQUEST,
    GST_STATIC_CAPS("audio/x-raw, format = (string) { S8, U8, S16LE,U16LE,S32LE,U32LE,F32LE,F64LE}, rate = (int) [ 1, max ], channels = (int) [ 1, max ]"));

/* add_int32 @ 0x4189a8   [0x004189a8 .. 0x00418a71]
 *   orig ../I2jGstLib/TwcAudioMixer.c:174   DWARF .debug_info+0x70d82
 *   Mix kernel for 32-bit signed samples: add one input's samples into the
 *     output with saturation (one of the eight GstLiveAdderFunction kernels,
 *     c:174-181).
 */
void __cdecl add_int32(gint32 *out, gint32 *in, gint ns, gint nc, guint8 *a, guint8 *ao)
{
  int v8;
  int v9;
  int v10;
  int v11;
  gint c;

  if ( nc > 0 )
  {
    for ( c = 0; c != nc; ++c )
    {
      v8 = a[c];
      if ( ns > 0 )
      {
        v9 = 0;
        v10 = 0;
        v11 = ao[c];
        do
        {
          out[v9] = (v8 * (gint64)in[v9] + out[v9] * (gint64)v11) / 255;
          ++v10;
          v9 += nc;
        }
        while ( v10 != ns );
      }
      ++out;
      ++in;
    }
  }
}

/* add_int16 @ 0x418a74   [0x00418a74 .. 0x00418b2c]
 *   orig ../I2jGstLib/TwcAudioMixer.c:175   DWARF .debug_info+0x70e2f
 *   Mix kernel for 16-bit signed samples (clamped add).
 */
void __cdecl add_int16(gint16 *out, gint16 *in, gint ns, gint nc, guint8 *a, guint8 *ao)
{
  int v8;
  int i;
  gint32 ca;
  gint32 cao;
  gint c;

  if ( nc > 0 )
  {
    for ( c = 0; c != nc; ++c )
    {
      ca = a[c];
      cao = ao[c];
      if ( ns > 0 )
      {
        v8 = 0;
        for ( i = 0; i != ns; ++i )
        {
          out[v8] = (ca * in[v8] + cao * out[v8]) / 255;
          v8 += nc;
        }
      }
      ++out;
      ++in;
    }
  }
}

/* add_int8 @ 0x418b2c   [0x00418b2c .. 0x00418bdb]
 *   orig ../I2jGstLib/TwcAudioMixer.c:176   DWARF .debug_info+0x70ee4
 *   Mix kernel for 8-bit signed samples (clamped add).
 */
void __cdecl add_int8(gint8 *out, gint8 *in, gint ns, gint nc, guint8 *a, guint8 *ao)
{
  int v7;
  int i;
  int v9;
  int v10;
  gint c;

  if ( nc > 0 )
  {
    for ( c = 0; c != nc; ++c )
    {
      if ( ns > 0 )
      {
        v9 = ao[c];
        v10 = a[c];
        v7 = 0;
        for ( i = 0; i != ns; ++i )
        {
          out[v7] = (v10 * in[c + v7] + v9 * out[v7]) / 255;
          v7 += nc;
        }
      }
      ++out;
    }
  }
}

/* add_uint32 @ 0x418bdc   [0x00418bdc .. 0x00418ca4]
 *   orig ../I2jGstLib/TwcAudioMixer.c:177   DWARF .debug_info+0x70f94
 *   Mix kernel for 32-bit unsigned samples (clamped add around the unsigned
 *     midpoint).
 */
void __cdecl add_uint32(guint32 *out, guint32 *in, gint ns, gint nc, guint8 *a, guint8 *ao)
{
  unsigned int v8;
  int v9;
  int v10;
  unsigned int v11;
  gint c;

  if ( nc > 0 )
  {
    for ( c = 0; c != nc; ++c )
    {
      v8 = ao[c];
      if ( ns > 0 )
      {
        v9 = 0;
        v10 = 0;
        v11 = a[c];
        do
        {
          out[v9] = (out[v9] * (guint64)v8 + in[v9] * (guint64)v11) / 0xFF;
          ++v10;
          v9 += nc;
        }
        while ( v10 != ns );
      }
      ++out;
      ++in;
    }
  }
}

/* add_uint16 @ 0x418ca4   [0x00418ca4 .. 0x00418d42]
 *   orig ../I2jGstLib/TwcAudioMixer.c:178   DWARF .debug_info+0x7103c
 *   Mix kernel for 16-bit unsigned samples (clamped add).
 */
void __cdecl add_uint16(guint16 *out, guint16 *in, gint ns, gint nc, guint8 *a, guint8 *ao)
{
  int v8;
  int v9;
  int i;
  int v11;
  gint c;

  if ( nc > 0 )
  {
    for ( c = 0; c != nc; ++c )
    {
      v11 = a[c];
      v8 = ao[c];
      if ( ns > 0 )
      {
        v9 = 0;
        for ( i = 0; i != ns; ++i )
        {
          out[v9] = (v8 * out[v9] + v11 * (unsigned int)in[v9]) / 0xFF;
          v9 += nc;
        }
      }
      ++out;
      ++in;
    }
  }
}

/* add_uint8 @ 0x418d44   [0x00418d44 .. 0x00418dea]
 *   orig ../I2jGstLib/TwcAudioMixer.c:179   DWARF .debug_info+0x710f2
 *   Mix kernel for 8-bit unsigned samples (clamped add).
 */
void __cdecl add_uint8(guint8 *out, guint8 *in, gint ns, gint nc, guint8 *a, guint8 *ao)
{
  int v7;
  int i;
  int v9;
  int v10;
  gint c;

  if ( nc > 0 )
  {
    for ( c = 0; c != nc; ++c )
    {
      if ( ns > 0 )
      {
        v9 = ao[c];
        v10 = a[c];
        v7 = 0;
        for ( i = 0; i != ns; ++i )
        {
          out[v7] = (int)((guint64)(2155905153LL * (v10 * in[c + v7] + v9 * out[v7])) >> 32) >> 7;
          v7 += nc;
        }
      }
      ++out;
    }
  }
}

/* add_float64 @ 0x418dec   [0x00418dec .. 0x00418e7f]
 *   orig ../I2jGstLib/TwcAudioMixer.c:180   DWARF .debug_info+0x7119d
 *   Mix kernel for 64-bit float samples (plain add).
 */
void __cdecl add_float64(gdouble *out, gdouble *in, gint ns, gint nc, guint8 *a, guint8 *ao)
{
  int i;
  double v9;
  double v10;
  int v11;
  int j;

  if ( nc > 0 )
  {
    for ( i = 0; i != nc; ++i )
    {
      v9 = (double)a[i];
      v10 = (double)ao[i];
      if ( ns > 0 )
      {
        v11 = 0;
        for ( j = 0; j != ns; ++j )
        {
          out[v11] = (out[v11] * v10 + in[v11] * v9) / 255.0;
          v11 += nc;
        }
      }
      ++out;
      ++in;
    }
  }
}

/* add_float32 @ 0x418e80   [0x00418e80 .. 0x00418f0d]
 *   orig ../I2jGstLib/TwcAudioMixer.c:181   DWARF .debug_info+0x7124e
 *   Mix kernel for 32-bit float samples (plain add).
 */
void __cdecl add_float32(gfloat *out, gfloat *in, gint ns, gint nc, guint8 *a, guint8 *ao)
{
  int i;
  double v9;
  int v10;
  int j;
  gint16 v12;

  if ( nc > 0 )
  {
    for ( i = 0; i != nc; ++i )
    {
      v9 = (double)a[i];
      v12 = ao[i];
      if ( ns > 0 )
      {
        v10 = 0;
        for ( j = 0; j != ns; ++j )
        {
          out[v10] = (out[v10] * (double)v12 + in[v10] * v9) / 255.0;
          v10 += nc;
        }
      }
      ++out;
      ++in;
    }
  }
}

/* gst_live_adder_init @ 0x418f10   [0x00418f10 .. 0x0041905c]
 *   orig ../I2jGstLib/TwcAudioMixer.c:256   DWARF .debug_info+0x71305
 *   Instance init: create the 'src' pad (query/event/activate-mode vfuncs),
 *     reset padcount/func, create not_empty_cond and the buffers GQueue,
 *     next_timestamp = NONE, latency_ms = 60.
 */
void __cdecl gst_live_adder_init(TwcAudioMixer *adder)
{
  GstPad *srcpad;
  int type;
  int v3;

  adder->srcpad = (GstPad *)gst_pad_new_from_static_template(&gst_live_adder_src_template, "src")   /* .rdata 0x494280 */;
  GST_DEBUG_REGISTER_FUNCPTR(gst_live_adder_src_query);
  gst_pad_set_query_function_full(adder->srcpad, gst_live_adder_src_query, 0, 0);
  GST_DEBUG_REGISTER_FUNCPTR(gst_live_adder_src_event);
  gst_pad_set_event_function_full(adder->srcpad, gst_live_adder_src_event, 0, 0);
  GST_DEBUG_REGISTER_FUNCPTR(gst_live_adder_src_activate_mode);
  gst_pad_set_activatemode_function_full(adder->srcpad, gst_live_adder_src_activate_mode, 0, 0);
  srcpad = adder->srcpad;
  type = gst_element_get_type();
  v3 = g_type_check_instance_cast(adder, type);
  gst_element_add_pad(v3, srcpad);
  adder->padcount = 0;
  adder->func = NULL;
  adder->not_empty_cond = (GCond *)g_cond_new();
  adder->next_timestamp = -1;
  adder->latency_ms = 60;
  adder->buffers = (GQueue *)g_queue_new();
}

/* forward_event_func @ 0x41905c   [0x0041905c .. 0x004191c4]
 *   orig ../I2jGstLib/TwcAudioMixer.c:956   DWARF .debug_info+0x714a1
 *   GFunc over the sink pads: ref and push one event to each pad's peer,
 *     AND-ing the outcomes into the returned GValue.
 */
static gboolean forward_event_func(const GValue *item, GValue *ret, gpointer user_data)
{
  int type;
  int object;
  int v5;
  const char *name;
  const char *v7;
  const char *v9;

  type = gst_pad_get_type();
  object = g_value_get_object(item);
  v5 = g_type_check_instance_cast(object, type);
  gst_mini_object_ref(user_data);
  if ( GST_LEVEL_LOG <= _gst_debug_min )
  {
    name = (const char *)gst_event_type_get_name(*((guint32 *)user_data + 9));
    gst_debug_log(
      live_adder_debug,
      6,
      "../I2jGstLib/TwcAudioMixer.c",
      "forward_event_func",
      962,
      v5,
      "About to send event %s",
      name);
  }
  if ( gst_pad_push_event(v5, user_data) != 0 )
  {
    if ( GST_LEVEL_LOG <= _gst_debug_min )
    {
      v7 = (const char *)gst_event_type_get_name(*((guint32 *)user_data + 9));
      gst_debug_log(
        live_adder_debug,
        6,
        "../I2jGstLib/TwcAudioMixer.c",
        "forward_event_func",
        969,
        v5,
        "Sent event  %p (%s).",
        user_data,
        v7);
    }
    return 1;
  }
  g_value_set_boolean(ret, 0);
  if ( _gst_debug_min < GST_LEVEL_WARNING )
    return 1;
  v9 = (const char *)gst_event_type_get_name(*((guint32 *)user_data + 9));
  gst_debug_log(
    live_adder_debug,
    2,
    "../I2jGstLib/TwcAudioMixer.c",
    "forward_event_func",
    966,
    v5,
    "Sending event  %p (%s) failed.",
    user_data,
    v9);
  return 1;
}

/* gst_live_adder_query_pos_dur @ 0x4191c4   [0x004191c4 .. 0x004193b1]
 *   orig ../I2jGstLib/TwcAudioMixer.c:719   DWARF .debug_info+0x7171b
 *   Aggregate POSITION/DURATION over the sink pads' peers (maximum position
 *     / minimum duration; a GST_CLOCK_TIME_NONE answer wins).
 *   ABI (asm): register args gst_live_adder_query_pos_dur in %eax, adder in %eax, format in %edx, position in %ecx
 */
gboolean gst_live_adder_query_pos_dur(
        TwcAudioMixer *adder,
        GstFormat format,
        gboolean position,
        gint64 *outvalue)
{
  int v5;
  int v6;
  int object;
  int v9;
  gint64 v10;
  int v11;
  int v12;
  int v13;
  gint64 v14;
  gboolean res;
  gint64 value;
  GValue item;

  v5 = gst_element_iterate_sink_pads(adder);
  res = 1;
  v14 = 0x8000000000000000uLL;
  if ( position != 0 )
  {
    while ( 1 )
    {
      do
      {
        while ( 1 )
        {
          memset(&item, 0, sizeof(item));
          v11 = gst_iterator_next(v5, &item);
          if ( v11 == 1 )
            break;
          if ( v11 == 0 )
            goto LABEL_4;
          if ( v11 != 2 )
            goto LABEL_13;
          res = 1;
          v14 = -1;
        }
        object = g_value_get_object(&item);
        v9 = gst_pad_peer_query_position(object, format, &value);
      }
      while ( v9 == 0 );
      res &= v9;
      v10 = value;
      if ( (((guint32)(((guint64)(value)) >> 32)) & (unsigned int)value) == 0xFFFFFFFF )
        break;
      if ( value > v14 )
        v14 = value;
    }
LABEL_22:
    v14 = v10;
LABEL_4:
    gst_iterator_free(v5);
    if ( res != 0 )
    {
      *outvalue = v14;
      return res;
    }
  }
  else
  {
    while ( 1 )
    {
      while ( 1 )
      {
        memset(&item, 0, sizeof(item));
        v6 = gst_iterator_next(v5, &item);
        if ( v6 != 1 )
          break;
        v12 = g_value_get_object(&item);
        v13 = gst_pad_peer_query_duration(v12, format, &value);
        if ( v13 != 0 )
        {
          res &= v13;
          v10 = value;
          if ( (((guint32)(((guint64)(value)) >> 32)) & (unsigned int)value) == 0xFFFFFFFF )
            goto LABEL_22;
          if ( v14 < value )
            v14 = value;
        }
      }
      if ( v6 == 0 )
        goto LABEL_4;
      if ( v6 != 2 )
        break;
      res = 1;
      v14 = -1;
    }
LABEL_13:
    gst_iterator_free(v5);
    return 0;
  }
  return res;
}

/* gst_live_adder_class_intern_init @ 0x4193b4   [0x004193b4 .. 0x00419582]
 *   orig ../I2jGstLib/TwcAudioMixer.c:107   DWARF .debug_info+0x71985
 *   G_DEFINE_TYPE intern-init with class_init inlined: parent class +
 *     'liveadder' debug category, src/sink pad templates, metadata, GObject
 *     set/get_property + finalize, GstElement request/release/change_state
 *     vfuncs and the three properties (inventory above).
 */
void __cdecl gst_live_adder_class_intern_init(gpointer klass)
{
  int v1;
  int v2;
  int v3;
  int v4;
  int v5;

  /* twc_audio_mixer class_init work, inlined here (cf. twc_frame_mux):
   * metadata below is the upstream GstLiveAdder credit -- this element is
   * TWC's fork of Olivier Crete's liveadder. */
  gst_live_adder_parent_class = (gpointer)g_type_class_peek_parent(klass);
  if ( live_adder_debug == NULL )
    live_adder_debug = (GstDebugCategory *)_gst_debug_category_new("liveadder", 0, "Live Adder");
  v1 = gst_static_pad_template_get(&gst_live_adder_src_template);
  gst_element_class_add_pad_template(klass, v1);
  v2 = gst_static_pad_template_get(&gst_live_adder_sink_template);
  gst_element_class_add_pad_template(klass, v2);
  gst_element_class_set_static_metadata(
    klass,
    "Live Adder element",
    "Generic/Audio",
    "Mixes live/discontinuous audio streams",
    "Olivier Crete <olivier.crete@collabora.co.uk>");
  *((guint32 *)klass + 6) = gst_live_adder_finalize;
  *((guint32 *)klass + 3) = gst_live_adder_set_property;
  *((guint32 *)klass + 4) = gst_live_adder_get_property;
  *((guint32 *)klass + 31) = gst_live_adder_request_new_pad;
  *((guint32 *)klass + 32) = gst_live_adder_release_pad;
  *((guint32 *)klass + 35) = gst_live_adder_change_state;
  v3 = g_param_spec_uint("latency", "Buffer latency in ms", "Amount of data to buffer", 0, -1, 60, 227);
  g_object_class_install_property(klass, 1, v3);   /* PROP_LATENCY */
  v4 = g_param_spec_uint64(
         "current-level-time",
         "Length of queue in ticks",
         "Amount of data buffered",
         0,
         G_MAXUINT64,
         0,
         225);
  g_object_class_install_property(klass, 2, v4);
  v5 = g_param_spec_string("debug-str", "debug-str", "debug command", "", 2)   /* default "": .rdata 0x49444E */;
  g_object_class_install_property(klass, 3, v5);
}

/* reset_pad_private @ 0x419584   [0x00419584 .. 0x004195c4]
 *   orig ../I2jGstLib/TwcAudioMixer.c:1836   DWARF .debug_info+0x71c0f
 *   Reset one sink pad's GstLiveAdderPadPrivate: gst_segment_init and clear
 *     eos (+104) / expected_timestamp (+112).
 */
void __cdecl reset_pad_private(GstPad *pad)
{
  int element_private;
  guint32 *v2;

  element_private = gst_pad_get_element_private(pad);
  v2 = (guint32 *)element_private;
  if ( element_private != 0 )
  {
    gst_segment_init(element_private, 0);   /* GstLiveAdderPadPrivate.segment */
    v2[28] = -1;   /* expected_timestamp = GST_CLOCK_TIME_NONE (+112, lo) */
    v2[29] = -1;
    v2[26] = 0;    /* eos = FALSE (+104) */
  }
}

/* check_other_caps @ 0x4195c4   [0x004195c4 .. 0x00419610]
 *   orig ../I2jGstLib/TwcAudioMixer.c:443   DWARF .debug_info+0x71c64
 *   Iterator foreach: clear the acceptable flag when any *other* pad's peer
 *     rejects the candidate caps.
 */
void __cdecl check_other_caps(const GValue *item, gpointer user_data)
{
  int type;
  int object;
  int v4;

  type = gst_pad_get_type();
  object = g_value_get_object(item);
  v4 = g_type_check_instance_cast(object, type);
  if ( *(guint32 *)user_data != v4 && gst_pad_peer_query_accept_caps(v4, *((guint32 *)user_data + 1)) == 0 )
    *((guint32 *)user_data + 2) = 0;
}

/* plugin_init @ 0x419610   [0x00419610 .. 0x004196c4]
 *   orig ../I2jGstLib/TwcAudioMixer.c:1894   DWARF .debug_info+0x71d77
 *   Register the TwcAudioMixer element as 'twcaudiomixer'.
 */
static gboolean plugin_init(GstPlugin *plugin)
{
  int v2;
  int type;
  int v4;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v2 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v4 = g_type_register_static_simple(type, v2, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v4);
  }
  return gst_element_register(plugin, "twcaudiomixer", 0, g_define_type_id__volatile_45926) != 0;
}

/* gst_live_adder_loop @ 0x4196c4   [0x004196c4 .. 0x0041a699]
 *   orig ../I2jGstLib/TwcAudioMixer.c:1533   DWARF .debug_info+0x71f10
 *   The src pad work loop (~470 lines): wait on not_empty_cond for queued
 *     input, pop and mix buffers with the selected add_* kernel into one
 *     output buffer on the shared timeline (next_timestamp, paced by the
 *     pipeline clock and the buffer latency), manage segment forwarding and
 *     push downstream.
 */
void __cdecl gst_live_adder_loop(gpointer data)
{
  int v1;
  TwcA52MetaQueueSrc *v2;
  int v3;
  guint32 *v4;
  int element_private;
  int v6;
  int v7;
  guint64 v8;
  guint64 v9;
  int v10;
  unsigned int v11;
  int v12;
  int v13;
  gint64 v14;
  gint64 v15;
  gint64 v16;
  unsigned int v17;
  unsigned int v18;
  const char *v19;
  const char *v20;
  int v21;
  int v22;
  int v23;
  unsigned int v24;
  unsigned int v25;
  int v26;
  int v27;
  const char *name;
  const char *v29;
  const char *v30;
  int v31;
  int v32;
  int v33;
  int type;
  int v35;
  int v36;
  guint64 v37;
  int v38;
  int v39;
  int v40;
  guint64 buffer_timestamp;
  guint64 buffer_timestampa;
  int v43;
  guint64 v44;
  int v45;
  int v46;
  int v47;
  int v48;
  int v49;
  int v50;
  int v51;
  int v52;
  int v53;
  int v54;
  int v55;
  GstMapInfo map;   /* esp+0x8c; Hex-Rays split map.data/map.size (+8/+0xc) into Buffer/ElementCount */

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v33 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v35 = g_type_register_static_simple(type, v33, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v35);
  }
  v1 = g_type_check_instance_cast(data, g_define_type_id__volatile_45926);
  v2 = (TwcA52MetaQueueSrc *)(v1 + 12);
  g_mutex_lock(v1 + 12);
  while ( 2 )
  {
    v3 = *(guint32 *)(v1 + 196);
LABEL_4:
    if ( v3 == 0 )
    {
      while ( 1 )
      {
        while ( g_queue_is_empty(*(guint32 *)(v1 + 204)) != 0 )
        {
          v4 = *(guint32 **)(v1 + 192);
          if ( v4 != NULL )
          {
            while ( 1 )
            {
              element_private = gst_pad_get_element_private(*v4);
              if ( element_private != 0 && *(guint32 *)(element_private + 104) != 1 )
                break;
              v4 = (guint32 *)v4[1];
              if ( v4 == NULL )
              {
                if ( GST_LEVEL_DEBUG <= _gst_debug_min )
                  gst_debug_log(
                    live_adder_debug,
                    5,
                    "../I2jGstLib/TwcAudioMixer.c",
                    "gst_live_adder_loop",
                    1727,
                    v1,
                    "We are EOS, pushing EOS downstream");
                *(guint32 *)(v1 + 196) = -3;
                gst_pad_pause_task(*(guint32 *)(v1 + 184));
                g_mutex_unlock(v2);
                v6 = gst_event_new_eos();
                gst_pad_push_event(*(guint32 *)(v1 + 184), v6);
                return;
              }
            }
          }
          g_cond_wait(*(guint32 *)(v1 + 208), v2);
          if ( *(guint32 *)(v1 + 196) != 0 )
            goto flushing;
        }
        buffer_timestamp = *(guint64 *)(g_queue_peek_head(*(guint32 *)(v1 + 204)) + 40);
        v7 = *(guint32 *)(v1 + 116);
        if ( v7 == 0 )
          break;
        v8 = buffer_timestamp + *(guint64 *)(v1 + 120) + 1000000LL * *(guint64 *)(v1 + 528);
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        {
          if ( (((guint32)(((guint64)(v8)) >> 32)) & (unsigned int)v8) == 0xFFFFFFFF )
          {
            v50 = 99;
            v49 = 99;
            v46 = 999999999;
            v43 = 99;
          }
          else
          {
            v46 = v8 % 0x3B9ACA00;
            v49 = v8 / 0x3B9ACA00 % 0x3C;
            v50 = v8 / 0xDF8475800LL % 0x3C;
            v43 = v8 / 0x34630B8A000LL;
          }
          if ( (((guint32)(((guint64)(buffer_timestamp)) >> 32)) & (unsigned int)buffer_timestamp) == 0xFFFFFFFF )
          {
            v54 = 99;
            v52 = 99;
            v55 = 999999999;
            v9 = (v9 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(99) << 0);
          }
          else
          {
            v55 = buffer_timestamp % 0x3B9ACA00;
            v52 = buffer_timestamp / 0x3B9ACA00 % 0x3C;
            v54 = buffer_timestamp / 0xDF8475800LL % 0x3C;
            v9 = buffer_timestamp / 0x34630B8A000LL;
          }
          v39 = *(guint32 *)(v1 + 116);
          gst_debug_log(
            live_adder_debug,
            5,
            "../I2jGstLib/TwcAudioMixer.c",
            "gst_live_adder_loop",
            1577,
            v1,
            "sync to timestamp %u:%02u:%02u.%09u, adj %u:%02u:%02u.%09u",
            (guint32)v9,
            v54,
            v52,
            v55,
            v43,
            v50,
            v49,
            v46);
          v7 = v39;
        }
        v10 = gst_clock_new_single_shot_id(v7, v8);
        *(guint32 *)(v1 + 200) = v10;
        g_mutex_unlock(v2);
        v11 = gst_clock_id_wait(v10, 0);
        g_mutex_lock(v2);
        gst_clock_id_unref(v10);
        *(guint32 *)(v1 + 200) = 0;
        if ( *(guint32 *)(v1 + 196) != 0 )
          goto flushing;
        if ( v11 != 2 )
        {
          if ( v11 > 1 )
          {
            gst_pad_pause_task(*(guint32 *)(v1 + 184));
            g_mutex_unlock(v2);
            v29 = (const char *)_gst_element_error_printf("Error with the clock");
            v30 = (const char *)_gst_element_error_printf("Error with the clock: %d", v11);
            if ( v29 != NULL && GST_LEVEL_WARNING <= _gst_debug_min )
              gst_debug_log(
                live_adder_debug,
                2,
                "../I2jGstLib/TwcAudioMixer.c",
                "gst_live_adder_loop",
                1693,
                v1,
                "error: %s",
                v29);
            if ( v30 != NULL && GST_LEVEL_WARNING <= _gst_debug_min )
              gst_debug_log(
                live_adder_debug,
                2,
                "../I2jGstLib/TwcAudioMixer.c",
                "gst_live_adder_loop",
                1693,
                v1,
                "error: %s",
                v30);
            v40 = gst_stream_error_quark();
            v31 = gst_element_get_type();
            v32 = g_type_check_instance_cast(v1, v31);
            gst_element_message_full(
              v32,
              2,
              v40,
              10,
              v29,
              v30,
              "../I2jGstLib/TwcAudioMixer.c",
              "gst_live_adder_loop",
              1693);
            if ( GST_LEVEL_ERROR <= _gst_debug_min )
              gst_debug_log(
                live_adder_debug,
                1,
                "../I2jGstLib/TwcAudioMixer.c",
                "gst_live_adder_loop",
                1694,
                v1,
                "Error with the clock: %d",
                v11);
            return;
          }
          goto push_buffer;
        }
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        {
          gst_debug_log(
            live_adder_debug,
            5,
            "../I2jGstLib/TwcAudioMixer.c",
            "gst_live_adder_loop",
            1600,
            v1,
            "Wait got unscheduled, will retry to push with new buffer");
          v3 = *(guint32 *)(v1 + 196);
          goto LABEL_4;
        }
      }
      if ( *(guint32 *)(v1 + 548) != 0 )
      {
        gst_pad_pause_task(*(guint32 *)(v1 + 184));
        g_mutex_unlock(v2);
        v19 = (const char *)_gst_element_error_printf("No available clock");
        v20 = (const char *)_gst_element_error_printf("No available clock");
        if ( v19 != NULL && GST_LEVEL_WARNING <= _gst_debug_min )
          gst_debug_log(
            live_adder_debug,
            2,
            "../I2jGstLib/TwcAudioMixer.c",
            "gst_live_adder_loop",
            1703,
            v1,
            "error: %s",
            v19);
        if ( v20 != NULL && GST_LEVEL_WARNING <= _gst_debug_min )
          gst_debug_log(
            live_adder_debug,
            2,
            "../I2jGstLib/TwcAudioMixer.c",
            "gst_live_adder_loop",
            1703,
            v1,
            "error: %s",
            v20);
        v21 = gst_stream_error_quark();
        v22 = gst_element_get_type();
        v23 = g_type_check_instance_cast(v1, v22);
        gst_element_message_full(v23, 2, v21, 10, v19, v20, "../I2jGstLib/TwcAudioMixer.c", "gst_live_adder_loop", 1703);
        if ( GST_LEVEL_ERROR <= _gst_debug_min )
          gst_debug_log(
            live_adder_debug,
            1,
            "../I2jGstLib/TwcAudioMixer.c",
            "gst_live_adder_loop",
            1704,
            v1,
            "No available clock");
        return;
      }
push_buffer:
      v12 = g_queue_pop_head(*(guint32 *)(v1 + 204));
      if ( v12 == 0 )
        continue;
      v13 = v12;
      buffer_timestampa = *(guint64 *)(v1 + 216);
      if ( (((guint32)(((guint64)(buffer_timestampa)) >> 32)) & (unsigned int)buffer_timestampa) != 0xFFFFFFFF )
      {
        v44 = *(guint64 *)(v12 + 40);
        if ( buffer_timestampa != v44 )
        {
          v14 = buffer_timestampa - v44;
          if ( (((buffer_timestampa - v44) >> 32) & 0x80000000) != 0LL )
            v14 = v44 - buffer_timestampa;
          if ( 1000000000LL / *(int *)(v1 + 236) <= v14 )
          {
            *(guint32 *)(v13 + 12) |= 0x40u;
            if ( GST_LEVEL_DEBUG <= _gst_debug_min )
            {
              if ( (((guint32)(((guint64)(v44)) >> 32)) & (unsigned int)v44) == 0xFFFFFFFF )
              {
                v48 = 99;
                v38 = 99;
                v36 = 999999999;
                v37 = (v37 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(99) << 0);
              }
              else
              {
                v36 = v44 % 0x3B9ACA00;
                v48 = v44 / 0xDF8475800LL % 0x3C;
                v37 = v44 / 0x34630B8A000LL;
                v38 = v44 / 0x3B9ACA00 % 0x3C;
              }
              gst_debug_log(
                live_adder_debug,
                5,
                "../I2jGstLib/TwcAudioMixer.c",
                "gst_live_adder_loop",
                1635,
                v1,
                "Expected buffer at %u:%02u:%02u.%09u, but is at %u:%02u:%02u.%09u, setting discont",
                (unsigned int)(buffer_timestampa / 0x34630B8A000LL),
                (unsigned int)(buffer_timestampa / 0xDF8475800LL % 0x3C),
                (unsigned int)(buffer_timestampa / 0x3B9ACA00 % 0x3C),
                (unsigned int)(buffer_timestampa % 0x3B9ACA00),
                (guint32)v37,
                v48,
                v38,
                v36);
            }
LABEL_32:
            *(guint32 *)(v13 + 64) = -1;
            *(guint32 *)(v13 + 68) = -1;
            *(guint32 *)(v13 + 72) = -1;
            *(guint32 *)(v13 + 76) = -1;
            v15 = *(guint64 *)(v13 + 56);
            if ( (((guint32)(((guint64)(v15)) >> 32)) & *(guint32 *)(v13 + 56)) == -1 )
              v16 = -1;
            else
              v16 = *(guint64 *)(v13 + 40) + v15;
            *(guint64 *)(v1 + 216) = v16;
            g_mutex_unlock(v2);
            if ( GST_LEVEL_INFO <= _gst_debug_min )
            {
              v17 = *(guint32 *)(v13 + 56);
              v18 = *(guint32 *)(v13 + 60);
              if ( (v17 & v18) == 0xFFFFFFFF )
              {
                v47 = 99;
                v51 = 99;
                v53 = 999999999;
                v45 = 99;
              }
              else
              {
                v53 = ((guint64)(((guint64)(guint32)(v18) << 32) | (guint32)(v17))) % 0x3B9ACA00;
                v51 = ((guint64)(((guint64)(guint32)(v18) << 32) | (guint32)(v17))) / 0x3B9ACA00 % 0x3C;
                v47 = ((guint64)(((guint64)(guint32)(v18) << 32) | (guint32)(v17))) / 0xDF8475800LL % 0x3C;
                v45 = ((guint64)(((guint64)(guint32)(v18) << 32) | (guint32)(v17))) / 0x34630B8A000LL;
              }
              v24 = *(guint32 *)(v13 + 40);
              v25 = *(guint32 *)(v13 + 44);
              if ( (v24 & v25) == 0xFFFFFFFF )
                gst_debug_log(
                  live_adder_debug,
                  4,
                  "../I2jGstLib/TwcAudioMixer.c",
                  "gst_live_adder_loop",
                  1657,
                  v1,
                  "About to push buffer time:%u:%02u:%02u.%09u duration:%u:%02u:%02u.%09u qd=%d",
                  99,
                  99,
                  99,
                  999999999,
                  v45,
                  v47,
                  v51,
                  v53,
                  *(guint32 *)(*(guint32 *)(v1 + 204) + 8));
              else
                gst_debug_log(
                  live_adder_debug,
                  4,
                  "../I2jGstLib/TwcAudioMixer.c",
                  "gst_live_adder_loop",
                  1657,
                  v1,
                  "About to push buffer time:%u:%02u:%02u.%09u duration:%u:%02u:%02u.%09u qd=%d",
                  (unsigned int)(((guint64)(((guint64)(guint32)(v25) << 32) | (guint32)(v24))) / 0x34630B8A000LL),
                  (unsigned int)(((guint64)(((guint64)(guint32)(v25) << 32) | (guint32)(v24))) / 0xDF8475800LL % 0x3C),
                  (unsigned int)(((guint64)(((guint64)(guint32)(v25) << 32) | (guint32)(v24))) / 0x3B9ACA00 % 0x3C),
                  (unsigned int)(((guint64)(((guint64)(guint32)(v25) << 32) | (guint32)(v24))) % 0x3B9ACA00),
                  v45,
                  v47,
                  v51,
                  v53,
                  *(guint32 *)(*(guint32 *)(v1 + 204) + 8));
            }
            *(guint64 *)(v1 + 560) = *(guint64 *)(v13 + 40) + *(guint64 *)(v13 + 56);
            /* 41a0eb..41a147 */
            if ( *(guint32 *)(v1 + 568) != 0 && gst_buffer_map(v13, &map, GST_MAP_READ) != 0 )
            {
              fwrite(map.data, 1u, map.size, *(FILE **)(v1 + 568));
              gst_buffer_unmap(v13, &map);
            }
            v26 = gst_pad_push(*(guint32 *)(v1 + 184), v13);
            v27 = v26;
            if ( v26 != 0 )
            {
              if ( GST_LEVEL_DEBUG <= _gst_debug_min )
              {
                name = (const char *)gst_flow_get_name(v26);
                gst_debug_log(
                  live_adder_debug,
                  5,
                  "../I2jGstLib/TwcAudioMixer.c",
                  "gst_live_adder_loop",
                  1711,
                  v1,
                  "pausing task, reason %s",
                  name);
              }
              g_mutex_lock(v2);
              *(guint32 *)(v1 + 196) = v27;
              goto LABEL_40;
            }
            return;
          }
          *(guint64 *)(v13 + 40) = buffer_timestampa;
          if ( GST_LEVEL_DEBUG <= _gst_debug_min )
            gst_debug_log(
              live_adder_debug,
              5,
              "../I2jGstLib/TwcAudioMixer.c",
              "gst_live_adder_loop",
              1628,
              v1,
              "Correcting slight skew");
        }
      }
      *(guint32 *)(v13 + 12) &= ~0x40u;
      goto LABEL_32;
    }
    break;
  }
flushing:
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      live_adder_debug,
      5,
      "../I2jGstLib/TwcAudioMixer.c",
      "gst_live_adder_loop",
      1682,
      v1,
      "we are flushing");
LABEL_40:
  gst_pad_pause_task(*(guint32 *)(v1 + 184));
  g_mutex_unlock(v2);
}

/* gst_live_adder_src_event @ 0x41a69c   [0x0041a69c .. 0x0041a834]
 *   orig ../I2jGstLib/TwcAudioMixer.c:1005   DWARF .debug_info+0x72bd8
 *   Src pad event handler (upstream/downstream event plumbing on the shared
 *     timeline).
 */
gboolean __cdecl gst_live_adder_src_event(GstPad *pad, GstObject *parent, GstEvent *event)
{
  int v3;
  GstEventType v4;
  const char *name;
  int v6;
  int boolean;
  int v9;
  int type;
  int v11;
  gboolean v12;
  guint8 v13[52];

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v9 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v11 = g_type_register_static_simple(type, v9, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v11);
  }
  v3 = g_type_check_instance_cast(parent, g_define_type_id__volatile_45926);
  v4 = event->type;
  if ( v4 == GST_EVENT_QOS || v4 == GST_EVENT_NAVIGATION )
  {
    boolean = 0;
  }
  else
  {
    memset(v13, 0, 0x18u);
    if ( GST_LEVEL_LOG <= _gst_debug_min )
    {
      name = (const char *)gst_event_type_get_name(v4);
      gst_debug_log(
        live_adder_debug,
        6,
        "../I2jGstLib/TwcAudioMixer.c",
        "forward_event",
        988,
        v3,
        "Forwarding event %p (%s)",
        event,
        name);
    }
    g_value_init(v13, 20);
    g_value_set_boolean(v13, 1);
    v6 = gst_element_iterate_sink_pads(v3);
    gst_iterator_fold(v6, forward_event_func, v13, event);
    gst_iterator_free(v6);
    boolean = g_value_get_boolean(v13);
  }
  v12 = boolean;
  gst_mini_object_unref(event);
  return v12;
}

/* gst_live_adder_src_query @ 0x41a834   [0x0041a834 .. 0x0041b19b]
 *   orig ../I2jGstLib/TwcAudioMixer.c:836   DWARF .debug_info+0x72fb4
 *   Src pad query handler: POSITION/DURATION via
 *     gst_live_adder_query_pos_dur, LATENCY folded from peer_latency + buffer
 *     latency, everything else defaults.
 */
  /* NOTE: Hex-Rays reports 'local variable allocation has failed': the register/stack locals in this function may be misattributed. */
gboolean __cdecl gst_live_adder_src_query(GstPad *pad, GstObject *parent, GstQuery *query)
{
  GstQueryType v3;
  gboolean pos_dur;
  int v6;
  int v7;
  int v8;
  int v9;
  int v10;
  int v11;
  int v12;
  guint64 v13;
  int v14;
  int object;
  int v16;
  int v17;
  int v18;
  int type;
  int v20;
  int outvalue_4;
  int v22;
  GstClockTime min_latency;
  guint64 max_latency;
  int max_latencya;
  TwcAudioMixer *adder;
  int v27;
  int v28;
  int v29;
  int v30;
  gboolean pad_us_live[4];
  GstFormat format[4];
  GstClockTime pad_min_latency;
  guint64 pad_max_latency;
  GValue item;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v18 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v20 = g_type_register_static_simple(type, v18, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v20);
  }
  adder = (TwcAudioMixer *)g_type_check_instance_cast(parent, g_define_type_id__volatile_45926);
  v3 = query->type;
  switch ( v3 )
  {
    case GST_QUERY_DURATION:
      gst_query_parse_duration(query, format, 0);
      pos_dur = gst_live_adder_query_pos_dur(adder, format[0], 0, (gint64 *)&pad_max_latency);
      if ( pos_dur != 0 )
        gst_query_set_duration(query, format[0], pad_max_latency);
      break;
    case GST_QUERY_LATENCY:
      memset(&item, 0, sizeof(item));
      outvalue_4 = gst_element_get_type();
      v6 = g_type_check_instance_cast(adder, outvalue_4);
      v7 = gst_element_iterate_sink_pads(v6);
      max_latency = -1;
      min_latency = 0;
      pos_dur = 0;
      while ( 1 )
      {
        while ( 1 )
        {
          v8 = gst_iterator_next(v7, &item);
          if ( v8 != 1 )
            break;
          v14 = gst_pad_get_type();
          object = g_value_get_object(&item);
          v16 = g_type_check_instance_cast(object, v14);
          if ( gst_pad_peer_query(v16, query) != 0 )
          {
            gst_query_parse_latency(query, pad_us_live, &pad_min_latency, &pad_max_latency);
            if ( GST_LEVEL_DEBUG <= _gst_debug_min )
            {
              if ( (((guint32)(((guint64)(pad_max_latency)) >> 32)) & (unsigned int)pad_max_latency) == 0xFFFFFFFF )
              {
                v30 = 99;
                v29 = 99;
                v28 = 999999999;
                v17 = 99;
              }
              else
              {
                v28 = pad_max_latency % 0x3B9ACA00;
                v29 = pad_max_latency / 0x3B9ACA00 % 0x3C;
                v30 = pad_max_latency / 0xDF8475800LL % 0x3C;
                v17 = pad_max_latency / 0x34630B8A000LL;
              }
              if ( pad_min_latency == -1 )
                gst_debug_log(
                  live_adder_debug,
                  5,
                  "../I2jGstLib/TwcAudioMixer.c",
                  "gst_live_adder_src_query",
                  871,
                  adder,
                  "Peer latency for pad %s: min %u:%02u:%02u.%09u max %u:%02u:%02u.%09u",
                  *(const char **)(v16 + 20),
                  99,
                  99,
                  99,
                  999999999,
                  v17,
                  v30,
                  v29,
                  v28);
              else
                gst_debug_log(
                  live_adder_debug,
                  5,
                  "../I2jGstLib/TwcAudioMixer.c",
                  "gst_live_adder_src_query",
                  871,
                  adder,
                  "Peer latency for pad %s: min %u:%02u:%02u.%09u max %u:%02u:%02u.%09u",
                  *(const char **)(v16 + 20),
                  (unsigned int)(pad_min_latency / 0x34630B8A000LL),
                  (unsigned int)(pad_min_latency / 0xDF8475800LL % 0x3C),
                  (unsigned int)(pad_min_latency / 0x3B9ACA00 % 0x3C),
                  (unsigned int)(pad_min_latency % 0x3B9ACA00),
                  v17,
                  v30,
                  v29,
                  v28);
            }
            if ( min_latency < pad_min_latency )
              min_latency = pad_min_latency;
            if ( max_latency > pad_max_latency )
              max_latency = pad_max_latency;
            pos_dur = 1;
          }
        }
        if ( v8 == 0 )
          break;
        if ( v8 == 2 )
        {
          gst_iterator_resync(v7);
          max_latency = -1;
          min_latency = 0;
        }
        else if ( v8 == 3 )
        {
          if ( GST_LEVEL_ERROR <= _gst_debug_min )
            gst_debug_log(
              live_adder_debug,
              1,
              "../I2jGstLib/TwcAudioMixer.c",
              "gst_live_adder_src_query",
              885,
              adder,
              "Error looping sink pads");
          break;
        }
      }
      gst_iterator_free(v7);
      if ( pos_dur != 0 )
      {
        g_mutex_lock(&adder->element.object.lock);
        adder->peer_latency = min_latency;
        g_mutex_unlock((TwcA52MetaQueueSrc *)&adder->element.object.lock);
        gst_query_set_latency(query, 1, min_latency, max_latency);
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        {
          if ( (((guint32)(((guint64)(max_latency)) >> 32)) & (unsigned int)max_latency) == 0xFFFFFFFF )
          {
            v11 = 99;
            v10 = 99;
            v9 = 999999999;
            v12 = 99;
          }
          else
          {
            v9 = max_latency % 0x3B9ACA00;
            v10 = max_latency / 0x3B9ACA00 % 0x3C;
            v11 = max_latency / 0xDF8475800LL % 0x3C;
            v12 = max_latency / 0x34630B8A000LL;
          }
          if ( min_latency == -1 )
          {
            v27 = 99;
            max_latencya = 99;
            v22 = 999999999;
            v13 = (v13 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(99) << 0);
          }
          else
          {
            v22 = min_latency % 0x3B9ACA00;
            max_latencya = min_latency / 0x3B9ACA00 % 0x3C;
            v27 = min_latency / 0xDF8475800LL % 0x3C;
            v13 = min_latency / 0x34630B8A000LL;
          }
          gst_debug_log(
            live_adder_debug,
            5,
            "../I2jGstLib/TwcAudioMixer.c",
            "gst_live_adder_src_query",
            911,
            adder,
            "Calculated total latency : min %u:%02u:%02u.%09u max %u:%02u:%02u.%09u",
            (guint32)v13,
            v27,
            max_latencya,
            v22,
            v12,
            v11,
            v10,
            v9);
        }
      }
      break;
    case GST_QUERY_POSITION:
      gst_query_parse_position(query, format, 0);
      pos_dur = gst_live_adder_query_pos_dur(adder, format[0], 1, (gint64 *)&pad_max_latency);
      if ( pos_dur != 0 )
        gst_query_set_position(query, format[0], pad_max_latency);
      break;
    default:
      return gst_pad_query_default(pad, parent, query);
  }
  return pos_dur;
}

/* gst_live_adder_change_state @ 0x41b19c   [0x0041b19c .. 0x0041b364]
 *   orig ../I2jGstLib/TwcAudioMixer.c:1852   DWARF .debug_info+0x7366b
 *   State-change vfunc: start/stop the mixing loop, reset the per-pad state
 *     (reset_pad_private) and chain up to the parent.
 */
GstStateChangeReturn __cdecl gst_live_adder_change_state(GstElement *element, GstStateChange transition)
{
  int v2;
  int v3;
  int v4;
  int v5;
  GstStateChangeReturn result;
  TwcA52MetaQueueSrc *v7;
  int v8;
  int v9;
  TwcA52MetaQueueSrc *v10;
  int v11;
  int type;
  int v13;
  GstStateChangeReturn v14;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v11 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v13 = g_type_register_static_simple(type, v11, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v13);
  }
  v2 = g_type_check_instance_cast(element, g_define_type_id__volatile_45926);
  v3 = v2;
  if ( transition == GST_STATE_CHANGE_READY_TO_PAUSED )
  {
    v10 = (TwcA52MetaQueueSrc *)(v2 + 12);
    g_mutex_lock(v2 + 12);
    *(guint32 *)(v3 + 544) = 1;
    *(guint32 *)(v3 + 536) = 0;
    *(guint32 *)(v3 + 540) = 0;
    *(guint32 *)(v3 + 216) = -1;
    *(guint32 *)(v3 + 220) = -1;
    g_list_foreach(*(guint32 *)(v3 + 192), reset_pad_private, 0);
    g_mutex_unlock(v10);
    goto LABEL_7;
  }
  if ( transition == GST_STATE_CHANGE_PLAYING_TO_PAUSED )
  {
    v7 = (TwcA52MetaQueueSrc *)(v2 + 12);
    g_mutex_lock(v2 + 12);
    *(guint32 *)(v3 + 548) = 0;
    g_mutex_unlock(v7);
LABEL_7:
    v8 = gst_element_get_type();
    v9 = g_type_check_class_cast(gst_live_adder_parent_class, v8);
    return (*(GstStateChangeReturn (__cdecl **)(GstElement *, GstStateChange))(v9 + 140))(element, transition);
  }
  v4 = gst_element_get_type();
  v5 = g_type_check_class_cast(gst_live_adder_parent_class, v4);
  result = (*(int (__cdecl **)(GstElement *, GstStateChange))(v5 + 140))(element, transition);
  if ( transition == GST_STATE_CHANGE_PAUSED_TO_PLAYING )
  {
    v14 = result;
    g_mutex_lock(v3 + 12);
    *(guint32 *)(v3 + 548) = 1;
    g_mutex_unlock((TwcA52MetaQueueSrc *)(v3 + 12));
    return v14;
  }
  return result;
}

/* gst_live_adder_release_pad @ 0x41b364   [0x0041b364 .. 0x0041b4f6]
 *   orig ../I2jGstLib/TwcAudioMixer.c:1815   DWARF .debug_info+0x738bb
 *   Release a sink request pad: unlink it from sinkpads and free its pad
 *     private.
 */
void __cdecl gst_live_adder_release_pad(GstElement *element, GstPad *pad)
{
  int v2;
  gchar *name;
  GstObject *parent;
  const char *v5;
  int v6;
  int type;
  int v8;
  int element_private;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v6 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v8 = g_type_register_static_simple(type, v6, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v8);
  }
  v2 = g_type_check_instance_cast(element, g_define_type_id__volatile_45926);
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
  {
    if ( pad != NULL )
    {
      name = pad->object.name;
      if ( name == NULL )
        name = "(NULL)";
      parent = pad->object.parent;
      if ( parent != NULL )
      {
        v5 = parent->name;
        if ( v5 == NULL )
          v5 = "(NULL)";
      }
      else
      {
        v5 = "''";
      }
    }
    else
    {
      name = "''";
      v5 = "''";
    }
    gst_debug_log(
      live_adder_debug,
      5,
      "../I2jGstLib/TwcAudioMixer.c",
      "gst_live_adder_release_pad",
      1822,
      v2,
      "release pad %s:%s",
      v5,
      name);
  }
  g_mutex_lock(&element->object.lock);
  element_private = gst_pad_get_element_private(pad);
  gst_pad_set_element_private(pad, 0);
  *(guint32 *)(v2 + 192) = g_list_remove_all(*(guint32 *)(v2 + 192), pad);
  g_mutex_unlock((TwcA52MetaQueueSrc *)&element->object.lock);
  g_free(element_private);
  gst_element_remove_pad(element, pad);
}

/* gst_live_live_adder_chain @ 0x41b4f8   [0x0041b4f8 .. 0x0041db29]
 *   orig ../I2jGstLib/TwcAudioMixer.c:1076   DWARF .debug_info+0x73b32
 *   Per-sinkpad chain function (~870 lines): segment/EOS bookkeeping on
 *     GstLiveAdderPadPrivate, timestamp normalization into the element
 *     timeline (expected_timestamp/tsOld/tsNew) and enqueue into the shared
 *     buffers GQueue for the loop to mix.
 */
GstFlowReturn __cdecl gst_live_live_adder_chain(GstPad *pad, GstObject *parent, GstBuffer *buffer)
{
  /* function statics, DWARF TwcAudioMixer.c:1192-1194 (.bss 0x4D52D0/E0/F0).
   * INFERRED types from use: first pad's private data, counter, 2-bit mask. */
  static GstLiveAdderPadPrivate *one;
  static int n;
  static guint logged;
  int v3;
  GstClockTime duration;
  int v5;
  int v6;
  unsigned int pts;
  const char *name;
  int element_private;
  int v11;
  int writable;
  guint64 v13;
  gint64 v14;
  gint64 v15;
  double v16;
  gint64 v17;
  int v18;
  int v19;
  int v20;
  gint64 v21;
  GstLiveAdderPadPrivate *v22;
  gint64 v23;
  gboolean v24;
  guint64 v25;
  unsigned int v26;
  unsigned int v27;
  int v28;
  int type;
  int v30;
  unsigned int v31;
  int v32;
  gint64 v33;
  double v34;
  double v35;
  guint64 v36;
  int v37;
  GstBuffer **v38;
  unsigned int v39;
  unsigned int v40;
  gint64 v41;
  gint64 v42;
  gint64 v43;
  GstClockTime v44;
  gint rate;
  gint64 v46;
  int v47;
  guint64 v48;
  int meta;
  int v50;
  int v51;
  gint v52;
  unsigned int v53;
  int v54;
  int v55;
  int v56;
  unsigned int v57;
  gint v58;
  gint64 v59;
  double v60;
  double v61;
  gint64 v62;
  double v63;
  GstClockTime v64;
  int v65;
  int v66;
  guint64 v67;
  gint64 v68;
  double v69;
  double v70;
  gint64 v71;
  double v72;
  double v73;
  double v74;
  gboolean v75;
  gint bpf;
  int v77;
  int v78;
  gint64 v79;
  double v80;
  double v81;
  int v82;
  int v83;
  int v84;
  int v85;
  int v86;
  int v87;
  guint64 v88;
  int v89;
  guint64 v90;
  guint64 v91;
  GType v92;
  double v93;
  double v94;
  GstClockTime v95;
  gint64 v96;
  int v97;
  int v98;
  unsigned int pts_high;
  int v100;
  gint64 v101;
  gint v102;
  unsigned int v103;
  gint64 v104;
  gint64 v105;
  int size;
  int oldbuffer;
  guint64 oldbuffera;
  int oldbufferb;
  GstBuffer *oldbufferc;
  GstBuffer *oldbufferd;
  GstBuffer *oldbuffere;
  int v113;
  gint64 v114;
  int v115;
  int ns;
  int nsa;
  int nsb;
  guint64 subbuffer_duration;
  guint64 subbuffer_durationa;
  GstClockTime subbuffer_durationb;
  gint64 subbuffer_durationc;
  gint64 subbuffer_ts;
  GstClockTime subbuffer_tsa;
  gint64 subbuffer_tsb;
  TwcAudioMixer *subbuffer_duration_0;
  gint64 subbuffer_duration_0a;
  int skip;
  guint64 skipa;
  GstFlowReturn ret;
  TwcA52MetaQueueSrc *v131;
  gint64 v132;
  gint64 v133;
  int nc;
  guint8 alpha[8];
  guint8 alphaOld[8];
  int i;
  /* esp+0x120 / esp+0x160 (41c5f6, 41c618); Hex-Rays split .data/.size of
   * each into v140/v141 and v143/v144 */
  GstMapInfo oldmap;
  GstMapInfo map;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v28 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v30 = g_type_register_static_simple(type, v28, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v30);
  }
  v3 = g_type_check_instance_cast(parent, g_define_type_id__volatile_45926);
  v131 = (TwcA52MetaQueueSrc *)(v3 + 12);
  g_mutex_lock(v3 + 12);
  ret = *(guint32 *)(v3 + 196);
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
  {
    duration = buffer->duration;
    if ( (((guint32)(((guint64)(duration)) >> 32)) & buffer->duration) == -1 )
    {
      v113 = 99;
      v6 = 99;
      oldbuffer = 999999999;
      v5 = 99;
    }
    else
    {
      oldbuffer = duration % 0x3B9ACA00;
      v97 = duration / 0x3B9ACA00 % 0x3C;
      v113 = duration / 0xDF8475800LL % 0x3C;
      v5 = duration / 0x34630B8A000LL;
      v6 = v97;
    }
    pts = buffer->pts;
    pts_high = ((guint32)(((guint64)(buffer->pts)) >> 32));
    if ( pts_high == -1 && pts == -1 )
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_live_adder_chain",
        1091,
        0,
        "Incoming buffer time:%u:%02u:%02u.%09u duration:%u:%02u:%02u.%09u",
        99,
        99,
        99,
        999999999,
        v5,
        v113,
        v6,
        oldbuffer);
    else
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_live_adder_chain",
        1091,
        0,
        "Incoming buffer time:%u:%02u:%02u.%09u duration:%u:%02u:%02u.%09u",
        (unsigned int)(((guint64)(((guint64)(guint32)(pts_high) << 32) | (guint32)(pts))) / 0x34630B8A000LL),
        (unsigned int)(((guint64)(((guint64)(guint32)(pts_high) << 32) | (guint32)(pts))) / 0xDF8475800LL % 0x3C),
        (unsigned int)(((guint64)(((guint64)(guint32)(pts_high) << 32) | (guint32)(pts))) / 0x3B9ACA00 % 0x3C),
        (unsigned int)(((guint64)(((guint64)(guint32)(pts_high) << 32) | (guint32)(pts))) % 0x3B9ACA00),
        v5,
        v113,
        v6,
        oldbuffer);
  }
  if ( ret != GST_FLOW_OK )
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    {
      name = (const char *)gst_flow_get_name(ret);
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_live_adder_chain",
        1095,
        v3,
        "Passing non-ok result from src: %s",
        name);
    }
    gst_mini_object_unref(buffer);
    goto out;
  }
  element_private = gst_pad_get_element_private(pad);
  v11 = element_private;
  if ( element_private == 0 )
  {
    gst_mini_object_unref(buffer);
    ret = GST_FLOW_NOT_LINKED;
    goto out;
  }
  if ( *(guint32 *)(element_private + 104) != 0 )
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_live_adder_chain",
        1109,
        v3,
        "Received buffer after EOS");
    gst_mini_object_unref(buffer);
    ret = GST_FLOW_EOS;
    goto out;
  }
  if ( (((guint32)(((guint64)(buffer->pts)) >> 32)) & buffer->pts) != -1 )
  {
    if ( *(guint32 *)(element_private + 24) == 0 )
    {
      if ( GST_LEVEL_WARNING <= _gst_debug_min )
        gst_debug_log(
          live_adder_debug,
          2,
          "../I2jGstLib/TwcAudioMixer.c",
          "gst_live_live_adder_chain",
          1120,
          v3,
          "No new-segment received, initializing segment with time 0..-1");
      gst_segment_init(v11, 3);
    }
    writable = gst_mini_object_make_writable(buffer);
    oldbuffera = *(guint64 *)(writable + 40);
    v13 = *(guint64 *)(v11 + 112);
    if ( (((guint32)(((guint64)(v13)) >> 32)) & *(guint32 *)(v11 + 112)) != -1 && (*(guint8 *)(writable + 12) & 0x40) == 0 )
    {
      v114 = oldbuffera - v13;
      if ( oldbuffera != v13 )
      {
        if ( GST_LEVEL_LOG <= _gst_debug_min )
        {
          if ( (((guint32)(((guint64)(oldbuffera)) >> 32)) & (unsigned int)oldbuffera) == 0xFFFFFFFF )
            gst_debug_log(
              live_adder_debug,
              6,
              "../I2jGstLib/TwcAudioMixer.c",
              "gst_live_live_adder_chain",
              1137,
              v3,
              "Timestamp discontinuity without the DISCONT flag set (expected %u:%02u:%02u.%09u, got %u:%02u:%02u.%09u drift:%I64ims)",
              (unsigned int)(v13 / 0x34630B8A000LL),
              (unsigned int)(v13 / 0xDF8475800LL % 0x3C),
              (unsigned int)(v13 / 0x3B9ACA00 % 0x3C),
              (unsigned int)(v13 % 0x3B9ACA00),
              99,
              99,
              99,
              999999999,
              v114 / 1000000);
          else
            gst_debug_log(
              live_adder_debug,
              6,
              "../I2jGstLib/TwcAudioMixer.c",
              "gst_live_live_adder_chain",
              1137,
              v3,
              "Timestamp discontinuity without the DISCONT flag set (expected %u:%02u:%02u.%09u, got %u:%02u:%02u.%09u drift:%I64ims)",
              (unsigned int)(v13 / 0x34630B8A000LL),
              (unsigned int)(v13 / 0xDF8475800LL % 0x3C),
              (unsigned int)(v13 / 0x3B9ACA00 % 0x3C),
              (unsigned int)(v13 % 0x3B9ACA00),
              (unsigned int)(oldbuffera / 0x34630B8A000LL),
              (unsigned int)(oldbuffera / 0xDF8475800LL % 0x3C),
              (unsigned int)(oldbuffera / 0x3B9ACA00 % 0x3C),
              (unsigned int)(oldbuffera % 0x3B9ACA00),
              v114 / 1000000);
        }
        v14 = v114;
        if ( v114 >= 0 || (v14 = -v114, (((guint64)-v114 >> 32) & 0x80000000) == 0LL) )
        {
          if ( (((gint32)(((guint64)(v14)) >> 32)) > 0 || (unsigned int)v14 > 0x5161)
            && GST_LEVEL_WARNING <= _gst_debug_min )
          {
            v15 = 48000LL * *(guint64 *)(writable + 56);
            v16 = (double)(gint64)(((guint64)(guint32)(((guint32)(((guint64)(v15)) >> 32))) << 32) | (guint32)(v15));
            if ( v15 < 0 )
              v16 = v16 + 1.8446744e19;
            gst_debug_log(
              live_adder_debug,
              2,
              "../I2jGstLib/TwcAudioMixer.c",
              "gst_live_live_adder_chain",
              1150,
              0,
              "Drift %lld(%1.0f as), dur=%3.1f as",
              v114,
              (double)(gint64)(((guint64)(guint32)((guint64)(48000 * v114) >> 32) << 32) | (guint32)(48000 * (int)v114))
            / 1000000000.0,
              v16 / 1000000000.0);
          }
        }
      }
    }
    v17 = *(guint64 *)(writable + 56);
    if ( (((guint32)(((guint64)(v17)) >> 32)) & *(guint32 *)(writable + 56)) == -1 )
    {
      size = gst_buffer_get_size(writable);
      v19 = *(guint32 *)(v3 + 236);
      v98 = *(guint32 *)(v3 + 244);
      *(guint64 *)(writable + 56) = 1000000000LL * (unsigned int)size / (v19 * v98);
      *(guint32 *)(v11 + 112) = -1;
      *(guint32 *)(v11 + 116) = -1;
      v18 = v98;
    }
    else
    {
      *(guint64 *)(v11 + 112) = *(guint64 *)(writable + 40) + v17;
      v18 = *(guint32 *)(v3 + 244);
      v19 = *(guint32 *)(v3 + 236);
    }
    v20 = gst_audio_buffer_clip(writable, v11, v19, v18);
    v115 = v20;
    if ( v20 == 0 )
    {
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          live_adder_debug,
          5,
          "../I2jGstLib/TwcAudioMixer.c",
          "gst_live_live_adder_chain",
          1178,
          0,
          "Buffer completely outside of configured segment, dropping it");
      goto out;
    }
    v21 = gst_segment_to_running_time((GstSegment *)v11, *(GstFormat *)(v11 + 24), *(guint64 *)(v20 + 40));
    *(guint64 *)(v115 + 40) = v21;
    if ( (*(guint8 *)(v3 + 572) & 1) != 0 )
    {
      v22 = one;
      if ( one == NULL )
      {
        one = (GstLiveAdderPadPrivate *)v11;
        v22 = (GstLiveAdderPadPrivate *)v11;
      }
      if ( ++n > 100 )
      {
        v23 = v21 - *(guint64 *)(v3 + 216);
        v24 = logged;
        if ( (GstLiveAdderPadPrivate *)v11 == v22 )
        {
          if ( (logged & 1) == 0 )
          {
            logged |= 1u;
            g_printerr(
              "diff1 = %3.3f\n",
              (double)(gint64)(((guint64)(guint32)(((guint32)(((guint64)(v23)) >> 32))) << 32) | (guint32)(v23))
            / 1000000.0);
            v24 = logged;
          }
        }
        else if ( (logged & 2) == 0 )
        {
          logged |= 2u;
          g_printerr(
            "diff2 = %3.3f\n",
            (double)(gint64)(((guint64)(guint32)(((guint32)(((guint64)(v23)) >> 32))) << 32) | (guint32)(v23)) / 1000000.0);
          v24 = logged;
        }
        if ( v24 == 3 )
        {
          logged = 0;
          n = 0;
        }
      }
    }
    v25 = *(guint64 *)(v3 + 216);
    if ( (((guint32)(((guint64)(v25)) >> 32)) & *(guint32 *)(v3 + 216)) == -1
      || (v26 = *(guint32 *)(v115 + 40), v27 = *(guint32 *)(v115 + 44), v25 <= ((guint64)(((guint64)(guint32)(v27) << 32) | (guint32)(v26)))) )
    {
      v31 = _gst_debug_min;
      skipa = 0;
    }
    else
    {
      subbuffer_duration = *(guint64 *)(v115 + 56);
      if ( v25 > ((guint64)(((guint64)(guint32)(v27) << 32) | (guint32)(v26))) + subbuffer_duration )
      {
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        {
          if ( (((guint32)(((guint64)(subbuffer_duration)) >> 32)) & (unsigned int)subbuffer_duration) == 0xFFFFFFFF )
          {
            ns = 99;
            v100 = 99;
            skip = 999999999;
            oldbufferb = 99;
          }
          else
          {
            skip = subbuffer_duration % 0x3B9ACA00;
            v100 = subbuffer_duration / 0x3B9ACA00 % 0x3C;
            ns = subbuffer_duration / 0xDF8475800LL % 0x3C;
            oldbufferb = subbuffer_duration / 0x34630B8A000LL;
          }
          if ( v27 == -1 && v26 == -1 )
            gst_debug_log(
              live_adder_debug,
              5,
              "../I2jGstLib/TwcAudioMixer.c",
              "gst_live_live_adder_chain",
              1236,
              v3,
              "Buffer is late, dropping (ts: %u:%02u:%02u.%09u duration: %u:%02u:%02u.%09u)",
              99,
              99,
              99,
              999999999,
              oldbufferb,
              ns,
              v100,
              skip);
          else
            gst_debug_log(
              live_adder_debug,
              5,
              "../I2jGstLib/TwcAudioMixer.c",
              "gst_live_live_adder_chain",
              1236,
              v3,
              "Buffer is late, dropping (ts: %u:%02u:%02u.%09u duration: %u:%02u:%02u.%09u)",
              (unsigned int)(((guint64)(((guint64)(guint32)(v27) << 32) | (guint32)(v26))) / 0x34630B8A000LL),
              (unsigned int)(((guint64)(((guint64)(guint32)(v27) << 32) | (guint32)(v26))) / 0xDF8475800LL % 0x3C),
              (unsigned int)(((guint64)(((guint64)(guint32)(v27) << 32) | (guint32)(v26))) / 0x3B9ACA00 % 0x3C),
              (unsigned int)(((guint64)(((guint64)(guint32)(v27) << 32) | (guint32)(v26))) % 0x3B9ACA00),
              oldbufferb,
              ns,
              v100,
              skip);
        }
LABEL_57:
        gst_mini_object_unref(v115);
out:
        g_mutex_unlock(v131);
        return ret;
      }
      skipa = v25 - ((guint64)(((guint64)(guint32)(v27) << 32) | (guint32)(v26)));
      v31 = _gst_debug_min;
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      {
        if ( (((guint32)(((guint64)(skipa)) >> 32)) & (unsigned int)skipa) == 0xFFFFFFFF )
        {
          v87 = 99;
          v86 = 99;
          v85 = 999999999;
          v88 = (v88 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(99) << 0);
        }
        else
        {
          v85 = skipa % 0x3B9ACA00;
          v86 = skipa / 0x3B9ACA00 % 0x3C;
          v87 = skipa / 0xDF8475800LL % 0x3C;
          v88 = skipa / 0x34630B8A000LL;
        }
        gst_debug_log(
          live_adder_debug,
          5,
          "../I2jGstLib/TwcAudioMixer.c",
          "gst_live_live_adder_chain",
          1242,
          v3,
          "Buffer is partially late, skipping %u:%02u:%02u.%09u",
          (guint32)v88,
          v87,
          v86,
          v85);
        v31 = _gst_debug_min;
      }
    }
    if ( v31 > 3 )
    {
      v32 = v115;
      v33 = 48000LL * *(guint64 *)(v115 + 56);
      v34 = (double)(gint64)(((guint64)(guint32)(((guint32)(((guint64)(v33)) >> 32))) << 32) | (guint32)(v33));
      if ( v33 < 0 )
      {
        v34 = v34 + 1.8446744e19;
        v32 = v115;
      }
      v93 = v34 / 1000000000.0;
      v35 = (double)(gint64)(((guint64)(guint32)((48000 * ((guint64)(((guint64)(guint32)(*(guint32 *)(v115 + 44)) << 32) | (guint32)(*(guint32 *)(v32 + 40))))) >> 32) << 32) | (guint32)(48000 * *(guint32 *)(v32 + 40)));
      if ( (((48000 * ((guint64)(((guint64)(guint32)(*(guint32 *)(v115 + 44)) << 32) | (guint32)(*(guint32 *)(v32 + 40))))) >> 32) & 0x80000000) != 0LL )
        v35 = v35 + 1.8446744e19;
      gst_debug_log(
        live_adder_debug,
        4,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_live_adder_chain",
        1246,
        0,
        "In:   (%3.1f, %3.1f)",
        v35 / 1000000000.0,
        v93);
    }
    if ( *(guint32 *)(v3 + 200) != 0 && g_queue_peek_head(*(guint32 *)(v3 + 204)) != 0 )
    {
      v36 = *(guint64 *)(v115 + 40) + skipa;
      if ( v36 < *(guint64 *)(g_queue_peek_head(*(guint32 *)(v3 + 204)) + 40) )
        gst_clock_id_unschedule(*(guint32 *)(v3 + 200));
    }
    v37 = g_queue_peek_head_link(*(guint32 *)(v3 + 204));
    oldbufferc = (GstBuffer *)v37;
    if ( v37 == 0 )
    {
LABEL_77:
      g_cond_broadcast(*(guint32 *)(v3 + 208));
      v42 = *(guint64 *)(v115 + 56);
      if ( v42 != skipa )
      {
        if ( skipa != 0 )
        {
          subbuffer_duration_0a = v42 - skipa;
          subbuffer_tsb = *(guint64 *)(v115 + 40) + skipa;
          v82 = gst_buffer_copy_region(
                  v115,
                  15,
                  *(guint32 *)(v3 + 244) * ((500000000LL / *(int *)(v3 + 236) + skipa) * *(int *)(v3 + 236) / 0x3B9ACA00),
                  *(guint32 *)(v3 + 244)
                * ((500000000LL / *(int *)(v3 + 236) + v42 - skipa)
                 * *(int *)(v3 + 236)
                 / 0x3B9ACA00));
          gst_mini_object_unref(v115);
          *(guint64 *)(v82 + 40) = subbuffer_tsb;
          *(guint64 *)(v82 + 56) = subbuffer_duration_0a;
          v115 = v82;
        }
        if ( gst_buffer_get_size(v115) != 0 )
        {
          if ( oldbufferc != NULL )
          {
            g_queue_insert_before(*(guint32 *)(v3 + 204), oldbufferc, v115);
          }
          else
          {
            g_queue_push_tail(*(guint32 *)(v3 + 204), v115);
            v89 = *(guint32 *)(v115 + 44);
            *(guint32 *)(v3 + 552) = *(guint32 *)(v115 + 40);
            *(guint32 *)(v3 + 556) = v89;
          }
          goto out;
        }
      }
      goto LABEL_57;
    }
    subbuffer_duration_0 = (TwcAudioMixer *)v3;
    v38 = (GstBuffer **)v37;
    while ( 1 )
    {
      oldbufferd = *v38;
      v39 = (*v38)->pts;
      v40 = ((guint32)(((guint64)((*v38)->pts)) >> 32));
      subbuffer_ts = *(guint64 *)(v115 + 40);
      subbuffer_durationa = subbuffer_ts + skipa;
      nsa = subbuffer_duration_0->info.rate;
      v101 = 500000000LL / nsa;
      v41 = subbuffer_ts + skipa - ((*v38)->duration + ((guint64)(((guint64)(guint32)(v40) << 32) | (guint32)(v39))));
      if ( v101 >= v41 && v41 < -500000000LL / nsa )
        break;
LABEL_110:
      v38 = (GstBuffer **)v38[1];
      if ( v38 == NULL )
      {
LABEL_76:
        oldbufferc = (GstBuffer *)v38;
        v3 = (int)subbuffer_duration_0;
        goto LABEL_77;
      }
    }
    if ( v101 >= (gint64)(*(guint64 *)(v115 + 56) + subbuffer_ts - ((guint64)(((guint64)(guint32)(v40) << 32) | (guint32)(v39)))) )
      goto LABEL_76;
    if ( ((guint64)(((guint64)(guint32)(v40) << 32) | (guint32)(v39))) > subbuffer_durationa )
    {
      subbuffer_durationc = ((guint64)(((guint64)(guint32)(v40) << 32) | (guint32)(v39))) - subbuffer_durationa;
      bpf = subbuffer_duration_0->info.bpf;
      v77 = bpf * ((v101 + subbuffer_durationc) * nsa / 0x3B9ACA00uLL);
      if ( v77 > 0 )
      {
        v78 = gst_buffer_copy_region(v115, 15, bpf * (nsa * (500000000LL / nsa + skipa) / 0x3B9ACA00), v77);
        v105 = *(guint64 *)(v115 + 40) + skipa;
        *(guint64 *)(v78 + 40) = v105;
        v79 = subbuffer_durationc;
        *(guint64 *)(v78 + 56) = subbuffer_durationc;
        if ( GST_LEVEL_INFO <= _gst_debug_min )
        {
          v80 = (double)(gint64)(((guint64)(guint32)((guint64)(48000 * subbuffer_durationc) >> 32) << 32) | (guint32)(48000 * (int)subbuffer_durationc));
          if ( (((guint64)(48000 * subbuffer_durationc) >> 32) & 0x80000000) != 0LL )
            v80 = v80 + 1.8446744e19;
          v94 = v80 / 1000000000.0;
          v81 = (double)(gint64)(((guint64)(guint32)((guint64)(48000 * v105) >> 32) << 32) | (guint32)(48000 * (int)v105));
          if ( (((guint64)(48000 * v105) >> 32) & 0x80000000) != 0LL )
            v81 = v81 + 1.8446744e19;
          gst_debug_log(
            live_adder_debug,
            4,
            "../I2jGstLib/TwcAudioMixer.c",
            "gst_live_live_adder_chain",
            1299,
            0,
            "Split:(%3.1f, %3.1f), off=%d, sz=%d ",
            v81 / 1000000000.0,
            v94,
            subbuffer_duration_0->info.bpf
          * (unsigned int)(subbuffer_duration_0->info.rate
                         * (500000000LL / subbuffer_duration_0->info.rate + skipa)
                         / 0x3B9ACA00),
            subbuffer_duration_0->info.bpf
          * (unsigned int)((500000000LL / subbuffer_duration_0->info.rate + subbuffer_durationc)
                         * subbuffer_duration_0->info.rate
                         / 0x3B9ACA00uLL));
          v79 = subbuffer_durationc;
        }
        skipa += v79;
        g_queue_insert_before(subbuffer_duration_0->buffers, v38, v78);
      }
    }
    oldbuffere = (GstBuffer *)gst_mini_object_make_writable(oldbufferd);
    *v38 = oldbuffere;
    v96 = *(guint64 *)(v115 + 40);
    v43 = v96 + skipa;
    v95 = oldbuffere->pts;
    subbuffer_durationb = v96 + skipa - v95;
    v44 = oldbuffere->duration + v95;
    if ( v44 > *(guint64 *)(v115 + 56) + v96 )
      v44 = *(guint64 *)(v115 + 56) + v96;
    subbuffer_tsa = v44 - v43;
    gst_buffer_map(oldbuffere, &oldmap, GST_MAP_WRITE);
    gst_buffer_map(v115, &map, GST_MAP_READ);
    nc = subbuffer_duration_0->info.channels;
    rate = subbuffer_duration_0->info.rate;
    v46 = subbuffer_tsa + 500000000LL / rate;
    /* 500000000/rate = half a sample in ns: nsb = round(subbuffer_tsa * rate / 1e9)
     * with the 64-bit product divided unsigned (___udivdi3 in the original).
     * The original multiplies (gint64)v46 by the sign-extended rate
     * (sign(rate)=0): hi = hi32(v46)*rate + sign(rate)*lo32(v46). */
    v90 = (guint64)v46 * (guint64)(guint32)rate;
    nsb = (int)(v90 / 0x3B9ACA00ULL);
    meta = gst_buffer_get_meta(v115, twc_audio_mix_meta_api_get_type());
    v92 = twc_audio_mix_meta_api_get_type();
    v50 = gst_buffer_get_meta(oldbuffere, v92);
    if ( meta != 0 )
    {
      /* 8 alpha bytes at meta+8, complemented bytewise for the old side */
      memcpy(alpha, (const guint8 *)meta + 8, 8);
      for ( i = 0; i < 8; ++i )
        alphaOld[i] = (guint8)~alpha[i];
    }
    else if ( v50 != 0 )
    {
      memcpy(alphaOld, (const guint8 *)v50 + 8, 8);
      for ( i = 0; i < 8; ++i )
        alpha[i] = (guint8)~alphaOld[i];
    }
    else
    {
      memset(alpha, 0xFF, 8);
      memset(alphaOld, 0xFF, 8);
    }
    v52 = subbuffer_duration_0->info.bpf;
    v102 = subbuffer_duration_0->info.rate;
    v133 = 500000000LL / v102;
    /* 64-bit product (offset in ns) * rate, unsigned 64-bit division
     * (___udivdi3 in the original), stored in the 32-bit frame offsets */
    v53 = (unsigned int)(((guint64)(v133 + subbuffer_durationb) * (guint64)(guint32)v102) / 0x3B9ACA00ULL);
    v103 = (unsigned int)(((guint64)(v133 + skipa) * (guint64)(guint32)v102) / 0x3B9ACA00ULL);
    v54 = v52 * v103;
    v55 = v52 * v103;
    v56 = v52 * nsb;
    v57 = v52 * nsb + v52 * v53;
    if ( v57 <= oldmap.size && v56 + v54 <= map.size )
    {
      v55 = (int)map.data + v54;
      subbuffer_duration_0->func(
        (gpointer)(oldmap.data + v52 * v53),
        (gpointer)(map.data + v54),
        nsb,
        nc,
        (guint8 *)alpha,
        (guint8 *)alphaOld);
    }
    else
    {
      if ( _gst_debug_min < GST_LEVEL_WARNING )
      {
LABEL_99:
        v68 = 48000LL * *(guint64 *)(v115 + 40);
        v69 = (double)(gint64)(((guint64)(guint32)(((guint32)(((guint64)(v68)) >> 32))) << 32) | (guint32)(v68));
        if ( v68 < 0 )
          v69 = v69 + 1.8446744e19;
        v70 = v69 / 1000000000.0 + (double)(guint64)(guint32)(v103);
        v71 = 48000 * oldbuffere->pts;
        v72 = (double)(gint64)(((guint64)(guint32)(((guint32)(((guint64)(v71)) >> 32))) << 32) | (guint32)(v71));
        if ( v71 < 0 )
          v72 = v72 + 1.8446744e19;
        v73 = v72 / 1000000000.0 + (double)(guint64)(guint32)(v53);
        v74 = v70 - v73;
        if ( v70 - v73 < 0.0 )
          v75 = v74 < -1.5;
        else
          v75 = v74 > 1.5;
        if ( v75 && GST_LEVEL_WARNING <= _gst_debug_min )
          gst_debug_log(
            live_adder_debug,
            2,
            "../I2jGstLib/TwcAudioMixer.c",
            "gst_live_live_adder_chain",
            1423,
            0,
            "Mix!: %3.1f => %3.1f, %d, %3.1f",
            v70,
            v73,
            nsb,
            v70 + (double)nsb);
        if ( nsb <= 0 && GST_LEVEL_ERROR <= _gst_debug_min )
          gst_debug_log(
            live_adder_debug,
            1,
            "../I2jGstLib/TwcAudioMixer.c",
            "gst_live_live_adder_chain",
            1427,
            0,
            "ns %d",
            nsb);
        gst_buffer_unmap(oldbuffere, &oldmap);
        gst_buffer_unmap(v115, &map);
        skipa += subbuffer_tsa;
        goto LABEL_110;
      }
      gst_debug_log(
        live_adder_debug,
        1,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_live_adder_chain",
        1384,
        subbuffer_duration_0,
        "Mixer attempted overwrite.  %d > %d or %d > %d",
        v57,
        oldmap.size,
        v54 + v56,
        map.size);
    }
    v58 = subbuffer_duration_0->info.rate;
    v132 = 500000000LL / v58;
    if ( _gst_debug_min >= GST_LEVEL_INFO )
    {
      v59 = 48000LL * *(guint64 *)(v115 + 40);
      v60 = (double)(gint64)(((guint64)(guint32)(((guint32)(((guint64)(v59)) >> 32))) << 32) | (guint32)(v59));
      if ( v59 < 0 )
        v60 = v60 + 1.8446744e19;
      v61 = (double)(guint64)(guint32)(((guint64)(v132 + skipa) * (guint64)(guint32)v58) / 0x3B9ACA00ULL)
          + v60 / 1000000000.0;
      v62 = 48000 * oldbuffere->pts;
      v63 = (double)(gint64)(((guint64)(guint32)(((guint32)(((guint64)(v62)) >> 32))) << 32) | (guint32)(v62));
      if ( v62 < 0 )
        v63 = v63 + 1.8446744e19;
      gst_debug_log(
        live_adder_debug,
        4,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_live_adder_chain",
        1411,
        0,
        "Mix:  %3.1f => %3.1f, %d, %3.1f",
        v61,
        (double)(guint64)(guint32)(((guint64)(v132 + subbuffer_durationb) * (guint64)(guint32)v58) / 0x3B9ACA00ULL)
      + v63 / 1000000000.0,
        nsb,
        v61 + (double)nsb);
    }
    /* recomputed as in the original tail: unsigned 64-bit divide by 1e9 of
     * ((500000000/rate + x) * rate) */
    v103 = (unsigned int)(((guint64)(v132 + skipa) * (guint64)(guint32)v58) / 0x3B9ACA00ULL);
    v53 = (unsigned int)(((guint64)(v132 + subbuffer_durationb) * (guint64)(guint32)v58) / 0x3B9ACA00ULL);
    goto LABEL_99;
  }
  g_mutex_unlock(v131);
  gst_mini_object_unref(buffer);
  if ( GST_LEVEL_ERROR <= _gst_debug_min )
    gst_debug_log(
      live_adder_debug,
      1,
      "../I2jGstLib/TwcAudioMixer.c",
      "gst_live_live_adder_chain",
      1495,
      0,
      "Invalid timestamp received on buffer");
  return ret;
}

/* gst_live_adder_sink_query @ 0x41db2c   [0x0041db2c .. 0x0041dd23]
 *   orig ../I2jGstLib/TwcAudioMixer.c:930   DWARF .debug_info+0x74e14
 *   Sink pad query handler (delegates position/duration/latency questions to
 *     the shared logic).
 */
gboolean __cdecl gst_live_adder_sink_query(GstPad *pad, GstObject *parent, GstQuery *query)
{
  int v3;
  int caps;
  int current_caps;
  int v7;
  int v8;
  int type;
  int v10;
  GstCaps *filter;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v8 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v10 = g_type_register_static_simple(type, v8, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v10);
  }
  v3 = g_type_check_instance_cast(parent, g_define_type_id__volatile_45926);
  if ( query->type != GST_QUERY_CAPS )
    return gst_pad_query_default(pad, parent, query);
  gst_query_parse_caps(query, &filter);
  caps = gst_pad_peer_query_caps(*(guint32 *)(v3 + 184), filter);
  current_caps = gst_pad_get_current_caps(pad);
  if ( current_caps == 0 )
    current_caps = gst_pad_get_pad_template_caps(pad);
  if ( caps != 0 )
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_adder_sink_getcaps",
        421,
        v3,
        "intersecting peer and template caps");
    v7 = gst_caps_intersect(caps, current_caps);
    gst_mini_object_unref(current_caps);
    gst_mini_object_unref(caps);
  }
  else
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_adder_sink_getcaps",
        428,
        v3,
        "no peer caps, using sinkcaps");
    v7 = current_caps;
  }
  gst_query_set_caps_result(query, v7);
  return 1;
}

/* gst_live_adder_get_property @ 0x41dd24   [0x0041dd24 .. 0x0041deae]
 *   orig ../I2jGstLib/TwcAudioMixer.c:384   DWARF .debug_info+0x751c7
 *   Get 'latency' (under the element lock) or 'current-level-time' (tsOld -
 *     tsNew).
 */
void __cdecl gst_live_adder_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec)
{
  int v4;
  const char *v5;
  const char *v6;
  TwcA52MetaQueueSrc *v7;
  gint64 v8;
  int type;
  int v10;
  int v11;
  int v12;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v12 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v10 = g_type_register_static_simple(type, v12, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v10);
  }
  v4 = g_type_check_instance_cast(object, g_define_type_id__volatile_45926);
  if ( prop_id == 1 )
  {
    v7 = (TwcA52MetaQueueSrc *)(v4 + 12);
    v11 = v4;
    g_mutex_lock(v4 + 12);
    g_value_set_uint(value, *(guint32 *)(v11 + 528));
    g_mutex_unlock(v7);
  }
  else if ( prop_id == 2 )
  {
    v8 = *(guint64 *)(v4 + 552) - *(guint64 *)(v4 + 560);   /* tsOld - tsNew */
    g_value_set_uint64(value, v8);
  }
  else
  {
    v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
    v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
    g_log(
      0,
      16,
      "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
      "../I2jGstLib/TwcAudioMixer.c:399",
      "property",
      prop_id,
      pspec->name,
      v6,
      v5);
  }
}

/* gst_live_adder_set_property @ 0x41deb0   [0x0041deb0 .. 0x0041e264]
 *   orig ../I2jGstLib/TwcAudioMixer.c:345   DWARF .debug_info+0x75466
 *   Set 'latency' (posts a LATENCY message when it changes) and run 'debug-
 *     str' commands: 'audfile' toggles the Audio.pcm PCM capture, 'trace <n>'
 *     sets trace_flags; 'dump' has no body in the export.
 */
void __cdecl gst_live_adder_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec)
{
  int v4;
  const char *v5;
  const char *v6;
  unsigned int uint;
  int v8;
  guint v9;
  int string;
  char *v11;
  char *v12;
  FILE *Stream;
  int v14;
  int type;
  int v16;
  FILE *v17;
  int v18;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v14 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v16 = g_type_register_static_simple(type, v14, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v16);
  }
  v4 = g_type_check_instance_cast(object, g_define_type_id__volatile_45926);
  if ( prop_id == 1 )
  {
    uint = g_value_get_uint(value);
    g_mutex_lock(v4 + 12);
    v8 = *(guint32 *)(v4 + 528);
    v18 = *(guint32 *)(v4 + 532);
    *(guint32 *)(v4 + 528) = uint;
    *(guint32 *)(v4 + 532) = 0;
    g_mutex_unlock((TwcA52MetaQueueSrc *)(v4 + 12));
    if ( (v18 | uint ^ v8) != 0 )
    {
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          live_adder_debug,
          5,
          "../I2jGstLib/TwcAudioMixer.c",
          "gst_live_adder_set_property",
          366,
          v4,
          "latency changed to: %u:%02u:%02u.%09u",
          (unsigned int)(uint / 0x34630B8A000uLL),
          (unsigned int)(uint / 0xDF8475800uLL % 0x3C),
          (unsigned int)(uint / 0x3B9ACA00uLL % 0x3C),
          uint % 0x3B9ACA00);
      v9 = gst_message_new_latency(v4);
      gst_element_post_message((GstElement *)v4, v9);
    }
  }
  else if ( prop_id == 3 )
  {
    string = g_value_get_string(value);
    v11 = g_strdup(string);
    v12 = v11;
    if ( *v11 != 0 )
    {
      if ( *v11 == 32 )
      {
        do
        {
LABEL_19:
          *v12++ = 0;
          if ( *v12 != 32 )
            break;
          *v12++ = 0;
        }
        while ( *v12 == 32 );
      }
      else
      {
        while ( *++v12 != 0 )
        {
          if ( *v12 == 32 )
            goto LABEL_19;
        }
      }
    }
    /* debug command dispatch ('cmd [arg]' split above): "dump" is tested
     * first but its branch is empty in the export (INFERRED: lost statement,
     * cf. the GetProcessName sites in I2jRpcSvr.c); "audfile" toggles the
     * Audio.pcm PCM capture, "trace <n>" sets trace_flags. */
    if ( g_str_has_prefix(v11, "dump") == 0 )
    {
      if ( g_str_has_prefix(v11, "audfile") != 0 )
      {
        Stream = *(FILE **)(v4 + 568);
        if ( Stream != NULL )
        {
          *(guint32 *)(v4 + 568) = 0;
          fclose(Stream);
          g_printerr("Closed\n");
        }
        else
        {
          v17 = fopen("Audio.pcm", "wb");
          *(guint32 *)(v4 + 568) = v17;
          if ( v17 != NULL )
            g_printerr("Opened Audio.pcm\n");
        }
      }
      else if ( strcmp(v11, "trace") == 0 )
      {
        sscanf(v12, "%d", v4 + 572);
      }
      else
      {
        g_printerr("Unknown cmd\n");
      }
    }
  }
  else
  {
    v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
    v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
    g_log(
      0,
      16,
      "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
      "../I2jGstLib/TwcAudioMixer.c:377",
      "property",
      prop_id,
      pspec->name,
      v6,
      v5);
  }
}

/* gst_live_adder_finalize @ 0x41e264   [0x0041e264 .. 0x0041e381]
 *   orig ../I2jGstLib/TwcAudioMixer.c:281   DWARF .debug_info+0x75874
 *   Free the queue/cond and chain up to the parent finalize.
 */
void __cdecl gst_live_adder_finalize(GObject *object)
{
  guint32 *v1;
  int v2;
  int v3;
  int type;
  int v5;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v3 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v5 = g_type_register_static_simple(type, v3, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v5);
  }
  v1 = (guint32 *)g_type_check_instance_cast(object, g_define_type_id__volatile_45926);
  g_cond_free(v1[52]);
  g_queue_foreach(v1[51], gst_mini_object_unref, 0);
  while ( g_queue_pop_head(v1[51]) != 0 )
    ;
  g_queue_free(v1[51]);
  g_list_free(v1[48]);
  v2 = g_type_check_class_cast(gst_live_adder_parent_class, 80);
  (*(void (__cdecl **)(GObject *))(v2 + 24))(object);
}

/* gst_live_adder_request_new_pad @ 0x41e384   [0x0041e384 .. 0x0041e6a4]
 *   orig ../I2jGstLib/TwcAudioMixer.c:1737   DWARF .debug_info+0x75a0f
 *   Create a request sink pad with its GstLiveAdderPadPrivate and append it
 *     to sinkpads.
 */
GstPad *__cdecl gst_live_adder_request_new_pad(
        GstElement *element,
        GstPadTemplate *templ,
        const gchar *ignored_name,
        const GstCaps *caps)
{
  int v4;
  int v5;
  const char *v6;
  GstPad *v7;
  guint32 *v8;
  int v9;
  int v10;
  int v12;
  int type;
  int v14;
  int v15;

  if ( templ->direction == GST_PAD_SINK )
  {
    if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
      && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
    {
      v12 = g_intern_static_string("TwcAudioMixer");
      type = gst_element_get_type();
      v14 = g_type_register_static_simple(type, v12, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
      g_once_init_leave(&g_define_type_id__volatile_45926, v14);
    }
    v4 = g_type_check_instance_cast(element, g_define_type_id__volatile_45926);
    v5 = g_atomic_int_add((gint *)(v4 + 188), 1);   /* adder->padcount */
    v6 = (const char *)g_strdup_printf("sink_%u", v5);
    v7 = (GstPad *)gst_pad_new_from_template(templ, v6);
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_adder_request_new_pad",
        1760,
        v4,
        "request new pad %s",
        v6);
    g_free(v6);
    GST_DEBUG_REGISTER_FUNCPTR(gst_live_adder_sink_event);
    gst_pad_set_event_function_full(v7, gst_live_adder_sink_event, 0, 0);
    GST_DEBUG_REGISTER_FUNCPTR(gst_live_adder_sink_query);
    gst_pad_set_query_function_full(v7, gst_live_adder_sink_query, 0, 0);
    v8 = (guint32 *)g_malloc0(120);
    gst_segment_init(v8, 0);
    v8[26] = 0;
    v8[28] = -1;
    v8[29] = -1;
    gst_pad_set_element_private(v7, v8);
    gst_pad_set_chain_function_full(v7, gst_live_live_adder_chain, 0, 0);
    v15 = 1;
    if ( gst_pad_set_active(v7, TRUE) != 0 )
    {
      v9 = gst_element_get_type();
      v10 = g_type_check_instance_cast(v4, v9);
      if ( gst_element_add_pad(v10, v7) != 0 )
      {
        g_mutex_lock(v4 + 12);
        *(guint32 *)(v4 + 192) = g_list_prepend(*(guint32 *)(v4 + 192), v7);
        g_mutex_unlock((TwcA52MetaQueueSrc *)(v4 + 12));
        return v7;
      }
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          live_adder_debug,
          5,
          "../I2jGstLib/TwcAudioMixer.c",
          "gst_live_adder_request_new_pad",
          1800,
          v4,
          "could not add pad");
    }
    else if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    {
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_adder_request_new_pad",
        1807,
        v4,
        "could not activate new pad");
    }
    g_free(v8);
    gst_object_unref(v7);
    return NULL;
  }
  else
  {
    g_log(0, 16, "gstadder: request new pad that is not a SINK pad\n");
    return NULL;
  }
}

/* set_other_caps @ 0x41e6a4   [0x0041e6a4 .. 0x0041e78a]
 *   orig ../I2jGstLib/TwcAudioMixer.c:456   DWARF .debug_info+0x75f9e
 *   Iterator foreach helper that offers the negotiated caps to the other
 *     pads' peers (pairs with check_other_caps).
 */
void __cdecl set_other_caps(const GValue *item, gpointer user_data)
{
  int type;
  int object;
  guint32 *v4;
  int v5;
  int v6;
  int v7;
  int v8;

  type = gst_pad_get_type();
  object = g_value_get_object(item);
  v4 = (guint32 *)g_type_check_instance_cast(object, type);
  if ( *(guint32 **)user_data != v4 )
  {
    v5 = *((guint32 *)user_data + 1);
    v6 = gst_pad_get_type();
    if ( v4 == NULL || (*v4 == 0 || v6 != *(guint32 *)*v4) && g_type_check_instance_is_a(v4, v6) == 0 )
    {
      g_return_if_fail_warning(0, "gst_pad_set_caps", "GST_IS_PAD (pad)");
LABEL_7:
      *((guint32 *)user_data + 2) = 0;
      return;
    }
    if ( v5 == 0 || gst_caps_is_fixed(v5) == 0 )
    {
      g_return_if_fail_warning(0, "gst_pad_set_caps", "caps != NULL && gst_caps_is_fixed (caps)");
      goto LABEL_7;
    }
    v7 = gst_event_new_caps(v5);
    if ( v4[18] == 1 )
      v8 = gst_pad_push_event(v4, v7);
    else
      v8 = gst_pad_send_event(v4, v7);
    if ( v8 == 0 )
      goto LABEL_7;
  }
}

/* gst_live_adder_src_activate_mode @ 0x41e78c   [0x0041e78c .. 0x0041e9f2]
 *   orig ../I2jGstLib/TwcAudioMixer.c:588   DWARF .debug_info+0x761fb
 *   Src pad activate-mode handler (push/pull mode transitions that
 *     start/stop the loop).
 */
gboolean __cdecl gst_live_adder_src_activate_mode(GstPad *pad, GstObject *parent, GstPadMode mode, gboolean active)
{
  int v4;
  int v5;
  TwcA52MetaQueueSrc *v6;
  int type;
  int v9;
  int v10;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v10 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v9 = g_type_register_static_simple(type, v10, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v9);
  }
  v4 = g_type_check_instance_cast(parent, g_define_type_id__volatile_45926);
  v5 = v4;
  if ( mode == GST_PAD_MODE_PULL )
    return 0;
  if ( active != 0 )
  {
    v6 = (TwcA52MetaQueueSrc *)(v4 + 12);
    g_mutex_lock(v4 + 12);
    *(guint32 *)(v5 + 196) = 0;
    g_mutex_unlock(v6);
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_adder_src_activate_mode",
        604,
        v5,
        "Starting task on srcpad");
    gst_pad_start_task(*(guint32 *)(v5 + 184), gst_live_adder_loop, v5, 0);
    return 1;
  }
  else
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_adder_flush_start",
        568,
        v4,
        "Disabling pop on queue");
    g_mutex_lock(v5 + 12);
    *(guint32 *)(v5 + 196) = -2;
    g_queue_foreach(*(guint32 *)(v5 + 204), gst_mini_object_unref, 0);
    while ( g_queue_pop_head(*(guint32 *)(v5 + 204)) != 0 )
      ;
    if ( *(guint32 *)(v5 + 200) != 0 )
      gst_clock_id_unschedule(*(guint32 *)(v5 + 200));
    g_cond_broadcast(*(guint32 *)(v5 + 208));
    g_mutex_unlock((TwcA52MetaQueueSrc *)(v5 + 12));
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_adder_src_activate_mode",
        613,
        v5,
        "Stopping task on srcpad");
    return gst_pad_stop_task(pad);   /* tail call */
  }
}

/* gst_live_adder_sink_event @ 0x41e9f4   [0x0041e9f4 .. 0x0041f2e6]
 *   orig ../I2jGstLib/TwcAudioMixer.c:621   DWARF .debug_info+0x7668c
 *   Sink pad event handler (~360 lines): CAPS/SEGMENT/EOS bookkeeping per
 *     pad into its GstLiveAdderPadPrivate.
 */
gboolean __cdecl gst_live_adder_sink_event(GstPad *pad, GstObject *parent, GstEvent *event)
{
  int v3;
  int element_private;
  GstEventType v5;
  gboolean v6;
  const char *name;
  int v10;
  int v11;
  int v12;
  gboolean v13;
  int v14;
  guint32 *v15;
  int v16;
  GstObject *v17;
  int v18;
  const char *v19;
  int v20;
  int type;
  int v22;
  guint32 *v23;
  int v24;
  int v25;
  int v26;
  int v27;
  int v28;
  int v29;
  int v30;
  int v31;
  void *v32;
  void *v33;
  void *v34;
  const GstSegment *v35;
  const GstSegment *segment;
  guint32 v37[2];
  int v38;
  GstSegment livesegment;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v20 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v22 = g_type_register_static_simple(type, v20, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v22);
  }
  v3 = g_type_check_instance_cast(parent, g_define_type_id__volatile_45926);
  element_private = gst_pad_get_element_private(pad);
  if ( element_private == 0 )
    return 0;
  if ( _gst_debug_min < GST_LEVEL_LOG )
  {
    v5 = event->type;
    v6 = (unsigned int)v5 <= GST_EVENT_CAPS;
    if ( v5 != GST_EVENT_CAPS )
      goto LABEL_5;
LABEL_11:
    gst_event_parse_caps(event, &segment);
    v35 = segment;
    if ( GST_LEVEL_LOG <= _gst_debug_min )
      gst_debug_log(
        live_adder_debug,
        6,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_adder_setcaps",
        478,
        v3,
        "setting caps on pad %p,%s to %p",
        pad,
        pad->object.name,
        segment);
    v10 = gst_element_get_type();
    v11 = g_type_check_instance_cast(v3, v10);
    v12 = gst_element_iterate_sink_pads(v11);
    v37[0] = pad;
    v37[1] = v35;
    v38 = 1;
    while ( gst_iterator_foreach(v12, check_other_caps, v37) == 2 )
    {
      v38 = 1;
      gst_iterator_resync(v12);
    }
    if ( v38 == 0 )
    {
      if ( GST_LEVEL_WARNING <= _gst_debug_min )
        gst_debug_log(
          live_adder_debug,
          2,
          "../I2jGstLib/TwcAudioMixer.c",
          "gst_live_adder_setcaps",
          492,
          v3,
          "Caps are not acceptable by other sinkpads");
      gst_iterator_free(v12);
      v13 = 0;
      goto LABEL_35;
    }
    while ( gst_iterator_foreach(v12, set_other_caps, v37) == 2 )
    {
      v38 = 1;
      gst_iterator_resync(v12);
    }
    gst_iterator_free(v12);
    if ( v38 == 0 )
    {
      if ( GST_LEVEL_WARNING <= _gst_debug_min )
        gst_debug_log(
          live_adder_debug,
          2,
          "../I2jGstLib/TwcAudioMixer.c",
          "gst_live_adder_setcaps",
          505,
          v3,
          "Could not set caps on the other sink pads");
LABEL_50:
      v13 = 0;
      goto LABEL_35;
    }
    v23 = *(guint32 **)(v3 + 184);
    v24 = gst_pad_get_type();
    if ( v23 == NULL || (*v23 == 0 || v24 != *(guint32 *)*v23) && g_type_check_instance_is_a(v23, v24) == 0 )
    {
      g_return_if_fail_warning(0, "gst_pad_set_caps", "GST_IS_PAD (pad)");
      goto LABEL_61;
    }
    if ( v35 != NULL && gst_caps_is_fixed(v35) != 0 )
    {
      v26 = gst_event_new_caps(v35);
      if ( v23[18] == 1 )
        v27 = gst_pad_push_event(v23, v26);
      else
        v27 = gst_pad_send_event(v23, v26);
      if ( v27 != 0 )
      {
        g_mutex_lock(v3 + 12);
        if ( gst_audio_info_from_caps(v3 + 224, v35) == 0 )
          goto LABEL_74;
        v28 = *(guint32 *)(v3 + 224);
        v29 = *(guint32 *)(v28 + 12);
        if ( (v29 & 1) != 0 )
        {
          v30 = *(guint32 *)(v28 + 20);
          switch ( v30 )
          {
            case 16:
              v32 = add_int16;
              if ( (v29 & 4) == 0 )
                v32 = add_uint16;
              *(guint32 *)(v3 + 520) = v32;
              break;
            case 32:
              v34 = add_int32;
              if ( (v29 & 4) == 0 )
                v34 = add_uint32;
              *(guint32 *)(v3 + 520) = v34;
              break;
            case 8:
              v33 = add_int8;
              if ( (v29 & 4) == 0 )
                v33 = add_uint8;
              *(guint32 *)(v3 + 520) = v33;
              break;
            default:
              goto LABEL_74;
          }
        }
        else
        {
          if ( (v29 & 2) == 0 )
            goto LABEL_74;
          v31 = *(guint32 *)(v28 + 20);
          if ( v31 == 32 )
          {
            *(guint32 *)(v3 + 520) = add_float32;
            goto LABEL_82;
          }
          if ( v31 != 64 )
          {
LABEL_74:
            g_mutex_unlock((TwcA52MetaQueueSrc *)(v3 + 12));
            if ( GST_LEVEL_DEBUG <= _gst_debug_min )
            {
              gst_debug_log(
                live_adder_debug,
                5,
                "../I2jGstLib/TwcAudioMixer.c",
                "gst_live_adder_setcaps",
                560,
                v3,
                "unsupported format set as caps");
              v13 = 0;
              goto LABEL_35;
            }
            goto LABEL_50;
          }
          *(guint32 *)(v3 + 520) = add_float64;
        }
LABEL_82:
        g_mutex_unlock((TwcA52MetaQueueSrc *)(v3 + 12));
        v13 = 1;
        goto LABEL_35;
      }
    }
    else
    {
      g_return_if_fail_warning(0, "gst_pad_set_caps", "caps != NULL && gst_caps_is_fixed (caps)");
    }
LABEL_61:
    if ( GST_LEVEL_WARNING <= _gst_debug_min )
      gst_debug_log(
        live_adder_debug,
        2,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_adder_setcaps",
        510,
        v3,
        "Could not set caps downstream");
    goto LABEL_50;
  }
  name = (const char *)gst_event_type_get_name(event->type);
  gst_debug_log(
    live_adder_debug,
    6,
    "../I2jGstLib/TwcAudioMixer.c",
    "gst_live_adder_sink_event",
    632,
    v3,
    "received %s",
    name);
  v5 = event->type;
  v6 = (unsigned int)v5 <= GST_EVENT_CAPS;
  if ( v5 == GST_EVENT_CAPS )
    goto LABEL_11;
LABEL_5:
  if ( !v6 )
  {
    if ( v5 != GST_EVENT_SEGMENT )
    {
      if ( v5 != GST_EVENT_EOS )
        return gst_pad_push_event(*(guint32 *)(v3 + 184), event);
      g_mutex_lock(v3 + 12);
      v18 = *(guint32 *)(v3 + 196);
      v13 = v18 == 0;
      if ( v18 != 0 )
      {
        if ( *(guint32 *)(element_private + 104) == 0 )
        {
          if ( GST_LEVEL_DEBUG <= _gst_debug_min )
          {
            v19 = (const char *)gst_flow_get_name(*(guint32 *)(v3 + 196));
            gst_debug_log(
              live_adder_debug,
              5,
              "../I2jGstLib/TwcAudioMixer.c",
              "gst_live_adder_sink_event",
              692,
              v3,
              "dropping EOS, reason %s",
              v19);
          }
          goto LABEL_34;
        }
      }
      else if ( *(guint32 *)(element_private + 104) == 0 )
      {
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
          gst_debug_log(
            live_adder_debug,
            5,
            "../I2jGstLib/TwcAudioMixer.c",
            "gst_live_adder_sink_event",
            685,
            v3,
            "queuing EOS");
        *(guint32 *)(element_private + 104) = 1;
        g_cond_broadcast(*(guint32 *)(v3 + 208));
LABEL_34:
        g_mutex_unlock((TwcA52MetaQueueSrc *)(v3 + 12));
LABEL_35:
        gst_mini_object_unref(event);
        return v13;
      }
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          live_adder_debug,
          5,
          "../I2jGstLib/TwcAudioMixer.c",
          "gst_live_adder_sink_event",
          689,
          v3,
          "dropping EOS, we are already EOS");
      goto LABEL_34;
    }
    gst_event_parse_segment(event, &segment);
    if ( segment->format == GST_FORMAT_TIME )
    {
      g_mutex_lock(v3 + 12);
      gst_segment_copy_into(segment, element_private);
      g_mutex_unlock((TwcA52MetaQueueSrc *)(v3 + 12));
      gst_mini_object_unref(event);
      gst_segment_init(&livesegment, 3);
      v25 = gst_event_new_segment(&livesegment);
      gst_pad_push_event(*(guint32 *)(v3 + 184), v25);
      return 1;
    }
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_adder_sink_event",
        712,
        v3,
        "received non TIME segment");
    return 0;
  }
  if ( v5 == GST_EVENT_FLUSH_START )
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        live_adder_debug,
        5,
        "../I2jGstLib/TwcAudioMixer.c",
        "gst_live_adder_flush_start",
        568,
        v3,
        "Disabling pop on queue");
    g_mutex_lock(v3 + 12);
    *(guint32 *)(v3 + 196) = -2;
    g_queue_foreach(*(guint32 *)(v3 + 204), gst_mini_object_unref, 0);
    while ( g_queue_pop_head(*(guint32 *)(v3 + 204)) != 0 )
      ;
    if ( *(guint32 *)(v3 + 200) != 0 )
      gst_clock_id_unschedule(*(guint32 *)(v3 + 200));
    g_cond_broadcast(*(guint32 *)(v3 + 208));
    g_mutex_unlock((TwcA52MetaQueueSrc *)(v3 + 12));
    return gst_pad_push_event(*(guint32 *)(v3 + 184), event);
  }
  if ( v5 != GST_EVENT_FLUSH_STOP )
    return gst_pad_push_event(*(guint32 *)(v3 + 184), event);
  g_mutex_lock(v3 + 12);
  *(guint32 *)(v3 + 216) = -1;
  *(guint32 *)(v3 + 220) = -1;
  v14 = gst_pad_get_element_private(pad);
  v15 = (guint32 *)v14;
  if ( v14 != 0 )
  {
    gst_segment_init(v14, 0);
    v15[28] = -1;
    v15[29] = -1;
    v15[26] = 0;
  }
  g_mutex_unlock((TwcA52MetaQueueSrc *)(v3 + 12));
  gst_pad_push_event(*(guint32 *)(v3 + 184), event);
  v16 = gst_object_get_type();
  v17 = (GstObject *)g_type_check_instance_cast(v3, v16);
  return gst_live_adder_src_activate_mode(*(GstPad **)(v3 + 184), v17, GST_PAD_MODE_PUSH, 1);
}

/* gst_live_adder_get_type @ 0x41f2e8   [0x0041f2e8 .. 0x0041f371]
 *   orig ../I2jGstLib/TwcAudioMixer.c:107   DWARF .debug_info+0x77242
 *   G_DEFINE_TYPE_ONCE boilerplate registering 'TwcAudioMixer' (the
 *     GstLiveAdder struct) deriving from gst_element_get_type() (class 248 /
 *     instance 576).
 */
gsize gst_live_adder_get_type()
{
  int v1;
  int type;
  int v3;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_45926) == 0
    && g_once_init_enter(&g_define_type_id__volatile_45926) != 0 )
  {
    v1 = g_intern_static_string("TwcAudioMixer");
    type = gst_element_get_type();
    v3 = g_type_register_static_simple(type, v1, 248, gst_live_adder_class_intern_init, 576, gst_live_adder_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_45926, v3);
  }
  return g_define_type_id__volatile_45926;
}

/* twc_audio_mixer_install @ 0x41f374   [0x0041f374 .. 0x0041f3df]
 *   orig ../I2jGstLib/TwcAudioMixer.c:1906   DWARF .debug_info+0x7732a
 *   Register 'twcaudiomixer' as a static plugin (v0.0.1, LGPL, 'Twc',
 *     http://weather.com/).
 */
void twc_audio_mixer_install()
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twcaudiomixer",
         "Liveadder w/twc enhancements",
         plugin_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install AudioMixer\n");
}
