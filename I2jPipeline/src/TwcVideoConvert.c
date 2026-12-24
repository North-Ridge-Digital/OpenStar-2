/* ===========================================================================
 * TwcVideoConvert.c -- "twcvideoconvert" colorspace / chroma converter
 *                      (GstVideoFilter, in-place packed-pixel kernel).
 *
 * Purpose in the pipeline
 * -----------------------
 * TWC's video colorspace converter for every video leg (broadcast decode,
 * graphics windows, encoder feed).  transform_frame_ip rewrites each packed
 * pixel in place with an SSSE3/SSE3 kernel: per pixel it forms weighted byte
 * sums (_mm_maddubs_epi16 over a byte-shuffle pattern) with a coefficient set
 * selected by "chroma-type" (SD vs HD chroma standard), rounds and shifts,
 * and packs the results back to 8-bit lanes (the debug probe shows the
 * output pixel keeps alpha in byte 0: A,Y,U,V).  A small CPU-load meter logs
 * "VideoConvert CPU: ..." every 30 frames when the debug category threshold
 * allows.
 *
 * GStreamer contract (element inventory)
 * --------------------------------------
 * Factory "twcvideoconvert" (rank NONE); plugin "twc_video_convert"
 * 0.0.1/LGPL/"Twc"/"http://weather.com/"/"origin"; metadata "Colorspace
 * converter" / "Filter/Converter/Video" / "Converts video from one colorspace
 * to another" / "Michael Rubinstein <mrubinstein@weather.com>".
 * Property id 1 "chroma-type": enum "TwcVidoeConvert_chroma_type" [sic],
 *   default 0, flags 227 (READWRITE|STATIC_STRINGS).
 * Property id 2 "debug-str": string, default "", flags 2 (WRITABLE only);
 *   commands "dump" and "dp <x> <y>" (see include/TwcVideoConvert.h).
 * Pads: static src/sink templates (caps data not recovered).  VFuncs as
 * listed in include/TwcVideoConvert.h (all installed via GST_DEBUG_FUNCPTR).
 *
 * Key data structures
 * -------------------
 * TwcVideoConvert / TwcVideoConvertClass (include/TwcVideoConvert.h).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcVideoConvert.c (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcVideoConvert.c (Hex-Rays 9.4 export)
 * Restored inlines (INFER): twc_video_convert_class_init (.c:307) into
 * twc_video_convert_class_intern_init; twc_video_convert_caps_remove_format_info
 * (.c:120) into twc_video_convert_transform_caps; twc_video_convert_debug_cmd
 * (.c:368) into twc_video_convert_set_property's id-2 path.  G_DEFINE_TYPE
 * registration blocks fold back into twc_video_convert_get_type().
 * The four SIMD constants (IDA labels xmmword_49FA50..49FA80) were recovered
 * from the binary's .rdata.  Field accesses typed as GObject-array artifacts
 * map to the named TwcVideoConvert members at the same offsets.  Functions
 * are __cdecl (dropped).  Debug log calls keep the raw level constants.
 * =========================================================================== */

#include <stdio.h>       /* sscanf */
#include <string.h>      /* strcmp */
#include <glib.h>
#include <gst/gst.h>
#include <gst/video/video.h>
#include <windows.h>     /* QueryPerformanceCounter/Frequency, LARGE_INTEGER */
#include <tmmintrin.h>   /* SSSE3 (_mm_shuffle_epi8) */
#include <pmmintrin.h>   /* SSE3  (_mm_hadd_epi16) */
#include <smmintrin.h>   /* SSE4.1 (_mm_mullo_epi32 not used here; pack/use) */
#include "TwcVideoConvert.h"

#define GST_CAT_DEFAULT videoconvert_debug

/* Shared debug category ("twcvideoconvert"). */
static GstDebugCategory *videoconvert_debug;
/* "colorspace" meta API quark (set in plugin_init). */
static GQuark colorspace_quark;
/* Parent class pointer (G_DEFINE_TYPE). IDA: parent_class_12. */
static gpointer twc_video_convert_parent_class;
/* Registered GType. IDA: g_define_type_id__volatile_48520. */
static volatile gsize g_define_type_id__volatile;
/* Performance-counter frequency (lazily queried). IDA: ticksPerSec_2. */
static LARGE_INTEGER ticksPerSec;

