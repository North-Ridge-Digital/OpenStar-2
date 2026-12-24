/* ===========================================================================
 * TwcAudioMixMeta.h - "TwcAuxioMixMeta": custom GstMeta that rides audio
 *              buffers through the TWC live audio mixer (TWC IntelliStar 2 HD
 *              I2 Pipeline).  Reconstructed from DWARF of I2JPipeline.exe
 *              (PE32 i386 MinGW/GCC 4.7.0, DWARF v2).
 *
 * GStreamer meta contract (from the gst_meta_*_register calls in
 * src/TwcAudioMixMeta.c)
 *   API type name : "TwcAuxioMixMetaAPI"  (gst_meta_api_type_register)
 *   Impl name     : "TwcAuxioMixMeta"     (gst_meta_register)
 *   Instance size : 16 bytes = GstMeta (8) + TwcAuxioMixMetaData (8)
 *   init          : twc_audio_mix_meta_init      (zeroes the payload)
 *   free          : twc_audio_mix_meta_free      (no-op: payload owns nothing)
 *   transform     : twc_audio_mix_meta_transform (copies the payload onto
 *                   the meta added to the destination buffer)
 *   accessor      : gst_buffer_add_twc_audio_mix_meta() adds one to a buffer.
 *
 * Payload: 8 alpha bytes (one per audio channel/input slot).  INFERRED: they
 * carry per-source mix transparency ("alpha") for the mixer consumer (the
 * GstLiveAdder-based TwcAudioMixer, ../I2jGstLib/TwcAudioMixer.c); the field
 * name alpha and the 8-wide array are DWARF facts, the meaning is inferred.
 *
 * Traceability
 * ------------
 * Types   : DWARF _TwcAuxioMixMeta (TwcAudioMixMeta.h:21) and
 *           _twcanon_5e930 TwcAuxioMixMetaData (TwcAudioMixMeta.h:13) -
 *           include_raw/hd/types_twc.h:1320 / :3048
 * Original: ../I2jGstLib/TwcAudioMixMeta.c / TwcAudioMixMeta.h
 * ========================================================================= */

#ifndef TWCAUDIOMIXMETA_H
#define TWCAUDIOMIXMETA_H

#include <glib.h>   /* GLib-2.0: gsize/gpointer/GType/gboolean/gchar */
#include <gst/gst.h> /* GStreamer-1.0: GstMeta, GstBuffer, GstMetaInfo, GQuark */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* DWARF: ../I2jGstLib/TwcAudioMixMeta.h:13  (size 8) */

/* DWARF: ../I2jGstLib/TwcAudioMixMeta.h:21  (size 16) */

/* ../I2jGstLib/TwcAudioMixMeta.c:48  ea=0x418144
 * Lazily register/return the "TwcAuxioMixMetaAPI" meta API GType. */
GType twc_audio_mix_meta_api_get_type(void);

/* ../I2jGstLib/TwcAudioMixMeta.c:64  ea=0x418198
 * Lazily register/return the "TwcAuxioMixMeta" GstMetaInfo (size 16). */
const GstMetaInfo *twc_audio_mix_meta_get_info(void);

/* ../I2jGstLib/TwcAudioMixMeta.c:9  ea=0x418004
 * GstMetaInitFunction: zero the payload, return TRUE. */
gboolean twc_audio_mix_meta_init(GstMeta *meta, gpointer params, GstBuffer *buffer);

/* ../I2jGstLib/TwcAudioMixMeta.c:40  ea=0x418000
 * GstMetaFreeFunction: no-op (the payload owns no resources). */
void twc_audio_mix_meta_free(GstMeta *meta, GstBuffer *buffer);

/* ../I2jGstLib/TwcAudioMixMeta.c:21  ea=0x41801c
 * GstMetaTransformFunction: attach a copy of this meta to transbuf. */
gboolean twc_audio_mix_meta_transform(GstBuffer *transbuf, GstMeta *meta,
                                      GstBuffer *buffer, GQuark type, gpointer data);

/* ../I2jGstLib/TwcAudioMixMeta.h:41 / TwcAudioMixMeta.c:83  ea=0x41825c
 * Add a fresh TwcAuxioMixMeta to buffer; returns NULL on a bad buffer. */
TwcAuxioMixMeta *gst_buffer_add_twc_audio_mix_meta(GstBuffer *buffer);

#endif /* TWCAUDIOMIXMETA_H */
