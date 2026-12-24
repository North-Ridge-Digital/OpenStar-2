/* TwcQueue.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../I2jGstLib/TwcQueue.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * "twcqueue" -- TWC's fork of the GStreamer `queue` element (gst-plugins-base
 * queue.c lineage; original author line kept in the element metadata: "Erik
 * Walthinsen <omega@cse.ogi.edu>").  Threaded data queue between two pads with
 * buffer/byte/time thresholds, leaky modes and level signals, plus TWC
 * additions: "repeat-last-buffer" (never run dry: re-push the last buffer),
 * "min-delay-time" (hold each buffer until its PTS is that old relative to the
 * pipeline clock), a "pushing" signal and per-repeat debug counters.
 *
 * GStreamer contract (from gst_queue_class_intern_init):
 *   Element: GType "TwcQueue" (GstElement subclass, class 264 B, instance 640 B),
 *            registered as "twcqueue", rank 128 (GST_RANK_SECONDARY) via
 *            plugin_init / twc_queue_install (gst_plugin_register_static,
 *            plugin "twcqueue" v0.0.1, "GstQueue w/twc enhancements", LGPL,
 *            source "Twc", package "http://weather.com/", origin "origin").
 *   Pads   : static templates sinktemplate_1 ("sink") and srctemplate_1 ("src"),
 *            both ALWAYS presence (caps table not recovered from .rdata --
 *            [INFERRED] ANY caps as in upstream queue).
 *            Sink vfuncs: chain=gst_queue_chain, activatemode, event, query.
 *            Src  vfuncs: activatemode, event, query (data flows via the
 *            gst_queue_loop task started on the src pad).
 *   SIGNALS (G_SIGNAL_RUN_FIRST, void->void, class offset in parens):
 *     "underrun" (248), "running" (252), "overrun" (256), "pushing" (260).
 *   PROPERTIES (prop_id, name, nick, blurb, type, default, flags;
 *   225 = READABLE|STATIC_STRINGS, 227 = READWRITE|STATIC_STRINGS):
 *     1  current-level-buffers  "Current level (buffers)"
 *        "Current number of buffers in the queue"                  uint, 0, 225
 *     2  current-level-bytes    "Current level (kB)"
 *        "Current amount of data in the queue (bytes)"             uint, 0, 225
 *     3  current-level-time     "Current level (ns)"
 *        "Current amount of data in the queue (in ns)"            uint64, 0, 225
 *     4  max-size-buffers       "Max. size (buffers)"
 *        "Max. number of buffers in the queue (0=disable)"         uint, 200, 227
 *     5  max-size-bytes         "Max. size (kB)"
 *        "Max. amount of data in the queue (bytes, 0=disable)"     uint, 10485760, 227
 *     6  max-size-time          "Max. size (ns)"
 *        "Max. amount of data in the queue (in ns, 0=disable)"    uint64, 1000000000, 227
 *     7  min-threshold-buffers  "Min. threshold (buffers)"
 *        "Min. number of buffers in the queue to allow reading (0=disable)" uint, 0, 227
 *     8  min-threshold-bytes    "Min. threshold (kB)"
 *        "Min. amount of data in the queue to allow reading (bytes, 0=disable)" uint, 0, 227
 *     9  min-threshold-time     "Min. threshold (ns)"
 *        "Min. amount of data in the queue to allow reading (in ns, 0=disable)" uint64, 0, 227
 *     10 leaky                  "Leaky" "Where the queue leaks, if at all"
 *        enum TwcQueueLeaky (registered as "TwcQueueLeaky"), 0, 227
 *     11 silent                 "Silent" "Don't emit queue signals"  boolean, FALSE, 227
 *     12 repeat-last-buffer     "Repeat Last Buffer"
 *        "Never run dry, repeat last buffer"                boolean, FALSE, 227
 *     13 min-delay-time         "Min. Delay Time (ns)"
 *        "Delay buffers this long from current time"        uint64, 1000000000, 227
 *
 * KEY STRUCTURES: TwcQueue (DWARF _GstQueue, TwcQueue.h:51/95, size 640),
 * TwcQueueClass (_GstQueueClass, TwcQueue.h:54/158, size 264), GstQueueArray
 * (TwcQueueArray.h:27/29, size 20), GstQueueSize (TwcQueue.h:52/78, size 16).
 */
#ifndef TWC_QUEUE_H
#define TWC_QUEUE_H

#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif

/* Leaky modes -- ../I2jGstLib/TwcQueue.h:53 (DWARF enum _GstQueueLeaky;
 * registered with g_enum_register_static("TwcQueueLeaky", ...) -- the
 * GEnumValue table queue_leaky_45155 is .rdata, contents NOT RECOVERED). */
#ifndef TWCTYPE_TwcQueueLeaky_DEFINED
#define TWCTYPE_TwcQueueLeaky_DEFINED
typedef enum _GstQueueLeaky TwcQueueLeaky;
#endif /* TWCTYPE_TwcQueueLeaky_DEFINED */

/* GstQueueSize -- ../I2jGstLib/TwcQueue.h:52/78 (size 16). */

/* GstQueueArray -- the real reconstructed header owns this struct. */
#include "TwcQueueArray.h"


/* TwcQueue -- ../I2jGstLib/TwcQueue.h:51/95 (size 640). */

/* TwcQueueClass -- ../I2jGstLib/TwcQueue.h:54/158 (size 264).  The four signal
 * class offsets (248/252/256/260) double as the default vfunc slots. */

#define TWC_TYPE_QUEUE (gst_queue_get_type())

GType     gst_queue_get_type(void);
gboolean  plugin_init_5(GstPlugin *plugin);   /* registers "twcqueue" */
void      twc_queue_install(void);            /* gst_plugin_register_static */

#ifdef __cplusplus
}
#endif
#endif /* TWC_QUEUE_H */
