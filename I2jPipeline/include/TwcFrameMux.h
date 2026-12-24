#ifndef I2J_RECON_TWCFRAMEMUX_H
#define I2J_RECON_TWCFRAMEMUX_H

/* ===========================================================================
 * TwcFrameMux.h -- reconstructed interface of ../I2jGstLib/TwcFrameMux.c
 *
 * 'twcframemux' frame composer (video + 2 audio + DPI/GPI -> TsiiUserFrame
 * with CC/VITC/GPI header).  Types and enums are the DWARF originals
 * (../I2jGstLib/TwcFrameMux.h:33-157 and TwcFrameMux.c:64; the headers were
 * not recovered; +off = DWARF member offset).
 * ===========================================================================*/

#include <glib.h>
#include <gst/gst.h>
#include <gst/video/video.h>
#include <gst/audio/audio.h>
#include "TwcCcQueue.h"
#include "TwcFrameTestData.h"

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
void TwcFrameMux_SetCcq(TwcFrameMux * self, TwcCcQueueConsumer * ccq);  /* ../I2jGstLib/TwcFrameMux.c:1415 ea=0x40da7c */
void TwcFrameMux_SetDebugFlags(TwcFrameMux * self, gint debugFlags);  /* ../I2jGstLib/TwcFrameMux.c:1423 ea=0x40da8c */
gboolean framemux_init(GstPlugin * framemux);  /* ../I2jGstLib/TwcFrameMux.c:1435 ea=0x40c5d4 */
GstStateChangeReturn twc_frame_mux_change_state(GstElement * element, GstStateChange transition);  /* ../I2jGstLib/TwcFrameMux.c:525 ea=0x40cfd4 */
void twc_frame_mux_class_init(TwcFrameMuxClass * klass);  /* ../I2jGstLib/TwcFrameMux.c:134 */
void twc_frame_mux_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcFrameMux.c:106 ea=0x40ad7c */
GstFlowReturn twc_frame_mux_collected(GstCollectPads * pads, gpointer user_data);  /* ../I2jGstLib/TwcFrameMux.c:564 ea=0x40b010 */
gboolean twc_frame_mux_copy_audio(TwcFrameMux * self, GstBuffer * out_buf, TwcFrameMuxAudioSection * as, int audio_size);  /* ../I2jGstLib/TwcFrameMux.c:1093 */
void twc_frame_mux_copy_video(TwcFrameMux * self, GstBuffer * vid_buf, GstBuffer * out_buf);  /* ../I2jGstLib/TwcFrameMux.c:1009 ea=0x40af80 */
void twc_frame_mux_debug_cmd(TwcFrameMux * self, const char * cmd);  /* ../I2jGstLib/TwcFrameMux.c:236 */
void twc_frame_mux_dispose(GObject * object);  /* ../I2jGstLib/TwcFrameMux.c:213 ea=0x40c49c */
GstBuffer * twc_frame_mux_get_buffer(TwcFrameMux * self);  /* ../I2jGstLib/TwcFrameMux.c:1399 */
void twc_frame_mux_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcFrameMux.c:320 ea=0x40d5b4 */
GType twc_frame_mux_get_type(void);  /* ../I2jGstLib/TwcFrameMux.c:106 ea=0x40d9f0 */
void twc_frame_mux_handle_dpi_in(TwcFrameMux * self, GstBuffer * out_buf, GstBuffer * dpi_buf);  /* ../I2jGstLib/TwcFrameMux.c:1286 */
void twc_frame_mux_init(TwcFrameMux * self);  /* ../I2jGstLib/TwcFrameMux.c:185 ea=0x40a990 */
void twc_frame_mux_install(void);  /* ../I2jGstLib/TwcFrameMux.c:1459 ea=0x40daa8 */
void twc_frame_mux_release_pad(GstElement * element, GstPad * pad);  /* ../I2jGstLib/TwcFrameMux.c:390 ea=0x40d0dc */
GstPad * twc_frame_mux_request_new_pad(GstElement * element, GstPadTemplate * templ, const gchar * name, const GstCaps * caps);  /* ../I2jGstLib/TwcFrameMux.c:345 ea=0x40d208 */
void twc_frame_mux_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcFrameMux.c:298 ea=0x40d72c */
void twc_frame_mux_setup_buffer_pool(TwcFrameMux * self);  /* ../I2jGstLib/TwcFrameMux.c:1368 */
void twc_frame_mux_setup_pads(TwcFrameMux * self);  /* ../I2jGstLib/TwcFrameMux.c:916 ea=0x40aac8 */
gboolean twc_frame_mux_src_event(GstPad * pad, GstObject * parent, GstEvent * event);  /* ../I2jGstLib/TwcFrameMux.c:417 ea=0x40cf1c */
gboolean twc_frame_mux_src_query(GstPad * pad, GstObject * parent, GstQuery * query);  /* ../I2jGstLib/TwcFrameMux.c:437 ea=0x40c6ac */

#endif /* I2J_RECON_TWCFRAMEMUX_H */
