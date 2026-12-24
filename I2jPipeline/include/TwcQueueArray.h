/* TwcQueueArray.h -- reconstructed from DWARF (original:
 * ../I2jGstLib/TwcQueueArray.h, decl lines 27..29).
 *
 * Purpose: lock-free-friendly circular pointer queue (a vendored copy of
 * GStreamer base's GstQueueArray).  Used by TwcQueue.c (the TWC "twcqueue"
 * element) as its buffer ring.  Fixed-capacity ring that grows 1.5x on
 * overflow; supports mid-ring removal (gst_queue_array_drop_element) and
 * search (gst_queue_array_find).
 *
 * Binary traceability: I2JPipeline.exe, CU ../I2jGstLib/TwcQueueArray.c
 * (9 functions at 0x00459f8c..0x0045a413).  Struct layout = DWARF
 * "struct _GstQueueArray" (size 20).
 */
#ifndef TWC_QUEUE_ARRAY_H
#define TWC_QUEUE_ARRAY_H

#include <glib.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif



/* --- API (function traceability in src/TwcQueueArray.c) ------------------ */
void      gst_queue_array_init(GstQueueArray *array, guint initial_size);
GstQueueArray * gst_queue_array_new(guint initial_size);
gpointer  gst_queue_array_pop_head(GstQueueArray *array);
void      gst_queue_array_push_tail(GstQueueArray *array, gpointer data);
gboolean  gst_queue_array_is_empty(GstQueueArray *array);
void      gst_queue_array_clear(GstQueueArray *array);
void      gst_queue_array_free(GstQueueArray *array);
void      gst_queue_array_drop_element(GstQueueArray *array, guint idx);
guint     gst_queue_array_find(GstQueueArray *array, GCompareFunc func, gpointer data);

#ifdef __cplusplus
}
#endif
#endif /* TWC_QUEUE_ARRAY_H */
