/* gate stand-in for <gst/gst.h> -- see glib.h for the approach. */
#ifndef G3_GST_H
#define G3_GST_H

#include <glib.h>

/* --- mini object / buffers --- */
typedef struct _GstMiniObject {
    GType type;
    gint refcount;
    gint lockstate;
    guint flags;
    gpointer copy, dispose, free_fn;
    guint n_qdata;
    gpointer qdata;
} GstMiniObject;
typedef struct _GstBufferPool GstBufferPool;
typedef struct _GstBuffer {
    GstMiniObject mini_object;
    GstBufferPool *pool;
    GstClockTime pts;          /* +40 on win32 */
    GstClockTime dts;
    GstClockTime duration;
    guint64 offset;
    guint64 offset_end;
} GstBuffer;
typedef struct _GstBufferList GstBufferList;
typedef struct _GstIterator GstIterator;
typedef struct _GstMemory GstMemory;
typedef struct _GstMeta GstMeta;
typedef gint GstPadMode;
typedef struct _GstVideoFormatInfo GstVideoFormatInfo;
typedef struct _GstAudioFormatInfo GstAudioFormatInfo;
typedef gint GstAudioPackFlags;
typedef gint GstPadLinkReturn;
typedef gint GstVideoChromaSite;
typedef gint GstVideoPackFlags;
typedef gint GstTaskState;
typedef gint GstPadPresence;
typedef gint GstIteratorItem;
typedef gint GstIteratorResult;
typedef gint GstQOSType;
typedef struct {
    gpointer data;
    gsize size;
    gpointer user_data[4];
    guint flags;
} GstMapInfo;
typedef enum { GST_MAP_READ = 1, GST_MAP_WRITE = 2 } GstMapFlags;

/* --- objects / elements / pads --- */
typedef struct _GstObject {
    GObject object;
    GMutex lock;
    gchar *name;
} GstObject;
typedef enum {
    GST_STATE_VOID_PENDING = 0, GST_STATE_NULL = 1, GST_STATE_READY = 2,
    GST_STATE_PAUSED = 3, GST_STATE_PLAYING = 4
} GstState;
typedef enum {
    GST_STATE_CHANGE_VOID_PENDING = 0,
    GST_STATE_CHANGE_NULL_TO_READY = (GST_STATE_NULL << 3) | GST_STATE_READY,
    GST_STATE_CHANGE_READY_TO_NULL = (GST_STATE_READY << 3) | GST_STATE_NULL,
    GST_STATE_CHANGE_READY_TO_PAUSED = (GST_STATE_READY << 3) | GST_STATE_PAUSED,
    GST_STATE_CHANGE_PAUSED_TO_READY = (GST_STATE_PAUSED << 3) | GST_STATE_READY,
    GST_STATE_CHANGE_PAUSED_TO_PLAYING = (GST_STATE_PAUSED << 3) | GST_STATE_PLAYING,
    GST_STATE_CHANGE_PLAYING_TO_PAUSED = (GST_STATE_PLAYING << 3) | GST_STATE_PAUSED
} GstStateChange;
typedef enum {
    GST_STATE_CHANGE_FAILURE = -1, GST_STATE_CHANGE_SUCCESS = 1,
    GST_STATE_CHANGE_ASYNC = 2, GST_STATE_CHANGE_NO_PREROLL = 3
} GstStateChangeReturn;
typedef struct _GstElement {
    GstObject object;
    GstState target_state, current_state, next_state, pending_state;
} GstElement;
typedef struct _GstBin {
    GstElement element;
} GstBin;
typedef struct _GstBus GstBus;
typedef struct _GstClock GstClock;
typedef gpointer GstClockID;
typedef struct _GstPad GstPad;
typedef struct _GstObject GstObjectClassDummy;
typedef struct _GstPadTemplate GstPadTemplate;
typedef struct _GstStaticPadTemplate GstStaticPadTemplate;
typedef struct _GstStructure GstStructure;
typedef struct _GstCaps GstCaps;
typedef struct {
    const gchar *finfo;
    gint width, height;
    gint stride[8];
    guint8 _pad[64];
} GstVideoInfo;
typedef struct {
    guint8 *data[8];
    gint stride[8];
    GstVideoInfo info;
    guint8 _pad[32];
} GstVideoFrame;

