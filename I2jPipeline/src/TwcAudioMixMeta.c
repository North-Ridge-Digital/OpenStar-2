/* ===========================================================================
 * TwcAudioMixMeta.c - "TwcAuxioMixMeta" custom GstMeta implementation
 *              (TWC IntelliStar 2 HD I2 Pipeline, I2jGstLib).
 * ---------------------------------------------------------------------------
 * Purpose in the pipeline
 *   Carries 8 per-channel mix alpha bytes alongside audio buffers so the TWC
 *   live audio mixer (TwcAudioMixer.c / GstLiveAdder) can modulate how each
 *   source contributes to the mix.  The meta survives buffer copies/transforms
 *   via its transform function (payload is copied to the destination buffer's
 *   fresh meta).
 *
 * GStreamer contract
 *   API type   "TwcAuxioMixMetaAPI" (gst_meta_api_type_register, tags from
 *              the file-static tag array; see s_mix_meta_tags below)
 *   Impl       "TwcAuxioMixMeta" (gst_meta_register)
 *   Size       16  == sizeof(TwcAuxioMixMeta)  (GstMeta hdr + alpha[8])
 *   Handlers   twc_audio_mix_meta_init / _free / _transform (below)
 *   Add helper gst_buffer_add_twc_audio_mix_meta()
 *   Registration is lazy, behind g_once_init_enter/leave (the GStreamer
 *   boilerplate below is kept in its canonical form).
 *
 * Key data structures
 *   TwcAuxioMixMeta { GstMeta meta; TwcAuxioMixMetaData data; }  (16 bytes)
 *   TwcAuxioMixMetaData { guint8 alpha[8]; }                     (8 bytes)
 *   See include/TwcAudioMixMeta.h for the DWARF-derived layouts.
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcAudioMixMeta.c
 *               (DWARF v2 CU in I2JPipeline.exe, MinGW/GCC 4.7.0, base 0x400000)
 * Refined from: decomp_raw/hd/TwcAudioMixMeta.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <gst/gst.h> /* gst_meta_* / gst_buffer_add_meta */
#include "TwcAudioMixMeta.h"

/* GST_IS_BUFFER() expands to a test against the libgstreamer data export
 * _gst_buffer_type (Hex-Rays showed it with the PE "_" prefix). */

/* --- file-static (function-local statics in the original; GCC names them
 *     <name>_<CU-unique-id>, preserved here with readable aliases) --------- */

/* GST_ONCE: registered API GType ("TwcAuxioMixMetaAPI").
 * Raw name: type_16118. */
static GType s_mix_meta_api_type = 0;

/* GST_ONCE: registered GstMetaInfo ("TwcAuxioMixMeta", size 16).
 * Raw name: meta_info_16127. */
static const GstMetaInfo *s_mix_meta_info = 0;

/* Tag strings handed to gst_meta_api_type_register().  DWARF block static
 * tags (:51), .data 0x48d3a0 = { "origin", NULL }. */
static const gchar *s_mix_meta_tags[] = { "origin", NULL };

/* ===========================================================================
 * FUNCTION : twc_audio_mix_meta_free
 * ADDRESS  : 0x00418000 .. 0x00418001   (IDA ea 0x418000)
 * SOURCE   : ../I2jGstLib/TwcAudioMixMeta.c:40
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x691fc
 * SUMMARY  : GstMetaFreeFunction - empty body; the 8-byte payload owns no
 *            resources.
 * ========================================================================= */
void __cdecl twc_audio_mix_meta_free(GstMeta *meta, GstBuffer *buffer)
{
  ;
}

/* ===========================================================================
 * FUNCTION : twc_audio_mix_meta_init
 * ADDRESS  : 0x00418004 .. 0x0041801c   (IDA ea 0x418004)
 * SOURCE   : ../I2jGstLib/TwcAudioMixMeta.c:9
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x69246
 * SUMMARY  : GstMetaInitFunction - zero the alpha[8] payload, return TRUE.
 * ========================================================================= */
gboolean __cdecl twc_audio_mix_meta_init(GstMeta *meta, gpointer params, GstBuffer *buffer)
{
  /* Hex-Rays renders the 8 payload bytes (TwcAuxioMixMetaData, at +8 right
   * after the GstMeta header) as a second GstMeta slot: these two stores
   * write 0 at +8 and 0 at +12, i.e. alpha[8] = { 0 }. */
  meta[1].flags = GST_META_FLAG_NONE;
  meta[1].info = NULL;
  return 1;
}

/* ===========================================================================
 * FUNCTION : twc_audio_mix_meta_transform
 * ADDRESS  : 0x0041801c .. 0x00418144   (IDA ea 0x41801c)
 * SOURCE   : ../I2jGstLib/TwcAudioMixMeta.c:21
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x693ee
 * SUMMARY  : GstMetaTransformFunction - lazily (self-)register the meta type,
 *            then add a meta to transbuf and copy the alpha[8] payload into
 *            it.  Returns TRUE (also on the GST_IS_BUFFER fail path - as
 *            decompiled from the asm).
 * ========================================================================= */
