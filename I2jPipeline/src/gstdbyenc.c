/* ===========================================================================
 * gstdbyenc.c -- dbyenc GStreamer element: Dolby Digital (AC-3) audio encoder (GstAudioEncoder subclass wrapping the TWC Ac3Enc)
 * GStreamer element "dbyenc" ("GstDbyEnc", origin http://weather.com/): a
 * GstAudioEncoder subclass that encodes PCM to Dolby Digital (AC-3) through the
 * in-house TwcAc3Enc (I2jGstLib/DolbyEncoder/TwcAc3Enc.c). Output caps
 * "audio/x-ac3"; input is linear PCM (gst_dby_enc_getcaps).
 *
 * ELEMENT PROPERTIES -- 42 GObject properties (PROP_* ids are the file-local
 * enum, DWARF; install order == id). The complete id list is in the
 * "File-local enum" block of src/gstdbyenc.c; the property names/nicks/nicks
 * recovered from the g_param_spec_* calls are:
 *
 *   debug-str        "debug command"    -- PROP_DEBUG_STR command string
 *   bitstream-mode                      -- enum (PROP_BITSTREAM_MODE)
 *   dialnorm / "dial-norm"      uint  0..31     default 24  ("Dialog normalization in -db")
 *   center-mix-level                    -- enum
 *   surround-mix-level   "Surround Downmix level"      enum
 *   dolby-surround-mode "Dolby surround mode"         enum
 *   production-mix-level "Production mixing level"    uint 0..31   default 25
 *   extended-bitstream-1 "Extended bitstream 1"       boolean, default TRUE
 *   LtRt-center-mix-level / LtRt-surround-mix-level   enums, default 4
 *   LoRo-center-mix-level / LoRo-surround-mix-level   enums, default 4
 *   extended-bitstream-2 "Extended bitstream 2"       boolean, default TRUE
 *   dolby-surround-ex-mode / dolby-headphone-mode     enums, default 0
 *   surround-phase-shift "90 degree phase shift"      boolean, default FALSE
 *   surround-attenuation-filter                       boolean, default FALSE
 *   DRC-line-profile / DRC-RF-profile                enums, default 1
 *   bitrate "bit-rate"   uint 32000..640000  default 448000
 *   fixed-stereo-enc     boolean, default FALSE
 *   adc-type, bandwidth-filter, channel-bandwidth, channel-map, channel-mask,
 *   coding-mode, copyrighted, coupling, dec-acmod, dec-lfeon, deemphasis-filter,
 *   delay, dialnorm, lang, pcm-delay, byte-swap-ac3 ... (remaining ids of the
 *   42-entry PROP_* enum; enum-typed specs use lazy GEnumValue registrations
 *   "enum_type_46788..." compiler statics)
 *
 * DRC modes / downmix selectors use the GEnumValue tables ("GstDbyEncDrcOpt"
 * etc.); "auto" is the automatic DRC option. dec-acmod/dec-lfeon mirror the
 * decoder status; byte-swap-ac3 toggles endian swap of the bitstream.
 *
 * gst_dby_enc_handle_frame pushes PCM through the encoder and emits A/52
 * frames ("Preparing..."-style debug via PROP_DEBUG_STR); pre_push tags output
 * buffers; sink_event handles EOS/flush. twc_dby_enc_install() registers the
 * element; twc_dby_enc_plugin_init is the GstPluginInit entry.
 *
 * Traceability: DWARF CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c; instance struct
 * GstDbyEnc (gstdbyenc.h) + channel-map table DbyChanMapEnt (declared in this
 * .c at line 40).
 *
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jGstLib/DolbyEncoder/gstdbyenc.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/gstdbyenc.c
 * ========================================================================= */

#include <glib.h>
#include <gst/gst.h>
#include <gst/audio/audio.h>
#include <gst/audio/gstaudioencoder.h>
#include <string.h>        /* memcpy */
#include "gstdbyenc.h"
#include "TwcA52b.h"       /* TwcA52b_DumpMeta / TwcA52b_ParseBsi (CU line table) */
#include "TwcGstUtil.h"    /* TwcGstUtil_GetProperty (CU line table) */

/* ---- file-scope objects (DWARF DW_TAG_variable) ----
 * 16 DISTINCT GEnum lazy-registration caches + GEnumValue tables (DWARF names
 * each pair enum_type/enum_values; IDA disambiguates enum_type_46788..
 * enum_type_46863 / enum_values_46789..enum_values_46864).  The LoRo property
 * blocks REUSE the LxRx pair (enum_type_46818/46823) and the three DRC-profile
 * blocks REUSE the DrcOpt pair (enum_type_46843) -- that reuse is binary
 * behavior and is preserved in gst_dby_enc_class_intern_init below.  Table and
 * struct contents are recovered VERBATIM from the PE image at the DW_OP_addr
 * VAs (scripts/dwarf_tables.py + scripts/tables_generated.txt). */

