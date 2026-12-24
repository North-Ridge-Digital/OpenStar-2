# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/mpegtsdemux/pesparse.c  (GROUP 3)

FILE = "pesparse.c"
CU = "../I2jGstLib/mpegtsdemux/pesparse.c"

SRC_HEADER = r"""/* ===========================================================================
 * pesparse.c -- MPEG-2 PES packet-header parser (TWC's mpegtsdemux copy)
 *
 * Purpose in the pipeline
 * -----------------------
 * PES header parsing for the in-house mpegtsdemux: extracts stream_id,
 * packet/header sizes and the optional header fields (PTS, DTS, ESCR, ES_rate,
 * DSM trick mode, additional_copy_info, previous_PES_packet_CRC and the
 * PES_extension block with private data / pack header / program-packet
 * sequence counter / P-STD buffer / stream_id_extension) from the bytes in
 * front of the PES payload.  It is a streaming parser: on truncated input it
 * returns PES_PARSING_NEED_MORE and reports how far it got through *offset /
 * res->header_size.  Every field decode is marker-bit validated per H.222.0
 * and logged through the "pesparser" GstDebugCategory.
 *
 * Key data structures
 * -------------------
 * - PESHeader (../I2jGstLib/mpegtsdemux/pesparse.h:59, size 104): the parse
 *   result -- stream_id, packet_length, scrambling_control, flags, header_size,
 *   PTS/DTS/ESCR (guint64, -1 = absent), ES_rate, trick_mode fields,
 *   additional_copy_info, previous_PES_packet_CRC, extension/private data
 *   pointers into the caller's buffer, pack_header(+size),
 *   program_packet_sequence_counter, MPEG1_MPEG2_identifier,
 *   original_stuff_length, P_STD_buffer_size, extension_field_length,
 *   stream_id_extension(+data).
 * - PES_flag byte (offset 7): 0x80 PTS, 0x40 DTS, 0x20 ESCR, 0x10 ES_rate,
 *   0x08 trick mode, 0x04 additional copy info, 0x02 PES CRC, 0x01 extension.
 *
 * GStreamer hooks: none registered; uses gst_debug_log with the category
 * created by init_pes_parser().
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/mpegtsdemux/pesparse.c   Funcs: 2 @ 0x0046fd88..0x004716e4
 * Function bodies are the Hex-Rays export of the DWARF-annotated asm; the
 * 5-byte timestamp decodes below keep the export's incremental LODWORD/
 * HIDWORD form (they accumulate the 33-bit value exactly as the asm does).
 * ===========================================================================*/"""

INCLUDES = [
    '#include "pesparse.h"',
    "#include <string.h>",
    "#include <glib.h>",
    "#include <gst/gst.h>",
]

SRC_PRELUDE = r"""/* File-scope statics.  __gst_debug_min is glib's gst debug threshold cache;
 * _gst_debug_dump_mem() calls below lost their arguments in the export. */
static GstDebugCategory *pes_parser_debug;   /* "pesparser" category */
extern guint __gst_debug_min;
void _gst_debug_dump_mem(void);"""

H_INTRO = r"""/* ===========================================================================
 * pesparse.h -- reconstructed interface of ../I2jGstLib/mpegtsdemux/pesparse.c
 *
 * MPEG-2 PES packet header parser (H.222.0 section 2.4.3) used by TWC's
 * mpegtsdemux.  Types and enums are the DWARF originals
 * (../I2jGstLib/mpegtsdemux/pesparse.h:29-106; the header itself was not
 * recovered; +off = DWARF member offset).
 * ===========================================================================*/"""

H_INCLUDES = ["#include <glib.h>"]

SUMMARIES = {
    "mpegts_parse_pes_header":
        "Streaming PES header parser: validate the 0x000001xx start code, read "
        "stream_id/packet_length and the flag-driven optional fields (PTS, "
        "DTS, ESCR as 5-byte marker-guarded 33-bit timestamps, ES_rate, trick "
        "mode, copy info, CRC, and the extension block: private data, pack "
        "header, program packet sequence counter, P-STD buffer, "
        "stream_id_extension), all marker-bit checked and debug-logged; "
        "returns OK/BAD/NEED_MORE and advances *offset.",
    "init_pes_parser":
        "Create the 'pesparser' GstDebugCategory once ('MPEG PES parser').",
}

EDITS = [
    # -- orient the reader at the fixed part --
    ("""  memset(res, 0, sizeof(PESHeader));
  res->PTS = -1;
  res->DTS = -1;
  res->ESCR = -1;""",
     """  memset(res, 0, sizeof(PESHeader));
  res->PTS = -1;    /* 0xFFFFFFFFFFFFFFFF = 'absent' for the 3 timestamps */
  res->DTS = -1;
  res->ESCR = -1;"""),

    # -- PTS decode note --
    ("""    if ( (flagsa & 0x80u) != 0 )
    {
      if ( v17 <= 4 )
        goto need_more_data;
      if ( (v5[9] & 1) == 0 )
        goto bad_PTS_value;""",
     """    if ( (flagsa & 0x80u) != 0 )   /* PES_flag 0x80: PTS present */
    {
      if ( v17 <= 4 )
        goto need_more_data;
      /* 5-byte '0010 xxx1 ... 1xxx xxxx x1' PTS decode (33 bits); every
       * marker bit must be 1 (checked incrementally below). */
      if ( (v5[9] & 1) == 0 )
        goto bad_PTS_value;"""),

    # -- DTS decode note --
    ("""    if ( (flagsa & 0x40) != 0 )
    {
      if ( v17 <= 4 )
        goto need_more_data;
      if ( (*val8 & 1) == 0 )
        goto bad_DTS_value;""",
     """    if ( (flagsa & 0x40) != 0 )   /* PES_flag 0x40: DTS present */
    {
      if ( v17 <= 4 )
        goto need_more_data;
      /* same 5-byte 33-bit timestamp shape as PTS, marker bits enforced */
      if ( (*val8 & 1) == 0 )
        goto bad_DTS_value;"""),

    # -- ES_rate note --
    ("""            v33 = 50 * ((v32 >> 9) & 0x3FFFFF);
            res->ES_rate = v33;""",
     """            v33 = 50 * ((v32 >> 9) & 0x3FFFFF);   /* 22-bit field, 50 bytes/s units */
            res->ES_rate = v33;"""),

    # -- PES_extension flag map --
    ("""                  v39 = *val8;
                  flags = val8 + 1;
                  v40 = v17 - 1;""",
     """                  v39 = *val8;   /* PES_extension_flag_2 byte: 0x80 private
                                  * data, 0x40 pack header, 0x20 program packet
                                  * sequence counter, 0x10 P-STD buffer,
                                  * 0x01 extension_field_2 */
                  flags = val8 + 1;
                  v40 = v17 - 1;"""),

    # -- result accounting --
    ("""done_parsing:
  if ( v6 > 4 )""",
     """done_parsing:
  /* v46 doubles as the remaining payload length on this edge */
  if ( v6 > 4 )"""),
]
