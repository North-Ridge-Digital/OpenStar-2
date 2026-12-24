/* ===========================================================================
 * TwcNielsenEncoder.c - "TwcNielsenEncoder" / "NielsenEncoder": Nielsen audio
 *              watermark embedder GStreamer element (TWC IntelliStar 2 HD
 *              I2 Pipeline, I2jGstLib).  Wraps the vendor Nielsen encoder API
 *              (TwcNielsenEnc_* from ../TwcNielsenApi/TwcNielsenApi.h) and
 *              turns its sample output into a 48 kHz PCM stream.  Author
 *              string: "Michael Rubinstein <mrubinstein@weather.com>".
 *
 * ELEMENT INVENTORY (from twc_nielsen_encoder_class_intern_init / install)
 *   Element name : "TwcNielsenEncoder" (gst_element_register, rank 0; also
 *                  gst_plugin_register_static "TwcNielsenEncoder" v0.0.1,
 *                  LGPL, "Twc", http://weather.com/)
 *   GType name   : "TwcNielsenEncoder" (parent gst_element_get_type();
 *                  class 248 B, instance 320 B)
 *   Klass        : "Filter/Effect/Audio/NielsenEncoder"
 *   Description  : "Embeds Nielsen Watermarks"
 *   Properties   : 1 "debug-str"       string, default ""  G_PARAM_WRITABLE
 *                            ("debug command": "dump" prints the stats block)
 *                  2 "sid"             string "SID like FD,3601,CZ",
 *                            G_PARAM_READWRITE (format "%c%c,%d,%c%c",
 *                            source FD|PC, sid number, 2-char check)
 *                  3 "watermark-type"  enum "TwcNielsenEncoderWatermarkType",
 *                            default 0, G_PARAM_READWRITE
 *                  4 "insertion-mode"  enum "TwcNielsenEncoderInsertionMode"
 *                            ("Refrain or Insert"), default 0, READWRITE
 *                  5 "timecode-type"   enum "TwcNielsenEncoderTimecodeType",
 *                            default 1, G_PARAM_READWRITE
 *                  (enum value tables live in .rdata: enum_values_45732/
 *                   45737/45742; GEnum names registered at class init.)
 *   Pads         : static sink "sink" (sink_factory_3) / static src "src"
 *                  (src_factory_2)
 *   Debug class  : "TwcNielsenEncoder" ("Embeds Nielsen Watermarks")
 *
 * Data path: chain() feeds mapped input PCM to TwcNielsenEnc_Push (timing it
 * with QueryPerformanceCounter, logging "%5.2f%% of a core" every 480000
 * samples); the SDK calls back twc_nielsen_encoder_ApiDataCb which packs the
 * watermark samples into 1536-sample buffers from "NielsenEncoderPool",
 * stamps pts/duration from a 48 kHz sample counter and pushes them out.
 *
 * Key data structures (DWARF, include_raw/hd/types_twc.h:1859)
 *   TwcNielsenEncoder (320 B): GstElement + pads + nielsenEnc + pool/work
 *     buffer (wk_buf + GstMapInfo wk_buf_map) + pts_ref/sample counters.
 *   GstToNielFmtEnt (.c:69): { gst_name, sampFmt, sig_bytes, bytes_per_chan }
 *     gst_to_niel_fmt[] maps GStreamer format names to the SDK sample format.
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcNielsenEncoder.c
 * Refined from: decomp_raw/hd/TwcNielsenEncoder.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 *
 * 6.15.1 (I2J_V615, jr615 build): the "dump" debug command also calls
 * TwcNielsenEnc_Dump and reformats its block; source lines from the enum
 * definitions (:643 -> :645) on move by 2 (log 776 -> 778, G_STRLOC
 * :813 / :871 -> :815 / :873).  The 2 added lines lie between
 * twc_nielsen_encoder_ApiErrorCb's last log (:586, unchanged) and :643,
 * a stretch with no code: INFERRED comment/blank lines, not reproduced.
 * Other machine-code differences (ApiDataCb) are -mstackrealign frame
 * layout only.
 * ========================================================================= */

#include <stdio.h>   /* sprintf/sscanf */
#include <string.h>  /* strcmp/memcpy */
#include <windows.h> /* QueryPerformanceCounter/LARGE_INTEGER */
#include <glib.h>    /* GObject/glib */
#include <gst/gst.h> /* GStreamer-1.0 */
#include "TwcNielsenEncoder.h" /* reconstructed companion header (types) */
#include "I2jBuildConfig.h"    /* I2J_V615 */

/* gst_to_niel_fmt -- ../I2jGstLib/TwcNielsenEncoder.c:77, .rdata 0x49e3a0
 * (3 x 12 bytes; strings at 0x49e02c / 0x49e396), NULL-terminated. */
static const GstToNielFmtEnt gst_to_niel_fmt[] = {
  { "S16LE", TwcNielsenEnc_SampFmt_16, 2, 2 },
  { "S32LE", TwcNielsenEnc_SampFmt_32, 4, 4 },
  { NULL, 0, 0, 0 }
};

static gpointer twc_nielsen_encoder_parent_class;   /* raw: parent_class_9 */
static GType twc_nielsen_encoder_type_id;           /* raw: g_define_type_id__volatile_45546 */
static GstDebugCategory *twc_nielsen_encoder_debug;
static GType watermark_enum_type;      /* raw: enum_type_45731  ("TwcNielsenEncoderWatermarkType") */
static GType insertion_mode_enum_type; /* raw: enum_type_45736  ("TwcNielsenEncoderInsertionMode") */
static GType timecode_enum_type;       /* raw: enum_type_45741  ("TwcNielsenEncoderTimecodeType") */
/* enum value tables, .rdata 0x49e440 / 0x49e4a0 / 0x49e520, read from the exe */
static const GEnumValue enum_values_45732[] = {
  { 0, "None", "none" }, { 1, "NAES-II", "naes2" }, { 2, "NAES-VI", "naes6" },
  { 3, "Both", "both" }, { 0, NULL, NULL }
};
static const GEnumValue enum_values_45737[] = {
  { 0, "Refrain", "refrain" }, { 1, "Insert", "insert" }, { 0, NULL, NULL }
};
static const GEnumValue enum_values_45742[] = {
  { 1, "Clock-Always", "clock-always" }, { 3, "Clock-start", "clock-start" },
  { 4, "User-Start", "user-start" }, { 0, NULL, NULL }
};
static long long tot_ticks;            /* raw: tot_ticks_45678  (QPC ticks, rolling) */
static int tot_samps;                  /* raw: tot_samps_45679  (samples, rolling) */
static LARGE_INTEGER ticksPerSec_0;    /* QPC frequency (lazy) */
/* src_factory (TwcNielsenEncoder.c:96, .data 0x48d9c0) */
static GstStaticPadTemplate src_factory_2 = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("audio/x-raw, format = (string) { S16LE, S32LE }, layout = (string) interleaved, rate = (int) 48000, channels = (int) { 1, 2, 6 }"));
/* sink_factory (TwcNielsenEncoder.c:85, .data 0x48d980) */
static GstStaticPadTemplate sink_factory_3 = GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("audio/x-raw, format = (string) { S16LE, S32LE }, layout = (string) interleaved, rate = (int) 48000, channels = (int) { 1, 2, 6 }"));

