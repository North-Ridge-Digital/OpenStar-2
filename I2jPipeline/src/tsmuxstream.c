/* ===========================================================================
 * tsmuxstream.c -- per-PES-stream packetizer state machine (mpegtsmux)
 *
 * Purpose in the pipeline
 * -----------------------
 * TWC's copy of the gst mpegtsmux "tsmux" stream object: it owns one
 * elementary stream on its way into the outgoing transport stream (used by
 * the encode/output path's TwcMpegTsMux).  Each TsMuxStream accumulates
 * payload buffers (tsmux_stream_add_data), stamps out PES packet headers
 * (tsmux_stream_get_data -> the H.222.0 PES header writer with PTS/DTS 33-bit
 * encoding and 0xFF stuffing) and hands payload bytes to the TS packetizer,
 * tracking PES boundaries (state HEADER/PACKET), the per-PES payload budget
 * and the "last" timestamps used for PCR/ES descriptors.  Stream-type driven
 * PES stream ids and PMT ES descriptors come from tsmux_stream_new and
 * tsmux_stream_get_es_descrs (AC-3 language + AC-3 descriptors, H.264/Dirac
 * registration, DVB subtitling/teletext).
 *
 * Key data structures
 * -------------------
 * - TsMuxStream (tsmux/tsmuxstream.h:156 via tsmuxcommon.h:125, size 456):
 *   state, pi (pid + PES flag bits + pes_header_length), stream_type/id/
 *   id_extended/is_video_stream, the buffer GList + cur_buffer and
 *   cur_buffer_consumed, bytes_avail / pes_payload_size /
 *   cur_pes_payload_size / pes_bytes_written / payload_len, pts/dts +
 *   last_pts/last_dts + db_last_pts/db_last_dts (trace), PCR bookkeeping
 *   (pcr_ref, last_pcr_gst), AC-3 metadata (iso_639_language_code,
 *   iso_639_audio_type, audio_sampling/bitrate/bsmod/channels/surround) and
 *   the buffer_release callback.
 * - TsMuxStreamBuffer (tsmuxstream.h:91, size 32): {data(+0), size(+4),
 *   pts(+8), dts(+16), random_access(+24), user_data(+28)} -- one queued
 *   payload chunk; freed via g_slice_free1(32, ...).
 * - pi.flags bits as used below (INFERRED from the header writer): 0x001
 *   random access/start, 0x100 write a PES header, 0x200 PTS present,
 *   0x400 PTS+DTS present, 0x1000 PES private data / id_extended prefix,
 *   0x2000 marker nibble variant (0x85 vs 0x83).
 *
 * GStreamer hooks: none directly (library object of the TwcMpegTsMux
 * element); debug lines go to the 'mpegtsmux' category.
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c
 * Funcs  : 17 @ 0x0042a920 .. 0x0042bfca (+ the .isra/.part fragment at
 *          0x0048789c).  Each function keeps address + original source line +
 *          DWARF DIE locator.
 *
 * Reconstruction method (this revision)
 * -------------------------------------
 * The DWARF decl_lines of this CU equal those of gst-plugins-bad 1.0.7
 * gst/mpegtsmux/tsmux/tsmuxstream.c up to small, local shifts, and every
 * function body agrees with the upstream code except for the TWC additions
 * marked "TWC:" below (checked function by function against the HD build;
 * addresses per function).  The upstream text is therefore used as the
 * spelling of the shared code (Copyright 2006 BBC and Fluendo S.A.; MPL 1.1 /
 * LGPL / GPL / MIT, see the upstream file), and the Hex-Rays export
 * (decomp_raw/hd/tsmuxstream.c) is the evidence for each statement.
 * ===========================================================================*/

#include <string.h>

#include <gst/gst.h>
#include "I2jBuildConfig.h"  /* I2J_V615 */
#include "tsmux/tsmuxcommon.h"
#include "tsmux/tsmuxstream.h"   /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h */

#define GST_CAT_DEFAULT mpegtsmux_debug   /* one category, 0x4d5320, shared with mpegtsmux.c/tsmux.c */

static guint8 tsmux_stream_pes_header_length (TsMuxStream * stream);
static void tsmux_stream_write_pes_header (TsMuxStream * stream, guint8 * data);
static void tsmux_stream_find_pts_dts_within (TsMuxStream * stream, guint bound,
    gint64 * pts, gint64 * dts);

