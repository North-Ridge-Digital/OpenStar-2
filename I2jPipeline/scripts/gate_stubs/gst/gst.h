/* GATE SCAFFOLD ONLY - NOT part of the reconstructed source.  Minimal
 * GStreamer-1.0 stand-in for `gcc -fsyntax-only` of the group-2 CUs.
 * Struct shapes follow the DWARF member dumps (include_raw/types_external.h);
 * member types are compile-check guesses.  The real include set is
 * documented in the group-2 report. */
#ifndef G2_GATE_GST_H
#define G2_GATE_GST_H

#include <glib.h>

typedef struct _GstClock GstClock;
typedef struct _GstBufferPool GstBufferPool;
typedef struct _GstDebugCategory GstDebugCategory;
typedef struct _GstStructure GstStructure;
typedef unsigned long gulong;
typedef guint64 GstClockTime;
typedef gint64 GstClockTimeDiff;
typedef enum { GST_BUFFER_FLAG_NONE = 0 } GstBufferFlags;

typedef struct _GstMiniObject {
    GType type; gint refcount, lockstate, flags;
    void *copy, *dispose, *free; guint n_qdata; void *qdata;
} GstMiniObject;
typedef struct _GstMeta { int flags; const struct _GstMetaInfo *info; } GstMeta;
typedef struct _GstMetaInfo GstMetaInfo;
typedef struct _GstBuffer {
    GstMiniObject mini_object;
    void *pool; gint64 pts, dts, duration; guint64 offset, offset_end;
} GstBuffer;
typedef struct _GstCaps GstCaps;
typedef struct _GstEvent GstEvent;
typedef struct _GstQuery GstQuery;
typedef struct _GstObject { GObject object; void *lock, *name, *parent; } GstObject;
typedef struct _GstElement { GstObject object; } GstElement;
typedef struct _GstElementClass { GObjectClass parent_class; } GstElementClass;
typedef struct _GstPad { GstObject object; } GstPad;
typedef struct _GstMapInfo { void *memory; int flags; void *data; size_t size, maxsize, user_data; } GstMapInfo;
typedef struct _GstStaticPadTemplate { const char *name_template; int dir, presence; void *caps; } GstStaticPadTemplate;
typedef struct _GstPadTemplate { GstObject object; } GstPadTemplate;
typedef struct _GstPadProbeInfo { int type; unsigned long id; void *data; guint64 offset; unsigned int size; } GstPadProbeInfo;
typedef enum { GST_PAD_PROBE_OK = 0, GST_PAD_PROBE_REMOVE = 1 } GstPadProbeReturn;
typedef enum { GST_STATE_CHANGE_FAILURE = 0, GST_STATE_CHANGE_SUCCESS = 1 } GstStateChangeReturn;
typedef int GstStateChange;
typedef struct _GstSegment { gdouble rate; gint64 position; } GstSegment;
typedef enum { GST_FLOW_OK = 0, GST_FLOW_NOT_LINKED = -1, GST_FLOW_ERROR = -5 } GstFlowReturn;
typedef enum { GST_META_FLAG_NONE = 0 } GstMetaFlags;

extern GType __gst_buffer_type;
extern guint __gst_debug_min;
void gst_debug_log(GstDebugCategory *cat, int lvl, const char *file,
                   const char *fn, int line, void *obj, const char *fmt, ...);
GstDebugCategory *_gst_debug_category_new(const char *name, int color, const char *desc);
void _gst_debug_register_funcptr(void *fn, const char *name);
GType gst_meta_api_type_register(const gchar *api_name, const gchar *const tags[]);
const GstMetaInfo *gst_meta_register(GType api, const gchar *name, gsize size,
                                     void *initfn, void *freefn, void *transfn);
GstMeta *gst_buffer_add_meta(GstBuffer *b, const GstMetaInfo *info, void *params);
void gst_mini_object_ref(void *o);
void gst_mini_object_unref(void *o);
void gst_mini_object_replace(void **old, void *n);
GstBuffer *gst_buffer_new(void);
gboolean gst_buffer_map(GstBuffer *b, void *info, int flags);
void gst_buffer_unmap(GstBuffer *b, void *info);
GstPad *gst_pad_new_from_static_template(void *tmpl, const char *name);
GstPad *gst_pad_new_from_template(void *tmpl, const char *name);
void gst_element_add_pad(GstElement *e, GstPad *p);
void gst_element_remove_pad(GstElement *e, GstPad *p);
void *gst_element_get_type(void);
void *gst_pad_get_type(void);
void *gst_object_get_type(void);
void *gst_element_class_get_pad_template(void *klass, const char *name);
void *gst_static_pad_template_get(void *tmpl);
void gst_element_class_add_pad_template(void *klass, void *tmpl);
void gst_element_class_set_static_metadata(void *klass, const char *n, const char *k, const char *d, const char *a);
GstPad *gst_element_get_static_pad(GstElement *e, const char *name);
GstPad *gst_element_get_request_pad(GstElement *e, const char *fmt, ...);
void *gst_pad_get_element_private(GstPad *p);
void gst_pad_set_element_private(GstPad *p, void *priv);
void gst_pad_set_active(GstPad *p, int active);
int gst_pad_push(GstPad *p, GstBuffer *b);
gboolean gst_pad_push_event(GstPad *p, GstEvent *e);
gboolean gst_pad_send_event(GstPad *p, GstEvent *e);
void *gst_pad_add_probe(GstPad *p, int mask, void *cb, void *data, void *notify);
GstCaps *gst_pad_get_current_caps(GstPad *p);
GstCaps *gst_pad_get_pad_template_caps(GstPad *p);
gboolean gst_pad_set_query_function_full(GstPad *p, void *fn, void *a, void *b);
void gst_buffer_pool_set_active(GstBufferPool *p, gboolean a);
void gst_object_unref(void *o, ...);
void gst_object_sync_values(void *o, guint64 ts);

#endif /* G2_GATE_GST_H */
