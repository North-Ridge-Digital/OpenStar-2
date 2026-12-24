/* ===========================================================================
 * TwcAudioLevel.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *                    I2JPipeline.exe; original source
 *                    ../I2jGstLib/TwcAudioLevel.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * "twcaudiolevel" GStreamer element (a GstBaseTransform): multiplies every
 * audio sample by a scalar "gain" (used for emergency-audio / line-level
 * trims, e.g. --emaudgain).  In-place per-buffer transform with three
 * kernels: S16 (Q16 gain, SSE2/SSSE3/SSE4.1 vector path), S32 (Q32 gain) and
 * F32 (float gain, SSE path).
 *
 * Key data structures
 * -------------------
 * TwcAudioLevel       -- instance: GstBaseTransform + gain + GstAudioInfo +
 *                        selected transform kernel function pointer.
 * TwcAudioLevelClass  -- class (only the parent).
 *
 * GStreamer contract (element inventory)
 * --------------------------------------
 * Factory name : "twcaudiolevel"   (rank GST_RANK_NONE)
 * Plugin       : static "twcaudiolevel", version 0.0.1, license LGPL,
 *                source "Twc", package "http://weather.com/", origin "origin"
 *                (gst_plugin_register_static in twc_audio_level_install).
 * Metadata     : name "Stereo positioning", class "Filter/Effect/Audio",
 *                description "Adjust audio levels",
 *                author "Michael Rubinstein <Michael.Rubinstein@weather.com>".
 * Properties   : id 1 "gain" (nick "Gain", blurb "Multiply each audio channel
 *                by this number"): G_TYPE_FLOAT, min 0.0 (0x00000000),
 *                max 10000.0 (0x461C4000), default 1.0 (0x3F800000),
 *                flags 227 == G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS.
 * Pads         : static "sink" and "src" templates (src_template_0 /
 *                sink_template_0; caps strings live in .rdata data symbols
 *                not recovered -- raw audio only per set_caps checks).
 * VMethods     : GstBaseTransformClass.get_unit_size (+292), .set_caps (+268),
 *                .transform_ip (+332, whole-buffer in-place);
 *                GObjectClass.set_property (+12), .get_property (+16).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcAudioLevel.h struct/typedef provenance below is
 *          DWARF decl_file:decl_line.  Note: TwcAudioLevel.h declares no
 *          prototypes in DWARF (only types); all functions are CU-local
 *          declarations (see src/TwcAudioLevel.c).
 * =========================================================================== */
#ifndef TWCAUDIOLEVEL_H_INCLUDED
#define TWCAUDIOLEVEL_H_INCLUDED

#include <glib.h>
#include <gst/gst.h>
#include <gst/base/gstbasetransform.h>
#include <gst/audio/audio.h>   /* GstAudioInfo (2015 layout: finfo, flags,
                                * layout, rate, channels, bpf, position) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */


/* ../I2jGstLib/TwcAudioLevel.h:25 */

/* ../I2jGstLib/TwcAudioLevel.h:41 */

/* GType of the element (def ../I2jGstLib/TwcAudioLevel.c:63, ea 0x45aee8). */
GType twc_audio_level_get_type(void);
/* Register the "twcaudiolevel" static plugin (def ../I2jGstLib/TwcAudioLevel.c:341,
 * ea 0x45af74; called from TwcGstPlugIns_Install bit 0x80000). */
void twc_audio_level_install(void);

#endif /* TWCAUDIOLEVEL_H_INCLUDED */
