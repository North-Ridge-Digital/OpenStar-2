/* stubs/gst/gst.h -- SYNTAX-GATE STUB.  NOT original code and NOT an SDK.
 *
 * Minimal GStreamer 1.x declaration shim for `gcc -fsyntax-only` of the
 * reconstructed sources (the binary was built against
 * C:/MinGW/include/gstreamer-1.0).  Struct sizes/offsets follow the DWARF
 * records in include_raw/hd/types_external.h (GstElement 184, GstBaseSink 464,
 * GstBaseTransform 392, GstCollectData 144, GstObject 64, ...).  Do not
 * link against this.
 */
#ifndef STUB_GST_GST_H
#define STUB_GST_GST_H

#include <glib.h>

typedef gint64  GstClockTime;
typedef gint64  GstClockTimeDiff;
typedef gint    GstFormat;
typedef gint    GstStateChange;
typedef gint    GstStateChangeReturn;
typedef gint    GstEventType;
typedef gint    GstQueryType;
typedef gint    GstFlowReturn;
typedef guint32 GstPadProbeType;
typedef gint    GstPadProbeReturn;
typedef gint    GstPadLinkReturn;
typedef enum { GST_PAD_UNKNOWN = 0, GST_PAD_SRC = 1, GST_PAD_SINK = 2 } GstPadDirection;
typedef enum {
  GST_ITERATOR_DONE = 1,
  GST_ITERATOR_OK = 2,
  GST_ITERATOR_RESYNC = 3,
  GST_ITERATOR_ERROR = 4
} GstIteratorResult;
typedef enum {
  GST_MAP_READ     = 1,
  GST_MAP_WRITE    = 2,
  GST_MAP_READWRITE = 3
} GstMapFlags;

/* opaque forwards */
typedef struct _GstMiniObject GstMiniObject;
typedef struct _GstMemory GstMemory;
typedef struct _GstCollectPads GstCollectPads;
typedef struct _GstPad GstPad;
typedef struct _GstPadTemplate GstPadTemplate;
typedef gint GstPadPresence;
#define GST_PAD_ALWAYS    0
#define GST_PAD_SOMETIMES 1
#define GST_PAD_REQUEST   2
typedef struct _GstCaps GstCaps;
typedef struct _GstStructure GstStructure;
typedef struct _GstEvent GstEvent;
typedef struct _GstQuery GstQuery;
typedef struct _GstBufferPool GstBufferPool;
typedef struct _GstBus GstBus;
typedef struct _GstMessage GstMessage;
typedef struct _GstClock GstClock;
typedef struct _GstIterator GstIterator;
typedef struct _GstPlugin GstPlugin;
typedef struct _GstBaseSink GstBaseSink;
typedef struct _GstBaseTransform GstBaseTransform;
typedef struct _GstStaticPadTemplate {
  const gchar *name_template;
  GstPadDirection direction;
  GstPadPresence presence;
  GstCaps *static_caps;
} GstStaticPadTemplate;
typedef struct _GstDebugCategory GstDebugCategory;
struct _GstDebugCategory { gint threshold; };
typedef struct _GstClockID_private *GstClockID;

/* ---- miniobject / object hierarchies ---------------------------------- */
struct _GstMiniObject {
  GType type;
  gint refcount;
  gint lockstate;
  guint flags;
  GstMiniObject *(*copy)(const GstMiniObject *);
  void (*dispose)(GstMiniObject *);
  gboolean (*free)(GstMiniObject *);
  gpointer _gst_reserved;
};

typedef struct _GstObject {
  GObject object;              /* +0  (12) */
  GMutex lock;                 /* +12 */
  gchar *name;                 /* +20 */
  struct _GstObject *parent;   /* +24 */
  guint32 flags;               /* +28 */
  GList *control_bindings;     /* +32 */
  guint64 control_rate;        /* +40 */
  guint64 last_sync;           /* +48 */
  gpointer _gst_reserved[2];   /* +56 */
} GstObject;                                        /* size 64 */
typedef struct _GstObjectClass {
  GObjectClass parent_class;
} GstObjectClass;

