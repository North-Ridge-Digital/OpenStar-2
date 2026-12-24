/* ===========================================================================
 * TwcDbyDec.c -- twcdbydec GStreamer element: Dolby Digital (AC-3) decoder with DRC modes and stereo downmix (GstAudioDecoder subclass over the DolbyDec SDK)
 * GStreamer element "twcdbydec" ("TwcDbyDec"): GstAudioDecoder subclass decoding
 * AC-3 ("DolbyDecoderPool" instance pool) through the Dolby decoder SDK
 * (TwcDolbyDecoderApi / dby_dec_api). Supports dynamic-range compression modes,
 * stereo downmix selection and error concealment; decoded PCM is copied out in
 * 2/6/N-channel x 16/32-bit variants (twc_dby_dec_copy_out_*).
 *
 * ELEMENT PROPERTIES (9; PROP_* ids from the file-local enum, DWARF; spec
 * names/nicks/defaults recovered from the g_param_spec_* calls):
 *     debug-str   (PROP_DEBUG_STR,   string)  blurb "debug command"
 *     drc-mode    (PROP_DRC_MODE,    enum)    "Dynamic Range Compression Mode"
 *     stereo-downmix (PROP_STEREO_DOWNMIX, enum) "Type of downmixing"
 *     drc-high    (PROP_DRC_HIGH,    uint 0..100, default 100)
 *                 "Dynamic range high factor in %"
 *     drc-low     (PROP_DRC_LOW,     uint 0..100, default 100)
 *                 "Dynamic range low factor in %"
 *     pcm-scale   (PROP_PCM_SCALE,   int -26..-20, default -20) "PCM Scale Factor"
 *     error-conceal-enable (PROP_ERROR_CONCEAL_ENABLE, boolean, default TRUE)
 *                 "Error Concealment Enable"
 *     error-conceal-max-repeats (PROP_ERROR_CONCEAL_MAX_REPEATS,
 *                 uint 0..(guint)-1, default 60) "Error concealment max repeats"
 *     fixed-stereo-enc (PROP_FIXED_STEREO_ENC, boolean, default FALSE)
 *
 * Runtime API folded into the decoder: twc_dby_dec_api_apply_dyn_params re-applies
 * the dynamic parameters (DRC/scale) to the SDK; twc_dby_dec_process_ac3_header
 * parses the AC-3 sync frame for rate/channels ("rate"/"channels" debug);
 * twc_dby_dec_find_compatible_downstream_format negotiates output caps.
 * SDK errors print "Set output param failed with %d", "Set process param failed
 * with %d", "processtimeslice error: %d", "add bytes failed with %d".
 *
 * Element lifecycle: twc_dby_dec_install() / twc_dby_dec_plugin_init register the
 * element ("twcdbydec"); start/stop manage the SDK instance pool; handle_frame
 * decodes one AC-3 frame per input buffer; pre_push stamps the output buffer.
 *
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jGstLib/TwcDbyDec.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/TwcDbyDec.c
 * ========================================================================= */

#include <glib.h>
#include <gst/gst.h>
#include <gst/audio/audio.h>
#include <gst/audio/gstaudiodecoder.h>
#include "TwcDbyDec.h"
/* CU line table: TwcA52b.h, TwcDbyDec.h, then
 * ../TwcDolbyDecoderApi/../DolbyDecSdk/include/{dlb_buffer,udc_api}.h, i.e.
 * the TwcDolbyDecoderApi wrapper header (types from the umbrella, see there). */
#include <TwcDolbyDecoderApi.h>
#include <math.h>          /* log10, pow */
#include "TwcA52b.h"       /* TwcA52b_ParseBsi / TwcA52b_DumpMeta (CU line table) */
#include "TwcGstUtil.h"    /* TwcGstUtil_GetProperty */

/* ---- file-scope objects (DWARF DW_TAG_variable) ----
 * Two DISTINCT GEnum lazy-registration caches + value tables (DWARF names the
 * pairs twice as enum_type/enum_values; IDA disambiguates enum_type_47604 /
 * enum_type_47609).  Table/struct contents below are recovered VERBATIM from
 * the PE image at the DW_OP_addr VAs (see scripts/dwarf_tables.py +
 * scripts/tables_generated.txt); declarations follow the DWARF types exactly
 * (fixed arrays, not pointers). */

