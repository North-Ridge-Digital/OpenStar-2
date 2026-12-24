/* SYNTAX-GATE STUB -- PROVISIONAL.  Owner: the refine group of
 * ../I2jGstLib/mpegtsmux/mpegtsmux.c.  DWARF-derived declarations for syntax
 * checking only; canonical file: include/mpegtsmux.h (wins once present). */
#ifndef STUB_MPEGTSMUX_H
#define STUB_MPEGTSMUX_H

#include <glib.h>
#include <gst/gst.h>

typedef struct TwcMpegTsMux TwcMpegTsMux;
typedef struct MpegTsPadData MpegTsPadData;
struct TwcCcQueue_s;
typedef struct TwcCcQueue_s TwcCcQueue;

/* ../I2jGstLib/mpegtsmux/mpegtsmux.h:137 (size 728) -- the TWC mpegtsmux
 * element ("twcmpegtsmux").  Only do_dual_dpi (+544) is touched outside the
 * mux module; the full member list is owned by include/mpegtsmux.h. */
struct TwcMpegTsMux {
    GstElement parent;        /* +0 */
    unsigned char opaque[540];
    gboolean do_dual_dpi;     /* +544 run two parallel DPI legs */
    unsigned char opaque2[180];
};

/* ../I2jGstLib/mpegtsmux/mpegtsmux.h:281 (size 2376) -- per-pad mux state
 * (opaque here; used only as a parameter type in mpegtsmux_ttxt.c). */
struct MpegTsPadData {
    unsigned char opaque[2376];
};

/* ../I2jGstLib/mpegtsmux/mpegtsmux.c prototypes used across CUs. */
void mpegtsmux_set_bps(TwcMpegTsMux *self, int pid, int bps);
void TwcMpegTsMux_SetCcq(TwcMpegTsMux *self, TwcCcQueue *ccq);
GstBuffer *mpegtsmux_prepare_teletext(GstBuffer *buf, MpegTsPadData *pad_data,
                                      TwcMpegTsMux *mux);

#endif
