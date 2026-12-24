/* ===========================================================================
 * TwcFrameMux.c -- 'twcframemux' element: assemble the TWC/TSII user frame
 *
 * Purpose in the pipeline
 * -----------------------
 * The frame composer in front of the TSII (IntelliStar 2 HD host card) and
 * the Cirrus outputs: it collects one video buffer, the primary + EM audio
 * buffers and the DPI/GPI data per output frame and packs them into the
 * 720896-byte "TWC Frame" (TsiiUserFrame) consumed by TwcFrameOut/TwcCirrus*
 * -- video plane plus two audio sections at fixed offsets and a
 * TsiiUserFrameHeader carrying CC bytes (from the TwcCcQueue VBI stream), the
 * VITC timecode and the GPI bit (armed by SCTE-35 splice inserts on the DPI
 * pad).  Audio is resynchronized to the video PTS by inserting/skipping 48
 * kHz samples (target 1602 samples/frame = 29.97fps), and S16/S32 mono/stereo
 * input is expanded to the frame's 32-bit stereo sections.
 *
 * ELEMENT / PROPERTY INVENTORY (reconstructed contract)
 * -----------------------------------------------------
 * Element "twcframemux" (GType "TwcFrameMux", GstElement subclass; class size
 * 248, instance size 1160).  Registered by twc_frame_mux_install
 * (gst_plugin_register_static v"0.0.1", "LGPL", "Twc",
 * "http://weather.com/") and framemux_init (gst_element_register).  Debug
 * category "twcframemux".
 * Metadata (gst_element_class_set_static_metadata):
 *   long name  : "FrameMux"
 *   class      : "twc/mux/cirrus/FrameMux"
 *   description: "Combines video, audio, cc, dpi into TWC Frame"
 *   author     : "Michael Rubinstein <mrubinstein@weather.com>"
 * Pad templates (static, contents in .data): "src" (src_factory_0, fixed
 * caps), request "sink_%u" (sink_factory_0, video/audio) and request "dpi_%u"
 * (dpi_sink_factory; recognized by name in request_new_pad).
 * Properties (from the PROP_* enum at TwcFrameMux.c:64):
 *   PROP_OUT_FRAMES = 1  "out-frames" int   "N of output frames"
 *                                       [0..INT_MAX, default 0, flags 1: RO]
 *   PROP_AV_DRIFT   = 2  "av-drift"   int64 "audio - video ns"
 *                                       [RO, flags 1]
 *   PROP_DEBUG_STR  = 3  "debug-str"  string "debug command" (flags 2):
 *                        "dump" -- state/frame counters/av drift + per-audio
 *                                  section stats
 *                        "swap" -- swap the primary and EM audio sections
 *   PROP_GPI_PID    = 4  "gpi-pid"    int   "PID of DPI for GPI"
 *                                       [0..0x1FFF, default 0, flags 3: RW]
 * debugFlags (TwcFrameMux_SetDebugFlags; default 1024) bit map as used in
 * twc_frame_mux_collected (INFERRED from the tests): 0x1 suppress CC, 0x2
 * suppress VITC, 0x4 suppress GPI, 0x100 trace CC pairs, 0x200 print VITC,
 * 0x400 print GPI changes.  TwcFrameMuxSt state (dump "state:") runs
 * Initial/Collected/WaitAudio/NewSeg/Push/Wait.
 *
 * Key data structures
 * -------------------
 * - TwcFrameMux (../I2jGstLib/TwcFrameMux.h:83, size 1160): srcpad + Gst-
 *   CollectPads (collect) + the output GstBufferPool/out_buf/out_map and the
 *   mapped TsiiUserFrame (twc_frame, +252), two TwcFrameMuxAudioSection
 *   blocks (324 bytes each: ainfo + audio_samp_fmt/next_out/next_in/offset/
 *   num_bufs), GstVideoInfo vinfo, the DPI pad + gpi_pid/gpi_pts/gpi_timer,
 *   state/log_count/frames_{aud,vid,out}/av_drift, the TwcCcQueueConsumer and
 *   the cc_char_q[32] CC byte ring (add/rmv), TwcFrameTestData + TwcCcDebug.
 * - TwcFrameMuxPadData (:157, size 160): GstCollectData + pad_type
 *   (TwcFrameMuxPadType: Video/Audio/EmAudio/Dpi) + pts.
 * NOTE: twc_frame_mux_class_init (:134), twc_frame_mux_copy_audio (:1093),
 * twc_frame_mux_handle_dpi_in (:1286), twc_frame_mux_debug_cmd (:236),
 * twc_frame_mux_setup_buffer_pool (:1368) and twc_frame_mux_get_buffer
 * (:1399) exist in DWARF but were inlined into the functions below (their
 * source lines appear in the gst_debug_log arguments).
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcFrameMux.c  Funcs: 18 @ 0x0040a990 .. 0x0040db13
 * Each function keeps address + original source line + DWARF DIE locator.
 * ===========================================================================*/

#include "TwcFrameMux.h"
#include <emmintrin.h>
#include <smmintrin.h>   /* SSE4.1 PMOVSXWD (_mm_cvtepi16_epi32) */
#include <stdio.h>
#include <string.h>
#include <glib.h>
#include <gst/gst.h>
#include <gst/video/video.h>
#include <gst/audio/audio.h>
#include "TwcCcQueue.h"
#include "TwcCcDebug.h"
#include "TwcFrameTestData.h"
#include "TwcDpiScte35.h"

/* File-scope statics (IDA data symbols) and TU externals. */
static GstDebugCategory *twc_frame_mux_debug;        /* "twcframemux" */
static GType g_define_type_id__volatile_17691;       /* G_DEFINE_TYPE_ONCE */
static gpointer parent_class_0;                      /* cached parent class */
/* src_factory (TwcFrameMux.c:97, .data 0x48d180) */
static GstStaticPadTemplate src_factory_0 = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS("twcframe/cirrus"));
/* sink_factory (TwcFrameMux.c:73, .data 0x48d1c0) */
static GstStaticPadTemplate sink_factory_0 = GST_STATIC_PAD_TEMPLATE("sink_%u", GST_PAD_SINK, GST_PAD_REQUEST,
    GST_STATIC_CAPS("video/x-raw, format = (string) YUY2, width = (int) 720, height = (int) 480, framerate=30000/1001; audio/x-raw, format = (string) { S16LE, S32LE }, rate = (int) 48000, channels = (int) { 1, 2 }; "));
/* dpi_sink_factory (TwcFrameMux.c:89, .data 0x48d200) */
static GstStaticPadTemplate dpi_sink_factory = GST_STATIC_PAD_TEMPLATE("dpi_%u", GST_PAD_SINK, GST_PAD_REQUEST,
    GST_STATIC_CAPS("twc/dpi;"));
/* 48 kHz samples per 29.97 Hz video frame by audio_size_ix (5-frame
 * cadence, 8008 per 5); DWARF audioSamplesPerVideo :606, .rdata 0x490fcc */
static const int audioSamplesPerVideo_17909[5] = { 1602, 1601, 1602, 1602, 1601 };
static guint8 gpibits_17953 = 0xff;                  /* last printed GPI (:882, .data 0x48d1b0) */

/* twc_frame_mux_init @ 0x40a990   [0x0040a990 .. 0x0040aac7]
 *   orig ../I2jGstLib/TwcFrameMux.c:185   DWARF .debug_info+0x37990
 *   Instance init: create the fixed-caps 'src' pad (event/query hooks), the
 *     GstCollectPads with twc_frame_mux_collected as the collected callback
 *     and init the test-pattern and CC debug helpers (debugFlags = 0x400).
 */
void __cdecl twc_frame_mux_init(TwcFrameMux *self)
{
  GstPad *srcpad;
  int type;
  int v3;

  self->srcpad = (GstPad *)gst_pad_new_from_static_template(&src_factory_0, "src");
  GST_DEBUG_REGISTER_FUNCPTR(twc_frame_mux_src_event);
  gst_pad_set_event_function_full(self->srcpad, twc_frame_mux_src_event, 0, 0);
  GST_DEBUG_REGISTER_FUNCPTR(twc_frame_mux_src_query);
  gst_pad_set_query_function_full(self->srcpad, twc_frame_mux_src_query, 0, 0);
  gst_pad_use_fixed_caps(self->srcpad);
  srcpad = self->srcpad;
  type = gst_element_get_type();
  v3 = g_type_check_instance_cast(self, type);
  gst_element_add_pad(v3, srcpad);
  self->collect = (GstCollectPads *)gst_collect_pads_new();
  GST_DEBUG_REGISTER_FUNCPTR(twc_frame_mux_collected);
  gst_collect_pads_set_function(self->collect, twc_frame_mux_collected, self);
  TwcFrameTestData_Init(&self->testGen);
  self->debugFlags = 1024;
  self->testGen.genFlags = 0;
  TwcCcDebug_Init(&self->ccDebug);
}

/* twc_frame_mux_setup_pads @ 0x40aac8   [0x0040aac8 .. 0x0040ad7a]
 *   orig ../I2jGstLib/TwcFrameMux.c:916   DWARF .debug_info+0x37b3f
 *   Classify the collected pads by their caps (video/x-raw -> vinfo,
 *     audio/x-raw -> one of the two TwcFrameMuxAudioSection blocks with
 *     sample-format mapping and fixed frame offsets 691712/705552).
 *   ABI (asm): register args self in %eax
 */
