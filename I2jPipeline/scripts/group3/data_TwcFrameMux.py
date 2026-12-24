# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/TwcFrameMux.c  (GROUP 3)

FILE = "TwcFrameMux.c"
CU = "../I2jGstLib/TwcFrameMux.c"

SRC_HEADER = r"""/* ===========================================================================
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
 * ===========================================================================*/"""

INCLUDES = [
    '#include "TwcFrameMux.h"',
    "#include <emmintrin.h>",
    "#include <stdio.h>",
    "#include <string.h>",
    "#include <glib.h>",
    "#include <gst/gst.h>",
    "#include <gst/video/video.h>",
    "#include <gst/audio/audio.h>",
    '#include "TwcCcQueue.h"',
    '#include "TwcCcDebug.h"',
    '#include "TwcFrameTestData.h"',
    '#include "TwcDpiScte35.h"',
]

SRC_PRELUDE = r"""/* File-scope statics (IDA data symbols) and TU externals. */
extern guint __gst_debug_min;
void _gst_debug_register_funcptr(void *fn, const char *name);
int _gst_element_error_printf(const char *fmt, ...);
static GstDebugCategory *twc_frame_mux_debug;        /* "twcframemux" */
static GType g_define_type_id__volatile_17691;       /* G_DEFINE_TYPE_ONCE */
static gpointer parent_class_0;                      /* cached parent class */
static GstStaticPadTemplate src_factory_0;           /* "src" (fixed caps) */
static GstStaticPadTemplate sink_factory_0;          /* request "sink_%u" */
static GstStaticPadTemplate dpi_sink_factory;        /* request "dpi_%u" */
static int audioSamplesPerVideo_17909[5];            /* 48 kHz samples per
                                                      * video frame by
                                                      * audio_size_ix */
static guint8 gpibits_17953;                         /* last printed GPI */"""

H_INTRO = r"""/* ===========================================================================
 * TwcFrameMux.h -- reconstructed interface of ../I2jGstLib/TwcFrameMux.c
 *
 * 'twcframemux' frame composer (video + 2 audio + DPI/GPI -> TsiiUserFrame
 * with CC/VITC/GPI header).  Types and enums are the DWARF originals
 * (../I2jGstLib/TwcFrameMux.h:33-157 and TwcFrameMux.c:64; the headers were
 * not recovered; +off = DWARF member offset).
 * ===========================================================================*/"""

H_INCLUDES = [
    "#include <glib.h>",
    "#include <gst/gst.h>",
    "#include <gst/video/video.h>",
    "#include <gst/audio/audio.h>",
    '#include "TwcCcQueue.h"',
    '#include "TwcFrameTestData.h"',
]

