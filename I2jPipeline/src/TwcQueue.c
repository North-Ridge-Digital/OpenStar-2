/* TwcQueue.c -- refined source reconstruction
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 * CU     : ../I2jGstLib/TwcQueue.c
 *
 * PURPOSE: the "twcqueue" element -- TWC's fork of the GStreamer queue (see
 * include/TwcQueue.h for the full element/property/signal contract).  A task on
 * the src pad (gst_queue_loop) pops items from an internal ring and pushes them
 * downstream; the sink chain blocks when full (or leaks per the leaky mode).
 * TWC additions over upstream: "repeat-last-buffer" + "min-delay-time" pacing in
 * the push path, a 4th signal ("pushing"), and serialized-query round-tripping
 * (gst_queue_handle_sink_query queues serialized queries and waits for the task
 * to answer them).
 *
 * KEY STRUCTURES: TwcQueue / TwcQueueClass / GstQueueArray (include/TwcQueue.h).
 *
 * GStreamer hook-in: static plugin registration (twc_queue_install ->
 * gst_plugin_register_static "twcqueue"; plugin_init_5 registers the element as
 * "twcqueue", GST_RANK_SECONDARY).  Debug categories "twcqueue" (queue_debug)
 * and "twcqueue_dataflow" (queue_dataflow) created at type registration.
 *
 * TRACEABILITY: raw output decomp_raw/hd/TwcQueue.c; every function keeps its IDA
 * address.  DECOMPILE NOTES:
 *  - The raw renders the queue through Hex-Rays' bogus GstObject stride
 *    arithmetic (parent[N].field).  All accesses were mapped to TwcQueue fields
 *    (the "signal ADD/DEL" log argument lists pin the mapping exactly); the
 *    bodies below use the real field names.  [mapping table kept in comments]
 *  - The repeated "(%s:%s) signal ADD/DEL/...: %u of %u-%u buffers, ..." log
 *    blocks (upstream's GST_QUEUE_SIGNAL_ADD/DEL macros) are factored into
 *    queue_log_levels() [INFERRED factoring]; format string and event labels
 *    kept verbatim.
 *  - Inlined originals named in the log headers ("apply_buffer", "apply_segment",
 *    "gst_queue_locked_enqueue_buffer", "gst_queue_locked_enqueue_event",
 *    "gst_queue_push_one") are kept as comments/statics where useful.
 *  - .rdata recovered: queue_leaky_45155 (GEnumValue table for "TwcQueueLeaky",
 *    0x4A2F20), sinktemplate_1/srctemplate_1 (0x48DCA0/0x48DCE0, caps "ANY").
 */

#include <string.h>
#include <windows.h>    /* Sleep() in the min-delay-time push path (kernel32) */
#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>
#include "TwcQueue.h"

/* ---- externals (glib/gstreamer internals & TwcQueueArray.h) ------------- */
/* _gst_buffer_type / _gst_buffer_list_type / _gst_event_type (GST_IS_BUFFER &
 * co.) are the SDK's exported GType variables (gstbuffer.h etc.); IDA showed
 * them with the i386 underscore decoration as __gst_*_type. */
/* gst_queue_array_* come from the real TwcQueueArray.h (via TwcQueue.h). */
void gst_event_copy_segment(GstEvent *event, GstSegment *segment);

/* ---- file-scope state (DWARF statics) ---------------------------------- */
static GstDebugCategory *queue_debug;
static GstDebugCategory *queue_dataflow;
static guint queue_leaky_type_45154;        /* registered GType for TwcQueueLeaky */
static const GEnumValue queue_leaky_45155[4] = {   /* .rdata 0x4A2F20 (DWARF static queue_leaky) */
    { GST_QUEUE_NO_LEAK,         "Not Leaky",                         "no" },
    { GST_QUEUE_LEAK_UPSTREAM,   "Leaky on upstream (new buffers)",   "upstream" },
    { GST_QUEUE_LEAK_DOWNSTREAM, "Leaky on downstream (old buffers)", "downstream" },
    { 0, NULL, NULL },
};
/* .rdata 0x48DCA0 / 0x48DCE0: "sink"/"src", ALWAYS, caps string "ANY" (0x4A2CC2) */
static GstStaticPadTemplate sinktemplate_1 = GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS, GST_STATIC_CAPS_ANY);
static GstStaticPadTemplate srctemplate_1 = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS, GST_STATIC_CAPS_ANY);
static guint gst_queue_signals[4];          /* underrun/running/overrun/pushing */
static gpointer parent_class_15;
static gsize g_define_type_id__volatile_45094;

/* forward decls */
static void gst_queue_init(TwcQueue *queue);
static void gst_queue_class_intern_init(gpointer klass);
static void gst_queue_finalize(GObject *object);
static void gst_queue_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec);
static void gst_queue_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec);
static GstFlowReturn gst_queue_chain(GstPad *pad, GstObject *parent, GstBuffer *buffer);
static void gst_queue_loop(GstPad *pad);
static gboolean gst_queue_handle_sink_event(GstPad *pad, GstObject *parent, GstEvent *event);
static gboolean gst_queue_handle_sink_query(GstPad *pad, GstObject *parent, GstQuery *query);
static gboolean gst_queue_handle_src_event(GstPad *pad, GstObject *parent, GstEvent *event);
static gboolean gst_queue_handle_src_query(GstPad *pad, GstObject *parent, GstQuery *query);
static gboolean gst_queue_sink_activate_mode(GstPad *pad, GstObject *parent, GstPadMode mode, gboolean active);
static gboolean gst_queue_src_activate_mode(GstPad *pad, GstObject *parent, GstPadMode mode, gboolean active);
static void gst_queue_locked_flush(TwcQueue *queue);
static GstMiniObject *gst_queue_locked_dequeue(TwcQueue *queue);
static void gst_queue_leak_downstream(TwcQueue *queue, GstPad *pad, GstObject *parent, GstBuffer *buffer);
static void queue_capacity_change(TwcQueue *queue);
static void update_time_level(TwcQueue *queue);

/* ---------------------------------------------------------------------------
 * Level-logging helpers (factored from the GST_QUEUE_SIGNAL_* macro expansions).
 * ------------------------------------------------------------------------ */

/* Verbatim 12-argument level line used throughout the dataflow category. */
#define QUEUE_LEVELS_FMT \
    "(%s:%s) %s: %u of %u-%u buffers, %u of %u-%u bytes, %I64u of %I64u-%I64u ns, %u items"

/* The (%s:%s) pair is (parent name, pad name) with the NULL sentinels the raw
 * shows ("(NULL)" / "''"). */
static void queue_log_levels(TwcQueue *queue, GstPad *pad,
                             const char *func, int line, const char *event)
{
    const char *padName = "''", *parentName = "''";

    if (pad != NULL) {
        padName = (pad->object.name != NULL) ? pad->object.name : "(NULL)";
        if (pad->object.parent != NULL)
            parentName = (pad->object.parent->name != NULL) ? pad->object.parent->name : "(NULL)";
        else
            parentName = "''";
    }
    gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c", func, line, queue,
                  QUEUE_LEVELS_FMT,
                  parentName, padName, event,
                  queue->cur_level.buffers, queue->min_threshold.buffers, queue->max_size.buffers,
                  queue->cur_level.bytes, queue->min_threshold.bytes, queue->max_size.bytes,
                  queue->cur_level.time, queue->min_threshold.time, queue->max_size.time,
                  queue->queue.length);
}

/* Cond-signal helpers matching the raw's guarded signal sites. */
static void queue_signal_add(TwcQueue *queue, GstPad *pad, const char *func, int line)
{
    if (queue->waiting_add != 0) {
        queue_log_levels(queue, pad, func, line, "signal ADD");
        g_cond_signal(&queue->item_add);
    }
}
static void queue_signal_del(TwcQueue *queue, GstPad *pad, const char *func, int line)
{
    if (queue->waiting_del != 0) {
        queue_log_levels(queue, pad, func, line, "signal DEL");
        g_cond_signal(&queue->item_del);
    }
}

/* TRUE when the queue is below all three max thresholds (raw full-check). */
static gboolean queue_not_full(TwcQueue *queue)
{
    return (queue->max_size.buffers == 0 || queue->max_size.buffers > queue->cur_level.buffers)
        && (queue->max_size.bytes == 0 || queue->max_size.bytes > queue->cur_level.bytes)
        && (queue->max_size.time == 0 || queue->max_size.time > queue->cur_level.time);
}

/* apply_segment (original static, TwcQueue.c:527ff): copy the event's segment
 * into `segment`, force GST_FORMAT_TIME when needed and mark the side tainted. */
static void apply_segment(TwcQueue *queue, GstEvent *event, GstSegment *segment, gboolean *tainted)
{
    gst_event_copy_segment(event, segment);
    if (segment->format != GST_FORMAT_TIME) {
        segment->format = GST_FORMAT_TIME;
        segment->start = 0;
        segment->stop = (guint64)-1;
        segment->time = 0;
    }
    *tainted = TRUE;
    if (GST_LEVEL_DEBUG <= _gst_debug_min)
        gst_debug_log(queue_debug, 5, "../I2jGstLib/TwcQueue.c", "apply_segment", 535,
                      queue, "configured SEGMENT %p", segment);
    update_time_level(queue);
}

