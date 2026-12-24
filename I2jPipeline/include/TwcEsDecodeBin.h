/* TwcEsDecodeBin.h -- reconstructed from DWARF (original:
 * ../I2jGstLib/TwcEsDecodeBin.h, decl lines 29..135).
 *
 * Purpose: GObject helper "TwcEsDecodeBin" -- builds a self-contained decode
 * branch inside a GstBin for one elementary stream pair (MPEG-2 or H.264
 * video + AC-3 audio), with optional film-mode detection, scaling, VITC
 * text-overlay, videobox letterboxing, loss simulation (identity
 * drop-probability) and caption/VITC/A52-metadata extraction.  It exposes
 * ghost pads vid_sink/vid_src/aud_sink/aud_src on its GstBin so the caller
 * (TwcDecodeBin family) can splice it into a larger pipeline.
 *
 * Built chains (element names get `self->sfx` appended):
 *   video: bcst_vid_mpeg_parser (mpegvideoparse | h264parse)
 *        -> bcst_vid_mpeg_queue -> bcst_vid_mpeg_decoder
 *           (avdec_mpeg2video | avdec_h264)
 *        -> bcst_vid_frame_queue -> [bcst_vid_film_mode "twcfilmmode"]
 *        -> bcst_vid_frame_convert "videoconvert" -> bcst_vid_frame_queue_fc
 *        -> [bcst_vid_videoscale "videoscale"] -> [bcst_vid_vitc_overlay
 *           "textoverlay"] -> [bcst_vid_videobox "videobox"]
 *        -> [vid_out_capsfilter] -> [bcst_vid_identity "identity"]
 *   audio: bcst_aud_a52_parse "ac3parse" -> bcst_aud_a52_queue
 *        -> bcst_aud_a52_dec ("twc_dby_dec" drc-mode=0 when
 *           TwcDecodeBinInOpt_UseDolbyAc3, else "avdec_ac3")
 *        -> [bcst_aud_cvt "audioconvert" + channels=2 capsfilter]
 *        -> [bcst_aud_identity] -> [aud_out_capsfilter]
 *
 * Class vtable (original :114): one virtual `open(TwcEsDecodeBin *)` at
 * class offset +68 (slot 17) implemented by `_open` (0x0045bb58) in the .c.
 *
 * Binary traceability: I2JPipeline.exe, CU ../I2jGstLib/TwcEsDecodeBin.c
 * (10 functions at 0x0045ba5c..0x0045cefe).  Instance "struct _TwcEsDecodeBin"
 * (size 752) below is DWARF-exact.
 */
#ifndef TWC_ES_DECODE_BIN_H
#define TWC_ES_DECODE_BIN_H

#include <glib.h>
#include <gst/gst.h>
#include "TwcDecodeBin.h"      /* TwcDecodeBinInOpt */
/* COMPAT pre-declaration (cross-group note): see TwcMpegUserData.h --
 * include/TwcCcQueue.h self-references TwcCcQueueSrc before its typedef. */
#include "TwcCcQueue.h"        /* TwcCcQueue, TwcCcQueueSrc */
#include "TwcA52MetaQueue.h"   /* TwcA52MetaQueue, TwcA52MetaQueueSrc */
#include "TwcMpegUserData.h"   /* TwcMpegUserData */
#include "TwcH264Sei.h"        /* TwcH264Sei */
#include "TwcA52MdCapture.h"   /* TwcA52MdCapture */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif


/* Stats indices (original :133) -- the enum has a single member in this
 * build (get_stats_ptr returns a dummy). */



/* --- API (prototype locations = original header decl lines) -------------- */
GType            twc_es_decode_bin_get_type(void);
TwcEsDecodeBin * twc_es_decode_bin_new(void);              /* h:~ */
void             twc_es_decode_bin_destroy(TwcEsDecodeBin *self);
gboolean         twc_es_decode_bin_open(TwcEsDecodeBin *self);   /* vfunc call */
guint32 *        twc_es_decode_bin_get_stats_ptr(TwcEsDecodeBin *self,
                                                 TwcEsDecodeBinStatsIx ix);

#ifdef __cplusplus
}
#endif
#endif /* TWC_ES_DECODE_BIN_H */
