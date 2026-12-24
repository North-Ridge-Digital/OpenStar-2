# g2_specs.py - per-CU refinement data for SOURCE FILE GROUP 2 (refine_g2.py).
# header: text placed at the top of src/<name>.c (file header + includes +
#         statics/externs).  summary: one line per DWARF function (inserted
#         into its traceability banner).  notes: (body-anchor, comment lines)
#         inserted above the first matching body line.  renames: word-level
#         identifier renames (Hex-Rays static/temp names -> readable names;
#         original names stay in the banner).

_HDR_NOTE = """
 * Traceability
 * ------------
 * Refined from: decomp_raw/hd/<CU>.c (Hex-Rays export of
 * I2JPipeline.exe, PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000).
 * Every function keeps its traceability banner (original name, address,
 * original source file:line) and a SUMMARY line.  Body text is the Hex-Rays
 * output with documented normalization only: nullptr->NULL, IDA integer
 * type/macro idioms -> C (_DWORD/HIDWORD/__PAIR64__/...), spurious casts
 * removed, selected static/temp names renamed (see the notes below).
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */"""

SPECS = {}

# ---------------------------------------------------------------------------
SPECS["mpegtsparse"] = dict(
header='''/* ===========================================================================
 * mpegtsparse.c - "twctsdemuxparse": TWC fork of the gst-plugins-bad MPEG-TS
 *              parser element (TWC IntelliStar 2 HD I2 Pipeline, I2jGstLib
 *              /mpegtsdemux).  Sits on top of TwcMpegTSDemuxBase
 *              (mpegtsbase.c) and the mpegtspacketizer; unlike upstream it is
 *              a multi-program splitter: one always-present "src" pad plus a
 *              "program_%d" request pad per program, each fed through a
 *              per-pad MpegTSParsePad state record.
 *
 * ELEMENT INVENTORY (from mpegts_parse_class_intern_init / plugin init)
 *   Element name : "twctsdemuxparse"   (gst_element_register, rank 0)
 *   GType name   : "TwcMpegTSDemuxParse2" (parent mpegts_base_get_type(),
 *                  class size 316, instance size 400)
 *   Klass        : "Codec/Parser"
 *   Description  : "Parses MPEG2 transport streams"
 *   Authors      : "Alessandro Decina <alessandro@nnva.org>, Zaheer Abbas
 *                  Merali <zaheerabbas at merali dot org>" (upstream string)
 *   Properties   : none installed in this CU.
 *   Pads         : static "src" template (src_template_1) - shared output;
 *                  request template (program_template) - "program_%d" per
 *                  program (program number parsed from padname+8).
 *   Debug class  : "twctsdemuxparse" ("MPEG transport stream parser")
 *   Hooks into mpegtsbase via the base vfuncs installed below:
 *     reset / push / push_event / program_started / program_stopped /
 *     input_done (each also named via _gst_debug_register_funcptr).
 *
 * Key data structures (DWARF, see include_raw/types_twc.h)
 *   MpegTSParsePad (20 B, .c:57): { pad, program_number, program, pushed,
 *     flow_return } - per request-pad routing state (gst_pad element_private).
 *   MpegTSParseProgram (44 B, .c:51): TwcMpegTSDemuxBaseProgram + tspad link.
 *   TwcMpegTSDemuxParse2 (400 B, mpegtsparse.h:51): base + srcpad + srcpads.
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/mpegtsdemux/mpegtsparse.c
 * Refined from: decomp_raw/hd/mpegtsparse.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <stdio.h>   /* sscanf */
#include <string.h>  /* memcpy */
#include <glib.h>    /* GObject/glib */
#include <gst/gst.h> /* GStreamer-1.0 */
#include "mpegtsparse.h"   /* reconstructed companion header (types) */

/* File-scope statics (raw names kept where not renamed below). */
static gpointer mpegts_parse_parent_class;            /* raw: parent_class_17 */
static GType twc_mpeg_ts_parse_type_id;               /* raw: g_define_type_id__volatile_17348_0 */
static GstStaticPadTemplate src_template_1;   /* "src" static template (contents in .rdata) */
static GstStaticPadTemplate program_template; /* "program_%u" request template */
static GstDebugCategory *mpegts_parse_debug;

/* Functions from this CU (DWARF statics included). */
void mpegts_parse_reset(TwcMpegTSDemuxBase *base);
void mpegts_parse_init(TwcMpegTSDemuxParse2 *parse);
void mpegts_parse_class_intern_init(gpointer klass);
void pad_clear_for_push(GstPad *pad, TwcMpegTSDemuxParse2 *parse);
gboolean push_event(TwcMpegTSDemuxBase *base, GstEvent *event);
void mpegts_parse_release_pad(GstElement *element, GstPad *pad);
GstFlowReturn mpegts_parse_push(TwcMpegTSDemuxBase *base, MpegTSPacketizerPacket *packet, MpegTSPacketizerSection *section);
GstPad *mpegts_parse_request_new_pad(GstElement *element, GstPadTemplate *templ, const gchar *padname, const GstCaps *caps);
gboolean mpegts_parse_src_pad_query(GstPad *pad, GstObject *parent, GstQuery *query);
void mpegts_parse_pad_removed(GstElement *element, GstPad *pad);
GstFlowReturn mpegts_parse_input_done(TwcMpegTSDemuxBase *base, GstBuffer *buffer);
void mpegts_parse_program_stopped(TwcMpegTSDemuxBase *base, TwcMpegTSDemuxBaseProgram *program);
void mpegts_parse_program_started(TwcMpegTSDemuxBase *base, TwcMpegTSDemuxBaseProgram *program);
GType mpegts_parse_get_type(void);
gboolean gst_mpegtsparse_plugin_init(GstPlugin *plugin);
''',
summary={
 "mpegts_parse_reset": "Base reset hook: flag the PSI tables this parse layer handles in base->known_psi (bit masks per word).",
 "mpegts_parse_init": "Instance init: create the always-present \"src\" pad from src_template_1 and add it to the element.",
 "mpegts_parse_class_intern_init": "Class init: install pad_removed/request_new_pad/release_pad vfuncs, both pad templates, element metadata, and the mpegtsbase vfuncs (push, push_event, program_started/stopped, reset, input_done).",
 "pad_clear_for_push": "Reset one MpegTSParsePad's per-push state: pushed=0, flow_return=-1 (GST_FLOW_CUSTOM_SUCCESS-ish sentinel kept faithful).",
 "push_event": "Base push_event: forward the event to every program pad (ref per push) and to the shared \"src\" pad; always TRUE.",
 "mpegts_parse_release_pad": "GstElement release_pad: deactivate and remove the pad.",
 "mpegts_parse_push": "Base push hook: route one packet/section to each matching program pad (program number / table_id / pid filter, per-pad flow_return bookkeeping, pads_cookie resync while pads come and go).",
 "mpegts_parse_request_new_pad": "GstElement request_pad for \"program_%d\": build MpegTSParsePad state, install mpegts_parse_src_pad_query, push stream-start, attach to the matching TwcMpegTSDemuxBaseProgram, add pad to the element.",
 "mpegts_parse_src_pad_query": "Program-pad query: LATENCY is answered by peer query + 700 ms added to min/max when live (pipeline's decode delay); everything else defaults.",
 "mpegts_parse_pad_removed": "GstElement pad-removed: free the pad's MpegTSParsePad state, drop it from srcpads, chain up to the parent class handler.",
 "mpegts_parse_input_done": "Base input_done: push the trailing buffer out of the shared \"src\" pad (+392).",
 "mpegts_parse_program_stopped": "Base program_stopped: clear the tspad<->program backlink for the matching program number.",
 "mpegts_parse_program_started": "Base program_started: link the matching tspad to the program (tspad->program / program->tspad).",
 "mpegts_parse_get_type": "G_DEFINE_TYPE getter: register \"TwcMpegTSDemuxParse2\" (class 316 B / instance 400 B) once.",
 "gst_mpegtsparse_plugin_init": "Plugin init: create the \"twctsdemuxparse\" debug category, init mpegtsdesc debug, register the element \"twctsdemuxparse\" (rank NONE).",
},
renames=[
 ("g_define_type_id__volatile_17348_0", "twc_mpeg_ts_parse_type_id"),
 ("parent_class_17", "mpegts_parse_parent_class"),
],
notes={
 "mpegts_parse_push": [
   "/* NOTE (Hex-Rays): gst_buffer_fill() below shows no arguments (vararg",
   " * recovery lost them): it copies packet->data_start .. data_end into the",
   " * fresh buffer.  gst_pad_get_element_private() results are MpegTSParsePad",
   " * records ([1]=program_number, [2]=program, [3]=pushed, [4]=flow_return). */",
 ],
 "mpegts_parse_reset": [
   "/* known_psi is a table-id bitmask array in the demux base; these ORs mark",
   " * the tables mpegtsparse re-emits (word 0 bit 1; word 2 bits 0-3, 6;",
   " * word 3 bits 4-7). */",
 ],
})