/* apply_buffer (original static, TwcQueue.c:553ff): advance `segment`'s
 * position to the buffer end (PTS + duration), with the raw's fallbacks
 * (no PTS => leave position; no duration => position = PTS). */
static void apply_buffer(TwcQueue *queue, GstBuffer *buffer, GstSegment *segment, gboolean *tainted)
{
    guint64 position = GST_BUFFER_PTS(buffer);
    guint64 dur = GST_BUFFER_DURATION(buffer);

    if (!GST_BUFFER_PTS_IS_VALID(buffer))
        position = segment->position;
    if (GST_BUFFER_DURATION_IS_VALID(buffer))
        position += dur;
    if (GST_LEVEL_LOG <= _gst_debug_min) {
        if (position == (guint64)-1)
            gst_debug_log(queue_debug, 6, "../I2jGstLib/TwcQueue.c", "apply_buffer", 561,
                          queue, "position updated to %u:%02u:%02u.%09u",
                          99, 99, 99, 999999999);
        else
            gst_debug_log(queue_debug, 6, "../I2jGstLib/TwcQueue.c", "apply_buffer", 561,
                          queue, "position updated to %u:%02u:%02u.%09u",
                          (guint)(position / 3600000000000LL),
                          (guint)(position / 60000000000LL % 60),
                          (guint)(position / 1000000000 % 60),
                          (guint)(position % 1000000000));
    }
    segment->position = position;
    *tainted = TRUE;
    update_time_level(queue);
}

/* ===========================================================================
 * FUNCTION : gst_queue_init
 * ADDRESS  : 0x00453810 .. 0x00453b61   (IDA ea 0x453810)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:399
 * SUMMARY  : instance_init: build the sink/src pads (chain/event/query/activate
 *            vfuncs; raw sets pad->object.flags |= 0x1000 on both), default
 *            limits (200 buffers / 10 MB / 1 s), 300-slot ring, initialized
 *            mutex+conds, sinktime/srctime = -1.
 * ========================================================================= */
static void gst_queue_init(TwcQueue *queue)
{
    queue->sinkpad = gst_pad_new_from_static_template(&sinktemplate_1, "sink");
    gst_pad_set_chain_function_full(queue->sinkpad, gst_queue_chain, NULL, NULL);
    gst_pad_set_activatemode_function_full(queue->sinkpad, gst_queue_sink_activate_mode, NULL, NULL);
    gst_pad_set_event_function_full(queue->sinkpad, gst_queue_handle_sink_event, NULL, NULL);
    gst_pad_set_query_function_full(queue->sinkpad, gst_queue_handle_sink_query, NULL, NULL);
    queue->sinkpad->object.flags |= 0x1000;         /* raw constant; flag bit
                                                     * name not resolved */
    gst_element_add_pad(GST_ELEMENT(queue), queue->sinkpad);

    queue->srcpad = gst_pad_new_from_static_template(&srctemplate_1, "src");
    gst_pad_set_activatemode_function_full(queue->srcpad, gst_queue_src_activate_mode, NULL, NULL);
    gst_pad_set_event_function_full(queue->srcpad, gst_queue_handle_src_event, NULL, NULL);
    gst_pad_set_query_function_full(queue->srcpad, gst_queue_handle_src_query, NULL, NULL);
    queue->srcpad->object.flags |= 0x1000;
    gst_element_add_pad(GST_ELEMENT(queue), queue->srcpad);

    memset(&queue->cur_level, 0, sizeof(queue->cur_level));
    queue->max_size.buffers = 200;
    queue->max_size.bytes = 10485760;
    queue->max_size.time = 1000000000;
    memset(&queue->min_threshold, 0, sizeof(queue->min_threshold));
    memset(&queue->orig_min_threshold, 0, sizeof(queue->orig_min_threshold));
    gst_segment_init(&queue->sink_segment, GST_FORMAT_TIME);
    gst_segment_init(&queue->src_segment, GST_FORMAT_TIME);
    queue->tail_needs_discont = FALSE;
    queue->head_needs_discont = FALSE;
    queue->leaky = GST_QUEUE_NO_LEAK;
    queue->srcresult = GST_FLOW_FLUSHING;
    g_mutex_init(&queue->qlock);
    g_cond_init(&queue->item_add);
    g_cond_init(&queue->item_del);
    gst_queue_array_init(&queue->queue, 0x12C /* 300 slots */);
    queue->sinktime = (GstClockTime)-1;
    queue->srctime = (GstClockTime)-1;
    queue->sink_tainted = TRUE;
    queue->src_tainted = TRUE;
    queue->newseg_applied_to_src = FALSE;
    if (GST_LEVEL_DEBUG <= _gst_debug_min)
        gst_debug_log(queue_debug, 5, "../I2jGstLib/TwcQueue.c", "gst_queue_init", 448,
                      queue, "initialized queue's not_empty & not_full conditions");
}

/* ===========================================================================
 * FUNCTION : update_time_level
 * ADDRESS  : 0x00453b64 .. 0x00453f66   (IDA ea 0x453b64)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:481
 * SUMMARY  : Recompute sinktime/srctime (running time of each segment's
 *            position) when tainted and set cur_level.time = sink - src
 *            (clamped at 0).
 * ========================================================================= */
static void update_time_level(TwcQueue *queue)
{
    GstClockTime sinktime, srctime;

    if (queue->sink_tainted != 0) {
        if (GST_LEVEL_LOG <= _gst_debug_min)
            gst_debug_log(queue_debug, 6, "../I2jGstLib/TwcQueue.c", "update_time_level",
                          486, queue, "update sink time");
        sinktime = gst_segment_to_running_time(&queue->sink_segment, GST_FORMAT_TIME,
                                               queue->sink_segment.position);
        queue->sinktime = sinktime;
        queue->sink_tainted = FALSE;
    } else {
        sinktime = queue->sinktime;
    }
    if (queue->src_tainted != 0) {
        if (GST_LEVEL_LOG <= _gst_debug_min)
            gst_debug_log(queue_debug, 6, "../I2jGstLib/TwcQueue.c", "update_time_level",
                          495, queue, "update src time");
        srctime = gst_segment_to_running_time(&queue->src_segment, GST_FORMAT_TIME,
                                              queue->src_segment.position);
        queue->srctime = srctime;
        queue->src_tainted = FALSE;
    } else {
        srctime = queue->srctime;
    }
    if (GST_LEVEL_LOG <= _gst_debug_min) {
        /* hh:mm:ss.nanos debug print, "99:99:99.999999999" when NONE */
        gst_debug_log(queue_debug, 6, "../I2jGstLib/TwcQueue.c", "update_time_level",
                      504, queue, "sink %u:%02u:%02u.%09u, src %u:%02u:%02u.%09u",
                      (guint)(sinktime / 3600000000000LL),
                      (guint)(sinktime / 60000000000LL % 60),
                      (guint)(sinktime / 1000000000 % 60),
                      (guint)(sinktime % 1000000000),
                      (guint)(srctime / 3600000000000LL),
                      (guint)(srctime / 60000000000LL % 60),
                      (guint)(srctime / 1000000000 % 60),
                      (guint)(srctime % 1000000000));
    }
    queue->cur_level.time = (sinktime >= srctime) ? (guint64)(sinktime - srctime) : 0;
}

/* ===========================================================================
 * FUNCTION : gst_queue_locked_flush
 * ADDRESS  : 0x00453f68 .. 0x00454243   (IDA ea 0x453f68)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:575
 * SUMMARY  : Empty the ring (unrefing everything except queries -- those are
 *            left for their waiting owners... raw drops only non-queries in the
 *            inner loop and re-walks while queries remain; see note), reset
 *            levels/thresholds/segments/taints and wake a waiting consumer.
 * NOTE     : raw loop shape kept: pop; if item is a query the outer loop repeats
 *            (queries are skipped in the inner unref loop).
 * ========================================================================= */
static void gst_queue_locked_flush(TwcQueue *queue)
{
    GstQueueArray *array = &queue->queue;

    while (gst_queue_array_is_empty(array) == 0) {
        for (;;) {
            GstMiniObject *item = gst_queue_array_pop_head(array);
            if (item != NULL && GST_MINI_OBJECT_TYPE(item) == gst_query_get_type())
                continue;                   /* raw 'break' back to outer loop */
            if (item != NULL)
                gst_mini_object_unref(item);
            if (gst_queue_array_is_empty(array) != 0)
                goto drained;
        }
    }
drained:
    memset(&queue->cur_level, 0, sizeof(queue->cur_level));
    queue->min_threshold = queue->orig_min_threshold;
    gst_segment_init(&queue->sink_segment, GST_FORMAT_TIME);
    gst_segment_init(&queue->src_segment, GST_FORMAT_TIME);
    queue->tail_needs_discont = FALSE;
    queue->head_needs_discont = FALSE;
    queue->srctime = (GstClockTime)-1;
    queue->sinktime = (GstClockTime)-1;
    queue->src_tainted = TRUE;
    queue->sink_tainted = TRUE;
    queue_signal_del(queue, queue->srcpad, "gst_queue_locked_flush", 598);
}