SUMMARIES = {
    "twc_frame_mux_init":
        "Instance init: create the fixed-caps 'src' pad (event/query hooks), "
        "the GstCollectPads with twc_frame_mux_collected as the collected "
        "callback and init the test-pattern and CC debug helpers "
        "(debugFlags = 0x400).",
    "twc_frame_mux_setup_pads":
        "Classify the collected pads by their caps (video/x-raw -> vinfo, "
        "audio/x-raw -> one of the two TwcFrameMuxAudioSection blocks with "
        "sample-format mapping and fixed frame offsets 691712/705552).",
    "twc_frame_mux_class_intern_init":
        "G_DEFINE_TYPE intern-init with class_init inlined: install GObject "
        "set/get_property + dispose, the four properties (inventory above), "
        "GstElement request/release/change_state vfuncs and the three pad "
        "templates + metadata.",
    "twc_frame_mux_copy_video":
        ".isra fragment: gst_video_frame_map the incoming video buffer and "
        "row-copy 1440-byte lines (720x480-ish) into the frame's video plane, "
        "then count frames_vid.",
    "twc_frame_mux_collected":
        "The collect callback and heart of the element: first pass drives the "
        "audio sections (per-section sample accounting with A/V drift "
        "correction by inserting/skipping samples and the S16/S32 mono/stereo "
        "-> 32-bit stereo expansions, inlined twc_frame_mux_copy_audio), then "
        "pops the video (copy_video + first-segment forwarding) and the DPI "
        "buffers (inlined twc_frame_mux_handle_dpi_in: hex dump, SCTE-35 "
        "splice parse -> GPI arm timing), fills the TsiiUserFrameHeader (CC "
        "from the cc_char_q fed by the TwcCcQueue VBI, VITC bytes, GPI bit), "
        "runs the test generator and pushes the finished frame downstream, "
        "logging drift every 299 frames.",
    "twc_frame_mux_dispose":
        "Release the collectpads object and the mapped output buffer, then "
        "chain up to the parent dispose.",
    "framemux_init":
        "Plugin init: create the 'twcframemux' debug category and register the "
        "TwcFrameMux element as 'twcframemux'.",
    "twc_frame_mux_src_query":
        "LATENCY query handler: peer-query every sink pad, aggregate min/max "
        "latency and add one 33,333,333 ns frame of mux latency before "
        "answering (other queries fall back to gst_pad_query_default).",
    "twc_frame_mux_src_event":
        "Src pad event handler: type-check then default handling "
        "(gst_pad_event_default).",
    "twc_frame_mux_change_state":
        "State change vfunc: READY->PAUSED resets out_pts and starts the "
        "collectpads, PAUSED->READY stops them; chains up otherwise.",
    "twc_frame_mux_release_pad":
        "Release a request pad: log it, fetch its element private under the "
        "pad lock and remove it from the collectpads set.",
    "twc_frame_mux_request_new_pad":
        "Request-pad vfunc: create the pad from the template (dpi_%u pads are "
        "tagged TwcFrameMuxPadType_Dpi and never 'waiting'), add it to "
        "collectpads + the element and report stream errors on failure.",
    "twc_frame_mux_get_property":
        "GObject get_property: PROP_AV_DRIFT (int64), PROP_GPI_PID and "
        "PROP_OUT_FRAMES (int).",
    "twc_frame_mux_set_property":
        "GObject set_property: PROP_DEBUG_STR runs the 'dump' / 'swap' debug "
        "commands (frame state dump, primary<->EM audio section swap) and "
        "PROP_GPI_PID stores the DPI PID watched for GPI.",
    "twc_frame_mux_get_type":
        "G_DEFINE_TYPE_ONCE boilerplate registering 'TwcFrameMux' deriving "
        "from gst_element_get_type() (class 248 / instance 1160).",
    "TwcFrameMux_SetCcq":
        "Attach the TwcCcQueueConsumer that feeds the CC byte queue.",
    "TwcFrameMux_SetDebugFlags":
        "Set debugFlags and mirror its low byte into the test generator's "
        "genFlags.",
    "twc_frame_mux_install":
        "Register 'twcframemux' as a static plugin (v0.0.1, LGPL, 'Twc', "
        "http://weather.com/).",
}

