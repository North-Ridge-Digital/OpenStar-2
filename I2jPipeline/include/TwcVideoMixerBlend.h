#ifndef I2J_RECON_TWCVIDEOMIXERBLEND_H
#define I2J_RECON_TWCVIDEOMIXERBLEND_H

/* ===========================================================================
 * TwcVideoMixerBlend.h -- reconstructed interface of
 * ../I2jGstLib/TwcVideoMixerBlend.c
 *
 * Video-mixer pixel kernels (solid fill / alpha blend) plus the per-format
 * dispatch TwcVideoMixerBlend_GetFunctions.  Only GST_VIDEO_FORMAT_AYUV is
 * implemented.  Function-pointer typedefs are the DWARF originals
 * (TwcVideoMixerBlend.h:26-27).
 * ===========================================================================*/

#include <glib.h>
#include <gst/video/video.h>

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
gboolean TwcVideoMixerBlend_GetFunctions(GstVideoFormat fmt, BlendFunction * blend, BlendFunction * overlay, FillCheckerFunction * fill_checker, FillColorFunction * fill_color);  /* ../I2jGstLib/TwcVideoMixerBlend.c:1251 ea=0x453668 */
void _blend_loop_ayuv(guint8 * dest, const guint8 * src, gint src_height, gint src_width, gint src_stride, gint dest_stride, guint s_alpha);  /* ../I2jGstLib/TwcVideoMixerBlend.c:231 */
void blend_ayuv(GstVideoFrame * srcframe, gint xpos, gint ypos, gdouble src_alpha, GstVideoFrame * destframe);  /* ../I2jGstLib/TwcVideoMixerBlend.c:233 ea=0x4533b0 */
void blendsse(const unsigned char * src_, int src_stride, unsigned char * dst_, int dst_stride, int width, int height);  /* ../I2jGstLib/TwcVideoMixerBlend.c:110 */
void dummy_FillCheckerFunction(GstVideoFrame * frame);  /* ../I2jGstLib/TwcVideoMixerBlend.c:1246 ea=0x453284 */
void fill_color_argb(GstVideoFrame * frame, gint Y, gint U, gint V);  /* ../I2jGstLib/TwcVideoMixerBlend.c:312 ea=0x453288 */
void video_mixer_blend_ayuv(guint8 * d1, int d1_stride, const guint8 * s1, int s1_stride, int alpha, int s1_width, int s1_height);  /* ../I2jGstLib/TwcVideoMixerBlend.c:208 */

#endif /* I2J_RECON_TWCVIDEOMIXERBLEND_H */
