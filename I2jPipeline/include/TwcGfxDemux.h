/* TwcGfxDemux.h -- reconstructed from DWARF (original:
 * ../I2jGstLib/TwcGfxDemux.h, decl lines 23..94).
 *
 * Purpose: "twcgfxdemux" GStreamer element.  Consumes the Viz/Gfx shared
 * memory frame stream produced by TwcGfxSrc (one GstBuffer per
 * TwcVizGstFrameHeader: RGBA video at vidOffset, interleaved PCM + per-sample
 * VITC metadata at audOffset) and splits it into three streams:
 *   "video"     -- RGBA frames (optionally with VITC/Viz "hole" punch-outs
 *                  and a debug crosshair),
 *   "audio"     -- interleaved PCM at 48 kHz converted from the big-endian
 *                  wire format (S16LE or S32LE selectable) with any of the
 *                  TwcVizGstAudFmt layouts (2.2 / 6.2-LR / 6.2-dmx / 6.6 /
 *                  2.6), 2 or 6 channels,
 *   "audio-em"  -- emergency-audio channel extracted from sample slot 3.
 * Audio buffers get TwcAuxioMixMeta attached (per-channel mix levels).
 *
 * GStreamer contract (element "twcgfxdemux", plugin "twcgfxdemux", static
 * init gfxdemux_init / install twc_gfx_demux_install):
 *   metadata : long-name "TwcGfxDemux", class "Demux/twcgfx",
 *              description "Demuxes video/audio from Viz/Gfx",
 *              author "Michael Rubinstein <mrubinstein@weather.com>",
 *   pads     : sink  "sink"      (template sink_factory_1, caps negotiated
 *                                carry vidWidth/vidHeight/vidOffset/audOffset)
 *              src   "video"     (template vid_src_factory, video/x-raw RGBA)
 *              src   "audio"     (template aud_src_factory, audio/x-raw)
 *              src   "audio-em"  (template aud_src_factory, audio/x-raw)
 *   vfuncs   : chain (sink pad), event (sink pad), set/get_property
 *   properties (prop_id 1..6):
 *     1 "in-frames"          int (read-only), default 0   -- input frame count
 *     2 "pixel-aspect-ratio" fraction 1/1 .. 100/1, default 1/1, flags 227
 *     3 "mix-opt"            int, default 0  -- 0=use frame audFmt,
 *                            else TwcVizGstAudFmt + 1
 *     4 "aud-samp-fmt"       string, default "S16LE" (anything but "S32LE"
 *                            reads back as "S16LE")
 *     5 "aud-num-chans"      int [2..6], default 2, flags 227
 *     6 "debug-str"          string, default "" (0x4932C5), flags 2 --
 *                            commands: `dump` (print last_mix_opt),
 *                            `audfile` (toggle Audio.wav capture),
 *                            `ch <x> <y> <hexcolor>` (debug crosshair),
 *                            `chc` (print crosshair state)
 *
 * Binary traceability: I2JPipeline.exe, CU ../I2jGstLib/TwcGfxDemux.c
 * (9 functions at 0x0041344c..0x00416093).  Instance "struct _TwcGfxDemux"
 * (size 352) / class "struct _TwcGfxDemuxClass" (size 248) below are
 * DWARF-exact.
 */
#ifndef TWC_GFX_DEMUX_H
#define TWC_GFX_DEMUX_H

#include <glib.h>
#include <gst/gst.h>
#include <stdio.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif


/* Option bits (original TwcGfxDemux.h:28).  Body canonicalized to the
 * umbrella's tag _twcanon_5e88e; typedef split out (F1 dedupe). */
#ifndef TWCTAG__twcanon_5e88e_DEFINED
#define TWCTAG__twcanon_5e88e_DEFINED
enum _twcanon_5e88e {
    TwcGfxDemuxOpt_VitcHole = 1,  /* punch transparency window at VITC column */
    TwcGfxDemuxOpt_VizHole  = 2   /* punch transparency band at Viz row        */
};
#endif /* TWCTAG__twcanon_5e88e_DEFINED */
#ifndef TWCTYPE_TwcGfxDemuxOpt_DEFINED
#define TWCTYPE_TwcGfxDemuxOpt_DEFINED
typedef enum _twcanon_5e88e TwcGfxDemuxOpt;
#endif /* TWCTYPE_TwcGfxDemuxOpt_DEFINED */



/* --- API ----------------------------------------------------------------- */
GType twc_gfx_demux_get_type(void);
void  twc_gfx_demux_install(void);   /* static plugin glue */

#ifdef __cplusplus
}
#endif
#endif /* TWC_GFX_DEMUX_H */
