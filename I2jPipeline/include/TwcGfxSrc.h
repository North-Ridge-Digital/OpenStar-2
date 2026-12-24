/* TwcGfxSrc.h -- 
 * GStreamer element "twcgfxsrc" (GstPushSrc subclass, plugin metadata
 * "Source Element for Viz Graphics" / long name "Source/TwcVizGfx", element
 * rank from gfxsrc_init/plugin registration: twc_gfx_src_install()).
 * Classification "Source", author "Michael Rubinstein <mrubinstein@weather.com>",
 * origin http://weather.com/, licence LGPL, version 0.0.1.
 *
 * It pulls composited graphics frames out of the Viz host side-channel
 * (TwcVizGstClient shared memory, attached with TwcGfxSrc_SetVizGstClient) and
 * emits one GstBuffer per frame (twc_gfx_src_create): buffers are wrapped around
 * the shm frame slot with a destroy-notify that returns the slot
 * (twc_gfx_src_buffer_destroy_notify). Timing follows the shm timestamps
 * ("framesAhead=%d"); stale frames are dropped ("TwcGfxSrc: drop buf, now=%d,
 * age=%d ms.") and blank frames are announced ("Blank frame ts=%d ms.");
 * a resync prints "GfxSrc: Resync".
 *
 * Properties (get/set_property, IDs via file-local enum in the original .c):
 *     vidWidth / vidHeight   -- output frame dimensions
 *     vidOffset / audOffset  -- A/V offsets applied to buffer timestamps
 *     (property names as shipped; see twc_gfx_src_get/set_property)
 *
 * Caps: fixed to the shm frame format (twc_gfx_src_get_caps); unlock/unlock_stop
 * implement the GstBaseSrc unblocking protocol so create() can be interrupted
 * between frames; start/stop arm/disarm the frame pump.
 *
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jGstLib/TwcGfxSrc.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <gst/gst.h>
#include <gst/base/gstpushsrc.h>
#include <TwcVizGst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */






/* ---- public API (DWARF decl lines in comments) ---- */

extern void TwcGfxSrc_SetVizGstClient(TwcGfxSrc * self, struct _TwcVizGstClient * vizGstClient);  /* ../I2jGstLib/TwcGfxSrc.c:453 */
extern void twc_gfx_src_buffer_destroy_notify(gpointer data);  /* ../I2jGstLib/TwcGfxSrc.c:113 */
extern GType twc_gfx_src_get_type(void);  /* ../I2jGstLib/TwcGfxSrc.c:34 */
extern void twc_gfx_src_install(void);  /* ../I2jGstLib/TwcGfxSrc.c:477 */

/* File-static in the original build (defined in TwcGfxSrc.c, not exported):
 *   gfxsrc_init, twc_gfx_src_class_intern_init, twc_gfx_src_create, twc_gfx_src_finalize, twc_gfx_src_get_caps, twc_gfx_src_get_property, twc_gfx_src_init, twc_gfx_src_set_property, twc_gfx_src_start, twc_gfx_src_stop, twc_gfx_src_unlock, twc_gfx_src_unlock_stop
 */
