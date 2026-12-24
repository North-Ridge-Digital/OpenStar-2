/* TwcVideoAyuvToNv12.h -- 
 * GStreamer element "twcvideoayuvtonv12" ("Video Format Converter", origin
 * http://weather.com/): a GstVideoFilter that converts packed 32-bit AYUV input
 * to planar NV12 output for the Mistral/encoder path.
 *
 * Caps negotiation (twc_video_ayuvtonv12_transform_caps / fixate_caps /
 * transform_dimension_value): AYUV<->NV12 with width/height passthrough;
 * set_info validates the pair ("input and output formats do not match").
 * transform_frame does the conversion row by row with the configured chroma
 * algorithm; transform_meta/filter_meta forward metadata selectively.
 *
 * ELEMENT PROPERTIES (g_object_class_install_property; PROP_* ids from the
 * file-local enum, DWARF):
 *     trim-left  (PROP_TRIM_LEFT,  int, default 0) -- pixels trimmed left
 *     trim-right (PROP_TRIM_RIGHT, int, default 0) -- pixels trimmed right
 *     pad-bottom (PROP_PAD_BOTTOM, int, default 0) -- "Pad Botom of frame" rows
 *     chroma-alg (PROP_CHROMA_ALG, int, default 0) -- "Chroma Algroithm" selector
 *
 * Per-frame CPU cost is printed in debug builds:
 * "twcvideoayuvtonv12 CPU: %5.3f ms/frame, %5.3f%%". finalize frees the
 * conversion tables.
 *
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jGstLib/TwcVideoAyuvToNv12.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <gst/gst.h>
#include <gst/video/video.h>
#include <gst/base/gstbasetransform.h>
#include <gst/video/gstvideofilter.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */





/* ---- public API (DWARF decl lines in comments) ---- */

extern GType twc_video_ayuvtonv12_get_type(void);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:57 */
extern void twc_video_ayuvtonv12_install(void);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:807 */

/* File-static in the original build (defined in TwcVideoAyuvToNv12.c, not exported):
 *   plugin_init, twc_video_ayuvtonv12_class_intern_init, twc_video_ayuvtonv12_filter_meta, twc_video_ayuvtonv12_finalize, twc_video_ayuvtonv12_fixate_caps, twc_video_ayuvtonv12_get_property, twc_video_ayuvtonv12_init, twc_video_ayuvtonv12_set_info, twc_video_ayuvtonv12_set_property, twc_video_ayuvtonv12_transform_caps, twc_video_ayuvtonv12_transform_dimension_value, twc_video_ayuvtonv12_transform_frame, twc_video_ayuvtonv12_transform_meta
 */