/* tsmuxstream.h:91 declares the tag only (DWARF: no members); the body is
 * file-private.  32 bytes: g_slice_alloc (32) in tsmux_stream_add_data
 * (0x42b994) stores data +0, size +4, pts +8, dts +16, random_access +24,
 * user_data +28 -- the upstream layout. */
struct TsMuxStreamBuffer
{
  guint8 *data;
  guint32 size;

  /* PTS & DTS associated with the contents of this buffer */
  gint64 pts;
  gint64 dts;

  /* data represents random access point */
  gboolean random_access;

  /* user_data for release function */
  void *user_data;
};

/* tsmux_stream_new @ 0x42aa78 .. 0x42ac78   tsmuxstream.c:122
 * TWC: AC-3 is carried with stream_id 0xBD (private_stream_1) while keeping
 * the 0x71 extended id and the EXT_STREAMID flag (the AC-3 arm overwrites the
 * shared 0xFD with 0xBD); the PCR time field is last_pcr_gst (+392). */
TsMuxStream *
tsmux_stream_new (guint16 pid, TsMuxStreamType stream_type)
{
  TsMuxStream *stream = g_slice_new0 (TsMuxStream);

  stream->state = TSMUX_STREAM_STATE_HEADER;
  stream->pi.pid = pid;
  stream->stream_type = stream_type;

  stream->pes_payload_size = 0;
  stream->cur_pes_payload_size = 0;
  stream->pes_bytes_written = 0;

  switch (stream_type) {
    case TSMUX_ST_VIDEO_MPEG1:
    case TSMUX_ST_VIDEO_MPEG2:
    case TSMUX_ST_VIDEO_MPEG4:
    case TSMUX_ST_VIDEO_H264:
      /* FIXME: Assign sequential IDs? */
      stream->id = 0xE0;
      stream->pi.flags |= TSMUX_PACKET_FLAG_PES_FULL_HEADER;
      stream->is_video_stream = TRUE;
      break;
    case TSMUX_ST_AUDIO_AAC:
    case TSMUX_ST_AUDIO_MPEG1:
    case TSMUX_ST_AUDIO_MPEG2:
      /* FIXME: Assign sequential IDs? */
      stream->id = 0xC0;
      stream->pi.flags |= TSMUX_PACKET_FLAG_PES_FULL_HEADER;
      break;
    case TSMUX_ST_VIDEO_DIRAC:
    case TSMUX_ST_PS_AUDIO_LPCM:
    case TSMUX_ST_PS_AUDIO_AC3:
    case TSMUX_ST_PS_AUDIO_DTS:
      stream->id = 0xFD;
      /* FIXME: assign sequential extended IDs? */
      switch (stream_type) {
        case TSMUX_ST_VIDEO_DIRAC:
          stream->id_extended = 0x60;
          stream->is_video_stream = TRUE;
          break;
        case TSMUX_ST_PS_AUDIO_LPCM:
          stream->id_extended = 0x80;
          break;
        case TSMUX_ST_PS_AUDIO_AC3:
          stream->id_extended = 0x71;
          stream->id = 0xBD;    /* TWC: private_stream_1 for AC-3 */
          break;
        case TSMUX_ST_PS_AUDIO_DTS:
          stream->id_extended = 0x82;
          break;
        default:
          break;
      }
      stream->pi.flags |=
          TSMUX_PACKET_FLAG_PES_FULL_HEADER |
          TSMUX_PACKET_FLAG_PES_EXT_STREAMID;
      break;
    case TSMUX_ST_PS_TELETEXT:
      /* needs fixes PES header length */
      stream->pi.pes_header_length = 36;
    case TSMUX_ST_PS_DVB_SUBPICTURE:
      /* private stream 1 */
      stream->id = 0xBD;
      stream->stream_type = TSMUX_ST_PRIVATE_DATA;
      stream->pi.flags |=
          TSMUX_PACKET_FLAG_PES_FULL_HEADER |
          TSMUX_PACKET_FLAG_PES_DATA_ALIGNMENT;

      break;
    default:
      g_critical ("Stream type 0x%0x not yet implemented", stream_type);
      break;
  }

  stream->last_pts = -1;
  stream->last_dts = -1;

  stream->pcr_ref = 0;
  stream->last_pcr_gst = -1;

  return stream;
}

