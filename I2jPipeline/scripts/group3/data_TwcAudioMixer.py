# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/TwcAudioMixer.c  (GROUP 3)

FILE = "TwcAudioMixer.c"
CU = "../I2jGstLib/TwcAudioMixer.c"

SRC_HEADER = r"""/* ===========================================================================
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
 * ===========================================================================*/"""

INCLUDES = [
    '#include "TwcAudioMixer.h"',
    "#include <stdio.h>",
    "#include <string.h>",
    "#include <stdlib.h>",
    "#include <glib.h>",
    "#include <gst/gst.h>",
    "#include <gst/audio/audio.h>",
]

SRC_PRELUDE = r"""/* File-scope statics (IDA data symbols) and TU externals. */
extern guint __gst_debug_min;
void _gst_debug_register_funcptr(void *fn, const char *name);
static GstDebugCategory *live_adder_debug;           /* "liveadder" */
static GType g_define_type_id__volatile_45926;       /* G_DEFINE_TYPE_ONCE */
static gpointer gst_live_adder_parent_class;         /* cached parent class */
static GstStaticPadTemplate gst_live_adder_src_template;   /* "src" */
static GstStaticPadTemplate gst_live_adder_sink_template; /* request "sink_%u" */"""

H_INTRO = r"""/* ===========================================================================
 * TwcAudioMixer.h -- reconstructed interface of ../I2jGstLib/TwcAudioMixer.c
 *
 * 'twcaudiomixer' live audio adder (GstLiveAdder fork): N request sink pads
 * mixed sample-wise onto one continuous timeline.  Types reconstructed from
 * .debug_info (original ../I2jGstLib/TwcAudioMixer.h not recovered; +off =
 * DWARF member offset).  GstLiveAdderPadPrivate is declared in the .c at
 * line 98 and is included here for want of a better home.
 * ===========================================================================*/"""

H_INCLUDES = [
    "#include <stdio.h>",
    "#include <glib.h>",
    "#include <gst/gst.h>",
    "#include <gst/audio/audio.h>",
]

SUMMARIES = {
    "add_int32":
        "Mix kernel for 32-bit signed samples: add one input's samples into "
        "the output with saturation (one of the eight GstLiveAdderFunction "
        "kernels, c:174-181).",
    "add_int16":
        "Mix kernel for 16-bit signed samples (clamped add).",
    "add_int8":
        "Mix kernel for 8-bit signed samples (clamped add).",
    "add_uint32":
        "Mix kernel for 32-bit unsigned samples (clamped add around the "
        "unsigned midpoint).",
    "add_uint16":
        "Mix kernel for 16-bit unsigned samples (clamped add).",
    "add_uint8":
        "Mix kernel for 8-bit unsigned samples (clamped add).",
    "add_float64":
        "Mix kernel for 64-bit float samples (plain add).",
    "add_float32":
        "Mix kernel for 32-bit float samples (plain add).",
    "gst_live_adder_init":
        "Instance init: create the 'src' pad (query/event/activate-mode "
        "vfuncs), reset padcount/func, create not_empty_cond and the buffers "
        "GQueue, next_timestamp = NONE, latency_ms = 60.",
    "forward_event_func":
        "GFunc over the sink pads: ref and push one event to each pad's peer, "
        "AND-ing the outcomes into the returned GValue.",
    "gst_live_adder_query_pos_dur":
        "Aggregate POSITION/DURATION over the sink pads' peers (maximum "
        "position / minimum duration; a GST_CLOCK_TIME_NONE answer wins).",
    "gst_live_adder_class_intern_init":
        "G_DEFINE_TYPE intern-init with class_init inlined: parent class + "
        "'liveadder' debug category, src/sink pad templates, metadata, "
        "GObject set/get_property + finalize, GstElement request/release/"
        "change_state vfuncs and the three properties (inventory above).",
    "reset_pad_private":
        "Reset one sink pad's GstLiveAdderPadPrivate: gst_segment_init and "
        "clear eos (+104) / expected_timestamp (+112).",
    "check_other_caps":
        "Iterator foreach: clear the acceptable flag when any *other* pad's "
        "peer rejects the candidate caps.",
    "plugin_init":
        "Register the TwcAudioMixer element as 'twcaudiomixer'.",
    "gst_live_adder_loop":
        "The src pad work loop (~470 lines): wait on not_empty_cond for "
        "queued input, pop and mix buffers with the selected add_* kernel "
        "into one output buffer on the shared timeline (next_timestamp, "
        "paced by the pipeline clock and the buffer latency), manage segment "
        "forwarding and push downstream.",
    "gst_live_adder_src_event":
        "Src pad event handler (upstream/downstream event plumbing on the "
        "shared timeline).",
    "gst_live_adder_src_query":
        "Src pad query handler: POSITION/DURATION via "
        "gst_live_adder_query_pos_dur, LATENCY folded from peer_latency + "
        "buffer latency, everything else defaults.",
    "gst_live_adder_change_state":
        "State-change vfunc: start/stop the mixing loop, reset the per-pad "
        "state (reset_pad_private) and chain up to the parent.",
    "gst_live_adder_release_pad":
        "Release a sink request pad: unlink it from sinkpads and free its "
        "pad private.",
    "gst_live_live_adder_chain":
        "Per-sinkpad chain function (~870 lines): segment/EOS bookkeeping on "
        "GstLiveAdderPadPrivate, timestamp normalization into the element "
        "timeline (expected_timestamp/tsOld/tsNew) and enqueue into the "
        "shared buffers GQueue for the loop to mix.",
    "gst_live_adder_sink_query":
        "Sink pad query handler (delegates position/duration/latency "
        "questions to the shared logic).",
    "gst_live_adder_get_property":
        "Get 'latency' (under the element lock) or 'current-level-time' "
        "(tsOld - tsNew).",
    "gst_live_adder_set_property":
        "Set 'latency' (posts a LATENCY message when it changes) and run "
        "'debug-str' commands: 'audfile' toggles the Audio.pcm PCM capture, "
        "'trace <n>' sets trace_flags; 'dump' has no body in the export.",
    "gst_live_adder_finalize":
        "Free the queue/cond and chain up to the parent finalize.",
    "gst_live_adder_request_new_pad":
        "Create a request sink pad with its GstLiveAdderPadPrivate and append "
        "it to sinkpads.",
    "set_other_caps":
        "Iterator foreach helper that offers the negotiated caps to the "
        "other pads' peers (pairs with check_other_caps).",
    "gst_live_adder_src_activate_mode":
        "Src pad activate-mode handler (push/pull mode transitions that "
        "start/stop the loop).",
    "gst_live_adder_sink_event":
        "Sink pad event handler (~360 lines): CAPS/SEGMENT/EOS bookkeeping "
        "per pad into its GstLiveAdderPadPrivate.",
    "gst_live_adder_get_type":
        "G_DEFINE_TYPE_ONCE boilerplate registering 'TwcAudioMixer' (the "
        "GstLiveAdder struct) deriving from gst_element_get_type() "
        "(class 248 / instance 576).",
    "twc_audio_mixer_install":
        "Register 'twcaudiomixer' as a static plugin (v0.0.1, LGPL, 'Twc', "
        "http://weather.com/).",
}

