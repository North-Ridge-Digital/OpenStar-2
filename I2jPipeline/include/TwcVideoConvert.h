/* ===========================================================================
 * TwcVideoConvert.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *                      I2JPipeline.exe; original source
 *                      ../I2jGstLib/TwcVideoConvert.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * "twcvideoconvert" GStreamer element (a GstVideoFilter): TWC's colorspace /
 * chroma converter used in every video leg (broadcast, graphics windows,
 * encoder feed; instance "gfx_vid_frame_convert" in resources/props.cfg).
 * Converts packed RGBA/YUVA-style pixels in place with an SSSE3/SSE3 SIMD
 * kernel whose coefficient set is selected by the "chroma-type" property
 * (SD vs HD chroma standard), and offers a pixel-probe "debug-str" command
 * property.
 *
 * Key data structures
 * -------------------
 * TwcVideoConvert       -- instance: GstVideoFilter + chroma_type, pixel
 *                          count, debug-pixel coordinates/state and CPU-load
 *                          statistics.
 * TwcVideoConvertClass  -- class (only the parent).
 *
 * GStreamer contract (element inventory)
 * --------------------------------------
 * Factory name : "twcvideoconvert"   (rank GST_RANK_NONE)
 * Plugin       : static "twc_video_convert", version 0.0.1, license LGPL,
 *                source "Twc", package "http://weather.com/", origin "origin"
 *                (twc_video_convert_install).
 * Metadata     : name "Colorspace converter", class "Filter/Converter/Video",
 *                description "Converts video from one colorspace to another",
 *                author "Michael Rubinstein <mrubinstein@weather.com>".
 * Debug cat    : "twcvideoconvert" (color 0, "Colorspace Converter").
 * Properties   : id 1 "chroma-type" (nick "Chroma Standard", blurb "Chroma
 *                Standard"): G_TYPE_ENUM registered as
 *                "TwcVidoeConvert_chroma_type" [sic, typo in the binary],
 *                default 0, flags 227 (READWRITE|STATIC_STRINGS); instance
 *                names "hd"/"sd" (resources/props.cfg).
 *                id 2 "debug-str" (nick "debug-str", blurb "debug command"):
 *                G_TYPE_STRING, default "" (string at 0x49F558),
 *                flags 2 (G_PARAM_WRITABLE only).  Command grammar:
 *                "dump"     -- print cpu_last_frame (ms);
 *                "dp <x> <y>" -- probe pixel (x,y): dump its RGBA -> YUVA
 *                                conversion once (dp_queued latch).
 * Pads         : static src/sink templates (twc_video_convert_src_template /
 *                twc_video_convert_sink_template; caps data not recovered).
 * VMethods     : GObjectClass: set_property (+12), get_property (+16),
 *                finalize (+24);
 *                GstBaseTransformClass: transform_caps (+256),
 *                fixate_caps (+260), filter_meta (+280),
 *                transform_meta (+320), passthrough_on_same_caps = 1 (+248);
 *                GstVideoFilterClass: set_info (+416),
 *                transform_frame_ip (+424).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcVideoConvert.h struct/typedef provenance below is
 *          DWARF decl_file:decl_line.  The header declares no prototypes in
 *          DWARF (types only); all functions are CU-local (src/TwcVideoConvert.c).
 * =========================================================================== */
#ifndef TWCVIDEOCONVERT_H_INCLUDED
#define TWCVIDEOCONVERT_H_INCLUDED

#include <glib.h>
#include <gst/gst.h>
#include <gst/video/video.h>   /* GstVideoFilter, GstVideoFrame, GstVideoInfo */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* ../I2jGstLib/TwcVideoConvert.h:34 */

/* ../I2jGstLib/TwcVideoConvert.h:54 */

/* GType (def ../I2jGstLib/TwcVideoConvert.c:59, ea 0x445e04). */
GType twc_video_convert_get_type(void);
/* Register the "twc_video_convert" static plugin (def
 * ../I2jGstLib/TwcVideoConvert.c:643, ea 0x445e90; called from
 * TwcGstPlugIns_Install bit 0x2000). */
void twc_video_convert_install(void);

#endif /* TWCVIDEOCONVERT_H_INCLUDED */