# ---------------------------------------------------------------------------
SPECS["TwcFilmMode"] = dict(
header='''/* ===========================================================================
 * TwcFilmMode.c - "twcfilmmode" / "FilmMode": 24 fps -> 30 fps telecine filter
 *              (TWC IntelliStar 2 HD I2 Pipeline, I2jGstLib).  Author string:
 *              "Michael Rubinstein <mrubinstein@weather.com>".
 *
 * ELEMENT INVENTORY (from twc_film_mode_class_intern_init / install)
 *   Element name : "twcfilmmode" (gst_element_register, rank 0; also
 *                  gst_plugin_register_static "twcfilmmode" v0.0.1, LGPL,
 *                  "Twc", http://weather.com/)
 *   GType name   : "TwcFilmMode" (parent gst_element_get_type(); class 248 B,
 *                  instance 1232 B)
 *   Klass        : "Filter/Effect/Video/FilmMode"
 *   Description  : "Converts 24 fps to 30 fps using tff and rff"
 *   Properties   : "silent"       boolean, default TRUE,  G_PARAM_READWRITE
 *                  "in-frames"    int [0..G_MAXINT], default 0, READABLE
 *                                 (input frame count, trc_in.frames)
 *                  "out-frames"   int [0..G_MAXINT], default 0, READABLE
 *                                 (output frame count, trc_out.frames)
 *   Pads         : static sink "sink" (sink_factory) / static src "src"
 *                  (src_factory)   [templates live in .rdata]
 *   Debug class  : "twcfilmmode" ("Converts Video with 24 fps content into
 *                  30 fps")
 *
 * How it works (from twc_film_mode_chain / _copy_field / _push_buf)
 *   Each input buffer carries GST_VIDEO_BUFFER_FLAG_TFF (0x200000) / _RFF
 *   (0x400000) in mini_object.flags.  The chain() function tracks an rff
 *   cadence ("film_mode" hold counters) and duplicates or drops whole frames
 *   from the two-frame scratch set (vf1 = input, vf2 = work buffer from the
 *   "FilmModePool" buffer pool) to turn 24 fps cadence into 30 fps output.
 *   twc_film_mode_copy_field() copies one interlace field of every plane
 *   (2*stride stepping); copy/CPU wall time is accumulated and logged every
 *   30 output frames as "CPU: %d (%d in copies) us/frame, last copy %d".
 *
 * Key data structures (DWARF, include_raw/types_twc.h:1647)
 *   TwcFilmMode (1232 B): GstElement + sinkpad/srcpad + GstVideoInfo vinfo +
 *     frames vf1/vf2 (in_frame/wk_frame) + bufferPool + timestamps +
 *     TwcFilmModeTraceData trc_in/trc_out (tff, rff, pts, dur, last_pts,
 *     frames, name) + film-mode state + perf counters.
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcFilmMode.c / TwcFilmMode.h
 * Refined from: decomp_raw/hd/TwcFilmMode.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <string.h>  /* memcpy/memset */
#include <glib.h>    /* GObject/glib */
#include <gst/gst.h> /* GStreamer-1.0 */
#include <gst/video/video.h> /* GstVideoInfo/GstVideoFrame */
#include "TwcFilmMode.h"     /* reconstructed companion header (types) */

static gpointer twc_film_mode_parent_class;   /* raw: parent_class */
static GType twc_film_mode_type_id;           /* raw: g_define_type_id__volatile_16526 */
static GstDebugCategory *twc_film_mode_debug;
static GstClock *sysClock;                    /* cached system clock */
static GstStaticPadTemplate src_factory;      /* "src" template (.rdata) */
static GstStaticPadTemplate sink_factory;     /* "sink" template (.rdata) */

void twc_film_mode_init(TwcFilmMode *self);
void trc(TwcFilmMode *self, TwcFilmModeTraceData *td, GstBuffer *buf); /* DWARF name _trc */
void twc_film_mode_setup_buffer_pool(TwcFilmMode *self, gsize buf_size);
void twc_film_mode_class_intern_init(gpointer klass);
void twc_film_mode_copy_field(TwcFilmMode *self, GstVideoFrame *d_frame, GstVideoFrame *s_frame, int field);
int twc_film_mode_push_buf(TwcFilmMode *self, GstBuffer *buf);
gboolean filmmode_init(GstPlugin *filmmode);
gboolean twc_film_mode_sink_event(GstPad *pad, GstObject *parent, GstEvent *event);
GstStateChangeReturn twc_film_mode_change_state(GstElement *element, GstStateChange transition);
void twc_film_mode_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec);
void twc_film_mode_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec);
GstFlowReturn twc_film_mode_chain(GstPad *pad, GstObject *parent, GstBuffer *buf);
GType twc_film_mode_get_type(void);
void twc_film_mode_install(void);
''',
summary={
 "twc_film_mode_init": "Instance init: build sink/src pads from the static templates (event + chain funcs on sinkpad), set vf1/vf2 frame slots, trace names \"in\"/\"out\", silent = FALSE.",
 "_trc": "Trace one buffer into a TwcFilmModeTraceData (tff/rff from buffer flags, pts/dur, frame count); log \"Delta=%d\" when output pts gaps fall outside 15..45 ms and a per-frame ff/rff/dur/ptsd line at GST_LOG level.",
 "twc_film_mode_setup_buffer_pool": "Create and configure the \"FilmModePool\" output buffer pool (pool params = current srcpad caps + buf_size, default allocator).",
 "twc_film_mode_class_intern_init": "Class init: set_property/get_property, install \"silent\"/\"in-frames\"/\"out-frames\", change_state vfunc, element metadata + pad templates, ref the pad GType.",
 "twc_film_mode_copy_field": "Copy one interlace field (field 0/1) of every plane from s_frame into d_frame (2*stride row stepping; U/V subsampled widths), timing the copy into last_copy_ticks/copy_ticks.",
 "twc_film_mode_push_buf": "Stamp an output buffer (flags = in_buf_flags with TFF|RFF forced on, pts/duration from self), account CPU ticks, trace it on trc_out and gst_pad_push it downstream; returns the flow result.",
 "filmmode_init": "Plugin init: create the \"twcfilmmode\" debug category and register the \"twcfilmmode\" element (rank NONE).",
 "twc_film_mode_sink_event": "Sink event handler: CAPS -> GstVideoInfo from caps, normalize to 1 view (and format 10 -> 8/9 fixup), forward fixed caps to srcpad (gst_pad_set_caps idiom); EOS -> set eos flag and forward; anything else defaults.",
 "twc_film_mode_change_state": "State change: chain up; on READY->NULL deactivate and unref the buffer pool.",
 "twc_film_mode_get_property": "Get \"in-frames\" (trc_in.frames), \"out-frames\" (trc_out.frames), \"silent\"; G_TYPE_CHECK fallthrough warning otherwise.",
 "twc_film_mode_set_property": "Set \"silent\" (the only writable property); G_TYPE_CHECK fallthrough warning otherwise.",
 "twc_film_mode_chain": "The telecine engine: rff-cadence film-mode detection (log-mode holdoff), field copy/dupe into the work buffer, split/shifted PTS for interlace fields, paced pushes via twc_film_mode_push_buf, 30-frame CPU/copies accounting.",
 "twc_film_mode_get_type": "G_DEFINE_TYPE getter: register \"TwcFilmMode\" (class 248 B / instance 1232 B) once.",
 "twc_film_mode_install": "gst_plugin_register_static(\"twcfilmmode\", 0.0.1, LGPL, Twc, weather.com); \"Failed to install FilmMode\\n\" on failure.",
},
renames=[
 ("g_define_type_id__volatile_16526", "twc_film_mode_type_id"),
 ("parent_class", "twc_film_mode_parent_class"),
],
notes={
 "_trc": [
   "/* pts gap check (raw): (pts - td->last_pts)/1e6 - 15 outside 0..30 ms =>",
   " * warn \"Delta=%d\" (only for the OUT trace).  v13/v11/v12 are Hex-Rays",
   " * remnants of the 64-bit subtract; kept. */",
 ],
 "twc_film_mode_chain": [
   "/* NOTE: film_mode (+1168) is an rff-cadence hold counter: an RFF buffer",
   " * sets it to 5, each non-RFF decrements; film mode is \"Entered\"/\"Exited\"",
   " * when (film_mode > 0) toggles with 15 frames of holdoff (log_mode_holdoff). */",
 ],
})

