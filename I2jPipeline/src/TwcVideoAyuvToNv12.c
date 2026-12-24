/* ===========================================================================
 * TwcVideoAyuvToNv12.c -- twcvideoayuvtonv12: GstVideoFilter converting packed AYUV to NV12 with trims and pluggable chroma siting
 * GStreamer element "twcvideoayuvtonv12" ("Video Format Converter", origin
 * http://weather.com/): a GstVideoFilter that converts packed 32-bit AYUV input
 * to planar NV12 output for the Mistral/encoder path.
 *
 * Caps negotiation (twc_video_ayuvtonv12_transform_caps / fixate_caps /
 * transform_dimension_value): AYUV<->NV12 with width/height passthrough;
 * set_info validates the pair ("input and output formats do not match").
 * transform_frame does the conversion row by row with the configured chroma
 * algorithm; transform_meta/filter_meta forward metadata selectively.
 *
 * ELEMENT PROPERTIES (g_object_class_install_property; PROP_* ids from the
 * file-local enum, DWARF):
 *     trim-left  (PROP_TRIM_LEFT,  int, default 0) -- pixels trimmed left
 *     trim-right (PROP_TRIM_RIGHT, int, default 0) -- pixels trimmed right
 *     pad-bottom (PROP_PAD_BOTTOM, int, default 0) -- "Pad Botom of frame" rows
 *     chroma-alg (PROP_CHROMA_ALG, int, default 0) -- "Chroma Algroithm" selector
 *
 * Per-frame CPU cost is printed in debug builds:
 * "twcvideoayuvtonv12 CPU: %5.3f ms/frame, %5.3f%%". finalize frees the
 * conversion tables.
 *
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jGstLib/TwcVideoAyuvToNv12.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/TwcVideoAyuvToNv12.c
 * ========================================================================= */

#include <glib.h>
#include <gst/gst.h>
#include <gst/video/video.h>
#include <gst/base/gstbasetransform.h>
#include <gst/video/gstvideofilter.h>
#include <tmmintrin.h>   /* SSSE3 PSHUFB (_mm_shuffle_epi8) */
#include "TwcVideoAyuvToNv12.h"

/* ---- file-scope objects (DWARF DW_TAG_variable) ---- */

static volatile gsize g_define_type_id__volatile;  /* DWARF None:57  */
/* twc_video_ayuvtonv12_src_template (TwcVideoAyuvToNv12.c:26, .data 0x48db80) */
static GstStaticPadTemplate twc_video_ayuvtonv12_src_template = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/x-raw, format = (string) NV12, width = (int) [ 1, max ], height = (int) [ 1, max ], framerate = (fraction) [ 0, max ]"));
/* twc_video_ayuvtonv12_sink_template (TwcVideoAyuvToNv12.c:33, .data 0x48dbc0) */
static GstStaticPadTemplate twc_video_ayuvtonv12_sink_template = GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/x-raw, format = (string) AYUV, width = (int) [ 1, max ], height = (int) [ 1, max ], framerate = (fraction) [ 0, max ]"));
static gpointer parent_class;  /* DWARF None:57  */
static GQuark _colorspace_quark;  /* DWARF None:59  */
static long long int ticksPerSec;  /* DWARF None:78  */
/* SIMD shuffle constants recovered from the binary .rdata
 * (PSHUFB masks selecting chroma bytes out of packed AYUV): */
static const __m128i xmmword_4A0110 = { 0x8080808080808080LL, 0x0D09050180808080LL };  /* .rdata 0x4A0110: 80 x12, 01 05 09 0d */
static const __m128i xmmword_4A0120 = { 0x8080808080808080LL, 0x0B0A030280808080LL };  /* .rdata 0x4A0120: 80 x12, 02 03 0a 0b */

/* GST_DEBUG_CATEGORY (twcvideoayuvtonv12_debug): external, DWARF :53, .bss 0x4D5560 */
GstDebugCategory *twcvideoayuvtonv12_debug;

/* ---- file-static functions (forward declarations) ---- */