/* Vendor Nielsen encoder API (../TwcNielsenApi/TwcNielsenApi.h; TwcNielsenApi.dll
 * exports, cdecl, undecorated -- the leading "_" in the raw output is the PE
 * C-symbol prefix). */
struct TwcNeilsenEnc_s *TwcNielsenEnc_Init(void);
void TwcNielsenEnc_SetDataCallback(struct TwcNeilsenEnc_s *, void (*cb)(void *, unsigned char *, int), void *);
void TwcNielsenEnc_SetErrorCallback(struct TwcNeilsenEnc_s *, void (*cb)(void *, int, const char *), void *);
void TwcNielsenEnc_Start(struct TwcNeilsenEnc_s *);
void TwcNielsenEnc_Stop(struct TwcNeilsenEnc_s *);
void TwcNielsenEnc_Push(struct TwcNeilsenEnc_s *, int buf, int numSamps);
void TwcNielsenEnc_SetNumChans(struct TwcNeilsenEnc_s *, int);
void TwcNielsenEnc_SetSampleFormat(struct TwcNeilsenEnc_s *, TwcNielsenEnc_SampFmt);
void TwcNielsenEnc_SetSid(struct TwcNeilsenEnc_s *, int sid, char *check, int isFd);
void TwcNielsenEnc_GetSid(struct TwcNeilsenEnc_s *, int *sid, char *check, int *isFd);
void TwcNielsenEnc_SetEncOpts(struct TwcNeilsenEnc_s *, int);
int TwcNielsenEnc_GetEncOpts(struct TwcNeilsenEnc_s *);
void TwcNielsenEnc_SetInsertionMode(struct TwcNeilsenEnc_s *, int);
int TwcNielsenEnc_GetInsertionMode(struct TwcNeilsenEnc_s *);
void TwcNielsenEnc_SetTimeCodeType(struct TwcNeilsenEnc_s *, int);
int TwcNielsenEnc_GetTimeCodeType(struct TwcNeilsenEnc_s *);
int TwcNielsenEnc_GetTime(struct TwcNeilsenEnc_s *);
int TwcNielsenEnc_GetNumChans(struct TwcNeilsenEnc_s *);
#if I2J_V615
/* 6.15.1 imports TwcNielsenApi.dll TwcNielsenEnc_Dump (ordinal @1;
 * wrappers/TwcNielsenApi/TwcNielsenApi.h). */
void TwcNielsenEnc_Dump(struct TwcNeilsenEnc_s *);
#endif

void twc_nielsen_encoder_init(TwcNielsenEncoder *self);
void twc_nielsen_encoder_ApiDataCb(void *cbp, unsigned char *data, int numSamps);
void twc_nielsen_encoder_class_intern_init(gpointer klass);
void twc_nielsen_encoder_ApiErrorCb(void *cbp, int code, const char *pMessage);
gboolean nielsen_encoder_init(GstPlugin *nielsen_encoder);
int twc_nielsen_encoder_chain(GstPad *pad, GstObject *parent, GstBuffer *buf);
gboolean twc_nielsen_encoder_sink_event(GstPad *pad, GstObject *parent, GstEvent *event);
GstStateChangeReturn twc_nielsen_encoder_change_state(GstElement *element, GstStateChange transition);
void twc_nielsen_encoder_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec);
void twc_nielsen_encoder_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec);
GType twc_nielsen_encoder_get_type(void);
void twc_nielsen_encoder_install(void);



/* ===========================================================================
 * FUNCTION : twc_nielsen_encoder_init
 * ADDRESS  : 0x0043fe30 .. 0x0043ff72   (IDA ea 0x43fe30)
 * SOURCE   : ../I2jGstLib/TwcNielsenEncoder.c:166   (CU ../I2jGstLib/TwcNielsenEncoder.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xef6d3
 * STATUS   : ok (hexrays)
 * SUMMARY  : Instance init: sink/src pads (event + chain on sinkpad), bytes_per_sample = 4, create the vendor encoder (TwcNielsenEnc_Init) and hook the data/error callbacks.
 * ========================================================================= */
void __cdecl twc_nielsen_encoder_init(TwcNielsenEncoder *self)
{
  GstPad *sinkpad; // esi
  int type; // eax
  int v3; // eax
  GstPad *v4; // esi
  int v5; // eax
  int v6; // eax
  TwcNeilsenEnc_s *v7; // esi

  self->sinkpad = (GstPad *)gst_pad_new_from_static_template(&sink_factory_3, "sink");
  _gst_debug_register_funcptr(twc_nielsen_encoder_sink_event, "twc_nielsen_encoder_sink_event");
  gst_pad_set_event_function_full(self->sinkpad, twc_nielsen_encoder_sink_event, 0, 0);
  _gst_debug_register_funcptr(twc_nielsen_encoder_chain, "twc_nielsen_encoder_chain");
  gst_pad_set_chain_function_full(self->sinkpad, twc_nielsen_encoder_chain, 0, 0);
  sinkpad = self->sinkpad;
  type = gst_element_get_type();
  v3 = g_type_check_instance_cast(self, type);
  gst_element_add_pad(v3, sinkpad);
  v4 = (GstPad *)gst_pad_new_from_static_template(&src_factory_2, "src");
  self->srcpad = v4;
  v4->object.flags |= 0x1000u;
  v5 = gst_element_get_type();
  v6 = g_type_check_instance_cast(self, v5);
  gst_element_add_pad(v6, v4);
  self->bytes_per_sample = 4;
  v7 = (TwcNeilsenEnc_s *)TwcNielsenEnc_Init();
  self->nielsenEnc = v7;
  TwcNielsenEnc_SetDataCallback(v7, twc_nielsen_encoder_ApiDataCb, self);
  TwcNielsenEnc_SetErrorCallback(v7, twc_nielsen_encoder_ApiErrorCb, self);
}

