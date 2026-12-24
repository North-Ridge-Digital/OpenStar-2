/* TwcDbyDec.h -- 
 * GStreamer element "twcdbydec" ("TwcDbyDec"): GstAudioDecoder subclass decoding
 * AC-3 ("DolbyDecoderPool" instance pool) through the Dolby decoder SDK
 * (TwcDolbyDecoderApi / dby_dec_api). Supports dynamic-range compression modes,
 * stereo downmix selection and error concealment; decoded PCM is copied out in
 * 2/6/N-channel x 16/32-bit variants (twc_dby_dec_copy_out_*).
 *
 * ELEMENT PROPERTIES (9; PROP_* ids from the file-local enum, DWARF; spec
 * names/nicks/defaults recovered from the g_param_spec_* calls):
 *     debug-str   (PROP_DEBUG_STR,   string)  blurb "debug command"
 *     drc-mode    (PROP_DRC_MODE,    enum)    "Dynamic Range Compression Mode"
 *     stereo-downmix (PROP_STEREO_DOWNMIX, enum) "Type of downmixing"
 *     drc-high    (PROP_DRC_HIGH,    uint 0..100, default 100)
 *                 "Dynamic range high factor in %"
 *     drc-low     (PROP_DRC_LOW,     uint 0..100, default 100)
 *                 "Dynamic range low factor in %"
 *     pcm-scale   (PROP_PCM_SCALE,   int -26..-20, default -20) "PCM Scale Factor"
 *     error-conceal-enable (PROP_ERROR_CONCEAL_ENABLE, boolean, default TRUE)
 *                 "Error Concealment Enable"
 *     error-conceal-max-repeats (PROP_ERROR_CONCEAL_MAX_REPEATS,
 *                 uint 0..(guint)-1, default 60) "Error concealment max repeats"
 *     fixed-stereo-enc (PROP_FIXED_STEREO_ENC, boolean, default FALSE)
 *
 * Runtime API folded into the decoder: twc_dby_dec_api_apply_dyn_params re-applies
 * the dynamic parameters (DRC/scale) to the SDK; twc_dby_dec_process_ac3_header
 * parses the AC-3 sync frame for rate/channels ("rate"/"channels" debug);
 * twc_dby_dec_find_compatible_downstream_format negotiates output caps.
 * SDK errors print "Set output param failed with %d", "Set process param failed
 * with %d", "processtimeslice error: %d", "add bytes failed with %d".
 *
 * Element lifecycle: twc_dby_dec_install() / twc_dby_dec_plugin_init register the
 * element ("twc_dby_dec"; GST debug category "twcdbydec"); start/stop manage the SDK instance pool; handle_frame
 * decodes one AC-3 frame per input buffer; pre_push stamps the output buffer.
 *
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jGstLib/TwcDbyDec.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <gst/gst.h>
#include <gst/audio/audio.h>
#include <gst/audio/gstaudiodecoder.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */





#ifndef TWCTAG__twcanon_f9536_DEFINED
#define TWCTAG__twcanon_f9536_DEFINED
struct _twcanon_f9536 {  /* ../I2jGstLib/TwcDbyDec.c:25 */
    guint64 chan_mask;  /* +0 */
    gint8 dby_order[6];  /* +8 */
    gint8 acmod;  /* +14 */
    gint8 lfe;  /* +15 */
};
#endif

#ifndef TWCTAG__twcanon_f9627_DEFINED
#define TWCTAG__twcanon_f9627_DEFINED
struct _twcanon_f9627 {  /* ../I2jGstLib/TwcDbyDec.c:1143 */
    GstAudioFormat fmt;  /* +0 */
    int chans;  /* +4 */
    void (*pcm_copy)(TwcDbyDec * , unsigned char * );  /* +8 */
};
#endif






/* ---- public API (DWARF decl lines in comments) ---- */

extern GType twc_dby_dec_get_type(void);  /* ../I2jGstLib/TwcDbyDec.c:257 */
extern void twc_dby_dec_install(void);  /* ../I2jGstLib/TwcDbyDec.c:1751 */
extern gboolean twc_dby_dec_plugin_init(GstPlugin * plugin);  /* ../I2jGstLib/TwcDbyDec.c:1742 */

/* File-static in the original build (defined in TwcDbyDec.c, not exported):
 *   twc_dby_dec_api_apply_dyn_params, twc_dby_dec_class_intern_init, twc_dby_dec_copy_out_2_s16, twc_dby_dec_copy_out_2_s32, twc_dby_dec_copy_out_6_s16, twc_dby_dec_copy_out_6_s32, twc_dby_dec_copy_out_dummy, twc_dby_dec_copy_out_n_s16, twc_dby_dec_copy_out_n_s32, twc_dby_dec_get_property, twc_dby_dec_handle_frame, twc_dby_dec_init, twc_dby_dec_pre_push, twc_dby_dec_set_format, twc_dby_dec_set_property, twc_dby_dec_start, twc_dby_dec_stop
 */