typedef struct _GstElement {
  GstObject object;            /* +0   */
  GRecMutex state_lock;        /* +64  */
  GCond state_cond;            /* +76  */
  guint state_cookie;          /* +88  */
  gint target_state;           /* +92  */
  gint current_state;          /* +96  */
  gint next_state;             /* +100 */
  gint pending_state;          /* +104 */
  gint last_return;            /* +108 */
  struct _GstBus *bus;         /* +112 */
  struct _GstClock *clock;     /* +116 */
  GstClockTime base_time;      /* +120 */
  GstClockTime start_time;     /* +128 */
  guint16 numpads;             /* +136 */
  GList *pads;                 /* +140 */
  guint16 numsrcpads;          /* +144 */
  GList *srcpads;              /* +148 */
  guint16 numsinkpads;         /* +152 */
  GList *sinkpads;             /* +156 */
  guint32 pads_cookie;         /* +160 */
  gpointer _gst_reserved[4];   /* +164 */
} GstElement;                                       /* size 184 */

typedef struct _GstElementClass {
  GstObjectClass parent_class;
  void *metadata;
  void *elementfactory;
  GList *padtemplates;
  gint numpadtemplates;
  guint pad_templ_cookie;
  void (*pad_added)(GstElement *, struct _GstPad *);
  void (*pad_removed)(GstElement *, struct _GstPad *);
  void (*no_more_pads)(GstElement *);
  struct _GstPad *(*request_new_pad)(GstElement *, struct _GstPadTemplate *,
                                     const gchar *, const struct _GstCaps *);
  void (*release_pad)(GstElement *, struct _GstPad *);
  gint get_state;
  gint set_state;
  gint (*change_state)(GstElement *, gint);
  void *state_changed;
  void *set_bus;
  void *provide_clock;
  void *set_clock;
  void *send_event;
  void *query;
  void *post_message;
  gpointer _gst_reserved[4];
} GstElementClass;                                  /* size 248 */

typedef struct _GstBin {
  GstElement element;
  /* remaining members unused by the reconstruction */
  gpointer _pad[16];
} GstBin;                                           /* size 248 */
typedef struct _GstBinClass { GstElementClass parent_class; } GstBinClass;

/* ---- pads / caps / buffers -------------------------------------------- */
typedef struct _GstTagList GstTagList;

#define GST_PAD_LINK_OK 0
typedef gint GstFlowReturn_dummy2;
#define GST_FLOW_OK             0
#define GST_FLOW_ERROR          -1
#define GST_FLOW_NOT_NEGOTIATED -4
#define GST_PAD_PROBE_DROP  0
#define GST_PAD_PROBE_OK    1
#define GST_PAD_PROBE_REMOVE 2
#define GST_PAD_PROBE_TYPE_BUFFER (1u << 4)
typedef struct _GstPadProbeInfo {
  GstPadProbeType type;
  guint64 offset;
  guint size;
  gpointer data;
} GstPadProbeInfo;

typedef struct _GstBuffer {
  GstMiniObject miniobject;    /* +0  */
  GstBufferPool *pool;         /* +24 */
  guint64 padding_dummy;       /* (+28 filler to the DWARF offsets) */
  GstClockTime pts;            /* +40 */
  GstClockTime dts;            /* +48 */
  GstClockTime duration;       /* +56 */
  GstClockTime dummy2;         /* +64 */
  gpointer _priv[8];
} GstBuffer;

typedef struct _GstMapInfo {
  GstMemory *memory;           /* (opaque) */
  guint flags;
  guint8 *data;
  gsize size;
  gsize maxsize;
  gpointer user_data[4];
} GstMapInfo;

typedef struct _GstPadClass { GstObjectClass parent_class; } GstPadClass;
struct _GstPad {
  GstObject object;
  gpointer _priv[32];
};