/* --- events / queries / segments / messages --- */
typedef struct _GstEvent {
    GstMiniObject mini_object;
    gint type;               /* +36 on win32 */
    guint32 seqnum;
    GstStructure *structure;
} GstEvent;
typedef struct _GstQuery GstQuery;
typedef struct _GstMessage GstMessage;
typedef struct _GstSegment {
    gdouble rate, applied_rate;
    gint format;
    gint64 base, start, stop, time, position, duration;
} GstSegment;
typedef enum { GST_FORMAT_UNDEFINED = -1, GST_FORMAT_DEFAULT = 0,
               GST_FORMAT_BYTES = 1, GST_FORMAT_TIME = 3 } GstFormat;
typedef enum { GST_QUERY_LATENCY = 0x1000 } GstQueryType;
typedef enum {
    GST_PAD_PROBE_TYPE_INVALID = 0, GST_PAD_PROBE_TYPE_IDLE = 1,
    GST_PAD_PROBE_TYPE_BLOCK = 2, GST_PAD_PROBE_TYPE_EOS = 4,
    GST_PAD_PROBE_TYPE_BUFFER = 8, GST_PAD_PROBE_TYPE_BUFFER_LIST = 16,
    GST_PAD_PROBE_TYPE_EVENT_DOWNSTREAM = 32, GST_PAD_PROBE_TYPE_EVENT_UPSTREAM = 64,
    GST_PAD_PROBE_TYPE_EVENT_FLUSH = 128
} GstPadProbeType;
typedef enum { GST_PAD_PROBE_DROP = -1, GST_PAD_PROBE_OK = 0,
               GST_PAD_PROBE_REMOVE = 1, GST_PAD_PROBE_PASS = 2,
               GST_PAD_PROBE_HANDLED = 3 } GstPadProbeReturn;
typedef struct _GstPadProbeInfo {
    GstPadProbeType type;
    gpointer data;
} GstPadProbeInfo;
typedef enum { GST_FLOW_CUSTOM_SUCCESS = 100, GST_FLOW_OK = 0,
               GST_FLOW_NOT_LINKED = -1, GST_FLOW_WRONG_STATE = -2,
               GST_FLOW_ERROR = -5 } GstFlowReturn;
typedef enum { GST_ELEMENT_NULL = 1 } GstElementStateDummy;

/* --- audio --- */
typedef struct { guint8 _opaque[296]; } GstAudioInfo;   /* size per DWARF use */
typedef struct _GstAudioInfo GstAudioInfoUnused;

/* --- collectpads (base) --- */
typedef struct _GstCollectData {
    GstPad *pad;
    GstSegment segment;      /* +16 in the win32 layout */
    guint8 _pad[64];
} GstCollectData;
typedef struct _GstCollectPads GstCollectPads;

/* --- misc forward decls used across the sources --- */
typedef struct _GstPlugin GstPlugin;
typedef struct _GstAllocator GstAllocator;
typedef struct _GstAllocationParams { gpointer mem; guint8 _pad[16]; } GstAllocationParams;
typedef struct _GstTypeFind GstTypeFind;
typedef struct _GstToc GstToc;

/* function-pointer hooks */
typedef GstPadProbeReturn (*GstPadProbeFunction)(GstPad *, GstPadProbeInfo *, gpointer);
typedef gboolean (*GstPadEventFunction)(GstPad *, GstObject *, GstEvent *);
typedef gboolean (*GstPadQueryFunction)(GstPad *, GstObject *, GstQuery *);
typedef gboolean (*GstPadActivateModeFunction)(GstPad *, GstObject *, GstPadMode, gboolean);
typedef GstFlowReturn (*GstCollectPadsFunction)(GstCollectPads *, gpointer);
typedef gboolean (*GstPluginInitFunc)(GstPlugin *);

#include "gst_ext_typedefs.h"