gboolean __cdecl twc_audio_mix_meta_transform(
        GstBuffer *transbuf,
        GstMeta *meta,
        GstBuffer *buffer,
        GQuark type,
        gpointer data)
{
  GstMeta *newmeta;
  GType api_type;
  const GstMetaInfo *info;

  if ( !GST_IS_BUFFER(transbuf) )
  {
    /* NOTE: faithful to the asm - the warning fires but the function still
     * returns TRUE below.  (The assert macro name refers to the add helper;
     * the transform reuses the same check.) */
    g_return_if_fail_warning(NULL, "gst_buffer_add_twc_audio_mix_meta", "GST_IS_BUFFER (buffer)");
    return 1;
  }
  /* Canonical one-time registration of this meta implementation. */
  if ( g_atomic_pointer_get(&s_mix_meta_info) == 0 && g_once_init_enter(&s_mix_meta_info) != 0 )
  {
    if ( g_atomic_pointer_get(&s_mix_meta_api_type) == 0 && g_once_init_enter(&s_mix_meta_api_type) != 0 )
    {
      api_type = gst_meta_api_type_register("TwcAuxioMixMetaAPI", s_mix_meta_tags);
      g_once_init_leave(&s_mix_meta_api_type, api_type);
    }
    info = gst_meta_register(
           s_mix_meta_api_type,
           "TwcAuxioMixMeta",
           16,                                   /* == sizeof(TwcAuxioMixMeta) */
           twc_audio_mix_meta_init,
           twc_audio_mix_meta_free,
           twc_audio_mix_meta_transform);
    g_once_init_leave(&s_mix_meta_info, info);
  }
  newmeta = (GstMeta *)gst_buffer_add_meta(transbuf, s_mix_meta_info, NULL);
  if ( newmeta == NULL )
    return 1;
  /* Hex-Rays slot copy of the 8 payload bytes: copies data.alpha[8] from the
   * source meta to the newly added one (newmeta[1] == &newmeta->payload). */
  newmeta[1] = meta[1];
  return 1;
}

/* ===========================================================================
 * FUNCTION : twc_audio_mix_meta_api_get_type
 * ADDRESS  : 0x00418144 .. 0x00418196   (IDA ea 0x418144)
 * SOURCE   : ../I2jGstLib/TwcAudioMixMeta.c:48
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x6969d
 * SUMMARY  : Register ("TwcAuxioMixMetaAPI", tags) once and return its GType.
 * ========================================================================= */
GType twc_audio_mix_meta_api_get_type(void)
{
  GType api_type;

  if ( g_atomic_pointer_get(&s_mix_meta_api_type) == 0 && g_once_init_enter(&s_mix_meta_api_type) != 0 )
  {
    api_type = gst_meta_api_type_register("TwcAuxioMixMetaAPI", s_mix_meta_tags);
    g_once_init_leave(&s_mix_meta_api_type, api_type);
  }
  return s_mix_meta_api_type;
}

/* ===========================================================================
 * FUNCTION : twc_audio_mix_meta_get_info
 * ADDRESS  : 0x00418198 .. 0x0041825b   (IDA ea 0x418198)
 * SOURCE   : ../I2jGstLib/TwcAudioMixMeta.c:64
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x69753
 * SUMMARY  : Register "TwcAuxioMixMeta" (size 16, init/free/transform) once
 *            and return its GstMetaInfo.
 * ========================================================================= */
const GstMetaInfo *twc_audio_mix_meta_get_info(void)
{
  const GstMetaInfo *info;
  GType api_type;

  if ( g_atomic_pointer_get(&s_mix_meta_info) != 0 || g_once_init_enter(&s_mix_meta_info) == 0 )
    return s_mix_meta_info;
  if ( g_atomic_pointer_get(&s_mix_meta_api_type) == 0 && g_once_init_enter(&s_mix_meta_api_type) != 0 )
  {
    api_type = gst_meta_api_type_register("TwcAuxioMixMetaAPI", s_mix_meta_tags);
    g_once_init_leave(&s_mix_meta_api_type, api_type);
  }
  info = gst_meta_register(
         s_mix_meta_api_type,
         "TwcAuxioMixMeta",
         16,
         twc_audio_mix_meta_init,
         twc_audio_mix_meta_free,
         twc_audio_mix_meta_transform);
  g_once_init_leave(&s_mix_meta_info, info);
  return s_mix_meta_info;
}

/* ===========================================================================
 * FUNCTION : gst_buffer_add_twc_audio_mix_meta
 * ADDRESS  : 0x0041825c .. 0x00418364   (IDA ea 0x41825c)
 * SOURCE   : ../I2jGstLib/TwcAudioMixMeta.c:83
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x698cd
 * SUMMARY  : Public accessor: attach a fresh (zeroed) TwcAuxioMixMeta to a
 *            buffer; NULL + GST_IS_BUFFER warning on a bad buffer.
 * ========================================================================= */
TwcAuxioMixMeta *__cdecl gst_buffer_add_twc_audio_mix_meta(GstBuffer *buffer)
{
  const GstMetaInfo *info;
  GType api_type;

  if ( GST_IS_BUFFER(buffer) )
  {
    /* Same lazy registration block as twc_audio_mix_meta_get_info(). */
    if ( g_atomic_pointer_get(&s_mix_meta_info) == 0 && g_once_init_enter(&s_mix_meta_info) != 0 )
    {
      if ( g_atomic_pointer_get(&s_mix_meta_api_type) == 0 && g_once_init_enter(&s_mix_meta_api_type) != 0 )
      {
        api_type = gst_meta_api_type_register("TwcAuxioMixMetaAPI", s_mix_meta_tags);
        g_once_init_leave(&s_mix_meta_api_type, api_type);
      }
      info = gst_meta_register(
             s_mix_meta_api_type,
             "TwcAuxioMixMeta",
             16,
             twc_audio_mix_meta_init,
             twc_audio_mix_meta_free,
             twc_audio_mix_meta_transform);
      g_once_init_leave(&s_mix_meta_info, info);
    }
    return (TwcAuxioMixMeta *)gst_buffer_add_meta(buffer, s_mix_meta_info, NULL);
  }
  else
  {
    g_return_if_fail_warning(NULL, "gst_buffer_add_twc_audio_mix_meta", "GST_IS_BUFFER (buffer)");
    return NULL;
  }
}
