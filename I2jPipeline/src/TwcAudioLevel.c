/* ===========================================================================
 * TwcAudioLevel.c -- "twcaudiolevel" audio gain element (GstBaseTransform).
 *
 * Purpose in the pipeline
 * -----------------------
 * Scales every sample of a raw-audio stream by the "gain" property, in place,
 * one GstBuffer at a time (transform_ip).  Three kernels are selected in
 * set_caps according to the negotiated format:
 *   S16LE -- Q16 fixed-point gain (65536 * gain), scalar prologue for 16-byte
 *            alignment, SSSE3/SSE4.1 kernel for 8 samples per vector, scalar
 *            tail;
 *   S32   -- Q32 fixed-point gain (int64 multiply, >> 32);
 *   F32   -- float gain, SSE 4-float kernel + scalar prologue/tail.
 *
 * GStreamer contract (element inventory)
 * --------------------------------------
 * Factory "twcaudiolevel" (rank NONE); plugin "twcaudiolevel" 0.0.1/LGPL/
 * "Twc"/"http://weather.com/"/"origin"; metadata "Stereo positioning" /
 * "Filter/Effect/Audio" / "Adjust audio levels" /
 * "Michael Rubinstein <Michael.Rubinstein@weather.com>".
 * Property id 1: "gain" ("Gain", "Multiply each audio channel by this
 * number") -- float, min 0.0, max 10000.0, default 1.0, flags
 * G_PARAM_READWRITE|G_PARAM_STATIC_STRINGS (227).
 * Pads: static sink/src templates (caps data symbols not recovered).
 * VFuncs: get_unit_size (+292), set_caps (+268), transform_ip (+332),
 * set_property (+12), get_property (+16).  All vfunc installs use
 * GST_DEBUG_FUNCPTR (raw _gst_debug_register_funcptr calls).
 *
 * Key data structures
 * -------------------
 * TwcAudioLevel / TwcAudioLevelClass (include/TwcAudioLevel.h).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcAudioLevel.c (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcAudioLevel.c (Hex-Rays 9.4 export)
 * G_DEFINE_TYPE_WITH_CODE boilerplate: type registration is inlined into
 * every twc_audio_level_get_type() caller; the static
 * twc_audio_level_class_init (DWARF decl ../I2jGstLib/TwcAudioLevel.c:85) is
 * inlined into twc_audio_level_class_intern_init (both restored, INFER: macro
 * reconstruction).  The two 16-byte SSSE3 shuffle constants (IDA labels
 * xmmword_4A3380 / xmmword_4A3390) were recovered from the binary's .rdata
 * (VAs 0x4A3380/0x4A3390).  The kernels use SSE4.1 (_mm_mullo_epi32,
 * _mm_cvtepi16_epi32) + SSSE3 (_mm_shuffle_epi8): build with -msse4.1.
 * Functions are __cdecl (dropped); bogus Hex-Rays casts dropped.
 * The debug log calls keep the raw level constants (5 and 1) verbatim.
 * =========================================================================== */

#include <glib.h>
#include <gst/gst.h>
#include <gst/base/gstbasetransform.h>
#include <gst/audio/audio.h>
#include <tmmintrin.h>    /* SSSE3 */
#include <smmintrin.h>    /* SSE4.1 */
#include "TwcAudioLevel.h"

#define GST_CAT_DEFAULT twc_audio_level_debug

/* Shared debug category (GST_DEBUG_CATEGORY_INIT expansion). */
static GstDebugCategory *twc_audio_level_debug;

/* Parent class pointer (G_DEFINE_TYPE). */
static gpointer twc_audio_level_parent_class;
/* Registered GType (G_DEFINE_TYPE). IDA: g_define_type_id__volatile_16481. */
static volatile gsize g_define_type_id__volatile;

/* SSSE3 shuffle constants (IDA data labels; original identifiers not in
 * DWARF).  Contents recovered from the shipped binary:
 *   xmmword_4A3380 (.rdata 0x4A3380): 00 01 04 05 08 09 0C 0D 80 x8
 *   xmmword_4A3390 (.rdata 0x4A3390): 80 x8  00 01 04 05 08 09 0C 0D
 * Each mask packs the low 16 bits of four 32-bit lanes (bytes 0,1 of each
 * 4-byte group) into one half-register; 0x80 zeroes the other bytes. */
