/* TwcHdSdOutMgr.h -- reconstructed from DWARF (original:
 * ../I2jGstLib/TwcHdSdOutMgr.h, decl lines 23..100).
 *
 * Purpose: TwcOutMgr subclass "TwcHdSdOutMgr" -- the combined HD + SD output
 * manager.  Builds one video chain
 *   tee -> hdsd_vid_queue -> [videocrop | twcvideoscaler] -> videoscale ->
 *        -> hdsd_vid_caps_709 (720/704x480, PAR 1:1 / 10:11 / 8:9) ->
 *        -> [videoconvert + hdsd_vid_caps_601]   (TwcHdSdOutMgrOpt_Cc)
 * and one audio chain
 *   tee -> hdsd_aud_downmix (audioconvert) -> hdsd_aud_caps (channels=2),
 * then attaches up to two child output managers (HD and SD) via
 * twc_hdsd_out_mgr_attach_output_mgr(), linking either from a per-pad-id tee
 * (HD) or from the scaled/cropped SD chain.  Zoom (animated crop) is driven
 * by twc_hdsd_out_mgr_zoom()/twc_hdsd_out_mgr_crop() and executed by the
 * `crop_probe` pad probe (probe type 16 = GST_PAD_PROBE_TYPE_BUFFER) which
 * animates the crop property over `frames` frames from zoom_start_time.
 *
 * GObject type "TwcHdSdOutMgr" (parent twc_out_mgr_get_type(), class size
 * 100, instance size 192).  No GStreamer properties; the class overrides the
 * TwcOutMgr vtable slots get_pad/open/set_ccq/set_a52q/discard (slots
 * 18/19/20/21/24 of the TwcOutMgrClass dword layout).
 *
 * crop element property names (used by crop/zoom/crop_probe):
 *   crop_props_gst[]  -> for the "videocrop"  element
 *   crop_props_twc[]  -> for the "twcvideoscaler" element
 *   (2 name strings each; contents are file-scope string data -- see
 *    src/TwcHdSdOutMgr.c.)
 *
 * Binary traceability: I2JPipeline.exe, CU ../I2jGstLib/TwcHdSdOutMgr.c
 * (13 functions at 0x00447d8c..0x004491d9).  Structs below are DWARF-exact.
 */
#ifndef TWC_HDSD_OUT_MGR_H
#define TWC_HDSD_OUT_MGR_H

#include <glib.h>
#include <gst/gst.h>
#include "TwcOutMgr.h"
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif


/* Which child output manager attach_output_mgr() is wiring (h:27). */

/* Option bits (h:35) */

/* Zoom animation state (h:44) */



/* --- API ----------------------------------------------------------------- */
GType       twc_hdsd_out_mgr_get_type(void);
TwcHdSdOutMgr * twc_hdsd_out_mgr_new(void);
gboolean    twc_hdsd_out_mgr_attach_output_mgr(TwcHdSdOutMgr *self,
                                               TwcOutMgr *out_mgr,
                                               TwcHdSdOutMgrChan chan);
void        twc_hdsd_out_mgr_crop(TwcHdSdOutMgr *self, int left, int right,
                                  int top, int bottom);
void        twc_hdsd_out_mgr_zoom(TwcHdSdOutMgr *self, int left, int right,
                                  int top, int bottom, int frames,
                                  gint64 start_time);

#ifdef __cplusplus
}
#endif
#endif /* TWC_HDSD_OUT_MGR_H */