void twc_frame_mux_setup_pads(TwcFrameMux *self)
{
  GSList *data;
  int v2;
  int v3;
  TwcFrameMuxPadData *v4;
  int current_caps;
  int structure;
  int has_name;
  int v8;
  TwcFrameMuxAudioSection *audio_section;
  int v10;
  GstVideoInfo *p_vinfo;
  int num_audio;
  guint32 ainfo[83];

  data = self->collect->data;
  num_audio = 0;
  if ( data == NULL )
    return;
  p_vinfo = &self->vinfo;
  while ( 1 )
  {
    v4 = (TwcFrameMuxPadData *)data->data;
    if ( *((guint32 *)data->data + 36) == 3 )
      goto LABEL_5;
    current_caps = gst_pad_get_current_caps(v4->collect.pad);
    if ( current_caps == 0 )
      break;
    v10 = current_caps;
    structure = gst_caps_get_structure(current_caps, 0);
    if ( gst_structure_has_name(structure, "video/x-raw") != 0 )
    {
      v4->pad_type = 0;
      v2 = gst_video_info_from_caps(p_vinfo, v10);
      v3 = v10;
      if ( v2 == 0 )
      {
        g_printerr("failed to get vinfo\n");
        return;
      }
    }
    else
    {
      has_name = gst_structure_has_name(structure, "audio/x-raw");
      v3 = v10;
      if ( has_name != 0 )
      {
        v8 = gst_audio_info_from_caps(ainfo, v10);
        v3 = v10;
        if ( v8 == 0 )
        {
          g_printerr("failed to get ainfo\n");
          return;
        }
        if ( ++num_audio == 1 )
        {
          audio_section = self->audio_section;
          v4->pad_type = 1;
          self->audio_section[0].audio_offset = 691712;
        }
        else
        {
          audio_section = &self->audio_section[1];
          v4->pad_type = 2;
          self->audio_section[1].audio_offset = 705552;
        }
        memcpy(&audio_section->ainfo, ainfo, sizeof(audio_section->ainfo));
        audio_section->audio_pad = v4;
        if ( ainfo[4] == 1 )
        {
          if ( ainfo[5] == 2 )
          {
            audio_section->audio_samp_fmt = 1;
          }
          else if ( ainfo[5] == 4 )
          {
            audio_section->audio_samp_fmt = 2;
          }
        }
        else if ( ainfo[5] == 4 )
        {
          audio_section->audio_samp_fmt = 3;
        }
        else if ( ainfo[5] == 8 )
        {
          audio_section->audio_samp_fmt = 4;
        }
      }
      else
      {
        v4->pad_type = 4;
        if ( GST_LEVEL_ERROR <= _gst_debug_min )
        {
          gst_debug_log(twc_frame_mux_debug, 1, "TwcFrameMux.c", "twc_frame_mux_setup_pads", 999, 0, "Unknown pad type");
          v3 = v10;
        }
      }
    }
    gst_mini_object_unref(v3);
LABEL_5:
    data = data->next;
    if ( data == NULL )
      return;
  }
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      twc_frame_mux_debug,
      5,
      "TwcFrameMux.c",
      "twc_frame_mux_setup_pads",
      933,
      v4->collect.pad,
      "Sink pad caps were not set before pushing");
}

/* twc_frame_mux_class_intern_init @ 0x40ad7c   [0x0040ad7c .. 0x0040af7e]
 *   orig ../I2jGstLib/TwcFrameMux.c:106   DWARF .debug_info+0x37e1d
 *   G_DEFINE_TYPE intern-init with class_init inlined: install GObject
 *     set/get_property + dispose, the four properties (inventory above),
 *     GstElement request/release/change_state vfuncs and the three pad
 *     templates + metadata.
 */
void __cdecl twc_frame_mux_class_intern_init(gpointer klass)
{
  int v1;
  int v2;
  int v3;
  int v4;
  int v5;
  int v6;
  int v7;

  parent_class_0 = (gpointer)g_type_class_peek_parent(klass);
  /* GObjectClass: dispose (+20), set_property (+12), get_property (+16) */
  *((guint32 *)klass + 5) = twc_frame_mux_dispose;
  *((guint32 *)klass + 3) = twc_frame_mux_set_property;
  *((guint32 *)klass + 4) = twc_frame_mux_get_property;
  v1 = g_param_spec_int("out-frames", "out-frames", "N of output frames", 0, 0x7FFFFFFF, 0, 1);   /* PROP_OUT_FRAMES, RO */
  g_object_class_install_property(klass, 1, v1);
  v2 = g_param_spec_int64("av-drift", "av-drift", "audio - video ns", 0, G_MAXINT64, 0, 1)   /* 0x40adf6 */;   /* PROP_AV_DRIFT, RO */
  g_object_class_install_property(klass, 2, v2);
  v3 = g_param_spec_string("debug-str", "debug-str", "debug command", "", 2)   /* default "" at .rdata 0x490A69 */;   /* PROP_DEBUG_STR */
  g_object_class_install_property(klass, 3, v3);
  v4 = g_param_spec_int("gpi-pid", "gpi-pid", "PID of DPI for GPI", 0, 0x1FFF, 0, 3);   /* PROP_GPI_PID, RW */
  g_object_class_install_property(klass, 4, v4);
  /* GstElementClass: request_new_pad (+124), release_pad (+128),
   * change_state (+140) */
  *((guint32 *)klass + 31) = twc_frame_mux_request_new_pad;
  *((guint32 *)klass + 32) = twc_frame_mux_release_pad;
  *((guint32 *)klass + 35) = twc_frame_mux_change_state;
  gst_element_class_set_static_metadata(
    klass,
    "FrameMux",
    "twc/mux/cirrus/FrameMux",
    "Combines video, audio, cc, dpi into TWC Frame",
    "Michael Rubinstein <mrubinstein@weather.com>");
  v5 = gst_static_pad_template_get(&src_factory_0);
  gst_element_class_add_pad_template(klass, v5);
  v6 = gst_static_pad_template_get(&sink_factory_0);
  gst_element_class_add_pad_template(klass, v6);
  v7 = gst_static_pad_template_get(&dpi_sink_factory);
  gst_element_class_add_pad_template(klass, v7);
}

/* twc_frame_mux_copy_video @ 0x40af80   [0x0040af80 .. 0x0040b00f]
 *   orig ../I2jGstLib/TwcFrameMux.c:1009   DWARF .debug_info+0x380d5
 *   .isra fragment: gst_video_frame_map the incoming video buffer and row-
 *     copy 1440-byte lines (720x480-ish) into the frame's video plane, then
 *     count frames_vid.
 *   ABI (asm): register args a1 in %eax, a2 in %edx
 */
// Alternative name is '_twc_frame_mux_copy_video.isra.1'
void twc_frame_mux_copy_video(TwcFrameMux *self, GstBuffer *vid_buf, GstBuffer *out_buf)
{
  /* out_buf is unused: GCC's IPA-SRA dropped it from the .isra.1 clone,
   * which takes self in %eax and vid_buf in %edx (0x40af80). */
  GstVideoFrame vid_frame;
  TsiiUserFrame *frame;
  guint8 *d, *s;
  int line;

  gst_video_frame_map(&vid_frame, &self->vinfo, vid_buf, GST_MAP_READ);
  frame = self->twc_frame;
  frame->header.videoSize = 691200;          /* 480 lines x 1440 bytes */
  d = frame->video;
  s = (guint8 *)GST_VIDEO_FRAME_PLANE_DATA(&vid_frame, 0);
  for ( line = 0; line < 480; line++ )
  {
    memcpy(d, s, 1440);
    s += GST_VIDEO_FRAME_PLANE_STRIDE(&vid_frame, 0);
    d += 1440;
  }
  gst_video_frame_unmap(&vid_frame);
  self->frames_vid++;
}

/* twc_frame_mux_collected @ 0x40b010   [0x0040b010 .. 0x0040c49c]
 *   orig ../I2jGstLib/TwcFrameMux.c:564   DWARF .debug_info+0x38239
 *   The collect callback and heart of the element: first pass drives the
 *     audio sections (per-section sample accounting with A/V drift correction
 *     by inserting/skipping samples and the S16/S32 mono/stereo -> 32-bit
 *     stereo expansions, inlined twc_frame_mux_copy_audio), then pops the
 *     video (copy_video + first-segment forwarding) and the DPI buffers
 *     (inlined twc_frame_mux_handle_dpi_in: hex dump, SCTE-35 splice parse ->
 *     GPI arm timing), fills the TsiiUserFrameHeader (CC from the cc_char_q
 *     fed by the TwcCcQueue VBI, VITC bytes, GPI bit), runs the test generator
 *     and pushes the finished frame downstream, logging drift every 299
 *     frames.
 */
