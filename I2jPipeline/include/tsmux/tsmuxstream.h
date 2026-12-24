#ifndef I2J_RECON_TSMUXSTREAM_H
#define I2J_RECON_TSMUXSTREAM_H

/* ===========================================================================
 * tsmuxstream.h -- reconstructed interface of
 * ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c
 *
 * Per-PES-stream packetizer of TWC's mpegtsmux (buffer queue + PES header
 * writer + stream-type tables).  Types/enums are the DWARF originals
 * (tsmux/tsmuxstream.h:89-91/156 with the typedef at tsmuxcommon.h:125; the
 * headers were not recovered).
 * ===========================================================================*/

#include <glib.h>

/* release callback for a queued payload chunk (INFERRED from use:
 * buffer_release(buffer->data, buffer->user_data)) */

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"
#include "tsmuxcommon.h"     /* as upstream tsmuxstream.h:85 */

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
/* (static in tsmuxstream.c, as upstream: _tsmux_stream_bytes_avail :330,
 * tsmux_stream_consume :269 (regparm call at 0x42b461), find_pts_dts_within
 * :543, pes_header_length :507 (.isra.part 0x48789c), write_pes_header :575) */
void tsmux_stream_add_data(TsMuxStream * stream, guint8 * data, guint len, void * user_data, gint64 pts, gint64 dts, gboolean random_access);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:700 ea=0x42b994 */
gboolean tsmux_stream_at_pes_start(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:314 ea=0x42ad88 */
gint tsmux_stream_bytes_avail(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:351 ea=0x42adc8 */
gint tsmux_stream_bytes_in_buffer(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:367 ea=0x42aeac */
void tsmux_stream_free(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:229 ea=0x42acb4 */
gboolean tsmux_stream_get_data(TsMuxStream * stream, guint8 * buf, guint len);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:437 ea=0x42b274 */
void tsmux_stream_get_es_descrs(TsMuxStream * stream, guint8 * buf, guint16 * len);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:735 ea=0x42ba70 */
guint16 tsmux_stream_get_pid(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:215 ea=0x42ac78 */
guint64 tsmux_stream_get_pts(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:1031 ea=0x42bf84 */
gboolean tsmux_stream_initialize_pes_packet(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:383 ea=0x42aee8 */
gboolean tsmux_stream_is_pcr(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:1016 ea=0x42bf70 */
TsMuxStream * tsmux_stream_new(guint16 pid, TsMuxStreamType stream_type);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:122 ea=0x42aa78 */
void tsmux_stream_pcr_ref(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:986 ea=0x42bf00 */
void tsmux_stream_pcr_unref(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:1000 ea=0x42bf38 */
void tsmux_stream_set_buffer_release_func(TsMuxStream * stream, TsMuxStreamBufferReleaseFunc func);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:258 ea=0x42ad4c */

#endif /* I2J_RECON_TSMUXSTREAM_H */
