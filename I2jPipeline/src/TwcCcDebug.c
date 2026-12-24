/* ===========================================================================
 * TwcCcDebug.c -- CEA-608 closed-caption trace/debug printer (I2jGstLib)
 * Tiny debug sink that prints CEA-608 caption data as it flows through the
 * pipeline (used while bring-up-testing caption paths; output goes to stderr
 * through g_printerr()).
 *
 * TwcCcDebug state: chan (current caption channel, -1 until first code) and
 * sawCC (a channel-switch control code was seen since the last print).
 *
 * TwcCcDebug_Trace feeds one caption character pair (c1, c2) as delivered by the
 * CC decoder: control codes (c1 & 0x7F <= 0x1F) carry channel select in bit 3 and
 * raise sawCC; printable text is accumulated (non-printables replaced by '.') and
 * printed with "%s".
 *
 * TwcCcDebug_TraceRaw walks the VBI CCData triplets (TwcMpeg.h CCData_t: one
 * valid/type/rsvd byte + payload[2]) and dumps valid pairs as
 * "cc:,%d,%d,%d,%02X,%02X,%c%c" (pts-ms, index, field, raw bytes, printable).
 *
 * Note: the isprint()-style tests come out of <ctype.h> macro expansion
 * (___mb_cur_max / __pctype / _isctype are the MinGW MSVCRT internals); the
 * g_ascii_table lookups are glib's macro expansion for g_ascii_isprint().
 *
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jGstLib/TwcCcDebug.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/TwcCcDebug.c
 * ========================================================================= */

#include <glib.h>
#include <TwcMpeg.h>
#include "TwcCcDebug.h"

/* ===========================================================================
 * FUNCTION : TwcCcDebug_Init
 * ADDRESS  : 0x00416094 .. 0x0041609f   (IDA ea 0x416094)
 * SOURCE   : ../I2jGstLib/TwcCcDebug.c:13   (CU ../I2jGstLib/TwcCcDebug.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x63135
 * STATUS   : ok (hexrays)
 * SUMMARY  : reset state: chan = -1 (no channel seen yet)
 * ========================================================================= */
void TwcCcDebug_Init(TwcCcDebug * self)
{
  self->chan = -1;
}

/* ===========================================================================
 * FUNCTION : TwcCcDebug_Trace
 * ADDRESS  : 0x004160a0 .. 0x004161e8   (IDA ea 0x4160a0)
 * SOURCE   : ../I2jGstLib/TwcCcDebug.c:21   (CU ../I2jGstLib/TwcCcDebug.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x63170
 * STATUS   : ok (hexrays)
 * SUMMARY  : process one caption char pair: channel-select control codes update chan/sawCC; printable text is accumulated and printed via g_printerr
 * ========================================================================= */
void TwcCcDebug_Trace(TwcCcDebug * self, char c1, char c2)
{
  char v3;
  char v4;
  int v5;
  int v6;
  int v7;
  int v8;
  int v9;
  char v10;
  int v11;
  char v12; // [esp+18h] [ebp-34h]
  char buf[44]; // [esp+20h] [ebp-2Ch]

  v3 = c2;
  v4 = c1 & 0x7F;
  if ( (c1 & 0x7Fu) <= 0x1F )
  {
    v5 = (c1 & 8) != 0;
    if ( self->chan != v5 )
      self->chan = v5;
    self->sawCC = 1;
    return;
  }
  if ( self->chan != 0 )
    return;
  if ( __mb_cur_max == 1 )
  {
    v7 = 1;
    if ( (_pctype[v4] & 0x157) != 0 )
    {
LABEL_9:
      buf[0] = v4;
      v8 = 2;
      v9 = 1;
      v10 = v3 & 0x7F;
      if ( v7 == 1 )
        goto LABEL_10;
LABEL_17:
      v12 = v10;
      v11 = _isctype(v10, 343);
      v10 = v12;
      if ( v11 != 0 )
        goto LABEL_11;
LABEL_18:
      if ( v9 == 0 )
        return;
      v8 = 1;
      goto LABEL_12;
    }
  }
  else
  {
    v6 = _isctype(v4, 343);
    v7 = __mb_cur_max;
    v3 = c2;
    v4 = c1 & 0x7F;
    if ( v6 != 0 )
      goto LABEL_9;
  }
  v8 = 1;
  v9 = 0;
  v10 = v3 & 0x7F;
  if ( v7 != 1 )
    goto LABEL_17;
LABEL_10:
  if ( (_pctype[v10] & 0x157) == 0 )
    goto LABEL_18;
LABEL_11:
  buf[v9] = v10;
LABEL_12:
  if ( self->sawCC != 0 )
  {
    /* [INFERRED] unnamed string data recovered from the binary: '/' at 0x493900 -- separator printed once when a caption channel switch was seen (decompiler label was &unk_493900) */
    g_printerr("/");
    self->sawCC = 0;
  }
  buf[v8] = 0;
  g_printerr("%s", buf);
}

/* ===========================================================================
 * FUNCTION : TwcCcDebug_TraceRaw
 * ADDRESS  : 0x004161e8 .. 0x004162e4   (IDA ea 0x4161e8)
 * SOURCE   : ../I2jGstLib/TwcCcDebug.c:70   (CU ../I2jGstLib/TwcCcDebug.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x632a6
 * STATUS   : ok (hexrays)
 * SUMMARY  : dump each valid CCData pair of a VBI record with its PTS in ms
 * ========================================================================= */
void TwcCcDebug_TraceRaw(VBIData_t * vbi, gint64 pts)
{
  guint8 *v2;
  int v3;
  guint8 cc_count;
  char v5;
  guint8 v6;
  int v7;
  int v8;
  guint8 v9; // [esp+20h] [ebp-3Ch]

  if ( vbi->cc_count != 0 )
  {
    v2 = &vbi->CCData[0].payload[1];
    v3 = 0;
    cc_count = vbi->cc_count;
    do
    {
      while ( 1 )
      {
        /* [INFERRED] the decompiler's '(char) struct' type-pun: the asm loads the flags byte at CCData[i] (+0: type/valid/rsvd bitfields) */
        v5 = (char)*(guint8 *)&vbi->CCData[v3];
        if ( (v5 & 4) != 0 )
        {
          v6 = v5 & 3;
          if ( v6 <= 1u )
            break;
        }
        ++v3;
        v2 += 3;
        if ( cc_count <= v3 )
          return;
      }
      v9 = *(v2 - 1);
      v7 = v9 & 0x7F;
      /* g_ascii_isprint() macro expansion (glib ascii table bit 0x40) */
      if ( (*(guint8 *)(g_ascii_table + 2 * v7) & 0x40) == 0 )
        v7 = 46;
      v8 = *v2 & 0x7F;
      if ( (*(guint8 *)(g_ascii_table + 2 * v8) & 0x40) == 0 )
        v8 = 46;
      g_printerr("cc:,%d,%d,%d,%02X,%02X,%c%c\n", (unsigned int)(pts / 1000000), v3, v6, v9, *v2, v7, v8);
      cc_count = vbi->cc_count;
      ++v3;
      v2 += 3;
    }
    while ( cc_count > v3 );
  }
}