static const unsigned char xmmword_4A3380[16] __attribute__((aligned(16))) = {
    0x00, 0x01, 0x04, 0x05, 0x08, 0x09, 0x0C, 0x0D,
    0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80
};
static const unsigned char xmmword_4A3390[16] __attribute__((aligned(16))) = {
    0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
    0x00, 0x01, 0x04, 0x05, 0x08, 0x09, 0x0C, 0x0D
};

/* Static pad templates (file-scope data; caps strings not recovered from the
 * binary).  IDA labels: src_template_0, sink_template_0. */
/* src_template (TwcAudioLevel.c:45, .data 0x48dd20) */
static GstStaticPadTemplate src_template_0 = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("audio/x-raw, format = (string) { F32LE, S32LE, S16LE}, rate = (int) [ 1, MAX ], channels = (int) [ 1, 32], layout = (string) interleaved"));
/* sink_template (TwcAudioLevel.c:29, .data 0x48dd60) */
static GstStaticPadTemplate sink_template_0 = GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("audio/x-raw, format = (string) { F32LE, S32LE, S16LE}, rate = (int) [ 1, MAX ], channels = (int) [ 1, 32], layout = (string) interleaved"));

/* CU-local declarations (DWARF decl lines). */
static void twc_audio_level_class_intern_init(gpointer klass);   /* .c:63 */
static void twc_audio_level_class_init(TwcAudioLevelClass *klass); /* .c:85 */
static void twc_audio_level_init(TwcAudioLevel *filter);         /* .c:127 */
static void twc_audio_level_set_property(GObject *object, guint prop_id,
                                         const GValue *value,
                                         GParamSpec *pspec);     /* .c:141 */
static void twc_audio_level_get_property(GObject *object, guint prop_id,
                                         GValue *value,
                                         GParamSpec *pspec);     /* .c:162 */
static gboolean twc_audio_level_get_unit_size(GstBaseTransform *base,
                                              GstCaps *caps,
                                              gsize *size);      /* .c:183 */
static gboolean twc_audio_level_set_caps(GstBaseTransform *base,
                                         GstCaps *incaps,
                                         GstCaps *outcaps);      /* .c:202 */
static GstFlowReturn twc_audio_level_transform(GstBaseTransform *base,
                                               GstBuffer *buf);  /* .c:249 */
static void twc_audio_level_transform_i16(TwcAudioLevel *self, guint8 *data_,
                                          guint num_samples);    /* .c:271 */
static void twc_audio_level_transform_i32(TwcAudioLevel *self, guint8 *data_,
                                          guint num_samples);    /* .c:291 */
static void twc_audio_level_transform_f32(TwcAudioLevel *self, guint8 *data_,
                                          guint num_samples);    /* .c:311 */
static gboolean twc_audio_level_plugin_init(GstPlugin *plugin);  /* .c:332 */
void twc_audio_level_install(void);                              /* .c:341 */

#define TWC_AUDIO_LEVEL(o) \
  (G_TYPE_CHECK_INSTANCE_CAST((o), twc_audio_level_get_type(), TwcAudioLevel))

/* ---------------------------------------------------------------------------
 * twc_audio_level_transform_i16  @ 0x45a414 .. 0x45a546
 * (src ../I2jGstLib/TwcAudioLevel.c:271)
 * S16 kernel: scale each sample by the Q16 gain ((gain_q16 * s) >> 16).
 * Scalar prologue aligns data_ to 16 bytes (up to 7 samples), SSE4.1/SSSE3
 * kernel processes 8 samples per iteration (widened to 2x4 i32, multiplied,
 * shifted and packed back with the shuffle constants above), scalar tail
 * finishes the buffer.
 * --------------------------------------------------------------------------- */