EDITS = [
    # ---- class_intern_init: property + vfunc annotations ----
    ("""  parent_class_0 = (gpointer)g_type_class_peek_parent(klass);
  *((_DWORD *)klass + 5) = twc_frame_mux_dispose;
  *((_DWORD *)klass + 3) = twc_frame_mux_set_property;
  *((_DWORD *)klass + 4) = twc_frame_mux_get_property;
  v1 = g_param_spec_int("out-frames", "out-frames", "N of output frames", 0, 0x7FFFFFFF, 0, 1);
  g_object_class_install_property(klass, 1, v1);
  v2 = g_param_spec_int64("av-drift", "av-drift", "audio - video ns", 0, 0, -1, 0x7FFFFFFF, 0, 0, 1);
  g_object_class_install_property(klass, 2, v2);
  v3 = g_param_spec_string("debug-str", "debug-str", "debug command", &unk_490A69, 2);
  g_object_class_install_property(klass, 3, v3);
  v4 = g_param_spec_int("gpi-pid", "gpi-pid", "PID of DPI for GPI", 0, 0x1FFF, 0, 3);
  g_object_class_install_property(klass, 4, v4);
  *((_DWORD *)klass + 31) = twc_frame_mux_request_new_pad;
  *((_DWORD *)klass + 32) = twc_frame_mux_release_pad;
  *((_DWORD *)klass + 35) = twc_frame_mux_change_state;""",
     """  parent_class_0 = (gpointer)g_type_class_peek_parent(klass);
  /* GObjectClass: dispose (+20), set_property (+12), get_property (+16) */
  *((_DWORD *)klass + 5) = twc_frame_mux_dispose;
  *((_DWORD *)klass + 3) = twc_frame_mux_set_property;
  *((_DWORD *)klass + 4) = twc_frame_mux_get_property;
  v1 = g_param_spec_int("out-frames", "out-frames", "N of output frames", 0, 0x7FFFFFFF, 0, 1);   /* PROP_OUT_FRAMES, RO */
  g_object_class_install_property(klass, 1, v1);
  v2 = g_param_spec_int64("av-drift", "av-drift", "audio - video ns", 0, 0, -1, 0x7FFFFFFF, 0, 0, 1);   /* PROP_AV_DRIFT, RO */
  g_object_class_install_property(klass, 2, v2);
  v3 = g_param_spec_string("debug-str", "debug-str", "debug command", &unk_490A69, 2);   /* PROP_DEBUG_STR */
  g_object_class_install_property(klass, 3, v3);
  v4 = g_param_spec_int("gpi-pid", "gpi-pid", "PID of DPI for GPI", 0, 0x1FFF, 0, 3);   /* PROP_GPI_PID, RW */
  g_object_class_install_property(klass, 4, v4);
  /* GstElementClass: request_new_pad (+124), release_pad (+128),
   * change_state (+140) */
  *((_DWORD *)klass + 31) = twc_frame_mux_request_new_pad;
  *((_DWORD *)klass + 32) = twc_frame_mux_release_pad;
  *((_DWORD *)klass + 35) = twc_frame_mux_change_state;"""),

    # ---- collected: orienting note for the offset soup ----
    (r"""  if ( __gst_debug_min >= 4u && &__gst_debug_min != (_UNKNOWN *)4 )
    gst_debug_log(twc_frame_mux_debug, 5, "TwcFrameMux.c", "twc_frame_mux_collected", 569, user_data, "Pads collected");
  *((_DWORD *)user_data + 265) = 1;""",
     r"""  /* NOTE (marked): user_data is TwcFrameMux* seen through dword offsets --
   * +46 srcpad, +47 collect, +48 bufferPool, +49 out_buf, +63 twc_frame,
   * +66/67 + 81*i: audio_section[i].ready/audio_pad, +142..146 + 81*i:
   * audio_section[i].audio_samp_fmt/audio_next_out/audio_next_in/
   * audio_offset/num_bufs (sections at +264, stride 324; the raw bases them
   * at +256 with dword index +8), +228 audio_size_ix, +229 pads_setup,
   * +230 seg_sent, +265 state, +267/268/269 frames_aud/vid/out, +131
   * (qword) gpi_pts, +272 ccq, +281/282 cc_char_q add/rmv, +287 debugFlags.
   * copy_audio / handle_dpi_in are inlined here (see the debug log names). */
  if ( __gst_debug_min >= 4u && &__gst_debug_min != (_UNKNOWN *)4 )
    gst_debug_log(twc_frame_mux_debug, 5, "TwcFrameMux.c", "twc_frame_mux_collected", 569, user_data, "Pads collected");
  *((_DWORD *)user_data + 265) = 1;   /* state = Collected */"""),

    # ---- copy_video: frame geometry ----
    (r"""  gst_video_frame_map(vid_frame, a1 + 924, a2, 1);
  v2 = *(_DWORD **)(a1 + 252);
  v3 = (char *)(v2 + 128);
  v2[7] = 691200;""",
     r"""  gst_video_frame_map(vid_frame, a1 + 924, a2, 1);   /* a1+924 = &self->vinfo */
  v2 = *(_DWORD **)(a1 + 252);      /* self->twc_frame */
  v3 = (char *)(v2 + 128);          /* video plane at +512 */
  v2[7] = 691200;                   /* vidSize: 1440 * 480 bytes */"""),

    # ---- set_property: debug command doc ----
    ("""    string = (const char *)g_value_get_string(value);
    if ( strcmp(string, "dump") == 0 )""",
     """    string = (const char *)g_value_get_string(value);
    if ( strcmp(string, "dump") == 0 )   /* debug command "dump" */"""),
    ("""    else if ( strcmp(string, "swap") == 0 )""",
     """    else if ( strcmp(string, "swap") == 0 )   /* swap primary <-> EM sections */"""),

    # ---- change_state: name the transitions ----
    ("""  if ( transition == GST_STATE_CHANGE_READY_TO_PAUSED )
  {
    v2[64] = -1;
    v2[65] = -1;
    gst_collect_pads_start(v2[47]);
  }""",
     """  if ( transition == GST_STATE_CHANGE_READY_TO_PAUSED )
  {
    v2[64] = -1;   /* self->out_pts = GST_CLOCK_TIME_NONE */
    v2[65] = -1;
    gst_collect_pads_start(v2[47]);   /* self->collect */
  }"""),
]