/* GEnumValue table for the "chroma-type" enum (IDA: enum_values_48624;
 * registered as "TwcVidoeConvert_chroma_type"), .rdata 0x49fa20, read from
 * the exe. */
static const GEnumValue enum_values_48624[3] = {
  { 0, "601/0..255", "sd" },
  { 1, "709/0..255", "hd" },
  { 0, NULL, NULL }
};

/* SSSE3/SSE3 SIMD constants (IDA labels; contents recovered from the
 * binary's .rdata):
 *   xmmword_49FA50: 40 40 40 40  19 45 42 3C  70 B6 DA 00  EE A2 70 00
 *   xmmword_49FA60: 40 40 40 40  10 4E 2F 4F  70 A9 E6 00  F6 9A 70 00
 *     -> _mm_maddubs_epi16 coefficient sets (chroma_type != 1 uses 49FA50,
 *        chroma_type == 1 uses 49FA60).
 *   xmmword_49FA70: 03 03 03 03  02 01 00 01  02 01 00 01  02 01 00 01
 *     -> _mm_shuffle_epi8 byte selection per pixel.
 *   xmmword_49FA80: 00 00 80 10  80 80 80 80  00 00 80 10  80 80 80 80
 *     -> per-lane rounding constants added before the >>8. */
static const unsigned char xmmword_49FA50[16] __attribute__((aligned(16))) = {
    0x40, 0x40, 0x40, 0x40, 0x19, 0x45, 0x42, 0x3C,
    0x70, 0xB6, 0xDA, 0x00, 0xEE, 0xA2, 0x70, 0x00
};
static const unsigned char xmmword_49FA60[16] __attribute__((aligned(16))) = {
    0x40, 0x40, 0x40, 0x40, 0x10, 0x4E, 0x2F, 0x4F,
    0x70, 0xA9, 0xE6, 0x00, 0xF6, 0x9A, 0x70, 0x00
};
static const unsigned char xmmword_49FA70[16] __attribute__((aligned(16))) = {
    0x03, 0x03, 0x03, 0x03, 0x02, 0x01, 0x00, 0x01,
    0x02, 0x01, 0x00, 0x01, 0x02, 0x01, 0x00, 0x01
};
static const unsigned char xmmword_49FA80[16] __attribute__((aligned(16))) = {
    0x00, 0x00, 0x80, 0x10, 0x80, 0x80, 0x80, 0x80,
    0x00, 0x00, 0x80, 0x10, 0x80, 0x80, 0x80, 0x80
};

/* Static pad templates (file-scope data; caps strings not recovered).
 * IDA labels: twc_video_convert_src_template, twc_video_convert_sink_template. */
/* twc_video_convert_src_template (TwcVideoConvert.c:26, .data 0x48db00) */
static GstStaticPadTemplate twc_video_convert_src_template = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/x-raw, format = (string) AYUV"));
/* twc_video_convert_sink_template (TwcVideoConvert.c:35, .data 0x48db40) */
static GstStaticPadTemplate twc_video_convert_sink_template = GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/x-raw, format = (string) RGBA"));

/* CU-local declarations (DWARF decl lines). */
static void twc_video_convert_class_intern_init(gpointer klass);   /* .c:59 */
static void twc_video_convert_class_init(TwcVideoConvertClass *klass); /* .c:307 */
static gboolean twc_video_convert_filter_meta(GstBaseTransform *trans,
                                              GstQuery *query, GType api,
                                              const GstStructure *params); /* .c:176 */
static GstCaps *twc_video_convert_fixate_caps(GstBaseTransform *trans,
                                              GstPadDirection direction,
                                              GstCaps *caps,
                                              GstCaps *othercaps); /* .c:151 */
static GstCaps *twc_video_convert_transform_caps(GstBaseTransform *btrans,
                                                 GstPadDirection direction,
                                                 GstCaps *caps,
                                                 GstCaps *filter); /* .c:189 */
static gboolean twc_video_convert_transform_meta(GstBaseTransform *trans,
                                                 GstBuffer *outbuf,
                                                 GstMeta *meta,
                                                 GstBuffer *inbuf); /* .c:215 */
static gboolean twc_video_convert_set_info(GstVideoFilter *filter,
                                           GstCaps *incaps,
                                           GstVideoInfo *in_info,
                                           GstCaps *outcaps,
                                           GstVideoInfo *out_info); /* .c:236 */
