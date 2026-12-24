/* TwcMpegUserData.h -- reconstructed from DWARF (original:
 * ../I2jGstLib/TwcMpegUserData.h, decl lines 15..57).
 *
 * Purpose: MPEG-2 video user_data extractor for closed captions + VITC.
 * Hooks the in-house "mpegvideoparse" element's "set-callbacks" signal
 * (callback table type GstMpegvParseCallbacks, declared inside
 * TwcMpegUserData.c) and receives one callback per parsed picture with the
 * user_data payload plus top_field_first / repeat_first_field flags.  Each
 * frame's VBIData_t (CC bytes + VITC words) is timestamped and pushed into a
 * TwcCcQueue via TwcCcQueueSrc_AddVbi, from where mux-side
 * TwcCcQueueConsumer instances pull captions for embedding in the TS.
 *
 * Key data structures:
 *   TwcMpegUserData   - per-video-parser state (VBIData_t ring cursor,
 *                       PTS bookkeeping, stats, trace level).
 *   TwcPtsAndVitc     - last observed PTS/VITC pair (TwcMpeg.h).
 *
 * Binary traceability: I2JPipeline.exe, CU ../I2jGstLib/TwcMpegUserData.c
 * (6 functions at 0x0040a338..0x0040a98d).  Struct = DWARF
 * "struct _twcanon_2eefb" (size 216, offsets DWARF-exact).
 */
#ifndef TWC_MPEG_USER_DATA_H
#define TWC_MPEG_USER_DATA_H

#include <glib.h>
#include <gst/gst.h>
#include "TwcMpeg.h"       /* VBIData_t, TwcPtsAndVitc, TwcMpegParseUserData() */
/* COMPAT pre-declaration (cross-group note): the reconstructed
 * include/TwcCcQueue.h self-references TwcCcQueueSrc before its typedef at
 * TwcCcQueue.h:61; forward-declaring the DWARF struct tag here keeps the
 * include set compiling (C11 allows the later typedef to repeat it). */
#include "TwcCcQueue.h"    /* TwcCcQueueSrc */
#include "TwcCcDebug.h"    /* TwcCcDebug */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif


#ifndef TWCTAG__TwcMpegUserData_DEFINED
#define TWCTAG__TwcMpegUserData_DEFINED
struct _TwcMpegUserData {        /* original TwcMpegUserData.h:15, size 216 */
    VBIData_t        vbi;              /* +0   accumulated frame VBI data  */
    GstClockTime     pts_last;         /* +120 */
    GstClockTime     pts_next;         /* +128 */
    GstClockTime     pts_next_raw;     /* +136 */
    GstClockTime     dur_next_raw;     /* +144 */
    TwcPtsAndVitc    curPtsAndVitc;    /* +152 */
    GstClockTime     pts_last_frame;   /* +168 */
    guint8           top_field_first;  /* +176 */
    guint8           repeat_first_field;/* +177 */
    GstElement *     videoParser;      /* +180 mpegvideoparse we hooked     */
    GMutex *         lock;             /* +184 guards curPtsAndVitc         */
    int              trace_level;      /* +188 (low byte of flags word)     */
    int              num_vitc;         /* +192 */
    int              num_cc;           /* +196 */
    TwcCcQueueSrc *  ccQueueSrc;       /* +200 caption queue fan-in         */
    TwcCcDebug       ccDebug;          /* +204 */
    int              num_cc_in_frame;  /* +212 */
};
#endif /* TWCTAG__TwcMpegUserData_DEFINED */

/* --- API (prototype locations = original header decl lines) -------------- */
void     TwcMpegUserData_Init(TwcMpegUserData *self, TwcCcQueueSrc *ccQueueSrc); /* h:51 */
void     TwcMpegUserData_Destroy(TwcMpegUserData *self);                         /* h:54 */
void     TwcMpegUserData_Start(TwcMpegUserData *self, GstElement *videoParser);  /* h:57 */
void     TwcMpegUserData_Stop(TwcMpegUserData *self);                            /* h:~60 (INFERRED: line not captured) */
gboolean TwcMpegUserData_GetPtsAndVitc(TwcMpegUserData *self,
                                       TwcPtsAndVitc *curPtsAndVitc);

/* mpegvideoparse user-data callback (address 0x0040a338). */
void     HandleMpegUserData(gpointer callback_data, gpointer data_,
                            GstBuffer *buf, guint8 top_field_first,
                            guint8 repeat_first_field);

#ifdef __cplusplus
}
#endif
#endif /* TWC_MPEG_USER_DATA_H */