# ---------------------------------------------------------------------------
SPECS["TwcNielsenEncoder"] = dict(
header='''/* ===========================================================================
 * TwcNielsenEncoder.c - "TwcNielsenEncoder" / "NielsenEncoder": Nielsen audio
 *              watermark embedder GStreamer element (TWC IntelliStar 2 HD
 *              I2 Pipeline, I2jGstLib).  Wraps the vendor Nielsen encoder API
 *              (_TwcNielsenEnc_* from ../TwcNielsenApi/TwcNielsenApi.h) and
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
 * Data path: chain() feeds mapped input PCM to _TwcNielsenEnc_Push (timing it
 * with QueryPerformanceCounter, logging "%5.2f%% of a core" every 480000
 * samples); the SDK calls back twc_nielsen_encoder_ApiDataCb which packs the
 * watermark samples into 1536-sample buffers from "NielsenEncoderPool",
 * stamps pts/duration from a 48 kHz sample counter and pushes them out.
 *
 * Key data structures (DWARF, include_raw/types_twc.h:1859)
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
 * ========================================================================= */

#include <stdio.h>   /* sprintf/sscanf */
#include <string.h>  /* strcmp/memcpy */
#include <windows.h> /* QueryPerformanceCounter/LARGE_INTEGER */
#include <glib.h>    /* GObject/glib */
#include <gst/gst.h> /* GStreamer-1.0 */
#include "TwcNielsenEncoder.h" /* reconstructed companion header (types) */

static gpointer twc_nielsen_encoder_parent_class;   /* raw: parent_class_9 */
static GType twc_nielsen_encoder_type_id;           /* raw: g_define_type_id__volatile_45546 */
static GstDebugCategory *twc_nielsen_encoder_debug;
static GType watermark_enum_type;      /* raw: enum_type_45731  ("TwcNielsenEncoderWatermarkType") */
static GType insertion_mode_enum_type; /* raw: enum_type_45736  ("TwcNielsenEncoderInsertionMode") */
static GType timecode_enum_type;       /* raw: enum_type_45741  ("TwcNielsenEncoderTimecodeType") */
static GEnumValue *enum_values_45732, *enum_values_45737, *enum_values_45742; /* .rdata tables */
static long long tot_ticks;            /* raw: tot_ticks_45678  (QPC ticks, rolling) */
static int tot_samps;                  /* raw: tot_samps_45679  (samples, rolling) */
static LARGE_INTEGER ticksPerSec_0;    /* QPC frequency (lazy) */
static GstStaticPadTemplate src_factory_2;
static GstStaticPadTemplate sink_factory_3;

/* Vendor Nielsen encoder API (../TwcNielsenApi/TwcNielsenApi.h). */
struct TwcNeilsenEnc_s *_TwcNielsenEnc_Init(void);
void _TwcNielsenEnc_SetDataCallback(struct TwcNeilsenEnc_s *, void (*cb)(void *, unsigned char *, int), void *);
void _TwcNielsenEnc_SetErrorCallback(struct TwcNeilsenEnc_s *, void (*cb)(void *, int, const char *), void *);
void _TwcNielsenEnc_Start(struct TwcNeilsenEnc_s *);
void _TwcNielsenEnc_Stop(struct TwcNeilsenEnc_s *);
void _TwcNielsenEnc_Push(struct TwcNeilsenEnc_s *, int buf, int numSamps);
void _TwcNielsenEnc_SetNumChans(struct TwcNeilsenEnc_s *, int);
void _TwcNielsenEnc_SetSampleFormat(struct TwcNeilsenEnc_s *, TwcNielsenEnc_SampFmt);
void _TwcNielsenEnc_SetSid(struct TwcNeilsenEnc_s *, int sid, char *check, int isFd);
void _TwcNielsenEnc_GetSid(struct TwcNeilsenEnc_s *, int *sid, char *check, int *isFd);
void _TwcNielsenEnc_SetEncOpts(struct TwcNeilsenEnc_s *, int);
int _TwcNielsenEnc_GetEncOpts(struct TwcNeilsenEnc_s *);
void _TwcNielsenEnc_SetInsertionMode(struct TwcNeilsenEnc_s *, int);
int _TwcNielsenEnc_GetInsertionMode(struct TwcNeilsenEnc_s *);
void _TwcNielsenEnc_SetTimeCodeType(struct TwcNeilsenEnc_s *, int);
int _TwcNielsenEnc_GetTimeCodeType(struct TwcNeilsenEnc_s *);
int _TwcNielsenEnc_GetTime(struct TwcNeilsenEnc_s *);
int _TwcNielsenEnc_GetNumChans(struct TwcNeilsenEnc_s *);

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
''',
summary={
 "twc_nielsen_encoder_init": "Instance init: sink/src pads (event + chain on sinkpad), bytes_per_sample = 4, create the vendor encoder (_TwcNielsenEnc_Init) and hook the data/error callbacks.",
 "twc_nielsen_encoder_ApiDataCb": "SDK data callback: copy numSamps watermark samples into 1536-sample work buffers from \"NielsenEncoderPool\" (pts = pts_ref + samples/48kHz, duration likewise), push each filled buffer on srcpad.",
 "twc_nielsen_encoder_class_intern_init": "Class init: set/get_property, install \"debug-str\"/\"sid\"/\"watermark-type\"/\"insertion-mode\"/\"timecode-type\", change_state vfunc, element metadata + pad templates.",
 "twc_nielsen_encoder_ApiErrorCb": "SDK error callback: GST_ERROR log of code and/or message (3 combinations).",
 "nielsen_encoder_init": "Plugin init: create the \"TwcNielsenEncoder\" debug category and register the \"TwcNielsenEncoder\" element (rank NONE).",
 "twc_nielsen_encoder_chain": "Sink chain: stamp pts_ref on first buffer, lazily _TwcNielsenEnc_Start, map the buffer and _TwcNielsenEnc_Push the samples (QPC-timed), rolling \"%5.2f%% of a core\" log every 480000 samples; buffers after EOS return -3 (GST_FLOW_FLUSHING).",
 "twc_nielsen_encoder_sink_event": "Sink event: CAPS -> channels/format via gst_to_niel_fmt -> _TwcNielsenEnc_SetNumChans/SetSampleFormat + bytes_per_sample, forward fixed caps (gst_pad_set_caps idiom); EOS -> eos flag and forward.",
 "twc_nielsen_encoder_change_state": "State change: chain up; READY->NULL releases the buffer pool, PAUSED->READY calls _TwcNielsenEnc_Stop and clears started.",
 "twc_nielsen_encoder_get_property": "Get \"sid\" (rebuilt as \"%s,%d,%s\" FD|PC), \"watermark-type\"/\"insertion-mode\"/\"timecode-type\" enum getters.",
 "twc_nielsen_encoder_set_property": "Set under the object lock: \"debug-str\" (\"dump\" prints the sample/pctOfCore/SID/... stats block), \"sid\" (sscanf \"%c%c,%d,%d,%c%c\", _TwcNielsenEnc_SetSid), and the three enum setters.",
 "twc_nielsen_encoder_get_type": "G_DEFINE_TYPE getter: register \"TwcNielsenEncoder\" (class 248 B / instance 320 B) once.",
 "twc_nielsen_encoder_install": "gst_plugin_register_static(\"TwcNielsenEncoder\", 0.0.1, LGPL, Twc, weather.com); \"Failed to install NielsenEncoder\\n\" on failure.",
},
renames=[
 ("g_define_type_id__volatile_45546", "twc_nielsen_encoder_type_id"),
 ("parent_class_9", "twc_nielsen_encoder_parent_class"),
 ("enum_type_45731", "watermark_enum_type"),
 ("enum_type_45736", "insertion_mode_enum_type"),
 ("enum_type_45741", "timecode_enum_type"),
 ("tot_ticks_45678", "tot_ticks"),
 ("tot_samps_45679", "tot_samps"),
],
notes={
 "twc_nielsen_encoder_chain": [
   "/* NOTE: the SSE-lifted 64-bit idiom below is just (long long) arithmetic",
   " * on the QPC delta (kept verbatim from the raw output). */",
 ],
})

