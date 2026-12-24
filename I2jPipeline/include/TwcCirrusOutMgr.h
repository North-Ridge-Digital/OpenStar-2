/* TwcCirrusOutMgr.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../I2jGstLib/TwcCirrusOutMgr.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * "Cirrus" output manager: builds the output leg that feeds the Cirrus
 * video-blender card through a twcframemux -> twccirrussink chain, carrying
 * video, up to two audio sections (primary + emergency audio) and SCTE/DPI.
 * One of the TwcOutMgr subclasses (I2JPipeline.cirrus_out_mgr) selected by the
 * Cirrus output options.
 *
 * ELEMENT/PAD CONTRACT (twc_cirrus_out_mgr_open):
 *   video : queue "cirrus_vid_frame_queue" -> videoconvert "cirrus_vid_cvt"
 *             -> twcframemux "cirrus_frame_mux"
 *   audio : queue "cirrus_aud<sfx>_frame_queue" (max-size-buffers 0)
 *             [-> twcaudiolevel "cirrus_aud<sfx>_level" ("gain" double; when
 *                 aud*_gain >= 0)]
 *             [-> TwcNielsenEncoder "cirrus_niel<sfx>_enc" ("sid",
 *                 "watermark-type"; primary section only, when nielsenOpt;
 *                 buffer probe aud_probe on its sink pad for deferred SID
 *                 switches at niel_pts)]
 *             -> twcframemux
 *           sfx = "" (primary) or "_em" (TwcCirrusOutMgrAudio_EM)
 *   dpi   : queue "cirrus_dpi_queue" -> twcframemux request pad "dpi_%u"
 *           (frame_mux gets "gpi-pid" = dpi_gpi)
 *   sink  : twcframemux -> queue "cirrus_frame_queue" (max-size-buffers 2)
 *             -> twccirrussink "cirrus_sink" ("enable-last-sample" = false;
 *                "discard" boolean written by the discard vfunc)
 *   TwcOutMgr pads (get_pad): VID  = "cirrus_vid_frame_queue" sink,
 *          AUD = "cirrus_aud_frame_queue" sink (only when num audio-EM == 0),
 *          AUD_EM = same sink (only when EM audio enabled -- the encoder has a
 *          single audio input; EM replaces the primary mix),
 *          DPI = "cirrus_dpi_queue" sink (when do_dpi).
 *
 * KEY STRUCTURES: TwcCirrusOutMgr (DWARF _TwcCirrusOutMgr, TwcCirrusOutMgr.h:23/47,
 * size 128), TwcCirrusOutMgrAudio (TwcCirrusOutMgr.h:29/35, size 12),
 * TwcOutMgr/TwcOutMgrClass base (../I2jGstLib/TwcOutMgr.h:43/52).
 *
 * GObject type "TwcCirrusOutMgr", static subclass of TwcOutMgr (GType 100-class
 * base size 100 B, instance 128 B).
 */
#ifndef TWC_CIRRUS_OUT_MGR_H
#define TWC_CIRRUS_OUT_MGR_H

#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- TwcOutMgr base (real reconstructed header) ------------------------ */
#include "TwcOutMgr.h"
#ifndef TWC_OUT_MGR_BASE_DEFINED
#define TWC_OUT_MGR_BASE_DEFINED
#if 0  /* superseded by include/TwcOutMgr.h (kept for provenance reference) */

/* ../I2jGstLib/TwcOutMgr.h:32 (enum _twcanon_12c86). */

/* _TwcOutMgr -- ../I2jGstLib/TwcOutMgr.h:43 (size 16). */

/* _TwcOutMgrClass -- ../I2jGstLib/TwcOutMgr.h:52 (size 100). */
#endif /* provenance copy */
#endif /* TWC_OUT_MGR_BASE_DEFINED */

#include "TwcFrameMux.h"    /* TwcFrameMux + TwcFrameMux_SetCcq */
#include "TwcCcQueue.h"      /* TwcCcQueueConsumer + TwcCcQueueConsumer_Init */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* Audio-section selector -- ../I2jGstLib/TwcCirrusOutMgr.h:38 (enum _twcanon_477e8). */
#ifndef TWCTYPE_TwcCirrusOutMgrAudioId_DEFINED
#define TWCTYPE_TwcCirrusOutMgrAudioId_DEFINED
typedef enum _twcanon_477e8 TwcCirrusOutMgrAudioId;
#endif /* TWCTYPE_TwcCirrusOutMgrAudioId_DEFINED */

/* TwcCirrusOutMgrAudio -- ../I2jGstLib/TwcCirrusOutMgr.h:29/35 (size 12):
 * one audio chain (queue [+level] [+nielsen] -> frame_mux). */

/* TwcCirrusOutMgr -- ../I2jGstLib/TwcCirrusOutMgr.h:23/47 (size 128). */

/* TwcCirrusOutMgrClass -- ../I2jGstLib/TwcCirrusOutMgr.h:83 (size 100). */

#define TWC_TYPE_CIRRUS_OUT_MGR (twc_cirrus_out_mgr_get_type())

GType              twc_cirrus_out_mgr_get_type(void);
TwcCirrusOutMgr  * twc_cirrus_out_mgr_new(void);

#ifdef __cplusplus
}
#endif
#endif /* TWC_CIRRUS_OUT_MGR_H */
