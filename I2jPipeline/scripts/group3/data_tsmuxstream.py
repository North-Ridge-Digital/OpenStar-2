# -*- coding: utf-8 -*-
# Hand-written refinement content for
# ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c  (GROUP 3)

FILE = "tsmuxstream.c"
CU = "../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c"

SRC_HEADER = r"""/* ===========================================================================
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
 * ===========================================================================*/"""

INCLUDES = [
    '#include "tsmuxstream.h"',
    "#include <string.h>",
    "#include <glib.h>",
    "#include <gst/gst.h>",
]

SRC_PRELUDE = r"""/* externals from the rest of the mpegtsmux TU set */
extern GstDebugCategory *mpegtsmux_debug;
extern guint __gst_debug_min;"""

H_INTRO = r"""/* ===========================================================================
 * tsmuxstream.h -- reconstructed interface of
 * ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c
 *
 * Per-PES-stream packetizer of TWC's mpegtsmux (buffer queue + PES header
 * writer + stream-type tables).  Types/enums are the DWARF originals
 * (tsmux/tsmuxstream.h:89-91/156 with the typedef at tsmuxcommon.h:125; the
 * headers were not recovered).
 * ===========================================================================*/"""

H_INCLUDES = ["#include <glib.h>"]

H_DECLS = r"""/* release callback for a queued payload chunk (INFERRED from use:
 * buffer_release(buffer->data, buffer->user_data)) */
typedef void (*TsMuxStreamBufferReleaseFunc)(guint8 *data, gpointer user_data);"""

SUMMARIES = {
    "tsmux_stream_consume":
        "Account for len payload bytes taken from cur_buffer: advance the "
        "consumption counters, capture last_pts/last_dts at chunk boundaries "
        "and free finished buffers (via buffer_release); returns to HEADER "
        "state when the PES payload budget is exhausted.",
    "tsmux_stream_new":
        "Allocate a TsMuxStream and map its TsMuxStreamType onto the PES "
        "stream id / id_extended and PES flag bits (video -> 0xE0 + PTS/DTS, "
        "audio -> 0xC0 + PTS, AC-3/DTS/LPCM/Dirac -> 0xBD + private data, "
        "teletext -> 36-byte PES header), timestamps preset to -1.",
    "tsmux_stream_get_pid":
        "Return the stream's PID (-1 on NULL stream).",
    "tsmux_stream_free":
        "Free the stream: release every queued buffer through buffer_release, "
        "free the GList and the 456-byte stream itself.",
    "tsmux_stream_set_buffer_release_func":
        "Install the payload chunk release callback.",
    "tsmux_stream_at_pes_start":
        "TRUE when the stream is at a PES packet boundary (HEADER state).",
    "tsmux_stream_bytes_avail":
        "Bytes still writable into the current PES packet: min(payload left, "
        "queued bytes) plus, at a packet start, the PES header size that is "
        "about to be written (fixed 6/12/17/19/22-byte variants or "
        "pi.pes_header_length + 9).",
    "tsmux_stream_bytes_in_buffer":
        "Return the queued payload byte count (stream->bytes_avail).",
    "tsmux_stream_initialize_pes_packet":
        "Start a new PES packet: decide cur_pes_payload_size (fixed size / "
        "whole queue / unlimited for video), find the first queued buffer's "
        "PTS/DTS for the packet and set the PTS/DTS flag bits accordingly.",
    "tsmux_stream_get_data":
        "Serialize the next chunk for the TS packetizer: at a packet start "
        "write the PES header (start code, stream id, packet length, flags, "
        "PTS/DTS 33-bit encodings, id_extended prefix, 0xFF stuffing -- with "
        "trace checks that PTS/DTS increments are multiples of 3003), then "
        "copy up to len payload bytes across cur_buffer boundaries "
        "(tsmux_stream_consume); FALSE when len does not fit.",
    "tsmux_stream_add_data":
        "Queue one payload chunk (TsMuxStreamBuffer) with its PTS/DTS/"
        "user_data/random_access, growing bytes_avail and remembering "
        "last_pts for the first chunk.",
    "tsmux_stream_get_es_descrs":
        "Emit the PMT ES descriptors for the stream type: DVB subpicture "
        "(0x59) / teletext (0x56) / Dirac (0x05 'drac') / H.264 (0x05 "
        "registration) or, for AC-3, the ISO-639 language descriptor + the "
        "AC-3 descriptor (0x81) with sampling, bitrate, surround and bsmod "
        "tables; *len gets the byte count.",
    "tsmux_stream_pcr_ref":
        "Increment the PCR reference count (this stream carries PCR).",
    "tsmux_stream_pcr_unref":
        "Decrement the PCR reference count.",
    "tsmux_stream_is_pcr":
        "TRUE while pcr_ref != 0.",
    "tsmux_stream_get_pts":
        "Return last_pts (-1 on NULL stream).",
    "tsmux_stream_pes_header_length":
        "Fragment only ('.isra.1.part.2' at 0x0048789c): the assert-failure "
        "tail of the PES header length computation (tsmuxstream.c:507); the "
        "fall-through into mpegts_try_discover_packet_size is the same "
        "tail-merge artifact as in tsmux_stream_consume.",
}