GstFlowReturn __cdecl twc_frame_mux_collected(GstCollectPads *pads, gpointer user_data)
{
  int i;
  char *v3;
  char *v4;
  int v7;
  int v8;
  gint64 v9;
  gint64 v10;
  int v11;
  gint64 v12;
  int v13;
  unsigned int v14;
  guint32 *v15;
  __m128i *v16;
  unsigned int v17;
  int v18;
  int v19;
  int v20;
  int v21;
  int v22;
  guint32 *v23;
  int v24;
  guint32 *v25;
  guint32 *v26;
  int v27;
  int v28;
  int v29;
  int v30;
  int v31;
  char *v32;
  int v33;
  int v34;
  int v35;
  unsigned int v36;
  unsigned int v37;
  TwcCcQueueConsumer *v38;
  VBIData_t *Vbi;
  int v40;
  guint8 cc_count;
  char *payload;
  int v43;
  int v44;
  int v45;
  char v46;
  char v47;
  char v48;
  int v49;
  int v50;
  VITCData_t v51;
  VITCData_t v52;
  VITCData_t v53;
  VITCData_t v54;
  int v55;
  int gpiBits;
  GstFlowReturn v57;
  int v58;
  int v59;
  int v60;
  int config;
  int current_caps;
  int v63;
  int v64;
  int *v65;
  int v66;
  int *v67;
  int v68;
  unsigned int v69;
  unsigned int pts;
  unsigned int pts_high;
  int v72;
  int v73;
  int v74;
  int v75;
  guint32 *v76;
  gint16 *v77;
  int v78;
  unsigned int v79;
  __m128i v80;
  int v81;
  signed int v82;
  unsigned int v83;
  int v84;
  unsigned int v85;
  __m128i v86;
  __m128i v87;
  __m128i v88;
  int v89;
  unsigned int v90;
  int v91;
  unsigned int v92;
  int v93;
  unsigned int v94;
  __m128i v95;
  unsigned int v96;
  int v97;
  int v98;
  gint64 Buffer;
  char v100;
  char v101;
  int v102;
  TsiiUserFrameHeader *hdr;
  TsiiUserFrameHeader *hdra;
  gint audio_size;
  gint audio_sizea;
  GstBuffer *buf;
  GstBuffer *bufa;
  int v109;
  int v110;
  int64_t pts27;
  int v112;
  char *v113;
  int v114;
  int v115;
  int v116;
  gint64 v117;
  int v118;
  unsigned int v119;
  int v120;
  uint32_t nu1;
  int v122;
  TwcFrameMuxAudioSection *as;
  int v124[3];
  guint32 v125[8];
  /* Hex-Rays split two GstMapInfo locals: v126 @esp+0xAC (.data/.size
   * +0xB4/+0xB8 -> v127/v128) and v130 @esp+0x130 (.data/.size +0x138/+0x13C
   * -> v131/v132).  The inlined twc_frame_mux_handle_dpi_in's hex-dump line
   * buffer shares the 0x130 slot in the original (40b51c), so it was also
   * spelled v130. */
  GstMapInfo dpi_map;    /* esp+0xAC  (40b44b) */
  TwcDpiScte35SpliceInfo v129;
  GstMapInfo aud_map;    /* esp+0x130 (40b122) */
  char dump_line[128];   /* INFERRED size: the 0x130.. slot up to the saved registers is 0x80 bytes; a line holds 32 "%02X " = 97 bytes */

  /* NOTE (marked): user_data is TwcFrameMux* seen through dword offsets --
   * +46 srcpad, +47 collect, +48 bufferPool, +49 out_buf, +63 twc_frame,
   * +66/67 + 81*i: audio_section[i].ready/audio_pad, +142..146 + 81*i:
   * audio_section[i].audio_samp_fmt/audio_next_out/audio_next_in/
   * audio_offset/num_bufs (sections at +264, stride 324; the raw bases them
   * at +256 with dword index +8), +228 audio_size_ix, +229 pads_setup,
   * +230 seg_sent, +265 state, +267/268/269 frames_aud/vid/out, +131
   * (qword) gpi_pts, +272 ccq, +281/282 cc_char_q add/rmv, +287 debugFlags.
   * copy_audio / handle_dpi_in are inlined here (see the debug log names). */
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(twc_frame_mux_debug, 5, "TwcFrameMux.c", "twc_frame_mux_collected", 569, user_data, "Pads collected");
  *((guint32 *)user_data + 265) = 1;   /* state = Collected */
  if ( *((guint32 *)user_data + 229) == 0 )
  {
    *((guint32 *)user_data + 229) = 1;
    twc_frame_mux_setup_pads((TwcFrameMux *)user_data);
    if ( *((guint32 *)user_data + 48) == 0 )
    {
      v60 = gst_buffer_pool_new();
      *((guint32 *)user_data + 48) = v60;
      gst_object_set_name(v60, "TwcFrameMuxPool");
      config = gst_buffer_pool_get_config(*((guint32 *)user_data + 48));
      current_caps = gst_pad_get_current_caps(*((guint32 *)user_data + 46));
      gst_buffer_pool_config_set_params(config, current_caps, 720896, 1, 0);
      if ( current_caps != 0 )
        gst_mini_object_unref(current_caps);
      gst_allocation_params_init(v125);
      v125[1] = 15;
      v125[2] = 0;
      v125[3] = 0;
      v125[0] = 0;
      gst_buffer_pool_config_set_allocator(config, 0, v125);
      gst_buffer_pool_set_config(*((guint32 *)user_data + 48), config);
      gst_buffer_pool_set_active(*((GstBufferPool **)user_data + 48), TRUE);   /* 0x40bb5f */
    }
  }
  if ( *((guint32 *)user_data + 49) == 0 )
  {
    v124[0] = 0;
    v74 = *((guint32 *)user_data + 48);
    if ( v74 != 0 )
    {
      gst_buffer_pool_acquire_buffer(v74, v124, 0);
      v75 = v124[0];
    }
    else
    {
      v75 = gst_buffer_new_allocate(0, 720896, 0);
    }
    *((guint32 *)user_data + 49) = v75;
    if ( v75 == 0 )
    {
      if ( GST_LEVEL_ERROR <= _gst_debug_min )
        gst_debug_log(
          twc_frame_mux_debug,
          1,
          "TwcFrameMux.c",
          "twc_frame_mux_collected",
          592,
          0,
          "Can't allocate buffer");
      return GST_FLOW_ERROR;
    }
    gst_buffer_map(v75, (char *)user_data + 200, 2);
    v76 = *((guint32 **)user_data + 52);
    *((guint32 *)user_data + 63) = v76;
    v76[8] = 0;
    v76[9] = 0;
    v76[10] = 0;
  }
  audio_size = audioSamplesPerVideo_17909[*((guint32 *)user_data + 228)];
  buf = NULL;
  for ( i = 0; i != 2; ++i )
  {
    v3 = (char *)user_data + 324 * i + 256;
    if ( *((guint32 *)user_data + 81 * i + 67) == 0 || *((guint32 *)user_data + 81 * i + 66) != 0 )
      continue;
    v7 = gst_collect_pads_peek(*((guint32 *)user_data + 47), *((guint32 *)user_data + 81 * i + 67));
    v109 = v7;
    if ( v7 == 0 )
      goto LABEL_32;
    gst_buffer_map(v7, &aud_map, GST_MAP_READ);
    v110 = *((guint32 *)user_data + 81 * i + 143);
    as = (TwcFrameMuxAudioSection *)(audio_size - v110);
    v8 = *((guint32 *)user_data + 81 * i + 144);
    v122 = v8;
    v120 = aud_map.size / *((guint32 *)user_data + 81 * i + 73) - v8;
    if ( v110 == 0 )
    {
      v9 = *(guint64 *)(v109 + 40) + 1000000000LL * v8 / 48000;
      *(guint64 *)(*((guint32 *)user_data + 81 * i + 67) + 152) = v9;
      v117 = *((guint64 *)user_data + 32);
      if ( (((guint32)(((guint64)(v117)) >> 32)) & (unsigned int)v117) != 0xFFFFFFFF )
      {
        v10 = v9 - v117;
        v11 = 48000 * ((guint32)(((guint64)(v10)) >> 32));
        v12 = 48000LL * (unsigned int)v10;
        Buffer = ((guint64)(guint32)(v11 + ((guint32)(((guint64)(v12)) >> 32))) << 32) | (guint32)(v12);
        v13 = Buffer / 1000000000 - 1602;
        v118 = v13;
        if ( v13 > 10 )
        {
          v14 = audio_size - v110;
          if ( v13 <= (int)as )
            v14 = Buffer / 1000000000 - 1602;
          v15 = (guint32 *)(*((guint32 *)user_data + 81 * i + 145) + *((guint32 *)user_data + 63));
          if ( (int)v14 <= 0 )
          {
            v19 = 0;
LABEL_26:
            *((guint32 *)user_data + 81 * i + 143) = v14 + v19;
            if ( GST_LEVEL_INFO <= _gst_debug_min )
              gst_debug_log(
                twc_frame_mux_debug,
                4,
                "TwcFrameMux.c",
                "twc_frame_mux_copy_audio",
                1155,
                0,
                "drift=%d, inserted=%d",
                v118,
                v14);
            goto LABEL_28;
          }
          if ( 2 * (v14 >> 1) != 0 && v14 > 2 )
          {
            v16 = (__m128i *)(*((guint32 *)user_data + 81 * i + 145) + *((guint32 *)user_data + 63));
            v17 = 0;
            do
            {
              *v16 = _mm_setzero_si128();
              ++v17;
              ++v16;
            }
            while ( v14 >> 1 > v17 );
            v18 = 2 * (v14 >> 1);
            v15 += 4 * (v14 >> 1);
            if ( v18 == v14 )
              goto LABEL_25;
          }
          else
          {
            v18 = 0;
          }
          do
          {
            *v15 = 0;
            v15[1] = 0;
            v15 += 2;
            ++v18;
          }
          while ( (int)v14 > v18 );
LABEL_25:
          v19 = *((guint32 *)user_data + 81 * i + 143);
          goto LABEL_26;
        }
        if ( v13 < -10 )
        {
          v98 = 1602 - Buffer / 1000000000;
          if ( -v118 > v120 )
            v98 = v120;
          *((guint32 *)user_data + 81 * i + 144) = v98 + v122;
          v120 -= v98;
          if ( GST_LEVEL_INFO <= _gst_debug_min )
            gst_debug_log(
              twc_frame_mux_debug,
              4,
              "TwcFrameMux.c",
              "twc_frame_mux_copy_audio",
              1167,
              0,
              "drift=%d, skipped=%d",
              v118,
              v98);
          goto LABEL_28;
        }
      }
    }
    v64 = audio_size - v110;
    if ( v120 <= (int)as )
      v64 = v120;
    v119 = v64;
    v65 = (int *)(*((guint32 *)user_data + 63) + *((guint32 *)user_data + 81 * i + 145) + 8 * v110);
    v66 = *((guint32 *)user_data + 81 * i + 142);
    if ( v66 == 2 )
    {
      v92 = (int)aud_map.data + 4 * v122;
      if ( (int)v119 <= 0 )
        goto LABEL_146;
      v116 = 4 * (v119 >> 2);
      v93 = 0;
      if ( v119 > 0xB && ((unsigned int)v65 >= v92 + 4 * v119 || v92 >= (unsigned int)&v65[2 * v119]) && v116 != 0 )
      {
        v94 = 0;
        do
        {
          v95 = _mm_loadu_si128((const __m128i *)(v92 + v93));
          *(__m128i *)((char *)v65 + 2 * v93) = _mm_shuffle_epi32(v95, 80);
          *(__m128i *)((char *)v65 + 2 * v93 + 16) = _mm_shuffle_epi32(v95, 250);
          ++v94;
          v93 += 16;
        }
        while ( v94 < v119 >> 2 );
        v92 += 16 * (v119 >> 2);
        v65 += 8 * (v119 >> 2);
        v93 = 4 * (v119 >> 2);
        if ( v119 == v116 )
          goto LABEL_127;
      }
      v96 = v92 - 4 * v93;
      v113 = (char *)user_data + 324 * i + 256;
      do
      {
        v97 = *(guint32 *)(v96 + 4 * v93);
        v65[1] = v97;
        *v65 = v97;
        v65 += 2;
        ++v93;
      }
      while ( (int)v119 > v93 );
    }
    else if ( v66 <= 2 )
    {
      if ( v66 != 1 )
        goto LABEL_146;
      v83 = (int)aud_map.data + 2 * v122;
      if ( (int)v119 <= 0 )
        goto LABEL_146;
      v115 = 8 * (v119 >> 3);
      if ( v119 > 7 && ((unsigned int)v65 >= v83 + 2 * v119 || v83 >= (unsigned int)&v65[2 * v119]) && v115 != 0 )
      {
        v84 = 0;
        v85 = 0;
        do
        {
          v86 = _mm_loadu_si128((const __m128i *)(v83 + v84));
          v87 = _mm_slli_epi32(_mm_cvtepi16_epi32(v86), 0x10u);
          v88 = _mm_slli_epi32(_mm_cvtepi16_epi32(_mm_srli_si128(v86, 8)), 0x10u);
          *(__m128i *)&v65[v84] = _mm_shuffle_epi32(v87, 80);
          *(__m128i *)&v65[v84 + 4] = _mm_shuffle_epi32(v87, 250);
          *(__m128i *)&v65[v84 + 8] = _mm_shuffle_epi32(v88, 80);
          *(__m128i *)&v65[v84 + 12] = _mm_shuffle_epi32(v88, 250);
          ++v85;
          v84 += 16;
        }
        while ( v85 < v119 >> 3 );
        v89 = 8 * (v119 >> 3);
        v83 += 16 * (v119 >> 3);
        v65 += 16 * (v119 >> 3);
        if ( v119 == v115 )
          goto LABEL_127;
      }
      else
      {
        v89 = 0;
      }
      v90 = v83 - 2 * v89;
      v113 = (char *)user_data + 324 * i + 256;
      do
      {
        v91 = *(gint16 *)(v90 + 2 * v89) << 16;
        v65[1] = v91;
        *v65 = v91;
        v65 += 2;
        ++v89;
      }
      while ( (int)v119 > v89 );
    }
    else if ( v66 == 3 )
    {
      v77 = (gint16 *)((int)aud_map.data + 4 * v122);
      if ( (int)v119 <= 0 )
        goto LABEL_146;
      v114 = 4 * (v119 >> 2);
      if ( v119 > 3 && (v65 >= (int *)&v77[2 * v119] || v77 >= (gint16 *)&v65[2 * v119]) && v114 != 0 )
      {
        v78 = 0;
        v79 = 0;
        do
        {
          v80 = _mm_loadu_si128((const __m128i *)&v77[v78]);
          *(__m128i *)&v65[v78] = _mm_slli_epi32(_mm_cvtepi16_epi32(v80), 0x10u);
          *(__m128i *)&v65[v78 + 4] = _mm_slli_epi32(_mm_cvtepi16_epi32(_mm_srli_si128(v80, 8)), 0x10u);
          ++v79;
          v78 += 8;
        }
        while ( v79 < v119 >> 2 );
        v81 = 4 * (v119 >> 2);
        v77 += 8 * (v119 >> 2);
        v65 += 8 * (v119 >> 2);
        if ( v119 == v114 )
          goto LABEL_127;
        v113 = (char *)user_data + 324 * i + 256;
        v82 = v119;
      }
      else
      {
        v81 = 0;
        v113 = (char *)user_data + 324 * i + 256;
        v82 = v119;
      }
      do
      {
        *v65 = *v77 << 16;
        v65[1] = v77[1] << 16;
        v65 += 2;
        v77 += 2;
        ++v81;
      }
      while ( v82 > v81 );
    }
    else
    {
      if ( v66 != 4 )
        goto LABEL_146;
      v67 = (int *)((int)aud_map.data + 8 * v122);
      if ( v64 <= 0 )
        goto LABEL_146;
      v112 = 2 * ((unsigned int)v64 >> 1);
      v68 = 0;
      if ( (unsigned int)v64 > 5 && (v65 >= v67 + 4 || v67 >= v65 + 4) && v112 != 0 )
      {
        v69 = 0;
        do
        {
          *(__m128i *)((char *)v65 + v68) = _mm_loadu_si128((const __m128i *)((char *)v67 + v68));
          ++v69;
          v68 += 16;
        }
        while ( v69 < v119 >> 1 );
        v67 += 4 * (v119 >> 1);
        v65 += 4 * (v119 >> 1);
        v68 = 2 * (v119 >> 1);
        if ( v119 == v112 )
          goto LABEL_127;
      }
      v113 = (char *)user_data + 324 * i + 256;
      do
      {
        *v65 = *v67;
        v65[1] = v67[1];
        v65 += 2;
        v67 += 2;
        ++v68;
      }
      while ( (int)v119 > v68 );
    }
    v3 = v113;
LABEL_127:
    v110 = *((guint32 *)user_data + 81 * i + 143);
    v122 = *((guint32 *)user_data + 81 * i + 144);
LABEL_146:
    *((guint32 *)user_data + 81 * i + 143) = v110 + v119;
    *((guint32 *)user_data + 81 * i + 144) = v122 + v119;
    v120 -= v119;
LABEL_28:
    gst_buffer_unmap(v109, &aud_map);
    gst_mini_object_unref(v109);
    if ( v120 == 0 )
    {
      v73 = gst_collect_pads_pop(*((guint32 *)user_data + 47), *((guint32 *)user_data + 81 * i + 67));
      gst_mini_object_unref(v73);
      *((guint32 *)user_data + 81 * i + 144) = 0;
      ++*((guint32 *)user_data + 81 * i + 146);
    }
    if ( audio_size > *((guint32 *)user_data + 81 * i + 143) )
    {
      if ( *((guint32 *)v3 + 2) != 0 )
        continue;
LABEL_32:
      buf = (GstBuffer *)((char *)buf + 1);
      continue;
    }
    *((guint32 *)v3 + 2) = 1;
    *((guint32 *)user_data + 81 * i + 143) = 0;
  }
  v4 = (char *)user_data;
  if ( buf != NULL )
  {
    *((guint32 *)user_data + 265) = 2;
    return GST_FLOW_OK;
  }
  hdr = *((TsiiUserFrameHeader **)user_data + 63);
  hdr->audioSize = audio_size;
  hdr->sapSize = audio_size;
  v20 = *((guint32 *)user_data + 228);
  if ( v20 == 4 )
    v21 = 0;
  else
    v21 = v20 + 1;
  *((guint32 *)user_data + 228) = v21;
  ++*((guint32 *)user_data + 267);
  *((guint32 *)user_data + 66) = 0;
  *((guint32 *)user_data + 147) = 0;
  v22 = *((guint32 *)user_data + 47);
  if ( *(guint32 *)(v22 + 64) != 0 )
  {
    v23 = *(guint32 **)(v22 + 64);
    while ( 1 )
    {
      v30 = *v23;
      v31 = *(guint32 *)(*v23 + 144);
      if ( v31 == 0 )
        break;
      if ( v31 == 3 && (bufa = (GstBuffer *)gst_collect_pads_pop(*((guint32 *)user_data + 47), *v23)) != NULL )
      {
        gst_buffer_map(bufa, &dpi_map, GST_MAP_READ);
        hdra = ((TsiiUserFrameHeader *)dpi_map.data);
        nu1 = ((TsiiUserFrameHeader *)dpi_map.data)->nu1;
        pts27 = ((TsiiUserFrameHeader *)dpi_map.data)->pts27;
        audio_sizea = (int)dpi_map.size - 16;
        if ( GST_LEVEL_INFO <= _gst_debug_min )
          gst_debug_log(
            twc_frame_mux_debug,
            4,
            "TwcFrameMux.c",
            "twc_frame_mux_handle_dpi_in",
            1303,
            0,
            "DPI rx, pid=%d, len=%d, pts_adj=%lld",
            nu1,
            audio_sizea,
            ((TsiiUserFrameHeader *)dpi_map.data)->pts27);
        if ( twc_frame_mux_debug->threshold > 3 && audio_sizea > 0 )
        {
          v32 = &dump_line[sprintf(dump_line, "%02X ", hdra->cc.isValid)];
          v33 = 0;
          while ( ++v33 != audio_sizea )
          {
            while ( 1 )
            {
              v32 += sprintf(v32, "%02X ", *(&hdra->cc.isValid + v33));
              if ( v33 % 32 != 31 )
                break;
              g_printerr("%s\n", dump_line);
              v32 = dump_line;
              if ( ++v33 == audio_sizea )
                goto LABEL_51;
            }
          }
LABEL_51:
          if ( v32 != dump_line )
            g_printerr("%s\n", dump_line);
        }
        if ( nu1 == *((guint32 *)user_data + 260)
          && TwcDpiScte35_ParseSpliceInfo(&v129, (guint8 *)&hdra->cc) == 0
          && v129.splice_command_type == 5
          && v129.cmd_splice_insert.splice_event_cancel_indicator == 0
          && v129.cmd_splice_insert.out_of_network_indicator != 0 )
        {
          if ( GST_LEVEL_INFO <= _gst_debug_min )
          {
            pts = bufa->pts;
            pts_high = ((guint32)(((guint64)(bufa->pts)) >> 32));
            if ( (pts_high & pts) == 0xFFFFFFFF )
              gst_debug_log(
                twc_frame_mux_debug,
                4,
                "TwcFrameMux.c",
                "twc_frame_mux_handle_dpi_in",
                1344,
                0,
                "pts %u:%02u:%02u.%09u avail_num %d ",
                99,
                99,
                99,
                999999999,
                v129.cmd_splice_insert.avail_num);
            else
              gst_debug_log(
                twc_frame_mux_debug,
                4,
                "TwcFrameMux.c",
                "twc_frame_mux_handle_dpi_in",
                1344,
                0,
                "pts %u:%02u:%02u.%09u avail_num %d ",
                (unsigned int)(((guint64)(((guint64)(guint32)(pts_high) << 32) | (guint32)(pts))) / 0x34630B8A000LL),
                (unsigned int)(((guint64)(((guint64)(guint32)(pts_high) << 32) | (guint32)(pts))) / 0xDF8475800LL % 0x3C),
                (unsigned int)(((guint64)(((guint64)(guint32)(pts_high) << 32) | (guint32)(pts))) / 0x3B9ACA00 % 0x3C),
                (unsigned int)(((guint64)(((guint64)(guint32)(pts_high) << 32) | (guint32)(pts))) % 0x3B9ACA00),
                v129.cmd_splice_insert.avail_num);
          }
          if ( v129.cmd_splice_insert.splice_immediate_flag != 0 )
          {
            v72 = ((guint32)(((guint64)(bufa->pts)) >> 32));
            *((guint32 *)user_data + 262) = bufa->pts;
            *((guint32 *)user_data + 263) = v72;
          }
          else
          {
            *((guint64 *)user_data + 131) = pts27
                                         + gst_util_uint64_scale(
                                             *(guint64 *)((guint32 *)&v129.cmd_private_command + 6),
                                             100000,
                                             9);
          }
        }
        gst_buffer_unmap(bufa, &dpi_map);
        gst_mini_object_unref(bufa);
        v23 = (guint32 *)v23[1];
        if ( v23 == NULL )
        {
LABEL_55:
          v4 = (char *)user_data;
          hdr = *((TsiiUserFrameHeader **)user_data + 63);
          goto LABEL_56;
        }
      }
      else
      {
LABEL_39:
        v23 = (guint32 *)v23[1];
        if ( v23 == NULL )
          goto LABEL_55;
      }
    }
    v24 = gst_collect_pads_pop(*((guint32 *)user_data + 47), *v23);
    v25 = (guint32 *)v24;
    if ( v24 != 0 )
    {
      v26 = *((guint32 **)user_data + 49);
      v27 = *(guint32 *)(v24 + 40);
      v28 = v25[11];
      v26[10] = v27;
      v26[11] = v28;
      *((guint32 *)user_data + 64) = v27;
      *((guint32 *)user_data + 65) = v28;
      v29 = v25[15];
      v26[14] = v25[14];
      v26[15] = v29;
      twc_frame_mux_copy_video((TwcFrameMux *)user_data, (GstBuffer *)v25,
                               ((TwcFrameMux *)user_data)->out_buf);
      gst_mini_object_unref(v25);
      if ( *((guint32 *)user_data + 230) == 0 )
      {
        *((guint32 *)user_data + 230) = 1;
        *((guint32 *)user_data + 265) = 3;
        v63 = gst_event_new_segment(v30 + 16);
        if ( gst_pad_push_event(*((guint32 *)user_data + 46), v63) == 0
          && GST_LEVEL_WARNING <= _gst_debug_min )
        {
          gst_debug_log(
            twc_frame_mux_debug,
            2,
            "TwcFrameMux.c",
            "twc_frame_mux_collected",
            693,
            user_data,
            "New segment event was not handled");
        }
      }
    }
    goto LABEL_39;
  }
LABEL_56:
  v34 = *((guint32 *)v4 + 67);
  if ( v34 != 0 )
    *((guint64 *)v4 + 135) = *(guint64 *)(v34 + 152) - *(guint64 *)(*((guint32 *)v4 + 49) + 40);
  hdr->cc.ccData[1] = 0x80;
  hdr->cc.ccData[0] = 0x80;
  hdr->cc.isValid = 0;
  hdr->gpi.gpiBits = 0;
  hdr->gpi.isValid = 0;
  TwcFrameTestData_Gen((TwcFrameTestData *)(v4 + 1132), hdr);
  v35 = *((guint32 *)v4 + 49);
  v36 = *(guint32 *)(v35 + 40);
  v37 = *(guint32 *)(v35 + 44);
  hdr->pts27 = 27 * ((guint64)(((guint64)(guint32)(v37) << 32) | (guint32)(v36))) / 0x3E8;
  v38 = *((TwcCcQueueConsumer **)v4 + 272);
  if ( v38 != NULL )
  {
    Vbi = TwcCcQueueConsumer_FindVbi(v38, ((gint64)(((guint64)(guint32)(v37) << 32) | (guint32)(v36))));
    v40 = *((guint32 *)v4 + 287);
    if ( (v40 & 1) == 0 )
    {
      if ( Vbi != NULL )
      {
        cc_count = Vbi->cc_count;
        if ( cc_count != 0 )
        {
          payload = (char *)Vbi->CCData[0].payload;
          v43 = 0;
          while ( 2 )
          {
            v46 = *(guint8 *)&Vbi->CCData[v43];   /* type:2 | valid:1 | rsvd:5 */
            if ( (v46 & 4) == 0 || (v46 & 3) != 0 )
              goto LABEL_68;
            v47 = *payload;
            v48 = payload[1];
            if ( v4[1149] >= 0 )
            {
              if ( v47 == (char)0x80 )
                goto LABEL_73;
            }
            else
            {
              v101 = *payload;
              v100 = payload[1];
              TwcCcDebug_Trace((TwcCcDebug *)v4 + 144, v47, v48);
              v48 = v100;
              v47 = v101;
              if ( v101 == (char)0x80 )
              {
LABEL_73:
                if ( v48 == (char)0x80 )
                {
LABEL_67:
                  cc_count = Vbi->cc_count;
LABEL_68:
                  ++v43;
                  payload += 3;
                  if ( cc_count <= v43 )
                    goto LABEL_75;
                  continue;
                }
              }
            }
            break;
          }
          v44 = *((guint32 *)v4 + 281);
          v4[v44 + 1092] = v47;
          v4[v44 + 1093] = v48;
          if ( v44 == 30 )
          {
            v45 = 0;
            if ( *((guint32 *)v4 + 282) != 0 )
              goto LABEL_66;
          }
          else
          {
            v45 = v44 + 2;
            if ( v45 != *((guint32 *)v4 + 282) )
            {
LABEL_66:
              *((guint32 *)v4 + 281) = v45;
              goto LABEL_67;
            }
          }
          v102 = v45;
          g_printerr("TwcFrameMux: cc_char_q overflow\n");
          v45 = v102;
          goto LABEL_66;
        }
      }
LABEL_75:
      v49 = *((guint32 *)v4 + 282);
      if ( *((guint32 *)v4 + 281) != v49 )
      {
        hdr->cc.ccData[0] = v4[v49 + 1092];
        hdr->cc.ccData[1] = v4[v49 + 1093];
        if ( v49 == 30 )
          v50 = 0;
        else
          v50 = v49 + 2;
        *((guint32 *)v4 + 282) = v50;
      }
      hdr->cc.isValid = 1;
      v40 = *((guint32 *)v4 + 287);
    }
    if ( (v40 & 2) == 0 )
    {
      if ( Vbi != NULL )
      {
        v51 = Vbi->vitc[0];
        /* VITC word: hour<<24 | minute<<16 | second<<8 | frame (Hex-Rays HIBYTE/HIWORD) */
        v52 = v51 >> 24;
        v53 = v51 >> 16;
        v54 = v51 >> 8;
      }
      else
      {
        v51 = 0;
        v54 = 0;
        v53 = 0;
        v52 = 0;
      }
      hdr->vitc.hour = v52;
      hdr->vitc.minute = v53;
      hdr->vitc.second = v54;
      hdr->vitc.frame = v51;
      goto LABEL_84;
    }
  }
  else
  {
LABEL_84:
    v40 = *((guint32 *)v4 + 287);
  }
  if ( (v40 & 4) == 0 )
  {
    if ( *((guint64 *)v4 + 131) != 0
      && (int)((*(guint64 *)(*((guint32 *)v4 + 49) + 40) - *((guint64 *)v4 + 131)) >> 32) >= 0 )
    {
      *((guint32 *)v4 + 264) = 30;
      *((guint32 *)v4 + 262) = 0;
      *((guint32 *)v4 + 263) = 0;
    }
    hdr->gpi.isValid = 1;
    hdr->gpi.gpiBits = *((guint32 *)v4 + 264) != 0;
    v55 = *((guint32 *)v4 + 264);
    if ( v55 > 0 )
      *((guint32 *)v4 + 264) = v55 - 1;
    v40 = *((guint32 *)v4 + 287);
  }
  if ( (v40 & 0x100) != 0 )
  {
    TwcCcDebug_Trace((TwcCcDebug *)v4 + 144, hdr->cc.ccData[0], hdr->cc.ccData[1]);
    v40 = *((guint32 *)v4 + 287);
  }
  if ( (v40 & 0x200) != 0 )
  {
    g_printerr(
      "%02d:%02d:%02d.%02d\n",
      hdr->vitc.hour,
      hdr->vitc.minute,
      hdr->vitc.second,
      hdr->vitc.frame);
    v40 = *((guint32 *)v4 + 287);
  }
  if ( (v40 & 0x400) != 0 )
  {
    gpiBits = hdr->gpi.gpiBits;
    if ( (guint8)gpiBits != gpibits_17953 )
    {
      gpibits_17953 = hdr->gpi.gpiBits;
      g_printerr("GPI=%X\n", gpiBits);
    }
  }
  *((guint32 *)v4 + 265) = 4;
  gst_buffer_unmap(*((guint32 *)v4 + 49), v4 + 200);
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      twc_frame_mux_debug,
      5,
      "TwcFrameMux.c",
      "twc_frame_mux_collected",
      895,
      0,
      "push pts=%d ms.",
      (unsigned int)(*(guint64 *)(*((guint32 *)v4 + 49) + 40) / 0xF4240uLL));
  v57 = gst_pad_push(*((guint32 *)v4 + 46), *((guint32 *)v4 + 49));
  *((guint32 *)v4 + 49) = 0;
  v58 = *((guint32 *)v4 + 269) + 1;
  *((guint32 *)v4 + 269) = v58;
  v59 = *((guint32 *)v4 + 266) + 1;
  *((guint32 *)v4 + 266) = v59;
  if ( v59 > 298 )
  {
    *((guint32 *)v4 + 266) = 0;
    if ( GST_LEVEL_INFO <= _gst_debug_min )
      gst_debug_log(
        twc_frame_mux_debug,
        4,
        "TwcFrameMux.c",
        "twc_frame_mux_collected",
        906,
        0,
        "aud=%d, vid=%d, out=%d, drift=%lld ns. (%d aud.samples)",
        *((guint32 *)v4 + 267),
        *((guint32 *)v4 + 268),
        v58,
        *((guint64 *)v4 + 135),
        (unsigned int)(48000LL * *((guint64 *)v4 + 135) / 1000000000));
  }
  *((guint32 *)v4 + 265) = 5;
  return v57;
}

