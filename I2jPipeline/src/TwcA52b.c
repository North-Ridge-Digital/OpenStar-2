/* ===========================================================================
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
 * ===========================================================================*/

#include "TwcA52b.h"
#include <string.h>
#include <glib.h>

/* a52b_frame_size_code_table -- ../I2jGstLib/TwcA52b.c:13, .rdata 0x49ce00
 * (38 x 4 x guint16, read with movzwl 0x49ce06(,%eax,8) at 0x43a544): per
 * frmsizecod the frame size in 16-bit words at 48 / 44.1 / 32 kHz, then the
 * bit rate in kbps (ATSC A/52 Table 5.18).  Values copied from the exe. */
static const guint16 a52b_frame_size_code_table[38][4] = {
  {   64,   69,   96,  32 },
  {   64,   70,   96,  32 },
  {   80,   87,  120,  40 },
  {   80,   88,  120,  40 },
  {   96,  104,  144,  48 },
  {   96,  105,  144,  48 },
  {  112,  121,  168,  56 },
  {  112,  122,  168,  56 },
  {  128,  139,  192,  64 },
  {  128,  140,  192,  64 },
  {  160,  174,  240,  80 },
  {  160,  175,  240,  80 },
  {  192,  208,  288,  96 },
  {  192,  209,  288,  96 },
  {  224,  243,  336, 112 },
  {  224,  244,  336, 112 },
  {  256,  278,  384, 128 },
  {  256,  279,  384, 128 },
  {  320,  348,  480, 160 },
  {  320,  349,  480, 160 },
  {  384,  417,  576, 192 },
  {  384,  418,  576, 192 },
  {  448,  487,  672, 224 },
  {  448,  488,  672, 224 },
  {  512,  557,  768, 256 },
  {  512,  558,  768, 256 },
  {  640,  696,  960, 320 },
  {  640,  697,  960, 320 },
  {  768,  835, 1152, 384 },
  {  768,  836, 1152, 384 },
  {  896,  975, 1344, 448 },
  {  896,  976, 1344, 448 },
  { 1024, 1114, 1536, 512 },
  { 1024, 1115, 1536, 512 },
  { 1152, 1253, 1728, 576 },
  { 1152, 1254, 1728, 576 },
  { 1280, 1393, 1920, 640 },
  { 1280, 1394, 1920, 640 },
};

/* TwcA52b_ParseBsi @ 0x4399c4   [0x004399c4 .. 0x0043a4de]
 *   orig ../I2jGstLib/TwcA52b.c:89   DWARF .debug_info+0xcf6a7
 *   Bit-parse the A/52 Annex E E-BSI from the front of an AC-3 sync frame
 *     into TwcA52b_bsi_t: syncword/crc1, fscod/frmsizecod, bsid/bsmod, acmod-
 *     dependent mix metadata, dual-mono (acmod==0) program-2 fields,
 *     copyright/origbs, the xbsi1/xbsi2 blocks and timecodes/addbsi;
 *     include_volatile==0 zeroes the per-frame crc1 afterwards.
 */