# ---------------------------------------------------------------------------
SPECS["TwcTsPgmMgr"] = dict(
header='''/* ===========================================================================
 * TwcTsPgmMgr.c - TwcTsPgmMgr: transport-stream program manager (TWC
 *              IntelliStar 2 HD I2 Pipeline, I2jGstLib).  Owns the per-program
 *              decode front end: one TwcTsEsSrc per TS input feeding per-
 *              program video/audio/DPI pads through two input-selectors
 *              ("pm_vid_selector" / "pm_aud_selector") into the shared
 *              TwcEsDecodeBin, and performs seamless-ish program switching
 *              keyed on video keyframes (twc_ts_pgm_mgr_dump is the debug
 *              console entry).
 *
 * How switching works (VidPadProbe + twc_ts_pgm_mgr_OneHz + _open)
 *   twc_ts_pgm_mgr_switch_pgm() arms a switch (state WaitKey immediately or
 *   WaitTime at a given PTS).  VidPadProbe (buffer probe on each program's
 *   selector pad) watches PTS/DTS and keyframes (H.264 NAL 7/8 = "SPS"/"PPS",
 *   buffer flag 0x20); on a keyframe >= swTime (WaitTime) or after the 5 s
 *   swTimer (WaitKey, ticked by OneHz) it flips the selectors' "active-pad"
 *   properties and logs "TwcTsPgmMgr: Switched to pgm=%d, key=%d, evt=%s
 *   after %d, pts=%d, dts=%d ms."  OneHz also computes each program's
 *   vidFrameRate and force-switches a WaitTime whose target has 0 fps
 *   ("Switched on low frame rate") or a timed-out WaitKey ("Switched after
 *   timeout").
 *
 * ELEMENT/PROPERTY inventory
 *   Not a GStreamer element itself (plain GObject, GType "TwcTsPgmMgr",
 *   parent G_TYPE_OBJECT(80), class 72 B / instance 160 B, vfunc open at
 *   class +68).  It instantiates: "input-selector" x2 (properties
 *   "sync-streams"/"sync-mode" set, "always-ok" set on the request sink_%u
 *   pads), "h264parse" or "mpegvideoparse" per program (named
 *   "pm_vid_parser<N>").
 *
 * Key data structures (DWARF, include_raw/types_twc.h:2075)
 *   TwcTsPgmMgr (160 B): bin/name/sfx + pgmPrms[20 B each] + tsPrms +
 *     esDecodeBin + client_cb/client_ptr + tss[16 B per TS] + pgms[64 B per
 *     program] + selectors + switch state (swState/swTimer/swTime/curPgm/
 *     nxtPgm/swLastPts/swLastDts/swWkeyPts/swWkeyDts) + sw counters.
 *   TwcTsPgmMgrPgmPrms (20 B): { tsIx, pgmKey, pgmNo, vidPid, audPid }.
 *   TwcTsPgmMgrPgm (64 B): runtime per-program pads/pids/parser/frame stats.
 *   TwcTsPgmMgrTs (16 B): per-TS backlink (pgmMgr, tsEsSrc, numPgms).
 *   Enums: TwcTsPgmMgrSs { Idle=0, WaitTime=1, WaitKey=2 },
 *          TwcTsPgmMgrRc { OK=0, NotNeeded=1 }.
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcTsPgmMgr.c / TwcTsPgmMgr.h
 * Refined from: decomp_raw/hd/TwcTsPgmMgr.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <stdio.h>   /* g_print/g_printerr via glib */
#include <string.h>  /* strcmp/memset */
#include <glib.h>    /* GObject/glib */
#include <gst/gst.h> /* GStreamer-1.0 */
#include "TwcTsPgmMgr.h" /* reconstructed companion header (types) */

static gpointer twc_ts_pgm_mgr_parent_class;
static GType twc_ts_pgm_mgr_type_id;   /* raw: g_define_type_id__volatile_46413 */
static guint32 dummy_stats;            /* raw: dummy0_46431 (stats are stubbed) */
static const char *SwStateStrings[];   /* swState names, .rdata ("Idle"/...) */
extern char unk_4A40A4[];  /* .rdata empty-string default for name/sfx */

void decode_bin_cb(unsigned char *client_ptr, int reason, int p1); /* body name decode_bin_cb_1 */
void twc_ts_pgm_mgr_init(TwcTsPgmMgr *self);
void twc_ts_pgm_mgr_class_intern_init(gpointer klass);
void twc_ts_pgm_mgr_finalize(GObject *object);
void twc_ts_pgm_mgr_dispose(GObject *object);
GstPadProbeReturn VidPadProbe(GstPad *pad, GstPadProbeInfo *info, gpointer user_data);
void TsEsSrcCallBack(unsigned char *client_ptr, TwcTsEsSrc *tses, int reason, TwcTsEsSrcCbp *prms); /* body TsEsSrcCallBack_0, DWARF _TsEsSrcCallBack */
gboolean _open(TwcTsPgmMgr *self); /* body open_12 */
GType twc_ts_pgm_mgr_get_type(void);
TwcTsPgmMgr *twc_ts_pgm_mgr_new(void);
void twc_ts_pgm_mgr_destroy(TwcTsPgmMgr *self);
gboolean twc_ts_pgm_mgr_open(TwcTsPgmMgr *self);
guint32 *twc_ts_pgm_mgr_get_stats_ptr(TwcTsPgmMgr *self, TwcTsPgmMgrStatsIx ix);
TwcTsPgmMgrPgm *twc_ts_pgm_mgr_get_prog_by_index(TwcTsPgmMgr *self, int ix);
TwcTsPgmMgrPgm *twc_ts_pgm_mgr_get_prog_by_key(TwcTsPgmMgr *self, int pgmKey);
TwcTsPgmMgrPgm *twc_ts_pgm_mgr_get_prog_cur(TwcTsPgmMgr *self);
TwcTsPgmMgrRc twc_ts_pgm_mgr_switch_pgm(TwcTsPgmMgr *self, TwcTsPgmMgrPgm *pgm, gint64 switchTime);
void twc_ts_pgm_mgr_dump(TwcTsPgmMgr *self, int level);
void twc_ts_pgm_mgr_OneHz(TwcTsPgmMgr *self);
''',
summary={
 "decode_bin_cb": "Default no-op client callback (installed by twc_ts_pgm_mgr_init).",
 "twc_ts_pgm_mgr_init": "Instance init: name \"Unnamed\", empty sfx, no-op client_cb, create the GMutex.",
 "twc_ts_pgm_mgr_class_intern_init": "Class init: install the open vfunc (+68) and chain GObject dispose/finalize to the parent class.",
 "twc_ts_pgm_mgr_finalize": "GObject finalize: chain up to the parent implementation (+24).",
 "twc_ts_pgm_mgr_dispose": "GObject dispose: chain up to the parent implementation (+20).",
 "VidPadProbe": "Buffer probe driving program switches: track last PTS/DTS (+112..+124), keyframe events (H.264 NAL 7/8 => \"SPS\"/\"PPS\", flag 0x20), frame counting, and the WaitTime/WaitKey state transitions (selectors' \"active-pad\" flip + \"TwcTsPgmMgr: Switched to ...\" log).",
 "_TsEsSrcCallBack": "TwcTsEsSrc pad-added/removed callback: match the program (pgm number + client_ptr), link audio pads to the audio selector, video pads through a fresh \"pm_vid_parser<N>\" (h264parse for video/x-h264, else mpegvideoparse) into the video selector, record DPI pid; report reasons 0=vid 1=aud 2=dpi 3=removed to client_cb for the primary program.",
 "_open": "TwcTsPgmMgrClass.open: allocate the tss/pgms tables, create the two input-selectors and link them to the esDecodeBin, request a sink_%u pad per program (always-ok + VidPadProbe), wire TsEsSrcCallBack per TS, and reset the switch state machine (swState = WaitKey, swTimer = 5).",
 "twc_ts_pgm_mgr_get_type": "G_DEFINE_TYPE getter: register \"TwcTsPgmMgr\" (parent G_TYPE_OBJECT, class 72 B / instance 160 B) once.",
 "twc_ts_pgm_mgr_new": "g_object_new() a TwcTsPgmMgr (DWARF return type TwcTsPgmMgr *; raw shows TwcBarAvBin * from IDA typing).",
 "twc_ts_pgm_mgr_destroy": "g_object_unref the manager (thin thunk).",
 "twc_ts_pgm_mgr_open": "Invoke the class open vfunc through the vtable (class+68).",
 "twc_ts_pgm_mgr_get_stats_ptr": "Stats accessor stub: always &dummy0_46431 (perf counters are disabled in this build).",
 "twc_ts_pgm_mgr_get_prog_by_index": "Return &pgms[ix] or NULL when out of range.",
 "twc_ts_pgm_mgr_get_prog_by_key": "Linear lookup of the program whose pgmPrms->pgmKey matches.",
 "twc_ts_pgm_mgr_get_prog_cur": "Return curPgm (the program currently on air).",
 "twc_ts_pgm_mgr_switch_pgm": "Request a switch under the lock: same-program cancels a pending switch (swCanceled) or is ignored (swIgnored); otherwise arm WaitTime (switchTime > 0) or WaitKey with fresh key-PTS/DTS trackers.",
 "twc_ts_pgm_mgr_dump": "Debug console dump: \"PgmMgr:\" state (SwStateStrings) + cur/nxt program + sw counters; level > 1 adds per-TS numPgms and per-program key/no/pids/frame rate.",
 "twc_ts_pgm_mgr_OneHz": "Per-second tick: recompute each program's vidFrameRate; force a WaitTime switch whose target has 0 fps (\"Switched on low frame rate\") or expire the WaitKey 5-second timer (\"Switched after timeout\").",
},
renames=[
 ("g_define_type_id__volatile_46413", "twc_ts_pgm_mgr_type_id"),
 ("dummy0_46431", "dummy_stats"),
 ("decode_bin_cb_1", "decode_bin_cb"),
 ("TsEsSrcCallBack_0", "TsEsSrcCallBack"),
 ("open_12", "_open"),
],
notes={
 "_TsEsSrcCallBack": [
   "/* NOTE (Hex-Rays): gst_pad_link() shows one argument - the pad pair (es",
   " * src pad -> selector/parser pad) was partially recovered; likewise",
   " * gst_object_unref()'s odd second operand is decompiler noise. */",
 ],
})