/* ===========================================================================
 * FUNCTION : twc_nielsen_encoder_ApiDataCb
 * ADDRESS  : 0x0043ff74 .. 0x004403a2   (IDA ea 0x43ff74)
 * SOURCE   : ../I2jGstLib/TwcNielsenEncoder.c:527   (CU ../I2jGstLib/TwcNielsenEncoder.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xefa44
 * STATUS   : ok (hexrays)
 * SUMMARY  : SDK data callback: copy numSamps watermark samples into 1536-sample work buffers from "NielsenEncoderPool" (pts = pts_ref + samples/48kHz, duration likewise), push each filled buffer on srcpad.
 * ========================================================================= */
void __cdecl twc_nielsen_encoder_ApiDataCb(void *cbp, unsigned __int8 *data, int numSamps)
{
  int v4; // ebx
  unsigned __int8 *v5; // edi
  unsigned int v6; // eax
  unsigned int v7; // eax
  int v8; // ecx
  int v9; // ebx
  int v10; // edi
  int v11; // eax
  int v12; // eax
  int v13; // eax
  int config; // ebx
  int current_caps; // [esp+24h] [ebp-58h]
  unsigned __int8 *v16; // [esp+28h] [ebp-54h]
  char *v17; // [esp+2Ch] [ebp-50h]
  int v18[4]; // [esp+30h] [ebp-4Ch] BYREF
  guint32 v19[15]; // [esp+40h] [ebp-3Ch] BYREF

  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      twc_nielsen_encoder_debug,
      5,
      "TwcNielsenEncoder.c",
      "twc_nielsen_encoder_ApiDataCb",
      532,
      0,
      "Default data callback called with %d samples\n",
      numSamps);
  if ( numSamps > 0 )
  {
    v17 = (char *)cbp + 212;
    while ( 1 )
    {
      if ( *((guint32 *)cbp + 52) != 0 )
      {
        v4 = *((guint32 *)cbp + 67);
        v5 = *((unsigned __int8 **)cbp + 66);
      }
      else
      {
        v10 = *((guint32 *)cbp + 68);
        v18[0] = 0;
        v11 = *((guint32 *)cbp + 51);
        if ( v11 == 0 )
        {
          v13 = gst_buffer_pool_new();
          *((guint32 *)cbp + 51) = v13;
          gst_object_set_name(v13, "NielsenEncoderPool");
          config = gst_buffer_pool_get_config(*((guint32 *)cbp + 51));
          current_caps = gst_pad_get_current_caps(*((guint32 *)cbp + 47));
          gst_buffer_pool_config_set_params(config, current_caps, 1536 * v10, 1, 0);
          gst_mini_object_unref(current_caps);
          gst_allocation_params_init(v19);
          v19[1] = 15;
          v19[2] = 0;
          v19[3] = 0;
          v19[0] = 0;
          gst_buffer_pool_config_set_allocator(config, 0, v19);
          gst_buffer_pool_set_config(*((guint32 *)cbp + 51), config);
          gst_buffer_pool_set_active(*((guint32 *)cbp + 51), TRUE);   /* 0x440381: push 1 */
          v11 = *((guint32 *)cbp + 51);
        }
        gst_buffer_pool_acquire_buffer(v11, v18, 0);
        v12 = v18[0];
        *((guint32 *)cbp + 52) = v18[0];
        if ( v12 == 0 )
        {
          if ( GST_LEVEL_ERROR <= _gst_debug_min )
            gst_debug_log(
              twc_nielsen_encoder_debug,
              1,
              "TwcNielsenEncoder.c",
              "twc_nielsen_encoder_ApiDataCb",
              542,
              0,
              "No work buffer\n");
          return;
        }
        if ( gst_buffer_map(v12, v17, 3) == 0 && GST_LEVEL_ERROR <= _gst_debug_min )
          gst_debug_log(
            twc_nielsen_encoder_debug,
            1,
            "TwcNielsenEncoder.c",
            "twc_nielsen_encoder_get_wk_buf",
            402,
            0,
            "map failed\n");
        v16 = *((unsigned __int8 **)cbp + 55);
        *((guint32 *)cbp + 66) = v16;
        *((guint32 *)cbp + 67) = 1536;
        *(guint64 *)(*((guint32 *)cbp + 52) + 40) = *((guint64 *)cbp + 35)
                                                + (1000000000LL * (*((guint32 *)cbp + 74) - *((guint32 *)cbp + 72)) + 24000)
                                                / 48000;
        v4 = 1536;
        v5 = v16;
      }
      if ( v4 > numSamps )
        v4 = numSamps;
      v6 = v4 * *((guint32 *)cbp + 68);
      memcpy(v5, data, v6);
      data += v6;
      numSamps -= v4;
      v7 = *((guint32 *)cbp + 66) + v6;
      *((guint32 *)cbp + 66) = v7;
      v8 = *((guint32 *)cbp + 67) - v4;
      *((guint32 *)cbp + 67) = v8;
      *((guint32 *)cbp + 74) += v4;
      if ( v8 != 0 )
      {
        if ( numSamps <= 0 )
          return;
      }
      else
      {
        v9 = *((guint32 *)cbp + 52);
        *(guint64 *)(v9 + 56) = (1000000000LL * ((int)(v7 - *((guint32 *)cbp + 55)) / *((guint32 *)cbp + 68)) + 24000)
                             / 48000;
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
          gst_debug_log(
            twc_nielsen_encoder_debug,
            5,
            "TwcNielsenEncoder.c",
            "twc_nielsen_encoder_push_wk_buf",
            435,
            v9,
            "Pushed buffer");
        gst_buffer_unmap(v9, v17);
        *((guint32 *)cbp + 52) = 0;
        *((guint32 *)cbp + 66) = 0;
        *((guint32 *)cbp + 67) = 0;
        gst_pad_push(*((guint32 *)cbp + 47), v9);
        if ( numSamps <= 0 )
          return;
      }
    }
  }
}

/* ===========================================================================
 * FUNCTION : twc_nielsen_encoder_class_intern_init
 * ADDRESS  : 0x004403a4 .. 0x004405f4   (IDA ea 0x4403a4)
 * SOURCE   : ../I2jGstLib/TwcNielsenEncoder.c:109   (CU ../I2jGstLib/TwcNielsenEncoder.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf00a8
 * STATUS   : ok (hexrays)
 * SUMMARY  : Class init: set/get_property, install "debug-str"/"sid"/"watermark-type"/"insertion-mode"/"timecode-type", change_state vfunc, element metadata + pad templates.
 * ========================================================================= */