int __cdecl TwcA52b_ParseBsi(guint8 *p, TwcA52b_bsi_t *bsi, int include_volatile)
{
  unsigned int v3;
  guint8 *v4;
  int v5;
  char v6;
  char v7;
  int v8;
  char v9;
  int v10;
  int v11;
  char v12;
  int v13;
  char v14;
  unsigned int v15;
  int v16;
  int v17;
  char v18;
  int v19;
  char v20;
  int v21;
  char v22;
  int v23;
  int v24;
  char v25;
  int v26;
  char v27;
  int v28;
  unsigned int v29;
  char v30;
  int v31;
  char v32;
  char v33;
  int v34;
  char v35;
  char v36;
  int v37;
  int v39;
  char v40;
  char v41;
  int v42;
  char v43;
  int v44;
  char v45;
  char v46;
  int v47;
  char v48;
  int v49;
  unsigned int v50;
  char v51;
  int v52;
  char v53;
  char v54;
  int v55;
  char v56;
  int v57;
  unsigned int v58;
  char v59;
  char v60;
  int v61;
  unsigned int v62;
  char v63;
  int v64;
  char v65;
  char v66;
  int v67;
  unsigned int v68;
  int v69;
  char v70;
  unsigned int v71;
  char v72;
  int v73;
  unsigned int v74;
  char v75;
  char v76;
  int v77;
  char v78;
  char v79;
  char v80;
  char v81;
  char v82;
  int v83;
  unsigned int v84;
  char v85;
  int v86;
  char v87;
  int v88;
  int v89;
  char v90;
  int v91;
  char v92;
  char v93;
  char v94;
  unsigned int v95;
  char v96;
  int v97;
  int acmod;

  v3 = p[3] | ((p[2] | ((p[1] | (*p << 8)) << 8)) << 8);   /* first 4 bytes big-endian */
  v4 = p + 4;
  bsi->syncword = _byteswap_ushort(*(guint16 *)p);   /* A/52 syncword 0x0B77 */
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
  while ( (guint8)v5 <= 0x18u );
  v7 = v5;
  v8 = v5 - 8;
  *((guint8 *)bsi + 4) = (4 * (v3 >> (v7 - 8))) | (v3 >> (v6 - 2)) & 3;
  if ( include_volatile == 0 )
    bsi->crc1 = 0;   /* crc1 is per-frame: dropped unless asked for */
  v9 = v8;
  if ( (guint8)v8 <= 4u )
  {
    do
    {
      v3 = (v3 << 8) | *v4++;
      v8 += 8;
      v9 = v8;
    }
    while ( (guint8)v8 <= 0x18u );
  }
  v97 = (v3 >> (v9 - 5)) & 0x1F;
  v10 = (v3 >> (v8 - 8)) & 7;
  v11 = v8 - 8;
  v12 = v11;
  if ( (guint8)v11 <= 2u )
  {
    do
    {
      v3 = (v3 << 8) | *v4++;
      v11 += 8;
      v12 = v11;
    }
    while ( (guint8)v11 <= 0x18u );
  }
  v95 = v3 >> (v12 - 3);
  acmod = v95 & 7;
  v13 = v11 - 3;
  *((guint8 *)bsi + 5) = v97 | (32 * v10);
  v14 = v95 & 7 | *((guint8 *)bsi + 6) & 0xF8;
  *((guint8 *)bsi + 6) = v14;
  if ( (v95 & 1) != 0 && acmod != 1 )
  {
    v13 = v11 - 5;
    *((guint8 *)bsi + 6) = (8 * ((v3 >> (v11 - 5)) & 3)) | v14 & 0xE7;
  }
  if ( (v95 & 4) != 0 )
  {
    v42 = v13;
    v43 = v13;
    if ( (guint8)v13 <= 1u )
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v42 += 8;
        v43 = v42;
      }
      while ( (guint8)v42 <= 0x18u );
      v13 = v42;
    }
    v13 -= 2;
    *((guint8 *)bsi + 6) = (32 * ((v3 >> (v43 - 2)) & 3)) | *((guint8 *)bsi + 6) & 0x9F;
    if ( acmod != 2 )
      goto LABEL_14;
  }
  else if ( acmod != 2 )
  {
LABEL_14:
    v15 = (v15 & ~0xFFu) | (guint8)(*((guint8 *)bsi + 7));   /* low-byte write (Hex-Rays LOBYTE) */
    goto LABEL_15;
  }
  v44 = v13;
  v45 = v13;
  if ( (guint8)v13 <= 1u )
  {
    do
    {
      v3 = (v3 << 8) | *v4++;
      v44 += 8;
      v45 = v44;
    }
    while ( (guint8)v44 <= 0x18u );
    v13 = v44;
  }
  v13 -= 2;
  v44 = (v44 & ~0xFFu) | (guint8)(*((guint8 *)bsi + 7));   /* low-byte write (Hex-Rays LOBYTE) */
  v15 = (v3 >> (v45 - 2)) & 3 | v44 & 0xFFFFFFFC;
  *((guint8 *)bsi + 7) = v15;