/* ===========================================================================
 * FUNCTION : gst_queue_handle_sink_query
 * ADDRESS  : 0x00454244 .. 0x00454b2f   (IDA ea 0x454244)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:804
 * SUMMARY  : SERIALIZED queries (query->type & 4) are queued like data and the
 *            caller blocks until the task has taken them (the task answers them
 *            in gst_queue_loop -> gst_pad_peer_query and stores the result in
 *            queue->last_query).  On flushing the query is dropped from the ring
 *            and FALSE returned.  Non-serialized queries use the default
 *            handling.
 * ========================================================================= */
static gboolean gst_queue_handle_sink_query(GstPad *pad, GstObject *parent, GstQuery *query)
{
    TwcQueue *queue = (TwcQueue *)parent;
    gboolean res = FALSE;

    if ((query->type & 4) == 0)              /* GST_QUERY_IS_SERIALIZED */
        return gst_pad_query_default(pad, parent, query);

    g_mutex_lock(&queue->qlock);
    if (queue->srcresult != GST_FLOW_OK)      /* raw: parent[6].control_rate != 0 */
        goto flushing;

    if (GST_LEVEL_LOG <= _gst_debug_min)
        gst_debug_log(queue_debug, 6, "../I2jGstLib/TwcQueue.c", "gst_queue_handle_sink_query",
                      814, queue, "queuing query %p (%s)", query,
                      gst_query_type_get_name(query->type));
    gst_queue_array_push_tail(&queue->queue, query);
    queue_signal_add(queue, queue->sinkpad, "gst_queue_handle_sink_query", 816);

    for (;;) {
        if (queue->queue.length == 0) {       /* raw: ref_count == 0 exit */
            res = queue->last_query;          /* raw: parent[9].object.qdata */
            g_mutex_unlock(&queue->qlock);
            return res;
        }
        queue_log_levels(queue, queue->sinkpad, "gst_queue_handle_sink_query", 820,
                         "wait for DEL");
        queue->waiting_del = TRUE;
        g_cond_wait(&queue->item_del, &queue->qlock);
        queue->waiting_del = FALSE;
        if (queue->srcresult != GST_FLOW_OK)
            break;
        queue_log_levels(queue, queue->sinkpad, "gst_queue_handle_sink_query", 820,
                         "received DEL");
    }
    queue_log_levels(queue, queue->srcpad, "gst_queue_handle_sink_query", 820,
                     "received DEL wakeup");

flushing:
    if (GST_LEVEL_DEBUG <= _gst_debug_min)
        gst_debug_log(queue_debug, 5, "../I2jGstLib/TwcQueue.c", "gst_queue_handle_sink_query",
                      836, queue, "we are flushing");
    {
        int idx = (int)gst_queue_array_find(&queue->queue, NULL, query);
        if (idx >= 0)
            gst_queue_array_drop_element(&queue->queue, idx);
    }
    g_mutex_unlock(&queue->qlock);
    return FALSE;
}

/* ===========================================================================
 * FUNCTION : gst_queue_class_intern_init
 * ADDRESS  : 0x00454b30 .. 0x004551fa   (IDA ea 0x454b30)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:193
 * SUMMARY  : class_init: property/signal/pad-template install -- the complete
 *            GObject contract is listed in include/TwcQueue.h.  Property ids
 *            follow the PROP_* enum (TwcQueue.c:110).  Also registers the
 *            dataflow debug function names via _gst_debug_register_funcptr.
 * ========================================================================= */
static void gst_queue_class_intern_init(gpointer klass)
{
    GObjectClass *gobject_class = G_OBJECT_CLASS(klass);
    GstElementClass *element_class = GST_ELEMENT_CLASS(klass);

    parent_class_15 = g_type_class_peek_parent(klass);
    gobject_class->set_property = gst_queue_set_property;
    gobject_class->get_property = gst_queue_get_property;
    gobject_class->finalize = gst_queue_finalize;

    gst_queue_signals[0] = g_signal_new("underrun", G_OBJECT_CLASS_TYPE(klass),
                                        G_SIGNAL_RUN_FIRST, 248, NULL, NULL,
                                        &g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0);
    gst_queue_signals[1] = g_signal_new("running", G_OBJECT_CLASS_TYPE(klass),
                                        G_SIGNAL_RUN_FIRST, 252, NULL, NULL,
                                        &g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0);
    gst_queue_signals[2] = g_signal_new("overrun", G_OBJECT_CLASS_TYPE(klass),
                                        G_SIGNAL_RUN_FIRST, 256, NULL, NULL,
                                        &g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0);
    gst_queue_signals[3] = g_signal_new("pushing", G_OBJECT_CLASS_TYPE(klass),
                                        G_SIGNAL_RUN_FIRST, 260, NULL, NULL,
                                        &g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0);

    g_object_class_install_property(gobject_class, 2 /* PROP_CUR_LEVEL_BYTES */,
        g_param_spec_uint("current-level-bytes", "Current level (kB)",
                          "Current amount of data in the queue (bytes)",
                          0, (guint)-1, 0, 225));
    g_object_class_install_property(gobject_class, 1 /* PROP_CUR_LEVEL_BUFFERS */,
        g_param_spec_uint("current-level-buffers", "Current level (buffers)",
                          "Current number of buffers in the queue",
                          0, (guint)-1, 0, 225));
    g_object_class_install_property(gobject_class, 3 /* PROP_CUR_LEVEL_TIME */,
        g_param_spec_uint64("current-level-time", "Current level (ns)",
                            "Current amount of data in the queue (in ns)",
                            0, G_MAXUINT64, 0, 225));
    g_object_class_install_property(gobject_class, 5 /* PROP_MAX_SIZE_BYTES */,
        g_param_spec_uint("max-size-bytes", "Max. size (kB)",
                          "Max. amount of data in the queue (bytes, 0=disable)",
                          0, (guint)-1, 10485760, 227));
    g_object_class_install_property(gobject_class, 4 /* PROP_MAX_SIZE_BUFFERS */,
        g_param_spec_uint("max-size-buffers", "Max. size (buffers)",
                          "Max. number of buffers in the queue (0=disable)",
                          0, (guint)-1, 200, 227));
    g_object_class_install_property(gobject_class, 6 /* PROP_MAX_SIZE_TIME */,
        g_param_spec_uint64("max-size-time", "Max. size (ns)",
                            "Max. amount of data in the queue (in ns, 0=disable)",
                            0, G_MAXUINT64, 1000000000, 227));
    g_object_class_install_property(gobject_class, 8 /* PROP_MIN_THRESHOLD_BYTES */,
        g_param_spec_uint("min-threshold-bytes", "Min. threshold (kB)",
                          "Min. amount of data in the queue to allow reading (bytes, 0=disable)",
                          0, (guint)-1, 0, 227));
    g_object_class_install_property(gobject_class, 7 /* PROP_MIN_THRESHOLD_BUFFERS */,
        g_param_spec_uint("min-threshold-buffers", "Min. threshold (buffers)",
                          "Min. number of buffers in the queue to allow reading (0=disable)",
                          0, (guint)-1, 0, 227));
    g_object_class_install_property(gobject_class, 9 /* PROP_MIN_THRESHOLD_TIME */,
        g_param_spec_uint64("min-threshold-time", "Min. threshold (ns)",
                            "Min. amount of data in the queue to allow reading (in ns, 0=disable)",
                            0, G_MAXUINT64, 0, 227));
    if (queue_leaky_type_45154 == 0)
        queue_leaky_type_45154 = g_enum_register_static("TwcQueueLeaky", queue_leaky_45155);
    g_object_class_install_property(gobject_class, 10 /* PROP_LEAKY */,
        g_param_spec_enum("leaky", "Leaky", "Where the queue leaks, if at all",
                          queue_leaky_type_45154, 0, 227));
    g_object_class_install_property(gobject_class, 11 /* PROP_SILENT */,
        g_param_spec_boolean("silent", "Silent", "Don't emit queue signals", FALSE, 227));
    g_object_class_install_property(gobject_class, 12 /* PROP_REPEAT_LAST_BUFFER */,
        g_param_spec_boolean("repeat-last-buffer", "Repeat Last Buffer",
                             "Never run dry, repeat last buffer", FALSE, 227));
    g_object_class_install_property(gobject_class, 13 /* PROP_MIN_DELAY_TIME */,
        g_param_spec_uint64("min-delay-time", "Min. Delay Time (ns)",
                            "Delay buffers this long from current time",
                            0, G_MAXUINT64, 1000000000, 227));

    gst_element_class_set_static_metadata(element_class, "Queue", "Generic",
                                          "Simple data queue",
                                          "Erik Walthinsen <omega@cse.ogi.edu>");
    gst_element_class_add_pad_template(element_class,
                                       gst_static_pad_template_get(&srctemplate_1));
    gst_element_class_add_pad_template(element_class,
                                       gst_static_pad_template_get(&sinktemplate_1));

    GST_DEBUG_REGISTER_FUNCPTR(gst_queue_src_activate_mode);
    GST_DEBUG_REGISTER_FUNCPTR(gst_queue_handle_sink_event);
    GST_DEBUG_REGISTER_FUNCPTR(gst_queue_handle_sink_query);
    GST_DEBUG_REGISTER_FUNCPTR(gst_queue_handle_src_event);
    GST_DEBUG_REGISTER_FUNCPTR(gst_queue_handle_src_query);
    GST_DEBUG_REGISTER_FUNCPTR(gst_queue_chain);
}