/* tsmux_stream_get_pid @ 0x42ac78 .. 0x42acb1   tsmuxstream.c:215 */
guint16
tsmux_stream_get_pid (TsMuxStream * stream)
{
  g_return_val_if_fail (stream != NULL, G_MAXUINT16);

  return stream->pi.pid;
}

/* tsmux_stream_free @ 0x42acb4 .. 0x42ad4b   tsmuxstream.c:229 */
void
tsmux_stream_free (TsMuxStream * stream)
{
  GList *cur;

  g_return_if_fail (stream != NULL);

  /* free buffers */
  for (cur = stream->buffers; cur; cur = cur->next) {
    TsMuxStreamBuffer *tmbuf = (TsMuxStreamBuffer *) cur->data;

    if (stream->buffer_release)
      stream->buffer_release (tmbuf->data, tmbuf->user_data);
    g_slice_free (TsMuxStreamBuffer, tmbuf);
  }
  g_list_free (stream->buffers);

  g_slice_free (TsMuxStream, stream);
}

/* tsmux_stream_set_buffer_release_func @ 0x42ad4c .. 0x42ad88   tsmuxstream.c:258 */
void
tsmux_stream_set_buffer_release_func (TsMuxStream * stream,
    TsMuxStreamBufferReleaseFunc func)
{
  g_return_if_fail (stream != NULL);

  stream->buffer_release = func;
}

/* tsmux_stream_consume @ 0x42a920 .. 0x42aa78   tsmuxstream.c:269
 * static: called with stream in %eax and len in %edx (GCC local calling
 * convention), from tsmux_stream_get_data only. */
/* Advance the current packet stream position by len bytes.
 * Mustn't consume more than available in the current packet */
static void
tsmux_stream_consume (TsMuxStream * stream, guint len)
{
  g_assert (stream->cur_buffer != NULL);
  g_assert (len <= stream->cur_buffer->size - stream->cur_buffer_consumed);

  stream->cur_buffer_consumed += len;
  stream->bytes_avail -= len;

  if (stream->cur_buffer_consumed == 0)
    return;

  if (stream->cur_buffer->pts != -1) {
    stream->last_pts = stream->cur_buffer->pts;
    stream->last_dts = stream->cur_buffer->dts;
  } else if (stream->cur_buffer->dts != -1)
    stream->last_dts = stream->cur_buffer->dts;

  if (stream->cur_buffer_consumed == stream->cur_buffer->size) {
    /* Current packet is completed, move along */
    stream->buffers = g_list_delete_link (stream->buffers, stream->buffers);

    if (stream->buffer_release) {
      stream->buffer_release (stream->cur_buffer->data,
          stream->cur_buffer->user_data);
    }

    g_slice_free (TsMuxStreamBuffer, stream->cur_buffer);
    stream->cur_buffer = NULL;
    /* FIXME: As a hack, for unbounded streams, start a new PES packet for each
     * incoming packet we receive. This assumes that incoming data is 
     * packetised sensibly - ie, every video frame */
    if (stream->cur_pes_payload_size == 0)
      stream->state = TSMUX_STREAM_STATE_HEADER;
  }
}

/* tsmux_stream_at_pes_start @ 0x42ad88 .. 0x42adc6   tsmuxstream.c:314 */
gboolean
tsmux_stream_at_pes_start (TsMuxStream * stream)
{
  g_return_val_if_fail (stream != NULL, FALSE);

  return stream->state == TSMUX_STREAM_STATE_HEADER;
}

/* _tsmux_stream_bytes_avail   tsmuxstream.c:330 (inlined everywhere) */
static inline gint
_tsmux_stream_bytes_avail (TsMuxStream * stream)
{
  gint bytes_avail;

  g_return_val_if_fail (stream != NULL, 0);

  if (stream->cur_pes_payload_size != 0)
    bytes_avail = stream->cur_pes_payload_size - stream->pes_bytes_written;
  else
    bytes_avail = stream->bytes_avail;

  bytes_avail = MIN (bytes_avail, stream->bytes_avail);

  /* Calculate the number of bytes available in the current PES */
  if (stream->state == TSMUX_STREAM_STATE_HEADER)
    bytes_avail += tsmux_stream_pes_header_length (stream);

  return bytes_avail;
}

/* tsmux_stream_bytes_avail @ 0x42adc8 .. 0x42aeac   tsmuxstream.c:351 */
gint
tsmux_stream_bytes_avail (TsMuxStream * stream)
{
  g_return_val_if_fail (stream != NULL, 0);

  return _tsmux_stream_bytes_avail (stream);
}