/* twc_frame_mux_dispose @ 0x40c49c   [0x0040c49c .. 0x0040c5d4]
 *   orig ../I2jGstLib/TwcFrameMux.c:213   DWARF .debug_info+0x38f35
 *   Release the collectpads object and the mapped output buffer, then chain
 *     up to the parent dispose.
 */
void __cdecl twc_frame_mux_dispose(GObject *object)
{
  int v1;
  TwcA52MdCapture *v2;
  int v3;
  int v4;
  int v5;
  int type;
  int v7;
  GstElement *v8;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_17691) == 0
    && g_once_init_enter(&g_define_type_id__volatile_17691) != 0 )
  {
    v5 = g_intern_static_string("TwcFrameMux");
    type = gst_element_get_type();
    v7 = g_type_register_static_simple(type, v5, 248, twc_frame_mux_class_intern_init, 1160, twc_frame_mux_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_17691, v7);
  }
  v1 = g_type_check_instance_cast(object, g_define_type_id__volatile_17691);
  v2 = *(TwcA52MdCapture **)(v1 + 188);
  if ( v2 != NULL )
  {
    gst_object_unref(v2);
    *(guint32 *)(v1 + 188) = 0;
  }
  v3 = *(guint32 *)(v1 + 196);
  if ( v3 != 0 )
  {
    gst_buffer_unmap(v3, v1 + 200);
    gst_mini_object_unref(*(guint32 *)(v1 + 196));
    *(guint32 *)(v1 + 196) = 0;
  }
  if ( *(guint32 *)((guint8 *)g_type_check_class_cast(parent_class_0, 80) + 20) /* byte offset (was scaled by sizeof(GTypeClass)) */ != 0 )
  {
    v4 = g_type_check_class_cast(parent_class_0, 80);
    (*(void (__cdecl **)(GObject *))(v4 + 20))(object);
  }
}