EDITS = [
    # ---- add_int32: identify the kernel family ----
    (""" * ADDRESS  : 0x00418448 .. 0x004184de   (IDA ea 0x418448)""",
     """ * ADDRESS  : 0x00418448 .. 0x004184de   (IDA ea 0x418448)""") if False else
    ("""  gst_live_adder_parent_class = (gpointer)g_type_class_peek_parent(klass);
  if ( live_adder_debug == nullptr )""",
     """  /* twc_audio_mixer class_init work, inlined here (cf. twc_frame_mux):
   * metadata below is the upstream GstLiveAdder credit -- this element is
   * TWC's fork of Olivier Crete's liveadder. */
  gst_live_adder_parent_class = (gpointer)g_type_class_peek_parent(klass);
  if ( live_adder_debug == nullptr )"""),
    ("""  v3 = g_param_spec_uint("latency", "Buffer latency in ms", "Amount of data to buffer", 0, -1, 60, 227);
  g_object_class_install_property(klass, 1, v3);""",
     """  v3 = g_param_spec_uint("latency", "Buffer latency in ms", "Amount of data to buffer", 0, -1, 60, 227);
  g_object_class_install_property(klass, 1, v3);   /* PROP_LATENCY */"""),

    # ---- reset_pad_private: name the private slots ----
    ("""  element_private = gst_pad_get_element_private(pad);
  v2 = (_DWORD *)element_private;
  if ( element_private != 0 )
  {
    gst_segment_init(element_private, 0);
    v2[28] = -1;
    v2[29] = -1;
    v2[26] = 0;
  }""",
     """  element_private = gst_pad_get_element_private(pad);
  v2 = (_DWORD *)element_private;
  if ( element_private != 0 )
  {
    gst_segment_init(element_private, 0);   /* GstLiveAdderPadPrivate.segment */
    v2[28] = -1;   /* expected_timestamp = GST_CLOCK_TIME_NONE (+112, lo) */
    v2[29] = -1;
    v2[26] = 0;    /* eos = FALSE (+104) */
  }"""),

    # ---- set_property: debug command doc ----
    ("""    if ( g_str_has_prefix(v11, "dump") == 0 )
    {
      if ( g_str_has_prefix(v11, "audfile") != 0 )
      {""",
     """    /* debug command dispatch ('cmd [arg]' split above): "dump" is tested
     * first but its branch is empty in the export (INFERRED: lost statement,
     * cf. the GetProcessName sites in I2jRpcSvr.c); "audfile" toggles the
     * Audio.pcm PCM capture, "trace <n>" sets trace_flags. */
    if ( g_str_has_prefix(v11, "dump") == 0 )
    {
      if ( g_str_has_prefix(v11, "audfile") != 0 )
      {"""),

    # ---- get_property: level math ----
    ("""    v8 = *(_QWORD *)(v4 + 552) - *(_QWORD *)(v4 + 560);
    g_value_set_uint64((GObject *)value, v8, (GValue *)HIDWORD(v8), pspec);""",
     """    v8 = *(_QWORD *)(v4 + 552) - *(_QWORD *)(v4 + 560);   /* tsOld - tsNew */
    g_value_set_uint64((GObject *)value, v8, (GValue *)HIDWORD(v8), pspec);"""),
]