/* ===========================================================================
 * FUNCTION : queue_capacity_change   (alt name _queue_capacity_change.part.5)
 * ADDRESS  : 0x004551fc .. 0x004553b2   (IDA ea 0x4551fc)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:1508
 * SUMMARY  : Wake a consumer waiting for space (max-size was just increased).
 * ========================================================================= */
static void queue_capacity_change(TwcQueue *queue)
{
    queue_signal_del(queue, queue->srcpad, "queue_capacity_change", 1517);
}

/* ===========================================================================
 * FUNCTION : gst_queue_locked_dequeue
 * ADDRESS  : 0x004553b4 .. 0x00455a05   (IDA ea 0x4553b4)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:654
 * SUMMARY  : Pop the head item and account for it: buffers update levels and
 *            the src segment position; events of type 17934 (SEGMENT) apply the
 *            src segment (unless already applied); 28174 (EOS) resets the
 *            levels; queries are just logged.  Wakes a waiting producer on the
 *            way out ("signal DEL").  Returns NULL when empty.
 * ========================================================================= */
static GstMiniObject *gst_queue_locked_dequeue(TwcQueue *queue)
{
    GstMiniObject *item = gst_queue_array_pop_head(&queue->queue);

    if (item == NULL) {
        if (GST_LEVEL_DEBUG <= _gst_debug_min)
            gst_debug_log(queue_dataflow, 5, "../I2jGstLib/TwcQueue.c",
                          "gst_queue_locked_dequeue", 716, queue, "the queue is empty");
        return NULL;
    }

    if (GST_MINI_OBJECT_TYPE(item) == _gst_buffer_type) {
        if (GST_LEVEL_LOG <= _gst_debug_min)
            gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                          "gst_queue_locked_dequeue", 666, queue,
                          "retrieved buffer %p from queue", item);
        --queue->cur_level.buffers;
        queue->cur_level.bytes -= gst_buffer_get_size(GST_BUFFER(item));
        apply_buffer(queue, GST_BUFFER(item), &queue->src_segment, &queue->src_tainted);
    } else if (GST_MINI_OBJECT_TYPE(item) == _gst_event_type) {
        GstEvent *event = GST_EVENT(item);
        if (GST_LEVEL_LOG <= _gst_debug_min)
            gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                          "gst_queue_locked_dequeue", 680, queue,
                          "retrieved event %p from queue", item);
        switch (event->type) {              /* raw magic values kept:
                                             * 17934 SEGMENT, 28174 EOS */
        case 17934:
            if (queue->newseg_applied_to_src != 0) {
                queue->newseg_applied_to_src = FALSE;
            } else {
                apply_segment(queue, event, &queue->src_segment, &queue->src_tainted);
            }
            break;
        case 28174:
            queue->cur_level.buffers = 0;
            queue->cur_level.bytes = 0;
            queue->cur_level.time = 0;
            break;
        default:
            break;
        }
    } else if (GST_MINI_OBJECT_TYPE(item) == gst_query_get_type()) {
        if (GST_LEVEL_LOG <= _gst_debug_min)
            gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                          "gst_queue_locked_dequeue", 702, queue,
                          "retrieved query %p from queue", item);
    } else {
        g_log(NULL, G_LOG_LEVEL_CRITICAL,
              "Unexpected item %p dequeued from queue %s (refcounting problem?)",
              item, GST_ELEMENT_NAME(queue));
        item = NULL;
    }
    queue_signal_del(queue, queue->srcpad, "gst_queue_locked_dequeue", 709);
    return item;
}

/* ===========================================================================
 * FUNCTION : gst_queue_leak_downstream
 * ADDRESS  : 0x00455a08 .. 0x00455b08   (IDA ea 0x455a08)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:888
 * SUMMARY  : leaky=downstream: pop and discard (unref, queries survive) until
 *            the queue is under all max thresholds; marks head_needs_discont.
 *            (The raw's post-assertion gst_queue_chain tail is unreachable
 *            g_assertion plumbing for "leak != NULL".)
 * ========================================================================= */
static void gst_queue_leak_downstream(TwcQueue *queue, GstPad *pad, GstObject *parent, GstBuffer *buffer)
{
    (void)pad; (void)parent; (void)buffer;    /* args only used by the raw's
                                               * unreachable assert tail */

    while (!queue_not_full(queue)) {
        GstMiniObject *leak = gst_queue_locked_dequeue(queue);
        if (leak == NULL) {
            g_assertion_message_expr(NULL, "../I2jGstLib/TwcQueue.c", 897,
                                     "gst_queue_leak_downstream", "leak != NULL");
            gst_queue_chain(pad, parent, buffer);   /* unreachable (assert) */
            return;
        }
        if (GST_LEVEL_DEBUG <= _gst_debug_min)
            gst_debug_log(queue_dataflow, 5, "../I2jGstLib/TwcQueue.c",
                          "gst_queue_leak_downstream", 900, queue,
                          "queue is full, leaking item %p on downstream end", leak);
        if (GST_MINI_OBJECT_TYPE(leak) != gst_query_get_type())
            gst_mini_object_unref(leak);
        queue->head_needs_discont = TRUE;
    }
}

/* ===========================================================================
 * FUNCTION : gst_queue_chain
 * ADDRESS  : 0x00455b08 .. 0x00456bc6   (IDA ea 0x455b08)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:910
 * SUMMARY  : sink chain function.  Refuses (unrefs) buffers while flushing
 *            (returns srcresult) or after EOS (GST_FLOW_EOS).  Otherwise loops:
 *            while full, either leak (upstream: drop the new buffer; downstream:
 *            gst_queue_leak_downstream), emit "overrun" once when entering the
 *            full state, or wait on item_del for space ("wait for DEL") and
 *            emit "running" once when space opens.  On enqueue (original static
 *            gst_queue_locked_enqueue_buffer): optionally stamp DISCONT, update
 *            levels + sink position, push to the ring and "signal ADD".
 * ========================================================================= */