LABEL_15:
  v16 = v13 - 1;
  *((guint8 *)bsi + 7) = (4 * ((v3 >> (v13 - 1)) & 1)) | v15 & 0xF3;
  v17 = v13 - 1;
  v18 = v13 - 1;
  if ( (guint8)(v13 - 1) <= 4u )
  {
    do
    {
      v3 = (v3 << 8) | *v4++;
      v17 += 8;
      v18 = v17;
    }
    while ( (guint8)v17 <= 0x18u );
    v16 = v17;
  }
  v19 = v16 - 6;
  v96 = (32 * ((v3 >> (v16 - 6)) & 1)) | (v3 >> (v18 - 5)) & 0x1F | *((guint8 *)bsi + 8) & 0xC0;
  *((guint8 *)bsi + 8) = v96;
  if ( (v96 & 0x20) != 0 )
  {
    v41 = v16 - 6;
    if ( (guint8)v19 <= 7u )
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v19 += 8;
        v41 = v19;
      }
      while ( (guint8)v19 <= 0x18u );
    }
    v19 -= 8;
    bsi->compr = v3 >> (v41 - 8);
  }
  if ( (guint8)v19 != 0 )
  {
    v20 = v19;
  }
  else
  {
    do
    {
      v3 = (v3 << 8) | *v4++;
      v19 += 8;
      v20 = v19;
    }
    while ( (guint8)v19 <= 0x18u );
  }
  v21 = v19 - 1;
  v22 = (v3 >> (v20 - 1)) & 1 | *((guint8 *)bsi + 10) & 0xFE;
  *((guint8 *)bsi + 10) = v22;
  if ( (v22 & 1) != 0 )
  {
    v64 = v19 - 1;
    v65 = v21;
    if ( (guint8)v21 <= 7u )
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v64 += 8;
        v65 = v64;
      }
      while ( (guint8)v64 <= 0x18u );
      v21 = v64;
    }
    v21 -= 8;
    bsi->langcod = v3 >> (v65 - 8);
  }
  v23 = v21 - 1;
  v24 = (v3 >> (v21 - 1)) & 1 | *((guint8 *)bsi + 12) & 0xFE;
  *((guint8 *)bsi + 12) = v24;
  if ( (v24 & 1) != 0 )
  {
    v60 = v23;
    if ( (guint8)v23 <= 4u )
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v23 += 8;
        v60 = v23;
      }
      while ( (guint8)v23 <= 0x18u );
    }
    v61 = v23 - 5;
    v62 = (2 * ((v3 >> (v60 - 5)) & 0x1F)) | v24 & 0xFFFFFFC1;
    *((guint8 *)bsi + 12) = v62;
    v63 = v61;
    if ( (guint8)v61 <= 1u )
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v61 += 8;
        v63 = v61;
      }
      while ( (guint8)v61 <= 0x18u );
    }
    v23 = v61 - 2;
    *((guint8 *)bsi + 12) = ((guint8)(v3 >> (v63 - 2)) << 6) | v62 & 0x3F;
  }
  if ( acmod == 0 )
  {
    v46 = v23;
    if ( (guint8)v23 <= 4u )
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v23 += 8;
        v46 = v23;
      }
      while ( (guint8)v23 <= 0x18u );
    }
    v47 = (v3 >> (v46 - 5)) & 0x1F | *((guint8 *)bsi + 13) & 0xE0;
    *((guint8 *)bsi + 13) = (v3 >> (v46 - 5)) & 0x1F | *((guint8 *)bsi + 13) & 0xE0;
    v23 = (v23 & ~0xFFu) | (guint8)(v23 - 5);   /* low-byte write (Hex-Rays LOBYTE) */
    if ( (guint8)v23 != 0 )
    {
      v48 = v23;
    }
    else
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v23 += 8;
        v48 = v23;
      }
      while ( (guint8)v23 <= 0x18u );
    }
    v49 = v23 - 1;
    v50 = (32 * ((v3 >> (v48 - 1)) & 1)) | v47 & 0xFFFFFFDF;
    *((guint8 *)bsi + 13) = v50;
    if ( (v50 & 0x20) != 0 )
    {
      v93 = v49;
      if ( (guint8)v49 <= 7u )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v49 += 8;
          v93 = v49;
        }
        while ( (guint8)v49 <= 0x18u );
      }
      v49 -= 8;
      bsi->compr2 = v3 >> (v93 - 8);
    }
    if ( (guint8)v49 != 0 )
    {
      v51 = v49;
    }
    else
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v49 += 8;
        v51 = v49;
      }
      while ( (guint8)v49 <= 0x18u );
    }
    v52 = v49 - 1;
    v53 = (v3 >> (v51 - 1)) & 1 | *((guint8 *)bsi + 15) & 0xFE;
    *((guint8 *)bsi + 15) = v53;
    if ( (v53 & 1) != 0 )
    {
      v94 = v52;
      if ( (guint8)v52 <= 7u )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v52 += 8;
          v94 = v52;
        }
        while ( (guint8)v52 <= 0x18u );
      }
      v52 -= 8;
      bsi->langcod2 = v3 >> (v94 - 8);
    }
    if ( (guint8)v52 != 0 )
    {
      v54 = v52;
    }
    else
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v52 += 8;
        v54 = v52;
      }
      while ( (guint8)v52 <= 0x18u );
    }
    v23 = v52 - 1;
    v55 = (v3 >> (v54 - 1)) & 1 | *((guint8 *)bsi + 17) & 0xFE;
    *((guint8 *)bsi + 17) = v55;
    if ( (v55 & 1) != 0 )
    {
      v56 = v23;
      if ( (guint8)v23 <= 4u )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v23 += 8;
          v56 = v23;
        }
        while ( (guint8)v23 <= 0x18u );
      }
      v57 = v23 - 5;
      v58 = (2 * ((v3 >> (v56 - 5)) & 0x1F)) | v55 & 0xFFFFFFC1;
      *((guint8 *)bsi + 17) = v58;
      v59 = v57;
      if ( (guint8)v57 <= 1u )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v57 += 8;
          v59 = v57;
        }
        while ( (guint8)v57 <= 0x18u );
      }
      v23 = v57 - 2;
      *((guint8 *)bsi + 17) = ((guint8)(v3 >> (v59 - 2)) << 6) | v58 & 0x3F;
    }
  }
  if ( (guint8)v23 != 0 )
  {
    v25 = v23;
  }
  else
  {
    do
    {
      v3 = (v3 << 8) | *v4++;
      v23 += 8;
      v25 = v23;
    }
    while ( (guint8)v23 <= 0x18u );
  }
  v26 = (v3 >> (v25 - 1)) & 1 | *((guint8 *)bsi + 18) & 0xFE;
  *((guint8 *)bsi + 18) = (v3 >> (v25 - 1)) & 1 | *((guint8 *)bsi + 18) & 0xFE;
  v23 = (v23 & ~0xFFu) | (guint8)(v23 - 1);   /* low-byte write (Hex-Rays LOBYTE) */
  if ( (guint8)v23 != 0 )
  {
    v27 = v23;
  }
  else
  {
    do
    {
      v3 = (v3 << 8) | *v4++;
      v23 += 8;
      v27 = v23;
    }
    while ( (guint8)v23 <= 0x18u );
  }
  v28 = v23 - 1;
  v29 = (2 * ((v3 >> (v27 - 1)) & 1)) | v26 & 0xFFFFFFFD;
  *((guint8 *)bsi + 18) = v29;
  if ( v97 == 6 )
  {
    if ( (guint8)v28 != 0 )
    {
      v66 = v28;
    }
    else
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v28 += 8;
        v66 = v28;
      }
      while ( (guint8)v28 <= 0x18u );
    }
    v67 = v28 - 1;
    v68 = (4 * ((v3 >> (v66 - 1)) & 1)) | v29 & 0xFFFFFFFB;
    *((guint8 *)bsi + 18) = v68;
    if ( (v68 & 4) != 0 )
    {
      v82 = v67;
      if ( (guint8)v67 <= 1u )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v67 += 8;
          v82 = v67;
        }
        while ( (guint8)v67 <= 0x18u );
      }
      v83 = v67 - 2;
      v84 = (8 * ((v3 >> (v82 - 2)) & 3)) | v68 & 0xFFFFFFE7;
      *((guint8 *)bsi + 18) = v84;
      v85 = v83;
      if ( (guint8)v83 <= 2u )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v83 += 8;
          v85 = v83;
        }
        while ( (guint8)v83 <= 0x18u );
      }
      v86 = v83 - 3;
      *((guint8 *)bsi + 18) = (32 * (v3 >> (v85 - 3))) | v84 & 0x1F;
      v87 = v86;
      if ( (guint8)v86 <= 2u )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v86 += 8;
          v87 = v86;
        }
        while ( (guint8)v86 <= 0x18u );
      }
      v88 = v86 - 3;
      v89 = (v3 >> (v87 - 3)) & 7 | *((guint8 *)bsi + 19) & 0xF8;
      *((guint8 *)bsi + 19) = (v3 >> (v87 - 3)) & 7 | *((guint8 *)bsi + 19) & 0xF8;
      v90 = v88;
      if ( (guint8)v88 <= 2u )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v88 += 8;
          v90 = v88;
        }
        while ( (guint8)v88 <= 0x18u );
      }
      v91 = v88 - 3;
      *((guint8 *)bsi + 19) = (8 * ((v3 >> (v90 - 3)) & 7)) | v89 & 0xC7;
      v92 = v91;
      if ( (guint8)v91 <= 2u )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v91 += 8;
          v92 = v91;
        }
        while ( (guint8)v91 <= 0x18u );
      }
      v67 = v91 - 3;
      v69 = (v3 >> (v92 - 3)) & 7 | *((guint8 *)bsi + 20) & 0xF8;
      *((guint8 *)bsi + 20) = (v3 >> (v92 - 3)) & 7 | *((guint8 *)bsi + 20) & 0xF8;
    }
    else
    {
      v69 = *((guint8 *)bsi + 20);
    }
    if ( (guint8)v67 != 0 )
    {
      v70 = v67;
    }
    else
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v67 += 8;
        v70 = v67;
      }
      while ( (guint8)v67 <= 0x18u );
    }
    v34 = v67 - 1;
    v71 = (8 * ((v3 >> (v70 - 1)) & 1)) | v69 & 0xFFFFFFF7;
    *((guint8 *)bsi + 20) = v71;
    if ( (v71 & 8) != 0 )
    {
      v72 = v34;
      if ( (guint8)v34 <= 1u )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v34 += 8;
          v72 = v34;
        }
        while ( (guint8)v34 <= 0x18u );
      }
      v73 = v34 - 2;
      v74 = (16 * ((v3 >> (v72 - 2)) & 3)) | v71 & 0xFFFFFFCF;
      *((guint8 *)bsi + 20) = v74;
      v75 = v73;
      if ( (guint8)v73 <= 1u )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v73 += 8;
          v75 = v73;
        }
        while ( (guint8)v73 <= 0x18u );
      }
      *((guint8 *)bsi + 20) = ((guint8)(v3 >> (v75 - 2)) << 6) | v74 & 0x3F;
      v73 = (v73 & ~0xFFu) | (guint8)(v73 - 2);   /* low-byte write (Hex-Rays LOBYTE) */
      if ( (guint8)v73 != 0 )
      {
        v76 = v73;
      }
      else
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v73 += 8;
          v76 = v73;
        }
        while ( (guint8)v73 <= 0x18u );
      }
      v77 = v73 - 1;
      *((guint8 *)bsi + 21) = (v3 >> (v76 - 1)) & 1 | *((guint8 *)bsi + 21) & 0xFE;
      v78 = v77;
      if ( (guint8)v77 <= 7u )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v77 += 8;
          v78 = v77;
        }
        while ( (guint8)v77 <= 0x18u );
      }
      bsi->xbsi2 = v3 >> (v78 - 8);
      v77 = (v77 & ~0xFFu) | (guint8)(v77 - 8);   /* low-byte write (Hex-Rays LOBYTE) */
      if ( (guint8)v77 != 0 )
      {
        v79 = v77;
      }
      else
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v77 += 8;
          v79 = v77;
        }
        while ( (guint8)v77 <= 0x18u );
      }
      v34 = v77 - 1;
      *((guint8 *)bsi + 23) = (v3 >> (v79 - 1)) & 1 | *((guint8 *)bsi + 23) & 0xFE;
    }
  }
  else
  {
    if ( (guint8)v28 != 0 )
    {
      v30 = v28;
    }
    else
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v28 += 8;
        v30 = v28;
      }
      while ( (guint8)v28 <= 0x18u );
    }
    v31 = v28 - 1;
    v32 = (2 * ((v3 >> (v30 - 1)) & 1)) | *((guint8 *)bsi + 23) & 0xFD;
    *((guint8 *)bsi + 23) = v32;
    if ( (v32 & 2) != 0 )
    {
      v80 = v31;
      if ( (guint8)v31 <= 0xDu )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v31 += 8;
          v80 = v31;
        }
        while ( (guint8)v31 <= 0x18u );
      }
      v31 -= 14;
      *((guint16 *)bsi + 12) = (v3 >> (v80 - 14)) & 0x3FFF | *((guint16 *)bsi + 12) & 0xC000;
    }
    if ( (guint8)v31 != 0 )
    {
      v33 = v31;
    }
    else
    {
      do
      {
        v3 = (v3 << 8) | *v4++;
        v31 += 8;
        v33 = v31;
      }
      while ( (guint8)v31 <= 0x18u );
    }
    v34 = v31 - 1;
    v35 = (((v3 >> (v33 - 1)) & 1) << 6) | *((guint8 *)bsi + 25) & 0xBF;
    *((guint8 *)bsi + 25) = v35;
    if ( (v35 & 0x40) != 0 )
    {
      v81 = v34;
      if ( (guint8)v34 <= 0xDu )
      {
        do
        {
          v3 = (v3 << 8) | *v4++;
          v34 += 8;
          v81 = v34;
        }
        while ( (guint8)v34 <= 0x18u );
      }
      v34 -= 14;
      *((guint16 *)bsi + 13) = (v3 >> (v81 - 14)) & 0x3FFF | *((guint16 *)bsi + 13) & 0xC000;
    }
  }
  if ( (guint8)v34 != 0 )
  {
    v36 = v34;
  }
  else
  {
    do
    {
      v3 = (v3 << 8) | *v4++;
      v34 += 8;
      v36 = v34;
    }
    while ( (guint8)v34 <= 0x18u );
  }
  v37 = (v3 >> (v36 - 1)) & 1 | *((guint8 *)bsi + 28) & 0xFE;
  *((guint8 *)bsi + 28) = v37;
  if ( (v37 & 1) != 0 )
  {
    v39 = v34 - 1;
    v40 = v39;
    if ( (guint8)v39 <= 5u )
    {
      do
      {
        v3 = (v3 << 8) | *v4;
        v39 += 8;
        v40 = v39;
        ++v4;
      }
      while ( (guint8)v39 <= 0x18u );
    }
    *((guint8 *)bsi + 28) = (2 * ((v3 >> (v40 - 6)) & 0x3F)) | v37 & 0x81;
  }
  if ( include_volatile == 0 )
  {
    *((guint16 *)bsi + 12) &= 0xC000u;
    *((guint16 *)bsi + 13) &= 0xC000u;
    *((guint16 *)bsi + 4) = v96 & 0xDF;
    *((guint8 *)bsi + 13) &= ~0x20u;
    bsi->compr2 = 0;
  }
  return 0;
}