typedef struct _GstSegment {
  GstFormat format;
  gint64 base;
  gint64 offset;
  gint64 start;
  gint64 stop;
  gint64 time;
  gint64 position;
  gint64 duration;
  gdouble rate;
  gdouble applied_rate;
  gint flags;
  gpointer _priv;
} GstSegment;

typedef struct _GstAllocationParams {
  gint flags;
  gsize align;
  gsize prefix;
  gsize padding;
  gpointer _gst_reserved[4];
} GstAllocationParams;

/* ---- meta (needed by reconstructed GstMeta-based headers) -------------- */
typedef struct _GstMeta GstMeta;
typedef struct _GstMetaInfo GstMetaInfo;
struct _GstMeta {
  GstMetaInfo *info;
  guint flags;
  GstMiniObject *parent;
  gpointer user_data;
};
struct _GstMetaInfo {
  GType api;
  GType type;
  guint size;
  gpointer init_func, free_func, transform_func;
  gpointer _gst_reserved;
};

/* ---- collectpads ------------------------------------------------------ */
typedef struct _GstCollectData {
  GstCollectPads *collect;
  GstPad *pad;
  GstBuffer *buffer;
  guint pos;
  GstSegment segment;
  gint state;
  gpointer priv;
  gpointer _gst_reserved[2];
} GstCollectData;
typedef struct _GstCollectPads {
  GstObject object;
  GSList *data;
  GRecMutex stream_lock;
  gpointer priv;
  gpointer _gst_reserved[2];
} GstCollectPads;

/* ---- misc ------------------------------------------------------------ */
#define GST_STATE_CHANGE_SUCCESS             1
#define GST_STATE_CHANGE_ASYNC               2
#define GST_STATE_CHANGE_NO_PREROLL          3
#define GST_STATE_CHANGE_FAILURE             0
#define GST_STATE_CHANGE_NULL_TO_READY      10
#define GST_STATE_CHANGE_READY_TO_PAUSED    19
#define GST_STATE_CHANGE_PAUSED_TO_PLAYING  28
#define GST_STATE_CHANGE_PLAYING_TO_PAUSED  26
#define GST_STATE_CHANGE_PAUSED_TO_READY    25
#define GST_STATE_CHANGE_READY_TO_NULL      22

#define GST_EVENT_LATENCY  (39)
#define GST_EVENT_CAPS     (40)

#define GST_QUERY_POSITION  3
#define GST_QUERY_DURATION  4
#define GST_QUERY_LATENCY   7
#define GST_QUERY_SEEKING   9

#define GST_FORMAT_TIME  3

typedef struct _GstQuery_dummy { GstQueryType type; } GstQuery_shape;
struct _GstQuery { GstQueryType type; gpointer _pad[8]; };
struct _GstEvent { GstEventType type; gpointer _pad[8]; };
struct _GstCaps { gpointer _pad[8]; };

/* value type helpers seen in the decompilation */
extern GType __gst_structure_type;
extern guint __gst_debug_min;

/* ---- macros ----------------------------------------------------------- */
#define GST_IS_PAD(p)          (1)
#define GST_OBJECT_NAME(o)     (((GstObject *)(o))->name)
#define GST_BUFFER_FLAG_DELTA_UNIT 0x2000
#define G_PARAM_READABLE       1
#define G_PARAM_WRITABLE       2
#define G_PARAM_STATIC_STRINGS 224   /* 227 == READABLE|WRITABLE|STATIC_STRINGS */

/* ---- API used by the reconstruction (standard signatures) ------------- */
GType gst_element_get_type(void);
GType gst_object_get_type(void);
GType gst_pad_get_type(void);
GType gst_bin_get_type(void);
GType gst_base_sink_get_type(void);
GType gst_base_transform_get_type(void);
GType gst_fraction_get_type(void);
GType gst_bitmask_get_type(void);