void __cdecl twc_nielsen_encoder_class_intern_init(gpointer klass)
{
  int v1; // eax
  int v2; // eax
  int v3; // eax
  int v4; // eax
  int v5; // eax
  int v6; // eax
  int v7; // eax
  int v8; // eax
  int v9; // eax
  int v10; // eax

  twc_nielsen_encoder_parent_class = (gpointer)g_type_class_peek_parent(klass);
  *((guint32 *)klass + 3) = twc_nielsen_encoder_set_property;
  *((guint32 *)klass + 4) = twc_nielsen_encoder_get_property;
  v1 = g_param_spec_string("debug-str", "debug-str", "debug command", ""  /* 0x49de44 */, 2);
  g_object_class_install_property(klass, 1, v1);
  v2 = g_param_spec_string("sid", "sid", "SID like FD,3601,CZ", ""  /* 0x49de44 */, 3);
  g_object_class_install_property(klass, 2, v2);
  v3 = watermark_enum_type;
  if ( watermark_enum_type == 0 )
  {
    v3 = g_enum_register_static("TwcNielsenEncoderWatermarkType", enum_values_45732);
    watermark_enum_type = v3;
  }
  v4 = g_param_spec_enum("watermark-type", "Type of watermark(s)", "Type of watermark(s)", v3, 0, 227);
  g_object_class_install_property(klass, 3, v4);
  v5 = insertion_mode_enum_type;
  if ( insertion_mode_enum_type == 0 )
  {
    v5 = g_enum_register_static("TwcNielsenEncoderInsertionMode", enum_values_45737);
    insertion_mode_enum_type = v5;
  }
  v6 = g_param_spec_enum("insertion-mode", "Refrain or Insert", "Refrain or Insert", v5, 0, 227);
  g_object_class_install_property(klass, 4, v6);
  v7 = timecode_enum_type;
  if ( timecode_enum_type == 0 )
  {
    v7 = g_enum_register_static("TwcNielsenEncoderTimecodeType", enum_values_45742);
    timecode_enum_type = v7;
  }
  v8 = g_param_spec_enum("timecode-type", "Timecode insertion type", "Timecode insertion type", v7, 1, 227);
  g_object_class_install_property(klass, 5, v8);
  _gst_debug_register_funcptr(twc_nielsen_encoder_change_state, "twc_nielsen_encoder_change_state");
  *((guint32 *)klass + 35) = twc_nielsen_encoder_change_state;
  gst_element_class_set_static_metadata(
    klass,
    "NielsenEncoder",
    "Filter/Effect/Audio/NielsenEncoder",
    "Embeds Nielsen Watermarks",
    "Michael Rubinstein <mrubinstein@weather.com>");
  v9 = gst_static_pad_template_get(&src_factory_2);
  gst_element_class_add_pad_template(klass, v9);
  v10 = gst_static_pad_template_get(&sink_factory_3);
  gst_element_class_add_pad_template(klass, v10);
}

/* ===========================================================================
 * FUNCTION : twc_nielsen_encoder_ApiErrorCb
 * ADDRESS  : 0x004405f4 .. 0x004406e0   (IDA ea 0x4405f4)
 * SOURCE   : ../I2jGstLib/TwcNielsenEncoder.c:572   (CU ../I2jGstLib/TwcNielsenEncoder.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf04c2
 * STATUS   : ok (hexrays)
 * SUMMARY  : SDK error callback: GST_ERROR log of code and/or message (3 combinations).
 * ========================================================================= */
void __cdecl twc_nielsen_encoder_ApiErrorCb(void *cbp, int code, const char *pMessage)
{
  if ( pMessage != NULL && *pMessage != 0 )
  {
    if ( code != 0 )
    {
      if ( GST_LEVEL_ERROR <= _gst_debug_min )
        gst_debug_log(
          twc_nielsen_encoder_debug,
          1,
          "TwcNielsenEncoder.c",
          "twc_nielsen_encoder_ApiErrorCb",
          579,
          0,
          "Error Code: %d -- %s\n",
          code,
          pMessage);
    }
    else if ( GST_LEVEL_ERROR <= _gst_debug_min )
    {
      gst_debug_log(
        twc_nielsen_encoder_debug,
        1,
        "TwcNielsenEncoder.c",
        "twc_nielsen_encoder_ApiErrorCb",
        581,
        0,
        "%s\n",
        pMessage);
    }
  }
  else if ( code != 0 && GST_LEVEL_ERROR <= _gst_debug_min )
  {
    gst_debug_log(
      twc_nielsen_encoder_debug,
      1,
      "TwcNielsenEncoder.c",
      "twc_nielsen_encoder_ApiErrorCb",
      586,
      0,
      "Error Code: %d\n",
      code);
  }
}

/* ===========================================================================
 * FUNCTION : nielsen_encoder_init
 * ADDRESS  : 0x004406e0 .. 0x004407b8   (IDA ea 0x4406e0)
 * SOURCE   : ../I2jGstLib/TwcNielsenEncoder.c:882   (CU ../I2jGstLib/TwcNielsenEncoder.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf0667
 * STATUS   : ok (hexrays)
 * SUMMARY  : Plugin init: create the "TwcNielsenEncoder" debug category and register the "TwcNielsenEncoder" element (rank NONE).
 * ========================================================================= */
gboolean __cdecl nielsen_encoder_init(GstPlugin *nielsen_encoder)
{
  int v2; // ebx
  int type; // eax
  int v4; // eax

  if ( twc_nielsen_encoder_debug == NULL )
    twc_nielsen_encoder_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                      "TwcNielsenEncoder",
                                                      0,
                                                      "Embeds Nielsen Watermarks");
  if ( g_atomic_pointer_get(&twc_nielsen_encoder_type_id) == 0
    && g_once_init_enter(&twc_nielsen_encoder_type_id) != 0 )
  {
    v2 = g_intern_static_string("TwcNielsenEncoder");
    type = gst_element_get_type();
    v4 = g_type_register_static_simple(
           type,
           v2,
           248,
           twc_nielsen_encoder_class_intern_init,
           320,
           twc_nielsen_encoder_init,
           0);
    g_once_init_leave(&twc_nielsen_encoder_type_id, v4);
  }
  return gst_element_register(nielsen_encoder, "TwcNielsenEncoder", 0, twc_nielsen_encoder_type_id);
}