/* TwcA52b_IsSame @ 0x43a4e0   [0x0043a4e0 .. 0x0043a50b]
 *   orig ../I2jGstLib/TwcA52b.c:211   DWARF .debug_info+0xd016e
 *   Return TRUE when two 30-byte BSI records are byte-identical (memcmp).
 */
int __cdecl TwcA52b_IsSame(TwcA52b_bsi_t *bsil, TwcA52b_bsi_t *bsir)
{
  return memcmp(bsil, bsir, 0x1Eu) == 0;
}

/* TwcA52b_DumpMeta @ 0x43a50c   [0x0043a50c .. 0x0043b0e5]
 *   orig ../I2jGstLib/TwcA52b.c:219   DWARF .debug_info+0xd01d6
 *   Pretty-print every field of a parsed BSI record with its A/52 table
 *     meaning (mix level dB tables, dsurmod/roomtyp/dsurexmod/dheadphonmod
 *     labels, timecodes) via g_printerr; the byte/bit extracts match the
 *     struct's bitfield packing.
 */
void __cdecl TwcA52b_DumpMeta(TwcA52b_bsi_t *meta)
{
  int v1;
  guint8 v2;
  const char *v3;
  guint8 v4;
  guint8 v5;
  char v6;
  int v7;
  int v8;
  int v9;
  int v10;
  guint8 v11;
  int v12;
  int v13;
  guint8 v14;
  guint8 v15;
  int v16;
  int v17;
  guint8 v18;
  int v19;
  guint8 v20;
  int v21;
  int v22;
  int v23;

  v1 = *((guint8 *)meta + 4) & 3;
  switch ( v1 )
  {
    case 2:
      g_printerr("fscod                   10 (32 kHz)\n");
      break;
    case 3:
      g_printerr("fscod                   11 (reserved)\n");
      break;
    case 1:
      g_printerr("fscod                   01 (44.1 kHz)\n");
      break;
    default:
      g_printerr("fscod                   00 (48 kHz)\n");
      break;
  }
  g_printerr(
    "frmsizecod              %d (%d kbps)\n",
    *((guint8 *)meta + 4) >> 2,
    a52b_frame_size_code_table[*((guint8 *)meta + 4) >> 2][3]);
  v2 = *((guint8 *)meta + 5) & 0x1F;
  v3 = "EXT";   /* .rdata 0x49bc40 */
  if ( v2 != 6 )
    v3 = "Base";
  g_printerr("bsid                    %d (%s)\n", v2, v3);
  switch ( *((guint8 *)meta + 5) >> 5 )
  {
    case 0:
      g_printerr("bsmod                   000 (CM)\n");
      break;
    case 1:
      g_printerr("bsmod                   001 (ME)\n");
      break;
    case 2:
      g_printerr("bsmod                   010 (VI)\n");
      break;
    case 3:
      g_printerr("bsmod                   011 (HI)\n");
      break;
    case 4:
      g_printerr("bsmod                   100 (D)\n");
      break;
    case 5:
      g_printerr("bsmod                   101 (C)\n");
      break;
    case 6:
      g_printerr("bsmod                   110 (E)\n");
      break;
    case 7:
      v4 = *((guint8 *)meta + 6) & 7;
      if ( v4 == 1 )
      {
        g_printerr("bsmod                   111 (VO)\n");
      }
      else if ( v4 <= 1u )
      {
        g_printerr("bsmod                   111 (invalid)\n");
      }
      else
      {
        g_printerr("bsmod                   111 (karaoke)\n");
      }
      break;
  }
  switch ( *((guint8 *)meta + 6) & 7 )
  {
    case 0:
      g_printerr("acmod                   000 (1+1)\n");
      break;
    case 1:
      g_printerr("acmod                   001 (1/0)\n");
      break;
    case 2:
      g_printerr("acmod                   010 (2/0)\n");
      break;
    case 3:
      g_printerr("acmod                   011 (3/0)\n");
      break;
    case 4:
      g_printerr("acmod                   100 (2/1)\n");
      break;
    case 5:
      g_printerr("acmod                   101 (3/1)\n");
      break;
    case 6:
      g_printerr("acmod                   110 (2/2)\n");
      break;
    case 7:
      g_printerr("acmod                   111 (3/2)\n");
      break;
  }
  v5 = *((guint8 *)meta + 6);
  v6 = v5 & 7;
  if ( (v5 & 1) != 0 && v6 != 1 )
  {
    v7 = (v5 >> 3) & 3;
    if ( v7 == 2 )
    {
      g_printerr("cmixlev                 10 (-6.0 dB)\n");
      v5 = *((guint8 *)meta + 6);
      v6 = v5 & 7;
    }
    else if ( v7 == 3 )
    {
      g_printerr("cmixlev                 11 (reserved)\n");
      v5 = *((guint8 *)meta + 6);
      v6 = v5 & 7;
    }
    else
    {
      if ( v7 == 1 )
        g_printerr("cmixlev                 01 (-4.5 dB)\n");
      else
        g_printerr("cmixlev                 00 (-3.0 dB)\n");
      v5 = *((guint8 *)meta + 6);
      v6 = v5 & 7;
    }
  }
  if ( (v6 & 4) != 0 )
  {
    v8 = (v5 >> 5) & 3;
    if ( v8 == 2 )
    {
      g_printerr("surmixlev               10 (0)\n");
      v5 = *((guint8 *)meta + 6);
    }
    else if ( v8 == 3 )
    {
      g_printerr("surmixlev               11 (reserved)\n");
      v5 = *((guint8 *)meta + 6);
    }
    else
    {
      if ( v8 == 1 )
        g_printerr("surmixlev               01 (-6.0 dB)\n");
      else
        g_printerr("surmixlev               00 (-3.0 dB)\n");
      v5 = *((guint8 *)meta + 6);
    }
  }
  if ( (v5 & 7) == 2 )
  {
    v17 = *((guint8 *)meta + 7) & 3;
    switch ( v17 )
    {
      case 2:
        g_printerr("dsurmod                 10 (Dolby Surround encoded)\n");
        break;
      case 3:
        g_printerr("dsurmod                 11 (reserved)\n");
        break;
      case 1:
        g_printerr("dsurmod                 01 (Not Dolby Surround encoded)\n");
        break;
      default:
        g_printerr("dsurmod                 00 (not indicated)\n");
        break;
    }
  }
  g_printerr("lfeon                   %d\n", (*((guint8 *)meta + 7) >> 2) & 3);
  v9 = (v9 & ~0xFFu) | (guint8)(*((guint8 *)meta + 8) & 0x1F);   /* low-byte write (Hex-Rays LOBYTE) */
  if ( (guint8)v9 != 0 )
  {
    v9 = (guint8)v9;
    v10 = -(guint8)v9;
  }
  else
  {
    v9 = 0;
    v10 = -31;
  }
  g_printerr("dialnorm                %d (%d dB)\n", v9, v10);
  g_printerr("compre                  %d\n", (*((guint8 *)meta + 8) & 0x20) != 0);
  if ( (*((guint8 *)meta + 8) & 0x20) != 0 )
    g_printerr("compr                   %d\n", meta->compr);
  g_printerr("langcode                %d\n", *((guint8 *)meta + 10) & 1);
  if ( (*((guint8 *)meta + 10) & 1) != 0 )
    g_printerr("langcod                 %d\n", meta->langcod);
  g_printerr("audprodie               %d\n", *((guint8 *)meta + 12) & 1);
  v11 = *((guint8 *)meta + 12);
  if ( (v11 & 1) != 0 )
  {
    g_printerr("mixlevel                %d (%d dB SPL)\n", (v11 >> 1) & 0x1F, ((v11 >> 1) & 0x1F) + 80);
    v16 = *((guint8 *)meta + 12) >> 6;
    switch ( v16 )
    {
      case 2:
        g_printerr("roomtyp                 10 (small room)\n");
        break;
      case 3:
        g_printerr("roomtyp                 11 (reserved)\n");
        break;
      case 1:
        g_printerr("roomtyp                 01 (large room)\n");
        break;
      default:
        g_printerr("roomtyp                 00 (not indicated)\n");
        break;
    }
    g_printerr("roomtyp                 %d\n", meta->langcod);
  }
  if ( (*((guint8 *)meta + 6) & 7) == 0 )
  {
    v12 = (v12 & ~0xFFu) | (guint8)(*((guint8 *)meta + 13) & 0x1F);   /* low-byte write (Hex-Rays LOBYTE) */
    if ( (guint8)v12 != 0 )
    {
      v12 = (guint8)v12;
      v13 = -(guint8)v12;
    }
    else
    {
      v12 = 0;
      v13 = -31;
    }
    g_printerr("dialnorm2               %d (%d dB)\n", v12, v13);
    g_printerr("compr2e                 %d\n", (*((guint8 *)meta + 13) & 0x20) != 0);
    if ( (*((guint8 *)meta + 13) & 0x20) != 0 )
      g_printerr("compr2                  %d\n", meta->compr2);
    g_printerr("langcod2e               %d\n", *((guint8 *)meta + 15) & 1);
    if ( (*((guint8 *)meta + 15) & 1) != 0 )
      g_printerr("langcod2                %d\n", meta->langcod2);
    g_printerr("audprodi2e              %d\n", *((guint8 *)meta + 17) & 1);
    v14 = *((guint8 *)meta + 17);
    if ( (v14 & 1) != 0 )
    {
      g_printerr("mixlevel2               %d (%d dB SPL)\n", (v14 >> 1) & 0x1F, ((v14 >> 1) & 0x1F) + 80);
      v23 = *((guint8 *)meta + 17) >> 6;
      switch ( v23 )
      {
        case 2:
          g_printerr("roomtyp2                10 (small room)\n");
          break;
        case 3:
          g_printerr("roomtyp2                11 (reserved)\n");
          break;
        case 1:
          g_printerr("roomtyp2                01 (large room)\n");
          break;
        default:
          g_printerr("roomtyp2                00 (not indicated)\n");
          break;
      }
      g_printerr("roomtyp2                %d\n", meta->langcod);
    }
  }
  g_printerr("copyrightb              %d\n", *((guint8 *)meta + 18) & 1);
  g_printerr("origbs                  %d\n", (*((guint8 *)meta + 18) & 2) != 0);
  if ( (*((guint8 *)meta + 5) & 0x1F) == 6 )
  {
    g_printerr("xbsi1e                  %d\n", (*((guint8 *)meta + 18) & 4) != 0);
    v18 = *((guint8 *)meta + 18);
    if ( (v18 & 4) != 0 )
    {
      v19 = (v18 >> 3) & 3;
      switch ( v19 )
      {
        case 2:
          g_printerr("dmixmod                 10 (Lo/Ro)\n");
          break;
        case 3:
          g_printerr("dmixmod                 11 (Reserved)\n");
          break;
        case 1:
          g_printerr("dmixmod                 01 (Lt/Rt)\n");
          break;
        default:
          g_printerr("dmixmod                 00 (Not indicated)\n");
          break;
      }
      switch ( *((guint8 *)meta + 18) >> 5 )
      {
        case 0:
          g_printerr("lrtcmixlev              000 (3.0 dB)\n");
          break;
        case 1:
          g_printerr("lrtcmixlev              001 (1.5 dB)\n");
          break;
        case 2:
          g_printerr("lrtcmixlev              010 (0.0 dB)\n");
          break;
        case 3:
          g_printerr("lrtcmixlev              011 (-1.5 dB)\n");
          break;
        case 4:
          g_printerr("lrtcmixlev              100 (-3.0 dB)\n");
          break;
        case 5:
          g_printerr("lrtcmixlev              101 (-4.5 dB)\n");
          break;
        case 6:
          g_printerr("lrtcmixlev              110 (-6.0 dB)\n");
          break;
        case 7:
          g_printerr("lrtcmixlev              111 (-inf dB)\n");
          break;
      }
      switch ( *((guint8 *)meta + 19) & 7 )
      {
        case 3:
          g_printerr("lrtsurmixlev            011 (-1.5 dB)\n");
          break;
        case 4:
          g_printerr("lrtsurmixlev            100 (-3.0 dB)\n");
          break;
        case 5:
          g_printerr("lrtsurmixlev            101 (-4.5 dB)\n");
          break;
        case 6:
          g_printerr("lrtsurmixlev            110 (-6.0 dB)\n");
          break;
        case 7:
          g_printerr("lrtsurmixlev            111 (-inf dB)\n");
          break;
        default:
          g_printerr("lrtsurmixlev            %d (reserved)\n", *((guint8 *)meta + 19) & 7);
          break;
      }
      /* The byte/bit extracts below walk meta's bitfield packs (TwcA52b.h);
       * each switch decodes one A/52 table. */
      switch ( (*((guint8 *)meta + 19) >> 3) & 7 )
      {
        case 0:
          g_printerr("lorocmixlev             000 (3.0 dB)\n");
          break;
        case 1:
          g_printerr("lorocmixlev             001 (1.5 dB)\n");
          break;
        case 2:
          g_printerr("lorocmixlev             010 (0.0 dB)\n");
          break;
        case 3:
          g_printerr("lorocmixlev             011 (-1.5 dB)\n");
          break;
        case 4:
          g_printerr("lorocmixlev             100 (-3.0 dB)\n");
          break;
        case 5:
          g_printerr("lorocmixlev             101 (-4.5 dB)\n");
          break;
        case 6:
          g_printerr("lorocmixlev             110 (-6.0 dB)\n");
          break;
        case 7:
          g_printerr("lorocmixlev             111 (-inf dB)\n");
          break;
      }
      switch ( *((guint8 *)meta + 20) & 7 )
      {
        case 3:
          g_printerr("lorosurmixlev           011 (-1.5 dB)\n");
          break;
        case 4:
          g_printerr("lorosurmixlev           100 (-3.0 dB)\n");
          break;
        case 5:
          g_printerr("lorosurmixlev           101 (-4.5 dB)\n");
          break;
        case 6:
          g_printerr("lorosurmixlev           110 (-6.0 dB)\n");
          break;
        case 7:
          g_printerr("lorosurmixlev           111 (-inf dB)\n");
          break;
        default:
          g_printerr("lorosurmixlev           %d (reserved)\n", *((guint8 *)meta + 20) & 7);
          break;
      }
    }
    g_printerr("xbsi2e                  %d\n", (*((guint8 *)meta + 20) & 8) != 0);
    v20 = *((guint8 *)meta + 20);
    if ( (v20 & 8) != 0 )
    {
      v21 = (v20 >> 4) & 3;
      switch ( v21 )
      {
        case 2:
          g_printerr("dsurexmod               10 (Dolby Surround EX encoded)\n");
          break;
        case 3:
          g_printerr("dsurexmod               11 (Reserved)\n");
          break;
        case 1:
          g_printerr("dsurexmod               01 (Not Dolby Surround EX encoded)\n");
          break;
        default:
          g_printerr("dsurexmod               00 (Not indicated)\n");
          break;
      }
      v22 = *((guint8 *)meta + 20) >> 6;
      switch ( v22 )
      {
        case 2:
          g_printerr("dheadphonmod            10 (Dolby Headphone encoded)\n");
          break;
        case 3:
          g_printerr("dheadphonmod            11 (Reserved)\n");
          break;
        case 1:
          g_printerr("dheadphonmod            01 (Not Dolby Headphone encoded)\n");
          break;
        default:
          g_printerr("dheadphonmod            00 (Not indicated)\n");
          break;
      }
      if ( (*((guint8 *)meta + 21) & 1) != 0 )
        g_printerr("adconvtyp               1 (HDCD)\n");
      else
        g_printerr("adconvtyp               0 (Standard)\n");
      g_printerr("xbsi2                   %d\n", meta->xbsi2);
      g_printerr("encinfo                 %d\n", *((guint8 *)meta + 23) & 1);
    }
  }
  else
  {
    g_printerr("timecod1e               %d\n", (*((guint8 *)meta + 23) & 2) != 0);
    if ( (*((guint8 *)meta + 23) & 2) != 0 )
      g_printerr("timcod1                 %d\n", *((guint16 *)meta + 12) & 0x3FFF);
    g_printerr("timecod2e               %d\n", (*((guint8 *)meta + 25) & 0x40) != 0);
    if ( (*((guint8 *)meta + 23) & 2) != 0 )
      g_printerr("timcod2                 %d\n", *((guint16 *)meta + 13) & 0x3FFF);
  }
  g_printerr("addbsie                 %d\n", *((guint8 *)meta + 28) & 1);
  v15 = *((guint8 *)meta + 28);
  if ( (v15 & 1) != 0 )
    g_printerr("addbsil                 %d\n", (v15 >> 1) & 0x3F);
}