static gboolean plugin_init(GstPlugin * plugin);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:793 */
static void twc_video_ayuvtonv12_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:57 */
static gboolean twc_video_ayuvtonv12_filter_meta(GstBaseTransform * trans, GstQuery * query, GType api, const GstStructure * params);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:173 */
static void twc_video_ayuvtonv12_finalize(GObject * obj);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:453 */
static GstCaps * twc_video_ayuvtonv12_fixate_caps(GstBaseTransform * trans, GstPadDirection direction, GstCaps * caps, GstCaps * othercaps);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:139 */
static void twc_video_ayuvtonv12_get_property(GObject * object, guint property_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:565 */
static void twc_video_ayuvtonv12_init(TwcVideoAyuvToNv12 * self);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:528 */
static gboolean twc_video_ayuvtonv12_set_info(GstVideoFilter * filter, GstCaps * incaps, GstVideoInfo * in_info, GstCaps * outcaps, GstVideoInfo * out_info);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:413 */
static void twc_video_ayuvtonv12_set_property(GObject * object, guint property_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:537 */
static GstCaps * twc_video_ayuvtonv12_transform_caps(GstBaseTransform * trans, GstPadDirection direction, GstCaps * from, GstCaps * filter);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:250 */
static gboolean twc_video_ayuvtonv12_transform_dimension_value( const GValue *src_val, gint delta, GValue *dest_val);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:197 */
static GstFlowReturn twc_video_ayuvtonv12_transform_frame(GstVideoFilter * filter, GstVideoFrame * in_frame, GstVideoFrame * out_frame);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:594 */
static gboolean twc_video_ayuvtonv12_transform_meta(GstBaseTransform * trans, GstBuffer * outbuf, GstMeta * meta, GstBuffer * inbuf);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:392 */

/* File-local enum (DWARF ../I2jGstLib/TwcVideoAyuvToNv12.c:45): kept .c-local as in the original
 * build -- its enumerator names collide with other TUs' copies. */
enum {
    PROP_0 = 0,
    PROP_TRIM_LEFT = 1,
    PROP_TRIM_RIGHT = 2,
    PROP_PAD_BOTTOM = 3,
    PROP_CHROMA_ALG = 4,
};

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_filter_meta
 * ADDRESS  : 0x00445efc .. 0x00445f02   (IDA ea 0x445efc)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:173   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x113c94
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstBaseTransform filter_meta: decide which input metadata APIs are worth copying to the output
 * ========================================================================= */
static gboolean twc_video_ayuvtonv12_filter_meta(GstBaseTransform * trans, GstQuery * query, GType api, const GstStructure * params)
{
  return 1;
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_init
 * ADDRESS  : 0x00445f04 .. 0x00445f13   (IDA ea 0x445f04)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:528   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x113d0b
 * STATUS   : ok (hexrays)
 * SUMMARY  : instance init: defaults (trims 0)
 * ========================================================================= */
static void twc_video_ayuvtonv12_init(TwcVideoAyuvToNv12 * self)
{
  self->chroma_alg = 3;
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_class_intern_init
 * ADDRESS  : 0x00445f14 .. 0x00446199   (IDA ea 0x445f14)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:57   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x113e0c
 * STATUS   : ok (hexrays)
 * SUMMARY  : GClassInitFunc: install the transform vfuncs + the four properties
 * ========================================================================= */
static void twc_video_ayuvtonv12_class_intern_init(gpointer klass)
{
  int v1;
  int v2;
  int v3;
  int v4;
  int v5;
  int v6;

  parent_class = (gpointer)g_type_class_peek_parent(klass);
  *((guint32 *)klass + 3) = twc_video_ayuvtonv12_set_property;
  *((guint32 *)klass + 4) = twc_video_ayuvtonv12_get_property;
  v1 = g_param_spec_int("trim-left", "Trim Left", "Trim pixels from left", 0, 256, 0, 227);
  g_object_class_install_property(klass, 1, v1);
  v2 = g_param_spec_int("trim-right", "Trim Right", "Trim pixels from right", 0, 256, 0, 227);
  g_object_class_install_property(klass, 2, v2);
  v3 = g_param_spec_int("pad-bottom", "Pad Botom of frame", "Pad Botom of frame", 0, 256, 0, 227);
  g_object_class_install_property(klass, 3, v3);
  v4 = g_param_spec_int("chroma-alg", "Chroma Algroithm", "Chroma Algroithm", 0, 256, 0, 227);
  g_object_class_install_property(klass, 4, v4);
  *((guint32 *)klass + 6) = twc_video_ayuvtonv12_finalize;
  v5 = gst_static_pad_template_get(&twc_video_ayuvtonv12_src_template);
  gst_element_class_add_pad_template(klass, v5);
  v6 = gst_static_pad_template_get(&twc_video_ayuvtonv12_sink_template);
  gst_element_class_add_pad_template(klass, v6);
  gst_element_class_set_static_metadata(
    klass,
    "Video format converter",
    "Filter/Converter/Video",
    "Converts AYUV to NV12 to another",
    "Michael Rubinstein <mrubinstein@weather.com>");
  GST_DEBUG_REGISTER_FUNCPTR(twc_video_ayuvtonv12_transform_caps);
  *((guint32 *)klass + 64) = twc_video_ayuvtonv12_transform_caps;
  GST_DEBUG_REGISTER_FUNCPTR(twc_video_ayuvtonv12_fixate_caps);
  *((guint32 *)klass + 65) = twc_video_ayuvtonv12_fixate_caps;
  GST_DEBUG_REGISTER_FUNCPTR(twc_video_ayuvtonv12_filter_meta);
  *((guint32 *)klass + 70) = twc_video_ayuvtonv12_filter_meta;
  GST_DEBUG_REGISTER_FUNCPTR(twc_video_ayuvtonv12_transform_meta);
  *((guint32 *)klass + 80) = twc_video_ayuvtonv12_transform_meta;
  *((guint32 *)klass + 62) = 1;
  GST_DEBUG_REGISTER_FUNCPTR(twc_video_ayuvtonv12_set_info);
  *((guint32 *)klass + 104) = twc_video_ayuvtonv12_set_info;
  GST_DEBUG_REGISTER_FUNCPTR(twc_video_ayuvtonv12_transform_frame);
  *((guint32 *)klass + 105) = twc_video_ayuvtonv12_transform_frame;
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_set_info
 * ADDRESS  : 0x0044619c .. 0x004462a6   (IDA ea 0x44619c)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:413   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x11419c
 * STATUS   : ok (hexrays)
 * SUMMARY  : validate + store the input/output GstVideoInfo pair
 * ========================================================================= */
static gboolean twc_video_ayuvtonv12_set_info(GstVideoFilter * filter, GstCaps * incaps, GstVideoInfo * in_info, GstCaps * outcaps, GstVideoInfo * out_info)
{
  if ( (GTypeClass *)in_info->width == (GTypeClass *)((char *)filter[1].element.element.object.object.g_type_instance.g_class
                                                    + filter[1].element.element.object.object.ref_count
                                                    + out_info->width)
    && (char *)filter[1].element.element.object.object.qdata + in_info->height == (GData *)out_info->height
    && in_info->fps_n == out_info->fps_n
    && in_info->fps_d == out_info->fps_d
    && in_info->par_n == out_info->par_n
    && in_info->par_d == out_info->par_d
    && in_info->interlace_mode == out_info->interlace_mode )
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        twcvideoayuvtonv12_debug,
        5,
        "../I2jGstLib/TwcVideoAyuvToNv12.c",
        "twc_video_ayuvtonv12_set_info",
        437,
        0,
        "reconfigured %d %d",
        in_info->finfo->format,
        out_info->finfo->format);
    return 1;
  }
  else
  {
    if ( GST_LEVEL_ERROR <= _gst_debug_min )
      gst_debug_log(
        twcvideoayuvtonv12_debug,
        1,
        "../I2jGstLib/TwcVideoAyuvToNv12.c",
        "twc_video_ayuvtonv12_set_info",
        444,
        filter,
        "input and output formats do not match");
    return 0;
  }
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_transform_meta
 * ADDRESS  : 0x004462a8 .. 0x004462d1   (IDA ea 0x4462a8)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:392   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x114349
 * STATUS   : ok (hexrays)
 * SUMMARY  : copy allowed metadata from input to output buffer
 * ========================================================================= */
static gboolean twc_video_ayuvtonv12_transform_meta(GstBaseTransform * trans, GstBuffer * outbuf, GstMeta * meta, GstBuffer * inbuf)
{
  return gst_meta_api_type_has_tag(meta->info->api, _colorspace_quark) == 0;
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_fixate_caps
 * ADDRESS  : 0x004462d4 .. 0x00446374   (IDA ea 0x4462d4)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:139   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1143f4
 * STATUS   : ok (hexrays)
 * SUMMARY  : fixate output caps against the input AYUV geometry
 * ========================================================================= */
static GstCaps * twc_video_ayuvtonv12_fixate_caps(GstBaseTransform * trans, GstPadDirection direction, GstCaps * caps, GstCaps * othercaps)
{
  GstBaseTransform *v4;

  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      twcvideoayuvtonv12_debug,
      5,
      "../I2jGstLib/TwcVideoAyuvToNv12.c",
      "twc_video_ayuvtonv12_fixate_caps",
      144,
      trans,
      "fixating caps %p",
      othercaps);
  v4 = (GstBaseTransform *)gst_caps_intersect(othercaps, caps);
  if ( gst_caps_is_empty(v4) != 0 )
  {
    gst_mini_object_unref(v4);
    return gst_caps_fixate(othercaps);   /* 44635c..44636f tail-jmp */
  }
  else
  {
    gst_mini_object_unref(othercaps);
    return gst_caps_fixate((GstCaps *)v4);   /* 446345..446356 tail-jmp */
  }
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_transform_dimension_value
 * ADDRESS  : 0x00446374 .. 0x004465dd   (IDA ea 0x446374)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:197   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1145ab
 * STATUS   : ok (hexrays)
 * SUMMARY  : helper adjusting one caps dimension for the format delta
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: gboolean twc_video_ayuvtonv12_transform_dimension_value(const GValue * src_val, gint delta, GValue * dest_val))
 * ========================================================================= */
static gboolean twc_video_ayuvtonv12_transform_dimension_value( const GValue *src_val, gint delta, GValue *dest_val)
{
  int type;
  int v5;
  int i;
  const GValue *value;
  gint64 v8; // rax
  int int_range_min;
  int int_range_max;
  int v11;
  int v12;
  gint64 v13; // rax
  GValue *v15; // [esp+8h] [ebp-54h]
  GParamSpec *v16; // [esp+Ch] [ebp-50h]
  GValue newval; // [esp+28h] [ebp-34h]

  type = gst_int_range_get_type();
  if ( src_val != NULL )
  {
    if ( type == src_val->g_type || g_type_check_value_holds(src_val, type) != 0 )
    {
      int_range_min = gst_value_get_int_range_min(src_val);
      int_range_max = gst_value_get_int_range_max(src_val);
      v11 = (guint64)(delta + (gint64)int_range_min) >> 32;
      v12 = delta + int_range_min;
      if ( ((gint64)(((guint64)(guint32)(v11) << 32) | (guint32)(v12))) <= 0 )
      {
        v12 = 1;
        v11 = 0;
      }
      if ( v11 >= 0 && (v11 > 0 || (unsigned int)v12 > 0x7FFFFFFF) )
        v12 = 0x7FFFFFFF;
      v13 = delta + (gint64)int_range_max;
      if ( v13 > 0x7FFFFFFF )
      {
        v13 = (v13 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(0x7FFFFFFF) << 0);
      }
      else
      {
        if ( v13 < 0 || (guint32)v13 == 0 )
          v13 = (v13 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(1) << 0);
        if ( v12 > (int)v13 )
          goto LABEL_26;
      }
      gst_value_set_int_range(dest_val, v12, v13);
      return 1;
    }
    v5 = gst_value_list_get_type();
    if ( v5 != src_val->g_type && g_type_check_value_holds(src_val, v5) == 0 )
    {
LABEL_26:
      g_value_unset(dest_val);
      return 0;
    }
    for ( i = 0; ; ++i )
    {
      if ( i >= gst_value_list_get_size(src_val) )
      {
        if ( gst_value_list_get_size(dest_val) != 0 )
          return 1;
        goto LABEL_26;
      }
      memset(&newval, 0, sizeof(newval));
      value = (const GValue *)gst_value_list_get_value(src_val, i);
      g_value_init(&newval, value->g_type);
      if ( value->g_type == 24 || g_type_check_value_holds(value, 24) != 0 )
      {
        v8 = delta + (gint64)g_value_get_int(value);
        if ( v8 <= 0 )
          v8 = 1;
        if ( v8 > 0x7FFFFFFF )
          v8 = (v8 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(0x7FFFFFFF) << 0);
        g_value_set_int(&newval, (gint)v8);   /* 446473..44647f */
      }
      else if ( twc_video_ayuvtonv12_transform_dimension_value(value, delta, &newval) == 0 )
      {
        goto LABEL_9;
      }
      gst_value_list_append_value(dest_val, &newval);
LABEL_9:
      g_value_unset(&newval);
    }
  }
  gst_value_list_get_type();
  g_value_unset(dest_val);
  return 0;
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_transform_frame
 * ADDRESS  : 0x004465e0 .. 0x004469f1   (IDA ea 0x4465e0)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:594   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x114965
 * STATUS   : ok (hexrays)
 * SUMMARY  : the AYUV -> NV12 conversion (row loop with chroma siting + trims/pad)
 * ========================================================================= */
static GstFlowReturn twc_video_ayuvtonv12_transform_frame(GstVideoFilter * filter, GstVideoFrame * in_frame, GstVideoFrame * out_frame)
{
  guint8 *v3;
  /* [INFERRED] 'g_class' holds a row-stride/count value, not a GTypeClass pointer (decompiler name kept from the register allocation); cast to int for the stride math */
  GTypeClass *g_class;
  GstVideoFilter *v5;
  signed int v6;
  guint8 *data;
  int v8;
  __m128i si128; // xmm0
  __m128i v10; // xmm2
  gpointer p;
  int v12;
  __m128i *v13;
  const __m128i *v14;
  int qdata;
  int v16;
  guint8 *v17;
  guint8 *v18;
  char *v19;
  int j;
  LONGLONG v21; // kr00_8
  LARGE_INTEGER v22; // kr08_8
  gint64 v23; // rax
  /* [INFERRED] the frame-CPU accumulator: Hex-Rays typed this 64-bit temporary as GMutex (DWARF union); normalized to guint64 -- v24.i[0] reads its low 32 bits */
  guint64 v24; // rcx
  const __m128i *v26;
  signed int i;
  __m128i v28; // xmm3
  __m128i v29; // xmm4
  __m128i v30; // xmm6
  __m128i v31; // xmm3
  __m128i v32; // xmm4
  __m128i v33; // xmm6
  __m128i v34; // xmm3
  __m128i v35; // xmm4
  __m128i v36; // xmm6
  __m128i v37; // xmm3
  GList *control_bindings; // [esp+24h] [ebp-58h]
  guint8 *out_w; // [esp+28h] [ebp-54h]
  gint out_wa; // [esp+28h] [ebp-54h]
  int stride_out; // [esp+2Ch] [ebp-50h]
  gint h; // [esp+30h] [ebp-4Ch]
  int stride_in; // [esp+34h] [ebp-48h]
  guint8 *out_yp; // [esp+3Ch] [ebp-40h]
  LARGE_INTEGER v45; // [esp+40h] [ebp-3Ch]
  gint64 v46; // [esp+48h] [ebp-34h]
  LARGE_INTEGER PerformanceCount; // [esp+58h] [ebp-24h]

  QueryPerformanceCounter(&PerformanceCount);
  v45 = PerformanceCount;
  out_yp = out_frame->map[0].data;
  v3 = &out_yp[out_frame->info.offset[1]];
  h = in_frame->info.height;
  stride_in = in_frame->info.stride[0];
  stride_out = out_frame->info.stride[0];
  g_class = filter[1].element.element.object.object.g_type_instance.g_class;
  v5 = filter;
  v6 = in_frame->info.width - ((int)g_class + filter[1].element.element.object.object.ref_count);
  if ( h > 0 )
  {
    out_w = &in_frame->map[0].data[4 * (int)g_class];
    data = out_frame->map[0].data;
    v8 = 0;
    si128 = _mm_load_si128((const __m128i *)&xmmword_4A0110);
    v10 = _mm_load_si128((const __m128i *)&xmmword_4A0120);
    while ( 1 )
    {
      p = filter[1].element.element.object.lock.p;
      if ( p == (gpointer)1 )
      {
        if ( (v8 & 3) == 0 || (v8 & 3) == 3 )
          goto LABEL_27;
      }
      else
      {
        if ( p == (gpointer)2 )
        {
          v12 = !(v8 & 1);
        }
        else if ( p != NULL )
        {
          v12 = v8 & 1;
        }
        else
        {
          v12 = (v8 & 2) == 0;
        }
        if ( v12 != 0 )
        {
LABEL_27:
          if ( v6 > 0 )
          {
            v26 = (const __m128i *)out_w;
            for ( i = 0; i < v6; i += 16 )
            {
              v28 = _mm_loadu_si128(v26);
              v29 = _mm_shuffle_epi8(v28, si128);
              v30 = _mm_shuffle_epi8(v28, v10);
              v31 = _mm_loadu_si128(v26 + 1);
              v32 = _mm_or_si128(_mm_srli_si128(v29, 4), _mm_shuffle_epi8(v31, si128));
              v33 = _mm_or_si128(_mm_srli_si128(v30, 4), _mm_shuffle_epi8(v31, v10));
              v34 = _mm_loadu_si128(v26 + 2);
              v35 = _mm_or_si128(_mm_srli_si128(v32, 4), _mm_shuffle_epi8(v34, si128));
              v36 = _mm_or_si128(_mm_srli_si128(v33, 4), _mm_shuffle_epi8(v34, v10));
              v37 = _mm_loadu_si128(v26 + 3);
              *(__m128i *)&data[i] = _mm_or_si128(_mm_srli_si128(v35, 4), _mm_shuffle_epi8(v37, si128));
              *(__m128i *)&v3[i] = _mm_or_si128(_mm_srli_si128(v36, 4), _mm_shuffle_epi8(v37, v10));
              v26 += 4;
            }
          }
          v3 += stride_out;
          goto LABEL_11;
        }
      }
      if ( v6 > 0 )
      {
        v13 = (__m128i *)data;
        v14 = (const __m128i *)out_w;
        do
        {
          *v13 = _mm_or_si128(
                   _mm_shuffle_epi8(_mm_loadu_si128(v14 + 3), si128),
                   _mm_srli_si128(
                     _mm_or_si128(
                       _mm_shuffle_epi8(_mm_loadu_si128(v14 + 2), si128),
                       _mm_srli_si128(
                         _mm_or_si128(
                           _mm_shuffle_epi8(_mm_loadu_si128(v14 + 1), si128),
                           _mm_srli_si128(_mm_shuffle_epi8(_mm_loadu_si128(v14), si128), 4)),
                         4)),
                     4));
          v14 += 4;
          ++v13;
        }
        while ( v13 != (__m128i *)&data[((v6 - 1) & 0xFFFFFFF0) + 16] );
      }
LABEL_11:
      ++v8;
      out_w += stride_in;
      data += stride_out;
      if ( v8 == h )
      {
        out_yp += stride_out * v8;
        v5 = filter;
        break;
      }
    }
  }
  qdata = (int)v5[1].element.element.object.object.qdata;
  if ( qdata > 0 )
  {
    v16 = 0;
    out_wa = out_frame->info.width;
    v17 = v3;
    v18 = out_yp;
    do
    {
      memset(v18, 16, out_wa);
      v18 += stride_out;
      ++v16;
    }
    while ( v16 != qdata );
    v19 = (char *)v17;
    for ( j = 0; j < qdata; j += 2 )
    {
      memset(v19, 128, out_wa);
      v19 += stride_out;
    }
  }
  QueryPerformanceCounter(&PerformanceCount);
  v21 = PerformanceCount.QuadPart - v45.QuadPart;
  v22.QuadPart = ticksPerSec;
  if ( ticksPerSec == 0 )
  {
    QueryPerformanceFrequency((PLARGE_INTEGER)&ticksPerSec);
    v22.QuadPart = ticksPerSec;
  }
  v23 = 1000000 * v21 / v22.QuadPart;
  v24 = (guint64)(*(guint64 *)((char *)&filter[1].element.element.object.lock + 4) + v23);
  *(guint64 *)((char *)&filter[1].element.element.object.lock + 4) = v24;
  *((guint32 *)&filter[1].element.element.object.control_bindings + 1) = v23;
  control_bindings = filter[1].element.element.object.control_bindings;
  filter[1].element.element.object.control_bindings = (GList *)((char *)&control_bindings->data + 1);
  if ( (int)&control_bindings->data + 1 > 29 )
  {
    if ( twcvideoayuvtonv12_debug->threshold > 3 )
    {
      v46 = (gint64)(((guint64)(guint32)((*(guint64 *)&v24 - *(guint64 *)&filter[1].element.element.object.parent) >> 32) << 32) | (guint32)((int)v24 - (unsigned int)filter[1].element.element.object.parent));
      g_printerr(
        "twcvideoayuvtonv12 CPU: %5.3f ms/frame, %5.3f%%\n",
        (double)v46 / 30.0 / 1000.0,
        (double)v46 * 100.0 / 1000000.0);
      v24 = *(guint64 *)((char *)&filter[1].element.element.object.lock + 4);
    }
    *(guint64 *)&filter[1].element.element.object.parent = v24;
    filter[1].element.element.object.control_bindings = NULL;
  }
  return GST_FLOW_OK;
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_transform_caps
 * ADDRESS  : 0x004469f4 .. 0x00446f9c   (IDA ea 0x4469f4)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:250   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1151c3
 * STATUS   : ok (hexrays)
 * SUMMARY  : AYUV<->NV12 caps transform with width/height passthrough
 * ========================================================================= */
static GstCaps * twc_video_ayuvtonv12_transform_caps(GstBaseTransform * trans, GstPadDirection direction, GstCaps * from, GstCaps * filter)
{
  gint stop;
  const GValue *value;
  gint v6;
  const GValue *v7;
  int structure;
  int v9;
  gint64 v10; // rax
  gint64 v11; // rax
  GstPad *srcpad;
  int pad_template_caps;
  GstCaps *v14;
  GstCaps *v15;
  GValue *p_val; // [esp+8h] [ebp-A4h]
  GParamSpec *v18; // [esp+Ch] [ebp-A0h]
  gint i; // [esp+38h] [ebp-74h]
  GstCaps *to; // [esp+3Ch] [ebp-70h]
  GValue h_val; // [esp+48h] [ebp-64h]
  GValue w_val; // [esp+60h] [ebp-4Ch]
  GValue val; // [esp+78h] [ebp-34h]

  to = gst_caps_new_empty();
  for ( i = 0; i < gst_caps_get_size(from); ++i )
  {
    structure = gst_caps_get_structure(from, i);
    v9 = gst_structure_copy(structure);
    memset(&h_val, 0, sizeof(h_val));
    if ( direction == GST_PAD_SINK )
      stop = trans[1].segment.stop;
    else
      stop = -((guint32)(trans[1].segment.stop));
    value = (const GValue *)gst_structure_get_value(v9, "height");
    g_value_init(&h_val, value->g_type);
    if ( value->g_type == 24 || g_type_check_value_holds(value, 24) != 0 )
    {
      v10 = stop + (gint64)g_value_get_int(value);
      if ( v10 <= 0 )
        v10 = 1;
      if ( v10 > 0x7FFFFFFF )
        v10 = (v10 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(0x7FFFFFFF) << 0);
      g_value_set_int(&h_val, (gint)v10);
    }
    else if ( twc_video_ayuvtonv12_transform_dimension_value(value, stop, &h_val) == 0 )
    {
      if ( GST_LEVEL_WARNING <= _gst_debug_min )
        gst_debug_log(
          twcvideoayuvtonv12_debug,
          2,
          "../I2jGstLib/TwcVideoAyuvToNv12.c",
          "twc_video_ayuvtonv12_transform_caps",
          291,
          trans,
          "could not tranform height value with dh=%d, caps structure=%p",
          stop,
          v9);
      goto bail;
    }
    gst_structure_set_value(v9, "height", &h_val);
    g_value_unset(&h_val);
    memset(&w_val, 0, sizeof(w_val));
    if ( direction == GST_PAD_SINK )
      v6 = -(((guint32)(((guint64)(trans[1].segment.start)) >> 32)) + ((guint32)(trans[1].segment.start)));
    else
      v6 = ((guint32)(((guint64)(trans[1].segment.start)) >> 32)) + ((guint32)(trans[1].segment.start));
    v7 = (const GValue *)gst_structure_get_value(v9, "width");
    g_value_init(&w_val, v7->g_type);
    if ( v7->g_type == 24 || g_type_check_value_holds(v7, 24) != 0 )
    {
      v11 = v6 + (gint64)g_value_get_int(v7);
      if ( v11 <= 0 )
        v11 = 1;
      if ( v11 > 0x7FFFFFFF )
        v11 = (v11 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(0x7FFFFFFF) << 0);
      g_value_set_int(&w_val, (gint)v11);
    }
    else if ( twc_video_ayuvtonv12_transform_dimension_value(v7, v6, &w_val) == 0 )
    {
      if ( GST_LEVEL_WARNING <= _gst_debug_min )
        gst_debug_log(
          twcvideoayuvtonv12_debug,
          2,
          "../I2jGstLib/TwcVideoAyuvToNv12.c",
          "twc_video_ayuvtonv12_transform_caps",
          315,
          trans,
          "could not tranform width value with dw=%d, caps structure=%p",
          v6,
          v9);
bail:
      gst_structure_free(v9);
      gst_mini_object_unref(to);
      return gst_caps_new_empty();
    }
    gst_structure_set_value(v9, "width", &w_val);
    g_value_unset(&w_val);
    memset(&val, 0, sizeof(val));
    g_value_init(&val, 64);
    if ( direction == GST_PAD_SINK )
      g_value_set_string(&val, "NV12");
    else
      g_value_set_string(&val, "AYUV");
    p_val = &val;
    gst_structure_set_value(v9, "format", &val);
    g_value_unset(&val);
    gst_structure_remove_field(v9, "colorimetry");
    gst_structure_remove_field(v9, "chroma-site");
    gst_caps_append_structure(to, v9);
  }
  if ( direction == GST_PAD_SINK )
    srcpad = trans->srcpad;
  else
    srcpad = trans->sinkpad;
  pad_template_caps = gst_pad_get_pad_template_caps(srcpad);
  v14 = (GstCaps *)gst_caps_intersect(to, pad_template_caps);
  gst_mini_object_unref(to);
  gst_mini_object_unref(pad_template_caps);
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      twcvideoayuvtonv12_debug,
      5,
      "../I2jGstLib/TwcVideoAyuvToNv12.c",
      "twc_video_ayuvtonv12_transform_caps",
      360,
      trans,
      "direction %d, transformed %p to %p",
      direction,
      from,
      v14);
  if ( v14 != NULL && filter != NULL )
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        twcvideoayuvtonv12_debug,
        5,
        "../I2jGstLib/TwcVideoAyuvToNv12.c",
        "twc_video_ayuvtonv12_transform_caps",
        365,
        trans,
        "Using filter caps %p",
        filter);
    v15 = (GstCaps *)gst_caps_intersect_full(filter, v14, 1);
    gst_mini_object_unref(v14);
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        twcvideoayuvtonv12_debug,
        5,
        "../I2jGstLib/TwcVideoAyuvToNv12.c",
        "twc_video_ayuvtonv12_transform_caps",
        370,
        trans,
        "Intersection %p",
        v15);
    return v15;
  }
  return v14;
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_set_property
 * ADDRESS  : 0x00446f9c .. 0x00447138   (IDA ea 0x446f9c)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:537   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x115b0f
 * STATUS   : ok (hexrays)
 * SUMMARY  : setter for trim-left/trim-right/pad-bottom/chroma-alg
 * ========================================================================= */
static void twc_video_ayuvtonv12_set_property(GObject * object, guint property_id, const GValue * value, GParamSpec * pspec)
{
  guint32 *v4;
  const char *v5;
  const char *v6;
  int v7;
  int type;
  int v9;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v7 = g_intern_static_string("TwcVideoAyuvToNv12");
    type = gst_video_filter_get_type();
    v9 = g_type_register_static_simple(
           type,
           v7,
           444,
           twc_video_ayuvtonv12_class_intern_init,
           680,
           twc_video_ayuvtonv12_init,
           0);
    g_once_init_leave(&g_define_type_id__volatile, v9);
  }
  v4 = (guint32 *)g_type_check_instance_cast((GTypeInstance *)object, g_define_type_id__volatile);
  if ( property_id == 2 )
  {
    v4[161] = g_value_get_int(value);
  }
  else if ( property_id > 2 )
  {
    if ( property_id == 3 )
    {
      v4[162] = g_value_get_int(value);
    }
    else
    {
      if ( property_id != 4 )
        goto LABEL_5;
      v4[163] = g_value_get_int(value);
    }
  }
  else
  {
    if ( property_id != 1 )
    {
LABEL_5:
      v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
      v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
      g_log(
        0,
        16,
        "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
        "../I2jGstLib/TwcVideoAyuvToNv12.c:556",
        "property",
        property_id,
        pspec->name,
        v6,
        v5);
      return;
    }
    v4[160] = g_value_get_int(value);
  }
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_finalize
 * ADDRESS  : 0x00447138 .. 0x004471f4   (IDA ea 0x447138)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:453   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x115d62
 * STATUS   : ok (hexrays)
 * SUMMARY  : free the instance conversion tables
 * ========================================================================= */
static void twc_video_ayuvtonv12_finalize(GObject * obj)
{
  int v1;
  int v2;
  int type;
  int v4;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v2 = g_intern_static_string("TwcVideoAyuvToNv12");
    type = gst_video_filter_get_type();
    v4 = g_type_register_static_simple(
           type,
           v2,
           444,
           twc_video_ayuvtonv12_class_intern_init,
           680,
           twc_video_ayuvtonv12_init,
           0);
    g_once_init_leave(&g_define_type_id__volatile, v4);
  }
  g_type_check_instance_cast((TwcOutMgr *)obj, (TwcCcQueue *)g_define_type_id__volatile);
  v1 = g_type_check_class_cast(parent_class, 80);
  (*(void (__cdecl **)(GObject *))(v1 + 24))(obj);
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_get_property
 * ADDRESS  : 0x004471f4 .. 0x00447366   (IDA ea 0x4471f4)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:565   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x115ec4
 * STATUS   : ok (hexrays)
 * SUMMARY  : getter for trim-left/trim-right/pad-bottom/chroma-alg
 * ========================================================================= */
static void twc_video_ayuvtonv12_get_property(GObject * object, guint property_id, GValue * value, GParamSpec * pspec)
{
  guint32 *v4;
  guint v5;
  const char *v6;
  const char *v7;
  int type;
  int v9;
  int v10; // [esp+3Ch] [ebp-20h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v10 = g_intern_static_string("TwcVideoAyuvToNv12");
    type = gst_video_filter_get_type();
    v9 = g_type_register_static_simple(
           type,
           v10,
           444,
           twc_video_ayuvtonv12_class_intern_init,
           680,
           twc_video_ayuvtonv12_init,
           0);
    g_once_init_leave(&g_define_type_id__volatile, v9);
  }
  v4 = (guint32 *)g_type_check_instance_cast((GTypeInstance *)object, g_define_type_id__volatile);
  if ( property_id == 2 )
  {
    v5 = v4[161];
    goto LABEL_7;
  }
  if ( property_id <= 2 )
  {
    if ( property_id == 1 )
    {
      v5 = v4[160];
      goto LABEL_7;
    }
  }
  else
  {
    if ( property_id == 3 )
    {
      v5 = v4[162];
      goto LABEL_7;
    }
    if ( property_id == 4 )
    {
      v5 = v4[163];
LABEL_7:
      g_value_set_int(value, v5);
      return;
    }
  }
  v6 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
  v7 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
  g_log(
    0,
    16,
    "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
    "../I2jGstLib/TwcVideoAyuvToNv12.c:584",
    "property",
    property_id,
    pspec->name,
    v7,
    v6);
}

/* ===========================================================================
 * FUNCTION : plugin_init
 * ADDRESS  : 0x00447368 .. 0x00447450   (IDA ea 0x447368)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:793   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1160c6
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstPluginInit: register the twcvideoayuvtonv12 element
 * ========================================================================= */
static gboolean plugin_init(GstPlugin * plugin)
{
  int v2;
  int type;
  int v4;

  if ( twcvideoayuvtonv12_debug == NULL )
    twcvideoayuvtonv12_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                     "twcvideoayuvtonv12",
                                                     0,
                                                     "Video Format Converter");
  _colorspace_quark = g_quark_from_static_string("colorspace");
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v2 = g_intern_static_string("TwcVideoAyuvToNv12");
    type = gst_video_filter_get_type();
    v4 = g_type_register_static_simple(
           type,
           v2,
           444,
           twc_video_ayuvtonv12_class_intern_init,
           680,
           twc_video_ayuvtonv12_init,
           0);
    g_once_init_leave(&g_define_type_id__volatile, v4);
  }
  return gst_element_register(plugin, "twcvideoayuvtonv12", 0, g_define_type_id__volatile);
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_get_type
 * ADDRESS  : 0x00447450 .. 0x004474d9   (IDA ea 0x447450)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:57   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x11624e
 * STATUS   : ok (hexrays)
 * SUMMARY  : G_DEFINE_TYPE-style lazy GType registration of "TwcVideoAyuvToNv12"
 * ========================================================================= */
GType twc_video_ayuvtonv12_get_type(void)
{
  int v1;
  int type;
  int v3;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v1 = g_intern_static_string("TwcVideoAyuvToNv12");
    type = gst_video_filter_get_type();
    v3 = g_type_register_static_simple(
           type,
           v1,
           444,
           twc_video_ayuvtonv12_class_intern_init,
           680,
           twc_video_ayuvtonv12_init,
           0);
    g_once_init_leave(&g_define_type_id__volatile, v3);
  }
  return g_define_type_id__volatile;
}

/* ===========================================================================
 * FUNCTION : twc_video_ayuvtonv12_install
 * ADDRESS  : 0x004474dc .. 0x00447547   (IDA ea 0x4474dc)
 * SOURCE   : ../I2jGstLib/TwcVideoAyuvToNv12.c:807   (CU ../I2jGstLib/TwcVideoAyuvToNv12.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x116337
 * STATUS   : ok (hexrays)
 * SUMMARY  : one-time element registration helper
 * ========================================================================= */
void twc_video_ayuvtonv12_install(void)
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twc_video_ayuvtonv12",
         "Video Format Converter",
         plugin_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install twc_video_ayuvtonv12\n");
}


/* [ARG-COUNT-RECOVERED] the old-style () cast calls group0_refine.py wrapped here are now typed calls with arguments taken from the disassembly (addresses cited inline). */
