/* GATE SCAFFOLD ONLY - see gst/gst.h.  Minimal gstcollectpads stand-in. */
#ifndef G2_GATE_GST_COLLECTPADS_H
#define G2_GATE_GST_COLLECTPADS_H
#include <gst/gst.h>
typedef struct _GstCollectPads GstCollectPads;
typedef struct _GstCollectData {
    GstCollectPads *collect; GstPad *pad; GstBuffer *buffer;
    void *pos, *segment; int state; void *priv;
} GstCollectData;
GstCollectPads *gst_collect_pads_new(void);
void *gst_collect_pads_add_pad(GstCollectPads *p, GstPad *pad, int size, void *freefn, int lock);
void gst_collect_pads_set_function(GstCollectPads *p, void *fn, void *data);
void gst_collect_pads_set_event_function(GstCollectPads *p, void *fn, void *data);
void gst_collect_pads_set_query_function(GstCollectPads *p, void *fn, void *data);
void gst_collect_pads_set_clip_function(GstCollectPads *p, void *fn, void *data);
void gst_collect_pads_start(GstCollectPads *p);
void gst_collect_pads_stop(GstCollectPads *p);
gboolean gst_collect_pads_query_default(GstCollectPads *p, GstCollectData *d, GstQuery *q, gpointer x);
#endif /* G2_GATE_GST_COLLECTPADS_H */