static GstCaps *twc_video_convert_caps_remove_format_info(GstCaps *caps); /* .c:120 */
static void twc_video_convert_init(TwcVideoConvert *space);        /* .c:360 */
static void twc_video_convert_debug_cmd(TwcVideoConvert *self,
                                        const char *cmd_);         /* .c:368 */
static void twc_video_convert_set_property(GObject *object, guint property_id,
                                           const GValue *value,
                                           GParamSpec *pspec);     /* .c:399 */
static void twc_video_convert_get_property(GObject *object, guint property_id,
                                           GValue *value,
                                           GParamSpec *pspec);     /* .c:421 */
static GstFlowReturn twc_video_convert_transform_frame_ip(GstVideoFilter *filter,
                                                          GstVideoFrame *in_frame); /* .c:444 */
static void twc_video_convert_finalize(GObject *obj);              /* .c:276 */
static gboolean plugin_init(GstPlugin *plugin);                    /* .c:629 */
void twc_video_convert_install(void);                              /* .c:643 */

#define TWC_VIDEO_CONVERT(o) \
  (G_TYPE_CHECK_INSTANCE_CAST((o), twc_video_convert_get_type(), TwcVideoConvert))

/* ---------------------------------------------------------------------------
 * twc_video_convert_filter_meta  @ 0x445120 .. 0x445126
 * (src ../I2jGstLib/TwcVideoConvert.c:176)
 * GstBaseTransform filter_meta: accept every meta query (metas are filtered
 * later per-API in transform_meta).
 * --------------------------------------------------------------------------- */