/* ===========================================================================
 * FUNCTION : twc_nielsen_encoder_chain
 * ADDRESS  : 0x004407b8 .. 0x00440ad6   (IDA ea 0x4407b8)
 * SOURCE   : ../I2jGstLib/TwcNielsenEncoder.c:455   (CU ../I2jGstLib/TwcNielsenEncoder.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf0830
 * STATUS   : ok (hexrays)
 * SUMMARY  : Sink chain: stamp pts_ref on first buffer, lazily TwcNielsenEnc_Start, map the buffer and TwcNielsenEnc_Push the samples (QPC-timed), rolling "%5.2f%% of a core" log every 480000 samples; buffers after EOS return -3 (GST_FLOW_FLUSHING).
 * ========================================================================= */
/* NOTE: the SSE-lifted 64-bit idiom below is just (long long) arithmetic
 * on the QPC delta (kept verbatim from the raw output). */
int __cdecl twc_nielsen_encoder_chain(GstPad *pad, GstObject *parent, GstBuffer *buf)
{
  int v3; // ebp
  int pts_high; // edx
  int v5; // ebx
  LONGLONG v6; // kr00_8
  long long v7; // kr08_8
  int v8; // ebx
  LARGE_INTEGER v9; // kr10_8
  int v11; // ebx
  int type; // eax
  int v13; // eax
  LARGE_INTEGER v14; // [esp+44h] [ebp-6Ch]
  LARGE_INTEGER PerformanceCount; // [esp+54h] [ebp-5Ch] BYREF
  GstMapInfo buf_map; // [esp+60h] [ebp-50h] BYREF; .data/.size (+0x68/+0x6C) were split into v17/v18

  if ( g_atomic_pointer_get(&twc_nielsen_encoder_type_id) == 0
    && g_once_init_enter(&twc_nielsen_encoder_type_id) != 0 )
  {
    v11 = g_intern_static_string("TwcNielsenEncoder");
    type = gst_element_get_type();
    v13 = g_type_register_static_simple(
            type,
            v11,
            248,
            twc_nielsen_encoder_class_intern_init,
            320,
            twc_nielsen_encoder_init,
            0);
    g_once_init_leave(&twc_nielsen_encoder_type_id, v13);
  }
  v3 = g_type_check_instance_cast(parent, twc_nielsen_encoder_type_id);
  if ( *(guint32 *)(v3 + 192) == 0 )
  {
    pts_high = ((guint32)(((guint64)(buf->pts)) >> 32));
    *(guint32 *)(v3 + 280) = buf->pts;
    *(guint32 *)(v3 + 284) = pts_high;
    *(guint32 *)(v3 + 288) = *(guint32 *)(v3 + 292);
    if ( *(guint32 *)(v3 + 196) == 0 )
    {
      *(guint32 *)(v3 + 196) = 1;
      TwcNielsenEnc_Start(*(guint32 *)(v3 + 200));
    }
    gst_buffer_map(buf, &buf_map, GST_MAP_READ);
    v5 = buf_map.size / *(guint32 *)(v3 + 272);
    *(guint32 *)(v3 + 292) += v5;
    QueryPerformanceCounter(&PerformanceCount);
    v14 = PerformanceCount;
    TwcNielsenEnc_Push(*(guint32 *)(v3 + 200), buf_map.data, v5);
    QueryPerformanceCounter(&PerformanceCount);
    v6 = PerformanceCount.QuadPart - v14.QuadPart;
    *(guint64 *)(v3 + 304) = PerformanceCount.QuadPart - v14.QuadPart;
    *(guint32 *)(v3 + 312) = v5;
    gst_buffer_unmap(buf, &buf_map);
    v7 = tot_ticks + v6;
    tot_ticks += v6;
    v8 = tot_samps + v5;
    tot_samps = v8;
    if ( v8 == 480000 )
      goto LABEL_9;
    v9 = ticksPerSec_0;
    if ( ticksPerSec_0.QuadPart != 0 )
    {
      if ( (_gst_debug_min < GST_LEVEL_INFO) )
      {
LABEL_8:
        tot_ticks = 0;
        tot_samps = 0;
LABEL_9:
        gst_mini_object_unref(buf);
        return 0;
      }
    }
    else
    {
      QueryPerformanceFrequency(&ticksPerSec_0);
      v8 = tot_samps;
      v9 = ticksPerSec_0;
      if ( (_gst_debug_min < GST_LEVEL_INFO) )
        goto LABEL_8;
    }
    gst_debug_log(
      twc_nielsen_encoder_debug,
      4,
      "TwcNielsenEncoder.c",
      "twc_nielsen_encoder_chain",
      512,
      0,
      "%5.2f%% of a core",
      (double)((gint64)(((guint64)((unsigned long long)(1000000 * v7 / v9.QuadPart) >> 32) << 32) | (guint32)(1000000 * v7 / v9.QuadPart)))
    * 48000.0
    / (double)v8
    / 1000000.0
    * 100.0);
    goto LABEL_8;
  }
  gst_mini_object_unref(buf);
  return -3;
}

/* ===========================================================================
 * FUNCTION : twc_nielsen_encoder_sink_event
 * ADDRESS  : 0x00440ad8 .. 0x00440df5   (IDA ea 0x440ad8)
 * SOURCE   : ../I2jGstLib/TwcNielsenEncoder.c:354   (CU ../I2jGstLib/TwcNielsenEncoder.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf0be1
 * STATUS   : ok (hexrays)
 * SUMMARY  : Sink event: CAPS -> channels/format via gst_to_niel_fmt -> TwcNielsenEnc_SetNumChans/SetSampleFormat + bytes_per_sample, forward fixed caps (gst_pad_set_caps idiom); EOS -> eos flag and forward.
 * ========================================================================= */
