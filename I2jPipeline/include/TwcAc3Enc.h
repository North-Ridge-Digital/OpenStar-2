/* TwcAc3Enc.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../I2jGstLib/DolbyEncoder/TwcAc3Enc.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * TWC's thin wrapper over the Dolby Digital (AC-3) encoder SDK
 * ("TwcDolbyEncoderApi" over DolbyEncSdk, DDPI enc_* API): query/open/close a
 * 6-channel encoder instance, translate the TwcAc3EncConfig options into
 * encoder parameter pairs (TwcAc3Enc_BuildSipPrms "SIP" table) and push
 * 1536-sample framesets through TwcAc3Enc_Encode with per-channel peak
 * metering.  Used by the "twc_dby_enc" GStreamer element (gstdbyenc.c,
 * GstDbyEnc.twcAc3Enc) and the TwcAudioMixer paths.
 *
 * KEY STRUCTURES: TwcAc3Enc (DWARF _twcanon_be945, TwcAc3Enc.h:13/45, size 588) --
 * starts with the TwcAc3EncConfig (212 B, see the real TwcAc3EncConfig.h),
 * followed by the DDPI encoder state.  The ddpi_* / dlb_buffer types come from
 * the Dolby SDK headers (TwcDolbyEncoderApi/DolbyEncSdk -- NOT present in this
 * tree); the declarations below carry the DWARF member names used by this CU
 * and pad to the DWARF sizes/offsets.
 */
#ifndef TWC_AC3_ENC_H
#define TWC_AC3_ENC_H

#include <glib.h>
#include "TwcAc3EncConfig.h"   /* TwcAc3EncConfig (real reconstructed header) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Dolby SDK (enc_api.h / dlb_buffer.h / enc_api_params.h) ----------
 * The CU line table of TwcAc3Enc.c lists
 *   ../I2jGstLib/DolbyEncoder/../../TwcDolbyEncoderApi/../DolbyEncSdk/include/enc_api.h
 * i.e. the TwcDolbyEncoderApi wrapper header, which declares the
 * TwcDolbyEncoderApi_enc_* entry points (@1..@9).  The vendor types come
 * from the DWARF umbrella above (the wrapper skips its boundary copy then).
 * Removed here: local re-declarations of those types (dead: the umbrella's
 * TWCTYPE_* guards always won) and "_TwcDolbyEncoderApi_*" prototypes, whose
 * leading underscore is the PE cdecl decoration, not part of the C name. */
#include <TwcDolbyEncoderApi.h>

/* TwcAc3Enc -- ../I2jGstLib/DolbyEncoder/TwcAc3Enc.h:13/45 (size 588). */

void TwcAc3Enc_Init(TwcAc3Enc *self);
int  TwcAc3Enc_Start(TwcAc3Enc *self);
int  TwcAc3Enc_Stop(TwcAc3Enc *self);
void TwcAc3Enc_BuildSipPrms(TwcAc3Enc *self);
void TwcAc3Enc_BigFrame(TwcAc3Enc *self);
void TwcAc3Enc_SmallFrame(TwcAc3Enc *self);
int  TwcAc3Enc_Encode(TwcAc3Enc *self, ptrdiff_t num_chans, const int *pcm_off,
                      int fmt, unsigned char *pcm, unsigned char *ac3, int *nwords);

#ifdef __cplusplus
}
#endif
#endif /* TWC_AC3_ENC_H */
