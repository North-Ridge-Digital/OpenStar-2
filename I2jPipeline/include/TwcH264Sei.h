/* TwcH264Sei.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../I2jGstLib/TwcH264Sei.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * H.264 SEI user-data manager: collects closed captions + TWC TWCVITC time
 * codes from the video elementary stream and timestamps them with the buffer
 * PTS.  It hooks a TWC-patched h264parse element via its "twc-hook" GObject
 * property (a two-word {function, client_data} record, see gst_h264_parse_hook
 * below) and forwards complete per-frame VBI into the TwcCcQueue; it also
 * exposes the latest {PTS, VITC} pair to the I2jTimeKeeper.
 *
 * KEY STRUCTURES: TwcH264Sei (DWARF _twcanon_a24a2, TwcH264Sei.h:27, size 184) --
 * starts with an embedded VBIData_t accumulator (offset 0!), so the hook casts
 * its client_data straight to VBIData_t* when parsing.
 *
 * GStreamer contract (element: h264parse, TWC fork):
 *   property "twc-hook" : pointer to {gst_h264_parse_hook_func func,
 *                        guint8 *client_data} (TwcH264Sei.c:30, size 8).
 *   Set to a live record on TwcH264Sei_Start, cleared (NULL) on Stop.  The
 *   parser calls func(client_data, pts, vitc, cc_data, pict_struct) per SEI
 *   user-data unit (pict_struct = SEI pic_struct enum, see
 *   GST_H264_SEI_PIC_STRUCT_* in TwcH264Sei.c:10; -1 = no picture structure).
 */
#ifndef TWC_H264_SEI_H
#define TWC_H264_SEI_H

#include <glib.h>
#include <gst/gst.h>
#include "TwcMpeg.h"        /* VBIData_t, TwcPtsAndVitc */

#ifdef __cplusplus
extern "C" {
#endif

/* SEI pic_struct values -- ../I2jGstLib/TwcH264Sei.c:10 (DWARF enum _twcanon_a2583).
 * Body canonicalized to the umbrella's tag; typedef split out (F1 dedupe). */
#ifndef TWCTAG__twcanon_a2583_DEFINED
#define TWCTAG__twcanon_a2583_DEFINED
enum _twcanon_a2583 {
    GST_H264_SEI_PIC_STRUCT_FRAME           = 0,
    GST_H264_SEI_PIC_STRUCT_TOP_FIELD       = 1,
    GST_H264_SEI_PIC_STRUCT_BOTTOM_FIELD    = 2,
    GST_H264_SEI_PIC_STRUCT_TOP_BOTTOM      = 3,
    GST_H264_SEI_PIC_STRUCT_BOTTOM_TOP      = 4,
    GST_H264_SEI_PIC_STRUCT_TOP_BOTTOM_TOP  = 5,
    GST_H264_SEI_PIC_STRUCT_BOTTOM_TOP_BOTTOM = 6,
    GST_H264_SEI_PIC_STRUCT_FRAME_DOUBLING  = 7,
    GST_H264_SEI_PIC_STRUCT_FRAME_TRIPLING  = 8
};
#endif /* TWCTAG__twcanon_a2583_DEFINED */
#ifndef TWCTYPE_GstH264SeiPicStruct_DEFINED
#define TWCTYPE_GstH264SeiPicStruct_DEFINED
typedef enum _twcanon_a2583 GstH264SeiPicStruct;
#endif /* TWCTYPE_GstH264SeiPicStruct_DEFINED */

/* External modules (real reconstructed headers). */
#include "TwcCcQueue.h"   /* TwcCcQueueSrc + TwcCcQueueSrc_AddVbi */
#include "TwcCcDebug.h"   /* TwcCcDebug + TwcCcDebug_Init/TraceRaw */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* Parser hook signature (DWARF; 5th arg decompiles as int). */
typedef void (*gst_h264_parse_hook_func)(guint8 *client_data, gint64 pts,
                                         gint32 vitc, guint8 *cc_data,
                                         int pict_struct);

/* The value passed to g_object_set(parser, "twc-hook", &rec) --
 * ../I2jGstLib/TwcH264Sei.c:30 (size 8).  Body canonicalized to the
 * umbrella's tag _twcanon_a272e (its typedef name there is
 * gst_h264_parse_hook_prms); local name TwcH264SeiHookRec kept (F1 dedupe). */
#ifndef TWCTAG__twcanon_a272e_DEFINED
#define TWCTAG__twcanon_a272e_DEFINED
struct _twcanon_a272e {
    gst_h264_parse_hook_func func;      /* +0 */
    guint8 *client_data;                /* +4 */
};
#endif /* TWCTAG__twcanon_a272e_DEFINED */
#ifndef TWCTYPE_TwcH264SeiHookRec_DEFINED
#define TWCTYPE_TwcH264SeiHookRec_DEFINED
typedef struct _twcanon_a272e TwcH264SeiHookRec;
#endif /* TWCTYPE_TwcH264SeiHookRec_DEFINED */

/* TwcH264Sei -- ../I2jGstLib/TwcH264Sei.h:27 (size 184). */

void      TwcH264Sei_Init(TwcH264Sei *self, TwcCcQueueSrc *ccQueueSrc);
void      TwcH264Sei_Destroy(TwcH264Sei *self);
void      TwcH264Sei_Start(TwcH264Sei *self, GstElement *videoParser);
void      TwcH264Sei_Stop(TwcH264Sei *self);
gboolean  TwcH264Sei_GetPtsAndVitc(TwcH264Sei *self, TwcPtsAndVitc *curPtsAndVitc);
void      TwcH264Sei_parse_hook_func(guint8 *client_data, gint64 pts, gint32 vitc,
                                     guint8 *cc_data, int pict_struct);

#ifdef __cplusplus
}
#endif
#endif /* TWC_H264_SEI_H */