static gboolean twc_video_convert_filter_meta(GstBaseTransform *trans, GstQuery *query,
                                       GType api, const GstStructure *params)
{
  return 1;
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_init  @ 0x445128 .. 0x445129
 * (src ../I2jGstLib/TwcVideoConvert.c:360)
 * Instance init: empty in the binary (zeroed instance fields suffice).
 * --------------------------------------------------------------------------- */
static void twc_video_convert_init(TwcVideoConvert *space)
{
  ;
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_class_intern_init  @ 0x44512c .. 0x445317
 * (src ../I2jGstLib/TwcVideoConvert.c:59)
 * G_DEFINE_TYPE class-intern hook; runs the class initializer (inlined in the
 * binary, restored below).
 * --------------------------------------------------------------------------- */
static void twc_video_convert_class_intern_init(gpointer klass)
{
  twc_video_convert_parent_class = g_type_class_peek_parent(klass);
  twc_video_convert_class_init((TwcVideoConvertClass *)klass);
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_class_init  (src ../I2jGstLib/TwcVideoConvert.c:307)
 * INFER: static class initializer, inlined into
 * twc_video_convert_class_intern_init in the binary; body re-expanded from
 * that site.  Property/pad/vfunc inventory: see file header.  (The enum is
 * registered under the misspelled name "TwcVidoeConvert_chroma_type" as in
 * the binary.)
 * --------------------------------------------------------------------------- */
static void twc_video_convert_class_init(TwcVideoConvertClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS(klass);
  GstElementClass *element_class = GST_ELEMENT_CLASS(klass);
  GstBaseTransformClass *btrans_class = GST_BASE_TRANSFORM_CLASS(klass);
  GstVideoFilterClass *vfilter_class = GST_VIDEO_FILTER_CLASS(klass);
  GType chroma_type_enum;

  gobject_class->set_property = twc_video_convert_set_property;   /* +12 */
  gobject_class->get_property = twc_video_convert_get_property;   /* +16 */
  /* property id 1 "chroma-type" (enum, default 0, flags 227) */
  chroma_type_enum = g_enum_register_static("TwcVidoeConvert_chroma_type",
                                            &enum_values_48624[0]);
  g_object_class_install_property(klass, 1,
      g_param_spec_enum("chroma-type", "Chroma Standard", "Chroma Standard",
                        chroma_type_enum, 0, 227));
  /* property id 2 "debug-str" (string, default "", flags 2 == WRITABLE) */
  g_object_class_install_property(klass, 2,
      g_param_spec_string("debug-str", "debug-str", "debug command", "", 2));
  gobject_class->finalize = twc_video_convert_finalize;            /* +24 */
  gst_element_class_add_pad_template(element_class,
      gst_static_pad_template_get(&twc_video_convert_src_template));
  gst_element_class_add_pad_template(element_class,
      gst_static_pad_template_get(&twc_video_convert_sink_template));
  gst_element_class_set_static_metadata(element_class,
      "Colorspace converter",
      "Filter/Converter/Video",
      "Converts video from one colorspace to another",
      "Michael Rubinstein <mrubinstein@weather.com>");
  btrans_class->transform_caps =
      GST_DEBUG_FUNCPTR(twc_video_convert_transform_caps);         /* +256 */
  btrans_class->fixate_caps =
      GST_DEBUG_FUNCPTR(twc_video_convert_fixate_caps);            /* +260 */
  btrans_class->filter_meta =
      GST_DEBUG_FUNCPTR(twc_video_convert_filter_meta);            /* +280 */
  btrans_class->transform_meta =
      GST_DEBUG_FUNCPTR(twc_video_convert_transform_meta);         /* +320 */
  btrans_class->passthrough_on_same_caps = 1;                      /* +248 */
  vfilter_class->set_info =
      GST_DEBUG_FUNCPTR(twc_video_convert_set_info);               /* +416 */
  vfilter_class->transform_frame_ip =
      GST_DEBUG_FUNCPTR(twc_video_convert_transform_frame_ip);     /* +424 */
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_set_info  @ 0x445318 .. 0x44541d
 * (src ../I2jGstLib/TwcVideoConvert.c:236)
 * GstVideoFilter set_info: accept only geometry-preserving conversions
 * (width/height/fps/PAR/interlace must match; only the colorspace may
 * change), cache the pixel count and log the negotiated formats.
 * --------------------------------------------------------------------------- */
static gboolean twc_video_convert_set_info(GstVideoFilter *filter, GstCaps *incaps,
                                    GstVideoInfo *in_info, GstCaps *outcaps,
                                    GstVideoInfo *out_info)
{
  TwcVideoConvert *self = TWC_VIDEO_CONVERT(filter);
  gint width = in_info->width;

  if ( width == out_info->width
    && in_info->height == out_info->height
    && in_info->fps_n == out_info->fps_n
    && in_info->fps_d == out_info->fps_d
    && in_info->par_n == out_info->par_n
    && in_info->par_d == out_info->par_d
    && in_info->interlace_mode == out_info->interlace_mode )
  {
    gst_debug_log(videoconvert_debug, 5,
                  "../I2jGstLib/TwcVideoConvert.c", "twc_video_convert_set_info",
                  258, NULL, "reconfigured %d %d",
                  in_info->finfo->format, out_info->finfo->format);
    self->num_pixels = in_info->height * width;
    return 1;
  }
  gst_debug_log(videoconvert_debug, 1,
                "../I2jGstLib/TwcVideoConvert.c", "twc_video_convert_set_info",
                267, filter, "input and output formats do not match");
  return 0;
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_transform_meta  @ 0x445420 .. 0x445449
 * (src ../I2jGstLib/TwcVideoConvert.c:215)
 * Copy every meta EXCEPT those of the "colorspace" meta API (their cached
 * conversions would be stale after our pixel rewrite).
 * --------------------------------------------------------------------------- */
static gboolean twc_video_convert_transform_meta(GstBaseTransform *trans,
                                          GstBuffer *outbuf, GstMeta *meta,
                                          GstBuffer *inbuf)
{
  return gst_meta_api_type_has_tag(meta->info->api, colorspace_quark) == 0;
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_fixate_caps  @ 0x44544c .. 0x4454ec
 * (src ../I2jGstLib/TwcVideoConvert.c:151)
 * Fixate by intersecting the peer caps into ours first; if that yields
 * nothing, fall back to fixating the original candidates.  (Raw passes extra
 * arguments to gst_caps_fixate -- a decompiler artifact; it is a 1-arg
 * function.  Raw gst_mini_object_unref == gst_caps_unref.)
 * --------------------------------------------------------------------------- */
static GstCaps *twc_video_convert_fixate_caps(GstBaseTransform *trans,
                                       GstPadDirection direction,
                                       GstCaps *caps, GstCaps *othercaps)
{
  GstCaps *fixed;

  gst_debug_log(videoconvert_debug, 5,
                "../I2jGstLib/TwcVideoConvert.c",
                "twc_video_convert_fixate_caps", 156, trans,
                "fixating caps %p", othercaps);
  fixed = gst_caps_intersect(othercaps, caps);
  if ( gst_caps_is_empty(fixed) != 0 )
  {
    gst_caps_unref(fixed);
    return gst_caps_fixate(othercaps);
  }
  gst_caps_unref(othercaps);
  return gst_caps_fixate(fixed);
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_caps_remove_format_info  (src ../I2jGstLib/TwcVideoConvert.c:120)
 * INFER: static helper, inlined into twc_video_convert_transform_caps in the
 * binary; body re-expanded from that site.  Copy the caps structures without
 * their per-pixel-layout fields ("format", "colorimetry", "chroma-site"),
 * skipping duplicates.
 * --------------------------------------------------------------------------- */
static GstCaps *twc_video_convert_caps_remove_format_info(GstCaps *caps)
{
  GstCaps *ret = gst_caps_new_empty();
  gint size = gst_caps_get_size(caps);
  gint i;

  for ( i = 0; i < size; ++i )
  {
    GstStructure *s = gst_caps_get_structure(caps, i);
    if ( i == 0 || gst_caps_is_subset_structure(ret, s) == 0 )
    {
      GstStructure *sc = gst_structure_copy(s);
      gst_structure_remove_fields(sc, "format", "colorimetry", "chroma-site",
                                  NULL);
      gst_caps_append_structure(ret, sc);
    }
  }
  return ret;
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_transform_caps  @ 0x4454ec .. 0x4455fb
 * (src ../I2jGstLib/TwcVideoConvert.c:189)
 * The converter preserves everything except the pixel layout fields, so the
 * transformed caps are the input caps minus "format"/"colorimetry"/
 * "chroma-site" (optionally intersected with the caller's filter).
 * --------------------------------------------------------------------------- */
static GstCaps *twc_video_convert_transform_caps(GstBaseTransform *btrans,
                                          GstPadDirection direction,
                                          GstCaps *caps, GstCaps *filter)
{
  GstCaps *result;

  result = twc_video_convert_caps_remove_format_info(caps);
  if ( filter != NULL )
  {
    GstCaps *tmp = gst_caps_intersect_full(filter, result,
                                           GST_CAPS_INTERSECT_FIRST);
    gst_caps_unref(result);
    result = tmp;
  }
  gst_debug_log(videoconvert_debug, 5,
                "../I2jGstLib/TwcVideoConvert.c",
                "twc_video_convert_transform_caps", 207, btrans,
                "transformed %p into %p", caps, result);
  return result;
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_transform_frame_ip  @ 0x4455fc .. 0x4458f1
 * (src ../I2jGstLib/TwcVideoConvert.c:444)
 * The pixel kernel (transform in place): 4 pixels per SSE iteration over
 * num_pixels, coefficient set chosen by chroma_type (0/other -> SD mask
 * xmmword_49FA50, 1 -> HD mask xmmword_49FA60).  Wrapped in
 * QueryPerformanceCounter timing that feeds the 30-frame CPU log.  If the
 * "dp x y" pixel probe is armed, the (x,y) pixel's RGBA before and A,Y,U,V
 * after the conversion are printed once.
 * --------------------------------------------------------------------------- */
static GstFlowReturn twc_video_convert_transform_frame_ip(GstVideoFilter *filter,
                                                   GstVideoFrame *in_frame)
{
  TwcVideoConvert *self = TWC_VIDEO_CONVERT(filter);
  __m128i coeffs, shuf, rnd;
  __m128i *px;
  guint32 *rgba = (guint32 *)in_frame->map[0].data;
  gint i;
  LARGE_INTEGER t0, t1;
  gint64 us;

  QueryPerformanceCounter(&t0);
  if ( self->dp_queued != 0 )
    self->dp_in = rgba[self->dp_x + in_frame->info.width * self->dp_y];

  coeffs = _mm_load_si128((const __m128i *)
              (self->chroma_type == 1 ? xmmword_49FA60 : xmmword_49FA50));
  shuf = _mm_load_si128((const __m128i *)xmmword_49FA70);
  rnd = _mm_load_si128((const __m128i *)xmmword_49FA80);
  for ( i = 0, px = (__m128i *)rgba; i < self->num_pixels; i += 4, ++px )
  {
    /* 4 packed pixels -> weighted byte sums (maddubs) over the shuffled
     * channels, horizontal pair sums (hadd), rounding add + >>8, packed
     * back to 8-bit lanes. */
    __m128i v = _mm_loadu_si128(px);
    __m128i a = _mm_maddubs_epi16(_mm_shuffle_epi8(v, shuf), coeffs);
    __m128i v1 = _mm_srli_si128(v, 4);
    __m128i b = _mm_maddubs_epi16(_mm_shuffle_epi8(v1, shuf), coeffs);
    __m128i lo = _mm_srli_epi16(_mm_add_epi16(_mm_hadd_epi16(a, b), rnd), 8u);
    __m128i v2 = _mm_srli_si128(v1, 4);
    __m128i c = _mm_maddubs_epi16(_mm_shuffle_epi8(v2, shuf), coeffs);
    __m128i d = _mm_maddubs_epi16(_mm_shuffle_epi8(_mm_srli_si128(v2, 4), shuf),
                                  coeffs);
    __m128i hi = _mm_srli_epi16(_mm_add_epi16(_mm_hadd_epi16(c, d), rnd), 8u);
    *px = _mm_packus_epi16(lo, hi);
  }

  QueryPerformanceCounter(&t1);
  if ( ticksPerSec.QuadPart == 0 )
    QueryPerformanceFrequency(&ticksPerSec);
  us = 1000000 * (t1.QuadPart - t0.QuadPart) / ticksPerSec.QuadPart;
  self->cpu_uspf += us;
  self->cpu_last_frame = (gint)us;
  self->cpu_log_cnt += 1;
  if ( self->cpu_log_cnt > 29 )
  {
    gint64 window_us = self->cpu_uspf - self->cpu_last;

    if ( videoconvert_debug->threshold > 3 )
      g_printerr("VideoConvert CPU: %5.3f ms/frame, %5.3f%%\n",
                 (double)window_us / 30.0 / 1000.0,
                 (double)window_us * 100.0 / 1000000.0);
    self->cpu_last = self->cpu_uspf;
    self->cpu_log_cnt = 0;
  }
  if ( self->dp_queued != 0 )
  {
    guint32 in_px = self->dp_in;
    guint32 out_px = rgba[self->dp_x + in_frame->info.width * self->dp_y];

    self->dp_queued = 0;
    g_printerr("vc: x=%d, y=%d rgba(%d,%d,%d %d) => yuva(%d,%d,%d %d)\n",
               self->dp_x, self->dp_y,
               (unsigned)(guint8)in_px, (unsigned)((in_px >> 8) & 0xFF),
               (unsigned)((in_px >> 16) & 0xFF), (unsigned)(in_px >> 24),
               (unsigned)((out_px >> 8) & 0xFF),
               (unsigned)((out_px >> 16) & 0xFF),
               (unsigned)(out_px >> 24),
               (unsigned)(guint8)out_px);
  }
  return GST_FLOW_OK;
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_debug_cmd  (src ../I2jGstLib/TwcVideoConvert.c:368)
 * INFER: static helper, inlined into twc_video_convert_set_property's
 * "debug-str" path in the binary; body re-expanded from that site.  Parse the
 * first word of `cmd_' (splitting the spaces into NULs exactly as the raw
 * LABEL_15 loop does) and execute:
 *   "dump"     -- print cpu_last_frame in ms;
 *   "dp x y"   -- arm the one-shot pixel probe.
 * --------------------------------------------------------------------------- */
static void twc_video_convert_debug_cmd(TwcVideoConvert *self,
                                        const char *cmd_)
{
  char *str = (char *)g_strdup(cmd_);
  char *args = str;

  if ( *args != 0 )
  {
    if ( *args == ' ' )
    {
      do
      {
        /* raw LABEL_15: split/collapse the space run */
        *args++ = 0;
        if ( *args != ' ' )
          break;
        *args++ = 0;
      }
      while ( *args == ' ' );
    }
    else
    {
      while ( *++args != 0 )
      {
        if ( *args == ' ' )
          goto split_spaces;
      }
    }
    goto parsed;
split_spaces:
    do
    {
      *args++ = 0;
      if ( *args != ' ' )
        break;
      *args++ = 0;
    }
    while ( *args == ' ' );
  }
parsed:
  if ( strcmp(str, "dump") == 0 )
  {
    g_printerr("\ncpu_last_frame:     %f\n",
               (double)self->cpu_last_frame / 1000.0);
  }
  else if ( strcmp(str, "dp") == 0 )
  {
    sscanf(args, "%d %d", &self->dp_x, &self->dp_y);
    self->dp_queued = 1;
  }
  else
  {
    g_printerr("Unknown cmd\n");
  }
  g_free(str);
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_finalize  @ 0x4459dc .. 0x445a98
 * (src ../I2jGstLib/TwcVideoConvert.c:276)
 * Chain up the parent (GstVideoFilter/GObject) finalize; nothing owned.
 * --------------------------------------------------------------------------- */
static void twc_video_convert_finalize(GObject *obj)
{
  G_OBJECT_CLASS(twc_video_convert_parent_class)->finalize(obj);
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_get_property  @ 0x445a98 .. 0x445bce
 * (src ../I2jGstLib/TwcVideoConvert.c:421)
 * Property read: id 1 "chroma-type" (enum value at +640); any other id is
 * invalid (raw g_log at line 431 == G_OBJECT_WARN_INVALID_PROPERTY_ID).
 * --------------------------------------------------------------------------- */
static void twc_video_convert_get_property(GObject *object, guint property_id,
                                           GValue *value, GParamSpec *pspec)
{
  TwcVideoConvert *self = TWC_VIDEO_CONVERT(object);

  if ( property_id == 1 )
  {
    g_value_set_enum(value, self->chroma_type);
    return;
  }
  G_OBJECT_WARN_INVALID_PROPERTY_ID(object, property_id, pspec);
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_set_property  @ 0x445bd0 .. 0x445e03
 * (src ../I2jGstLib/TwcVideoConvert.c:399)
 * Property write: id 1 "chroma-type" stores the enum value; id 2 "debug-str"
 * runs the debug command (twc_video_convert_debug_cmd, inlined in the raw
 * export); any other id is invalid (raw g_log at line 412).
 * --------------------------------------------------------------------------- */
static void twc_video_convert_set_property(GObject *object, guint property_id,
                                           const GValue *value,
                                           GParamSpec *pspec)
{
  TwcVideoConvert *self = TWC_VIDEO_CONVERT(object);

  if ( property_id == 1 )
  {
    self->chroma_type = g_value_get_enum(value);
    return;
  }
  if ( property_id == 2 )
  {
    twc_video_convert_debug_cmd(self, g_value_get_string(value));
    return;
  }
  G_OBJECT_WARN_INVALID_PROPERTY_ID(object, property_id, pspec);
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_get_type  @ 0x445e04 .. 0x445e8d
 * (src ../I2jGstLib/TwcVideoConvert.c:59)
 * G_DEFINE_TYPE expansion: TwcVideoConvert derives from GstVideoFilter
 * (class size 444, instance size 688).
 * --------------------------------------------------------------------------- */
GType twc_video_convert_get_type(void)
{
  if ( g_once_init_enter(&g_define_type_id__volatile) )
  {
    GType id;
    id = g_type_register_static_simple(
        gst_video_filter_get_type(),
        g_intern_static_string("TwcVideoConvert"),
        sizeof(TwcVideoConvertClass), twc_video_convert_class_intern_init,
        sizeof(TwcVideoConvert), twc_video_convert_init,
        0 /* GTypeFlags */);
    g_once_init_leave(&g_define_type_id__volatile, id);
  }
  return g_define_type_id__volatile;
}

/* ---------------------------------------------------------------------------
 * plugin_init  @ 0x4458f4 .. 0x4459dc
 * (src ../I2jGstLib/TwcVideoConvert.c:629)
 * Plugin init: create the debug category, register the "colorspace" meta
 * quark and the "twcvideoconvert" element factory (rank NONE).
 * (IDA label plugin_init_2.)
 * --------------------------------------------------------------------------- */
static gboolean plugin_init(GstPlugin *plugin)
{
  GST_DEBUG_CATEGORY_INIT(videoconvert_debug, "twcvideoconvert", 0,
                          "Colorspace Converter");
  colorspace_quark = g_quark_from_static_string("colorspace");
  return gst_element_register(plugin, "twcvideoconvert", 0 /* GST_RANK_NONE */,
                              twc_video_convert_get_type());
}

/* ---------------------------------------------------------------------------
 * twc_video_convert_install  @ 0x445e90 .. 0x445efb
 * (src ../I2jGstLib/TwcVideoConvert.c:643)
 * Register the static "twc_video_convert" plugin (0.0.1/LGPL/"Twc"/
 * "http://weather.com/"/"origin").  Called from TwcGstPlugIns_Install
 * (bit 0x2000).
 * --------------------------------------------------------------------------- */
void twc_video_convert_install(void)
{
  if ( gst_plugin_register_static(
         1, 0,
         "twc_video_convert",
         "Video (chroma) converter",
         plugin_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install twc_video_convert\n");
}
