/* TwcBarAvBin.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../I2jGstLib/TwcBarAvBin.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * "Bar AV bin" -- a self-contained GstBin that generates replacement A/V when
 * the broadcast input is absent: videotestsrc (test pattern, "bars") + optional
 * audiotestsrc tone, each behind a queue, with optional capsfilters, exposed as
 * ghost pads "vid_src" / "aud_src".  Used as I2JPipeline.bcst_bar_bin
 * (fallback source; cf. the --videoTestPattern option).
 *
 * ELEMENT/PAD CONTRACT (built in twc_bar_av_bin_open):
 *   bin name           : self->name (+ self->sfx name suffix on children)
 *   ghost pad "vid_src": from videotestsrc -> queue [-> capsfilter] "src"
 *   ghost pad "aud_src": from audiotestsrc -> queue -> audioconvert
 *                        [-> capsfilter] [-> capssetter(6ch)] "src"  (only when
 *                        self->bcstAudio)
 *   elements created   : queue "bcst_vid_frame_queue<sfx>"   (max-size-buffers 8)
 *                        capsfilter (only if vid_out_caps set)
 *                        videotestsrc "bcst_vid_testsrc<sfx>" (pattern =
 *                            videoTestPattern GObject property)
 *                        audiotestsrc "bcst_aud_tone<sfx>"    (freq = 440.0)
 *                        queue "bcst_aud_pcm_queue<sfx>"      (max-size-buffers 8)
 *                        audioconvert "audioconvert"
 *                        capsfilter (only if aud_out_caps set)
 *                        capssetter (only if numAudChans == 6; sets
 *                            audio/x-raw channel-mask=3087, is-live=true)
 *   default caps when no vid_out_caps:
 *       video/x-raw,format=I420,width=<frame_width>,height=<frame_height>,
 *       framerate=30000/1001,pixel-aspect-ratio=<aspectNum>/<aspectDen>
 *
 * KEY STRUCTURES: TwcBarAvBin (DWARF _TwcBarAvBin, TwcBarAvBin.h:22/29,
 * size 104), TwcBarAvBinClass (TwcBarAvBin.h:71/72, size 72, vfunc
 * gboolean (*open)(TwcBarAvBin*)).
 *
 * GObject type: "TwcBarAvBin", static subclass of GstBin (GType 80 in this
 * build), registered lazily by twc_bar_av_bin_get_type.
 */
#ifndef TWC_BAR_AV_BIN_H
#define TWC_BAR_AV_BIN_H

#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif


/* _TwcBarAvBin -- ../I2jGstLib/TwcBarAvBin.h:29 (size 104). */

/* _TwcBarAvBinClass -- ../I2jGstLib/TwcBarAvBin.h:71/72 (size 72). */

#define TWC_TYPE_BAR_AV_BIN         (twc_bar_av_bin_get_type())
#define TWC_BAR_AV_BIN_GET_CLASS(o) ((TwcBarAvBinClass *)G_OBJECT_GET_CLASS(o))
#define TWCBAR_AV_BIN_CLASS(c)      ((TwcBarAvBinClass *)(c))

GType        twc_bar_av_bin_get_type(void);
TwcBarAvBin *twc_bar_av_bin_new(void);
void         twc_bar_av_bin_destroy(TwcBarAvBin *self);
gboolean     twc_bar_av_bin_open(TwcBarAvBin *self);   /* calls the open vfunc */

#ifdef __cplusplus
}
#endif
#endif /* TWC_BAR_AV_BIN_H */