gboolean __cdecl twc_nielsen_encoder_sink_event(GstPad *pad, GstObject *parent, GstEvent *event)
{
  guint32 *v3; // edi
  GstEventType v4; // eax
  char *v6; // eax
  int structure; // ebx
  gboolean v8; // eax
  const char *Str1; // ebp
  const GstToNielFmtEnt *v10; // ebx
  const char *Str2; // eax
  int v12; // ebx
  guint32 *v13; // edi
  int v14; // eax
  int v15; // eax
  int v16; // eax
  int v17; // edi
  int type; // eax
  int v19; // eax
  char *v20; // [esp+28h] [ebp-34h]
  gboolean v21; // [esp+28h] [ebp-34h]
  int v22; // [esp+28h] [ebp-34h]
  GstCaps *v23; // [esp+2Ch] [ebp-30h]
  GstCaps *caps; // [esp+38h] [ebp-24h] BYREF
  guint32 v25[8]; // [esp+3Ch] [ebp-20h] BYREF

  if ( g_atomic_pointer_get(&twc_nielsen_encoder_type_id) == 0
    && g_once_init_enter(&twc_nielsen_encoder_type_id) != 0 )
  {
    v17 = g_intern_static_string("TwcNielsenEncoder");
    type = gst_element_get_type();
    v19 = g_type_register_static_simple(
            type,
            v17,
            248,
            twc_nielsen_encoder_class_intern_init,
            320,
            twc_nielsen_encoder_init,
            0);
    g_once_init_leave(&twc_nielsen_encoder_type_id, v19);
  }
  v3 = (guint32 *)g_type_check_instance_cast(parent, twc_nielsen_encoder_type_id);
  v4 = event->type;
  if ( v4 == GST_EVENT_CAPS )
  {
    gst_event_parse_caps(event, &caps);
    v23 = caps;
    v6 = (char *)gst_caps_to_string(caps);
    if ( GST_LEVEL_INFO <= _gst_debug_min )
    {
      v20 = v6;
      gst_debug_log(
        twc_nielsen_encoder_debug,
        4,
        "TwcNielsenEncoder.c",
        "twc_nielsen_encoder_setcaps",
        314,
        0,
        "in caps are %s",
        v6);
      v6 = v20;
    }
    g_free(v6);
    structure = gst_caps_get_structure(v23, 0);
    if ( gst_structure_get_int(structure, "channels", v25) != 0
      && (Str1 = (const char *)gst_structure_get_string(structure, "format")) != NULL )
    {
      v10 = gst_to_niel_fmt;
      Str2 = "S16LE";
      do
      {
        while ( strcmp(Str1, Str2) != 0 )
        {
          ++v10;
          Str2 = v10->gst_name;
          if ( v10->gst_name == NULL )
            goto LABEL_16;
        }
        TwcNielsenEnc_SetNumChans(v3[50], v25[0]);
        TwcNielsenEnc_SetSampleFormat(v3[50], v10->sampFmt);
        v3[68] = v25[0] * v10->bytes_per_chan;
        ++v10;
        Str2 = v10->gst_name;
      }
      while ( v10->gst_name != NULL );
LABEL_16:
      v12 = gst_caps_copy_nth(v23, 0);
      v13 = (guint32 *)v3[47];
      v14 = gst_pad_get_type();
      if ( v13 != NULL && (*v13 != 0 && v14 == *(guint32 *)*v13 || g_type_check_instance_is_a(v13, v14) != 0) )
      {
        if ( v12 != 0 && gst_caps_is_fixed(v12) != 0 )
        {
          v16 = gst_event_new_caps(v12);
          if ( v13[18] == 1 )
            v15 = gst_pad_push_event(v13, v16);
          else
            v15 = gst_pad_send_event(v13, v16);
        }
        else
        {
          g_return_if_fail_warning(0, "gst_pad_set_caps", "caps != NULL && gst_caps_is_fixed (caps)");
          v15 = 0;
        }
      }
      else
      {
        g_return_if_fail_warning(0, "gst_pad_set_caps", "GST_IS_PAD (pad)");
        v15 = 0;
      }
      v22 = v15;
      gst_mini_object_unref(v12);
      v8 = v22;
    }
    else
    {
      v8 = 0;
    }
    v21 = v8;
    gst_mini_object_unref(event);
    return v21;
  }
  else if ( v4 == GST_EVENT_EOS )
  {
    v3[48] = 1;
    return gst_pad_push_event(v3[47], event);
  }
  else
  {
    return gst_pad_event_default(pad, parent, event);
  }
}

/* ===========================================================================
 * FUNCTION : twc_nielsen_encoder_change_state
 * ADDRESS  : 0x00440df8 .. 0x00440f3c   (IDA ea 0x440df8)
 * SOURCE   : ../I2jGstLib/TwcNielsenEncoder.c:198   (CU ../I2jGstLib/TwcNielsenEncoder.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf1116
 * STATUS   : ok (hexrays)
 * SUMMARY  : State change: chain up; READY->NULL releases the buffer pool, PAUSED->READY calls TwcNielsenEnc_Stop and clears started.
 * ========================================================================= */
GstStateChangeReturn __cdecl twc_nielsen_encoder_change_state(GstElement *element, GstStateChange transition)
{
  int v2; // edi
  int v3; // eax
  int v4; // eax
  GstStateChangeReturn v5; // ebx
  int v7; // eax
  int v8; // edi
  int type; // eax
  int v10; // eax

  if ( g_atomic_pointer_get(&twc_nielsen_encoder_type_id) == 0
    && g_once_init_enter(&twc_nielsen_encoder_type_id) != 0 )
  {
    v8 = g_intern_static_string("TwcNielsenEncoder");
    type = gst_element_get_type();
    v10 = g_type_register_static_simple(
            type,
            v8,
            248,
            twc_nielsen_encoder_class_intern_init,
            320,
            twc_nielsen_encoder_init,
            0);
    g_once_init_leave(&twc_nielsen_encoder_type_id, v10);
  }
  v2 = g_type_check_instance_cast(element, twc_nielsen_encoder_type_id);
  v3 = gst_element_get_type();
  v4 = g_type_check_class_cast(twc_nielsen_encoder_parent_class, v3);
  v5 = (*(int (__cdecl **)(GstElement *, GstStateChange))(v4 + 140))(element, transition);
  if ( v5 == GST_STATE_CHANGE_FAILURE )
    return v5;
  if ( transition == GST_STATE_CHANGE_READY_TO_NULL )
  {
    v7 = *(guint32 *)(v2 + 204);
    if ( v7 == 0 )
      return v5;
    gst_buffer_pool_set_active(v7, FALSE);   /* 0x440e76: push 0 */
    gst_object_unref(*(GObject **)(v2 + 204));
    *(guint32 *)(v2 + 204) = 0;
    return v5;
  }
  else
  {
    if ( transition != GST_STATE_CHANGE_PAUSED_TO_READY )
      return v5;
    TwcNielsenEnc_Stop(*(guint32 *)(v2 + 200));
    *(guint32 *)(v2 + 196) = 0;
    return v5;
  }
}