static GstFlowReturn gst_queue_chain(GstPad *pad, GstObject *parent, GstBuffer *buffer)
{
    TwcQueue *queue = (TwcQueue *)parent;
    GstFlowReturn ret;

    g_mutex_lock(&queue->qlock);
    ret = queue->srcresult;
    if (ret != GST_FLOW_OK) {
out_flushing:
        if (GST_LEVEL_LOG <= _gst_debug_min)
            gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c", "gst_queue_chain",
                          1017, queue, "exit because task paused, reason: %s",
                          gst_flow_get_name(ret));
        g_mutex_unlock(&queue->qlock);
        gst_mini_object_unref(GST_MINI_OBJECT(buffer));
        return ret;
    }
    if (queue->eos != 0) {
        if (GST_LEVEL_LOG <= _gst_debug_min)
            gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c", "gst_queue_chain",
                          1025, queue, "exit because we received EOS");
    } else if (queue->unexpected == 0) {
        if (GST_LEVEL_LOG <= _gst_debug_min) {
            /* "received buffer %p of size %u, time %u:%02u:%02u.%09u, duration ..." */
            gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c", "gst_queue_chain",
                          931, queue,
                          "received buffer %p of size %u, time %u:%02u:%02u.%09u, "
                          "duration %u:%02u:%02u.%09u",
                          buffer, gst_buffer_get_size(buffer),
                          (guint)(GST_BUFFER_PTS(buffer) / 3600000000000LL),
                          (guint)(GST_BUFFER_PTS(buffer) / 60000000000LL % 60),
                          (guint)(GST_BUFFER_PTS(buffer) / 1000000000 % 60),
                          (guint)(GST_BUFFER_PTS(buffer) % 1000000000),
                          (guint)(GST_BUFFER_DURATION(buffer) / 3600000000000LL),
                          (guint)(GST_BUFFER_DURATION(buffer) / 60000000000LL % 60),
                          (guint)(GST_BUFFER_DURATION(buffer) / 1000000000 % 60),
                          (guint)(GST_BUFFER_DURATION(buffer) % 1000000000));
        }
        for (;;) {
try_enqueue:
            if (queue_not_full(queue)) {
                /* ---- original gst_queue_locked_enqueue_buffer ------------- */
                if (queue->tail_needs_discont != 0) {
                    GstBuffer *w = GST_BUFFER(gst_mini_object_make_writable(
                            GST_MINI_OBJECT(buffer)));
                    if (w != NULL) {
                        GST_MINI_OBJECT(w)->flags |= 0x40;   /* GST_BUFFER_FLAG_DISCONT */
                        buffer = w;
                    } else if (GST_LEVEL_DEBUG <= _gst_debug_min) {
                        gst_debug_log(queue_debug, 5, "../I2jGstLib/TwcQueue.c",
                                      "gst_queue_chain", 992, queue,
                                      "Could not mark buffer as DISCONT");
                    }
                    queue->tail_needs_discont = FALSE;
                }
                ++queue->cur_level.buffers;
                queue->cur_level.bytes += gst_buffer_get_size(buffer);
                apply_buffer(queue, buffer, &queue->sink_segment, &queue->sink_tainted);
                gst_queue_array_push_tail(&queue->queue, buffer);
                queue_signal_add(queue, queue->sinkpad,
                                 "gst_queue_locked_enqueue_buffer", 614);
                g_mutex_unlock(&queue->qlock);
                return GST_FLOW_OK;
            }

            /* queue full: overrun signal once, then leak or wait */
            if (queue->silent == 0) {
                g_mutex_unlock(&queue->qlock);
                g_signal_emit(queue, gst_queue_signals[2] /* overrun */, 0);
                g_mutex_lock(&queue->qlock);
                ret = queue->srcresult;
                if (ret != GST_FLOW_OK)
                    goto out_flushing;
                if (queue_not_full(queue))
                    goto try_enqueue;
            }
            switch (queue->leaky) {
            case GST_QUEUE_LEAK_UPSTREAM:
                queue->head_needs_discont = TRUE;
                if (GST_LEVEL_DEBUG <= _gst_debug_min)
                    gst_debug_log(queue_dataflow, 5, "../I2jGstLib/TwcQueue.c",
                                  "gst_queue_chain", 953, queue,
                                  "queue is full, leaking buffer on upstream end");
                g_mutex_unlock(&queue->qlock);
                gst_mini_object_unref(GST_MINI_OBJECT(buffer));
                return GST_FLOW_OK;
            case GST_QUEUE_LEAK_DOWNSTREAM:
                gst_queue_leak_downstream(queue, pad, parent, buffer);
                goto try_enqueue;
            default:
                if (queue->leaky != GST_QUEUE_NO_LEAK)
                    g_log(NULL, G_LOG_LEVEL_CRITICAL, "Unknown leaky type, using default");
                break;
            }

            if (GST_LEVEL_DEBUG <= _gst_debug_min)
                gst_debug_log(queue_dataflow, 5, "../I2jGstLib/TwcQueue.c", "gst_queue_chain",
                              965, queue, "queue is full, waiting for free space");
            for (;;) {
                queue_log_levels(queue, queue->sinkpad, "gst_queue_chain", 970,
                                 "wait for DEL");
                queue->waiting_del = TRUE;
                g_cond_wait(&queue->item_del, &queue->qlock);
                queue->waiting_del = FALSE;
                if (queue->srcresult != GST_FLOW_OK) {
                    queue_log_levels(queue, queue->srcpad, "gst_queue_chain", 970,
                                     "received DEL wakeup");
                    ret = queue->srcresult;
                    goto out_flushing;
                }
                queue_log_levels(queue, queue->sinkpad, "gst_queue_chain", 970,
                                 "received DEL");
                if (queue_not_full(queue))
                    break;
            }
            if (GST_LEVEL_DEBUG <= _gst_debug_min)
                gst_debug_log(queue_dataflow, 5, "../I2jGstLib/TwcQueue.c", "gst_queue_chain",
                              973, queue, "queue is not full");
            if (queue->silent == 0) {
                g_mutex_unlock(&queue->qlock);
                g_signal_emit(queue, gst_queue_signals[1] /* running */, 0);
                g_mutex_lock(&queue->qlock);
                ret = queue->srcresult;
                if (ret != GST_FLOW_OK)
                    goto out_flushing;
            }
        }
    } else {
        if (GST_LEVEL_LOG <= _gst_debug_min)
            gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c", "gst_queue_chain",
                          1034, queue, "exit because we received EOS");
    }
    g_mutex_unlock(&queue->qlock);
    gst_mini_object_unref(GST_MINI_OBJECT(buffer));
    return GST_FLOW_EOS;
}

/* "Nothing to pop yet", as the raw wait loop at gst_queue_loop:1289 tests it
 * (decomp_raw TwcQueue.c LABEL_51): the queue counts as empty when it holds
 * nothing, or when the head is a buffer/buffer list while some min threshold
 * (0 = none) is not reached and no max size is reached.  Events and queries at
 * the head are always popped.  (The earlier transcription required every min
 * threshold to be unset-or-unmet and dropped the head-type test, so with no
 * min thresholds the task never popped: a serialized query, e.g. the
 * decoder's ALLOCATION query on bcst_vid_frame_queue_fc, waited forever.) */