/* tsmux_stream_bytes_in_buffer @ 0x42aeac .. 0x42aee6   tsmuxstream.c:367 */
gint
tsmux_stream_bytes_in_buffer (TsMuxStream * stream)
{
  g_return_val_if_fail (stream != NULL, 0);

  return stream->bytes_avail;
}

/* tsmux_stream_initialize_pes_packet @ 0x42aee8 .. 0x42b271   tsmuxstream.c:383
 * (tsmux_stream_find_pts_dts_within inlined three times) */
gboolean
tsmux_stream_initialize_pes_packet (TsMuxStream * stream)
{
  if (stream->state != TSMUX_STREAM_STATE_HEADER)
    return TRUE;

  if (stream->pes_payload_size != 0) {
    /* Use prescribed fixed PES payload size */
    stream->cur_pes_payload_size = stream->pes_payload_size;
    tsmux_stream_find_pts_dts_within (stream, stream->cur_pes_payload_size,
        &stream->pts, &stream->dts);
  } else if (stream->is_video_stream) {
    /* Unbounded for video streams */
    stream->cur_pes_payload_size = 0;
    tsmux_stream_find_pts_dts_within (stream, stream->bytes_avail, &stream->pts,
        &stream->dts);
  } else {
    /* Output a PES packet of all currently available bytes otherwise */
    stream->cur_pes_payload_size = stream->bytes_avail;
    tsmux_stream_find_pts_dts_within (stream, stream->cur_pes_payload_size,
        &stream->pts, &stream->dts);
  }

  stream->pi.flags &= ~(TSMUX_PACKET_FLAG_PES_WRITE_PTS_DTS |
      TSMUX_PACKET_FLAG_PES_WRITE_PTS);

  if (stream->pts != -1 && stream->dts != -1 && stream->pts != stream->dts)
    stream->pi.flags |= TSMUX_PACKET_FLAG_PES_WRITE_PTS_DTS;
  else {
    if (stream->pts != -1)
      stream->pi.flags |= TSMUX_PACKET_FLAG_PES_WRITE_PTS;
  }

  if (stream->buffers) {
    TsMuxStreamBuffer *buf = (TsMuxStreamBuffer *) (stream->buffers->data);
    if (buf->random_access) {
      stream->pi.flags |= TSMUX_PACKET_FLAG_RANDOM_ACCESS;
      stream->pi.flags |= TSMUX_PACKET_FLAG_ADAPTATION;
    }
  }

  return TRUE;
}

/* tsmux_stream_get_data @ 0x42b274 .. 0x42b992   tsmuxstream.c:437
 * (tsmux_stream_write_pes_header inlined)
 * TWC: records the size of every payload chunk handed out in payload_len
 * (TsMuxStream +428, stored next to the pes_bytes_written update). */
gboolean
tsmux_stream_get_data (TsMuxStream * stream, guint8 * buf, guint len)
{
  g_return_val_if_fail (stream != NULL, FALSE);
  g_return_val_if_fail (buf != NULL, FALSE);

  if (stream->state == TSMUX_STREAM_STATE_HEADER) {
    guint8 pes_hdr_length;

    pes_hdr_length = tsmux_stream_pes_header_length (stream);

    /* Submitted buffer must be at least as large as the PES header */
    if (len < pes_hdr_length)
      return FALSE;

    TS_DEBUG ("Writing PES header of length %u and payload %d",
        pes_hdr_length, stream->cur_pes_payload_size);
    tsmux_stream_write_pes_header (stream, buf);

    len -= pes_hdr_length;
    buf += pes_hdr_length;

    stream->state = TSMUX_STREAM_STATE_PACKET;
  }

  if (len > (guint) _tsmux_stream_bytes_avail (stream))
    return FALSE;

  stream->pes_bytes_written += len;
  stream->payload_len = len;    /* TWC */

  if (stream->cur_pes_payload_size != 0 &&
      stream->pes_bytes_written == stream->cur_pes_payload_size) {
    TS_DEBUG ("Finished PES packet");
    stream->state = TSMUX_STREAM_STATE_HEADER;
    stream->pes_bytes_written = 0;
  }

  while (len > 0) {
    guint32 avail;
    guint8 *cur;

    if (stream->cur_buffer == NULL) {
      /* Start next packet */
      if (stream->buffers == NULL)
        return FALSE;
      stream->cur_buffer = (TsMuxStreamBuffer *) (stream->buffers->data);
      stream->cur_buffer_consumed = 0;
    }

    /* Take as much as we can from the current buffer */
    avail = stream->cur_buffer->size - stream->cur_buffer_consumed;
    cur = stream->cur_buffer->data + stream->cur_buffer_consumed;
    if (avail < len) {
      memcpy (buf, cur, avail);
      tsmux_stream_consume (stream, avail);

      buf += avail;
      len -= avail;
    } else {
      memcpy (buf, cur, len);
      tsmux_stream_consume (stream, len);

      len = 0;
    }
  }

  return TRUE;
}