static GType enum_type_47604;  /* DWARF TwcDbyDec.c:1537  VA 0x4d5520 (.bss) */
static const GEnumValue enum_values_47605[8] = {  /* DWARF :1539  VA 0x49f100 (.rdata) */
  { 0, "Custom mode (none)", "custom" },
  { 1, "2/0 Dolby Surround mode", "surround" },
  { 2, "Line out mode", "line" },
  { 3, "RF mode", "rf" },
  { 4, "Portable mode -8dB", "-8" },
  { 5, "Portable mode -11dB", "-11" },
  { 6, "Portable mode -14dB */", "-14" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_47609;  /* DWARF :1558  VA 0x4d5524 (.bss) */
static const GEnumValue enum_values_47610[4] = {  /* DWARF :1560  VA 0x49f1c0 (.rdata) */
  { 0, "Automatic", "auto" },
  { 1, "2/0 Dolby Surround compatible (Lt/Rt)", "LtRt" },
  { 2, "2/0 Stereo (Lo/Ro)", "LoRo" },
  { 0, NULL, NULL },  /* terminator */
};
static volatile gsize g_define_type_id__volatile;  /* DWARF None:257  */
static const DbyChanMapEnt dby_chan_map[13] = {  /* DWARF :48  VA 0x49ede0 (.rdata) */
  { 0x4ULL,   {-3,  2, -3, -3,  -3,  -3}, 1, 0 },
  { 0x3ULL,   { 0, -3,  1, -3,  -3,  -3}, 2, 0 },
  { 0x7ULL,   { 0,  2,  1, -3,  -3,  -3}, 3, 0 },
  { 0x103ULL, { 0, -3,  1,  8,  -3,  -3}, 4, 0 },
  { 0x107ULL, { 0,  2,  1,  8,  -3,  -3}, 5, 0 },
  { 0xc03ULL, { 0, -3,  1, 10,  11,  -3}, 6, 0 },
  { 0xc07ULL, { 0,  2,  1, 10,  11,  -3}, 7, 0 },
  { 0xfULL,   { 0,  2,  1, -3,  -3,   3}, 3, 1 },
  { 0x10bULL, { 0, -3,  1,  8,  -3,   3}, 4, 1 },
  { 0x10fULL, { 0,  2,  1,  8,  -3,   3}, 5, 1 },
  { 0xc0bULL, { 0, -3,  1, 10,  11,   3}, 6, 1 },
  { 0xc0fULL, { 0,  2,  1, 10,  11,   3}, 7, 1 },
  { 0x3fULL,  { 0,  2,  1,  4,   5,   3}, 7, 1 },
};
static GstDebugCategory * dbydec_debug;  /* DWARF None:212  */
static GstStaticPadTemplate dby_dec_src_factory = {  /* DWARF :238  VA 0x48da00 (.data) */
  "src",   /* name_template (0x49ed1b) */
  1,       /* direction = GST_PAD_SRC (this build: GST_PAD_SRC=1, GST_PAD_SINK=2) */
  0,       /* presence = GST_PAD_ALWAYS */
  { NULL,  /* static_caps.caps */
    "audio/x-raw, format = (string) { S32LE , S16LE}, layout = (string) interleaved, rate = (int) { 32000, 44100, 48000 }, channels = (int) [ 1, 6 ]",
    { 0, 0, 0, 0 } },
};
static GstStaticPadTemplate dby_dec_sink_factory = {  /* DWARF :245  VA 0x48da40 (.data) */
  "sink",  /* name_template (0x49edb0) */
  2,       /* direction = GST_PAD_SINK */
  0,       /* presence = GST_PAD_ALWAYS */
  { NULL,  /* static_caps.caps */
    "audio/x-ac3",
    { 0, 0, 0, 0 } },
};
static gpointer parent_class;  /* DWARF None:257  */
static long long int ticksPerSec;  /* DWARF None:284  */
/* copy_lut (DWARF :1150, VA 0x49efc0) is defined below the forward
 * declarations: its initializers name the twc_dby_dec_copy_out_* statics. */

/* ---- file-static functions (forward declarations) ---- */

static void twc_dby_dec_api_apply_dyn_params(TwcDbyDec *self);  /* ../I2jGstLib/TwcDbyDec.c:833 */
static void twc_dby_dec_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcDbyDec.c:257 */
static void twc_dby_dec_copy_out_2_s16(TwcDbyDec * self, unsigned char * dst_);  /* ../I2jGstLib/TwcDbyDec.c:1079 */
static void twc_dby_dec_copy_out_2_s32(TwcDbyDec * self, unsigned char * dst_);  /* ../I2jGstLib/TwcDbyDec.c:1062 */
static void twc_dby_dec_copy_out_6_s16(TwcDbyDec * self, unsigned char * dst_);  /* ../I2jGstLib/TwcDbyDec.c:1041 */
static void twc_dby_dec_copy_out_6_s32(TwcDbyDec * self, unsigned char * dst_);  /* ../I2jGstLib/TwcDbyDec.c:1020 */
static void twc_dby_dec_copy_out_dummy(TwcDbyDec * self, unsigned char * dst_);  /* ../I2jGstLib/TwcDbyDec.c:1138 */
static void twc_dby_dec_copy_out_n_s16(TwcDbyDec * self, unsigned char * dst_);  /* ../I2jGstLib/TwcDbyDec.c:1117 */
static void twc_dby_dec_copy_out_n_s32(TwcDbyDec * self, unsigned char * dst_);  /* ../I2jGstLib/TwcDbyDec.c:1096 */
static void twc_dby_dec_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcDbyDec.c:1636 */
static GstFlowReturn twc_dby_dec_handle_frame(GstAudioDecoder * bdec, GstBuffer * in_buf);  /* ../I2jGstLib/TwcDbyDec.c:1201 */
static void twc_dby_dec_init(TwcDbyDec * self);  /* ../I2jGstLib/TwcDbyDec.c:363 */
static GstFlowReturn twc_dby_dec_pre_push(GstAudioDecoder * bdec, GstBuffer * * buf_);  /* ../I2jGstLib/TwcDbyDec.c:1416 */
static gboolean twc_dby_dec_set_format(GstAudioDecoder * bdec, GstCaps * caps);  /* ../I2jGstLib/TwcDbyDec.c:492 */
static void twc_dby_dec_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcDbyDec.c:1683 */
static gboolean twc_dby_dec_start(GstAudioDecoder * bdec);  /* ../I2jGstLib/TwcDbyDec.c:381 */
static gboolean twc_dby_dec_stop(GstAudioDecoder * bdec);  /* ../I2jGstLib/TwcDbyDec.c:403 */

/* File-local enum (DWARF ../I2jGstLib/TwcDbyDec.c:1516): kept .c-local as in the original
 * build -- its enumerator names collide with other TUs' copies. */
enum {
    PROP_0 = 0,
    PROP_DEBUG_STR = 1,
    PROP_DRC_MODE = 2,
    PROP_STEREO_DOWNMIX = 3,
    PROP_DRC_HIGH = 4,
    PROP_DRC_LOW = 5,
    PROP_PCM_SCALE = 6,
    PROP_ERROR_CONCEAL_ENABLE = 7,
    PROP_ERROR_CONCEAL_MAX_REPEATS = 8,
    PROP_FIXED_STEREO_ENC = 9,
    PROP_ = 10,
};

static const TwcGstDbyCopyEnt copy_lut[7] = {  /* DWARF :1150  VA 0x49efc0 (.rdata) */
  { GST_AUDIO_FORMAT_S32, 6, twc_dby_dec_copy_out_6_s32 },  /* fmt=12 fn=0x4416b8 */
  { GST_AUDIO_FORMAT_S16, 6, twc_dby_dec_copy_out_6_s16 },  /* fmt=4  fn=0x441704 */
  { GST_AUDIO_FORMAT_S32, 2, twc_dby_dec_copy_out_2_s32 },  /* fmt=12 fn=0x441768 */
  { GST_AUDIO_FORMAT_S16, 2, twc_dby_dec_copy_out_2_s16 },  /* fmt=4  fn=0x44179c */
  { GST_AUDIO_FORMAT_S32, 0, twc_dby_dec_copy_out_n_s32 },  /* fmt=12 fn=0x4417d8 (n-ch) */
  { GST_AUDIO_FORMAT_S16, 0, twc_dby_dec_copy_out_n_s16 },  /* fmt=4  fn=0x441834 (n-ch) */
  { GST_AUDIO_FORMAT_S32, 0, NULL },  /* sentinel (fn=0) */
};

/* ===========================================================================
 * FUNCTION : twc_dby_dec_copy_out_6_s32
 * ADDRESS  : 0x004416b8 .. 0x00441702   (IDA ea 0x4416b8)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1020   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf98b8
 * STATUS   : ok (hexrays)
 * SUMMARY  : copy 6-channel (5.1) S32 PCM out
 * ========================================================================= */
static void twc_dby_dec_copy_out_6_s32(TwcDbyDec * self, unsigned char * dst_)
{
  guint8 *v2;
  int *v3;

  v2 = dst_;
  v3 = self->priv->chan_data[0];
  do
  {
    *(guint32 *)v2 = *v3;
    *((guint32 *)v2 + 1) = v3[2];
    *((guint32 *)v2 + 2) = v3[1];
    *((guint32 *)v2 + 3) = v3[5];
    *((guint32 *)v2 + 4) = v3[3];
    *((guint32 *)v2 + 5) = v3[4];
    v2 += 24;
    v3 += 6;
  }
  while ( v2 != dst_ + 36864 );
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_copy_out_6_s16
 * ADDRESS  : 0x00441704 .. 0x00441766   (IDA ea 0x441704)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1041   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf9934
 * STATUS   : ok (hexrays)
 * SUMMARY  : copy 6-channel (5.1) S16 PCM out
 * ========================================================================= */
static void twc_dby_dec_copy_out_6_s16(TwcDbyDec * self, unsigned char * dst_)
{
  guint8 *v2;
  int *v3;

  v2 = dst_;
  v3 = self->priv->chan_data[0];
  do
  {
    *(guint16 *)v2 = HIWORD(*v3);
    *((guint16 *)v2 + 1) = HIWORD(v3[2]);
    *((guint16 *)v2 + 2) = HIWORD(v3[1]);
    *((guint16 *)v2 + 3) = HIWORD(v3[5]);
    *((guint16 *)v2 + 4) = HIWORD(v3[3]);
    *((guint16 *)v2 + 5) = HIWORD(v3[4]);
    v2 += 12;
    v3 += 6;
  }
  while ( v2 != dst_ + 18432 );
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_copy_out_2_s32
 * ADDRESS  : 0x00441768 .. 0x0044179a   (IDA ea 0x441768)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1062   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf99b6
 * STATUS   : ok (hexrays)
 * SUMMARY  : copy 2-channel S32 PCM to the output buffer
 * ========================================================================= */
static void twc_dby_dec_copy_out_2_s32(TwcDbyDec * self, unsigned char * dst_)
{
  guint8 *v2;
  int *v3;

  v2 = dst_;
  v3 = self->priv->chan_data[0];
  do
  {
    *(guint32 *)v2 = *v3;
    *((guint32 *)v2 + 1) = v3[2];
    v2 += 8;
    v3 += 6;
  }
  while ( v2 != dst_ + 12288 );
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_copy_out_2_s16
 * ADDRESS  : 0x0044179c .. 0x004417d6   (IDA ea 0x44179c)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1079   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf9a32
 * STATUS   : ok (hexrays)
 * SUMMARY  : copy 2-channel S16 PCM to the output buffer
 * ========================================================================= */
static void twc_dby_dec_copy_out_2_s16(TwcDbyDec * self, unsigned char * dst_)
{
  guint8 *v2;
  int *v3;

  v2 = dst_;
  v3 = self->priv->chan_data[0];
  do
  {
    *(guint16 *)v2 = HIWORD(*v3);
    *((guint16 *)v2 + 1) = HIWORD(v3[2]);
    v2 += 4;
    v3 += 6;
  }
  while ( v2 != dst_ + 6144 );
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_copy_out_n_s32
 * ADDRESS  : 0x004417d8 .. 0x00441832   (IDA ea 0x4417d8)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1096   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf9aae
 * STATUS   : ok (hexrays)
 * SUMMARY  : copy N-channel S32 PCM out
 * ========================================================================= */
static void twc_dby_dec_copy_out_n_s32(TwcDbyDec * self, unsigned char * dst_)
{
  char *outbuf_align;
  gint out_chans;
  int v5;
  char *v6; // [esp+0h] [ebp-14h]

  outbuf_align = self->priv->outbuf_align;
  out_chans = self->out_chans;
  v6 = outbuf_align + 36864;
  do
  {
    v5 = 0;
    if ( out_chans > 0 )
    {
      do
      {
        *(guint32 *)&dst_[4 * v5] = *(guint32 *)&outbuf_align[4 * self->out_ix[v5]];
        ++v5;
      }
      while ( v5 != out_chans );
    }
    dst_ += 4 * out_chans;
    outbuf_align += 24;
  }
  while ( outbuf_align != v6 );
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_copy_out_n_s16
 * ADDRESS  : 0x00441834 .. 0x0044188e   (IDA ea 0x441834)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1117   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf9b54
 * STATUS   : ok (hexrays)
 * SUMMARY  : copy N-channel S16 PCM out
 * ========================================================================= */
static void twc_dby_dec_copy_out_n_s16(TwcDbyDec * self, unsigned char * dst_)
{
  char *outbuf_align;
  gint out_chans;
  int v5;
  char *v6; // [esp+0h] [ebp-14h]

  outbuf_align = self->priv->outbuf_align;
  out_chans = self->out_chans;
  v6 = outbuf_align + 36864;
  do
  {
    v5 = 0;
    if ( out_chans > 0 )
    {
      do
      {
        *(guint16 *)&dst_[2 * v5] = HIWORD(*(guint32 *)&outbuf_align[4 * self->out_ix[v5]]);
        ++v5;
      }
      while ( v5 != out_chans );
    }
    dst_ += 2 * out_chans;
    outbuf_align += 24;
  }
  while ( outbuf_align != v6 );
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_copy_out_dummy
 * ADDRESS  : 0x00441890 .. 0x00441891   (IDA ea 0x441890)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1138   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf9bfc
 * STATUS   : ok (hexrays)
 * SUMMARY  : no-op copy-out (unhandled layout)
 * ========================================================================= */
static void twc_dby_dec_copy_out_dummy(TwcDbyDec * self, unsigned char * dst_)
{
  ;
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_init
 * ADDRESS  : 0x00441894 .. 0x00441908   (IDA ea 0x441894)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:363   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf9c4b
 * STATUS   : ok (hexrays)
 * SUMMARY  : instance init: defaults (error concealment on, ...)
 * ========================================================================= */
static void twc_dby_dec_init(TwcDbyDec * self)
{
  int type;
  int v2;

  type = gst_audio_decoder_get_type();
  v2 = g_type_check_instance_cast(self, type);
  gst_audio_decoder_set_drainable(v2, 1);
  self->drc_mode = 2;
  self->stereo_downmix = 0;
  self->drc_high = 100;
  self->drc_low = 100;
  self->pcm_scale = 100;
  self->ec_enable = 1;
  self->ec_max_repeats = 60;
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_class_intern_init
 * ADDRESS  : 0x00441908 .. 0x00441d1a   (IDA ea 0x441908)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:257   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf9e20
 * STATUS   : ok (hexrays)
 * SUMMARY  : GClassInitFunc: GstAudioDecoder vfuncs + get/set_property + the 9-entry property table
 * ========================================================================= */
static void twc_dby_dec_class_intern_init(gpointer klass)
{
  int v1;
  int v2;
  int v3;
  int v4;
  int v5;
  int v6;
  int v7;
  int v8;
  int v9;
  int v10;
  int v11;
  int v12;
  int v13;

  parent_class = (gpointer)g_type_class_peek_parent(klass);
  *((guint32 *)klass + 3) = twc_dby_dec_set_property;
  *((guint32 *)klass + 4) = twc_dby_dec_get_property;
  v1 = g_param_spec_string("debug-str", "debug-str", "debug command", "", 2);
  g_object_class_install_property(klass, 1, v1);
  v2 = enum_type_47604;
  if ( enum_type_47604 == 0 )
  {
    v2 = g_enum_register_static("GstDbyDec_drc_mode", enum_values_47605);  /* raw: &enum_values_47605 (array decays) */
    enum_type_47604 = v2;
  }
  v3 = g_param_spec_enum("drc-mode", "Dynamic Range Compression Mode", "Dynamic Range Compression Mode", v2, 2, 227);
  g_object_class_install_property(klass, 2, v3);
  v4 = enum_type_47609;
  if ( enum_type_47609 == 0 )
  {
    v4 = g_enum_register_static("GstDbyDec_stereo_downmix", enum_values_47610);  /* raw: &enum_values_47610 (array decays) */
    enum_type_47609 = v4;
  }
  v5 = g_param_spec_enum("stereo-downmix", "Type of downmixing", "Type of downmixing", v4, 0, 227);
  g_object_class_install_property(klass, 3, v5);
  v6 = g_param_spec_uint(
         "drc-high",
         "Dynamic range high factor in %",
         "Dynamic range high factor in %",
         0,
         100,
         100,
         227);
  g_object_class_install_property(klass, 4, v6);
  v7 = g_param_spec_uint("drc-low", "Dynamic range low factor in %", "Dynamic range low factor in %", 0, 100, 100, 227);
  g_object_class_install_property(klass, 5, v7);
  v8 = g_param_spec_int("pcm-scale", "PCM Scale Factor", "PCM Scale Factor", -26, -20, -20, 227);
  g_object_class_install_property(klass, 6, v8);
  v9 = g_param_spec_boolean("error-conceal-enable", "Error Concealment Enable", "Error Concealment Enable", 1, 227);
  g_object_class_install_property(klass, 7, v9);
  v10 = g_param_spec_uint(
          "error-conceal-max-repeats",
          "Error concealment max repeats",
          "Error concealment max repeats in blocks (6 per frame)",
          0,
          -1,
          60,
          227);
  g_object_class_install_property(klass, 8, v10);
  v11 = g_param_spec_boolean("fixed-stereo-enc", "fixed-stereo-enc", "Fixed stereo encoder follows", 0, 227);
  g_object_class_install_property(klass, 9, v11);
  _gst_debug_register_funcptr(twc_dby_dec_start, "twc_dby_dec_start");
  *((guint32 *)klass + 62) = twc_dby_dec_start;
  _gst_debug_register_funcptr(twc_dby_dec_stop, "twc_dby_dec_stop");
  *((guint32 *)klass + 63) = twc_dby_dec_stop;
  _gst_debug_register_funcptr(twc_dby_dec_set_format, "twc_dby_dec_set_format");
  *((guint32 *)klass + 64) = twc_dby_dec_set_format;
  _gst_debug_register_funcptr(twc_dby_dec_handle_frame, "twc_dby_dec_handle_frame");
  *((guint32 *)klass + 66) = twc_dby_dec_handle_frame;
  _gst_debug_register_funcptr(twc_dby_dec_pre_push, "twc_dby_dec_pre_push");
  *((guint32 *)klass + 68) = twc_dby_dec_pre_push;
  v12 = gst_static_pad_template_get(&dby_dec_src_factory);
  gst_element_class_add_pad_template(klass, v12);
  v13 = gst_static_pad_template_get(&dby_dec_sink_factory);
  gst_element_class_add_pad_template(klass, v13);
  gst_element_class_set_static_metadata(
    klass,
    "TWC/Dolby audio decoder",
    "Codec/Decoder/Audio",
    "decode ac3 streams to audio",
    "Michael Rubinstein");
  if ( dbydec_debug == NULL )
    dbydec_debug = (GstDebugCategory *)_gst_debug_category_new("twcdbydec", 0, "TWC/Dolby decoding element");
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_api_apply_dyn_params
 * ADDRESS  : 0x00441d1c .. 0x0044206f   (IDA ea 0x441d1c)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:833   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xfa41e
 * STATUS   : ok (hexrays)
 * SUMMARY  : re-apply the dynamic parameters (DRC mode/high/low, pcm-scale) to the Dolby SDK instance
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: void twc_dby_dec_api_apply_dyn_params(TwcDbyDec * self))
 * ========================================================================= */
static void twc_dby_dec_api_apply_dyn_params(TwcDbyDec *self)
{
  TwcDbyDecPriv *priv;
  gint drc_mode;
  int v4;
  TwcDbyDecPriv *v5;
  int v6;
  TwcDbyDecPriv *v7;
  int v8;
  TwcDbyDecPriv *v9;
  int v10;
  TwcDbyDecPriv *v11;
  int v12;
  gint v13; // [esp+2Ch] [ebp-20h]
  gint stereo_downmix; // [esp+30h] [ebp-1Ch]
  gint drc_high; // [esp+34h] [ebp-18h]
  gint drc_low; // [esp+38h] [ebp-14h]
  gint v17[4]; // [esp+3Ch] [ebp-10h]

  priv = self->priv;
  if ( priv != NULL )
  {
    if ( self->fixed_stereo_enc != 0 )
    {
      self->drc_mode = 2;
      self->drc_high = 100;
      self->drc_low = 100;
      drc_mode = 2;
    }
    else
    {
      drc_mode = self->drc_mode;
    }
    v13 = drc_mode;
    v4 = TwcDolbyDecoderApi_udc_setoutparam(priv->dechdl, 0, 2, &v13, 4);
    if ( v4 != 0 )
    {
      if ( _gst_debug_min != 0 )
        gst_debug_log(
          dbydec_debug,
          1,
          "TwcDbyDec.c",
          "twc_dby_dec_api_set_output_param",
          825,
          self,
          "Set output param failed with %d",
          v4);
      v5 = self->priv;
      ++v5->errs;
    }
    else
    {
      v5 = self->priv;
    }
    stereo_downmix = self->stereo_downmix;
    v6 = TwcDolbyDecoderApi_udc_setoutparam(v5->dechdl, 0, 3, &stereo_downmix, 4);
    if ( v6 != 0 )
    {
      if ( _gst_debug_min != 0 )
        gst_debug_log(
          dbydec_debug,
          1,
          "TwcDbyDec.c",
          "twc_dby_dec_api_set_output_param",
          825,
          self,
          "Set output param failed with %d",
          v6);
      v7 = self->priv;
      ++v7->errs;
    }
    else
    {
      v7 = self->priv;
    }
    drc_high = self->drc_high;
    v8 = TwcDolbyDecoderApi_udc_setoutparam(v7->dechdl, 0, 5, &drc_high, 4);
    if ( v8 != 0 )
    {
      if ( _gst_debug_min != 0 )
        gst_debug_log(
          dbydec_debug,
          1,
          "TwcDbyDec.c",
          "twc_dby_dec_api_set_output_param",
          825,
          self,
          "Set output param failed with %d",
          v8);
      v9 = self->priv;
      ++v9->errs;
    }
    else
    {
      v9 = self->priv;
    }
    drc_low = self->drc_low;
    v10 = TwcDolbyDecoderApi_udc_setoutparam(v9->dechdl, 0, 6, &drc_low, 4);
    if ( v10 != 0 )
    {
      if ( _gst_debug_min != 0 )
        gst_debug_log(
          dbydec_debug,
          1,
          "TwcDbyDec.c",
          "twc_dby_dec_api_set_output_param",
          825,
          self,
          "Set output param failed with %d",
          v10);
      v11 = self->priv;
      ++v11->errs;
    }
    else
    {
      v11 = self->priv;
    }
    v17[0] = self->pcm_scale;
    v12 = TwcDolbyDecoderApi_udc_setoutparam(v11->dechdl, 0, 7, v17, 4);
    if ( v12 != 0 )
    {
      if ( _gst_debug_min != 0 )
        gst_debug_log(
          dbydec_debug,
          1,
          "TwcDbyDec.c",
          "twc_dby_dec_api_set_output_param",
          825,
          self,
          "Set output param failed with %d",
          v12);
      ++self->priv->errs;
    }
  }
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_plugin_init
 * ADDRESS  : 0x00442070 .. 0x0044211c   (IDA ea 0x442070)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1742   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xfaa48
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstPluginInit: register the twcdbydec element
 * ========================================================================= */
gboolean twc_dby_dec_plugin_init(GstPlugin * plugin)
{
  int v2;
  int type;
  int v4;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v2 = g_intern_static_string("TwcDbyDec");
    type = gst_audio_decoder_get_type();
    v4 = g_type_register_static_simple(type, v2, 384, twc_dby_dec_class_intern_init, 760, twc_dby_dec_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v4);
  }
  return gst_element_register(plugin, "twc_dby_dec", 0, g_define_type_id__volatile);
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_pre_push
 * ADDRESS  : 0x0044211c .. 0x004421dc   (IDA ea 0x44211c)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1416   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xfab9d
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstAudioDecoder pre_push: stamp output buffer before push
 * ========================================================================= */
static GstFlowReturn twc_dby_dec_pre_push(GstAudioDecoder * bdec, GstBuffer * * buf_)
{
  int v2;
  int v4;
  int type;
  int v6;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v4 = g_intern_static_string("TwcDbyDec");
    type = gst_audio_decoder_get_type();
    v6 = g_type_register_static_simple(type, v4, 384, twc_dby_dec_class_intern_init, 760, twc_dby_dec_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v6);
  }
  v2 = g_type_check_instance_cast(bdec, g_define_type_id__volatile);
  (*buf_)->pts = *(guint64 *)(v2 + 680) - *(guint64 *)(v2 + 560);
  return GST_FLOW_OK;
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_set_format
 * ADDRESS  : 0x004421dc .. 0x00442310   (IDA ea 0x4421dc)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:492   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xfad1c
 * STATUS   : ok (hexrays)
 * SUMMARY  : input caps -> configure the SDK (rate/channels/format)
 * ========================================================================= */
static gboolean twc_dby_dec_set_format(GstAudioDecoder * bdec, GstCaps * caps)
{
  guint32 *v2;
  int structure;
  gboolean result;
  int v5;
  int type;
  int v7;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v5 = g_intern_static_string("TwcDbyDec");
    type = gst_audio_decoder_get_type();
    v7 = g_type_register_static_simple(type, v5, 384, twc_dby_dec_class_intern_init, 760, twc_dby_dec_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v7);
  }
  v2 = (guint32 *)g_type_check_instance_cast(bdec, g_define_type_id__volatile);
  v2[137] = 2;
  v2[138] = 48000;
  structure = gst_caps_get_structure(caps, 0);
  if ( gst_structure_get_int(structure, "channels", v2 + 137) == 0 )
    return 0;
  result = gst_structure_get_int(structure, "rate", v2 + 138);
  if ( result == 0 )
    return 0;
  v2[144] = v2[137];
  v2[145] = 4;
  v2[146] = 2;
  return result;
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_stop
 * ADDRESS  : 0x00442310 .. 0x004424ac   (IDA ea 0x442310)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:403   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xfaf83
 * STATUS   : ok (hexrays)
 * SUMMARY  : release the decoder back to the pool
 * ========================================================================= */
static gboolean twc_dby_dec_stop(GstAudioDecoder * bdec)
{
  int v1;
  int v2;
  guint32 *v3;
  int v4;
  int v6;
  int type;
  int v8;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v6 = g_intern_static_string("TwcDbyDec");
    type = gst_audio_decoder_get_type();
    v8 = g_type_register_static_simple(type, v6, 384, twc_dby_dec_class_intern_init, 760, twc_dby_dec_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v8);
  }
  v1 = g_type_check_instance_cast(bdec, g_define_type_id__volatile);
  v2 = v1;
  if ( _gst_debug_min >= 4u && &_gst_debug_min != (void *)4 )
    gst_debug_log(dbydec_debug, 5, "TwcDbyDec.c", "twc_dby_dec_stop", 407, v1, "stop");
  v3 = *(guint32 **)(v2 + 688);
  if ( v3 != NULL )
  {
    if ( v3[130] != 0 )
    {
      TwcDolbyDecoderApi_udc_close(v3[130]);
      v3[130] = 0;
      g_free(v3[129]);
      v3[129] = 0;
    }
    if ( v3[131] != 0 )
    {
      g_free(v3[131]);
      v3[131] = 0;
      v3[132] = 0;
    }
    g_free(*(guint32 *)(v2 + 688));
    *(guint32 *)(v2 + 688) = 0;
  }
  v4 = *(guint32 *)(v2 + 620);
  if ( v4 != 0 )
  {
    gst_buffer_pool_set_active((GstBufferPool *)v4, FALSE);   /* 442409..442414 */
    gst_object_unref(*(gpointer *)(v2 + 620));
    *(guint32 *)(v2 + 620) = 0;
  }
  return 1;
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_start
 * ADDRESS  : 0x004424ac .. 0x004425c8   (IDA ea 0x4424ac)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:381   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xfb1e2
 * STATUS   : ok (hexrays)
 * SUMMARY  : acquire a decoder from the DolbyDecoderPool
 * ========================================================================= */
static gboolean twc_dby_dec_start(GstAudioDecoder * bdec)
{
  int v1;
  guint32 *v2;
  int v4;
  int type;
  int v6;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v4 = g_intern_static_string("TwcDbyDec");
    type = gst_audio_decoder_get_type();
    v6 = g_type_register_static_simple(type, v4, 384, twc_dby_dec_class_intern_init, 760, twc_dby_dec_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v6);
  }
  v1 = g_type_check_instance_cast(bdec, g_define_type_id__volatile);
  v2 = (guint32 *)v1;
  if ( _gst_debug_min >= 4u && &_gst_debug_min != (void *)4 )
    gst_debug_log(dbydec_debug, 5, "TwcDbyDec.c", "twc_dby_dec_start", 385, v1, "start");
  v2[172] = g_malloc0(764);
  v2[134] = 0;
  v2[170] = 0;
  v2[171] = 0;
  return 1;
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_get_property
 * ADDRESS  : 0x004425c8 .. 0x0044279a   (IDA ea 0x4425c8)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1636   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xfb402
 * STATUS   : ok (hexrays)
 * SUMMARY  : getter across the 9 properties (invalid id -> warning naming the property)
 * ========================================================================= */
static void twc_dby_dec_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec)
{
  guint32 *v4;
  const char *v5;
  const char *v6;
  guint v7;
  guint v8;
  guint v9;
  double v10; // st7
  int type;
  int v12;
  int v13; // [esp+3Ch] [ebp-20h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v13 = g_intern_static_string("TwcDbyDec");
    type = gst_audio_decoder_get_type();
    v12 = g_type_register_static_simple(type, v13, 384, twc_dby_dec_class_intern_init, 760, twc_dby_dec_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v12);
  }
  v4 = (guint32 *)g_type_check_instance_cast(object, g_define_type_id__volatile);
  switch ( prop_id )
  {
    case 2u:
      v8 = v4[126];
      goto LABEL_8;
    case 3u:
      v8 = v4[127];
LABEL_8:
      g_value_set_enum(value, v8);   /* 4426a5 tail-jmp */
      return;
    case 4u:
      v9 = v4[128];
      goto LABEL_11;
    case 5u:
      v9 = v4[129];
      goto LABEL_11;
    case 6u:
      v10 = log10((double)(int)v4[130] / 100.0);
      g_value_set_int(value, (int)(v10 * 20.0 - 20.0 - 0.5));   /* 44270b tail-jmp */
      return;
    case 7u:
      v7 = v4[131];
      goto LABEL_6;
    case 8u:
      v9 = v4[132];
LABEL_11:
      g_value_set_uint(value, v9);   /* 4426c9 tail-jmp */
      break;
    case 9u:
      v7 = v4[133];
LABEL_6:
      g_value_set_boolean(value, v7);   /* 442689 tail-jmp */
      break;
    default:
      v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
      v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
      g_log(
        0,
        16,
        "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
        "../I2jGstLib/TwcDbyDec.c:1674",
        "property",
        prop_id,
        pspec->name,
        v6,
        v5);
      break;
  }
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_set_property
 * ADDRESS  : 0x0044279c .. 0x00442bf6   (IDA ea 0x44279c)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1683   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xfb701
 * STATUS   : ok (hexrays)
 * SUMMARY  : setter across the 9 properties; dynamic ones re-applied live via twc_dby_dec_api_apply_dyn_params
 * ========================================================================= */
static void twc_dby_dec_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec)
{
  TwcDbyDec *v4;
  const char *v5;
  const char *v6;
  int string;
  const char *v8;
  gchar *Property;
  gchar *v10;
  gchar *v11;
  int v12;
  int type;
  int v14;
  int v15; // [esp+0h] [ebp-70h]
  const char *v16; // [esp+40h] [ebp-30h]
  int v17; // [esp+50h] [ebp-20h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v12 = g_intern_static_string("TwcDbyDec");
    type = gst_audio_decoder_get_type();
    v14 = g_type_register_static_simple(type, v12, 384, twc_dby_dec_class_intern_init, 760, twc_dby_dec_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v14);
  }
  v4 = (TwcDbyDec *)g_type_check_instance_cast(object, g_define_type_id__volatile);
  switch ( prop_id )
  {
    case 1u:
      string = g_value_get_string(value);
      v16 = (const char *)g_strdup(string);
      if ( *v16 != 0 )
      {
        if ( *v16 == 32 )
        {
          v8 = v16;
          do
          {
LABEL_20:
            *(guint8 *)v8++ = 0;
            if ( *v8 != 32 )
              break;
            *(guint8 *)v8++ = 0;
          }
          while ( *v8 == 32 );
        }
        else
        {
          v8 = v16;
          while ( *++v8 != 0 )
          {
            if ( *v8 == 32 )
              goto LABEL_20;
          }
        }
      }
      else
      {
        v8 = v16;
      }
      if ( g_str_has_prefix(v16, "dump") != 0 )
      {
        if ( v4->priv != NULL )
        {
          Property = TwcGstUtil_GetProperty(&v4->element.element, "drc-mode");
          v10 = TwcGstUtil_GetProperty(&v4->element.element, "stereo-downmix");
          v11 = TwcGstUtil_GetProperty(&v4->element.element, "error-conceal-enable");
          g_printerr(
            "Dolby UDC API:\n"
                           "  version_major:   %d\n"
                           "  version_minor:   %d\n"
                           "  version_update:  %d\n"
                           "  backend_name:    %s\n"
                           "  compiler_ver:    %s\n"
                           "CPU use last frm:  %d us. (%5.3f%% of a core)\n"
                           "Delay              %f ms.\n",
            v4->priv->query_op.version_major,
            v4->priv->query_op.version_minor,
            v4->priv->query_op.version_update,
            v4->priv->query_op.backend_name,
            v4->priv->query_op.compiler_ver,
            v4->cpu_last_frame,
            31.25 * (double)v4->cpu_last_frame / 1000000.0 * 100.0,
            (double)v4->delay_ticks / 1000000.0);
          g_printerr(
            "Properties:\n"
                           "  drc-mode:        %s\n"
                           "  stereo-downmix:  %s\n"
                           "  drc-high:        %d\n"
                           "  drc-low:         %d\n"
                           "  ec-enable:       %s\n"
                           "  ec-max-repeats:  %d\n",
            Property,
            v10,
            v4->drc_high,
            v4->drc_low,
            v11,
            v4->ec_max_repeats);
          g_free(Property);
          g_free(v10);
          g_free(v11);
          if ( v4->neg_done != 0 )
          {
            g_printerr("Metadata:\n");
            TwcA52b_DumpMeta(&v4->header_info);
          }
        }
      }
      else if ( g_str_has_prefix(v16, "cert") == 0 )
      {
        if ( strcmp(v16, "delay") == 0 )
        {
          v17 = 0;
          sscanf(v8, "%d", &v17);
          v4->delay_ticks = 1000000LL * v17;
        }
        else
        {
          g_printerr("Unknown cmd\n");
        }
      }
      g_free(v16);
      break;
    case 2u:
      v4->drc_mode = g_value_get_enum(value);
      break;
    case 3u:
      v4->stereo_downmix = g_value_get_enum(value);
      break;
    case 4u:
      v4->drc_high = g_value_get_uint(value);
      break;
    case 5u:
      v4->drc_low = g_value_get_uint(value);
      break;
    case 6u:
      v15 = g_value_get_int(value);
      v4->pcm_scale = (int)(pow(10.0, ((double)v15 + 20.0) / 20.0) * 100.0 + 0.5);
      break;
    case 7u:
      v4->ec_enable = g_value_get_boolean(value);
      break;
    case 8u:
      v4->ec_max_repeats = g_value_get_uint(value);
      break;
    case 9u:
      v4->fixed_stereo_enc = g_value_get_boolean(value);
      break;
    default:
      v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
      v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
      g_log(
        0,
        16,
        "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
        "../I2jGstLib/TwcDbyDec.c:1725",
        "property",
        prop_id,
        pspec->name,
        v6,
        v5);
      break;
  }
  if ( v4->neg_done != 0 )
    twc_dby_dec_api_apply_dyn_params(v4);
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_handle_frame
 * ADDRESS  : 0x00442bf8 .. 0x00444480   (IDA ea 0x442bf8)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1201   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xfbcfa
 * STATUS   : ok (hexrays)
 * SUMMARY  : decode one AC-3 access unit to PCM (SDK processtimeslice + copy_out dispatch)
 * ========================================================================= */
static GstFlowReturn twc_dby_dec_handle_frame(GstAudioDecoder * bdec, GstBuffer * in_buf)
{
  int v2;
  guint8 *v3;
  int v4;
  double v5; // st7
  GstFlowReturn v6;
  int v7;
  int v8;
  int v9;
  int v10;
  int v11;
  int v12;
  gint64 v13; // rax
  int v14;
  int v15;
  int v16;
  int v17;
  int v18;
  int v19;
  LONGLONG v20; // kr00_8
  LARGE_INTEGER v21; // kr08_8
  gint64 v22; // rax
  gint64 v23; // kr18_8
  int v25;
  int v26;
  int v27;
  int v28;
  int v29;
  int v30;
  unsigned int v31;
  int v32;
  int string;
  const char *v34;
  int v35;
  int v36;
  gint in_rate;
  gint v38;
  const char *v39;
  int v40;
  int v41;
  int v42;
  int v43;
  int v44;
  const DbyChanMapEnt *v45;
  int v46;
  int v47;
  int v48;
  int v49;
  int v50;
  int v51;
  int v52;
  guint32 *v53;
  void (__cdecl *pcm_copy)(TwcDbyDec *, guint8 *);
  const TwcGstDbyCopyEnt *v55;
  int chans;
  int v57;
  int type;
  int v59;
  int v60;
  int v61;
  unsigned int v62;
  int v63;
  unsigned int v64;
  int v65;
  int v66;
  int v67;
  int v68;
  int v69;
  int v70;
  int v71;
  int v72;
  int v73;
  int v74;
  int allowed_caps;
  int v76;
  unsigned int i;
  int structure;
  const char *v79;
  int v80;
  int v81;
  int config;
  int bsi_4; // [esp+8h] [ebp-2B4h]
  int v84; // [esp+3Ch] [ebp-280h]
  int v85; // [esp+3Ch] [ebp-280h]
  int v86; // [esp+3Ch] [ebp-280h]
  int v87; // [esp+40h] [ebp-27Ch]
  int v88; // [esp+40h] [ebp-27Ch]
  int v89; // [esp+40h] [ebp-27Ch]
  GstClockTime ts; // [esp+50h] [ebp-26Ch]
  LARGE_INTEGER tsa; // [esp+50h] [ebp-26Ch]
  TwcDbyDec *tsb; // [esp+50h] [ebp-26Ch]
  TwcDbyDec *tsc; // [esp+50h] [ebp-26Ch]
  gint64 diff; // [esp+58h] [ebp-264h]
  double diffa; // [esp+58h] [ebp-264h]
  LONG diffb; // [esp+58h] [ebp-264h]
  int diffd; // [esp+58h] [ebp-264h]
  gint diffc; // [esp+58h] [ebp-264h]
  int v99; // [esp+64h] [ebp-258h]
  int v100; // [esp+70h] [ebp-24Ch]
  int current_caps; // [esp+74h] [ebp-248h]
  gint64 v102; // [esp+78h] [ebp-244h]
  unsigned int bytesconsumed[4]; // [esp+80h] [ebp-23Ch]
  int decodeready[4]; // [esp+90h] [ebp-22Ch]
  guint32 v105[4]; // [esp+A0h] [ebp-21Ch]
  int v106; // [esp+B0h] [ebp-20Ch]
  int v107; // [esp+B4h] [ebp-208h]
  int v108; // [esp+B8h] [ebp-204h]
  int v109; // [esp+BCh] [ebp-200h]
  guint32 v110[4]; // [esp+C0h] [ebp-1FCh]
  guint32 v111[2]; // [esp+D0h] [ebp-1ECh]
  LARGE_INTEGER PerformanceCount; // [esp+D8h] [ebp-1E4h]
  TwcA52b_bsi_t bsi; // [esp+E0h] [ebp-1DCh]
  guint32 v114[9]; // [esp+100h] [ebp-1BCh]
  int v115; // [esp+124h] [ebp-198h]
  int v116; // [esp+128h] [ebp-194h]
  int v117; // [esp+12Ch] [ebp-190h]
  int v118; // [esp+130h] [ebp-18Ch]
  GstMapInfo out_map; // [esp+144h] [ebp-178h]; .data (+0x14C) was split into 'v120'
  guint8 v121[324]; // [esp+178h] [ebp-144h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v57 = g_intern_static_string("TwcDbyDec");
    type = gst_audio_decoder_get_type();
    v59 = g_type_register_static_simple(type, v57, 384, twc_dby_dec_class_intern_init, 760, twc_dby_dec_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v59);
  }
  v2 = g_type_check_instance_cast(bdec, g_define_type_id__volatile);
  if ( in_buf == NULL )
    return GST_FLOW_OK;
  v100 = v2 + 624;
  gst_buffer_map(in_buf, v2 + 624, 1);
  if ( *(guint32 *)(v2 + 536) != 0 )
    goto LABEL_4;
  TwcA52b_ParseBsi(*(guint8 **)(v2 + 632), &bsi, 0);
  if ( bsi.syncword != 2935 )
    goto LABEL_122;
  v27 = *((guint8 *)&bsi + 6) & 7;
  *(guint32 *)(v2 + 540) = v27;
  *(guint32 *)(v2 + 568) = v27;
  v28 = (*((guint8 *)&bsi + 7) >> 2) & 3;
  *(guint32 *)(v2 + 544) = v28;
  *(guint32 *)(v2 + 572) = v28;
  if ( dbydec_debug->threshold > 4 )
  {
    allowed_caps = gst_pad_get_allowed_caps(*(guint32 *)(v2 + 188));
    v76 = gst_caps_normalize(allowed_caps);
    if ( _gst_debug_min != 0 && &_gst_debug_min != (void *)1 )
      gst_debug_log(dbydec_debug, 2, "TwcDbyDec.c", "twc_dby_dec_dump_caps", 531, 0, "Possible caps:");
    for ( i = 0; i < gst_caps_get_size(v76); ++i )
    {
      structure = gst_caps_get_structure(v76, i);
      v79 = (const char *)gst_structure_to_string(structure);
      g_printerr("%2d: %s\n", i, v79);
      g_free(v79);
    }
    gst_mini_object_unref(v76);
  }
  v29 = gst_pad_get_allowed_caps(*(guint32 *)(v2 + 188));
  v30 = gst_caps_normalize(v29);
  v99 = 0;
  tsc = (TwcDbyDec *)v2;
  while ( 2 )
  {
    v31 = 0;
    while ( v31 < gst_caps_get_size(v30) )
    {
      v32 = gst_caps_get_structure(v30, v31);
      string = gst_structure_get_string(v32, "format");
      v34 = (const char *)string;
      if ( string != 0 )
      {
        v35 = gst_audio_format_from_string(string);
        if ( v35 != 0 )
        {
          if ( v35 == 4 || v35 == 12 )
          {
            v110[0] = tsc->in_chans;
            v111[0] = tsc->in_rate;
            v85 = v35;
            diffd = gst_structure_copy(v32);
            gst_structure_fixate_field_nearest_int(diffd, "channels", tsc->in_chans);
            gst_structure_get_int(diffd, "channels", v110);
            gst_structure_fixate_field_nearest_int(diffd, "rate", tsc->in_rate);
            gst_structure_get_int(v32, "rate", v111);
            gst_structure_free(diffd);
            v36 = v85;
            if ( v99 != 0 )
            {
              diffc = tsc->in_chans;
              if ( diffc >= v110[0] || v110[0] == 6 )
              {
                in_rate = tsc->in_rate;
                if ( in_rate == v111[0] )
                {
                  if ( diffc == v110[0] )
                    goto LABEL_69;
                  switch ( v110[0] )
                  {
                    case 2:
                      v38 = tsc->in_rate;
                      v39 = v34;
                      v2 = tsc;
                      tsc->out_acmod = 2;
                      tsc->out_lfe = 0;
                      tsc->out_chans = 2;
                      goto LABEL_78;
                    case 6:
                      v38 = tsc->in_rate;
                      v39 = v34;
                      v2 = tsc;
                      tsc->out_acmod = 7;
                      tsc->out_lfe = 1;
                      tsc->out_chans = 6;
                      goto LABEL_78;
                    case 1:
                      v38 = tsc->in_rate;
                      v39 = v34;
                      v2 = tsc;
                      tsc->out_acmod = 1;
                      tsc->out_lfe = 0;
                      tsc->out_chans = 1;
                      goto LABEL_78;
                    default:
                      break;
                  }
                }
              }
            }
            else if ( tsc->in_chans == v110[0] )
            {
              in_rate = tsc->in_rate;
              if ( in_rate == v111[0] )
              {
LABEL_69:
                v38 = in_rate;
                v39 = v34;
                v2 = tsc;
LABEL_78:
                if ( _gst_debug_min >= 3u && &_gst_debug_min != (void *)3 )
                {
                  gst_debug_log(
                    dbydec_debug,
                    4,
                    "TwcDbyDec.c",
                    "twc_dby_dec_find_compatible_downstream_format",
                    688,
                    v2,
                    "audio format #%d is: %s, %u Hz, %u channels",
                    v31,
                    v39,
                    v38,
                    *(guint32 *)(v2 + 576));
                  v36 = v85;
                }
                *(guint32 *)(v2 + 580) = v36;
                /* GstAudioFormatInfo.width (+20).  The call returns a typed
                 * pointer, so `info + 20` was 20 structs further on and the
                 * bytes-per-sample (+584) and with it the DolbyDecoderPool
                 * buffer size were garbage (hundreds of MB per buffer). */
                v40 = (int)gst_audio_format_get_info(v36)->width;
                v41 = v40 + 14;
                v42 = v40 + 7;
                if ( v42 < 0 )
                  v42 = v41;
                *(guint32 *)(v2 + 584) = v42 >> 3;
                goto LABEL_83;
              }
            }
          }
          else if ( _gst_debug_min >= 4u && &_gst_debug_min != (void *)4 )
          {
            gst_debug_log(
              dbydec_debug,
              5,
              "TwcDbyDec.c",
              "twc_dby_dec_find_compatible_downstream_format",
              608,
              tsc,
              "Format %s in srccaps is not supported",
              v34);
          }
        }
        else if ( _gst_debug_min >= 4u && &_gst_debug_min != (void *)4 )
        {
          gst_debug_log(
            dbydec_debug,
            5,
            "TwcDbyDec.c",
            "twc_dby_dec_find_compatible_downstream_format",
            596,
            tsc,
            "Unknown format %s",
            v34);
        }
LABEL_59:
        ++v31;
      }
      else
      {
        if ( _gst_debug_min < 4u || &_gst_debug_min == (void *)4 )
          goto LABEL_59;
        gst_debug_log(
          dbydec_debug,
          5,
          "TwcDbyDec.c",
          "twc_dby_dec_find_compatible_downstream_format",
          589,
          tsc,
          "Could not get format from src caps");
        ++v31;
      }
    }
    if ( ++v99 != 2 )
      continue;
    break;
  }
  v2 = tsc;
LABEL_83:
  gst_mini_object_unref(v30);
  v43 = *(guint32 *)(v2 + 572);
  v44 = *(guint32 *)(v2 + 568);
  switch ( v44 )
  {
    case 1:
      if ( v43 != 0 )
        goto LABEL_91;
      v45 = dby_chan_map;
      break;
    case 2:
      goto LABEL_91;
    case 3:
      if ( v43 == 0 )
      {
        v45 = &dby_chan_map[2];
        break;
      }
      if ( v43 != 1 )
        goto LABEL_91;
      v45 = &dby_chan_map[7];
      break;
    case 4:
      if ( v43 == 0 )
      {
        v45 = &dby_chan_map[3];
        break;
      }
      if ( v43 != 1 )
        goto LABEL_91;
      v45 = &dby_chan_map[8];
      break;
    case 5:
      if ( v43 == 0 )
      {
        v45 = &dby_chan_map[4];
        break;
      }
      if ( v43 != 1 )
        goto LABEL_91;
      v45 = &dby_chan_map[9];
      break;
    case 6:
      if ( v43 == 0 )
      {
        v45 = &dby_chan_map[5];
        break;
      }
      if ( v43 != 1 )
        goto LABEL_91;
      v45 = &dby_chan_map[10];
      break;
    case 7:
      if ( v43 == 0 )
      {
        v45 = &dby_chan_map[6];
        break;
      }
      if ( v43 != 1 )
        goto LABEL_91;
      v45 = &dby_chan_map[11];
      break;
    default:
      if ( v44 == 0 && v43 == 0 )
      {
        v45 = (const DbyChanMapEnt *)"twc_dby_dec_process_ac3_header";
        break;
      }
LABEL_91:
      v45 = &dby_chan_map[1];
      break;
  }
  if ( gst_audio_channel_positions_from_mask(*(guint32 *)(v2 + 576), v45->chan_mask, (GstAudioChannelPosition *)v114) != 0 )
  {
    v46 = *(guint32 *)(v2 + 576);
    v47 = 0;
    if ( v46 > 0 )
    {
      while ( 2 )
      {
        v48 = v114[v47];
        if ( v48 == v45->dby_order[0] )
        {
          v80 = 0;
        }
        else if ( v48 == v45->dby_order[1] )
        {
          v80 = 1;
        }
        else if ( v48 == v45->dby_order[2] )
        {
          v80 = 2;
        }
        else if ( v48 == v45->dby_order[3] )
        {
          v80 = 3;
        }
        else if ( v48 == v45->dby_order[4] )
        {
          v80 = 4;
        }
        else
        {
          if ( v48 != v45->dby_order[5] )
            goto LABEL_100;
          v80 = 5;
        }
        *(guint32 *)(v2 + 4 * v47 + 588) = v80;
LABEL_100:
        if ( ++v47 == v46 )
          break;
        continue;
      }
    }
  }
  gst_audio_info_init(v121);
  gst_audio_info_set_format(v121, *(guint32 *)(v2 + 580), *(guint32 *)(v2 + 552), *(guint32 *)(v2 + 576), v114);
  v49 = gst_audio_decoder_get_type();
  v50 = g_type_check_instance_cast(v2, v49);
  if ( gst_audio_decoder_set_output_format(v50, v121) == 0 )
  {
    if ( _gst_debug_min != 0 )
      gst_debug_log(
        dbydec_debug,
        1,
        "TwcDbyDec.c",
        "twc_dby_dec_process_ac3_header",
        770,
        v2,
        "gst_audio_decoder_set_output_format failed");
    goto LABEL_122;
  }
  v51 = gst_audio_decoder_get_type();
  v52 = g_type_check_instance_cast(v2, v51);
  if ( gst_audio_decoder_negotiate(v52) == 0 )
  {
    if ( _gst_debug_min != 0 )
      gst_debug_log(
        dbydec_debug,
        1,
        "TwcDbyDec.c",
        "twc_dby_dec_process_ac3_header",
        775,
        v2,
        "gst_audio_decoder_negotiate failed");
LABEL_122:
    v6 = GST_FLOW_NOT_NEGOTIATED;
    goto LABEL_47;
  }
  *(guint32 *)(v2 + 536) = 1;
  v53 = *(guint32 **)(v2 + 688);
  if ( v53[130] != 0 )
  {
    TwcDolbyDecoderApi_udc_close(v53[130]);
    v53[130] = 0;
    g_free(v53[129]);
    v53[129] = 0;
  }
  if ( v53[131] != 0 )
  {
    g_free(v53[131]);
    v53[131] = 0;
    v53[132] = 0;
  }
  if ( TwcDolbyDecoderApi_udc_query(v53 + 13) == 0 )
  {
    *v53 = 1;
    v53[1] = 1;
    v53[11] = 5;
    v53[2] = 6;
    if ( TwcDolbyDecoderApi_udc_query_mem(v53, v53 + 127) == 0 )
    {
      v60 = v53[17];
      *(guint32 *)(v2 + 556) = v60;
      *(guint64 *)(v2 + 560) = 1000000000LL * v60 / *(int *)(v2 + 552);
      v61 = g_malloc0(v53[127] + 31);
      v53[129] = v61;
      v62 = (v61 + 31) & 0xFFFFFFE0;
      v53[130] = v62;
      if ( v62 != 0 )
      {
        v63 = g_malloc0(v53[128] + 31);
        v53[131] = v63;
        v64 = (v63 + 31) & 0xFFFFFFE0;
        v53[132] = v64;
        if ( v64 != 0 && TwcDolbyDecoderApi_udc_open(v53, v64, v53[130]) == 0 )
        {
          v106 = 0;
          v65 = TwcDolbyDecoderApi_udc_setprocessparam(*(guint32 *)(*(guint32 *)(v2 + 688) + 520), 0, &v106, 4);
          if ( v65 != 0 )
          {
            if ( _gst_debug_min != 0 )
              gst_debug_log(
                dbydec_debug,
                1,
                "TwcDbyDec.c",
                "twc_dby_dec_api_set_module_param",
                801,
                v2,
                "Set process param failed with %d",
                v65);
            ++*(guint32 *)(*(guint32 *)(v2 + 688) + 760);
          }
          v107 = 0;
          v66 = TwcDolbyDecoderApi_udc_setprocessparam(*(guint32 *)(*(guint32 *)(v2 + 688) + 520), 7, &v107, 4);
          if ( v66 != 0 )
          {
            if ( _gst_debug_min != 0 )
              gst_debug_log(
                dbydec_debug,
                1,
                "TwcDbyDec.c",
                "twc_dby_dec_api_set_module_param",
                801,
                v2,
                "Set process param failed with %d",
                v66);
            v67 = *(guint32 *)(v2 + 688);
            ++*(guint32 *)(v67 + 760);
          }
          else
          {
            v67 = *(guint32 *)(v2 + 688);
          }
          v108 = *(guint32 *)(v2 + 568);
          v68 = TwcDolbyDecoderApi_udc_setoutparam(*(guint32 *)(v67 + 520), 0, 0, &v108, 4);
          if ( v68 != 0 )
          {
            if ( _gst_debug_min != 0 )
              gst_debug_log(
                dbydec_debug,
                1,
                "TwcDbyDec.c",
                "twc_dby_dec_api_set_output_param",
                825,
                v2,
                "Set output param failed with %d",
                v68);
            v69 = *(guint32 *)(v2 + 688);
            ++*(guint32 *)(v69 + 760);
          }
          else
          {
            v69 = *(guint32 *)(v2 + 688);
          }
          v109 = *(guint32 *)(v2 + 572);
          v70 = TwcDolbyDecoderApi_udc_setoutparam(*(guint32 *)(v69 + 520), 0, 1, &v109, 4);
          if ( v70 != 0 )
          {
            if ( _gst_debug_min != 0 )
              gst_debug_log(
                dbydec_debug,
                1,
                "TwcDbyDec.c",
                "twc_dby_dec_api_set_output_param",
                825,
                v2,
                "Set output param failed with %d",
                v70);
            v71 = *(guint32 *)(v2 + 688);
            ++*(guint32 *)(v71 + 760);
          }
          else
          {
            v71 = *(guint32 *)(v2 + 688);
          }
          v110[0] = *(guint32 *)(v2 + 524);
          v72 = TwcDolbyDecoderApi_udc_setprocessparam(*(guint32 *)(v71 + 520), 2, v110, 4);
          if ( v72 != 0 )
          {
            if ( _gst_debug_min != 0 )
              gst_debug_log(
                dbydec_debug,
                1,
                "TwcDbyDec.c",
                "twc_dby_dec_api_set_module_param",
                801,
                v2,
                "Set process param failed with %d",
                v72);
            v73 = *(guint32 *)(v2 + 688);
            ++*(guint32 *)(v73 + 760);
          }
          else
          {
            v73 = *(guint32 *)(v2 + 688);
          }
          v111[0] = *(guint32 *)(v2 + 528);
          v74 = TwcDolbyDecoderApi_udc_setprocessparam(*(guint32 *)(v73 + 520), 3, v111, 4);
          if ( v74 != 0 )
          {
            if ( _gst_debug_min != 0 )
              gst_debug_log(
                dbydec_debug,
                1,
                "TwcDbyDec.c",
                "twc_dby_dec_api_set_module_param",
                801,
                v2,
                "Set process param failed with %d",
                v74);
            ++*(guint32 *)(*(guint32 *)(v2 + 688) + 760);
          }
          twc_dby_dec_api_apply_dyn_params((TwcDbyDec *)v2);
          v53[180] = 5;
          v53[181] = v53 + 182;
          v53[133] = v53 + 178;
          if ( v53[190] != 0 && _gst_debug_min != 0 )
            gst_debug_log(
              dbydec_debug,
              1,
              "TwcDbyDec.c",
              "twc_dby_dec_api_init",
              979,
              v2,
              "Parameter setting errors. n=%d",
              v53[190]);
        }
      }
    }
  }
  pcm_copy = twc_dby_dec_copy_out_6_s32;
  v55 = copy_lut;
  do
  {
    if ( *(guint32 *)(v2 + 580) == v55->fmt )
    {
      chans = v55->chans;
      if ( *(guint32 *)(v2 + 576) == chans || chans == 0 )
      {
        *(guint32 *)(v2 + 752) = pcm_copy;
        goto LABEL_4;
      }
    }
    ++v55;
    pcm_copy = v55->pcm_copy;
  }
  while ( pcm_copy != NULL );
  if ( _gst_debug_min != 0 )
    gst_debug_log(dbydec_debug, 1, "TwcDbyDec.c", "twc_dby_dec_copy_configure", 1173, v2, "No PCM copy handler found");
  *(guint32 *)(v2 + 752) = twc_dby_dec_copy_out_dummy;
LABEL_4:
  bytesconsumed[0] = 0;
  decodeready[0] = 0;
  v3 = *(guint8 **)(v2 + 632);
  v4 = *(guint32 *)(v2 + 636);
  TwcA52b_ParseBsi(v3, (TwcA52b_bsi_t *)(v2 + 720), 1);
  ts = in_buf->pts;
  diff = *(guint64 *)(v2 + 680);
  if ( diff != 0 && *(guint32 *)(v2 + 524) != 0 && (v5 = (double)(gint64)(ts - diff) / 1000000.0) > 40.0 && v5 < 5000.0 )
  {
    if ( _gst_debug_min >= 3u && &_gst_debug_min != (void *)3 )
      gst_debug_log(dbydec_debug, 4, "TwcDbyDec.c", "twc_dby_dec_handle_frame", 1258, 0, "Input gap=%3.1f ms.", v5);
    v6 = GST_FLOW_OK;
    diffa = v5;
    do
    {
      v3[30] ^= 0xAAu;
      v7 = TwcDolbyDecoderApi_udc_addbytes(
             *(guint32 *)(*(guint32 *)(v2 + 688) + 520),
             v3,
             v4,
             0,
             bytesconsumed,
             decodeready);
      if ( v7 != 0 && _gst_debug_min != 0 )
        gst_debug_log(
          dbydec_debug,
          1,
          "TwcDbyDec.c",
          "twc_dby_dec_handle_frame",
          1276,
          v2,
          "add bytes failed with %d",
          v7);
      v3[30] ^= 0xAAu;
      if ( decodeready[0] != 0 )
      {
        v8 = TwcDolbyDecoderApi_udc_processtimeslice(
               *(guint32 *)(*(guint32 *)(v2 + 688) + 520),
               *(guint32 *)(v2 + 688) + 532);
        if ( v8 != 0 && _gst_debug_min != 0 )
          gst_debug_log(
            dbydec_debug,
            1,
            "TwcDbyDec.c",
            "twc_dby_dec_handle_frame",
            1291,
            v2,
            "processtimeslice error: %d",
            v8);
        v9 = *(guint32 *)(v2 + 576);
        v10 = *(guint32 *)(v2 + 584);
        v105[0] = 0;
        v11 = *(guint32 *)(v2 + 620);
        if ( v11 == 0 )
        {
          v89 = v9;
          v86 = v10;
          v81 = gst_buffer_pool_new();
          *(guint32 *)(v2 + 620) = v81;
          gst_object_set_name(v81, "DolbyDecoderPool");
          config = gst_buffer_pool_get_config(*(guint32 *)(v2 + 620));
          current_caps = gst_pad_get_current_caps(*(guint32 *)(v2 + 188));
          gst_buffer_pool_config_set_params(config, current_caps, v86 * 1536 * v89, 1, 0);
          gst_mini_object_unref(current_caps);
          gst_allocation_params_init(&v115);
          v116 = 31;
          v117 = 0;
          v118 = 0;
          v115 = 0;
          gst_buffer_pool_config_set_allocator(config, 0, &v115);
          gst_buffer_pool_set_config(*(guint32 *)(v2 + 620), config);
          gst_buffer_pool_set_active(*(GstBufferPool **)(v2 + 620), TRUE);   /* 4434df..4434f0 */
          v11 = *(guint32 *)(v2 + 620);
        }
        gst_buffer_pool_acquire_buffer(v11, v105, 0);
        v12 = v105[0];
        gst_buffer_map(v105[0], &out_map, GST_MAP_READWRITE);
        (*(void (__cdecl **)(int, int))(v2 + 752))(v2, (int)out_map.data);
        v13 = *(guint64 *)(v2 + 680) + 32000000LL;
        *(guint64 *)(v2 + 680) = v13;
        *(guint64 *)(v12 + 48) = v13;
        *(guint64 *)(v12 + 40) = v13;
        *(guint32 *)(v12 + 56) = 32000000;
        *(guint32 *)(v12 + 60) = 0;
        gst_buffer_unmap(v12, &out_map);
        v6 = gst_audio_decoder_finish_frame(bdec, v12, 999999);
      }
      diffa = diffa - 31.25;
    }
    while ( diffa > 40.0 );
  }
  else
  {
    v6 = GST_FLOW_OK;
  }
  *(guint64 *)(v2 + 680) = ts;
  if ( v4 <= 0 )
  {
LABEL_47:
    gst_buffer_unmap(in_buf, v100);
    return v6;
  }
  while ( 2 )
  {
    QueryPerformanceCounter(&PerformanceCount);
    tsa = PerformanceCount;
    v14 = TwcDolbyDecoderApi_udc_addbytes(
            *(guint32 *)(*(guint32 *)(v2 + 688) + 520),
            v3,
            v4,
            0,
            bytesconsumed,
            decodeready);
    if ( v14 != 0 && _gst_debug_min != 0 )
      gst_debug_log(
        dbydec_debug,
        1,
        "TwcDbyDec.c",
        "twc_dby_dec_handle_frame",
        1336,
        v2,
        "add bytes failed with %d",
        v14);
    v3 += bytesconsumed[0];
    v4 -= bytesconsumed[0];
    if ( v4 != 0 )
    {
      if ( decodeready[0] != 0 )
      {
        if ( _gst_debug_min != 0 )
          gst_debug_log(
            dbydec_debug,
            1,
            "TwcDbyDec.c",
            "twc_dby_dec_handle_frame",
            1353,
            v2,
            "bytes left in input buffer: %d",
            v4);
        goto LABEL_33;
      }
    }
    else
    {
      gst_buffer_unmap(in_buf, v100);
      if ( decodeready[0] == 0 )
        return v6;
      in_buf = NULL;
LABEL_33:
      v15 = TwcDolbyDecoderApi_udc_processtimeslice(
              *(guint32 *)(*(guint32 *)(v2 + 688) + 520),
              *(guint32 *)(v2 + 688) + 532);
      if ( v15 != 0 && _gst_debug_min != 0 )
        gst_debug_log(
          dbydec_debug,
          1,
          "TwcDbyDec.c",
          "twc_dby_dec_handle_frame",
          1362,
          v2,
          "processtimeslice error: %d",
          v15);
      v16 = *(guint32 *)(v2 + 576);
      v17 = *(guint32 *)(v2 + 584);
      v105[0] = 0;
      v18 = *(guint32 *)(v2 + 620);
      if ( v18 == 0 )
      {
        v87 = v16;
        v84 = v17;
        v25 = gst_buffer_pool_new();
        *(guint32 *)(v2 + 620) = v25;
        gst_object_set_name(v25, "DolbyDecoderPool");
        v26 = gst_buffer_pool_get_config(*(guint32 *)(v2 + 620));
        bsi_4 = v84 * 1536 * v87;
        v88 = gst_pad_get_current_caps(*(guint32 *)(v2 + 188));
        gst_buffer_pool_config_set_params(v26, v88, bsi_4, 1, 0);
        gst_mini_object_unref(v88);
        gst_allocation_params_init(&v115);
        v116 = 31;
        v117 = 0;
        v118 = 0;
        v115 = 0;
        gst_buffer_pool_config_set_allocator(v26, 0, &v115);
        gst_buffer_pool_set_config(*(guint32 *)(v2 + 620), v26);
        gst_buffer_pool_set_active(*(GstBufferPool **)(v2 + 620), TRUE);   /* 4443c2..4443d3 */
        v18 = *(guint32 *)(v2 + 620);
      }
      gst_buffer_pool_acquire_buffer(v18, v105, 0);
      v19 = v105[0];
      gst_buffer_map(v105[0], &out_map, GST_MAP_READWRITE);
      (*(void (__cdecl **)(int, int))(v2 + 752))(v2, (int)out_map.data);
      QueryPerformanceCounter(&PerformanceCount);
      v20 = PerformanceCount.QuadPart - tsa.QuadPart;
      if ( ticksPerSec == 0 )
        QueryPerformanceFrequency((LARGE_INTEGER *)&ticksPerSec);
      v22 = 1000000 * v20 / ticksPerSec;
      v23 = *(guint64 *)(v2 + 696) + v22;
      *(guint64 *)(v2 + 696) = v23;
      *(guint32 *)(v2 + 716) = v22;
      *(guint32 *)(v2 + 712) += 1;
      if ( *(gint32 *)(v2 + 712) > 30 )
      {
        if ( dbydec_debug->threshold > 3 )
        {
          v102 = v23 - *(guint64 *)(v2 + 704);   /* 64-bit difference (SSE2 pair in the binary) */
          g_printerr(
            "DolbyDec CPU: %5.3f ms/frame, %5.3f%%\n",
            (double)v102 / 31.0 / 1000.0,
            (double)v102 * 100.0 / 1000000.0 * 31.25 / 31.0);
          v23 = *(guint64 *)(v2 + 696);
        }
        *(guint64 *)(v2 + 704) = v23;
        *(guint32 *)(v2 + 712) = 0;
      }
      gst_buffer_unmap(v19, &out_map);
      v6 = gst_audio_decoder_finish_frame(bdec, v19, 1);
    }
    if ( v4 > 0 )
      continue;
    break;
  }
  if ( in_buf != NULL )
    goto LABEL_47;
  return v6;
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_get_type
 * ADDRESS  : 0x00444480 .. 0x00444509   (IDA ea 0x444480)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:257   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xfd611
 * STATUS   : ok (hexrays)
 * SUMMARY  : G_DEFINE_TYPE-style lazy GType registration of "TwcDbyDec"
 * ========================================================================= */
GType twc_dby_dec_get_type(void)
{
  int v1;
  int type;
  int v3;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v1 = g_intern_static_string("TwcDbyDec");
    type = gst_audio_decoder_get_type();
    v3 = g_type_register_static_simple(type, v1, 384, twc_dby_dec_class_intern_init, 760, twc_dby_dec_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v3);
  }
  return g_define_type_id__volatile;
}

/* ===========================================================================
 * FUNCTION : twc_dby_dec_install
 * ADDRESS  : 0x0044450c .. 0x00444577   (IDA ea 0x44450c)
 * SOURCE   : ../I2jGstLib/TwcDbyDec.c:1751   (CU ../I2jGstLib/TwcDbyDec.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xfd6fa
 * STATUS   : ok (hexrays)
 * SUMMARY  : one-time element registration helper
 * ========================================================================= */
void twc_dby_dec_install(void)
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twc_dby_dec",
         "Dolby Audio Encoder",
         twc_dby_dec_plugin_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install twc_dby_end\n");
}


/* [ARG-COUNT-RECOVERED] the old-style () cast calls group0_refine.py wrapped here are now typed calls with arguments taken from the disassembly (addresses cited inline). */