# ---------------------------------------------------------------------------
SPECS["TwcPrcMgr"] = dict(
header='''/* ===========================================================================
 * TwcPrcMgr.c - TwcPrcMgr: PRC (playout/record controller) file-player
 *              scheduler (TWC IntelliStar 2 HD I2 Pipeline, I2jGstLib/prc).
 *              Schedules file playback jobs (TwcPrcSchedItem) by transport-
 *              stream time or by VITC timecode (converted through
 *              TwcSys_GetVitcPts / vitcToNextValidSerialTc) and runs them on
 *              TwcPrcPlayer instances, with back-to-back (B2B) pre-start and
 *              stale/late-item reaping.  Driven over the TwcShm RPC "play
 *              file" requests (TwcPrcMgr_SchedByPlayRq).
 *
 * Scheduling model
 *   pend_queue : items still being built (LOAD then PLAY halves of an RPC;
 *                use_by = now + 90 s freshness, reaped every 5 s).
 *   sched_queue: ready items sorted by start_ts; state bit flags
 *                (1 = loaded, 2 = timed, 4 = scheduled/ready, 8 = playing).
 *   TwcPrcMgr_ServiceThread ("PrcMgrService", 100 ms tick) drives the
 *   TwcPrcMgrState machine {Idle, Playing, Stopping, BtoBSwitching}:
 *   start items whose start is <= 1 s away (drop when > 5 min early or late),
 *   pre-start the next flagged item 2 s before the current one ends ("PrcMgr:
 *   Starting B2B"), stop at stop_ts ("PrcMgr: Stopping"), destroy finished
 *   players ("PrcMgr: Destroy"), swap in B2B players ("PrcMgr: Destroy (b2b)").
 *
 * Key data structures (DWARF, include_raw/types_twc.h:658/:676)
 *   TwcPrcSchedItem (64 B): { filePath, start_vitc, stop_vitc, start_ts,
 *     stop_ts, fmt, enc, bcstPgm, id, state, use_by }.
 *   TwcPrcMgr (112 B): pipeline, pl_ports[2] + nxt_port, settings, gstClock,
 *     vizOffset, pend/sched GQueues, sched_id, service thread, state, lock,
 *     cur_player/nxt_player, traceFlags, num_scheduled/played/dropped.
 *   TwcPrcPlayer (224 B) is built here (TwcPrcPlayer.c owns its behavior).
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/prc/TwcPrcMgr.c / TwcPrcMgr.h
 * Refined from: decomp_raw/hd/TwcPrcMgr.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <stdio.h>
#include <string.h>  /* memset/strcmp */
#include <windows.h> /* CreateThread/Sleep */
#include <glib.h>    /* GObject/glib */
#include <gst/gst.h> /* GStreamer-1.0 */
#include "TwcPrcMgr.h" /* reconstructed companion header (types) */

/* Original file-local helpers declared in the CU's headers. */
unsigned int vitcToNextValidSerialTc(unsigned int vitc, int dir);
void TwcSys_GetVitcPts(void *sysTs /* TwcVizGstTimestamp * */, void *unused, int useLatest);
void TwcSys_RegisterThread(const char *name, int id);
static const char *CSWTCH_13[];  /* TwcPrcMgrState name strings (.rdata) */

TwcPrcPlayer *TwcPrcMgr_StartPlayer(TwcPrcMgr *self, TwcPrcSchedItem *si_0); /* body si_0 = TwcPrcSchedItem_ */
DWORD __stdcall TwcPrcMgr_ServiceThread(LPVOID lpParam);
void TwcPrcSchedItem_Free(TwcPrcSchedItem *self);
TwcPrcSchedItem *TwcPrcMgr_Pq_Find(TwcPrcMgr *self, gint id, gint state);
TwcPrcSchedItem *TwcPrcMgr_Pq_FindOrAlloc(TwcPrcMgr *self, gint id, gint state);
void TwcPrcMgr_Pq_Remove_Stale(TwcPrcMgr *self, gint64 now);
void TwcPrcMgr_Sq_InsertByTime(TwcPrcMgr *self, TwcPrcSchedItem *it);
TwcPrcSchedItem *TwcPrcMgr_Sq_Find(TwcPrcMgr *self, gint id, gint state);
void TwcPrcMgr_Sq_Finish(TwcPrcMgr *self, TwcPrcSchedItem *si_0, const char *msg);
void TwcPrcMgr_Init(TwcPrcMgr *self);
void TwcPrcMgr_Start(TwcPrcMgr *self);
void TwcPrcMgr_SetGstClock(TwcPrcMgr *self, GstClock *plClock);
void TwcPrcMgr_SetTraceFlags(TwcPrcMgr *self, int traceFlags);
void TwcPrcMgr_PrintStatus(TwcPrcMgr *self);
int TwcPrcMgr_SchedByTs(TwcPrcMgr *self, gchar *filePath, gint64 start_ts, gint64 stop_ts, TwcShmRpcFilePlayerFmt fmt, TwcShmRpcFilePlayerEnc enc, int bcstPgm);
int TwcPrcMgr_SchedByVitc(TwcPrcMgr *self, gchar *filePath, guint32 start_vitc, guint32 stop_vitc, TwcShmRpcFilePlayerFmt fmt, TwcShmRpcFilePlayerEnc enc, int bcstPgm);
int TwcPrcMgr_SchedByPlayRq(TwcPrcMgr *self, TwcShmRpcPlayFileRqInfo *rq);
int TwcPrcMgr_Cancel(TwcPrcMgr *self, guint32 id);
''',
summary={
 "TwcPrcMgr_StartPlayer": "Build and start a TwcPrcPlayer for a sched item: pick videoScaleOpt/useVideoBox/downMixOpt from settings->frame_width vs the item fmt (Sd704/Sd720/Hd), h264 = enc != Mpeg2, alternate pl_ports[nxt_port ^= 1], TwcPrcPlayer_Start(start_ts, stop_ts, filePath), item state = 8 (playing).",
 "TwcPrcMgr_ServiceThread": "100 ms service thread (\"PrcMgrService\"): the Idle/Playing/Stopping/BtoBSwitching state machine - start due items, B2B pre-start 2 s before stop_ts, stop/drop at boundaries, destroy finished players and reap stale pend_queue items every 5 s.",
 "TwcPrcSchedItem_Free": "Free an item's filePath and the item itself.",
 "TwcPrcMgr_Pq_Find": "Find a pend_queue item by id whose state bit matches (state 0 = any bit).",
 "TwcPrcMgr_Pq_FindOrAlloc": "Find or allocate (g_malloc0 64 B) a pend_queue item; fresh items get use_by = clock + 90 s.",
 "TwcPrcMgr_Pq_Remove_Stale": "Drop pend_queue items whose use_by has passed (\"TwcPrcMgr: Dropped(%d) stale\").",
 "TwcPrcMgr_Sq_InsertByTime": "Insert into sched_queue keeping start_ts order; bump num_scheduled.",
 "TwcPrcMgr_Sq_Find": "Find a sched_queue item by id (or first with matching state when id == 0).",
 "TwcPrcMgr_Sq_Finish": "Remove an item from sched_queue and free it; msg != NULL counts as dropped (and logs \"TwcPrcMgr finished item, %s, id=%d\"), else played.",
 "TwcPrcMgr_Init": "Init: two GQueues, TwcLocalMutex, traceFlags = 1, sched_id = 1000000000.",
 "TwcPrcMgr_Start": "Spawn the service thread (\"TwcPrcMgr: Can't create timer thread\" on failure).",
 "TwcPrcMgr_SetGstClock": "Store the pipeline GstClock used for all scheduling math.",
 "TwcPrcMgr_SetTraceFlags": "Set traceFlags (bit 0 = verbose playout tracing).",
 "TwcPrcMgr_PrintStatus": "\"PRC Status:\" state (CSWTCH_13 names) + cur/nxt item ids + counters, then \"Pend Queue:\" and \"Queue:\" item lists (id, state, VITC start time, path).",
 "TwcPrcMgr_SchedByTs": "Create a sched item from explicit TS timestamps and insert it sorted; returns the new id.",
 "TwcPrcMgr_SchedByVitc": "Convert VITC start/stop to PTS via TwcSys_GetVitcPts + vitcToNextValidSerialTc (frame->ns: 2/3 + 33366666 ns per frame sn) and schedule like SchedByTs; trace \"TwcPrcMgr: in %1.3f secs., play %s\".",
 "TwcPrcMgr_SchedByPlayRq": "Handle a TwcShmRpc PlayFileRq: flags bit1 = caller id, bit2 = LOAD half (path/fmt/enc/bcstPgm), bit4 = PLAY half (VITC -> timestamps); when both halves are present (state 3) promote the item into sched_queue and log \"Sched(%d) in %1.3f secs.\" + VITC start/stop.",
 "TwcPrcMgr_Cancel": "Look for a sched-queue item by id (or any) in the playing/ready states (state & 0xC); 0 when found, -1 otherwise.",
},
renames=[],
notes={
 "TwcPrcMgr_ServiceThread": [
   "/* NOTE (Hex-Rays): sched items are accessed through TwcGstThreadInfo-typed",
   " * puns - creation_time (+16) is start_ts and user_time.dwHighDateTime",
   " * (+44) is id; both layouts match at those offsets.  Thresholds: start",
   " * when (start_ts - now)/1e6 <= 999 ms, drop when > 300 s early (0x493E0)",
   " * or already started (negative), B2B window = 1999 ms. */",
 ],
})