gboolean gst_plugin_register_static(gint major, gint minor, const gchar *name,
                                    const gchar *desc, gpointer init,
                                    const gchar *version, const gchar *license,
                                    const gchar *source, const gchar *pkg,
                                    const gchar *origin);
gboolean gst_element_register(GstPlugin *plugin, const gchar *name,
                              guint rank, GType type);
GstElement *gst_element_factory_make(const gchar *factory,
                                     const gchar *name);
void gst_element_class_set_static_metadata(GstElementClass *klass,
    const gchar *longname, const gchar *klassification, const gchar *desc,
    const gchar *author);
void gst_element_class_add_pad_template(GstElementClass *klass,
                                        GstPadTemplate *tmpl);
GstPadTemplate *gst_static_pad_template_get(GstStaticPadTemplate *tmpl);
gboolean gst_element_add_pad(GstElement *e, GstPad *pad);
gboolean gst_element_remove_pad(GstElement *e, GstPad *pad);
gboolean gst_bin_add(GstBin *bin, GstElement *e);
gboolean gst_bin_add_many(GstBin *bin, GstElement *e, ...);
GstPad *gst_element_get_static_pad(GstElement *e, const gchar *name);
GstPad *gst_element_get_request_pad(GstElement *e, const gchar *name, ...);
GstIterator *gst_element_iterate_sink_pads(GstElement *e);
void gst_element_message_full_with_details(GstElement *e, gint type,
    GQuark domain, gint code, gchar *text, gchar *debug, const gchar *file,
    const gchar *function, gint line);
GQuark gst_stream_error_quark(void);

GstPad *gst_pad_new_from_static_template(GstStaticPadTemplate *tmpl,
                                         const gchar *name);
GstPad *gst_pad_new_from_template(GstPadTemplate *tmpl, const gchar *name);
void gst_pad_use_fixed_caps(GstPad *pad);
void gst_pad_set_chain_function_full(GstPad *pad, gpointer fn, gpointer data,
                                     gpointer notify);
void gst_pad_set_event_function_full(GstPad *pad, gpointer fn, gpointer data,
                                     gpointer notify);
void gst_pad_set_query_function_full(GstPad *pad, gpointer fn, gpointer data,
                                     gpointer notify);
gboolean gst_pad_set_active(GstPad *pad);
GstFlowReturn gst_pad_push(GstPad *pad, GstBuffer *buf);
gboolean gst_pad_push_event(GstPad *pad, GstEvent *ev);
gboolean gst_pad_send_event(GstPad *pad, GstEvent *ev);
gboolean gst_pad_event_default(GstPad *pad, GstObject *parent, GstEvent *ev);
gboolean gst_pad_query_default(GstPad *pad, GstObject *parent, GstQuery *q);
gboolean gst_pad_peer_query(GstPad *pad, GstQuery *q);
GstCaps *gst_pad_get_current_caps(GstPad *pad);
GstPadDirection gst_pad_get_direction(GstPad *pad);
GstPadLinkReturn gst_pad_link(GstPad *src, GstPad *sink);
gulong gst_pad_add_probe(GstPad *pad, GstPadProbeType types, gpointer cb,
                         gpointer data, gpointer notify);
GstPad *gst_ghost_pad_new(const gchar *name, GstPad *target);
gboolean gst_element_link(GstElement *a, GstElement *b);
gboolean gst_element_link_many(GstElement *a, ...);

GstBuffer *gst_buffer_new_allocate(GstBufferPool *pool, gsize size,
                                   GstAllocationParams *params);
gboolean gst_buffer_map(GstBuffer *buf, GstMapInfo *info, GstMapFlags flags);
void gst_buffer_unmap(GstBuffer *buf, GstMapInfo *info);
void gst_buffer_resize(GstBuffer *buf, gssize off, gsize size);
gsize gst_buffer_get_size(GstBuffer *buf);
void gst_mini_object_unref(GstMiniObject *o);
gpointer gst_mini_object_ref(GstMiniObject *o);
gpointer gst_mini_object_make_writable(GstMiniObject *o);
gboolean gst_mini_object_replace(GstMiniObject **old, GstMiniObject *newv);

