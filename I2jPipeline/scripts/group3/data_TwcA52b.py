# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/TwcA52b.c  (GROUP 3)

FILE = "TwcA52b.c"
CU = "../I2jGstLib/TwcA52b.c"

SRC_HEADER = r"""/* ===========================================================================
 * TwcA52b.c -- Dolby AC-3 (A/52) 'E-BSI' bit-stream-information parser
 *
 * Purpose in the pipeline
 * -----------------------
 * Decodes the A/52 Annex E extended bit stream information (E-BSI / "xbsi")
 * carried at the top of an AC-3 sync frame into TwcA52b_bsi_t, so the audio
 * path (TwcAudioMixer / TwcDbyDec / the Dolby certification checks and the
 * Cirrus output) can act on the encoder metadata: bsid/bsmod, acmod channel
 * mode, downmix levels (cmixlev/surmixlev/dsurmod), dual-mono second-program
 * metadata, copyright/origbs, the xbsi1/xbsi2 blocks (dmixmod, loroc/lrts
 * mix levels, dsurexmod, dheadphonmod, adconvtyp), timecodes and the addbsi
 * tail.  TwcA52b_DumpMeta prints all of it with the A/52 table meanings
 * (dB values), TwcA52b_IsSame memcmp-compares two records.
 *
 * Key data structures
 * -------------------
 * - TwcA52b_bsi_t = struct TwcA52b_ebsi_s (../I2jGstLib/TwcA52b.h:23,
 *   size 30): syncword/crc1 then ~40 C bitfields (see include/TwcA52b.h) in
 *   A/52 bit order.  The decompiled byte/bit masks below are exactly those
 *   bitfield packs (e.g. +4 = fscod|frmsizecod, +5 = bsid|bsmod, +6 =
 *   acmod|cmixlev|surmixlev...).
 *
 * Decoding idiom (as decompiled)
 * -----------------------------
 * v3 is the MSB-first bit accumulator and v4 the byte cursor: each "refill"
 * loop shifts one more byte into v3 until >= 25 bits are buffered; a field of
 * width W at the cursor is (v3 >> (bitsLeft - W)) & ((1 << W) - 1), and
 * bitsLeft is then reduced by W.  ParseBsi is the hand-unrolled result (~690
 * lines) and is kept verbatim apart from the notes below.
 *
 * GStreamer hooks: none (pure bitstream utility; g_printerr for the dump).
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcA52b.c   Funcs: 3 @ 0x004399c4 .. 0x0043a50b
 * Each function keeps address + original source line + DWARF DIE locator.
 * ===========================================================================*/"""

INCLUDES = [
    '#include "TwcA52b.h"',
    "#include <string.h>",
    "#include <glib.h>",
]

H_INTRO = r"""/* ===========================================================================
 * TwcA52b.h -- reconstructed interface of ../I2jGstLib/TwcA52b.c
 *
 * Dolby AC-3 (A/52 Annex E) E-BSI record + parser/dump/compare.  The struct
 * and typedef are the DWARF originals (../I2jGstLib/TwcA52b.h:23/85; the
 * header itself was not recovered).  Bitfield widths follow the A/52 BSI
 * syntax (values marked 'bitfield' pack several fields per byte; +off is the
 * DWARF byte offset of that pack).
 * ===========================================================================*/"""

H_INCLUDES = ["#include <glib.h>"]

SUMMARIES = {
    "TwcA52b_ParseBsi":
        "Bit-parse the A/52 Annex E E-BSI from the front of an AC-3 sync frame "
        "into TwcA52b_bsi_t: syncword/crc1, fscod/frmsizecod, bsid/bsmod, "
        "acmod-dependent mix metadata, dual-mono (acmod==0) program-2 fields, "
        "copyright/origbs, the xbsi1/xbsi2 blocks and timecodes/addbsi; "
        "include_volatile==0 zeroes the per-frame crc1 afterwards.",
    "TwcA52b_IsSame":
        "Return TRUE when two 30-byte BSI records are byte-identical "
        "(memcmp).",
    "TwcA52b_DumpMeta":
        "Pretty-print every field of a parsed BSI record with its A/52 table "
        "meaning (mix level dB tables, dsurmod/roomtyp/dsurexmod/dheadphonmod "
        "labels, timecodes) via g_printerr; the byte/bit extracts match the "
        "struct's bitfield packing.",
}

EDITS = [
    # -- syncword + the inline bit reader --
    (r"""  v3 = p[3] | ((p[2] | ((p[1] | (*p << 8)) << 8)) << 8);
  v4 = p + 4;
  bsi->syncword = _byteswap_ushort(*(_WORD *)p);
  bsi->crc1 = v3;
  v5 = 0;
  do
  {
    v3 = (v3 << 8) | *v4++;
    v5 += 8;
    v6 = v5;
  }
  while ( (unsigned __int8)v5 <= 0x18u );
  v7 = v5;
  v8 = v5 - 8;
  *((_BYTE *)bsi + 4) = (4 * (v3 >> (v7 - 8))) | (v3 >> (v6 - 2)) & 3;
  if ( include_volatile == 0 )
    bsi->crc1 = 0;""",
     r"""  v3 = p[3] | ((p[2] | ((p[1] | (*p << 8)) << 8)) << 8);   /* first 4 bytes big-endian */
  v4 = p + 4;
  bsi->syncword = _byteswap_ushort(*(_WORD *)p);   /* A/52 syncword 0x0B77 */
  bsi->crc1 = v3;
  /* The v3/v4/n triplet is the MSB-first bit reader: the refill loop shifts
   * one byte into v3 until >= 25 bits are buffered (n = bits loaded), and a
   * field of width W is extracted as (v3 >> (n - W)) & mask before n drops by
   * W.  The byte stores below are the struct's bitfield packs (see
   * include/TwcA52b.h): +4 = fscod|frmsizecod, +5 = bsid|bsmod, ... */
  v5 = 0;
  do
  {
    v3 = (v3 << 8) | *v4++;
    v5 += 8;
    v6 = v5;
  }
  while ( (unsigned __int8)v5 <= 0x18u );
  v7 = v5;
  v8 = v5 - 8;
  *((_BYTE *)bsi + 4) = (4 * (v3 >> (v7 - 8))) | (v3 >> (v6 - 2)) & 3;
  if ( include_volatile == 0 )
    bsi->crc1 = 0;   /* crc1 is per-frame: dropped unless asked for */"""),

    # -- DumpMeta orientation --
    (r"""      switch ( (*((_BYTE *)meta + 19) >> 3) & 7 )
      {
        case 0:
          g_printerr((I2JPipeline *)"lorocmixlev             000 (3.0 dB)\n");""",
     r"""      /* The byte/bit extracts below walk meta's bitfield packs (TwcA52b.h);
       * each switch decodes one A/52 table. */
      switch ( (*((_BYTE *)meta + 19) >> 3) & 7 )
      {
        case 0:
          g_printerr((I2JPipeline *)"lorocmixlev             000 (3.0 dB)\n");"""),
]
