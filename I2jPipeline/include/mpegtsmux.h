/* mpegtsmux.h -- reconstructed from DWARF (original:
 * ../I2jGstLib/mpegtsmux/mpegtsmux.h, decl lines 128..281).
 *
 * Purpose: "twcmpegtsmux" -- TWC's enhanced fork of the Fluendo/GStreamer
 * MPEG-TS muxer element (GstElement subclass, GstCollectPads driven).
 * Multiplexes video/audio/DPI elementary streams into a 188-byte-packet
 * MPEG transport stream with heavy TWC additions:
 *   - VBV/PES-history based scheduling (MpegTsPesHist ring of 64 per pad,
 *     mpegtsmux_pesh_age marks late PESes),
 *   - CBR shaping with per-stream tx_interval/tx_credit bursting
 *     (max_aud_burst / max_vid_burst, mpegtsmux_set_bps),
 *   - SCTE-35 DPI splice_insert passthrough ("twc/dpi" caps, dual-PID DPI
 *     when downconverting: do_dual_dpi),
 *   - picture-header timestamp repair for the video stream (fixtimestamps),
 *   - closed-caption injection from the master TwcCcQueue (T35 "GA94"
 *     user_data patching per frame),
 *   - TwcCcDebug / TwcFrameTestData test hooks and per-PID history tracing.
 *
 * GStreamer contract (element "twcmpegtsmux", rank 256, plugin
 * "twcmpegtsmux", static init plugin_init / install twc_mpegtsmux_install):
 *   metadata : long-name "MPEG Transport Stream Muxer", class "Codec/Muxer",
 *              description "Multiplexes media streams into an MPEG Transport
 *              Stream", author "Fluendo <contact@fluendo.com>" (upstream),
 *   pads     : sink request template `mpegtsmux_sink_factory`  "sink_%d"
 *              (per-PID elementary input),
 *              sink request template `mpegtsmux_dpi_sink_factory` "dpi_%d"
 *              (SCTE-35 / twc-dpi trigger input),
 *              src  static template `mpegtsmux_src_factory` "src"
 *              (video/mpegts, systemstream=true, packetsize=188),
 *   vfuncs   : request_new_pad / release_pad / change_state (GstElement),
 *              set_property / get_property / dispose (GObject); src pad
 *              event/query functions; collectpads collected/event/clip.
 *   properties (prop_id 1..13; flags 227 unless noted):
 *     1 "prog-map"       GstStructure (boxed) -- pad-name -> program map
 *     2 "pat-interval"   uint [1..0xFFFFFFFF], default 18000 (90 kHz ticks)
 *     3 "pmt-interval"   uint [1..0xFFFFFFFF], default 18000
 *     4 "alignment"      int  [-1..INT_MAX], default 7 -- packets per buffer
 *     5 "dpi-pids"       string, default "" (flags 3) -- comma-separated DPI
 *                        PIDs; parsed into TsMuxDpiPids (max 8)
 *     6 "bitrate"        uint [1000000..0xFFFFFFFF], default 5000000
 *                        (recovered from the immediate 0x4C4B40 pushed at
 *                        0x0042170f; IDA rendered it &CcDoCheck[6912])
 *     7 "debug-str"      string, default "" (0x4958B0), flags 2 --
 *                        commands: `dump`, `history <n>`, `trace <hex> <ix>`,
 *                        `ratetrc <pid>`
 *     8 "latency"        uint64, default 500000000 -- element latency (ns)
 *     9 "launch-delay"   uint64, default 1000000000 -- output time offset
 *                        (ticks; logging only)
 *    10 "flush-behind"   boolean, default FALSE -- drop late PES payload
 *    11 "dpi-immediate"  boolean, default FALSE -- force splice_immediate
 *    12 "dpi-duration"   int [0..3600], default 0 -- default avail duration
 *    13 "do-dual-dpi"    boolean, default FALSE -- unique DPI PIDs when
 *                        downconverting
 *
 * Binary traceability: I2JPipeline.exe, CU ../I2jGstLib/mpegtsmux/mpegtsmux.c
 * (36 functions at 0x0042083c..0x00428753).  Structs below are DWARF-exact.
 */
#ifndef MPEGTS_MUX_H
#define MPEGTS_MUX_H

#include <glib.h>
#include <gst/gst.h>
#include <gst/base/gstcollectpads.h>
#include "tsmux/tsmux.h"        /* TsMux, TsMuxProgram, TsMuxStream,
                                 * TsMuxOutBuf, TsMuxDpiPids */
/* COMPAT pre-declaration (cross-group note): see TwcMpegUserData.h --
 * include/TwcCcQueue.h self-references TwcCcQueueSrc before its typedef. */
#include "TwcCcQueue.h"         /* TwcCcQueue, TwcCcQueueConsumer */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* TsMuxDpiPids (tsmux.h:130, 40 B; value member TwcMpegTsMux.dpi_pids +464)
 * comes from the umbrella via tsmux/tsmux.h. */
#include "TwcCcDebug.h"         /* TwcCcDebug */
#include "TwcFrameTestData.h"   /* TwcFrameTestData */

#ifdef __cplusplus
extern "C" {
#endif


/* per-PES history entry (mpegtsmux.h:267, size 32) */

typedef GstBuffer * (*MpegTsPadDataPrepareFunction)(GstBuffer *, MpegTsPadData *,
                                                    TwcMpegTsMux *); /* :132 */

/* per-sink-pad state (mpegtsmux.h:281, size 2376) */



/* --- API (prototype locations = original header decl lines) -------------- */
GType mpegtsmux_get_type(void);
/* as upstream mpegtsmux.h:94-95, for the TWC instance type */
#define GST_TYPE_MPEG_TSMUX  (mpegtsmux_get_type())
#define GST_MPEG_TSMUX(obj)  (G_TYPE_CHECK_INSTANCE_CAST((obj), GST_TYPE_MPEG_TSMUX, TwcMpegTsMux))
void  twc_mpegtsmux_install(void);       /* gst_plugin_register_static glue */
void  TwcMpegTsMux_SetCcq(TwcMpegTsMux *self, TwcCcQueue *masterCcq); /* :221 */

/* Perf-counter accessors used by I2jPcMgr (PerfCounters) */
gboolean       MpegTsMux_PerfReady(TwcMpegTsMux *self);
MpegTsPadData * MpegTsMux_PerfGetVideo(TwcMpegTsMux *mux, int inst);
MpegTsPadData * MpegTsMux_PerfGetAudio(TwcMpegTsMux *mux, int inst);

/* Rate-shaping knobs (file-scope state in mpegtsmux.c) */
void mpegtsmux_set_max_aud_tx_burst(int pkts);
void mpegtsmux_set_max_vid_tx_burst(int pkts);
void mpegtsmux_vid_fixed_overhead(int bps);
void mpegtsmux_vid_variable_overhead(int pct10);
gboolean mpegtsmux_set_bps(TwcMpegTsMux *self, int pid, int bps);

/* Rate math helpers */
int mpegtsmux_AudioAuPerPesForEsRate(int bps);
int mpegtsmux_AudioBpsWithOverhead(int bps);
int mpegtsmux_VideoBpsForTsBps(int bps);
int mpegtsmux_VideoBpsWithOverhead(int bps);

#ifdef __cplusplus
}
#endif
#endif /* MPEGTS_MUX_H */
