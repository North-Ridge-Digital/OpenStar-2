/* gstdbyenc.h -- 
 * GStreamer element "dbyenc" ("GstDbyEnc", origin http://weather.com/): a
 * GstAudioEncoder subclass that encodes PCM to Dolby Digital (AC-3) through the
 * in-house TwcAc3Enc (I2jGstLib/DolbyEncoder/TwcAc3Enc.c). Output caps
 * "audio/x-ac3"; input is linear PCM (gst_dby_enc_getcaps).
 *
 * ELEMENT PROPERTIES -- 42 GObject properties (PROP_* ids are the file-local
 * enum, DWARF; install order == id). The complete id list is in the
 * "File-local enum" block of src/gstdbyenc.c; the property names/nicks/nicks
 * recovered from the g_param_spec_* calls are:
 *
 *   debug-str        "debug command"    -- PROP_DEBUG_STR command string
 *   bitstream-mode                      -- enum (PROP_BITSTREAM_MODE)
 *   dialnorm / "dial-norm"      uint  0..31     default 24  ("Dialog normalization in -db")
 *   center-mix-level                    -- enum
 *   surround-mix-level   "Surround Downmix level"      enum
 *   dolby-surround-mode "Dolby surround mode"         enum
 *   production-mix-level "Production mixing level"    uint 0..31   default 25
 *   extended-bitstream-1 "Extended bitstream 1"       boolean, default TRUE
 *   LtRt-center-mix-level / LtRt-surround-mix-level   enums, default 4
 *   LoRo-center-mix-level / LoRo-surround-mix-level   enums, default 4
 *   extended-bitstream-2 "Extended bitstream 2"       boolean, default TRUE
 *   dolby-surround-ex-mode / dolby-headphone-mode     enums, default 0
 *   surround-phase-shift "90 degree phase shift"      boolean, default FALSE
 *   surround-attenuation-filter                       boolean, default FALSE
 *   DRC-line-profile / DRC-RF-profile                enums, default 1
 *   bitrate "bit-rate"   uint 32000..640000  default 448000
 *   fixed-stereo-enc     boolean, default FALSE
 *   adc-type, bandwidth-filter, channel-bandwidth, channel-map, channel-mask,
 *   coding-mode, copyrighted, coupling, dec-acmod, dec-lfeon, deemphasis-filter,
 *   delay, dialnorm, lang, pcm-delay, byte-swap-ac3 ... (remaining ids of the
 *   42-entry PROP_* enum; enum-typed specs use lazy GEnumValue registrations
 *   "enum_type_46788..." compiler statics)
 *
 * DRC modes / downmix selectors use the GEnumValue tables ("GstDbyEncDrcOpt"
 * etc.); "auto" is the automatic DRC option. dec-acmod/dec-lfeon mirror the
 * decoder status; byte-swap-ac3 toggles endian swap of the bitstream.
 *
 * gst_dby_enc_handle_frame pushes PCM through the encoder and emits A/52
 * frames ("Preparing..."-style debug via PROP_DEBUG_STR); pre_push tags output
 * buffers; sink_event handles EOS/flush. twc_dby_enc_install() registers the
 * element; twc_dby_enc_plugin_init is the GstPluginInit entry.
 *
 * Traceability: DWARF CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c; instance struct
 * GstDbyEnc (gstdbyenc.h) + channel-map table DbyChanMapEnt (declared in this
 * .c at line 40).
 *
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <gst/gst.h>
#include <gst/audio/audio.h>
#include <gst/audio/gstaudioencoder.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */
/* CU line table of gstdbyenc.c: enc_api.h / dlb_buffer.h / enc_api_params.h,
 * TwcAc3EncConfig.h, TwcAc3Enc.h, TwcA52b.h, gstdbyenc.h, TwcGstUtil.h --
 * no decoder (udc_api.h) types. */
#include "TwcAc3Enc.h"         /* TwcAc3Enc (+ TwcAc3EncConfig.h) */




#ifndef TWCTAG__twcanon_c5ecb_DEFINED
#define TWCTAG__twcanon_c5ecb_DEFINED
struct _twcanon_c5ecb {  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:34 */
    guint64 chan_mask;  /* +0 */
    gint8 dby_order[6];  /* +8 */
    gint8 acmod;  /* +14 */
    gint8 lfe;  /* +15 */
};
#endif




/* ---- public API (DWARF decl lines in comments) ---- */

extern GType gst_dby_enc_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:219 */
/* INFERRED macro names (GObject convention); the binary shows only their
 * expansion: g_type_check_instance_cast (obj, gst_dby_enc_get_type ()). */
#define GST_TYPE_DBY_ENC   (gst_dby_enc_get_type())
#define GST_DBY_ENC(obj)   (G_TYPE_CHECK_INSTANCE_CAST((obj), GST_TYPE_DBY_ENC, GstDbyEnc))
extern void twc_dby_enc_install(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:2174 */
extern gboolean twc_dby_enc_plugin_init(GstPlugin * plugin);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:2161 */

/* File-static in the original build (defined in gstdbyenc.c, not exported):
 *   gst_dby_enc_apply_parameters, gst_dby_enc_class_intern_init, gst_dby_enc_finalize, gst_dby_enc_get_property, gst_dby_enc_getcaps, gst_dby_enc_handle_frame, gst_dby_enc_init, gst_dby_enc_pre_push, gst_dby_enc_set_format, gst_dby_enc_set_property, gst_dby_enc_sink_event, gst_dby_enc_start, gst_dby_enc_stop
 */