/* entry points whose exact shapes matter for the export's calls */
gboolean gst_buffer_map(gpointer, GstMapInfo *, GstMapFlags);
void gst_buffer_unmap(gpointer, GstMapInfo *);
guint64 gst_buffer_get_size(GstBuffer *);
GstBuffer *gst_buffer_new_allocate(gpointer, gsize, gpointer);
void gst_buffer_set_size(GstBuffer *, gsize);
gint64 gst_clock_get_time(GstClock *);
gint64 gst_util_get_timestamp(void);
gint64 gst_util_uint64_scale(guint64, gint64, gint64, gint64, gint64, gint64);
gpointer gst_mini_object_ref(gpointer);
void gst_mini_object_unref(gpointer);
void gst_debug_log(GstDebugCategory *, GstDebugLevel, const gchar *, const gchar *,
                   gint, gpointer, const gchar *, ...);
gint gst_debug_category_get_threshold(GstDebugCategory *);
const gchar *gst_debug_category_get_name(GstDebugCategory *);
const gchar *gst_debug_message_get(GstDebugMessage *);
void gst_debug_add_log_function(gpointer, gpointer, gpointer);
void gst_debug_remove_log_function(gpointer);
GstDebugCategory *_gst_debug_category_new(const gchar *, guint, const gchar *);
void _gst_debug_register_funcptr(gpointer, const gchar *);
void _gst_debug_dump_mem(void);
gchar *gst_caps_to_string(GstCaps *);
GstCaps *gst_caps_from_string(const gchar *);
GstCaps *gst_caps_ref(GstCaps *);
gchar *gst_structure_to_string(const GstStructure *);
gboolean gst_structure_has_name(const GstStructure *, const gchar *);
GstStructure *gst_caps_get_structure(GstCaps *, guint);
GType gst_element_get_type(void);
GType gst_object_get_type(void);
GType gst_pad_get_type(void);
GType gst_message_get_type(void);
GType gst_query_get_type(void);
GType gst_event_get_type(void);
GType gst_tag_list_get_type(void);
GType gst_push_src_get_type(void);
GType gst_base_src_get_type(void);
gboolean gst_element_register(GstPlugin *, const gchar *, guint, GType);
gboolean gst_plugin_register_static(gint, gint, const gchar *, const gchar *,
                                    gpointer, const gchar *, const gchar *,
                                    const gchar *, const gchar *, const gchar *);
void gst_element_class_add_pad_template(gpointer, GstPadTemplate *);
void gst_element_class_set_static_metadata(gpointer, const gchar *, const gchar *,
                                           const gchar *, const gchar *);
GstPadTemplate *gst_static_pad_template_get(GstStaticPadTemplate *);
GstPad *gst_pad_new_from_static_template(GstStaticPadTemplate *, const gchar *);
GstPad *gst_pad_new_from_template(GstPadTemplate *, const gchar *);
void gst_pad_set_event_function_full(GstPad *, GstPadEventFunction, gpointer, gpointer);
void gst_pad_set_query_function_full(GstPad *, GstPadQueryFunction, gpointer, gpointer);
void gst_pad_set_activatemode_function_full(GstPad *, gpointer, gpointer, gpointer);
void gst_pad_use_fixed_caps(GstPad *);
gboolean gst_element_add_pad(gpointer, GstPad *);
GstPad *gst_element_get_static_pad(GstElement *, const gchar *);
GstPad *gst_element_get_request_pad(GstElement *, const gchar *, ...);
GstPad *gst_element_get_request_pad_simple(GstElement *, const gchar *);
GstFlowReturn gst_pad_push(GstPad *, GstBuffer *);
gboolean gst_pad_push_event(GstPad *, GstEvent *);
gboolean gst_pad_link(GstPad *, GstPad *);
gboolean gst_pad_unlink(GstPad *, GstPad *);
gpointer gst_pad_get_element_private(GstPad *);
GstCaps *gst_pad_get_current_caps(GstPad *);
gboolean gst_pad_peer_query(GstPad *, GstQuery *);
gboolean gst_pad_peer_query_position(gpointer, GstFormat, gint64 *);
gboolean gst_pad_peer_query_duration(gpointer, GstFormat, gint64 *);
gboolean gst_pad_peer_query_accept_caps(GstPad *, GstCaps *);
gboolean gst_pad_query_default(GstPad *, GstObject *, GstQuery *);
gboolean gst_pad_event_default(GstPad *, GstObject *, GstEvent *);
gulong gst_pad_add_probe(GstPad *, GstPadProbeType, GstPadProbeFunction, gpointer, gpointer);
void gst_pad_remove_probe(GstPad *, gulong);
GstElement *gst_element_factory_make(const gchar *, const gchar *);
void gst_object_unref(gpointer);
void gst_object_set_name(gpointer, const gchar *);
void gst_bin_add(GstBin *, GstElement *);
void gst_bin_add_many(GstBin *, ...);
void gst_bin_remove_many(GstBin *, ...);
gpointer gst_bin_get_by_name(GstBin *, const gchar *);
gpointer gst_bin_iterate_elements(GstBin *);
gpointer gst_bin_iterate_sorted(GstBin *);
gpointer gst_element_iterate_sink_pads(gpointer);
GstStateChangeReturn gst_element_set_state(GstElement *, GstState);
void gst_element_message_full(gpointer, gint, GQuark, gint, gchar *, gchar *,
                              const gchar *, const gchar *, gint);