static gboolean twc_queue_is_empty(TwcQueue *queue)
{
    int *head;

    if (queue->queue.length == 0)
        return TRUE;
    head = (int *)queue->queue.array[queue->queue.head];
    if (head == NULL
        || (*head != (int)_gst_buffer_type && *head != (int)_gst_buffer_list_type))
        return FALSE;
    if ((queue->min_threshold.buffers == 0 || queue->min_threshold.buffers <= queue->cur_level.buffers)
        && (queue->min_threshold.bytes == 0 || queue->min_threshold.bytes <= queue->cur_level.bytes)
        && (queue->min_threshold.time == 0 || queue->min_threshold.time <= queue->cur_level.time))
        return FALSE;
    if ((queue->max_size.buffers != 0 && queue->max_size.buffers <= queue->cur_level.buffers)
        || (queue->max_size.bytes != 0 && queue->max_size.bytes <= queue->cur_level.bytes)
        || (queue->max_size.time != 0 && queue->max_size.time <= queue->cur_level.time))
        return FALSE;
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : gst_queue_loop
 * ADDRESS  : 0x00456bc8 .. 0x0045801a   (IDA ea 0x456bc8)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:1237
 * SUMMARY  : src-pad task.  Waits for items above the min-threshold ("wait for
 *            ADD" / "received ADD", underrun+pushing signals), then pushes one
 *            item downstream (original static gst_queue_push_one): buffers get
 *            DISCONT stamping, optional min-delay-time hold against the element
 *            clock and the repeat-last-buffer bookkeeping (TWC additions);
 *            events are forwarded (SEGMENT/EOS after EOS are special-cased);
 *            serialized queries are answered with gst_pad_peer_query and the
 *            result recorded in queue->last_query.  On downstream EOS it drains,
 *            dropping buffers/queries and letting SEGMENT/FLUSH events through.
 *            Failure paths pause the task ("pause task, reason: %s"); a
 *            GST_FLOW_FLUSHING result flushes the queue; on error flows (!=
 *            FLUSHING/OK/EOS) it logs "element error" and pushes EOS downstream
 *            when the queue had been running (raw: v18 = eos flag).
 * NOTE     : "can we pop yet?" is twc_queue_is_empty() (above), the raw
 *            wait-loop predicate.
 * ========================================================================= */
static void gst_queue_loop(GstPad *pad)
{
    TwcQueue *queue = (TwcQueue *)pad->object.parent;
    GstFlowReturn ret;
    gboolean eos_at_pause;

    g_mutex_lock(&queue->qlock);
    ret = queue->srcresult;
    if (ret != GST_FLOW_OK)
        goto out_flushing;

    for (;;) {
        /* ---- can we pop the head? (raw predicate, kept 1:1) ------------- */
        gboolean can_pop = !twc_queue_is_empty(queue);
        if (can_pop) {
            /* ---- original gst_queue_push_one ---------------------------- */
            GstMiniObject *item = gst_queue_locked_dequeue(queue);
            if (item == NULL) {
                if (GST_LEVEL_LOG <= _gst_debug_min)
                    gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                                  "gst_queue_push_one", 1226, queue,
                                  "exit because we have no item in the queue");
                ret = GST_FLOW_FLUSHING;               /* raw: -5 */
                goto set_result;
            }
            ret = GST_FLOW_OK;
            for (;;) {                                  /* push/dispatch item */
                if (GST_MINI_OBJECT_TYPE(item) == _gst_buffer_type) {
                    GstBuffer *buffer = GST_BUFFER(item);
                    /* head DISCONT stamp */
                    if (queue->head_needs_discont != 0) {
                        GstBuffer *w = GST_BUFFER(gst_mini_object_make_writable(item));
                        if (w != NULL) {
                            GST_MINI_OBJECT(w)->flags |= 0x40;  /* DISCONT */
                            item = GST_MINI_OBJECT(w);
                            buffer = w;
                        } else if (GST_LEVEL_DEBUG <= _gst_debug_min) {
                            gst_debug_log(queue_debug, 5, "../I2jGstLib/TwcQueue.c",
                                          "gst_queue_push_one", 1098, queue,
                                          "Could not mark buffer as DISCONT");
                        }
                        queue->head_needs_discont = FALSE;
                    }
                    g_mutex_unlock(&queue->qlock);
                    /* TWC min-delay-time: hold the buffer until its PTS is
                     * min_delay_time behind the element clock.  Raw:
                     *   delta = min_delay_time - (gst_clock_get_time(clock) - pts)
                     *   if (delta-1000001 <= 0x253FCA1BE) Sleep(delta/1000000)
                     * clock = GstElement clock slot (+116 in this build). */
                    if (queue->min_delay_time != 0 && GST_ELEMENT_CLOCK(queue) != NULL) {
                        gint64 delta = (gint64)queue->min_delay_time
                                     - (gint64)(gst_clock_get_time(GST_ELEMENT_CLOCK(queue))
                                                - GST_BUFFER_PTS(buffer));
                        if ((guint64)(delta - 1000001) <= 0x253FCA1BEULL)
                            Sleep((DWORD)(delta / 1000000));
                    }
                    /* TWC repeat-last-buffer bookkeeping (lb_pts/lb_dur,
                     * reps_cnt/reps_rpt/reps_mon/reps_gap; the "N reps=%d"
                     * warning at level 2 when a repeat streak ends) */
                    if (queue->repeat_last_buffer != 0) {
                        char *cnt = (char *)(gsize)(guint)queue->reps_cnt; /* raw
                             * keeps counters in pointer-typed slots; [INFERRED
                             * transcription] see raw lines 1906-1957 */
                        if (queue->reps_gap != 0) {
                            queue->reps_gap = queue->reps_gap - 1;
                            if (queue->reps_gap == 0 && GST_LEVEL_WARNING <= _gst_debug_min) {
                                gst_debug_log(queue_debug, 2, "../I2jGstLib/TwcQueue.c",
                                              "gst_queue_push_one", 1126, queue,
                                              "N reps=%d", (int)(gsize)cnt);
                            }
                        }
                        queue->lb_pts = GST_BUFFER_PTS(buffer);
                        queue->lb_dur = GST_BUFFER_DURATION(buffer);
                        if (queue->queue.length == 1)
                            gst_mini_object_replace((GstMiniObject **)&queue->last_buffer,
                                                    GST_MINI_OBJECT(buffer));
                    }
                    ret = gst_pad_push(queue->srcpad, buffer);
                    g_mutex_lock(&queue->qlock);
                    if (queue->srcresult != GST_FLOW_OK)
                        goto out_flushing;
                    if (ret != GST_FLOW_EOS)
                        goto set_result;
                    /* downstream EOS: drain, dropping buffers and queries but
                     * passing SEGMENT(17934)/FLUSH(28174) events through */
                    if (GST_LEVEL_LOG <= _gst_debug_min)
                        gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                                      "gst_queue_push_one", 1159, queue,
                                      "got EOS from downstream");
                    for (;;) {
                        item = gst_queue_locked_dequeue(queue);
                        if (item == NULL) {
                            queue->unexpected = TRUE;
                            queue->srcresult = GST_FLOW_OK;
                            goto done_unlock;
                        }
                        if (GST_MINI_OBJECT_TYPE(item) == _gst_buffer_type) {
                            if (GST_LEVEL_LOG <= _gst_debug_min)
                                gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                                              "gst_queue_push_one", 1167, queue,
                                              "dropping EOS buffer %p", item);
                            gst_mini_object_unref(item);
                        } else if (GST_MINI_OBJECT_TYPE(item) == _gst_event_type) {
                            GType et = GST_EVENT(item)->type;
                            if (et == 28174 || et == 17934) {
                                if (GST_LEVEL_LOG <= _gst_debug_min)
                                    gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                                                  "gst_queue_push_one", 1177, queue,
                                                  "pushing pushable event %s after EOS",
                                                  gst_event_type_get_name(et));
                                continue;               /* re-dispatch (raw goto
                                                         * back into dispatch) */
                            }
                            if (GST_LEVEL_LOG <= _gst_debug_min)
                                gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                                              "gst_queue_push_one", 1181, queue,
                                              "dropping EOS event %p", item);
                            gst_mini_object_unref(item);
                        } else if (GST_MINI_OBJECT_TYPE(item) == gst_query_get_type()) {
                            if (GST_LEVEL_LOG <= _gst_debug_min)
                                gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                                              "gst_queue_push_one", 1187, queue,
                                              "dropping query %p because of EOS", item);
                            queue->last_query = FALSE;
                            /* raw leaves the query unreffed here (owner still
                             * holds a ref in handle_sink_query) */
                        }
                    }
                } else if (GST_MINI_OBJECT_TYPE(item) == _gst_event_type) {
                    GstEvent *event = GST_EVENT(item);
                    g_mutex_unlock(&queue->qlock);
                    gst_pad_push_event(queue->srcpad, event);
                    g_mutex_lock(&queue->qlock);
                    if (queue->srcresult != GST_FLOW_OK) {
                        if (GST_LEVEL_LOG <= _gst_debug_min)
                            gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                                          "gst_queue_push_one", 1231, queue,
                                          "exit because we are flushing");
                        ret = GST_FLOW_FLUSHING;        /* raw: -2 */
                        goto set_result;
                    }
                    if (event->type != 28174)
                        goto set_result;                /* only EOS ends the task */
                    if (GST_LEVEL_LOG <= _gst_debug_min)
                        gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                                      "gst_queue_push_one", 1210, queue,
                                      "pushed EOS event %p, return EOS", event);
                    ret = GST_FLOW_EOS;
                    goto set_result;
                } else {
                    /* serialized query: answer downstream, record the result */
                    gboolean qres = gst_pad_peer_query(queue->srcpad, GST_QUERY(item));
                    queue->last_query = qres;
                    if (GST_LEVEL_LOG <= _gst_debug_min)
                        gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                                      "gst_queue_push_one", 1218, queue,
                                      "did query %p, return %d", item, qres);
                    goto set_result;
                }
            }
        }

        /* ---- nothing to pop yet: wait for data ------------------------- */
        if (GST_LEVEL_DEBUG <= _gst_debug_min)
            gst_debug_log(queue_dataflow, 5, "../I2jGstLib/TwcQueue.c", "gst_queue_loop",
                          1248, queue, "queue is empty");
        if (queue->silent == 0) {
            g_mutex_unlock(&queue->qlock);
            g_signal_emit(queue, gst_queue_signals[0] /* underrun */, 0);
            g_mutex_lock(&queue->qlock);
            ret = queue->srcresult;
            if (ret != GST_FLOW_OK)
                goto out_flushing;
        }
        for (;;) {
            /* raw wait loop re-checking the same pop predicate */
            if (twc_queue_is_empty(queue)) {
                queue_log_levels(queue, queue->srcpad, "gst_queue_loop", 1289,
                                 "wait for ADD");
                queue->waiting_add = TRUE;
                g_cond_wait(&queue->item_add, &queue->qlock);
                queue->waiting_add = FALSE;
                ret = queue->srcresult;
                if (ret != GST_FLOW_OK) {
                    queue_log_levels(queue, queue->srcpad, "gst_queue_loop", 1289,
                                     "received ADD wakeup");
                    goto out_flushing;
                }
                queue_log_levels(queue, queue->srcpad, "gst_queue_loop", 1289,
                                 "received ADD");
            } else {
                break;
            }
        }
        if (GST_LEVEL_DEBUG <= _gst_debug_min)
            gst_debug_log(queue_dataflow, 5, "../I2jGstLib/TwcQueue.c", "gst_queue_loop",
                          1292, queue, "queue is not empty");
        if (queue->silent == 0) {
            g_mutex_unlock(&queue->qlock);
            g_signal_emit(queue, gst_queue_signals[3] /* pushing */, 0);
            g_mutex_lock(&queue->qlock);
            ret = queue->srcresult;
            if (ret != GST_FLOW_OK)
                goto out_flushing;
        }
    }

set_result:
    queue->srcresult = ret;
    if (ret == GST_FLOW_OK) {
done_unlock:
        g_mutex_unlock(&queue->qlock);
        return;
    }
out_flushing:
    eos_at_pause = queue->eos != 0;
    gst_pad_pause_task(queue->srcpad);
    if (GST_LEVEL_LOG <= _gst_debug_min)
        gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c", "gst_queue_loop",
                      1318, queue, "pause task, reason:  %s", gst_flow_get_name(ret));
    if (ret == GST_FLOW_FLUSHING) {
        gst_queue_locked_flush(queue);
        g_mutex_unlock(&queue->qlock);
        return;
    }
    queue_signal_del(queue, queue->srcpad, "gst_queue_loop", 1322);
    g_mutex_unlock(&queue->qlock);
    if (eos_at_pause && (ret == GST_FLOW_NOT_LINKED || ret < GST_FLOW_EOS)) {
        if (GST_LEVEL_ERROR <= _gst_debug_min)
            gst_debug_log(queue_debug, 1, "../I2jGstLib/TwcQueue.c", "gst_queue_loop",
                          1328, queue, "element error");
        gst_pad_push_event(queue->srcpad, gst_event_new_eos());
    }
}

/* ===========================================================================
 * FUNCTION : gst_queue_get_type
 * ADDRESS  : 0x0045801c .. 0x00458107   (IDA ea 0x45801c)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:193
 * SUMMARY  : lazy GType registration ("TwcQueue", GstElement subclass, class
 *            264 B, instance 640 B) + the two debug categories.
 * ========================================================================= */
gsize gst_queue_get_type(void)
{
    if (g_atomic_pointer_get(&g_define_type_id__volatile_45094) != 0
        || g_once_init_enter(&g_define_type_id__volatile_45094) == 0)
        return g_define_type_id__volatile_45094;
    {
        gsize t = g_type_register_static_simple(
                gst_element_get_type(), g_intern_static_string("TwcQueue"),
                sizeof(TwcQueueClass), gst_queue_class_intern_init,
                sizeof(TwcQueue), gst_queue_init, 0);
        GST_DEBUG_CATEGORY_INIT(queue_debug, "twcqueue", 0, "queue element");
        GST_DEBUG_CATEGORY_INIT(queue_dataflow, "twcqueue_dataflow", 0,
                                "dataflow inside the queue element");
        g_once_init_leave(&g_define_type_id__volatile_45094, t);
    }
    return g_define_type_id__volatile_45094;
}