/* tsmux_stream_pes_header_length   tsmuxstream.c:507
 * inlined; the out-of-line '.isra.1.part.2' piece at 0x48789c is only the
 * g_assert failure path (g_assertion_message_expr, line 532). */
static guint8
tsmux_stream_pes_header_length (TsMuxStream * stream)
{
  guint8 packet_len;

  /* Calculate the length of the header for this stream */

  /* start_code prefix + stream_id + pes_packet_length = 6 bytes */
  packet_len = 6;

  if (stream->pi.flags & TSMUX_PACKET_FLAG_PES_FULL_HEADER) {
    /* For a PES 'full header' we have at least 3 more bytes, 
     * and then more based on flags */
    packet_len += 3;
    if (stream->pi.flags & TSMUX_PACKET_FLAG_PES_WRITE_PTS_DTS) {
      packet_len += 10;
    } else if (stream->pi.flags & TSMUX_PACKET_FLAG_PES_WRITE_PTS) {
      packet_len += 5;
    }
    if (stream->pi.flags & TSMUX_PACKET_FLAG_PES_EXT_STREAMID) {
      /* Need basic extension flags (1 byte), plus 2 more bytes for the 
       * length + extended stream id */
      packet_len += 3;
    }
    if (stream->pi.pes_header_length) {
      /* check for consistency, then we can add stuffing */
      g_assert (packet_len <= stream->pi.pes_header_length + 6 + 3);
      packet_len = stream->pi.pes_header_length + 6 + 3;
    }
  }

  return packet_len;
}

/* tsmux_stream_find_pts_dts_within   tsmuxstream.c:543 (inlined) */
/* Find a PTS/DTS to write into the pes header within the next bound bytes
 * of the data */
static void
tsmux_stream_find_pts_dts_within (TsMuxStream * stream, guint bound,
    gint64 * pts, gint64 * dts)
{
  GList *cur;

  *pts = -1;
  *dts = -1;

  for (cur = stream->buffers; cur; cur = cur->next) {
    TsMuxStreamBuffer *curbuf = cur->data;

    /* FIXME: This isn't quite correct - if the 'bound' is within this
     * buffer, we don't know if the timestamp is before or after the split
     * so we shouldn't return it */
    if (bound <= curbuf->size) {
      *pts = curbuf->pts;
      *dts = curbuf->dts;
      return;
    }

    /* Have we found a buffer with pts/dts set? */
    if (curbuf->pts != -1 || curbuf->dts != -1) {
      *pts = curbuf->pts;
      *dts = curbuf->dts;
      return;
    }

    bound -= curbuf->size;
  }
}

/* tsmux_stream_write_pes_header   tsmuxstream.c:575 (inlined into get_data)
 * TWC: with trace_flags bit 0, PTS/DTS sanity tracing on every header that
 * carries timestamps (strings at the g_printerr calls 0x42b6f0..0x42b7a0;
 * 3003 = one 29.97 Hz frame in 90 kHz; ___moddi3 at 0x42b73b/0x42b777). */