static GType enum_type_46788;  /* DWARF gstdbyenc.c:1195  VA 0x4d5404 (.bss) */
static const GEnumValue enum_values_46789[10] = {  /* DWARF :1197  VA 0x49aac0 (.rdata) */
  { 0, "Main audio service", "CM" },
  { 1, "Main audio service minus dialogue", "ME" },
  { 2, "Associated service: Visually Impaired", "VI" },
  { 3, "Associated service: Hearing Impaired", "HI" },
  { 4, "Associated service: Dialogue", "D" },
  { 5, "Associated service: Commentary", "C" },
  { 6, "Associated service: Emergency", "E" },
  { 7, "Associated service: Voiceover", "VO" },
  { 7, "Main audio service: Karaoke", "K" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46793;  /* DWARF :1218  VA 0x4d5408 (.bss) */
static const GEnumValue enum_values_46794[4] = {  /* DWARF :1220  VA 0x49ab60 (.rdata) */
  { 0, "0.707", "-3" },
  { 1, "0.596", "-4.5" },
  { 2, "0.5", "-6" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46798;  /* DWARF :1235  VA 0x4d540c (.bss) */
static const GEnumValue enum_values_46799[5] = {  /* DWARF :1237  VA 0x49aba0 (.rdata) */
  { 0, "0.707", "-3" },
  { 1, "0.5", "-6" },
  { 2, "0.0", "off" },
  { 2, "0.0", "-inf" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46803;  /* DWARF :1253  VA 0x4d5410 (.bss) */
static const GEnumValue enum_values_46804[4] = {  /* DWARF :1255  VA 0x49ac40 (.rdata) */
  { 0, "Not indicated", "NI" },
  { 1, "Not encoded in Dolby Surround", "off" },
  { 2, "Encoded in Dolby Surround", "on" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46808;  /* DWARF :1270  VA 0x4d5414 (.bss) */
static const GEnumValue enum_values_46809[4] = {  /* DWARF :1272  VA 0x49acc0 (.rdata) */
  { 0, "Not indicated", "NI" },
  { 1, "Large room, X-curve monitor", "large" },
  { 2, "Small room, flat monitor", "small" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46813;  /* DWARF :1287  VA 0x4d5418 (.bss) */
static const GEnumValue enum_values_46814[7] = {  /* DWARF :1289  VA 0x49ad60 (.rdata) */
  { 0, "Not indicated", "NI" },
  { 1, "Lt/Rt downmix preferred", "LtRt" },
  { 2, "Lo/Ro downmix preferred", "LoRo" },
  { 1, "Pro Logic", "PL" },
  { 2, "Stereo", "stereo" },
  { 3, "Pro Logic II", "PLII" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46818;  /* DWARF :1308  VA 0x4d541c (.bss)  (LxRx + LoRo C reuse) */
static const GEnumValue enum_values_46819[10] = {  /* DWARF :1310  VA 0x49ade0 (.rdata) */
  { 0, "1.414", "3" },
  { 1, "1.189", "1.5" },
  { 2, "1.0", "0" },
  { 3, "0.841", "-1.5" },
  { 4, "0.707", "-3" },
  { 5, "0.595", "-4.5" },
  { 6, "0.5", "-6" },
  { 7, "0.0", "-8" },
  { 7, "0.0", "-inf" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46823;  /* DWARF :1331  VA 0x4d5420 (.bss)  (LxRx + LoRo S reuse) */
static const GEnumValue enum_values_46824[7] = {  /* DWARF :1333  VA 0x49ae60 (.rdata) */
  { 3, "0.841", "-1.5" },
  { 4, "0.707", "-3" },
  { 5, "0.595", "-4.5" },
  { 6, "0.5", "-6" },
  { 7, "0.0", "-8" },
  { 7, "0.0", "-inf" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46828;  /* DWARF :1351  VA 0x4d5424 (.bss) */
static const GEnumValue enum_values_46829[4] = {  /* DWARF :1353  VA 0x49af00 (.rdata) */
  { 0, "Not indicated", "NI" },
  { 1, "Not encoded in Dolby Surround EX", "off" },
  { 2, "Encoded in Dolby Surround EX", "on" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46833;  /* DWARF :1368  VA 0x4d5428 (.bss) */
static const GEnumValue enum_values_46834[4] = {  /* DWARF :1370  VA 0x49af60 (.rdata) */
  { 0, "Not indicated", "NI" },
  { 1, "Dolby Heaphone Mode off", "off" },
  { 2, "Dolby Heaphone Mode on", "on" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46838;  /* DWARF :1385  VA 0x4d542c (.bss) */
static const GEnumValue enum_values_46839[3] = {  /* DWARF :1387  VA 0x49afc0 (.rdata) */
  { 0, "Standard", "standard" },
  { 1, "Microsoft HDCD", "HDCD" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46843;  /* DWARF :1401  VA 0x4d5430 (.bss)  (3x DRC-profile reuse) */
static const GEnumValue enum_values_46844[8] = {  /* DWARF :1403  VA 0x49b080 (.rdata) */
  { 0, "None", "none" },
  { 1, "Film Standard", "film-standard" },
  { 2, "Film Light", "film-light" },
  { 3, "Music Standard", "music-standard" },
  { 4, "Music Light", "music-light" },
  { 5, "Speech", "speech" },
  { 8, "Disabled", "default" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46848;  /* DWARF :1449  VA 0x4d5434 (.bss) */
static const GEnumValue enum_values_46849[5] = {  /* DWARF :1451  VA 0x49b120 (.rdata) */
  { 0, "48 kHz", "48" },
  { 1, "44.1 kHz", "44.1" },
  { 2, "32 kHz", "32" },
  { 8, "Auto", "auto" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46853;  /* DWARF :1468  VA 0x4d5438 (.bss) */
static const GEnumValue enum_values_46854[14] = {  /* DWARF :1470  VA 0x49b280 (.rdata) */
  { 1, "1/0 (C)", "1/0" },
  { 2, "2/0 (L, R)", "2/0" },
  { 3, "3/0 (L, C, R)", "3/0" },
  { 4, "2/1 (L, R, S)", "2/1" },
  { 5, "3/1 (L, C, R, S)", "3/1" },
  { 6, "2/2 (L, R, Ls, Rs)", "2/2" },
  { 7, "3/2 (L, C, R, Ls, Rs)", "3/2" },
  { 11, "3/0 (L, C, R, Lfe)", "3/0L" },
  { 12, "2/1 (L, R, S, Lfe)", "2/1L" },
  { 13, "3/1 (L, C, R, S, Lfe)", "3/1L" },
  { 14, "2/2 (L, R, Ls, Rs, Lfe)", "2/2L" },
  { 15, "3/2 (L, C, R, Ls, Rs, Lfe)", "3/2L" },
  { 99, "Auto", "auto" },
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46858;  /* DWARF :1498  VA 0x4d543c (.bss) */
static const GEnumValue enum_values_46859[18] = {  /* DWARF :1500  VA 0x49b4c0 (.rdata) */
  { 0, "Sample rate x 73/512", "0" },
  { 1, "Sample rate x 85/512", "1" },
  { 2, "Sample rate x 97/512", "2" },
  { 3, "Sample rate x 109/512", "3" },
  { 4, "Sample rate x 121/512", "4" },
  { 5, "Sample rate x 133/512", "5" },
  { 6, "Sample rate x 145/512", "6" },
  { 7, "Sample rate x 157/512", "7" },
  { 8, "Sample rate x 169/512", "8" },
  { 9, "Sample rate x 181/512", "9" },
  { 10, "Sample rate x 193/512", "10" },
  { 11, "Sample rate x 205/512", "11" },
  { 12, "Sample rate x 217/512", "12" },
  { 13, "Sample rate x 229/512", "13" },
  { 14, "Sample rate x 241/512", "14" },
  { 15, "Sample rate x 253/512", "15" },
  { -1, "Auto", "auto" },  /* 0xffffffff */
  { 0, NULL, NULL },  /* terminator */
};
static GType enum_type_46863;  /* DWARF :1530  VA 0x4d5440 (.bss) */
static const GEnumValue enum_values_46864[18] = {  /* DWARF :1532  VA 0x49b5e0 (.rdata) */
  { 0, "Sample rate x 37/512", "0" },
  { 1, "Sample rate x 49/512", "1" },
  { 2, "Sample rate x 61/512", "2" },
  { 3, "Sample rate x 73/512", "3" },
  { 4, "Sample rate x 85/512", "4" },
  { 5, "Sample rate x 97/512", "5" },
  { 6, "Sample rate x 109/512", "6" },
  { 7, "Sample rate x 121/512", "7" },
  { 8, "Sample rate x 133/512", "8" },
  { 9, "Sample rate x 145/512", "9" },
  { 10, "Sample rate x 157/512", "10" },
  { 11, "Sample rate x 169/512", "11" },
  { 12, "Sample rate x 181/512", "12" },
  { 13, "Sample rate x 193/512", "13" },
  { 14, "Sample rate x 205/512", "14" },
  { 15, "Sample rate x 217/512", "15" },
  { -1, "Auto", "auto" },  /* 0xffffffff */
  { 0, NULL, NULL },  /* terminator */
};
static volatile gsize g_define_type_id__volatile;  /* DWARF None:219  */
static const DbyChanMapEnt dby_chan_map[13] = {  /* DWARF :57  VA 0x49a7e0 (.rdata) */
  { 0x4ULL,   { 2, -3, -3, -3,  -3,  -3}, 1, 0 },
  { 0x3ULL,   { 0,  1, -3, -3,  -3,  -3}, 2, 0 },
  { 0x7ULL,   { 0,  1,  2, -3,  -3,  -3}, 3, 0 },
  { 0x103ULL, { 0,  1, -3, -3,   8,  -3}, 4, 0 },
  { 0x107ULL, { 0,  1,  2, -3,   8,  -3}, 5, 0 },
  { 0xc03ULL, { 0,  1, -3, -3,  10,  11}, 6, 0 },
  { 0xc07ULL, { 0,  1,  2, -3,  10,  11}, 7, 0 },
  { 0xfULL,   { 0,  1,  2,  3,  -3,  -3}, 3, 1 },
  { 0x10bULL, { 0,  1, -3,  3,   8,  -3}, 4, 1 },
  { 0x10fULL, { 0,  1,  2,  3,   8,  -3}, 5, 1 },
  { 0xc0bULL, { 0,  1, -3,  3,  10,  11}, 6, 1 },
  { 0xc0fULL, { 0,  1,  2,  3,  10,  11}, 7, 1 },
  { 0x3fULL,  { 0,  1,  2,  3,   4,   5}, 7, 1 },
};
static GstStaticPadTemplate src_factory = {  /* DWARF :203  VA 0x48d600 (.data) */
  "src",   /* name_template (0x49a70b) */
  1,       /* direction = GST_PAD_SRC (this build: GST_PAD_SRC=1, GST_PAD_SINK=2) */
  0,       /* presence = GST_PAD_ALWAYS */
  { NULL,  /* static_caps.caps */
    "audio/x-ac3",  /* static_caps.string (0x49a4dc) -- the encoder's SRC pad
                     * outputs AC-3 (PE bytes at 0x48d610) */
    { 0, 0, 0, 0 } },
};
static GstStaticPadTemplate sink_factory = {  /* DWARF :209  VA 0x48d640 (.data) */
  "sink",  /* name_template (0x49a70f) */
  2,       /* direction = GST_PAD_SINK */
  0,       /* presence = GST_PAD_ALWAYS */
  { NULL,  /* static_caps.caps */
    "audio/x-raw, format = (string) { S8LE, S16LE, S32LE } , layout = (string) interleaved, rate = (int) { 32000, 44100, 48000 }, channels = (int) [ 1, 6 ]",
    { 0, 0, 0, 0 } },
};
static GstDebugCategory * dbyenc_debug;  /* DWARF None:215  */
static gpointer parent_class;  /* DWARF None:219  */
/* GCC's CSWTCH table for a switch on the sample width (8..16 bits) in
 * gst_dby_enc_apply_parameters, .rdata 0x49a900 = {1,6,6,6,6,6,6,6,4}:
 * 8 -> 1, 16 -> 4, anything else 6 (the switch's default).  Ints, not
 * strings; stored at encoder offset 0x220 (435a6f). */
static const int CSWTCH_91[9] = { 1, 6, 6, 6, 6, 6, 6, 6, 4 };

/* ---- file-static functions (forward declarations) ---- */

static gboolean gst_dby_enc_apply_parameters(TwcOutMgr *self, GstAudioInfo *info);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:468 */
static void gst_dby_enc_class_intern_init(gpointer klass);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:219 */
static void gst_dby_enc_finalize(GObject * object);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:298 */
static void gst_dby_enc_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:2004 */
static GstCaps * gst_dby_enc_getcaps(GstAudioEncoder * enc, GstCaps * filter);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:377 */
static GstFlowReturn gst_dby_enc_handle_frame(GstAudioEncoder * enc, GstBuffer * buffer);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:803 */
static void gst_dby_enc_init(GstDbyEnc * dbyenc);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:283 */
static GstFlowReturn gst_dby_enc_pre_push(GstAudioEncoder * enc, GstBuffer * * buffer);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:996 */
static gboolean gst_dby_enc_set_format(GstAudioEncoder * enc, GstAudioInfo * info);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:680 */
static void gst_dby_enc_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1788 */
static gboolean gst_dby_enc_sink_event(GstAudioEncoder * enc, GstEvent * event);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:703 */
static gboolean gst_dby_enc_start(GstAudioEncoder * enc);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:306 */
static gboolean gst_dby_enc_stop(GstAudioEncoder * enc);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:330 */

/* File-local enum (DWARF ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1130): kept .c-local as in the original
 * build -- its enumerator names collide with other TUs' copies. */
enum {
    PROP_0 = 0,
    PROP_DEBUG_STR = 1,
    PROP_BITSTREAM_MODE = 2,
    PROP_DIALNORM = 3,
    PROP_CMIXLEVEL = 4,
    PROP_SURMIXLEVEL = 5,
    PROP_DSURMODE = 6,
    PROP_AUDPRODINFO = 7,
    PROP_MIXINGLEVEL = 8,
    PROP_ROOMTYPE = 9,
    PROP_COPYRIGHT = 10,
    PROP_ORIGINALBS = 11,
    PROP_XBSI1EX = 12,
    PROP_DMIXMODE = 13,
    PROP_LTRTCMIXLEVEL = 14,
    PROP_LTRTSMIXLEVEL = 15,
    PROP_LOROCMIXLEVEL = 16,
    PROP_LOROSMIXLEVEL = 17,
    PROP_XBSI2EX = 18,
    PROP_DSUREXMODE = 19,
    PROP_DHEADPHONEMODE = 20,
    PROP_ADCONVTYPE = 21,
    PROP_USEDEEMPH = 22,
    PROP_USEPHASE90 = 23,
    PROP_BWFILTINUSE = 24,
    PROP_LFEFILTINUSE = 25,
    PROP_DCFILTINUSE = 26,
    PROP_SURATTON = 27,
    PROP_DRCOPT = 28,
    PROP_DCOMP = 29,
    PROP_CCOMP = 30,
    PROP_BITRATE = 31,
    PROP_SAMPRATEOPT = 32,
    PROP_CODINGMODEOPT = 33,
    PROP_AUDBWCODE = 34,
    PROP_COUPLINGOPT = 35,
    PROP_CHANMAP = 36,
    PROP_BYTESWAPOUTPUT = 37,
    PROP_PCMDELAY = 38,
    PROP_DEC_ACMOD = 39,
    PROP_DEC_LEFON = 40,
    PROP_FIXED_STEREO_ENC = 41,
    PROP_LANG = 42,
};

/* ===========================================================================
 * FUNCTION : gst_dby_enc_init
 * ADDRESS  : 0x00435a0c .. 0x00435a42   (IDA ea 0x435a0c)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:283   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xc63aa
 * STATUS   : ok (hexrays)
 * SUMMARY  : instance init: encoder defaults
 * ========================================================================= */
static void gst_dby_enc_init(GstDbyEnc * dbyenc)
{
  TwcCcQueue *type;

  type = (TwcCcQueue *)gst_audio_encoder_get_type();
  g_type_check_instance_cast((TwcOutMgr *)dbyenc, type);
  TwcAc3Enc_Init(&dbyenc->twcAc3Enc);
  dbyenc->pcm_delay = 68;
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_apply_parameters
 * ADDRESS  : 0x00435a44 .. 0x00435eb4   (IDA ea 0x435a44)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:468   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xc641d
 * STATUS   : ok (hexrays)
 * SUMMARY  : push the 42 property values into the TwcAc3Enc configuration for the negotiated GstAudioInfo
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: gboolean gst_dby_enc_apply_parameters(GstDbyEnc * self, GstAudioInfo * info))
 * ========================================================================= */
static gboolean gst_dby_enc_apply_parameters(TwcOutMgr *self, GstAudioInfo *info)
{
  int *audio_info;
  int v4;
  int v5;
  int v7;
  const DbyChanMapEnt *v8;
  int v9;
  int v10;
  int v11;
  int v12;
  int v13;
  int g_class_low;
  int v15;
  int v16;
  int v17;
  int v18;
  int v19;
  int g_class_high;
  int v21;
  int ref_count_low;
  int v23;
  int v24;
  int v25;
  int v26;
  TwcCcQueue *v27;
  int v28;
  TwcCcQueue *type;
  int v30; // [esp+2Ch] [ebp-30h]
  gint64 channel_mask; // [esp+30h] [ebp-2Ch]

  audio_info = (int *)info;
  if ( info == NULL )
  {
    type = (TwcCcQueue *)gst_audio_encoder_get_type();
    g_type_check_instance_cast(self, type);
    audio_info = (int *)gst_audio_encoder_get_audio_info((GstAudioEncoder *)self);
  }
  v4 = *(guint32 *)(*audio_info + 20);
  if ( (unsigned int)(v4 - 8) <= 8 )
  {
    self[34].base.g_type_instance.g_class = (GTypeClass *)(gintptr)CSWTCH_91[v4 - 8];
    v5 = audio_info[4];
    if ( v5 != 1 )
      goto LABEL_5;
LABEL_20:
    v7 = 0;
    goto LABEL_21;
  }
  self[34].base.g_type_instance.g_class = (GTypeClass *)6;
  v5 = audio_info[4];
  if ( v5 == 1 )
    goto LABEL_20;
LABEL_5:
  /* 435a81..435a9b: (info->position, info->channels, FALSE, &channel_mask) */
  gst_audio_channel_positions_to_mask((const GstAudioChannelPosition *)(audio_info + 6), v5, FALSE,
                                      (guint64 *)&channel_mask);
  switch ( channel_mask )
  {
    case 4LL:
      v7 = 0;
      break;
    case 3LL:
      v7 = 1;
      break;
    case 7LL:
      v7 = 2;
      break;
    case 259LL:
      v7 = 3;
      break;
    case 263LL:
      v7 = 4;
      break;
    case 3075LL:
      v7 = 5;
      break;
    case 3079LL:
      v7 = 6;
      break;
    case 15LL:
      v7 = 7;
      break;
    case 267LL:
      v7 = 8;
      break;
    case 271LL:
      v7 = 9;
      break;
    case 3083LL:
      v7 = 10;
      break;
    case 3087LL:
      v7 = 11;
      break;
    case 63LL:
      v7 = 12;
      break;
    default:
      return 0;
  }
LABEL_21:
  v8 = &dby_chan_map[v7];
  v9 = v4 + 7;
  if ( self[47].bin != NULL )
  {
    if ( v4 >= 0 )
      v9 = v4;
    v13 = v9 >> 3;
    g_class_low = LOBYTE(self[48].base.g_type_instance.g_class);
    v15 = g_class_low * v13;
    if ( v5 < g_class_low )
      v15 = 0;
    self[32].base.qdata = (GData *)v15;
    v16 = ((guint8)((gsize)(self[48].base.g_type_instance.g_class) >> 8));
    v17 = v16 * v13;
    if ( v5 < v16 )
      v17 = 0;
    self[32].bin = (GstBin *)v17;
    v18 = ((guint8)((gsize)(self[48].base.g_type_instance.g_class) >> 16));
    v19 = v18 * v13;
    if ( v5 < v18 )
      v19 = 0;
    self[33].base.g_type_instance.g_class = (GTypeClass *)v19;
    g_class_high = HIBYTE(self[48].base.g_type_instance.g_class);
    v21 = g_class_high * v13;
    if ( v5 < g_class_high )
      v21 = 0;
    *(guint *)&self[33].base.ref_count = v21;
    ref_count_low = LOBYTE(self[48].base.ref_count);
    v23 = ref_count_low * v13;
    if ( v5 < ref_count_low )
      v23 = 0;
    self[33].base.qdata = (GData *)v23;
    v24 = ((guint8)((gsize)(self[48].base.ref_count) >> 8));
    v25 = v24 * v13;
    if ( v5 < v24 )
      v25 = 0;
    self[33].bin = (GstBin *)v25;
  }
  else
  {
    v30 = v4 / 8;
    v10 = 0;
    v11 = v8->dby_order[0];
    if ( v11 < 0 )
      goto LABEL_54;
LABEL_23:
    if ( v5 == 1 )
    {
      v28 = 0;
    }
    else
    {
      if ( v5 <= 0 )
      {
        if ( v5 == 0 )
          return 0;
        v12 = 0;
      }
      else
      {
        v12 = 0;
        if ( audio_info[6] != v11 )
        {
          while ( ++v12 != v5 )
          {
            if ( audio_info[v12 + 6] == v11 )
              goto LABEL_50;
          }
          return 0;
        }
      }
LABEL_50:
      v28 = v30 * v12;
    }
    for ( *((guint32 *)&self[32].base.qdata + v10) = v28; ++v10 != 6; *((guint32 *)&self[32].base.qdata + v10) = 0 )
    {
      v11 = v8->dby_order[v10];
      if ( v11 >= 0 )
        goto LABEL_23;
LABEL_54:
      ;
    }
  }
  *(guint *)&self[43].base.ref_count = v8->acmod;
  self[43].base.g_type_instance.g_class = (GTypeClass *)v8->lfe;
  TwcAc3EncConfig_SetSampleRate((TwcAc3EncConfig *)&self[36].base.ref_count, audio_info[3]);
  TwcAc3Enc_BuildSipPrms((TwcAc3Enc *)&self[36].base.ref_count);
  self[34].bin = (GstBin *)TwcAc3EncConfig_GetEncOutBytes((TwcAc3EncConfig *)&self[36].base.ref_count);
  if ( self[42].base.qdata == (GData *)1 )
  {
    self[35].base.qdata = (GData *)(192 * TwcAc3EncConfig_GetEncBitRate((TwcAc3EncConfig *)&self[36].base.ref_count));
    self[36].base.g_type_instance.g_class = NULL;
    self[35].bin = NULL;
  }
  v26 = audio_info[3];
  *(guint64 *)&self[35].base.g_type_instance.g_class = 1000000000
                                                    * ((gint64)self[71].base.g_type_instance.g_class
                                                     + self[34].base.ref_count)
                                                    / v26;
  {
    /* 435d39..435d8d: latency = scale_int(1536, GST_SECOND, rate) + the
     * 64-bit value just stored at self+0x230; min == max. */
    GstClockTime lat = gst_util_uint64_scale_int((guint64)1536, 1000000000, v26)
                     + *(guint64 *)&self[35].base.g_type_instance.g_class;
    v27 = (TwcCcQueue *)gst_audio_encoder_get_type();
    gst_audio_encoder_set_latency((GstAudioEncoder *)g_type_check_instance_cast((GTypeInstance *)self, (GType)v27),
                                  lat, lat);
  }
  self[32].base.g_type_instance.g_class = NULL;
  return 1;
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_class_intern_init
 * ADDRESS  : 0x00435eb4 .. 0x00436e1a   (IDA ea 0x435eb4)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:219   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xc6c1f
 * STATUS   : ok (hexrays)
 * SUMMARY  : GClassInitFunc: parent class cache + GstAudioEncoder vfuncs (start/stop/set_format/getcaps/handle_frame/pre_push/sink_event/finalize) + get/set_property + the property table
 * ========================================================================= */
static void gst_dby_enc_class_intern_init(gpointer klass)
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
  int v14;
  int v15;
  int v16;
  int v17;
  int v18;
  int v19;
  int v20;
  int v21;
  int v22;
  int v23;
  int v24;
  int v25;
  int v26;
  int v27;
  int v28;
  int v29;
  int v30;
  int v31;
  int v32;
  int v33;
  int v34;
  int v35;
  int v36;
  int v37;
  int v38;
  int v39;
  int v40;
  int v41;
  int v42;
  int v43;
  int v44;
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
  int v56;
  int v57;
  int v58;
  int v59;
  int v60;
  int v61;
  int v62;
  int v63;
  int v64;

  parent_class = (gpointer)g_type_class_peek_parent((int)klass);
  if ( dbyenc_debug == NULL )
    dbyenc_debug = (GstDebugCategory *)_gst_debug_category_new("dbyenc", 0, "Dolby encoding element");
  *((guint32 *)klass + 6) = gst_dby_enc_finalize;
  *((guint32 *)klass + 3) = gst_dby_enc_set_property;
  *((guint32 *)klass + 4) = gst_dby_enc_get_property;
  v1 = g_param_spec_string("debug-str", "debug-str", "debug command", "", 2);
  g_object_class_install_property((int)klass, 1, v1);
  v2 = enum_type_46788;
  if ( enum_type_46788 == 0 )
  {
    v2 = g_enum_register_static("GstDbyEncBitstreamMode", enum_values_46789);
    enum_type_46788 = v2;
  }
  v3 = g_param_spec_enum("bitstream-mode", "Type of content", "Type of content", v2, 0, 227);
  g_object_class_install_property((int)klass, 2, v3);
  v4 = g_param_spec_uint("dialnorm", "dial-norm", "Dialog normalization in -db", 0, 31, 24, 227);
  g_object_class_install_property((int)klass, 3, v4);
  v5 = enum_type_46793;
  if ( enum_type_46793 == 0 )
  {
    v5 = g_enum_register_static("GstDbyEncCMixLevel", enum_values_46794);
    enum_type_46793 = v5;
  }
  v6 = g_param_spec_enum("center-mix-level", "Center Downmix level", "Center Downmix level", v5, 0, 227);
  g_object_class_install_property((int)klass, 4, v6);
  v7 = enum_type_46798;
  if ( enum_type_46798 == 0 )
  {
    v7 = g_enum_register_static("GstDbyEncSurMixLevel", enum_values_46799);
    enum_type_46798 = v7;
  }
  v8 = g_param_spec_enum(
         "surround-mix-level",
         "Surround Downmix level",
         "Surround Downmix level",
         v7,
         0,
         227);
  g_object_class_install_property((int)klass, 5, v8);
  v9 = enum_type_46803;
  if ( enum_type_46803 == 0 )
  {
    v9 = g_enum_register_static("GstDbyEncDSurMode", enum_values_46804);
    enum_type_46803 = v9;
  }
  v10 = g_param_spec_enum(
          "dolby-surround-mode",
          "Dolby surround mode",
          "Dolby surround mode",
          v9,
          0,
          227);
  g_object_class_install_property((int)klass, 6, v10);
  v11 = g_param_spec_boolean("production-info", "Production info", "Production info", 1, 227);
  g_object_class_install_property((int)klass, 7, v11);
  v12 = g_param_spec_uint(
          "production-mix-level",
          "Production mixing level",
          "Production mixing level in -db",
          0,
          31,
          25,
          227);
  g_object_class_install_property((int)klass, 8, v12);
  v13 = enum_type_46808;
  if ( enum_type_46808 == 0 )
  {
    v13 = g_enum_register_static("GstDbyEncRoomType", enum_values_46809);
    enum_type_46808 = v13;
  }
  v14 = g_param_spec_enum("room-type", "Room type", "Room type", v13, 2, 227);
  g_object_class_install_property((int)klass, 9, v14);
  v15 = g_param_spec_boolean("copyrighted", "Copyrighted", "Copyrighted", 1, 227);
  g_object_class_install_property((int)klass, 10, v15);
  v16 = g_param_spec_boolean("original", "Original", "Original, not copy", 1, 227);
  g_object_class_install_property((int)klass, 11, v16);
  v17 = g_param_spec_boolean(
          "extended-bitstream-1",
          "Extended bitstream 1",
          "Extended bitstream 1",
          1,
          227);
  g_object_class_install_property((int)klass, 12, v17);
  v18 = enum_type_46813;
  if ( enum_type_46813 == 0 )
  {
    v18 = g_enum_register_static("GstDbyEncDMixMode", enum_values_46814);
    enum_type_46813 = v18;
  }
  v19 = g_param_spec_enum("preferred-downmix", "Preferred downmix", "Preferred downmix", v18, 0, 227);
  g_object_class_install_property((int)klass, 13, v19);
  v20 = enum_type_46818;
  if ( enum_type_46818 == 0 )
  {
    v20 = g_enum_register_static("GstDbyEncLxRxCMixLevel", enum_values_46819);
    enum_type_46818 = v20;
  }
  v21 = g_param_spec_enum(
          "LtRt-center-mix-level",
          "LtRt center mix level",
          "LtRt center mix level",
          v20,
          4,
          227);
  g_object_class_install_property((int)klass, 14, v21);
  v22 = enum_type_46823;
  if ( enum_type_46823 == 0 )
  {
    v22 = g_enum_register_static("GstDbyEncLxRxSMixLevel", enum_values_46824);
    enum_type_46823 = v22;
  }
  v23 = g_param_spec_enum(
          "LtRt-surround-mix-level",
          "LtRt surround mix level",
          "LtRt surround mix level",
          v22,
          4,
          227);
  g_object_class_install_property((int)klass, 15, v23);
  v24 = enum_type_46818;
  if ( enum_type_46818 == 0 )
  {
    v24 = g_enum_register_static("GstDbyEncLxRxCMixLevel", enum_values_46819);  /* REUSED cache/table (binary behavior) */
    enum_type_46818 = v24;
  }
  v25 = g_param_spec_enum(
          "LoRo-center-mix-level",
          "LoRo center mix level",
          "LoRo center mix level",
          v24,
          4,
          227);
  g_object_class_install_property((int)klass, 16, v25);
  v26 = enum_type_46823;
  if ( enum_type_46823 == 0 )
  {
    v26 = g_enum_register_static("GstDbyEncLxRxSMixLevel", enum_values_46824);  /* REUSED cache/table (binary behavior) */
    enum_type_46823 = v26;
  }
  v27 = g_param_spec_enum(
          "LoRo-surround-mix-level",
          "LoRo surround mix level",
          "LoRo surround mix level",
          v26,
          4,
          227);
  g_object_class_install_property((int)klass, 17, v27);
  v28 = g_param_spec_boolean(
          "extended-bitstream-2",
          "Extended bitstream 2",
          "Extended bitstream 2",
          1,
          227);
  g_object_class_install_property((int)klass, 18, v28);
  v29 = enum_type_46828;
  if ( enum_type_46828 == 0 )
  {
    v29 = g_enum_register_static("GstDbyEncDSurExMode", enum_values_46829);
    enum_type_46828 = v29;
  }
  v30 = g_param_spec_enum(
          "dolby-surround-ex-mode",
          "Dolby surround EX mode",
          "Dolby EX surround mode",
          v29,
          0,
          227);
  g_object_class_install_property((int)klass, 19, v30);
  v31 = enum_type_46833;
  if ( enum_type_46833 == 0 )
  {
    v31 = g_enum_register_static("GstDbyEncDHeadphoneMode", enum_values_46834);
    enum_type_46833 = v31;
  }
  v32 = g_param_spec_enum(
          "dolby-headphone-mode",
          "Dolby headphone mode",
          "Dolby headphone mode",
          v31,
          0,
          227);
  g_object_class_install_property((int)klass, 20, v32);
  v33 = enum_type_46838;
  if ( enum_type_46838 == 0 )
  {
    v33 = g_enum_register_static("GstDbyEncAdcType", enum_values_46839);
    enum_type_46838 = v33;
  }
  v34 = g_param_spec_enum("adc-type", "A/D convertor type", "A/D convertor type", v33, 0, 227);
  g_object_class_install_property((int)klass, 21, v34);
  v35 = g_param_spec_boolean("deemphasis-filter", "Deemphasis filter", "Deemphasis filter", 0, 227);
  g_object_class_install_property((int)klass, 22, v35);
  v36 = g_param_spec_boolean(
          "surround-phase-shift",
          "90 degree phase shift",
          "90 degree phase shift",
          0,
          227);
  g_object_class_install_property((int)klass, 23, v36);
  v37 = g_param_spec_boolean("bandwidth-filter", "Bandwidth filter", "Bandwidth filter", 1, 227);
  g_object_class_install_property((int)klass, 24, v37);
  v38 = g_param_spec_boolean("LFE-filter", "LFE filter", "LFE filter", 1, 227);
  g_object_class_install_property((int)klass, 25, v38);
  v39 = g_param_spec_boolean("DC-filter", "DC filter", "DC filter", 1, 227);
  g_object_class_install_property((int)klass, 26, v39);
  v40 = g_param_spec_boolean(
          "surround-attenuation-filter",
          "Surround attenuation filter",
          "Surround attenuation filter",
          0,
          227);
  g_object_class_install_property((int)klass, 27, v40);
  v41 = enum_type_46843;
  if ( enum_type_46843 == 0 )
  {
    v41 = g_enum_register_static("GstDbyEncDrcOpt", enum_values_46844);
    enum_type_46843 = v41;
  }
  v42 = g_param_spec_enum("DRC-profile", "DRC profile", "Dynamic Range Control profile", v41, 1, 227);
  g_object_class_install_property((int)klass, 28, v42);
  v43 = enum_type_46843;
  if ( enum_type_46843 == 0 )
  {
    v43 = g_enum_register_static("GstDbyEncDrcOpt", enum_values_46844);  /* REUSED cache/table (binary behavior) */
    enum_type_46843 = v43;
  }
  v44 = g_param_spec_enum(
          "DRC-line-profile",
          "DRC line profile",
          "Dynamic Range Control line mode profile",
          v43,
          1,
          227);
  g_object_class_install_property((int)klass, 29, v44);
  v45 = enum_type_46843;
  if ( enum_type_46843 == 0 )
  {
    v45 = g_enum_register_static("GstDbyEncDrcOpt", enum_values_46844);  /* REUSED cache/table (binary behavior) */
    enum_type_46843 = v45;
  }
  v46 = g_param_spec_enum(
          "DRC-RF-profile",
          "DRC RF profile",
          "Dynamic Range Control RF profile",
          v45,
          1,
          227);
  g_object_class_install_property((int)klass, 30, v46);
  v47 = g_param_spec_uint(
          "bitrate",
          "bit-rate",
          "Encoder output bit rate from dolby list",
          32000,
          640000,
          448000,
          227);
  g_object_class_install_property((int)klass, 31, v47);
  v48 = enum_type_46848;
  if ( enum_type_46848 == 0 )
  {
    v48 = g_enum_register_static("GstDbyEncSampRateOpt", enum_values_46849);
    enum_type_46848 = v48;
  }
  v49 = g_param_spec_enum("sample-rate", "Sample rate", "Sample rate", v48, 8, 227);
  g_object_class_install_property((int)klass, 32, v49);
  v50 = enum_type_46853;
  if ( enum_type_46853 == 0 )
  {
    v50 = g_enum_register_static("GstDbyEnccodingModeOpt", enum_values_46854);  /* name spelled "Enccoding" in the binary */
    enum_type_46853 = v50;
  }
  v51 = g_param_spec_enum("coding-mode", "Coding mode", "Coding mode", v50, 99, 227);
  g_object_class_install_property((int)klass, 33, v51);
  v52 = enum_type_46858;
  if ( enum_type_46858 == 0 )
  {
    v52 = g_enum_register_static("GstDbyEncAudBwCode", enum_values_46859);
    enum_type_46858 = v52;
  }
  v53 = g_param_spec_enum("channel-bandwidth", "Channel bandwidth", "Channel bandwidth", v52, -1, 227);
  g_object_class_install_property((int)klass, 34, v53);
  v54 = enum_type_46863;
  if ( enum_type_46863 == 0 )
  {
    v54 = g_enum_register_static("GstDbyEncCouplingOpt", enum_values_46864);
    enum_type_46863 = v54;
  }
  v55 = g_param_spec_enum("coupling", "Coupling", "Coupling", v54, -1, 227);
  g_object_class_install_property((int)klass, 35, v55);
  v56 = g_param_spec_string("channel-map", "Channel map", "Channel map", "auto", 3);
  g_object_class_install_property((int)klass, 36, v56);
  v57 = g_param_spec_boolean("byte-swap-ac3", "Byte swap ac3", "Byte swap ac3", 0, 227);
  g_object_class_install_property((int)klass, 37, v57);
  v58 = g_param_spec_uint("pcm-delay", "pcm-delay", "Delay PCM by this many samples", 0, 1535, 68, 227);
  g_object_class_install_property((int)klass, 38, v58);
  v59 = g_param_spec_int("dec-acmod", "dec-acmod", "Coding mode before decode/downmix", -1, 7, -1, 227);
  g_object_class_install_property((int)klass, 39, v59);
  v60 = g_param_spec_int("dec-lfeon", "dec-lfeon", "LFE mode before decode/downmix", -1, 3, -1, 227);
  g_object_class_install_property((int)klass, 40, v60);
  v61 = g_param_spec_boolean(
          "fixed-stereo-enc",
          "fixed-stereo-enc",
          "Fixed stereo encoder follows",
          0,
          227);
  g_object_class_install_property((int)klass, 41, v61);
  v62 = g_param_spec_string("lang", "Language", "ISO 639 language", "eng", 3);
  g_object_class_install_property((int)klass, 42, v62);
  v63 = gst_static_pad_template_get((int)&src_factory);
  gst_element_class_add_pad_template((int)klass, v63);
  v64 = gst_static_pad_template_get((int)&sink_factory);
  gst_element_class_add_pad_template((int)klass, v64);
  gst_element_class_set_static_metadata(
    (int)klass,
    "Dolby audio encoder",
    "Codec/Encoder/Audio",
    "Encodes audio with the Dolby audio encoder",
    "Michael Rubinstein <michael.rubinstein@weather.com>");
  _gst_debug_register_funcptr((int)gst_dby_enc_start, "gst_dby_enc_start");
  *((guint32 *)klass + 62) = gst_dby_enc_start;
  _gst_debug_register_funcptr((int)gst_dby_enc_stop, "gst_dby_enc_stop");
  *((guint32 *)klass + 63) = gst_dby_enc_stop;
  _gst_debug_register_funcptr((int)gst_dby_enc_set_format, "gst_dby_enc_set_format");
  *((guint32 *)klass + 64) = gst_dby_enc_set_format;
  _gst_debug_register_funcptr((int)gst_dby_enc_handle_frame, "gst_dby_enc_handle_frame");
  *((guint32 *)klass + 65) = gst_dby_enc_handle_frame;
  _gst_debug_register_funcptr((int)gst_dby_enc_pre_push, "gst_dby_enc_pre_push");
  *((guint32 *)klass + 67) = gst_dby_enc_pre_push;
  _gst_debug_register_funcptr((int)gst_dby_enc_getcaps, "gst_dby_enc_getcaps");
  *((guint32 *)klass + 70) = gst_dby_enc_getcaps;
  _gst_debug_register_funcptr((int)gst_dby_enc_sink_event, "gst_dby_enc_sink_event");
  *((guint32 *)klass + 68) = gst_dby_enc_sink_event;
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_getcaps
 * ADDRESS  : 0x00436e1c .. 0x004371e0   (IDA ea 0x436e1c)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:377   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xc83aa
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstAudioEncoder getcaps: PCM in, audio/x-ac3 out (filtered)
 * ========================================================================= */
static GstCaps * gst_dby_enc_getcaps(GstAudioEncoder * enc, GstCaps * filter)
{
  int type;
  int v4;
  int i;
  int v6;
  int v7;
  int v8;
  int v9;
  int v10; // [esp+0h] [ebp-CCh]
  GValue *v11; // [esp+8h] [ebp-C4h]
  GParamSpec *v12; // [esp+Ch] [ebp-C0h]
  GstCaps *v13; // [esp+38h] [ebp-94h]
  GstCaps *ret; // [esp+3Ch] [ebp-90h]
  GstStructure *s; // [esp+48h] [ebp-84h]
  GstPad *pad; // [esp+4Ch] [ebp-80h]
  GValue v_list; // [esp+50h] [ebp-7Ch]
  GValue v; // [esp+68h] [ebp-64h]
  GValue v_list_0; // [esp+80h] [ebp-4Ch]
  GValue v_0; // [esp+98h] [ebp-34h]

  pad = enc->sinkpad;
  if ( gst_pad_has_current_caps(pad) != 0 )                       /* 436e3a */
  {
    ret = (GstCaps *)gst_pad_get_current_caps(pad);
  }
  else
  {
    memset(&v_list, 0, sizeof(v_list));
    memset(&v, 0, sizeof(v));
    g_value_init(&v_list, gst_value_list_get_type());              /* 436eff..436f0f */
    g_value_init(&v, G_TYPE_STRING);                               /* 436f14 (0x40) */
    g_value_set_static_string(&v, "S8LE");                         /* 436f28..436f33 */
    gst_value_list_append_value(&v_list, &v);
    g_value_set_static_string(&v, "S16LE");                        /* 436f44..436f4f */
    gst_value_list_append_value(&v_list, &v);
    g_value_set_static_string(&v, "S32LE");                        /* 436f60..436f6b */
    gst_value_list_append_value(&v_list, &v);
    g_value_unset(&v);
    s = (GstStructure *)gst_structure_new_empty("audio/x-raw");
    gst_structure_take_value(s, "format", &v_list);                /* 436f94..436fa3 */
    gst_structure_set(s, "layout", G_TYPE_STRING, "interleaved", NULL);   /* 436fa8..436fcf */
    memset(&v_list_0, 0, sizeof(v_list_0));
    memset(&v_0, 0, sizeof(v_0));
    g_value_init(&v_list_0, gst_value_list_get_type());            /* 436fef..437002 */
    g_value_init(&v_0, G_TYPE_INT);                                /* 437007 (0x18) */
    g_value_set_int(&v_0, 48000);                                  /* 43701e..437029 */
    gst_value_list_append_value(&v_list_0, &v_0);
    g_value_unset(&v_0);
    gst_structure_take_value(s, "rate", &v_list_0);                /* 437042..437055 */
    ret = gst_caps_new_empty();                                    /* 43705a */
    for ( i = 11; i != -1; --i )
    {
      v6 = (dby_chan_map[i].dby_order[5] < 0x80u)
         + (dby_chan_map[i].dby_order[4] < 0x80u)
         + (dby_chan_map[i].dby_order[3] < 0x80u)
         + (dby_chan_map[i].dby_order[2] < 0x80u)
         + (dby_chan_map[i].dby_order[1] < 0x80u)
         + (dby_chan_map[i].dby_order[0] >= 0);
      v7 = gst_structure_copy(s);
      v8 = v7;
      if ( v6 == 1 )
      {
        gst_structure_set(v7, "channels", G_TYPE_INT, 1, NULL);   /* 43713b..43715e */
      }
      else
      {
        /* 43706c..4370c0: 64-bit mask from dby_chan_map[i].chan_mask (+0) */
        gst_structure_set(v8, "channels", G_TYPE_INT, v6,
                          "channel-mask", GST_TYPE_BITMASK, (guint64)dby_chan_map[i].chan_mask, NULL);
      }
      gst_caps_append_structure(ret, v8);
    }
    v9 = gst_structure_copy(s);
    /* 437176..4371ba */
    gst_structure_set(v9, "channels", G_TYPE_INT, 6,
                      "channel-mask", GST_TYPE_BITMASK, (guint64)0x3F, NULL);
    gst_caps_append_structure(ret, v9);
    gst_structure_free(s);
  }
  if ( _gst_debug_min >= 4u && &_gst_debug_min != (void *)4 )
    gst_debug_log(
      dbyenc_debug,
      5,
      "../I2jGstLib/DolbyEncoder/gstdbyenc.c",
      "gst_dby_enc_getcaps",
      459,
      pad,
      "Return caps %p",
      ret);
  v13 = gst_audio_encoder_proxy_getcaps(enc, ret, filter);         /* 436ea5..436ec2 */
  gst_mini_object_unref(ret);
  return v13;
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_set_property
 * ADDRESS  : 0x004371e0 .. 0x00437d85   (IDA ea 0x4371e0)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1788   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xc8be2
 * STATUS   : ok (hexrays)
 * SUMMARY  : GObject setter across the property table (side-effect: live re-apply to the encoder)
 * ========================================================================= */
static void gst_dby_enc_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec)
{
  int v4;
  int v5;
  TwcAc3EncConfig *v6;
  const char *v7;
  const char *v8;
  int v9;
  int v10;
  int type;
  int v12;
  const char *v13;
  char v14;
  char v15;
  int uint;
  int v17;
  int v18;
  int string;
  char *v20;
  gchar *Property;
  gchar *v22;
  char *Buffer; // [esp+44h] [ebp-68h]
  char *v24; // [esp+44h] [ebp-68h]
  char *v25; // [esp+48h] [ebp-64h]
  gboolean caps_dirty; // [esp+4Ch] [ebp-60h]
  gchar *v27; // [esp+50h] [ebp-5Ch]
  gchar *v28; // [esp+54h] [ebp-58h]
  gchar *v29; // [esp+58h] [ebp-54h]
  gchar *v30; // [esp+5Ch] [ebp-50h]
  gchar *v31; // [esp+60h] [ebp-4Ch]
  gchar *v32; // [esp+64h] [ebp-48h]
  gchar *v33; // [esp+68h] [ebp-44h]
  gchar *v34; // [esp+6Ch] [ebp-40h]
  gchar *v35; // [esp+70h] [ebp-3Ch]
  gchar *v36; // [esp+74h] [ebp-38h]
  int v37; // [esp+8Ch] [ebp-20h]

  v4 = (int)GST_DBY_ENC (object);   /* gst_dby_enc_get_type () inlined */
  v5 = v4;
  v6 = (TwcAc3EncConfig *)(v4 + 580);
  caps_dirty = *(guint32 *)(v4 + 516);
  g_mutex_lock(v4 + 12);
  switch ( prop_id )
  {
    case 1u:
      string = g_value_get_string(value);
      v25 = (char *)g_strdup(string);
      v20 = v25;
      if ( *v25 != 0 )
      {
        if ( *v25 == 32 )
        {
          v20 = v25;
          do
          {
LABEL_66:
            *v20++ = 0;
            if ( *v20 != 32 )
              break;
            *v20++ = 0;
          }
          while ( *v20 == 32 );
        }
        else
        {
          while ( *++v20 != 0 )
          {
            if ( *v20 == 32 )
              goto LABEL_66;
          }
        }
      }
      else
      {
        v20 = v25;
      }
      Buffer = v20;
      if ( g_str_has_prefix(v25, "dump") != 0 )
      {
        Property = TwcGstUtil_GetProperty((GstElement *)v5, "preferred-downmix");
        v22 = TwcGstUtil_GetProperty((GstElement *)v5, "deemphasis-filter");
        v27 = TwcGstUtil_GetProperty((GstElement *)v5, "surround-phase-shift");
        v28 = TwcGstUtil_GetProperty((GstElement *)v5, "bandwidth-filter");
        v29 = TwcGstUtil_GetProperty((GstElement *)v5, "LFE-filter");
        v30 = TwcGstUtil_GetProperty((GstElement *)v5, "DC-filter");
        v31 = TwcGstUtil_GetProperty((GstElement *)v5, "surround-attenuation-filter");
        v32 = TwcGstUtil_GetProperty((GstElement *)v5, "DRC-profile");
        v33 = TwcGstUtil_GetProperty((GstElement *)v5, "DRC-line-profile");
        v34 = TwcGstUtil_GetProperty((GstElement *)v5, "DRC-RF-profile");
        v35 = TwcGstUtil_GetProperty((GstElement *)v5, "channel-bandwidth");
        v36 = TwcGstUtil_GetProperty((GstElement *)v5, "coupling");
        v24 = TwcGstUtil_GetProperty((GstElement *)v5, "byte-swap-ac3");
        g_printerr(
          "\nDolby version  %d.%d.%d\ndelay:         %f ms.\n",
          *(guint32 *)(v5 + 804),
          *(guint32 *)(v5 + 808),
          *(guint32 *)(v5 + 812),
          (double)*(guint64 *)(v5 + 560) / 1000000.0);
        g_printerr(
          "Properties:\n"
                         "  preferred-downmix            %s\n"
                         "  deemphasis-filter            %s\n"
                         "  surround-phase-shift         %s\n"
                         "  bandwidth-filter             %s\n"
                         "  LFE-filter                   %s\n"
                         "  DC-filter                    %s\n"
                         "  surround-attenuation-filter  %s\n"
                         "  DRC-profile                  %s\n"
                         "  DRC-line-profile             %s\n"
                         "  DRC-RF-profile               %s\n"
                         "  channel-bandwidth            %s\n"
                         "  coupling                     %s\n"
                         "  byte-swap-ac3                %s\n",
          Property,
          v22,
          v27,
          v28,
          v29,
          v30,
          v31,
          v32,
          v33,
          v34,
          v35,
          v36,
          v24);
        g_free((TwcPrcMgr *)Property);
        g_free((TwcPrcMgr *)v22);
        g_free((TwcPrcMgr *)v27);
        g_free((TwcPrcMgr *)v28);
        g_free((TwcPrcMgr *)v29);
        g_free((TwcPrcMgr *)v30);
        g_free((TwcPrcMgr *)v31);
        g_free((TwcPrcMgr *)v32);
        g_free((TwcPrcMgr *)v33);
        g_free((TwcPrcMgr *)v34);
        g_free((TwcPrcMgr *)v35);
        g_free((TwcPrcMgr *)v36);
        g_free((TwcPrcMgr *)v24);
        g_printerr("Metadata:\n");
        TwcA52b_DumpMeta((TwcA52b_bsi_t *)(v5 + 1168));
      }
      else if ( g_str_has_prefix(v25, "cert") != 0 )
      {
        TwcAc3EncConfig_SetCertificationDefaults(v6);
      }
      else if ( strcmp(v25, "delay") == 0 )
      {
        v37 = 0;
        sscanf(Buffer, "%d", &v37);
        *(guint64 *)(v5 + 560) = 1000000LL * v37;
      }
      else if ( strcmp(v25, "trace") == 0 )
      {
        v37 = 1;
        sscanf(Buffer, "%x", &v37);
        *(guint32 *)(v5 + 1164) = v37;
      }
      else
      {
        g_printerr("Unknown cmd\n");
      }
      g_free((TwcPrcMgr *)v25);
      v9 = 0;
      break;
    case 2u:
      *(guint32 *)(v5 + 592) = g_value_get_enum(value);
      caps_dirty = 1;
      v9 = 1;
      break;
    case 3u:
      *(guint32 *)(v5 + 600) = g_value_get_uint(value);
      v9 = 1;
      break;
    case 4u:
      *(guint32 *)(v5 + 604) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 5u:
      *(guint32 *)(v5 + 608) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 6u:
      *(guint32 *)(v5 + 612) = g_value_get_enum(value);
      caps_dirty = 1;
      v9 = 1;
      break;
    case 7u:
      *(guint32 *)(v5 + 624) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 8u:
      *(guint32 *)(v5 + 632) = g_value_get_uint(value);
      v9 = 1;
      break;
    case 9u:
      *(guint32 *)(v5 + 628) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 0xAu:
      *(guint32 *)(v5 + 616) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 0xBu:
      *(guint32 *)(v5 + 620) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 0xCu:
      *(guint32 *)(v5 + 636) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 0xDu:
      *(guint32 *)(v5 + 648) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 0xEu:
      *(guint32 *)(v5 + 652) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 0xFu:
      *(guint32 *)(v5 + 656) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 0x10u:
      *(guint32 *)(v5 + 640) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 0x11u:
      *(guint32 *)(v5 + 644) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 0x12u:
      *(guint32 *)(v5 + 660) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 0x13u:
      *(guint32 *)(v5 + 664) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 0x14u:
      *(guint32 *)(v5 + 668) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 0x15u:
      *(guint32 *)(v5 + 672) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 0x16u:
      *(guint32 *)(v5 + 580) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 0x17u:
      *(guint32 *)(v5 + 584) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 0x18u:
      *(guint32 *)(v5 + 700) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 0x19u:
      *(guint32 *)(v5 + 704) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 0x1Au:
      *(guint32 *)(v5 + 708) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 0x1Bu:
      *(guint32 *)(v5 + 596) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 0x1Cu:
      *(guint32 *)(v5 + 748) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 0x1Du:
      v18 = g_value_get_enum(value);
      *(guint32 *)(v5 + 728) = v18;
      *(guint32 *)(v5 + 724) = v18;
      v9 = 1;
      break;
    case 0x1Eu:
      v17 = g_value_get_enum(value);
      *(guint32 *)(v5 + 736) = v17;
      *(guint32 *)(v5 + 732) = v17;
      v9 = 1;
      break;
    case 0x1Fu:
      uint = g_value_get_uint(value);
      TwcAc3EncConfig_SetEncBitRate(v6, uint);
      caps_dirty = 1;
      v9 = 1;
      break;
    case 0x20u:
      *(guint32 *)(v5 + 752) = g_value_get_enum(value);
      caps_dirty = 1;
      v9 = 1;
      break;
    case 0x21u:
      *(guint32 *)(v5 + 756) = g_value_get_enum(value);
      caps_dirty = 1;
      v9 = 1;
      break;
    case 0x22u:
      *(guint32 *)(v5 + 712) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 0x23u:
      *(guint32 *)(v5 + 760) = g_value_get_enum(value);
      v9 = 1;
      break;
    case 0x24u:
      v13 = (const char *)g_value_get_string(value);
      if ( v13 != NULL && *v13 != 0 && strcmp(v13, "auto") != 0 )
      {
        *(guint32 *)(v5 + 764) = 1;
        v14 = 0;
        while ( 1 )
        {
          v15 = *v13++;
          if ( v15 == 0 )
            break;
          if ( (guint8)(v15 - 48) <= 5u )
            v14 = v15 - 48;
          switch ( v15 )
          {
            case 'C':
              *(guint8 *)(v5 + 770) = v14;
              break;
            case 'L':
              *(guint8 *)(v5 + 768) = v14;
              break;
            case 'R':
              *(guint8 *)(v5 + 769) = v14;
              break;
            case 'l':
              *(guint8 *)(v5 + 772) = v14;
              break;
            case 'r':
              *(guint8 *)(v5 + 773) = v14;
              break;
            case 's':
              *(guint8 *)(v5 + 771) = v14;
              break;
            default:
              continue;
          }
        }
        v9 = 1;
      }
      else
      {
        *(guint32 *)(v5 + 764) = 0;
        v9 = 1;
      }
      break;
    case 0x25u:
      *(guint32 *)(v5 + 588) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 0x26u:
      *(guint32 *)(v5 + 548) = g_value_get_uint(value);
      v9 = 1;
      break;
    case 0x27u:
      *(guint32 *)(v5 + 776) = g_value_get_int(value);
      v9 = 1;
      break;
    case 0x28u:
      *(guint32 *)(v5 + 780) = g_value_get_int(value);
      v9 = 1;
      break;
    case 0x29u:
      *(guint32 *)(v5 + 784) = g_value_get_boolean(value);
      v9 = 1;
      break;
    case 0x2Au:
      g_free(*(TwcPrcMgr **)(v5 + 788));
      *(guint32 *)(v5 + 788) = g_value_dup_string(value);
      caps_dirty = 1;
      v9 = 1;
      break;
    default:
      v7 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
      v8 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
      g_log(
        0,
        16,
        "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
        "../I2jGstLib/DolbyEncoder/gstdbyenc.c:1991",
        "property",
        prop_id,
        pspec->name,
        v8,
        v7);
      v9 = 1;
      break;
  }
  *(guint32 *)(v5 + 516) = caps_dirty;
  *(guint32 *)(v5 + 512) = v9;
  g_mutex_unlock((TwcA52MetaQueueSrc *)(v5 + 12));
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_finalize
 * ADDRESS  : 0x00437d88 .. 0x00437e44   (IDA ea 0x437d88)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:298   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xc9770
 * STATUS   : ok (hexrays)
 * SUMMARY  : free encoder state on object destruction
 * ========================================================================= */
static void gst_dby_enc_finalize(GObject * object)
{
  int v1;
  int v2;
  int type;
  int v4;

  G_OBJECT_CLASS (parent_class)->finalize (object);   /* GObjectClass +24 */
}

/* ===========================================================================
 * FUNCTION : twc_dby_enc_plugin_init
 * ADDRESS  : 0x00437e44 .. 0x00437f1c   (IDA ea 0x437e44)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:2161   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xc98c9
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstPluginInit: register the dbyenc element
 * ========================================================================= */
gboolean twc_dby_enc_plugin_init(GstPlugin * plugin)
{
  int v2;
  int type;
  int v4;

  if ( dbyenc_debug == NULL )
    dbyenc_debug = (GstDebugCategory *)_gst_debug_category_new("twc_dby_enc", 0, "Dolby Audio Encoder");
  return gst_element_register(plugin, "twc_dby_enc", 0, gst_dby_enc_get_type ());
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_sink_event
 * ADDRESS  : 0x00437f1c .. 0x00438058   (IDA ea 0x437f1c)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:703   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xc9a46
 * STATUS   : ok (hexrays)
 * SUMMARY  : handle sink events (EOS/flush/tag)
 * ========================================================================= */
static gboolean gst_dby_enc_sink_event(GstAudioEncoder * enc, GstEvent * event)
{
  int v2;
  int v3;
  const char *name;
  int v5;
  int v6;
  int v8;
  int type;
  int v10;

  v2 = (int)GST_DBY_ENC (enc);   /* gst_dby_enc_get_type () inlined */
  v3 = v2;
  if ( _gst_debug_min >= 4u && &_gst_debug_min != (void *)4 )
  {
    name = (const char *)gst_event_type_get_name(event->type);
    gst_debug_log(
      dbyenc_debug,
      5,
      "../I2jGstLib/DolbyEncoder/gstdbyenc.c",
      "gst_dby_enc_sink_event",
      710,
      0,
      "Received %s event on sinkpad",
      name);
  }
  if ( event->type == GST_EVENT_EOS )
    *(guint32 *)(v3 + 508) = 1;
  /* GstAudioEncoderClass +272 = sink_event */
  return GST_AUDIO_ENCODER_CLASS (parent_class)->sink_event (enc, event);
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_pre_push
 * ADDRESS  : 0x00438058 .. 0x0043810c   (IDA ea 0x438058)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:996   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xc9c54
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstAudioEncoder pre_push: final buffer metadata/flags before push
 * ========================================================================= */
static GstFlowReturn gst_dby_enc_pre_push(GstAudioEncoder * enc, GstBuffer * * buffer)
{
  int v2;
  int v4;
  int type;
  int v6;

  v2 = (int)GST_DBY_ENC (enc);   /* gst_dby_enc_get_type () inlined */
  (*buffer)->pts -= *(guint64 *)(v2 + 560);
  return GST_FLOW_OK;
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_handle_frame
 * ADDRESS  : 0x0043810c .. 0x004389bb   (IDA ea 0x43810c)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:803   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xc9e96
 * STATUS   : ok (hexrays)
 * SUMMARY  : encode one PCM input buffer into AC-3 output buffer(s)
 * ========================================================================= */
static GstFlowReturn gst_dby_enc_handle_frame(GstAudioEncoder * enc, GstBuffer * buffer)
{
  int v2;
  int v3;
  TwcCcQueue *v4;
  GstAudioInfo *audio_info;
  int width;
  unsigned int v7;
  int v8;
  int v9;
  int v10;
  guint8 *v11;
  int v12;
  int EncChans;
  int v15;
  int v16;
  int v17;
  int v18;
  int v19;
  int current_caps;
  int v21;
  int config;
  int v23;
  int type;
  int v25;
  GstObject *num_chans; // [esp+4h] [ebp-128h]
  ptrdiff_t channels; // [esp+5Ch] [ebp-D0h]
  unsigned int out_size; // [esp+60h] [ebp-CCh]
  int out_sizea; // [esp+60h] [ebp-CCh]
  int v30; // [esp+64h] [ebp-C8h]
  GstPad *v31; // [esp+64h] [ebp-C8h]
  int byps; // [esp+68h] [ebp-C4h]
  int rate; // [esp+6Ch] [ebp-C0h]
  int v34[3]; // [esp+70h] [ebp-BCh]
  int nwords; // [esp+7Ch] [ebp-B0h]
  guint32 v36[8]; // [esp+80h] [ebp-ACh]
  /* esp+0xA0 / esp+0xDC: Hex-Rays split out_map.data (+0xA8) into 'ac3' and
   * map.data/.size (+0xE4/+0xE8) into 'pcm'/'v41' */
  GstMapInfo out_map;
  GstMapInfo map;

  v2 = (int)GST_DBY_ENC (enc);   /* gst_dby_enc_get_type () inlined */
  v3 = v2;
  audio_info = gst_audio_encoder_get_audio_info(GST_AUDIO_ENCODER (enc));
  width = audio_info->finfo->width;
  if ( width == 0 )
  {
    g_return_if_fail_warning(0, "gst_dby_enc_handle_frame", "GST_AUDIO_INFO_WIDTH (info) != 0");
    return GST_FLOW_NOT_NEGOTIATED;
  }
  channels = audio_info->channels;
  if ( buffer == NULL )
  {
    if ( *(guint32 *)(v3 + 508) != 0 )
      return GST_FLOW_EOS;
    if ( _gst_debug_min >= 3u && &_gst_debug_min != (void *)3 )
      gst_debug_log(
        dbyenc_debug,
        4,
        "../I2jGstLib/DolbyEncoder/gstdbyenc.c",
        "gst_dby_enc_handle_frame",
        827,
        enc,
        "Discontinuity");
    return GST_FLOW_OK;
  }
  if ( *(guint32 *)(v3 + 512) != 0 )
  {
    gst_dby_enc_apply_parameters((TwcOutMgr *)v3, audio_info);
    if ( *(guint32 *)(v3 + 516) != 0 )
    {
      v31 = *(GstPad **)(v3 + 188);
      out_sizea = TwcAc3EncConfig_GetEncBitRate((TwcAc3EncConfig *)(v3 + 580));
      rate = audio_info->rate;
      EncChans = TwcAc3EncConfig_GetEncChans((TwcAc3EncConfig *)(v3 + 580));
      /* 438541..438646: surround = self+0x264, bsmod = self+0x250, lang = self+0x314 */
      v15 = gst_caps_new_simple(
              "audio/x-ac3",
              "channels", G_TYPE_INT, EncChans,
              "rate", G_TYPE_INT, rate,
              "bitrate", G_TYPE_INT, out_sizea / 1000,
              "surround", G_TYPE_INT, *(gint *)(v3 + 0x264),
              "bsmod", G_TYPE_INT, *(gint *)(v3 + 0x250),
              "lang", G_TYPE_STRING, *(const gchar **)(v3 + 0x314),
              NULL);
      num_chans = (GstObject *)gst_event_new_caps(v15);
      if ( gst_pad_push_event(v31, num_chans) == 0 && _gst_debug_min != 0 )
        gst_debug_log(
          dbyenc_debug,
          1,
          "../I2jGstLib/DolbyEncoder/gstdbyenc.c",
          "gst_dby_enc_udpate_src_caps",
          674,
          v3,
          "Can't update src caps");
      *(guint32 *)(v3 + 516) = 0;
    }
  }
  out_size = *(guint32 *)(v3 + 556);
  if ( *(guint32 *)(v3 + 680) == 1 )
  {
    v16 = *(guint32 *)(v3 + 576);
    v17 = *(guint32 *)(v3 + 572);
    if ( v16 <= v17 )
    {
      out_size = *(guint32 *)(v3 + 556) + 2;
      TwcAc3Enc_BigFrame((TwcAc3Enc *)(v3 + 580));
    }
    else
    {
      TwcAc3Enc_SmallFrame((TwcAc3Enc *)(v3 + 580));
    }
    v18 = v16 + 44100 * out_size;
    v19 = *(guint32 *)(v3 + 568) + v17;
    if ( v18 > 0xFFFFFFF && v19 > 0xFFFFFFF )
    {
      v18 &= 0xFFFFFFFu;
      v19 &= 0xFFFFFFFu;
    }
    *(guint32 *)(v3 + 576) = v18;
    *(guint32 *)(v3 + 572) = v19;
  }
  gst_buffer_map(buffer, &map, GST_MAP_READ);
  v7 = width >> 3;
  if ( (int)(map.size / v7) / channels != 1536 )
    return GST_FLOW_ERROR;
  v34[0] = 0;
  v8 = *(guint32 *)(v3 + 504);
  if ( v8 != 0 )
    goto LABEL_8;
  current_caps = gst_pad_get_current_caps(*(guint32 *)(v3 + 188));
  if ( current_caps != 0 )
  {
    v21 = gst_buffer_pool_new();
    *(guint32 *)(v3 + 504) = v21;
    gst_object_set_name(v21, "DolbyEncoderPool");
    config = gst_buffer_pool_get_config(*(guint32 *)(v3 + 504));
    gst_buffer_pool_config_set_params(config, current_caps, 2560, 1, 0);
    gst_allocation_params_init(v36);
    v36[1] = 15;
    v36[2] = 0;
    v36[3] = 0;
    v36[0] = 0;
    gst_buffer_pool_config_set_allocator(config, 0, v36);
    gst_buffer_pool_set_config(*(guint32 *)(v3 + 504), config);
    gst_buffer_pool_set_active(*(GstBufferPool **)(v3 + 504), TRUE);   /* 438888..438899 */
    gst_mini_object_unref(current_caps);
    v8 = *(guint32 *)(v3 + 504);
LABEL_8:
    gst_buffer_pool_acquire_buffer(v8, v34, 0);
    gst_buffer_set_size(v34[0], out_size);
    v30 = v34[0];
    goto LABEL_9;
  }
  v30 = gst_buffer_new_allocate(0, out_size, 0);
LABEL_9:
  if ( v30 == 0 )
  {
    gst_buffer_unmap(buffer, &map);
    if ( _gst_debug_min != 0 )
    {
      gst_debug_log(
        dbyenc_debug,
        1,
        "../I2jGstLib/DolbyEncoder/gstdbyenc.c",
        "gst_dby_enc_handle_frame",
        911,
        v3,
        "alloc out_buf failed");
      return GST_FLOW_OK;
    }
    return GST_FLOW_OK;
  }
  gst_buffer_map(v30, &out_map, GST_MAP_WRITE);
  v9 = *(guint32 *)(v3 + 548);
  if ( v9 != 0 )
  {
    byps = channels * v7;
    memcpy((void *)(*(guint32 *)(v3 + 552) + v9 * channels * v7), map.data, channels * v7 * (1536 - v9));
    v10 = TwcAc3Enc_Encode(
            (TwcAc3Enc *)(v3 + 580),
            channels,
            (const __m128i *)(v3 + 520),
            *(guint32 *)(v3 + 544),
            *(guint8 **)(v3 + 552),
            out_map.data,
            &nwords);
    memcpy(*(void **)(v3 + 552), &map.data[1468 * byps], 68 * byps);
    if ( v10 != 0 )
    {
LABEL_12:
      if ( _gst_debug_min != 0 )
        gst_debug_log(
          dbyenc_debug,
          1,
          "../I2jGstLib/DolbyEncoder/gstdbyenc.c",
          "gst_dby_enc_handle_frame",
          948,
          v3,
          "TwcAc3Enc_Encode err=%d",
          v10);
      goto LABEL_14;
    }
  }
  else
  {
    v10 = TwcAc3Enc_Encode(
            (TwcAc3Enc *)(v3 + 580),
            channels,
            (const __m128i *)(v3 + 520),
            *(guint32 *)(v3 + 544),
            map.data,
            out_map.data,
            &nwords);
    if ( v10 != 0 )
      goto LABEL_12;
  }
  TwcA52b_ParseBsi(out_map.data, (TwcA52b_bsi_t *)(v3 + 1168), 1);
LABEL_14:
  gst_buffer_unmap(buffer, &map);
  if ( out_size != 2 * nwords && _gst_debug_min != 0 )
    gst_debug_log(
      dbyenc_debug,
      1,
      "../I2jGstLib/DolbyEncoder/gstdbyenc.c",
      "gst_dby_enc_handle_frame",
      955,
      v3,
      "AC3 output wrong size %d",
      nwords);
  if ( v10 != 0 )
  {
    if ( _gst_debug_min != 0 )
      gst_debug_log(
        dbyenc_debug,
        1,
        "../I2jGstLib/DolbyEncoder/gstdbyenc.c",
        "gst_dby_enc_handle_frame",
        981,
        v3,
        "Encode error %d",
        v10);
  }
  else if ( *(guint32 *)(v3 + 588) != 0 )
  {
    v11 = out_map.data;
    if ( out_size >> 1 != 0 )
    {
      v12 = 0;
      do
      {
        *(guint16 *)&v11[2 * v12] = GUINT16_SWAP_LE_BE(*(guint16 *)&v11[2 * v12]);
        ++v12;
      }
      while ( out_size >> 1 != v12 );
    }
  }
  gst_buffer_unmap(v30, &out_map);
  return gst_audio_encoder_finish_frame(enc, (GstBuffer *)v30, 1536);   /* 4383c4..4383de */
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_stop
 * ADDRESS  : 0x004389bc .. 0x00438ad0   (IDA ea 0x4389bc)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:330   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xca99d
 * STATUS   : ok (hexrays)
 * SUMMARY  : close and free the encoder instance
 * ========================================================================= */
static gboolean gst_dby_enc_stop(GstAudioEncoder * enc)
{
  int v1;
  int v2;
  int v4;
  int type;
  int v6;

  v1 = (int)GST_DBY_ENC (enc);   /* gst_dby_enc_get_type () inlined */
  v2 = v1;
  if ( _gst_debug_min >= 4u && &_gst_debug_min != (void *)4 )
    gst_debug_log(dbyenc_debug, 5, "../I2jGstLib/DolbyEncoder/gstdbyenc.c", "gst_dby_enc_stop", 334, enc, "stop");
  TwcAc3Enc_Stop((TwcAc3Enc *)(v2 + 580));
  g_free(*(TwcPrcMgr **)(v2 + 552));
  *(guint32 *)(v2 + 552) = 0;
  return 1;
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_start
 * ADDRESS  : 0x00438ad0 .. 0x00438c54   (IDA ea 0x438ad0)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:306   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xcab8d
 * STATUS   : ok (hexrays)
 * SUMMARY  : open the TwcAc3Enc encoder instance
 * ========================================================================= */
static gboolean gst_dby_enc_start(GstAudioEncoder * enc)
{
  int v1;
  int v2;
  int v4;
  int type;
  int v6;

  v1 = (int)GST_DBY_ENC (enc);   /* gst_dby_enc_get_type () inlined */
  v2 = v1;
  if ( _gst_debug_min >= 4u && &_gst_debug_min != (void *)4 )
    gst_debug_log(dbyenc_debug, 5, "../I2jGstLib/DolbyEncoder/gstdbyenc.c", "gst_dby_enc_start", 311, enc, "start");
  *(guint32 *)(v2 + 508) = 0;
  if ( TwcAc3Enc_Start((TwcAc3Enc *)(v2 + 580)) != 0 )
  {
    if ( _gst_debug_min != 0 )
      gst_debug_log(
        dbyenc_debug,
        1,
        "../I2jGstLib/DolbyEncoder/gstdbyenc.c",
        "gst_dby_enc_start",
        317,
        v2,
        "Failed to load/init DLL");
    return 0;
  }
  else
  {
    if ( *(guint32 *)(v2 + 548) != 0 )
      *(guint32 *)(v2 + 552) = g_malloc0(36864);
    return 1;
  }
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_get_property
 * ADDRESS  : 0x00438c54 .. 0x00439013   (IDA ea 0x438c54)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:2004   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xcadf6
 * STATUS   : ok (hexrays)
 * SUMMARY  : GObject getter across the 42-property table (invalid id -> G_PARAM_SPEC warning)
 * ========================================================================= */
static void gst_dby_enc_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec)
{
  int v4;
  const char *v5;
  const char *v6;
  int type;
  int v8;
  guint v9;
  guint v10;
  guint EncBitRate;
  guint v12;
  int v13; // [esp+3Ch] [ebp-20h]

  v4 = (int)GST_DBY_ENC (object);   /* gst_dby_enc_get_type () inlined */
  switch ( prop_id )
  {
    case 2u:
      v12 = *(guint32 *)(v4 + 592);
      goto LABEL_19;
    case 3u:
      EncBitRate = *(guint32 *)(v4 + 600);
      goto LABEL_13;
    case 4u:
      v12 = *(guint32 *)(v4 + 604);
      goto LABEL_19;
    case 5u:
      v12 = *(guint32 *)(v4 + 608);
      goto LABEL_19;
    case 6u:
      v12 = *(guint32 *)(v4 + 612);
      goto LABEL_19;
    case 7u:
      v9 = *(guint32 *)(v4 + 624);
      goto LABEL_8;
    case 8u:
      EncBitRate = *(guint32 *)(v4 + 632);
      goto LABEL_13;
    case 9u:
      v12 = *(guint32 *)(v4 + 628);
      goto LABEL_19;
    case 0xAu:
      v9 = *(guint32 *)(v4 + 616);
      goto LABEL_8;
    case 0xBu:
      v9 = *(guint32 *)(v4 + 620);
      goto LABEL_8;
    case 0xCu:
      v9 = *(guint32 *)(v4 + 636);
      goto LABEL_8;
    case 0xDu:
      v12 = *(guint32 *)(v4 + 648);
      goto LABEL_19;
    case 0xEu:
      v12 = *(guint32 *)(v4 + 652);
      goto LABEL_19;
    case 0xFu:
      v12 = *(guint32 *)(v4 + 656);
      goto LABEL_19;
    case 0x10u:
      v12 = *(guint32 *)(v4 + 640);
      goto LABEL_19;
    case 0x11u:
      v12 = *(guint32 *)(v4 + 644);
      goto LABEL_19;
    case 0x12u:
      v9 = *(guint32 *)(v4 + 660);
      goto LABEL_8;
    case 0x13u:
      v12 = *(guint32 *)(v4 + 664);
      goto LABEL_19;
    case 0x14u:
      v12 = *(guint32 *)(v4 + 668);
      goto LABEL_19;
    case 0x15u:
      v12 = *(guint32 *)(v4 + 672);
      goto LABEL_19;
    case 0x16u:
      v9 = *(guint32 *)(v4 + 580);
      goto LABEL_8;
    case 0x17u:
      v9 = *(guint32 *)(v4 + 584);
      goto LABEL_8;
    case 0x18u:
      v9 = *(guint32 *)(v4 + 700);
      goto LABEL_8;
    case 0x19u:
      v9 = *(guint32 *)(v4 + 704);
      goto LABEL_8;
    case 0x1Au:
      v9 = *(guint32 *)(v4 + 708);
      goto LABEL_8;
    case 0x1Bu:
      v9 = *(guint32 *)(v4 + 596);
      goto LABEL_8;
    case 0x1Cu:
      v12 = *(guint32 *)(v4 + 748);
      goto LABEL_19;
    case 0x1Du:
      v12 = *(guint32 *)(v4 + 724);
      goto LABEL_19;
    case 0x1Eu:
      v12 = *(guint32 *)(v4 + 732);
      goto LABEL_19;
    case 0x1Fu:
      EncBitRate = TwcAc3EncConfig_GetEncBitRate((TwcAc3EncConfig *)(v4 + 580));
      goto LABEL_13;
    case 0x20u:
      v12 = *(guint32 *)(v4 + 752);
      goto LABEL_19;
    case 0x21u:
      v12 = *(guint32 *)(v4 + 756);
      goto LABEL_19;
    case 0x22u:
      v12 = *(guint32 *)(v4 + 712);
      goto LABEL_19;
    case 0x23u:
      v12 = *(guint32 *)(v4 + 760);
LABEL_19:
      g_value_set_enum((GObject *)value, v12);
      return;
    case 0x24u:
      /* 438ddc..438e05 / 438fc0..43900e: tail-jmp g_value_take_string(value, str) */
      if ( *(guint32 *)(v4 + 764) != 0 )
        g_value_take_string(value, g_strdup_printf(
          "%dL %dC %dR %dl %dr %ds",
          *(guint8 *)(v4 + 768),
          *(guint8 *)(v4 + 769),
          *(guint8 *)(v4 + 770),
          *(guint8 *)(v4 + 771),
          *(guint8 *)(v4 + 772),
          *(guint8 *)(v4 + 773)));
      else
        g_value_take_string(value, g_strdup_printf("auto"));
      return;
    case 0x25u:
      v9 = *(guint32 *)(v4 + 588);
      goto LABEL_8;
    case 0x26u:
      EncBitRate = *(guint32 *)(v4 + 548);
LABEL_13:
      g_value_set_uint((GObject *)value, EncBitRate);
      return;
    case 0x27u:
      v10 = *(guint32 *)(v4 + 776);
      goto LABEL_10;
    case 0x28u:
      v10 = *(guint32 *)(v4 + 780);
LABEL_10:
      g_value_set_int(value, v10);   /* 438da9 tail-jmp */
      break;
    case 0x29u:
      v9 = *(guint32 *)(v4 + 784);
LABEL_8:
      g_value_set_boolean((GObject *)value, v9);
      break;
    case 0x2Au:
      g_value_set_string(value, *(const gchar **)(v4 + 788));   /* 438fa4..438fb9 tail-jmp */
      break;
    default:
      v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
      v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
      g_log(
        0,
        16,
        "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
        "../I2jGstLib/DolbyEncoder/gstdbyenc.c:2150",
        "property",
        prop_id,
        pspec->name,
        v6,
        v5);
      break;
  }
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_set_format
 * ADDRESS  : 0x00439014 .. 0x00439274   (IDA ea 0x439014)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:680   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xcb108
 * STATUS   : ok (hexrays)
 * SUMMARY  : negotiated input format -> encoder setup (apply_parameters)
 * ========================================================================= */
static gboolean gst_dby_enc_set_format(GstAudioEncoder * enc, GstAudioInfo * info)
{
  TwcOutMgr *v2;
  TwcOutMgr *v3;
  int EncChans;
  int v6;
  int v7;
  int type;
  int v9;
  int v10; // [esp+4h] [ebp-78h]
  gint rate; // [esp+58h] [ebp-24h]
  int EncBitRate; // [esp+5Ch] [ebp-20h]

  v2 = (TwcOutMgr *)GST_DBY_ENC (enc);   /* gst_dby_enc_get_type () inlined */
  v3 = v2;
  if ( gst_dby_enc_apply_parameters(v2, info) == 0 )
    return 0;
  EncBitRate = TwcAc3EncConfig_GetEncBitRate((TwcAc3EncConfig *)&v3[36].base.ref_count);
  rate = info->rate;
  EncChans = TwcAc3EncConfig_GetEncChans((TwcAc3EncConfig *)&v3[36].base.ref_count);
  /* 4390a8..439150: Hex-Rays dropped the surround/bsmod/lang tail.
   * surround = self+0x264, bsmod = self+0x250, lang = self+0x314 (string). */
  v10 = gst_caps_new_simple(
          "audio/x-ac3",
          "channels", G_TYPE_INT, EncChans,
          "rate", G_TYPE_INT, rate,
          "bitrate", G_TYPE_INT, EncBitRate / 1000,
          "surround", G_TYPE_INT, *(gint *)((char *)v3 + 0x264),
          "bsmod", G_TYPE_INT, *(gint *)((char *)v3 + 0x250),
          "lang", G_TYPE_STRING, *(const gchar **)((char *)v3 + 0x314),
          NULL);
  v6 = gst_audio_encoder_set_output_format((GstAudioEncoder *)v3, (GstCaps *)v10);   /* 439157..43915e */
  gst_mini_object_unref(v10);
  if ( v6 == 0 && _gst_debug_min != 0 )
    gst_debug_log(
      dbyenc_debug,
      1,
      "../I2jGstLib/DolbyEncoder/gstdbyenc.c",
      "gst_dby_enc_set_src_caps",
      654,
      v3,
      "Can't set src caps");
  /* 4391b4..4391ef: on the uncast enc argument (%esi) */
  gst_audio_encoder_set_frame_samples_min(enc, 1536);
  gst_audio_encoder_set_frame_samples_max(enc, 1536);
  gst_audio_encoder_set_hard_min(enc, TRUE);
  gst_audio_encoder_set_frame_max(enc, 1);
  return 1;
}

/* ===========================================================================
 * FUNCTION : gst_dby_enc_get_type
 * ADDRESS  : 0x00439274 .. 0x004392fd   (IDA ea 0x439274)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:219   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xcb4e0
 * STATUS   : ok (hexrays)
 * SUMMARY  : G_DEFINE_TYPE-style lazy GType registration of "GstDbyEnc"
 * ========================================================================= */
GType gst_dby_enc_get_type(void)
{
  /* G_DEFINE_TYPE expansion (gstdbyenc.c:219): GstDbyEnc under
   * GstAudioEncoder, class 384 B, instance 1200 B */
  if ( g_once_init_enter(&g_define_type_id__volatile) )
  {
    GType g_define_type_id = g_type_register_static_simple(
        GST_TYPE_AUDIO_ENCODER, g_intern_static_string("GstDbyEnc"),
        384, (GClassInitFunc)gst_dby_enc_class_intern_init,
        1200, (GInstanceInitFunc)gst_dby_enc_init, (GTypeFlags)0);
    g_once_init_leave(&g_define_type_id__volatile, g_define_type_id);
  }
  return g_define_type_id__volatile;
}

/* ===========================================================================
 * FUNCTION : twc_dby_enc_install
 * ADDRESS  : 0x00439300 .. 0x0043936b   (IDA ea 0x439300)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/gstdbyenc.c:2174   (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xcb5c9
 * STATUS   : ok (hexrays)
 * SUMMARY  : one-time element registration helper
 * ========================================================================= */
void twc_dby_enc_install(void)
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twc_dby_enc",
         "Dolby Audio Encoder",
         (int)twc_dby_enc_plugin_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install twc_dby_end\n");
}


/* [ARG-COUNT-RECOVERED] the old-style () cast calls group0_refine.py wrapped here are now typed calls with arguments taken from the disassembly (addresses cited inline). */
