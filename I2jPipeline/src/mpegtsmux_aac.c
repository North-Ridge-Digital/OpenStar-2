/* ===========================================================================
 * mpegtsmux_aac.c -- ADTS header synthesis for the TS muxer's AAC stream (I2jGstLib/mpegtsmux)
 * One helper used by the TWC fork of the GStreamer MPEG-TS muxer
 * (struct TwcMpegTsMux, per-pad MpegTsPadData) to wrap raw AAC access units with
 * a 7-byte ADTS header before packetization.
 *
 * Input codec_data is the 2-byte MPEG-4 AudioSpecificConfig as decoded by the
 * code (field names per DWARF):
 *     byte0 bits 3..2, +1          -> obj_type   (logged "object type")
 *     byte0 bits 1..0 | byte1 bit7 -> rate_idx   (logged "Rate index")
 *     byte1 bits 6..3              -> channels   (logged "channels")
 *
 * ADTS header emitted (7 bytes): 0xFF, 0xF1 (=-15), then obj_type / rate_idx /
 * channels bitfields and the frame length (= payload + 7) split across bytes 3..5,
 * buffer fullness 0x7FF, and 0xFC in byte 6.
 *
 * The function is gst-plugins-bad 1.0.7 gst/mpegtsmux/mpegtsmux_aac.c
 * unchanged except for the mux type (TwcMpegTsMux): decl line :93 and the
 * GST_DEBUG_OBJECT lines :103/:117 are the upstream ones, and the call
 * arguments the Hex-Rays export lost are those of the disassembly
 * (0x4287a3 gst_buffer_new_allocate (NULL, out_size, NULL); 0x428819
 * gst_buffer_copy_into (out, buf, 7 = METADATA|TIMESTAMPS, 0, 0); 0x42893f /
 * 0x428984 gst_buffer_fill at offsets 0 and 7).  Upstream text (Copyright
 * 2006, 2007, 2008 Fluendo S.A. et al.; MPL/LGPL/GPL/MIT) used for spelling.
 *
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jGstLib/mpegtsmux/mpegtsmux_aac.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/mpegtsmux_aac.c
 * ========================================================================= */

#include "mpegtsmux_aac.h"
#include <string.h>

#define GST_CAT_DEFAULT mpegtsmux_debug

/* mpegtsmux_prepare_aac @ 0x00428754 .. 0x004289bb   mpegtsmux_aac.c:93
 *   DWARF DW_TAG_subprogram DIE @ .debug_info+0x948d3 */
GstBuffer *
mpegtsmux_prepare_aac (GstBuffer * buf, MpegTsPadData * data,
    TwcMpegTsMux * mux)
{
  guint8 adts_header[7] = { 0, };
  gsize out_size = gst_buffer_get_size (buf) + 7;
  GstBuffer *out_buf = gst_buffer_new_and_alloc (out_size);
  gsize out_offset = 0;
  guint8 rate_idx = 0, channels = 0, obj_type = 0;
  GstMapInfo codec_data_map;
  GstMapInfo buf_map;

  GST_DEBUG_OBJECT (mux, "Preparing AAC buffer for output");

  gst_buffer_copy_into (out_buf, buf,
      GST_BUFFER_COPY_METADATA | GST_BUFFER_COPY_TIMESTAMPS, 0, 0);

  gst_buffer_map (data->codec_data, &codec_data_map, GST_MAP_READ);

  /* Generate ADTS header */
  obj_type = (GST_READ_UINT8 (codec_data_map.data) & 0xC) >> 2;
  obj_type++;
  rate_idx = (GST_READ_UINT8 (codec_data_map.data) & 0x3) << 1;
  rate_idx |= (GST_READ_UINT8 (codec_data_map.data + 1) & 0x80) >> 7;
  channels = (GST_READ_UINT8 (codec_data_map.data + 1) & 0x78) >> 3;
  GST_DEBUG_OBJECT (mux, "Rate index %u, channels %u, object type %u", rate_idx,
      channels, obj_type);
  /* Sync point over a full byte */
  adts_header[0] = 0xFF;
  /* Sync point continued over first 4 bits + static 4 bits
   * (ID, layer, protection)*/
  adts_header[1] = 0xF1;
  /* Object type over first 2 bits */
  adts_header[2] = obj_type << 6;
  /* rate index over next 4 bits */
  adts_header[2] |= (rate_idx << 2);
  /* channels over last 2 bits */
  adts_header[2] |= (channels & 0x4) >> 2;
  /* channels continued over next 2 bits + 4 bits at zero */
  adts_header[3] = (channels & 0x3) << 6;
  /* frame size over last 2 bits */
  adts_header[3] |= (out_size & 0x1800) >> 11;
  /* frame size continued over full byte */
  adts_header[4] = (out_size & 0x1FF8) >> 3;
  /* frame size continued first 3 bits */
  adts_header[5] = (out_size & 0x7) << 5;
  /* buffer fullness (0x7FF for VBR) over 5 last bits */
  adts_header[5] |= 0x1F;
  /* buffer fullness (0x7FF for VBR) continued over 6 first bits + 2 zeros for
   * number of raw data blocks */
  adts_header[6] = 0xFC;

  /* Insert ADTS header */
  gst_buffer_fill (out_buf, out_offset, adts_header, 7);
  out_offset += 7;

  gst_buffer_map (buf, &buf_map, GST_MAP_READ);

  /* Now copy complete frame */
  gst_buffer_fill (out_buf, out_offset, buf_map.data, buf_map.size);

  gst_buffer_unmap (data->codec_data, &codec_data_map);
  gst_buffer_unmap (buf, &buf_map);

  return out_buf;
}