/* framemux_init @ 0x40c5d4   [0x0040c5d4 .. 0x0040c6ac]
 *   orig ../I2jGstLib/TwcFrameMux.c:1435   DWARF .debug_info+0x390e8
 *   Plugin init: create the 'twcframemux' debug category and register the
 *     TwcFrameMux element as 'twcframemux'.
 */
gboolean __cdecl framemux_init(GstPlugin *framemux)
{
  int v2;
  int type;
  int v4;

  if ( twc_frame_mux_debug == NULL )
    twc_frame_mux_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                "twcframemux",
                                                0,
                                                "Combines video, audio, cc, audio into a TWC Frame");
  if ( g_atomic_pointer_get(&g_define_type_id__volatile_17691) == 0
    && g_once_init_enter(&g_define_type_id__volatile_17691) != 0 )
  {
    v2 = g_intern_static_string("TwcFrameMux");
    type = gst_element_get_type();
    v4 = g_type_register_static_simple(type, v2, 248, twc_frame_mux_class_intern_init, 1160, twc_frame_mux_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_17691, v4);
  }
  return gst_element_register(framemux, "twcframemux", 0, g_define_type_id__volatile_17691);
}

/* twc_frame_mux_src_query @ 0x40c6ac   [0x0040c6ac .. 0x0040cf1a]
 *   orig ../I2jGstLib/TwcFrameMux.c:437   DWARF .debug_info+0x3925b
 *   LATENCY query handler: peer-query every sink pad, aggregate min/max
 *     latency and add one 33,333,333 ns frame of mux latency before answering
 *     (other queries fall back to gst_pad_query_default).
 */
  /* NOTE: Hex-Rays reports 'local variable allocation has failed': the register/stack locals in this function may be misattributed. */