GstBufferPool *gst_buffer_pool_new(void);
GstStructure *gst_buffer_pool_get_config(GstBufferPool *pool);
void gst_buffer_pool_config_set_params(GstStructure *config, gpointer caps,
                                       guint size, guint min, guint max);
void gst_buffer_pool_config_set_allocator(GstStructure *config,
                                          gpointer allocator,
                                          GstAllocationParams *params);
gboolean gst_buffer_pool_set_config(GstBufferPool *pool, GstStructure *c);
gboolean gst_buffer_pool_set_active(GstBufferPool *pool, gboolean active);
GstFlowReturn gst_buffer_pool_acquire_buffer(GstBufferPool *pool,
                                             GstBuffer **buf, gpointer params);
void gst_allocation_params_init(GstAllocationParams *p);
void gst_object_set_name(GstObject *o, const gchar *name);
void gst_object_unref(gpointer o);
gpointer gst_object_get_parent(GstObject *o);

GstCaps *gst_caps_new_simple(const gchar *name, const gchar *f, ...);
GstCaps *gst_caps_from_string(const gchar *s);
gchar *gst_caps_to_string(GstCaps *caps);
gboolean gst_caps_is_fixed(GstCaps *caps);
GstStructure *gst_caps_get_structure(GstCaps *caps, guint idx);

GstEvent *gst_event_new_caps(GstCaps *caps);
GstEvent *gst_event_new_segment(const GstSegment *seg);
void gst_event_parse_caps(GstEvent *ev, GstCaps **caps);
void gst_event_parse_latency(GstEvent *ev, gboolean *live, GstClockTime *min,
                             GstClockTime *max);
void gst_segment_init(GstSegment *s, GstFormat fmt);
GstClockTime gst_segment_to_running_time(GstSegment *s, GstFormat fmt,
                                         GstClockTime t);
GstClockTime gst_util_uint64_scale(GstClockTime v, GstClockTime num,
                                   GstClockTime den);

void gst_query_parse_seeking(GstQuery *q, GstFormat *fmt, gboolean *seekable,
                             gint64 *start, gint64 *stop);
void gst_query_set_seeking(GstQuery *q, GstFormat fmt, gboolean seekable,
                           gint64 start, gint64 stop);
void gst_query_parse_latency(GstQuery *q, gboolean *live, GstClockTime *min,
                             GstClockTime *max);
void gst_query_set_latency(GstQuery *q, gboolean live, GstClockTime min,
                           GstClockTime max);

GstClockTime gst_clock_get_time(GstClock *c);
GstClockTime gst_base_sink_get_latency(GstBaseSink *sink);
GstClockTime gst_base_sink_get_ts_offset(GstBaseSink *sink);
void gst_base_sink_set_sync(GstBaseSink *sink, gboolean sync);
gpointer gst_system_clock_obtain(void);

gboolean gst_structure_get_int(GstStructure *s, const gchar *f, gint *v);
const gchar *gst_structure_get_string(GstStructure *s, const gchar *f);
const gchar *gst_structure_get_name(GstStructure *s);
gboolean gst_structure_has_field(GstStructure *s, const gchar *f);
GValue *gst_structure_get_value(GstStructure *s, const gchar *f);
GstStructure *gst_structure_copy(GstStructure *s);
void gst_structure_free(GstStructure *s);

void gst_value_set_fraction(GValue *v, gint num, gint den);
gint gst_value_get_fraction_numerator(const GValue *v);
gint gst_value_get_fraction_denominator(const GValue *v);
void gst_value_set_structure(GValue *v, GstStructure *s);
GstStructure *gst_value_get_structure(const GValue *v);
GParamSpec *gst_param_spec_fraction(const gchar *name, const gchar *nick,
                                    const gchar *blurb, gint min_num,
                                    gint min_den, gint max_num, gint max_den,
                                    gint num, gint den, guint flags);