# ---------------------------------------------------------------------------
SPECS["tsmux"] = dict(
header='''/* ===========================================================================
 * tsmux.c - MPEG-TS muxer core ("tsmux", TWC-forked gst-plugins-bad
 *              mpegtsmux/tsmux library, TWC IntelliStar 2 HD I2 Pipeline,
 *              I2jGstLib/mpegtsmux).  Builds PAT/PMT sections and PES/TS
 *              packets with adaptation fields (PCR/OPCR/splice countdown/
 *              private data), and writes them through caller-supplied
 *              alloc/write callbacks (the TwcMpegTsMux element in
 *              mpegtsmux.c supplies GstBuffer-based ones).
 *
 * Data structures (DWARF, include_raw/types_twc.h:326-414)
 *   TsMux (8560 B): streams/programs GLists + id allocators (next_pgm_no,
 *     next_pmt_pid, next_stream_pid) + PAT state (pat section, transport_id,
 *     pat_version, pat_changed, pat_interval [90 kHz], last_pat_ts) +
 *     write/alloc callbacks + es_info_buf[4095] scratch.
 *   TsMuxProgram (4448 B): PMT section + pmt_version/changed/interval +
 *     pgm_number, pmt_pid, pcr_stream, streams GArray, TWC dpi_pids +
 *     dpi_out_pid_adjustment (TWC DPI extension).
 *   TsMuxSection (4400 B): TsMuxPacketInfo + data[4096].
 *   TsMuxPacketInfo (304 B): pid, flags (1=has adaptation, 2/4=scrambling
 *     ctrl bits, 8=OPCR, 0x10=PCR, 0x20=OPCR req, 0x40=splice, 0x80=ext),
 *     packet_start_unit_indicator, packet_count, stream_avail, pcr, opcr,
 *     splice_countdown, private_data[256].
 *   TsMuxStream (456 B): PES state (pts/dts/last_*, pes sizes, buffers),
 *     stream_type, PCR ref, audio metadata (sampling/channels/bitrate/
 *     surround/bsmod/ISO-639).
 *
 * Time bases: pcr field is 27 MHz ticks written as 90 kHz + 27 MHz extension
 * (pcr/300, pcr%300); PAT/PMT intervals are in 90 kHz (pat_interval default
 * 18000 = 200 ms; the 11111 factor scales to ns).
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/mpegtsmux/tsmux/tsmux.c
 * Refined from: decomp_raw/hd/tsmux.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <string.h>  /* memcpy */
#include <glib.h>    /* glib (GList/GArray/g_slice_*) */
#include <gst/gst.h> /* gst_debug_log / GstDebugCategory */
#include "tsmux.h"   /* reconstructed companion header (TsMux types) */

/* MPEG-2 CRC-32 table used for PAT/PMT sections (init 0xFFFFFFFF, no final
 * xor; update crc = (crc << 8) ^ crc_tab_0[(crc >> 24) ^ *p]).
 * INFERRED declaration: table contents live in .rdata. */
static const guint32 crc_tab_0[256];
static GstDebugCategory *mpegtsmux_debug;

gboolean tsmux_write_ts_header(guint8 *buf, TsMuxPacketInfo *pi, guint *payload_len_out, unsigned int a4, guint *payload_offset_out);
gboolean tsmux_write_section(TsMux *mux, TsMuxSection *section, unsigned int a3);
TsMux *tsmux_new(void);
void tsmux_set_write_func(TsMux *mux, TsMuxWriteFunc func, void *user_data);
void tsmux_set_alloc_func(TsMux *mux, TsMuxAllocFunc func, void *user_data);
void tsmux_set_pat_interval(TsMux *mux, guint freq);
guint tsmux_get_pat_interval(TsMux *mux);
void tsmux_free(TsMux *mux);
TsMuxProgram *tsmux_program_new(TsMux *mux);
void tsmux_set_pmt_interval(TsMuxProgram *program, guint freq);
guint tsmux_get_pmt_interval(TsMuxProgram *program);
void tsmux_program_add_stream(TsMuxProgram *program, TsMuxStream *stream);
void tsmux_program_set_pcr_stream(TsMuxProgram *program, TsMuxStream *stream);
guint16 tsmux_get_new_pid(TsMux *mux);
TsMuxStream *tsmux_create_stream(TsMux *mux, TsMuxStreamType stream_type, guint16 pid);
TsMuxStream *tsmux_find_stream(TsMux *mux, guint16 pid);
gboolean tsmux_write_stream_packet(TsMux *mux, TsMuxStream *stream, long long time_ns, gboolean psi_only);
void tsmux_program_free(TsMuxProgram *program);
''',
summary={
 "tsmux_write_ts_header": "Emit one 188-byte TS header (+ adaptation field) for pi: sync 0x47, pid/PUSI/continuity counter, then the adaptation field built from pi->flags (PCR/OPCR/splice countdown/private data/stuffing to the required length); returns payload offset/len and asserts payload_len <= stream_avail.",
 "tsmux_write_section": "Packetize one PSI section (PAT/PMT) across TS packets: pointer_field 0 on the PUSI packet, per-packet payloads via tsmux_write_ts_header, buffers from mux->alloc_func, results to mux->write_func.",
 "tsmux_new": "Allocate a TsMux (g_slice_alloc0) with defaults: transport_id 1, next_pgm_no 1, next_pmt_pid 16, next_stream_pid 64, pat_changed, last_pat_ts = -1, pat_interval 18000 (200 ms @ 90 kHz).",
 "tsmux_set_write_func": "Install the output callback (+ user_data); g_return_if_fail(mux != NULL).",
 "tsmux_set_alloc_func": "Install the output-buffer allocator callback (+ user_data).",
 "tsmux_set_pat_interval": "Set the PAT repeat interval (90 kHz ticks).",
 "tsmux_get_pat_interval": "Get the PAT repeat interval.",
 "tsmux_free": "Free all programs (tsmux_program_free inline), streams (tsmux_stream_free) and the mux itself (g_slice_free1 8560).",
 "tsmux_program_new": "Allocate a program (g_slice_alloc0 4448): pmt_changed, pmt_interval 18000, hand out pgm_number/pmt_pid from the mux allocators, create the streams GArray, prepend to mux->programs, mark PAT dirty.  NULL when 253 programs exist.",
 "tsmux_set_pmt_interval": "Set the PMT repeat interval (90 kHz ticks).",
 "tsmux_get_pmt_interval": "Get the PMT repeat interval.",
 "tsmux_program_add_stream": "Append the stream to the program's GArray and mark the PMT dirty.",
 "tsmux_program_set_pcr_stream": "Point the program's PCR source at a stream (ref/unref the old/new via tsmux_stream_pcr_ref/unref), mark the PMT dirty.",
 "tsmux_get_new_pid": "Allocate the next free stream PID (scan mux->streams for collisions, bump next_stream_pid).",
 "tsmux_create_stream": "Create a TsMuxStream (tsmux_stream_new) at an explicit pid (0xFFFF = auto-allocate; pid & 0x1FFF masked) and prepend it to mux->streams; NULL if the pid is taken.",
 "tsmux_find_stream": "Look up a stream by pid.",
 "tsmux_write_stream_packet": "The per-packet workhorse: for the PCR stream write PAT (tsmux_write_pat, every pat_interval with \"PAT gap\" warnings) and each dirty/due PMT (tsmux_write_pmt with ES info + TWC DPI pids + CRC), then PES packetize the stream (tsmux_stream_at_pes_start/initialize_pes_packet/bytes_avail/get_data) with PCR insertion every ~33 ms (gaps > 55 ms logged) using pcr = 27 * (ts + 3600 s) / 1000.  psi_only writes PCR-only packets.",
 "tsmux_program_free": "Free a program's stream GArray and the 4448-byte object.",
},
renames=[],
notes={
 "tsmux_write_ts_header": [
   "/* NOTE: adaptation_field_flags (buf[5]) bits - 0x10 PCR, 0x08 OPCR,",
   " * 0x04 splice_countdown, 0x02 private_data, 0x80 extension (logged as",
   " * \"FIXME: write Adaptation extension\" and emitted as 1,0).  The v35..v42",
   " * locals track per-field byte offsets when PCR/OPCR are both present. */",
 ],
 "tsmux_write_stream_packet": [
   "/* NOTE: PAT/PMT bodies are written into mux->pat / program->pmt at raw",
   " * byte offsets (data[0..]: table_id 0x00/0x02, section_length |0xB000,",
   " * version |0xC1 ... then MPEG CRC via crc_tab_0).  The program/section",
   " * accesses below use Hex-Rays dword puns on TsMuxProgram. */",
 ],
})