static void
tsmux_stream_write_pes_header (TsMuxStream * stream, guint8 * data)
{
  guint16 length_to_write;
  guint8 hdr_len = tsmux_stream_pes_header_length (stream);
  guint8 *orig_data = data;

  /* start_code prefix + stream_id + pes_packet_length = 6 bytes */
  data[0] = 0x00;
  data[1] = 0x00;
  data[2] = 0x01;
  data[3] = stream->id;
  data += 4;

  /* Write 2 byte PES packet length here. 0 (unbounded) is only
   * valid for video packets */
  if (stream->cur_pes_payload_size != 0) {
    length_to_write = hdr_len + stream->cur_pes_payload_size - 6;
  } else {
    length_to_write = 0;
  }

  tsmux_put16 (&data, length_to_write);

  if (stream->pi.flags & TSMUX_PACKET_FLAG_PES_FULL_HEADER) {
    guint8 flags = 0;

#if I2J_V615
    /* 6.15.1: tsmux_stream_get_data 0x42c3e8 (write_pes_header inlined),
     * 0x42c48b "movb $0x85,0x6(%ebx)"; the 6.14.1 line-table rows
     * tsmuxstream.c:602/603 (the TSMUX_PACKET_FLAG_PES_DATA_ALIGNMENT test,
     * 6.14.1 0x42b389/0x42b38f) are gone and every surrounding row keeps
     * its number.  Every PES header now carries data_alignment_indicator=1,
     * whatever the stream's pi.flags say.
     * INFERRED: the exact source text (constant 0x85 vs 0x81|0x4, test
     * commented out vs deleted with a blank line kept). */
    /* Not scrambled, original, not-copyrighted, data_alignment set */
    flags = 0x85;
#else
    /* Not scrambled, original, not-copyrighted, data_alignment not specified */
    flags = 0x81;
    if (stream->pi.flags & TSMUX_PACKET_FLAG_PES_DATA_ALIGNMENT)
      flags |= 0x4;
#endif
    *data++ = flags;
    flags = 0;

    /* Flags */
    if (stream->pi.flags & TSMUX_PACKET_FLAG_PES_WRITE_PTS_DTS)
      flags |= 0xC0;
    else if (stream->pi.flags & TSMUX_PACKET_FLAG_PES_WRITE_PTS)
      flags |= 0x80;
    if (stream->pi.flags & TSMUX_PACKET_FLAG_PES_EXT_STREAMID)
      flags |= 0x01;            /* Enable PES_extension_flag */
    *data++ = flags;

    /* Header length is the total pes length, 
     * minus the 9 bytes of start codes, flags + hdr_len */
    g_return_if_fail (hdr_len >= 9);
    *data++ = (hdr_len - 9);

    /* TWC: timestamp trace */
    if ((stream->pi.flags & (TSMUX_PACKET_FLAG_PES_WRITE_PTS_DTS |
                TSMUX_PACKET_FLAG_PES_WRITE_PTS)) && (stream->trace_flags & 1)) {
      gint64 pts = stream->pts;
      gint64 dts = stream->dts;

      if (stream->db_last_pts != 0) {
        if (pts - dts < 0)
          g_printerr ("TsMux: pts < dts, delta=%d\n", (int) (pts - dts));
        if ((pts - stream->db_last_pts) % 3003 != 0)
          g_printerr ("TsMux: pts inc funny, delta=%d\n",
              (int) (pts - stream->db_last_pts));
        if ((dts - stream->db_last_dts) % 3003 != 0)
          g_printerr ("TsMux: dts inc funny, delta=%d\n",
              (int) (dts - stream->db_last_dts));
      }
      stream->db_last_pts = pts;
      stream->db_last_dts = dts;
    }

    if (stream->pi.flags & TSMUX_PACKET_FLAG_PES_WRITE_PTS_DTS) {
      tsmux_put_ts (&data, 0x3, stream->pts);
      tsmux_put_ts (&data, 0x1, stream->dts);
    } else if (stream->pi.flags & TSMUX_PACKET_FLAG_PES_WRITE_PTS) {
      tsmux_put_ts (&data, 0x2, stream->pts);
    }
    if (stream->pi.flags & TSMUX_PACKET_FLAG_PES_EXT_STREAMID) {
      guint8 ext_len;

      flags = 0x0f;             /* (reserved bits) | PES_extension_flag_2 */
      *data++ = flags;

      ext_len = 1;              /* Only writing 1 byte into the extended fields */
      *data++ = 0x80 | ext_len;
      /* Write the extended streamID */
      *data++ = stream->id_extended;
    }
    /* write stuffing bytes if fixed PES header length requested */
    if (stream->pi.pes_header_length)
      while (data < orig_data + stream->pi.pes_header_length + 9)
        *data++ = 0xff;
  }
}

/* tsmux_stream_add_data @ 0x42b994 .. 0x42ba70   tsmuxstream.c:700 */
void
tsmux_stream_add_data (TsMuxStream * stream, guint8 * data, guint len,
    void *user_data, gint64 pts, gint64 dts, gboolean random_access)
{
  TsMuxStreamBuffer *packet;

  g_return_if_fail (stream != NULL);

  packet = g_slice_new (TsMuxStreamBuffer);
  packet->data = data;
  packet->size = len;
  packet->user_data = user_data;
  packet->random_access = random_access;

  packet->pts = pts;
  packet->dts = dts;

  if (stream->bytes_avail == 0)
    stream->last_pts = pts;

  stream->bytes_avail += len;
  stream->buffers = g_list_append (stream->buffers, packet);
}