GstIteratorResult gst_iterator_next(GstIterator *it, GValue *item);
void gst_iterator_resync(GstIterator *it);
void gst_iterator_free(GstIterator *it);

void gst_debug_log(GstDebugCategory *cat, gint level, const gchar *file,
                   const gchar *func, gint line, gpointer obj,
                   const gchar *fmt, ...);
gpointer _gst_debug_category_new(const gchar *name, gint flags,
                                 const gchar *desc);
void _gst_debug_register_funcptr(gpointer fn, const gchar *name);
const gchar *_gst_element_error_printf(const gchar *fmt, ...);

/* collectpads */
GstCollectPads *gst_collect_pads_new(void);
void gst_collect_pads_set_function(GstCollectPads *pads, gpointer fn,
                                   gpointer user);
void gst_collect_pads_set_event_function(GstCollectPads *pads, gpointer fn,
                                         gpointer user);
void gst_collect_pads_set_clip_function(GstCollectPads *pads, gpointer fn,
                                        gpointer user);
GstCollectData *gst_collect_pads_add_pad(GstCollectPads *pads, GstPad *pad,
                                         guint size, gpointer destroy,
                                         gboolean lock);
void gst_collect_pads_remove_pad(GstCollectPads *pads, GstPad *pad);
void gst_collect_pads_set_waiting(GstCollectPads *pads, GstCollectData *data,
                                  gboolean wait);
GstBuffer *gst_collect_pads_pop(GstCollectPads *pads, GstCollectData *data);
void gst_collect_pads_start(GstCollectPads *pads);
void gst_collect_pads_stop(GstCollectPads *pads);
gboolean gst_collect_pads_event_default(GstCollectPads *pads,
                                        GstCollectData *data, GstEvent *ev,
                                        gboolean handled);

/* base class shapes (offsets matter only for the vtable stores) */
struct _GstBaseSink {
  GstElement element;                  /* +0   */
  GstPad *sinkpad;                     /* +184 */
  gpointer _rest[70];
};                                                               /* 464 */
typedef struct _GstBaseSinkClass {
  GstElementClass parent_class;
  gpointer get_caps, set_caps, fixate, activate_pull, get_times;
  gpointer propose_allocation;
  gboolean (*start)(GstBaseSink *);
  gboolean (*stop)(GstBaseSink *);
  gpointer unlock, unlock_stop;
  gboolean (*query)(GstBaseSink *, GstQuery *);
  gboolean (*event)(GstBaseSink *, GstEvent *);
  gpointer wait_event, prepare, prepare_list, preroll;
  GstFlowReturn (*render)(GstBaseSink *, GstBuffer *);
  gpointer render_list;
  gpointer _gst_reserved[8];
} GstBaseSinkClass;                                               /* 400 */
typedef struct _GstBaseTransformClass {
  GstElementClass parent_class;
  gpointer passthrough_on_same_caps, transform_ip_on_passthrough;
  gpointer transform_caps, fixate_caps, accept_caps, set_caps, query;
  gpointer decide_allocation, filter_meta, propose_allocation, transform_size;
  gpointer get_unit_size, start, stop, sink_event, src_event;
  gpointer prepare_output_buffer, copy_metadata, transform_meta;
  gpointer before_transform, transform;
  GstFlowReturn (*transform_ip)(GstBaseTransform *, GstBuffer *);
  gpointer _gst_reserved[8];
} GstBaseTransformClass;                                          /* 416 */
struct _GstBaseTransform {
  GstElement element;
  gpointer _rest[52];
};                                                                /* 392 */
typedef struct _GstBaseTransform_dummy_unused { int unused; } GstBaseTransform_dummy_unused;

#endif /* STUB_GST_GST_H */