GQuark gst_stream_error_quark(void);
GQuark gst_resource_error_quark(void);
GQuark gst_uri_error_quark(void);
void g_set_error_literal(GError **, GQuark, gint, const gchar *);
gchar *gst_event_type_get_name(gint);
gchar *gst_message_type_get_name(gpointer);
gchar *gst_query_type_get_name(gpointer);
GstStructure *gst_event_get_structure(GstEvent *);
GstStructure *gst_query_get_structure(GstQuery *);
GstStructure *gst_message_get_structure(GstMessage *);
gchar *gst_tag_list_to_string(gpointer);
void gst_event_parse_caps(GstEvent *, GstCaps **);
void gst_event_parse_stream_start(GstEvent *, gpointer);
void gst_event_parse_qos(GstEvent *, gpointer, gdouble *, GstClockTimeDiff *, GstClockTime *);
GstEvent *gst_event_new_segment(gpointer);
void gst_segment_init(gpointer, GstFormat);
void gst_query_parse_latency(GstQuery *, gboolean *, GstClockTime *, GstClockTime *);
void gst_query_set_latency(GstQuery *, gboolean, GstClockTime, GstClockTime, GstClockTime, GstClockTime);
GstMessage *gst_message_new_latency(gpointer);
gboolean gst_element_post_message(gpointer, GstMessage *);
GstBufferPool *gst_buffer_pool_new(void);
gpointer gst_buffer_pool_get_config(GstBufferPool *);
void gst_buffer_pool_config_set_params(gpointer, GstCaps *, guint, guint, guint);
void gst_buffer_pool_config_set_allocator(gpointer, GstAllocator *, GstAllocationParams *);
void gst_buffer_pool_set_config(GstBufferPool *, gpointer);
void gst_buffer_pool_set_active(GstBufferPool *);
GstFlowReturn gst_buffer_pool_acquire_buffer(GstBufferPool *, GstBuffer **, gpointer);
void gst_allocation_params_init(GstAllocationParams *);
gpointer gst_collect_pads_new(void);
void gst_collect_pads_set_function(GstCollectPads *, GstCollectPadsFunction, gpointer);
guint gst_collect_pads_add_pad(GstCollectPads *, GstPad *, guint, gpointer, gboolean);
void gst_collect_pads_remove_pad(GstCollectPads *, GstPad *);
void gst_collect_pads_set_waiting(GstCollectPads *, guint, gboolean);
void gst_collect_pads_start(GstCollectPads *);
void gst_collect_pads_stop(GstCollectPads *);
GstBuffer *gst_collect_pads_pop(GstCollectPads *, gpointer);
GstBuffer *gst_collect_pads_peek(GstCollectPads *, gpointer);
void gst_base_src_set_format(gpointer, GstFormat);
void gst_base_src_set_live(gpointer, gboolean);
gchar *gst_uri_get_protocol(const gchar *);
gchar *gst_uri_get_location(const gchar *);

/* complete views (members used by the export) */
struct _GstBaseSrc { GstElement element; guint8 _pad[128]; };
struct _GstPushSrc { struct _GstBaseSrc base_src; guint8 _pad[64]; };

/* GST_VIDEO_FORMAT_* come from the dumped GstVideoFormat enum */
#endif /* G3_GST_H */