gboolean __cdecl twc_frame_mux_src_query(GstPad *pad, GstObject *parent, GstQuery *query)
{
  gboolean v3;
  int v5;
  int v6;
  int v7;
  guint64 v8;
  int v9;
  int v10;
  int object;
  int v12;
  int v13;
  guint64 v14;
  int v15;
  int v16;
  int type;
  int v18;
  int v19;
  int v20;
  guint64 max_latency;
  guint64 max_latencya;
  int max_latencyb;
  guint64 min_latency;
  int min_latencya;
  TwcFrameMux *self;
  int v27;
  int v28;
  int v29;
  int v30;
  int v31;
  gboolean pad_us_live[4];
  guint64 pad_min_latency;
  guint64 pad_max_latency;
  GValue item;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_17691) == 0
    && g_once_init_enter(&g_define_type_id__volatile_17691) != 0 )
  {
    v16 = g_intern_static_string("TwcFrameMux");
    type = gst_element_get_type();
    v18 = g_type_register_static_simple(type, v16, 248, twc_frame_mux_class_intern_init, 1160, twc_frame_mux_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_17691, v18);
  }
  self = (TwcFrameMux *)g_type_check_instance_cast(parent, g_define_type_id__volatile_17691);
  if ( query->type != GST_QUERY_LATENCY )
    return gst_pad_query_default(pad, parent, query);
  memset(&item, 0, sizeof(item));
  v19 = gst_element_get_type();
  v5 = g_type_check_instance_cast(self, v19);
  v6 = gst_element_iterate_sink_pads(v5);
  max_latency = -1;
  min_latency = 0;
  v3 = 0;
  while ( 1 )
  {
    while ( 1 )
    {
      v7 = gst_iterator_next(v6, &item);
      if ( v7 != 1 )
        break;
      v10 = gst_pad_get_type();
      object = g_value_get_object(&item);
      v12 = g_type_check_instance_cast(object, v10);
      if ( gst_pad_peer_query(v12, query) != 0 )
      {
        gst_query_parse_latency(query, pad_us_live, &pad_min_latency, &pad_max_latency);
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        {
          if ( (((guint32)(((guint64)(pad_max_latency)) >> 32)) & (unsigned int)pad_max_latency) == 0xFFFFFFFF )
          {
            v31 = 99;
            v29 = 99;
            v28 = 999999999;
            v13 = 99;
          }
          else
          {
            v28 = pad_max_latency % 0x3B9ACA00;
            v29 = pad_max_latency / 0x3B9ACA00 % 0x3C;
            v31 = pad_max_latency / 0xDF8475800LL % 0x3C;
            v13 = pad_max_latency / 0x34630B8A000LL;
          }
          if ( pad_min_latency == -1 )
            gst_debug_log(
              twc_frame_mux_debug,
              5,
              "TwcFrameMux.c",
              "twc_frame_mux_src_query",
              472,
              self,
              "Peer latency for pad %s: min %u:%02u:%02u.%09u max %u:%02u:%02u.%09u",
              *(const char **)(v12 + 20),
              99,
              99,
              99,
              999999999,
              v13,
              v31,
              v29,
              v28);
          else
            gst_debug_log(
              twc_frame_mux_debug,
              5,
              "TwcFrameMux.c",
              "twc_frame_mux_src_query",
              472,
              self,
              "Peer latency for pad %s: min %u:%02u:%02u.%09u max %u:%02u:%02u.%09u",
              *(const char **)(v12 + 20),
              (unsigned int)(pad_min_latency / 0x34630B8A000LL),
              (unsigned int)(pad_min_latency / 0xDF8475800LL % 0x3C),
              (unsigned int)(pad_min_latency / 0x3B9ACA00 % 0x3C),
              (unsigned int)(pad_min_latency % 0x3B9ACA00),
              v13,
              v31,
              v29,
              v28);
        }
        if ( min_latency < pad_min_latency )
          min_latency = pad_min_latency;
        if ( max_latency > pad_max_latency )
          max_latency = pad_max_latency;
        v3 = 1;
      }
    }
    if ( v7 == 0 )
      break;
    if ( v7 == 2 )
    {
      gst_iterator_resync(v6);
      max_latency = -1;
      min_latency = 0;
    }
    else if ( v7 == 3 )
    {
      if ( GST_LEVEL_ERROR <= _gst_debug_min )
        gst_debug_log(
          twc_frame_mux_debug,
          1,
          "TwcFrameMux.c",
          "twc_frame_mux_src_query",
          486,
          self,
          "Error looping sink pads");
      break;
    }
  }
  gst_iterator_free(v6);
  if ( v3 != 0 )
  {
    v8 = min_latency + 33333333;
    if ( max_latency <= 0xFFFFFFFFFE035FA9uLL )
    {
      max_latencya = max_latency + 33333333;
      gst_query_set_latency(query, 1, v8, max_latencya);
      if ( _gst_debug_min < GST_LEVEL_DEBUG )
        return v3;
      min_latencya = max_latencya % 0x3B9ACA00;
      v27 = max_latencya / 0x3B9ACA00 % 0x3C;
      v9 = max_latencya / 0xDF8475800LL % 0x3C;
      v20 = max_latencya / 0x34630B8A000LL;
    }
    else
    {
      gst_query_set_latency(query, 1, v8, GST_CLOCK_TIME_NONE);
      if ( _gst_debug_min < GST_LEVEL_DEBUG )
        return v3;
      v9 = 99;
      v27 = 99;
      min_latencya = 999999999;
      v20 = 99;
    }
    if ( v8 == -1 )
    {
      v30 = 99;
      max_latencyb = 99;
      v15 = 999999999;
      v14 = (v14 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(99) << 0);
    }
    else
    {
      max_latencyb = v8 / 0x3B9ACA00 % 0x3C;
      v30 = v8 / 0xDF8475800LL % 0x3C;
      v14 = v8 / 0x34630B8A000LL;
      v15 = v8 % 0x3B9ACA00;
    }
    gst_debug_log(
      twc_frame_mux_debug,
      5,
      "TwcFrameMux.c",
      "twc_frame_mux_src_query",
      508,
      self,
      "Calculated total latency : min %u:%02u:%02u.%09u max %u:%02u:%02u.%09u",
      (guint32)v14,
      v30,
      max_latencyb,
      v15,
      v20,
      v9,
      v27,
      min_latencya);
  }
  return v3;
}