/* ===========================================================================
 * FUNCTION : twc_nielsen_encoder_get_property
 * ADDRESS  : 0x00440f3c .. 0x00441154   (IDA ea 0x440f3c)
 * SOURCE   : ../I2jGstLib/TwcNielsenEncoder.c:824   (CU ../I2jGstLib/TwcNielsenEncoder.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf12e0
 * STATUS   : ok (hexrays)
 * SUMMARY  : Get "sid" (rebuilt as "%s,%d,%s" FD|PC), "watermark-type"/"insertion-mode"/"timecode-type" enum getters.
 * ========================================================================= */
void __cdecl twc_nielsen_encoder_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec)
{
  int v4; // eax
  const char *v5; // esi
  const char *v6; // eax
  guint TimeCodeType; // eax
  const char *v8; // eax
  guint EncOpts; // eax
  int v10; // edi
  int type; // eax
  int v12; // eax
  char *Format; // [esp+4h] [ebp-58h]
  char check[3]; // [esp+31h] [ebp-2Bh] BYREF
  int sid; // [esp+34h] [ebp-28h] BYREF
  int isFd; // [esp+38h] [ebp-24h] BYREF
  char buf[32]; // [esp+3Ch] [ebp-20h] BYREF

  if ( g_atomic_pointer_get(&twc_nielsen_encoder_type_id) == 0
    && g_once_init_enter(&twc_nielsen_encoder_type_id) != 0 )
  {
    v10 = g_intern_static_string("TwcNielsenEncoder");
    type = gst_element_get_type();
    v12 = g_type_register_static_simple(
            type,
            v10,
            248,
            twc_nielsen_encoder_class_intern_init,
            320,
            twc_nielsen_encoder_init,
            0);
    g_once_init_leave(&twc_nielsen_encoder_type_id, v12);
  }
  v4 = g_type_check_instance_cast(object, twc_nielsen_encoder_type_id);
  if ( prop_id == 3 )
  {
    EncOpts = TwcNielsenEnc_GetEncOpts(*(guint32 *)(v4 + 200));
    g_value_set_enum(value, EncOpts);
  }
  else if ( prop_id > 3 )
  {
    if ( prop_id == 4 )
    {
      Format = (char *)TwcNielsenEnc_GetInsertionMode(*(guint32 *)(v4 + 200));
      g_value_set_enum(value, Format);
    }
    else
    {
      if ( prop_id != 5 )
        goto LABEL_5;
      TimeCodeType = TwcNielsenEnc_GetTimeCodeType(*(guint32 *)(v4 + 200));
      g_value_set_enum(value, TimeCodeType);
    }
  }
  else
  {
    if ( prop_id != 2 )
    {
LABEL_5:
      v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
      v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
      g_log(
        0,
        16,
        "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
#if I2J_V615
        /* 6.15.1 0x44218c (get_property :826): G_STRLOC + 2 lines */
        "../I2jGstLib/TwcNielsenEncoder.c:873",
#else
        "../I2jGstLib/TwcNielsenEncoder.c:871",
#endif
        "property",
        prop_id,
        pspec->name,
        v6,
        v5);
      return;
    }
    TwcNielsenEnc_GetSid(*(guint32 *)(v4 + 200), &sid, check, &isFd);
    v8 = "FD";
    if ( isFd == 0 )
      v8 = "PC";
    sprintf(buf, "%s,%d,%s", v8, sid, check);
    g_value_set_string(value, buf);
  }
}

/* ===========================================================================
 * FUNCTION : twc_nielsen_encoder_set_property
 * ADDRESS  : 0x00441154 .. 0x004415c0   (IDA ea 0x441154)
 * SOURCE   : ../I2jGstLib/TwcNielsenEncoder.c:747   (CU ../I2jGstLib/TwcNielsenEncoder.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf16c6
 * STATUS   : ok (hexrays)
 * SUMMARY  : Set under the object lock: "debug-str" ("dump" prints the sample/pctOfCore/SID/... stats block), "sid" (sscanf "%c%c,%d,%d,%c%c", TwcNielsenEnc_SetSid), and the three enum setters.
 * ========================================================================= */