static void twc_audio_level_transform_i16(TwcAudioLevel *self, guint8 *data_,
                                          guint num_samples)
{
  unsigned int gain_q16;        /* raw v3 */
  guint head;                   /* raw v4: prologue samples */
  guint i;
  guint nblk;                   /* raw v13: 8-sample blocks */
  guint nblk_samples;           /* raw v15 */
  guint rest;                   /* raw v14 */
  __m128i gvec;                 /* raw v6 */
  const __m128i *src;           /* raw v7 */
  __m128i *dst;                 /* raw v8 */
  __m128i shuf_lo;              /* raw si128 */
  __m128i shuf_hi;              /* raw v11 */
  __m128i chunk;                /* raw v12 */
  guint k;

  gain_q16 = (int)(65536.0 * self->gain);
  if ( num_samples == 0 )
    return;
  head = -(((unsigned)data_ & 0xF) >> 1) & 7;   /* i16s until 16B aligned */
  if ( head > num_samples )
    head = num_samples;
  if ( num_samples <= 8 )
  {
    head = num_samples;
  }
  else if ( head == 0 )
  {
    i = 0;
    goto vector_setup;          /* raw LABEL_9 */
  }
  for ( i = 0; i < head; ++i )
    *(guint16 *)&data_[2 * i] = (gain_q16 * *(gint16 *)&data_[2 * i]) >> 16;
  if ( num_samples == head )
    return;
vector_setup:
  rest = num_samples - head;
  nblk = rest >> 3;             /* 8 samples per SSE block */
  nblk_samples = 8 * nblk;
  if ( nblk_samples != 0 )
  {
    gvec = _mm_shuffle_epi32(_mm_cvtsi32_si128(gain_q16), 0);
    src = (const __m128i *)&data_[2 * head];
    dst = (__m128i *)src;
    shuf_lo = _mm_load_si128((const __m128i *)xmmword_4A3380);
    shuf_hi = _mm_load_si128((const __m128i *)xmmword_4A3390);
    for ( k = 0; k < nblk; ++k )
    {
      chunk = _mm_load_si128(src);
      *dst = _mm_or_si128(
          _mm_shuffle_epi8(           /* high 4 samples -> high half */
              _mm_srai_epi32(
                  _mm_mullo_epi32(_mm_cvtepi16_epi32(_mm_srli_si128(chunk, 8)),
                                  gvec),
                  0x10u),
              shuf_hi),
          _mm_shuffle_epi8(           /* low 4 samples -> low half */
              _mm_srai_epi32(
                  _mm_mullo_epi32(_mm_cvtepi16_epi32(chunk), gvec), 0x10u),
              shuf_lo));
      ++src;
      ++dst;
    }
    i += nblk_samples;
    if ( rest == nblk_samples )
      return;
  }
  /* scalar tail (raw LABEL_19) */
  for ( ; i < num_samples; ++i )
    *(guint16 *)&data_[2 * i] = (gain_q16 * *(gint16 *)&data_[2 * i]) >> 16;
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_transform_i32  @ 0x45a548 .. 0x45a5ac
 * (src ../I2jGstLib/TwcAudioLevel.c:291)
 * S32 kernel: (s32 * (int64)gain_q32) >> 32.  The scaling constant is
 * 4294967300.0 (== 2^32 + 4) exactly as in the decompilation (INFER: Q32
 * scaling with a rounding nudge, or a typo for 2^32 -- kept verbatim).
 * --------------------------------------------------------------------------- */
static void twc_audio_level_transform_i32(TwcAudioLevel *self, guint8 *data_,
                                          guint num_samples)
{
  long long gain_q32;           /* raw v3 */
  guint8 *p;

  gain_q32 = (long long)(4294967300.0 * self->gain);
  if ( num_samples == 0 )
    return;
  p = data_;
  do
  {
    *(guint32 *)p = (unsigned long long)(*(int *)p * gain_q32) >> 32;
    p += 4;
  }
  while ( p != &data_[4 * num_samples] );
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_transform_f32  @ 0x45a5ac .. 0x45a687
 * (src ../I2jGstLib/TwcAudioLevel.c:311)
 * F32 kernel: float multiply with an SSE kernel for 4 samples per iteration
 * plus scalar prologue/tail (mirrors the S16 kernel's structure).
 * --------------------------------------------------------------------------- */
static void twc_audio_level_transform_f32(TwcAudioLevel *self, guint8 *data_,
                                          guint num_samples)
{
  double gain = self->gain;
  guint head;                   /* raw v4 */
  guint i;
  guint nblk;                   /* raw v6 */
  guint nblk_samples;           /* raw v13 */
  guint rest;                   /* raw v12 */
  __m128 gvec;                  /* raw v7 */
  __m128 *src;                  /* raw v8 */
  __m128 *dst;                  /* raw v9 */
  guint k;

  if ( num_samples == 0 )
    return;
  head = -(((unsigned)data_ & 0xF) >> 2) & 3;   /* f32s until 16B aligned */
  if ( head > num_samples )
    head = num_samples;
  if ( num_samples <= 4 )
  {
    head = num_samples;
  }
  else if ( head == 0 )
  {
    i = 0;
    goto vector_setup;          /* raw LABEL_9 */
  }
  for ( i = 0; i < head; ++i )
    *(float *)&data_[4 * i] = *(float *)&data_[4 * i] * gain;
  if ( num_samples == head )
    return;
vector_setup:
  rest = num_samples - head;
  nblk = rest >> 2;             /* 4 samples per SSE block */
  nblk_samples = 4 * nblk;
  if ( nblk_samples != 0 )
  {
    /* INFER: raw splatted the gain float across 4 lanes via
     * _mm_shuffle_ps((__m128)gain_bits, ...); _mm_set1_ps is identical. */
    gvec = _mm_set1_ps((float)gain);
    src = (__m128 *)&data_[4 * head];
    dst = src;
    for ( k = 0; k < nblk; ++k )
    {
      *dst = _mm_mul_ps(*src, gvec);
      ++src;
      ++dst;
    }
    i += nblk_samples;
    if ( rest == nblk_samples )
      return;
  }
  /* scalar tail (raw LABEL_22) */
  for ( ; i < num_samples; ++i )
    *(float *)&data_[4 * i] = *(float *)&data_[4 * i] * gain;
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_init  @ 0x45a688 .. 0x45a6b7
 * (src ../I2jGstLib/TwcAudioLevel.c:127)
 * Instance init: neutral gain 1.0, S16 kernel until set_caps decides.
 * --------------------------------------------------------------------------- */
static void twc_audio_level_init(TwcAudioLevel *filter)
{
  gst_audio_info_init(&filter->info);
  filter->gain = 1.0;
  filter->transform = twc_audio_level_transform_i16;
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_class_intern_init  @ 0x45a6b8 .. 0x45a84a
 * (src ../I2jGstLib/TwcAudioLevel.c:63)
 * G_DEFINE_TYPE class-intern hook; runs the class initializer (inlined in the
 * binary, restored below).
 * --------------------------------------------------------------------------- */
static void twc_audio_level_class_intern_init(gpointer klass)
{
  twc_audio_level_parent_class = g_type_class_peek_parent(klass);
  twc_audio_level_class_init((TwcAudioLevelClass *)klass);
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_class_init  (src ../I2jGstLib/TwcAudioLevel.c:85)
 * INFER: static class initializer, inlined into
 * twc_audio_level_class_intern_init in the binary; body re-expanded from that
 * site (property id 1 "gain", element metadata, sink/src templates, the three
 * base-transform vfuncs).  Property/pad inventories: see file header.
 * --------------------------------------------------------------------------- */
static void twc_audio_level_class_init(TwcAudioLevelClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS(klass);
  GstElementClass *element_class = GST_ELEMENT_CLASS(klass);
  GstBaseTransformClass *btrans_class = GST_BASE_TRANSFORM_CLASS(klass);

  GST_DEBUG_CATEGORY_INIT(twc_audio_level_debug, "twcaudiolevel", 0,
                          "audiolevel element");
  gobject_class->set_property = twc_audio_level_set_property;
  gobject_class->get_property = twc_audio_level_get_property;
  /* property id 1: "gain" -- float, min 0.0 (0x00000000),
   * max 10000.0 (0x461C4000), default 1.0 (0x3F800000),
   * flags 227 == G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS */
  g_object_class_install_property(klass, 1,
      g_param_spec_float("gain", "Gain",
                         "Multiply each audio channel by this number",
                         0.0f, 10000.0f, 1.0f, 227));
  gst_element_class_set_static_metadata(element_class,
      "Stereo positioning",
      "Filter/Effect/Audio",
      "Adjust audio levels",
      "Michael Rubinstein <Michael.Rubinstein@weather.com>");
  gst_element_class_add_pad_template(element_class,
      gst_static_pad_template_get(&src_template_0));
  gst_element_class_add_pad_template(element_class,
      gst_static_pad_template_get(&sink_template_0));
  btrans_class->get_unit_size =
      GST_DEBUG_FUNCPTR(twc_audio_level_get_unit_size);   /* slot +292 */
  btrans_class->set_caps =
      GST_DEBUG_FUNCPTR(twc_audio_level_set_caps);        /* slot +268 */
  btrans_class->transform_ip =
      GST_DEBUG_FUNCPTR(twc_audio_level_transform);       /* slot +332 */
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_get_unit_size  @ 0x45a84c .. 0x45a8c4
 * (src ../I2jGstLib/TwcAudioLevel.c:183)
 * GstBaseTransform get_unit_size: one unit == one interleaved audio frame;
 * size is GstAudioInfo.bpf (offset +20 in the 2015 GstAudioInfo layout:
 * finfo, flags, layout, rate, channels(+16), bpf(+20)).
 * The raw export shows a g_assert(size) at line 188 (its
 * g_assertion_message_expr failure path) followed by decompiler fall-through
 * noise into the next function; that noise is dropped here.
 * --------------------------------------------------------------------------- */
static gboolean twc_audio_level_get_unit_size(GstBaseTransform *base,
                                              GstCaps *caps, gsize *size)
{
  GstAudioInfo info;

  g_assert(size);                      /* raw line 188 */
  if ( gst_audio_info_from_caps(&info, caps) != 0 )
  {
    *size = info.bpf;
    return 1;
  }
  return 0;
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_plugin_init  @ 0x45a8c4 .. 0x45a970
 * (src ../I2jGstLib/TwcAudioLevel.c:332)
 * Plugin init: register the "twcaudiolevel" element factory (rank NONE).
 * --------------------------------------------------------------------------- */
static gboolean twc_audio_level_plugin_init(GstPlugin *plugin)
{
  return gst_element_register(plugin, "twcaudiolevel", 0 /* GST_RANK_NONE */,
                              twc_audio_level_get_type());
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_transform  @ 0x45a970 .. 0x45aa64
 * (src ../I2jGstLib/TwcAudioLevel.c:249)
 * GstBaseTransform transform_ip: map the buffer read/write and run the
 * selected kernel over num_samples = map.size / (depth/8) samples.
 * --------------------------------------------------------------------------- */
static GstFlowReturn twc_audio_level_transform(GstBaseTransform *base,
                                               GstBuffer *buf)
{
  TwcAudioLevel *self = TWC_AUDIO_LEVEL(base);
  GstMapInfo map;

  gst_buffer_map(buf, &map, 3 /* GST_MAP_READ | GST_MAP_WRITE */);
  self->transform(self, map.data,
                  map.size / (self->info.finfo->depth >> 3));
  gst_buffer_unmap(buf, &map);
  return GST_FLOW_OK;
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_set_caps  @ 0x45aa64 .. 0x45ac7c
 * (src ../I2jGstLib/TwcAudioLevel.c:202)
 * Pick the kernel from the negotiated input format: float -> f32; width 16
 * -> i16; width 32 -> i32; anything else logs "Bad sample format" but still
 * accepts.  Invalid caps are rejected.  Debug calls keep the raw level
 * constants (5 = the GST_DEBUG level of this build, 1 = its "none" level).
 * --------------------------------------------------------------------------- */
static gboolean twc_audio_level_set_caps(GstBaseTransform *base,
                                         GstCaps *incaps, GstCaps *outcaps)
{
  TwcAudioLevel *self = TWC_AUDIO_LEVEL(base);
  gboolean result;

  if ( gst_audio_info_from_caps(&self->info, incaps) == 0 )
  {
    /* raw expansion wrapped this in `if (GST_LEVEL_DEBUG <= _gst_debug_min)`; the
     * threshold check also happens inside gst_debug_log. */
    gst_debug_log(twc_audio_level_debug, 5,
                    "../I2jGstLib/TwcAudioLevel.c", "twc_audio_level_set_caps",
                    240, NULL, "invalid caps");
    return 0;
  }
  gst_debug_log(twc_audio_level_debug, 5,
                "../I2jGstLib/TwcAudioLevel.c", "twc_audio_level_set_caps",
                212, NULL,
                "try to process %d input with %d channels",
                self->info.finfo->format, self->info.channels);
  if ( (self->info.finfo->flags & 2) != 0 )    /* GST_AUDIO_FORMAT_FLAG_FLOAT */
  {
    self->transform = twc_audio_level_transform_f32;
    return 1;
  }
  result = self->info.finfo->width;
  if ( result == 16 )
  {
    self->transform = twc_audio_level_transform_i16;
    return 1;
  }
  if ( result == 32 )
  {
    self->transform = twc_audio_level_transform_i32;
    return 1;
  }
  gst_debug_log(twc_audio_level_debug, 1,
                "../I2jGstLib/TwcAudioLevel.c", "twc_audio_level_set_caps",
                232, self, "Bad sample format");
  return 1;
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_get_property  @ 0x45ac7c .. 0x45adb2
 * (src ../I2jGstLib/TwcAudioLevel.c:162)
 * Property read: id 1 "gain"; any other id is invalid (raw g_log warning at
 * line 174 == G_OBJECT_WARN_INVALID_PROPERTY_ID).
 * --------------------------------------------------------------------------- */
static void twc_audio_level_get_property(GObject *object, guint prop_id,
                                         GValue *value, GParamSpec *pspec)
{
  TwcAudioLevel *self = TWC_AUDIO_LEVEL(object);

  if ( prop_id == 1 )
  {
    g_value_set_float(value, self->gain);
    return;
  }
  G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_set_property  @ 0x45adb4 .. 0x45aee8
 * (src ../I2jGstLib/TwcAudioLevel.c:141)
 * Property write: id 1 "gain"; any other id is invalid (raw g_log warning at
 * line 153 == G_OBJECT_WARN_INVALID_PROPERTY_ID).
 * --------------------------------------------------------------------------- */
static void twc_audio_level_set_property(GObject *object, guint prop_id,
                                         const GValue *value, GParamSpec *pspec)
{
  TwcAudioLevel *self = TWC_AUDIO_LEVEL(object);

  if ( prop_id == 1 )
  {
    self->gain = g_value_get_float(value);
    return;
  }
  G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_get_type  @ 0x45aee8 .. 0x45af71
 * (src ../I2jGstLib/TwcAudioLevel.c:63)
 * G_DEFINE_TYPE_WITH_CODE expansion: register TwcAudioLevel as a
 * GstBaseTransform subclass (class size 416, instance size 696).
 * --------------------------------------------------------------------------- */
GType twc_audio_level_get_type(void)
{
  if ( g_once_init_enter(&g_define_type_id__volatile) )
  {
    GType id;
    id = g_type_register_static_simple(
        gst_base_transform_get_type(),
        g_intern_static_string("TwcAudioLevel"),
        sizeof(TwcAudioLevelClass), twc_audio_level_class_intern_init,
        sizeof(TwcAudioLevel), twc_audio_level_init,
        0 /* GTypeFlags */);
    g_once_init_leave(&g_define_type_id__volatile, id);
  }
  return g_define_type_id__volatile;
}

/* ---------------------------------------------------------------------------
 * twc_audio_level_install  @ 0x45af74 .. 0x45afdf
 * (src ../I2jGstLib/TwcAudioLevel.c:341)
 * Register the static "twcaudiolevel" plugin (0.0.1/LGPL/"Twc"/
 * "http://weather.com/"/"origin").  Called from TwcGstPlugIns_Install
 * (bit 0x80000).  (The failure message's text is "Failed to install
 * twc_dby_end\n" in the binary -- a copy/paste artifact in the original.)
 * --------------------------------------------------------------------------- */
void twc_audio_level_install(void)
{
  if ( gst_plugin_register_static(
         1, 0,
         "twcaudiolevel",
         "Audio Level",
         twc_audio_level_plugin_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install twc_dby_end\n");
}