/* twc_frame_mux_src_event @ 0x40cf1c   [0x0040cf1c .. 0x0040cfd4]
 *   orig ../I2jGstLib/TwcFrameMux.c:417   DWARF .debug_info+0x397ae
 *   Src pad event handler: type-check then default handling
 *     (gst_pad_event_default).
 */
gboolean __cdecl twc_frame_mux_src_event(GstPad *pad, GstObject *parent, GstEvent *event)
{
  int v4;
  int type;
  int v6;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_17691) == 0
    && g_once_init_enter(&g_define_type_id__volatile_17691) != 0 )
  {
    v4 = g_intern_static_string("TwcFrameMux");
    type = gst_element_get_type();
    v6 = g_type_register_static_simple(type, v4, 248, twc_frame_mux_class_intern_init, 1160, twc_frame_mux_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_17691, v6);
  }
  g_type_check_instance_cast(parent, g_define_type_id__volatile_17691);
  return gst_pad_event_default(pad, parent, event);
}

/* twc_frame_mux_change_state @ 0x40cfd4   [0x0040cfd4 .. 0x0040d0dc]
 *   orig ../I2jGstLib/TwcFrameMux.c:525   DWARF .debug_info+0x39933
 *   State change vfunc: READY->PAUSED resets out_pts and starts the
 *     collectpads, PAUSED->READY stops them; chains up otherwise.
 */
GstStateChangeReturn __cdecl twc_frame_mux_change_state(GstElement *element, GstStateChange transition)
{
  guint32 *v2;
  int v3;
  int v4;
  int v6;
  int type;
  int v8;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_17691) == 0
    && g_once_init_enter(&g_define_type_id__volatile_17691) != 0 )
  {
    v6 = g_intern_static_string("TwcFrameMux");
    type = gst_element_get_type();
    v8 = g_type_register_static_simple(type, v6, 248, twc_frame_mux_class_intern_init, 1160, twc_frame_mux_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_17691, v8);
  }
  v2 = (guint32 *)g_type_check_instance_cast(element, g_define_type_id__volatile_17691);
  if ( transition == GST_STATE_CHANGE_READY_TO_PAUSED )
  {
    v2[64] = -1;   /* self->out_pts = GST_CLOCK_TIME_NONE */
    v2[65] = -1;
    gst_collect_pads_start(v2[47]);   /* self->collect */
  }
  else if ( transition == GST_STATE_CHANGE_PAUSED_TO_READY )
  {
    gst_collect_pads_stop(v2[47]);
  }
  v3 = gst_element_get_type();
  v4 = g_type_check_class_cast(parent_class_0, v3);
  return (*(GstStateChangeReturn (__cdecl **)(GstElement *, GstStateChange))(v4 + 140))(element, transition);
}

/* twc_frame_mux_release_pad @ 0x40d0dc   [0x0040d0dc .. 0x0040d208]
 *   orig ../I2jGstLib/TwcFrameMux.c:390   DWARF .debug_info+0x39ace
 *   Release a request pad: log it, fetch its element private under the pad
 *     lock and remove it from the collectpads set.
 */
void __cdecl twc_frame_mux_release_pad(GstElement *element, GstPad *pad)
{
  int v2;
  int v3;
  GstElement *v4;
  int v5;
  int type;
  int v7;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_17691) == 0
    && g_once_init_enter(&g_define_type_id__volatile_17691) != 0 )
  {
    v5 = g_intern_static_string("TwcFrameMux");
    type = gst_element_get_type();
    v7 = g_type_register_static_simple(type, v5, 248, twc_frame_mux_class_intern_init, 1160, twc_frame_mux_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_17691, v7);
  }
  v2 = g_type_check_instance_cast(element, g_define_type_id__volatile_17691);
  v3 = v2;
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      twc_frame_mux_debug,
      5,
      "TwcFrameMux.c",
      "twc_frame_mux_release_pad",
      397,
      v2,
      "Pad %p being released",
      pad);
  g_mutex_lock(&pad->object.lock);
  gst_pad_get_element_private(pad);
  g_mutex_unlock((TwcA52MetaQueueSrc *)&pad->object.lock);
  v4 = *(GstElement **)(v3 + 188);
  if ( v4 != NULL )
    gst_collect_pads_remove_pad(v4, pad);
}

/* twc_frame_mux_request_new_pad @ 0x40d208   [0x0040d208 .. 0x0040d5b3]
 *   orig ../I2jGstLib/TwcFrameMux.c:345   DWARF .debug_info+0x39d12
 *   Request-pad vfunc: create the pad from the template (dpi_%u pads are
 *     tagged TwcFrameMuxPadType_Dpi and never 'waiting'), add it to
 *     collectpads + the element and report stream errors on failure.
 */