/* ===========================================================================
 * FUNCTION : plugin_init   (IDA plugin_init_5)
 * ADDRESS  : 0x00458108 .. 0x00458134   (IDA ea 0x458108)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:1649
 * SUMMARY  : register the element as "twcqueue", rank 128 (GST_RANK_SECONDARY).
 * ========================================================================= */
gboolean plugin_init_5(GstPlugin *plugin)
{
    return gst_element_register(plugin, "twcqueue", 128, gst_queue_get_type());
}

/* ===========================================================================
 * FUNCTION : gst_queue_handle_src_query
 * ADDRESS  : 0x00458134 .. 0x00458383   (IDA ea 0x458134)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:1358
 * SUMMARY  : src-side queries: SCHEDULING adds push mode; POSITION subtracts the
 *            data currently buffered (bytes: cur_level.bytes, time:
 *            cur_level.time); LATENCY adds the queueing delay (max latency +=
 *            max_size.time, min latency += min_threshold.time).  Other queries
 *            go through gst_pad_query_default.
 * ========================================================================= */
static gboolean gst_queue_handle_src_query(GstPad *pad, GstObject *parent, GstQuery *query)
{
    TwcQueue *queue = (TwcQueue *)g_type_check_instance_cast((GTypeInstance *)parent,
                                                             gst_queue_get_type());
    if (query->type == GST_QUERY_SCHEDULING) {
        gst_query_add_scheduling_mode(query, GST_PAD_MODE_PUSH);
    } else if (gst_pad_query_default(pad, parent, query) == 0) {
        return FALSE;
    }
    switch (query->type) {
    case GST_QUERY_POSITION: {
        GstFormat format;
        gint64 cur, adj;
        gst_query_parse_position(query, &format, &cur);
        if (format == GST_FORMAT_BYTES) {
            adj = cur - queue->cur_level.bytes;
        } else if (format == GST_FORMAT_TIME) {
            adj = cur - (gint64)queue->cur_level.time;
        } else {
            if (GST_LEVEL_DEBUG <= _gst_debug_min)
                gst_debug_log(queue_debug, 5, "../I2jGstLib/TwcQueue.c",
                              "gst_queue_handle_src_query", 1397, queue,
                              "Can't adjust query in %s format, don't know how to adjust value",
                              gst_format_get_name(format));
            return TRUE;
        }
        gst_query_set_position(query, format, adj);
        break;
    }
    case GST_QUERY_LATENCY: {
        gboolean live;
        gint64 min, max;
        gst_query_parse_latency(query, &live, &min, &max);
        if (queue->max_size.time == 0 || max == (gint64)-1)
            max = (gint64)-1;
        else
            max += (gint64)queue->max_size.time;
        if (queue->min_threshold.time != 0 && min != (gint64)-1)
            min += (gint64)queue->min_threshold.time;
        gst_query_set_latency(query, live, min, max);
        break;
    }
    default:
        break;
    }
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : gst_queue_handle_src_event
 * ADDRESS  : 0x00458384 .. 0x00458410   (IDA ea 0x458384)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:1342
 * SUMMARY  : forward src-side events to the sink pad (upstream).
 * ========================================================================= */
static gboolean gst_queue_handle_src_event(GstPad *pad, GstObject *parent, GstEvent *event)
{
    TwcQueue *queue = (TwcQueue *)g_type_check_instance_cast((GTypeInstance *)parent,
                                                             gst_queue_get_type());
    if (GST_LEVEL_DEBUG <= _gst_debug_min)
        gst_debug_log(queue_dataflow, 5, "../I2jGstLib/TwcQueue.c",
                      "gst_queue_handle_src_event", 1349, queue,
                      "got event %p (%d)", event, event->type);
    return gst_pad_push_event(queue->sinkpad, event);
}

/* ===========================================================================
 * FUNCTION : gst_queue_src_activate_mode
 * ADDRESS  : 0x00458410 .. 0x004584ef   (IDA ea 0x458410)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:1469
 * SUMMARY  : PUSH mode only: active => reset flow state and start the
 *            gst_queue_loop task; inactive => srcresult=FLUSHING, wake the
 *            chain side and stop the task.
 * ========================================================================= */
static gboolean gst_queue_src_activate_mode(GstPad *pad, GstObject *parent,
                                            GstPadMode mode, gboolean active)
{
    TwcQueue *queue = (TwcQueue *)g_type_check_instance_cast((GTypeInstance *)parent,
                                                             gst_queue_get_type());
    gboolean res;

    if (mode != GST_PAD_MODE_PUSH)
        return FALSE;
    g_mutex_lock(&queue->qlock);
    if (active != 0) {
        queue->srcresult = GST_FLOW_OK;
        queue->eos = FALSE;
        queue->unexpected = FALSE;
        res = gst_pad_start_task(pad, gst_queue_loop, pad, NULL);
        g_mutex_unlock(&queue->qlock);
        return res;
    }
    queue->srcresult = GST_FLOW_FLUSHING;
    g_cond_signal(&queue->item_add);      /* raw: v8+134 == item_add */
    g_mutex_unlock(&queue->qlock);
    return gst_pad_stop_task(pad);
}

/* ===========================================================================
 * FUNCTION : gst_queue_handle_sink_event
 * ADDRESS  : 0x004584f0 .. 0x0045945d   (IDA ea 0x4584f0)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:722
 * SUMMARY  : FLUSH_START: forward downstream, srcresult=FLUSHING, wake both
 *            waiters ("signal ADD"/"signal DEL"), pause the task ("loop
 *            stopped").  FLUSH_STOP: forward downstream, locked_flush, clear
 *            flow state, restart the task ("after flush" level line).
 *            SERIALIZED events: refuse while flushing/EOS, otherwise apply
 *            SEGMENT (sink segment; also straight to src when the queue is
 *            empty, "Apply segment on srcpad") or EOS (drops min_threshold to
 *            let the queue drain, "got EOS from upstream") and enqueue with
 *            "signal ADD" (original gst_queue_locked_enqueue_event).
 *            Non-serialized: forwarded downstream immediately.
 * ========================================================================= */
static gboolean gst_queue_handle_sink_event(GstPad *pad, GstObject *parent, GstEvent *event)
{
    TwcQueue *queue = (TwcQueue *)g_type_check_instance_cast((GTypeInstance *)parent,
                                                             gst_queue_get_type());
    GstEventType type = event->type;

    if (type == GST_EVENT_FLUSH_START) {
        queue_log_levels(queue, pad, "gst_queue_handle_sink_event", 731,
                         "received flush start event");
        gst_pad_push_event(queue->srcpad, event);
        g_mutex_lock(&queue->qlock);
        queue->srcresult = GST_FLOW_FLUSHING;
        queue_signal_add(queue, queue->sinkpad, "gst_queue_handle_sink_event", 739);
        queue_signal_del(queue, queue->srcpad, "gst_queue_handle_sink_event", 740);
        g_mutex_unlock(&queue->qlock);
        gst_pad_pause_task(queue->srcpad);
        if (GST_LEVEL_LOG <= _gst_debug_min)
            gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                          "gst_queue_handle_sink_event", 746, queue, "loop stopped");
        return TRUE;
    }
    if (type == GST_EVENT_FLUSH_STOP) {
        queue_log_levels(queue, pad, "gst_queue_handle_sink_event", 751,
                         "received flush stop event");
        gst_pad_push_event(queue->srcpad, event);
        g_mutex_lock(&queue->qlock);
        gst_queue_locked_flush(queue);
        queue->srcresult = GST_FLOW_OK;
        queue->eos = FALSE;
        queue->unexpected = FALSE;
        gst_pad_start_task(queue->srcpad, gst_queue_loop, queue->srcpad, NULL);
        g_mutex_unlock(&queue->qlock);
        queue_log_levels(queue, pad, "gst_queue_handle_sink_event", 764, "after flush");
        return TRUE;
    }
    if ((type & 4) != 0) {                    /* GST_EVENT_IS_SERIALIZED */
        g_mutex_lock(&queue->qlock);
        if (queue->srcresult != GST_FLOW_OK) {
            if (GST_LEVEL_LOG <= _gst_debug_min)
                gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                              "gst_queue_handle_sink_event", 789, queue,
                              "refusing event, we are flushing");
refuse:
            g_mutex_unlock(&queue->qlock);
            gst_mini_object_unref(GST_MINI_OBJECT(event));
            return FALSE;
        }
        if (queue->eos != 0) {
            if (GST_LEVEL_LOG <= _gst_debug_min)
                gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                              "gst_queue_handle_sink_event", 796, queue,
                              "refusing event, we are EOS");
            goto refuse;
        }
        if (type == GST_EVENT_SEGMENT) {
            apply_segment(queue, event, &queue->sink_segment, &queue->sink_tainted);
            if (queue->queue.length == 0) {
                if (GST_LEVEL_LOG <= _gst_debug_min)
                    gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                                  "gst_queue_locked_enqueue_event", 635, queue,
                                  "Apply segment on srcpad");
                apply_segment(queue, event, &queue->src_segment, &queue->src_tainted);
                queue->newseg_applied_to_src = TRUE;
            }
            queue->unexpected = FALSE;
        } else if (type == GST_EVENT_EOS) {
            memset(&queue->min_threshold, 0, sizeof(queue->min_threshold));
            if (GST_LEVEL_LOG <= _gst_debug_min)
                gst_debug_log(queue_dataflow, 6, "../I2jGstLib/TwcQueue.c",
                              "gst_queue_locked_enqueue_event", 628, queue,
                              "got EOS from upstream");
            queue->eos = TRUE;
        }
        gst_queue_array_push_tail(&queue->queue, event);
        queue_signal_add(queue, queue->sinkpad, "gst_queue_locked_enqueue_event", 649);
        g_mutex_unlock(&queue->qlock);
        return TRUE;
    }
    gst_pad_push_event(queue->srcpad, event);
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : gst_queue_sink_activate_mode
 * ADDRESS  : 0x00459460 .. 0x00459501   (IDA ea 0x459460)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:1436
 * SUMMARY  : PUSH mode only: active => flow OK + clear EOS/unexpected;
 *            inactive => FLUSHING + locked_flush.
 * ========================================================================= */