void __cdecl twc_nielsen_encoder_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec)
{
  guint32 *v4; // ebx
  TwcA52MetaQueueSrc *v5; // ebp
  const char *v6; // ebx
  const char *v7; // eax
  int v8; // eax
  int string; // eax
  int v10; // edi
  double v11; // st7
  int Time; // esi
  int NumChans; // eax
  const char *Buffer; // eax
  int v15; // eax
  int v16; // eax
  int v17; // ebx
  int type; // eax
  int v19; // eax
  int v20; // edx
  LARGE_INTEGER v21; // kr00_8
  long long v22; // rax
  int v23; // [esp+40h] [ebp-40h]
  int v24; // [esp+44h] [ebp-3Ch]
  unsigned int v25; // [esp+48h] [ebp-38h]
  char source_type[3]; // [esp+56h] [ebp-2Ah] BYREF
  guint8 check[3]; // [esp+59h] [ebp-27h] BYREF
  TwcGstThreadInfo *v28; // [esp+5Ch] [ebp-24h] BYREF
  int sid; // [esp+60h] [ebp-20h] BYREF

  if ( g_atomic_pointer_get(&twc_nielsen_encoder_type_id) == 0
    && g_once_init_enter(&twc_nielsen_encoder_type_id) != 0 )
  {
    v17 = g_intern_static_string("TwcNielsenEncoder");
    type = gst_element_get_type();
    v19 = g_type_register_static_simple(
            type,
            v17,
            248,
            twc_nielsen_encoder_class_intern_init,
            320,
            twc_nielsen_encoder_init,
            0);
    g_once_init_leave(&twc_nielsen_encoder_type_id, v19);
  }
  v4 = (guint32 *)g_type_check_instance_cast(object, twc_nielsen_encoder_type_id);
  v5 = (TwcA52MetaQueueSrc *)(v4 + 3);
  g_mutex_lock(v4 + 3);
  switch ( prop_id )
  {
    case 1u:
      string = g_value_get_string(value);
      if ( g_str_has_prefix(string, "dump") == 0 )
      {
        g_printerr("Unknown cmd\n");
        goto LABEL_4;
      }
      v10 = v4[78];
      if ( v10 != 0 )
      {
        v25 = v4[76];
        v20 = v4[77];
        v21 = ticksPerSec_0;
        if ( ticksPerSec_0.QuadPart == 0 )
        {
          v23 = v4[77];
          QueryPerformanceFrequency(&ticksPerSec_0);
          v10 = v4[78];
          v20 = v23;
          v21 = ticksPerSec_0;
        }
        v24 = 1000000 * v20;
        v22 = 1000000LL * v25;
        v22 = (v22 & ~((guint64)0xFFFFFFFFu << 32)) | ((((((guint64)(v22) >> 32) & 0xFFFFFFFFu) + (v24)) & 0xFFFFFFFFu) << 32);
        v11 = (double)((gint64)(((guint64)((unsigned long long)(v22 / v21.QuadPart) >> 32) << 32) | (guint32)(v22 / v21.QuadPart)))
            * 48000.0
            / (double)v10
            / 1000000.0
            * 100.0;
      }
      else
      {
        v11 = 0.0;
      }
      /* 44128b..4412ba: the int out-var (Hex-Rays named it `sid`) receives
       * watermark-type and is printed as wm_type below. */
      g_object_get(v4, "sid", &v28, "watermark-type", &sid, NULL);
#if I2J_V615
      /* 6.15.1 twc_nielsen_encoder_set_property 0x4423a4 ("dump", :749;
       * DWARF set_property 8 -> 9 rows): the vendor library dumps its own
       * state first (TwcNielsenEnc_Dump, new import), then the block is
       * printed after a blank line with the labels widened by 2 columns
       * ("pctOfCore:" by 1 -- as in the binary). */
      TwcNielsenEnc_Dump((struct TwcNeilsenEnc_s *)v4[50]);
#endif
      Time = TwcNielsenEnc_GetTime(v4[50]);
      NumChans = TwcNielsenEnc_GetNumChans(v4[50]);
      g_printerr(
#if I2J_V615
        "\n"
                       "sample_in:        %u\n"
                       "sample_out:       %u\n"
                       "pctOfCore:       %5.2f\n"
                       "SID:              %s\n"
                       "wm_type(s):       0x%X\n"
                       "num_chans:        %d\n"
                       "time:             %d\n",
#else
        "sample_in:      %u\n"
                       "sample_out:     %u\n"
                       "pctOfCore:      %5.2f\n"
                       "SID:            %s\n"
                       "wm_type(s):     0x%X\n"
                       "num_chans:      %d\n"
                       "time:           %d\n",
#endif
        v4[73],
        v4[74],
        v11,
        (const char *)v28,
        sid,
        NumChans,
        Time);
      g_free(v28);
      g_mutex_unlock(v5);
      break;
    case 2u:
      Buffer = (const char *)g_value_get_string(value);
      if ( Buffer != NULL )
      {
        if ( sscanf(Buffer, "%c%c,%d,%c%c", source_type, &source_type[1], &sid, check, &check[1]) == 5 )
        {
          source_type[2] = 0;
          check[2] = 0;
          TwcNielsenEnc_SetSid(v4[50], sid, check, strcmp(source_type, "PC") != 0);
        }
        else if ( GST_LEVEL_ERROR <= _gst_debug_min )
        {
          gst_debug_log(
            twc_nielsen_encoder_debug,
            1,
            "TwcNielsenEncoder.c",
            "twc_nielsen_encoder_set_property",
#if I2J_V615
            778,   /* 6.15.1 0x4423a4: + 2 lines */
#else
            776,
#endif
            0,
            "Bad SID format");
        }
      }
      goto LABEL_4;
    case 3u:
      v15 = g_value_get_enum(value);
      TwcNielsenEnc_SetEncOpts(v4[50], v15);
      g_mutex_unlock(v5);
      break;
    case 4u:
      v16 = g_value_get_enum(value);
      TwcNielsenEnc_SetInsertionMode(v4[50], v16);
      g_mutex_unlock(v5);
      break;
    case 5u:
      v8 = g_value_get_enum(value);
      TwcNielsenEnc_SetTimeCodeType(v4[50], v8);
      g_mutex_unlock(v5);
      break;
    default:
      v6 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
      v7 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
      g_log(
        0,
        16,
        "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
#if I2J_V615
        /* 6.15.1 0x4423a4 (set_property :749): G_STRLOC + 2 lines */
        "../I2jGstLib/TwcNielsenEncoder.c:815",
#else
        "../I2jGstLib/TwcNielsenEncoder.c:813",
#endif
        "property",
        prop_id,
        pspec->name,
        v7,
        v6);
LABEL_4:
      g_mutex_unlock(v5);
      break;
  }
}

/* ===========================================================================
 * FUNCTION : twc_nielsen_encoder_get_type
 * ADDRESS  : 0x004415c0 .. 0x00441649   (IDA ea 0x4415c0)
 * SOURCE   : ../I2jGstLib/TwcNielsenEncoder.c:109   (CU ../I2jGstLib/TwcNielsenEncoder.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf190d
 * STATUS   : ok (hexrays)
 * SUMMARY  : G_DEFINE_TYPE getter: register "TwcNielsenEncoder" (class 248 B / instance 320 B) once.
 * ========================================================================= */
gsize twc_nielsen_encoder_get_type()
{
  int v1; // ebx
  int type; // eax
  int v3; // eax

  if ( g_atomic_pointer_get(&twc_nielsen_encoder_type_id) == 0
    && g_once_init_enter(&twc_nielsen_encoder_type_id) != 0 )
  {
    v1 = g_intern_static_string("TwcNielsenEncoder");
    type = gst_element_get_type();
    v3 = g_type_register_static_simple(
           type,
           v1,
           248,
           twc_nielsen_encoder_class_intern_init,
           320,
           twc_nielsen_encoder_init,
           0);
    g_once_init_leave(&twc_nielsen_encoder_type_id, v3);
  }
  return twc_nielsen_encoder_type_id;
}

/* ===========================================================================
 * FUNCTION : twc_nielsen_encoder_install
 * ADDRESS  : 0x0044164c .. 0x004416b7   (IDA ea 0x44164c)
 * SOURCE   : ../I2jGstLib/TwcNielsenEncoder.c:907   (CU ../I2jGstLib/TwcNielsenEncoder.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf19f5
 * STATUS   : ok (hexrays)
 * SUMMARY  : gst_plugin_register_static("TwcNielsenEncoder", 0.0.1, LGPL, Twc, weather.com); "Failed to install NielsenEncoder\n" on failure.
 * ========================================================================= */
void twc_nielsen_encoder_install()
{
  if ( gst_plugin_register_static(
         1,
         0,
         "TwcNielsenEncoder",
         "Embeds Nielsen Watermarks",
         nielsen_encoder_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install NielsenEncoder\n");
}