GstPad *__cdecl twc_frame_mux_request_new_pad(
        GstElement *element,
        GstPadTemplate *templ,
        const gchar *name,
        const GstCaps *caps)
{
  int v4;
  gboolean v5;
  GstPad *v6;
  int v7;
  const char *v9;
  const char *v10;
  int v11;
  int v12;
  int type;
  int v14;
  const char *v15;
  const char *v16;
  int v17;
  int v18;
  int v19;
  GstElement *v20;
  int v21;
  GstElement *v22;
  int v23;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_17691) == 0
    && g_once_init_enter(&g_define_type_id__volatile_17691) != 0 )
  {
    v12 = g_intern_static_string("TwcFrameMux");
    type = gst_element_get_type();
    v14 = g_type_register_static_simple(type, v12, 248, twc_frame_mux_class_intern_init, 1160, twc_frame_mux_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_17691, v14);
  }
  v4 = g_type_check_instance_cast(element, g_define_type_id__volatile_17691);
  v5 = strcmp(templ->name_template, "dpi_%u") == 0;
  v6 = (GstPad *)gst_pad_new_from_template(templ, name);
  v7 = gst_collect_pads_add_pad(*(guint32 *)(v4 + 188), v6, 160, 0, !v5);
  if ( v7 != 0 )
  {
    if ( gst_element_add_pad(element, v6) != 0 )
    {
      if ( v5 )
      {
        gst_collect_pads_set_waiting(*(guint32 *)(v4 + 188), v7, 0);
        *(guint32 *)(v7 + 144) = 3;
        *(guint32 *)(v4 + 1036) = v7;
      }
    }
    else
    {
      v9 = (const char *)_gst_element_error_printf("Internal data stream error.");
      v10 = (const char *)_gst_element_error_printf("Could not add pad to element");
      if ( v9 != NULL && GST_LEVEL_WARNING <= _gst_debug_min )
        gst_debug_log(
          twc_frame_mux_debug,
          2,
          "TwcFrameMux.c",
          "twc_frame_mux_request_new_pad",
          375,
          element,
          "error: %s",
          v9);
      if ( v10 != NULL && GST_LEVEL_WARNING <= _gst_debug_min )
        gst_debug_log(
          twc_frame_mux_debug,
          2,
          "TwcFrameMux.c",
          "twc_frame_mux_request_new_pad",
          375,
          element,
          "error: %s",
          v10);
      v23 = gst_stream_error_quark();
      v19 = gst_element_get_type();
      v11 = g_type_check_instance_cast(element, v19);
      gst_element_message_full(
        v11,
        2,
        v23,
        1,
        v9,
        v10,
        "../I2jGstLib/TwcFrameMux.c",
        "twc_frame_mux_request_new_pad",
        375);
      gst_collect_pads_remove_pad(*(GstElement **)(v4 + 188), v6);
      gst_object_unref(v6);
      return NULL;
    }
  }
  else
  {
    v15 = (const char *)_gst_element_error_printf("Internal data stream error.");
    v16 = (const char *)_gst_element_error_printf("Could not add pad to collectpads");
    if ( v15 != NULL && GST_LEVEL_WARNING <= _gst_debug_min )
      gst_debug_log(
        twc_frame_mux_debug,
        2,
        "TwcFrameMux.c",
        "twc_frame_mux_request_new_pad",
        381,
        element,
        "error: %s",
        v15);
    if ( v16 != NULL && GST_LEVEL_WARNING <= _gst_debug_min )
      gst_debug_log(
        twc_frame_mux_debug,
        2,
        "TwcFrameMux.c",
        "twc_frame_mux_request_new_pad",
        381,
        element,
        "error: %s",
        v16);
    v17 = gst_stream_error_quark();
    v21 = gst_element_get_type();
    v18 = g_type_check_instance_cast(element, v21);
    gst_element_message_full(
      v18,
      2,
      v17,
      1,
      v15,
      v16,
      "../I2jGstLib/TwcFrameMux.c",
      "twc_frame_mux_request_new_pad",
      381);
    gst_object_unref(v6);
    return NULL;
  }
  return v6;
}

/* twc_frame_mux_get_property @ 0x40d5b4   [0x0040d5b4 .. 0x0040d72a]
 *   orig ../I2jGstLib/TwcFrameMux.c:320   DWARF .debug_info+0x3a320
 *   GObject get_property: PROP_AV_DRIFT (int64), PROP_GPI_PID and
 *     PROP_OUT_FRAMES (int).
 */
void __cdecl twc_frame_mux_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec)
{
  int v4;
  const char *v5;
  const char *v6;
  guint v7;
  int type;
  int v9;
  int v10;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_17691) == 0
    && g_once_init_enter(&g_define_type_id__volatile_17691) != 0 )
  {
    v10 = g_intern_static_string("TwcFrameMux");
    type = gst_element_get_type();
    v9 = g_type_register_static_simple(type, v10, 248, twc_frame_mux_class_intern_init, 1160, twc_frame_mux_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_17691, v9);
  }
  v4 = g_type_check_instance_cast(object, g_define_type_id__volatile_17691);
  if ( prop_id == 2 )
  {
    g_value_set_int64(value, *(gint64 *)(v4 + 1080));
  }
  else
  {
    if ( prop_id == 4 )
    {
      v7 = *(guint32 *)(v4 + 1040);
    }
    else
    {
      if ( prop_id != 1 )
      {
        v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
        v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
        g_log(
          0,
          16,
          "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
          "../I2jGstLib/TwcFrameMux.c:336",
          "property",
          prop_id,
          pspec->name,
          v6,
          v5);
        return;
      }
      v7 = *(guint32 *)(v4 + 1076);
    }
    g_value_set_int(value, v7);
  }
}

/* twc_frame_mux_set_property @ 0x40d72c   [0x0040d72c .. 0x0040d9ef]
 *   orig ../I2jGstLib/TwcFrameMux.c:298   DWARF .debug_info+0x3a59f
 *   GObject set_property: PROP_DEBUG_STR runs the 'dump' / 'swap' debug
 *     commands (frame state dump, primary<->EM audio section swap) and
 *     PROP_GPI_PID stores the DPI PID watched for GPI.
 */
void __cdecl twc_frame_mux_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec)
{
  guint32 *v4;
  const char *v5;
  const char *v6;
  const char *string;
  int v8;
  int v9;
  int v10;
  int v11;
  int v12;
  int type;
  int v14;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_17691) == 0
    && g_once_init_enter(&g_define_type_id__volatile_17691) != 0 )
  {
    v12 = g_intern_static_string("TwcFrameMux");
    type = gst_element_get_type();
    v14 = g_type_register_static_simple(type, v12, 248, twc_frame_mux_class_intern_init, 1160, twc_frame_mux_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_17691, v14);
  }
  v4 = (guint32 *)g_type_check_instance_cast(object, g_define_type_id__volatile_17691);
  if ( prop_id == 3 )
  {
    string = (const char *)g_value_get_string(value);
    if ( strcmp(string, "dump") == 0 )   /* debug command "dump" */
    {
      g_printerr(
        "state:         %d\n"
                       "frames_aud:    %d\n"
                       "frames_vid:    %d\n"
                       "frames_out:    %d\n"
                       "av_drift:      %d us.\n",
        v4[265],
        v4[267],
        v4[268],
        v4[269],
        v4[270] / 1000);
      v10 = v4[67];
      if ( v10 != 0 )
        g_printerr(
          "Audio: type:   %s\nbufs_in:       %d\npts:           %f\n",
          "Primary",
          v4[146],
          (double)*(guint64 *)(v10 + 152) / 1000000000.0);
      v11 = v4[148];
      if ( v11 != 0 )
        g_printerr(
          "Audio: type:   %s\nbufs_in:       %d\npts:           %f\n",
          "EM",
          v4[227],
          (double)*(guint64 *)(v11 + 152) / 1000000000.0);
    }
    else if ( strcmp(string, "swap") == 0 )   /* swap primary <-> EM sections */
    {
      v8 = v4[145];
      v9 = v4[226];
      if ( v8 != 0 && v9 != 0 )
      {
        v4[145] = v9;
        v4[226] = v8;
      }
      else
      {
        g_printerr("EM not in use?\n");
      }
    }
    else
    {
      g_printerr("Unknown cmd\n");
    }
  }
  else if ( prop_id == 4 )
  {
    v4[260] = g_value_get_int(value);
  }
  else
  {
    v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
    v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
    g_log(
      0,
      16,
      "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
      "../I2jGstLib/TwcFrameMux.c:311",
      "property",
      prop_id,
      pspec->name,
      v6,
      v5);
  }
}

/* twc_frame_mux_get_type @ 0x40d9f0   [0x0040d9f0 .. 0x0040da79]
 *   orig ../I2jGstLib/TwcFrameMux.c:106   DWARF .debug_info+0x3a896
 *   G_DEFINE_TYPE_ONCE boilerplate registering 'TwcFrameMux' deriving from
 *     gst_element_get_type() (class 248 / instance 1160).
 */
gsize twc_frame_mux_get_type()
{
  int v1;
  int type;
  int v3;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_17691) == 0
    && g_once_init_enter(&g_define_type_id__volatile_17691) != 0 )
  {
    v1 = g_intern_static_string("TwcFrameMux");
    type = gst_element_get_type();
    v3 = g_type_register_static_simple(type, v1, 248, twc_frame_mux_class_intern_init, 1160, twc_frame_mux_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_17691, v3);
  }
  return g_define_type_id__volatile_17691;
}

/* TwcFrameMux_SetCcq @ 0x40da7c   [0x0040da7c .. 0x0040da8b]
 *   orig ../I2jGstLib/TwcFrameMux.c:1415   DWARF .debug_info+0x3a97e
 *   Attach the TwcCcQueueConsumer that feeds the CC byte queue.
 */
void __cdecl TwcFrameMux_SetCcq(TwcFrameMux *self, TwcCcQueueConsumer *ccq)
{
  self->ccq = ccq;
}

/* TwcFrameMux_SetDebugFlags @ 0x40da8c   [0x0040da8c .. 0x0040daa7]
 *   orig ../I2jGstLib/TwcFrameMux.c:1423   DWARF .debug_info+0x3a9c6
 *   Set debugFlags and mirror its low byte into the test generator's
 *     genFlags.
 */
void __cdecl TwcFrameMux_SetDebugFlags(TwcFrameMux *self, gint debugFlags)
{
  self->debugFlags = debugFlags;
  self->testGen.genFlags = (guint8)debugFlags;
}

/* twc_frame_mux_install @ 0x40daa8   [0x0040daa8 .. 0x0040db13]
 *   orig ../I2jGstLib/TwcFrameMux.c:1459   DWARF .debug_info+0x3a9ec
 *   Register 'twcframemux' as a static plugin (v0.0.1, LGPL, 'Twc',
 *     http://weather.com/).
 */
void twc_frame_mux_install()
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twcframemux",
         "Combines video, audio, cc, audio into a TWC Frame",
         framemux_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install FrameMux\n");
}