static gboolean gst_queue_sink_activate_mode(GstPad *pad, GstObject *parent,
                                             GstPadMode mode, gboolean active)
{
    TwcQueue *queue = (TwcQueue *)g_type_check_instance_cast((GTypeInstance *)parent,
                                                             gst_queue_get_type());
    (void)pad;

    if (mode != GST_PAD_MODE_PUSH)
        return FALSE;
    g_mutex_lock(&queue->qlock);
    if (active != 0) {
        queue->srcresult = GST_FLOW_OK;
        queue->eos = FALSE;
        queue->unexpected = FALSE;
    } else {
        queue->srcresult = GST_FLOW_FLUSHING;
        gst_queue_locked_flush(queue);
    }
    g_mutex_unlock(&queue->qlock);
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : gst_queue_finalize
 * ADDRESS  : 0x00459504 .. 0x0045961c   (IDA ea 0x459504)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:453
 * SUMMARY  : drain the ring (as locked_flush does), clear array/mutex/conds,
 *            drop last_buffer, chain up finalize.
 * ========================================================================= */
static void gst_queue_finalize(GObject *object)
{
    TwcQueue *queue = (TwcQueue *)g_type_check_instance_cast((GTypeInstance *)object,
                                                             gst_queue_get_type());

    if (GST_LEVEL_DEBUG <= _gst_debug_min)
        gst_debug_log(queue_debug, 5, "../I2jGstLib/TwcQueue.c", "gst_queue_finalize",
                      458, queue, "finalizing queue");
    while (gst_queue_array_is_empty(&queue->queue) == 0) {
        for (;;) {
            GstMiniObject *item = gst_queue_array_pop_head(&queue->queue);
            if (item != NULL && GST_MINI_OBJECT_TYPE(item) == gst_query_get_type())
                continue;
            if (item != NULL)
                gst_mini_object_unref(item);
            if (gst_queue_array_is_empty(&queue->queue) != 0)
                goto drained;
        }
    }
drained:
    gst_queue_array_clear(&queue->queue);
    g_mutex_clear(&queue->qlock);
    g_cond_clear(&queue->item_add);
    g_cond_clear(&queue->item_del);
    gst_mini_object_replace((GstMiniObject **)&queue->last_buffer, NULL);
    {
        GObjectClass *parent = G_OBJECT_CLASS(parent_class_15);
        parent->finalize(object);
    }
}

/* ===========================================================================
 * FUNCTION : gst_queue_get_property
 * ADDRESS  : 0x0045961c .. 0x00459833   (IDA ea 0x45961c)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:1589
 * SUMMARY  : GObject get_property (ids per the header contract, read under
 *            qlock; unknown ids log the standard G_PARAM invalid-id error).
 * ========================================================================= */
static void gst_queue_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec)
{
    TwcQueue *queue = (TwcQueue *)g_type_check_instance_cast((GTypeInstance *)object,
                                                             gst_queue_get_type());
    g_mutex_lock(&queue->qlock);
    switch (prop_id) {
    case 1:  g_value_set_uint(value, queue->cur_level.buffers); break;
    case 2:  g_value_set_uint(value, queue->cur_level.bytes); break;
    case 3:  g_value_set_uint64(value, queue->cur_level.time); break;
    case 4:  g_value_set_uint(value, queue->max_size.buffers); break;
    case 5:  g_value_set_uint(value, queue->max_size.bytes); break;
    case 6:  g_value_set_uint64(value, queue->max_size.time); break;
    case 7:  g_value_set_uint(value, queue->min_threshold.buffers); break;
    case 8:  g_value_set_uint(value, queue->min_threshold.bytes); break;
    case 9:  g_value_set_uint64(value, queue->min_threshold.time); break;
    case 10: g_value_set_enum(value, queue->leaky); break;
    case 11: g_value_set_boolean(value, queue->silent); break;
    case 12: g_value_set_boolean(value, queue->repeat_last_buffer); break;
    case 13: g_value_set_uint64(value, queue->min_delay_time); break;
    default:
        g_log(NULL, G_LOG_LEVEL_CRITICAL,
              "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
              "../I2jGstLib/TwcQueue.c:1640", "property", prop_id, pspec->name,
              g_type_name(pspec->value_type), g_type_name(G_OBJECT_TYPE(object)));
        break;
    }
    g_mutex_unlock(&queue->qlock);
}

/* ===========================================================================
 * FUNCTION : gst_queue_set_property
 * ADDRESS  : 0x00459834 .. 0x00459f20   (IDA ea 0x459834)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:1528
 * SUMMARY  : GObject set_property.  max-size-* changes with leaky=downstream
 *            immediately leak down to the new size, and wake a waiting
 *            consumer (queue_capacity_change); min-threshold-* changes update
 *            both current and orig thresholds and wake a waiting producer
 *            ("signal ADD").  leaky/silent/repeat-last-buffer/min-delay-time
 *            are stored directly.
 * ========================================================================= */
static void gst_queue_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec)
{
    TwcQueue *queue = (TwcQueue *)g_type_check_instance_cast((GTypeInstance *)object,
                                                             gst_queue_get_type());
    g_mutex_lock(&queue->qlock);
    switch (prop_id) {
    case 4:
        queue->max_size.buffers = g_value_get_uint(value);
        if (queue->leaky == GST_QUEUE_LEAK_DOWNSTREAM)
            gst_queue_leak_downstream(queue, queue->sinkpad, (GstObject *)queue, NULL);
        if (queue->waiting_del != 0)
            queue_capacity_change(queue);
        break;
    case 5:
        queue->max_size.bytes = g_value_get_uint(value);
        if (queue->leaky == GST_QUEUE_LEAK_DOWNSTREAM)
            gst_queue_leak_downstream(queue, queue->sinkpad, (GstObject *)queue, NULL);
        if (queue->waiting_del != 0)
            queue_capacity_change(queue);
        break;
    case 6:
        queue->max_size.time = g_value_get_uint64(value);
        if (queue->leaky == GST_QUEUE_LEAK_DOWNSTREAM)
            gst_queue_leak_downstream(queue, queue->sinkpad, (GstObject *)queue, NULL);
        if (queue->waiting_del != 0)
            queue_capacity_change(queue);
        break;
    case 7:
        queue->min_threshold.buffers = queue->orig_min_threshold.buffers = g_value_get_uint(value);
        if (queue->waiting_add != 0)
            queue_signal_add(queue, queue->sinkpad, "gst_queue_set_property", 1558);
        break;
    case 8:
        queue->min_threshold.bytes = queue->orig_min_threshold.bytes = g_value_get_uint(value);
        if (queue->waiting_add != 0)
            queue_signal_add(queue, queue->sinkpad, "gst_queue_set_property", 1553);
        break;
    case 9:
        queue->min_threshold.time = queue->orig_min_threshold.time = g_value_get_uint64(value);
        if (queue->waiting_add != 0)
            queue_signal_add(queue, queue->sinkpad, "gst_queue_set_property", 1563);
        break;
    case 10: queue->leaky = g_value_get_enum(value); break;
    case 11: queue->silent = g_value_get_boolean(value); break;
    case 12: queue->repeat_last_buffer = g_value_get_boolean(value); break;
    case 13: queue->min_delay_time = g_value_get_uint64(value); break;
    default:
        g_log(NULL, G_LOG_LEVEL_CRITICAL,
              "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
              "../I2jGstLib/TwcQueue.c:1581", "property", prop_id, pspec->name,
              g_type_name(pspec->value_type), g_type_name(G_OBJECT_TYPE(object)));
        break;
    }
    g_mutex_unlock(&queue->qlock);
}

/* ===========================================================================
 * FUNCTION : twc_queue_install
 * ADDRESS  : 0x00459f20 .. 0x00459f8b   (IDA ea 0x459f20)
 * SOURCE   : ../I2jGstLib/TwcQueue.c:1660
 * SUMMARY  : gst_plugin_register_static("twcqueue", "GstQueue w/twc
 *            enhancements", 0.0.1, LGPL, "Twc", "http://weather.com/",
 *            "origin"); prints "Failed to install TwcQueue\n" on failure.
 * ========================================================================= */
void twc_queue_install(void)
{
    if (gst_plugin_register_static(1, 0, "twcqueue", "GstQueue w/twc enhancements",
                                   plugin_init_5, "0.0.1", "LGPL", "Twc",
                                   "http://weather.com/", "origin") == 0)
        g_printerr("Failed to install TwcQueue\n");
}