EDITS = [
    # ---- consume: DWARF signature + the dead tail-jump artifact ----
    (r"""void __usercall tsmux_stream_consume(TsMuxStream *stream@<eax>, guint len@<edx>, guint16 a3, TsMuxStreamType a4)
{""",
     r"""/* ABI (asm): stream in %eax, len in %edx.  The export carried two phantom
 * parameters (a3, a4) -- they only fed the dead call after the noreturn
 * g_assert below and are dropped per the DWARF prototype (stream, len). */
void tsmux_stream_consume(TsMuxStream *stream, guint len)
{"""),
    (r"""    g_assertion_message_expr(
      0,
      (int)"../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c",
      271,
      (int)"tsmux_stream_consume",
      (int)"stream->cur_buffer != NULL");
    tsmux_stream_new(a3, a4);
    return;""",
     r"""    g_assertion_message_expr(
      0,
      (int)"../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c",
      271,
      (int)"tsmux_stream_consume",
      (int)"stream->cur_buffer != NULL");
    /* UNREACHABLE (g_assertion_message_expr is noreturn).  The export showed
     * a tail call into tsmux_stream_new(pid, stream_type) here -- control
     * simply fell into the adjacent symbol at 0x0042aa78 (the same Hex-Rays
     * tail-merge artifact that produced the phantom a3/a4 parameters). */
    return;"""),

    # ---- get_data: 2-arg consume calls ----
    (r"""      qmemcpy(buf, v21, v20);
      tsmux_stream_consume(stream, v20, v35, SHIDWORD(v35));""",
     r"""      qmemcpy(buf, v21, v20);
      tsmux_stream_consume(stream, v20);   /* (phantom v35 args dropped) */"""),
    (r"""    qmemcpy(buf, v21, len);
    tsmux_stream_consume(stream, len, v35, SHIDWORD(v35));""",
     r"""    qmemcpy(buf, v21, len);
    tsmux_stream_consume(stream, len);"""),
    # ---- get_data: PES header byte map ----
    (r"""LABEL_10:
      *buf = 0;
      buf[1] = 0;
      buf[2] = 1;
      buf[3] = stream->id;""",
     r"""LABEL_10:
      /* PES header: 00 00 01 <stream_id>, packet_length hi/lo, flags
       * (0x80|PTS_DTS_flags<<4|...), PES_header_data_length and the optional
       * PTS/DTS / id_extended fields below (0xFF stuffing pads the rest). */
      *buf = 0;
      buf[1] = 0;
      buf[2] = 1;
      buf[3] = stream->id;"""),

    # ---- arg-smear fixes: pes_header_length got uninitialized temps ----
    (r"""  if ( (unsigned __int8)v4 > pes_header_length + 9 )
  {
    tsmux_stream_pes_header_length(v7);
    return tsmux_stream_bytes_in_buffer(stream);""",
     r"""  if ( (unsigned __int8)v4 > pes_header_length + 9 )
  {
    tsmux_stream_pes_header_length(stream);   /* arg smear: v7 was uninit */
    return tsmux_stream_bytes_in_buffer(stream);"""),
    (r"""LABEL_76:
    v7 = tsmux_stream_pes_header_length((TsMuxStream *)v35);
    goto LABEL_77;""",
     r"""LABEL_76:
    v7 = tsmux_stream_pes_header_length(stream);   /* arg smear: v35 was uninit */
    goto LABEL_77;"""),

    # ---- consume: g_list_delete_link lost its arguments ----
    (r"""LABEL_11:
  stream->buffers = (GList *)g_list_delete_link();""",
     r"""LABEL_11:
  /* Hex-Rays artifact (marked): g_list_delete_link's arguments are missing
   * from the export; per the list walk in tsmux_stream_free it unlinks the
   * head node (stream->buffers = g_list_delete_link(stream->buffers, head)). */
  stream->buffers = (GList *)g_list_delete_link();"""),

    # ---- add_data: name the chunk layout ----
    (r"""  if ( stream != nullptr )
  {
    v7 = g_slice_alloc(32);
    *(_DWORD *)v7 = data;""",
     r"""  if ( stream != nullptr )
  {
    /* one TsMuxStreamBuffer chunk: data(+0) size(+4) pts(+8) dts(+16)
     * random_access(+24) user_data(+28) */
    v7 = g_slice_alloc(32);
    *(_DWORD *)v7 = data;"""),

    # ---- get_es_descrs: descriptor map ----
    (r"""  if ( buf != nullptr )
  {
    stream_type = stream->stream_type;""",
     r"""  if ( buf != nullptr )
  {
    /* PMT ES descriptor blocks per stream type (tag, length, payload): DVB
     * subpicture 0x59, teletext 0x56, registration 0x05 ('drac'/'HDMV'),
     * AC-3: ISO-639 0x0A + AC-3 0x81 with the sampling/bitrate/bsmod tables. */
    stream_type = stream->stream_type;"""),

    # ---- pes_header_length fragment ----
    (r"""gboolean tsmux_stream_pes_header_length()
{
  TwcMpegTSDemuxPacketizer2 *v0; // eax

  v0 = (TwcMpegTSDemuxPacketizer2 *)g_assertion_message_expr(""",
     r"""/* NOTE (marked): only the '.isra.1.part.2' assert-failure fragment of
 * tsmux_stream_pes_header_length (tsmuxstream.c:507) exists at this address;
 * the fall-through into mpegts_try_discover_packet_size (next symbol) is the
 * tail-merge artifact, not real call logic. */
gboolean tsmux_stream_pes_header_length()
{
  TwcMpegTSDemuxPacketizer2 *v0;

  v0 = (TwcMpegTSDemuxPacketizer2 *)g_assertion_message_expr("""),
]