/* tsmux_stream_get_es_descrs @ 0x42ba70 .. 0x42bf00   tsmuxstream.c:735
 * TWC changes in the AC-3 case (HD 0x42bb..):
 *   - an ISO 639 language descriptor (tag 0x0A, len 4) first, language from
 *     iso_639_language_code (default "eng") + iso_639_audio_type;
 *   - bit_rate_code byte ORed with audio_surround (surround_mode bits);
 *   - bsmod in the top 3 bits of the channels byte, full_svc set for bsmod
 *     0 and 2..7 (not for 1 = music and effects);
 *   - last byte (langcod) 0xFF instead of 0x00. */
void
tsmux_stream_get_es_descrs (TsMuxStream * stream, guint8 * buf, guint16 * len)
{
  guint8 *pos;

  g_return_if_fail (stream != NULL);

  if (buf == NULL) {
    if (len != NULL)
      *len = 0;
    return;
  }

  /* Based on the stream type, write out any descriptors to go in the 
   * PMT ES_info field */
  pos = buf;

  /* tag (registration_descriptor), length, format_identifier */
  switch (stream->stream_type) {
    case TSMUX_ST_AUDIO_AAC:
      /* FIXME */
      break;
    case TSMUX_ST_VIDEO_MPEG4:
      /* FIXME */
      break;
    case TSMUX_ST_VIDEO_H264:
      *pos++ = 0x05;
      *pos++ = 8;
      *pos++ = 0x48;            /* 'H' */
      *pos++ = 0x44;            /* 'D' */
      *pos++ = 0x4D;            /* 'M' */
      *pos++ = 0x56;            /* 'V' */
      /* FIXME : Not sure about this additional_identification_info */
      *pos++ = 0xFF;
      *pos++ = 0x1B;
      *pos++ = 0x44;
      *pos++ = 0x3F;
      break;
    case TSMUX_ST_VIDEO_DIRAC:
      *pos++ = 0x05;
      *pos++ = 4;
      *pos++ = 0x64;            /* 'd' */
      *pos++ = 0x72;            /* 'r' */
      *pos++ = 0x61;            /* 'a' */
      *pos++ = 0x63;            /* 'c' */
      break;
    case TSMUX_ST_PS_AUDIO_AC3:
    {
      const gchar *lang = stream->iso_639_language_code;

      /* TWC: ISO_639_language_descriptor */
      if (lang == NULL)
        lang = "eng";
      *pos++ = 0x0A;
      *pos++ = 4;
      *pos++ = lang[0];
      *pos++ = lang[1];
      *pos++ = lang[2];
      *pos++ = stream->iso_639_audio_type;

      *pos++ = 0x05;
      *pos++ = 4;
      *pos++ = 0x41;            /* 'A' */
      *pos++ = 0x43;            /* 'C' */
      *pos++ = 0x2D;            /* '-' */
      *pos++ = 0x33;            /* '3' */

      /* audio_stream_descriptor () | ATSC A/52-2001 Annex A
       *
       * descriptor_tag       8 uimsbf
       * descriptor_length    8 uimsbf
       * sample_rate_code     3 bslbf
       * bsid                 5 bslbf
       * bit_rate_code        6 bslbf
       * surround_mode        2 bslbf
       * bsmod                3 bslbf
       * num_channels         4 bslbf
       * full_svc             1 bslbf
       * langcod              8 bslbf
       * [...]
       */
      *pos++ = 0x81;
      *pos++ = 0x04;

      /* 3 bits sample_rate_code, 5 bits hardcoded bsid (default ver 8) */
      switch (stream->audio_sampling) {
        case 48000:
          *pos++ = 0x08;
          break;
        case 44100:
          *pos++ = 0x28;
          break;
        case 32000:
          *pos++ = 0x48;
          break;
        default:
          *pos++ = 0xE8;
          break;                /* 48, 44.1 or 32 Khz */
      }

      /* 1 bit bit_rate_limit, 5 bits bit_rate_code, 2 bits suround_mode */
      switch (stream->audio_bitrate) {
        case 32:
          *pos++ = 0x00 << 2;
          break;
        case 40:
          *pos++ = 0x01 << 2;
          break;
        case 48:
          *pos++ = 0x02 << 2;
          break;
        case 56:
          *pos++ = 0x03 << 2;
          break;
        case 64:
          *pos++ = 0x04 << 2;
          break;
        case 80:
          *pos++ = 0x05 << 2;
          break;
        case 96:
          *pos++ = 0x06 << 2;
          break;
        case 112:
          *pos++ = 0x07 << 2;
          break;
        case 128:
          *pos++ = 0x08 << 2;
          break;
        case 160:
          *pos++ = 0x09 << 2;
          break;
        case 192:
          *pos++ = 0x0A << 2;
          break;
        case 224:
          *pos++ = 0x0B << 2;
          break;
        case 256:
          *pos++ = 0x0C << 2;
          break;
        case 320:
          *pos++ = 0x0D << 2;
          break;
        case 384:
          *pos++ = 0x0E << 2;
          break;
        case 448:
          *pos++ = 0x0F << 2;
          break;
        case 512:
          *pos++ = 0x10 << 2;
          break;
        case 576:
          *pos++ = 0x11 << 2;
          break;
        case 640:
          *pos++ = 0x12 << 2;
          break;
        default:
          *pos++ = 0x32 << 2;
          break;                /* 640 Kb/s upper limit */
      }
      pos[-1] |= stream->audio_surround;        /* TWC */

      /* 3 bits bsmod, 4 bits num_channels, 1 bit full_svc */
      switch (stream->audio_channels) {
        case 1:
          *pos++ = 0x01 << 1;
          break;                /* 1/0 */
        case 2:
          *pos++ = 0x02 << 1;
          break;                /* 2/0 */
        case 3:
          *pos++ = 0x0A << 1;
          break;                /* <= 3 */
        case 4:
          *pos++ = 0x0B << 1;
          break;                /* <= 4 */
        case 5:
          *pos++ = 0x0C << 1;
          break;                /* <= 5 */
        case 6:
        default:
          *pos++ = 0x0D << 1;
          break;                /* <= 6 */
      }
      /* TWC: bsmod and full_svc */
      pos[-1] |= stream->audio_bsmod << 5;
      if (stream->audio_bsmod == 0 ||
          (stream->audio_bsmod >= 2 && stream->audio_bsmod <= 7))
        pos[-1] |= 1;

      *pos++ = 0xFF;            /* TWC: langcod 0xFF (upstream 0x00) */

      break;
    }
    case TSMUX_ST_PS_AUDIO_DTS:
      /* FIXME */
      break;
    case TSMUX_ST_PS_AUDIO_LPCM:
      /* FIXME */
      break;
    case TSMUX_ST_PS_DVB_SUBPICTURE:
      /* tag */
      *pos++ = 0x59;
      /* FIXME empty descriptor for now;
       * should be provided by upstream in event or so ? */
      *pos = 0;
      break;
    case TSMUX_ST_PS_TELETEXT:
      /* tag */
      *pos++ = 0x56;
      /* FIXME empty descriptor for now;
       * should be provided by upstream in event or so ? */
      *pos = 0;
      break;
    default:
      break;
  }

  if (len)
    *len = (pos - buf);
}

/* tsmux_stream_pcr_ref @ 0x42bf00 .. 0x42bf38   tsmuxstream.c:986 */
void
tsmux_stream_pcr_ref (TsMuxStream * stream)
{
  g_return_if_fail (stream != NULL);

  stream->pcr_ref++;
}

/* tsmux_stream_pcr_unref @ 0x42bf38 .. 0x42bf70   tsmuxstream.c:1000 */
void
tsmux_stream_pcr_unref (TsMuxStream * stream)
{
  g_return_if_fail (stream != NULL);

  stream->pcr_ref--;
}

/* tsmux_stream_is_pcr @ 0x42bf70 .. 0x42bf82   tsmuxstream.c:1016 */
gboolean
tsmux_stream_is_pcr (TsMuxStream * stream)
{
  return stream->pcr_ref != 0;
}

/* tsmux_stream_get_pts @ 0x42bf84 .. 0x42bfca   tsmuxstream.c:1031 */
guint64
tsmux_stream_get_pts (TsMuxStream * stream)
{
  g_return_val_if_fail (stream != NULL, -1);

  return stream->last_pts;
}