# ---------------------------------------------------------------------------
SPECS["TwcVideoMixer"] = dict(
header='''/* ===========================================================================
 * TwcVideoMixer.c - "twcvideomixer" / "Video mixer 2": TWC-enhanced fork of
 *              the gst-plugins-bad videomixer2 element (TWC IntelliStar 2 HD
 *              I2 Pipeline, I2jGstLib).  Composites N request "sink_%u" pads
 *              (TwcVideoMixerPad: xpos/ypos/zorder/alpha) onto one "src"
 *              stream over a selectable background (checker/black/white/
 *              transparent), using per-format blend/overlay/fill function
 *              tables from TwcVideoMixerBlend.c and a GstCollectPads-based
 *              frame pump with QoS accounting.
 *
 * ELEMENT INVENTORY (from gst_videomixer2_class_intern_init / install)
 *   Element name : "twcvideomixer" (gst_element_register, rank 128; also
 *                  gst_plugin_register_static "twcvideomixer" v0.0.1, LGPL,
 *                  "Twc", http://weather.com/, description
 *                  "VideoMixer w/twc enhancements"; the failure message
 *                  reads "Failed to install AudioMixer\\n" - kept faithful)
 *   GType name   : "TwcVideoMixer" (parent gst_element_get_type(); class
 *                  248 B / instance 592 B) + GstChildProxy interface
 *                  (children = the request pads).
 *   Pad GType    : "TwcVideoMixerPad" (parent gst_pad_get_type(); class
 *                  116 B / instance 448 B)
 *   Klass        : "Filter/Editor/Video"
 *   Description  : "Mix multiple video streams"
 *   Properties (element):
 *     1 "debug-str"  string, default "", G_PARAM_WRITABLE ("debug command":
 *                    "dump" prints "Video mixer:\\n", "dp %d %d" arms the
 *                    pixel-probe dump at (dp_x, dp_y))
 *     2 "background" enum "TwcVideoMixer2Background" { CHECKER=0, BLACK=1,
 *                    WHITE=2, TRANSPARENT=3 }, default CHECKER (set in init),
 *                    G_PARAM_READWRITE
 *     3 "log-perf"   uint [0..G_MAXUINT], default 0, G_PARAM_READWRITE
 *   Properties (request pad):
 *     1 "zorder" uint [0..10000], default 0   (re-sorts mix->sinkpads)
 *     2 "xpos"   int [G_MININT..G_MAXINT], default 0
 *     3 "ypos"   int [G_MININT..G_MAXINT], default 0
 *     4 "alpha"  double [0.0..1.0], default 1.0
 *   Pads         : static "src" (src_factory_3); request "sink_%u"
 *                  (sink_factory_4).
 *   Debug class  : "twcvideomixer" ("video mixer")
 *
 * Pump: gst_videomixer2_collected (GstCollectPads collected callback) picks
 * the output frame span from the queued per-pad buffers, calls
 * gst_videomixer2_blend_buffers (background fill, then blend/overlay each
 * input at xpos/ypos with its alpha; pad 0 at 0,0 with matching geometry is
 * memcpy'd as the base), and pushes the result.  QoS state (proportion,
 * earliest_time, qos_processed/qos_dropped) comes from the src QoS event.
 *
 * Key data structures (DWARF, include_raw/types_twc.h:1073-1131)
 *   TwcVideoMixer (592 B) / TwcVideoMixerPad (448 B) /
 *   GstVideoMixer2Collect (176 B, .c:144): collect data + mixpad + queued/
 *     buffer + start_time/end_time.  Blend/fill vtables from
 *     ../I2jGstLib/TwcVideoMixerBlend.h (BlendFunction etc.).
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcVideoMixer.c / TwcVideoMixer.h
 * Refined from: decomp_raw/hd/TwcVideoMixer.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <stdio.h>   /* sscanf */
#include <string.h>  /* memcpy/memset/strcmp/strlen */
#include <glib.h>    /* GObject/glib */
#include <gst/gst.h> /* GStreamer-1.0 */
#include <gst/video/video.h>
#include "TwcVideoMixer.h" /* reconstructed companion header (types) */

static gpointer parent_class_14;        /* raw name (mixer parent class) */
static gpointer gst_videomixer2_pad_parent_class;
static GType twc_video_mixer_type_id;     /* raw: g_define_type_id__volatile_17348 */
static GType twc_video_mixer_pad_type_id; /* raw: g_define_type_id__volatile_17170 */
static GType background_enum_type;        /* raw: video_mixer_background_type_17335 */
static GEnumValue *background_enum_values; /* raw: video_mixer_background_17336 (.rdata) */
static GstDebugCategory *gst_videomixer2_debug;
static GstStaticPadTemplate src_factory_3;
static GstStaticPadTemplate sink_factory_4;

int pad_zorder_compare(const TwcVideoMixerPad *pad1, const TwcVideoMixerPad *pad2);
void gst_videomixer2_pad_init(TwcVideoMixerPad *mixerpad);
void gst_videomixer2_child_proxy_init(gpointer g_iface, gpointer iface_data);
GstFlowReturn gst_videomixer2_blend_buffers(TwcVideoMixer *mix, GstClockTime output_start_time, GstClockTime output_end_time, GstBuffer **outbuf);
gboolean gst_videomixer2_push_sink_event(TwcVideoMixer *mix, GstEvent *event);
gboolean forward_event_func(GValue *item, GValue *ret, GstEvent *event); /* body forward_event_func_0 */
void gst_videomixer2_pad_class_intern_init(gpointer klass);
void gst_videomixer2_collect_free(GstCollectData *data);
void gst_videomixer2_reset_qos(TwcVideoMixer *mix);
void gst_videomixer2_reset(TwcVideoMixer *mix);
void gst_videomixer2_init(TwcVideoMixer *mix);
GstFlowReturn gst_videomixer2_sink_clip(GstCollectPads *pads, GstCollectData *data, GstBuffer *buf, GstBuffer **outbuf, TwcVideoMixer *mix);
gboolean gst_videomixer2_sink_query(GstCollectPads *pads, GstCollectData *cdata, GstQuery *query, TwcVideoMixer *mix);
void gst_videomixer2_class_intern_init(gpointer klass);
void gst_videomixer2_pad_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec);
void gst_videomixer2_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec);
void gst_videomixer2_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec);
void gst_videomixer2_finalize(GObject *o);
gboolean plugin_init(GstPlugin *plugin); /* body plugin_init_4 */
guint gst_videomixer2_child_proxy_get_children_count(GstChildProxy *child_proxy);
GObject *gst_videomixer2_child_proxy_get_child_by_index(GstChildProxy *child_proxy, guint index);
gboolean gst_videomixer2_src_query(GstPad *pad, GstObject *parent, GstQuery *query);
GstStateChangeReturn gst_videomixer2_change_state(GstElement *element, GstStateChange transition);
GstPad *gst_videomixer2_request_new_pad(GstElement *element, GstPadTemplate *templ, const gchar *req_name, const GstCaps *caps);
void gst_videomixer2_pad_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec);
GstFlowReturn gst_videomixer2_collected(GstCollectPads *pads, TwcVideoMixer *mix);
gboolean gst_videomixer2_update_src_caps(TwcVideoMixer *mix);
gboolean gst_videomixer2_sink_event(GstCollectPads *pads, GstCollectData *cdata, GstEvent *event, TwcVideoMixer *mix);
gboolean gst_videomixer2_src_event(GstPad *pad, GstObject *parent, GstEvent *event);
GType gst_videomixer2_pad_get_type(void);
GType gst_videomixer2_get_type(void);
void gst_videomixer2_release_pad(GstElement *element, GstPad *pad);
void twc_video_mixer_install(void);
''',
summary={
 "pad_zorder_compare": "GCompareFunc over two pads' zorder (used to keep mix->sinkpads back-to-front).",
 "gst_videomixer2_pad_init": "Request-pad defaults: zorder 0, xpos 0, ypos 0, alpha 1.0.",
 "gst_videomixer2_child_proxy_init": "GstChildProxy interface init: get_child_by_index + get_children_count vfuncs (children = request pads).",
 "gst_videomixer2_blend_buffers": "Compose one output frame: take a buffer from \"...Pool\"/bufferPool, stamp pts/duration, fill the background (black 16/128/128, white 240/128/128, checker, or transparent -> overlay blend), then blend each queued input at xpos/ypos/alpha (pad 0 at 0,0 full-size is memcpy'd as base; dp_queued arms the yuva pixel-probe \"vm: x=%d, y=%d ...\" dump).",
 "gst_videomixer2_push_sink_event": "Forward an event to all sink pads via gst_iterator_fold(forward_event_func); returns the AND of the per-pad results.",
 "forward_event_func": "Iterator fold step: ref + gst_pad_push_event the event to one sink pad, clear the result GValue on failure.",
 "gst_videomixer2_pad_class_intern_init": "Request-pad class init: set/get_property + install \"zorder\"/\"xpos\"/\"ypos\"/\"alpha\" (flags 739 = READWRITE|LAX_VALIDATION|...).",
 "gst_videomixer2_collect_free": "GstCollectPads destroy-notify: drop the collect data's queued buffer.",
 "gst_videomixer2_reset_qos": "Reset QoS accounting: proportion = 0.5, earliest_time = -1, qos_dropped/processed = 0 (logs the \"Updating QoS: ...\" line).",
 "gst_videomixer2_reset": "Full reset: vinfo/segment/ts_offset/nframes, QoS reset, per-pad collect state cleared, newseg_pending = 1, flush_stop_pending = 0.",
 "gst_videomixer2_init": "Instance init: \"src\" pad (query/event funcs), GstCollectPads with collected/sink_event/sink_query/sink_clip hooks, background CHECKER, lock + setcaps_lock mutexes, reset.",
 "gst_videomixer2_sink_clip": "CollectPads clip function: require timestamps (\"Timestamped buffers required!\"), synthesize missing duration from the pad framerate, convert to running time (rate scaling when |rate| != 1), drop buffers before the pad's segment position (late-drop QoS path).",
 "gst_videomixer2_sink_query": "Per-pad CAPS/ACCEPT_CAPS: answer from the srcpad's current (or template) caps with \"width\" relaxed to the 1..G_MAXINT range, intersected with the filter for ACCEPT_CAPS.",
 "gst_videomixer2_class_intern_init": "Element class init: finalize/set/get_property, \"debug-str\"/\"background\"/\"log-perf\" properties, request_new_pad/release_pad/change_state vfuncs, pad templates, metadata, and ref of the pad GType.",
 "gst_videomixer2_pad_get_property": "Request-pad getter: xpos (+416), ypos (+420), zorder (+424, uint), alpha (+432, double).",
 "gst_videomixer2_set_property": "Element setter: \"background\" (+344), \"log-perf\" (+348), \"debug-str\" command parser (\"dump\", \"dp %d %d\" => dp_x/dp_y/dp_queued).",
 "gst_videomixer2_get_property": "Element getter: \"background\" and \"log-perf\".",
 "gst_videomixer2_finalize": "Finalize: unref collect (+208), clear both mutexes, chain up GObject finalize.",
 "plugin_init": "Plugin init: create the \"twcvideomixer\" debug category and register the \"twcvideomixer\" element (rank 128).",
 "gst_videomixer2_child_proxy_get_children_count": "GstChildProxy: numpads (+216) under the element lock.",
 "gst_videomixer2_child_proxy_get_child_by_index": "GstChildProxy: g_slist_nth_data on sinkpads, ref'd (NULL past the end).",
 "gst_videomixer2_src_query": "Src pad queries: DURATION = max over sink peer durations, POSITION = segment position as stream time, LATENCY = aggregate of per-pad peer latency queries (max min-latin, min max-latin... kept as computed), CAPS = relaxed src caps (width range; framerate 0/1 when +284 set).",
 "gst_videomixer2_change_state": "State change: start collectpads on READY->PAUSED, stop + reset on PAUSED->READY, chain up otherwise.",
 "gst_videomixer2_request_new_pad": "Request a \"sink_%u\" pad (name honored/allocated via next_sinkpad at +220): g_object_new the TwcVideoMixerPad, defaults xpos/ypos 0 / zorder 0 / alpha 1.0, add to collectpads (176-byte collect data + gst_videomixer2_collect_free), append to sinkpads, child-proxy child_added.",
 "gst_videomixer2_pad_set_property": "Request-pad setter: xpos/ypos/alpha stored (+416/+420/+432); \"zorder\" (+424) re-sorts mix->sinkpads under the element lock.",
 "gst_videomixer2_collected": "The frame pump: flush-stop/newsegment housekeeping, choose the output time span from the queued per-pad buffers (QoS early-drop against earliest_time), acquire + blend via gst_videomixer2_blend_buffers, push the output buffer, and every log_perf frames log the mix timing.",
 "gst_videomixer2_update_src_caps": "Negotiate the output format from the sink pads' common caps (largest geometry wins; see raw for the per-pad iteration) and push/fix the srcpad caps + update mix->info.",
 "gst_videomixer2_sink_event": "CollectPads sink event: CAPS -> per-pad GstVideoInfo + gst_videomixer2_update_src_caps, SEGMENT handling (newseg_pending/flush_stop_pending), FLUSH_STOP, EOS per pad.",
 "gst_videomixer2_src_event": "Src event: QoS handling (proportion/earliest_time update with the \"Updating QoS: ...\" logging math), SEEK forwarded to all sink pads, FLUSH_START/STOP bookkeeping.",
 "gst_videomixer2_pad_get_type": "G_DEFINE_TYPE getter: register \"TwcVideoMixerPad\" (class 116 B / instance 448 B) once.",
 "gst_videomixer2_get_type": "G_DEFINE_TYPE getter: register \"TwcVideoMixer\" + GstChildProxy interface (class 248 B / instance 592 B) once.",
 "gst_videomixer2_release_pad": "Release a request pad: remove from collectpads + sinkpads (zorder-sorted list) + element, child-proxy child_removed, unref.",
 "twc_video_mixer_install": "gst_plugin_register_static(\"twcvideomixer\", 0.0.1, LGPL, Twc, weather.com); \"Failed to install AudioMixer\\n\" on failure (string kept faithful - it is the AudioMixer text in the binary).",
},
renames=[
 ("g_define_type_id__volatile_17348", "twc_video_mixer_type_id"),
 ("g_define_type_id__volatile_17170", "twc_video_mixer_pad_type_id"),
 ("video_mixer_background_type_17335", "background_enum_type"),
 ("video_mixer_background_17336", "background_enum_values"),
 ("plugin_init_4", "plugin_init"),
 ("forward_event_func_0", "forward_event_func"),
],
notes={
 "gst_videomixer2_blend_buffers": [
   "/* NOTE (Hex-Rays): the blend call passes pad->alpha as a COERCE'd double",
   " * in two dwords; pix/pix_0 are the mapped frame row pointers (GstVideoFrame",
   " * at outframe/frame, with v39/v40 = out and v43/v44 = in geometry). */",
 ],
 "gst_videomixer2_request_new_pad": [
   "/* NOTE (Hex-Rays): g_object_new() shows only its \"name\" vararg; the pad",
   " * field init below reaches the TwcVideoMixerPad tail through a TwcBarAvBin",
   " * pun (xpos/ypos/zorder/alpha at +416..+432). */",
 ],
})
