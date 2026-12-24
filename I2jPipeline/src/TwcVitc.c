/* ===========================================================================
 * TwcVitc.c -- SMPTE VITC <-> serial timecode conversions + wall-clock TOD -> VITC (I2JR_libtsii/TwcShm)
 * Pure timecode math shared over TwcShm (original tree: I2JR_libtsii/TwcShm).
 *
 * Packed VITC word layout used throughout (as decoded by the BYTE* macros):
 *     bits 31..24  hours        (HIBYTE)
 *     bits 23..16  minutes      (BYTE2)
 *     bits 15..8   seconds      (BYTE1)
 *     bits 7..0    frames       (low byte)
 *
 * "Serial TC" is a frame counter since midnight: 108000 frames/hour (30*3600),
 * 1800/minute, 30/second, non-drop; drop-frame uses the SMPTE 30000/1001 cadence
 * (17982 frames per 10 minutes = 18000-18, 107892 per hour, 1798 per minute,
 * frames 00 and 01 dropped at the start of each minute except every 10th).
 * Wrap constants in serialTcToVitc: 0x278D00 = 2592000 = frames/day non-drop,
 * 0x2782E0 = 2588400 = frames/day drop-frame.
 *
 * vitcToSerialTcNoChecks uses a register-argument ABI in the binary
 * (__usercall: vitc in eax, drop in edx) because it is static and inlined-adjacent;
 * the reconstructed prototype is the DWARF one.
 *
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../../../../I2JR_libtsii/TwcShm/TwcVitc.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/TwcVitc.c
 * ========================================================================= */

#include <glib.h>
#include <windows.h>
#include <stdio.h>
#include "TwcVitc.h"

/* Packed-VITC field extraction on a 32-bit word (Hex-Rays HIBYTE/BYTE2/BYTE1).
 * <windows.h> defines HIBYTE for a 16-bit WORD (bits 15..8) and has no BYTE1/
 * BYTE2, so they are defined here explicitly; found by tests/native (the tree
 * previously relied on syntax_stubs/dwarf_prelude.h). */
#undef HIBYTE
#undef BYTE2
#undef BYTE1
#define HIBYTE(x) ((unsigned)(((x) >> 24) & 0xFF))
#define BYTE2(x)  ((unsigned)(((x) >> 16) & 0xFF))
#define BYTE1(x)  ((unsigned)(((x) >>  8) & 0xFF))

/* ---- file-static functions (forward declarations) ---- */

static int vitcToSerialTcNoChecks(unsigned int vitc, int drop);  /* ../../../../I2JR_libtsii/TwcShm/TwcVitc.c:29 */

/* ===========================================================================
 * FUNCTION : vitcToSerialTcNoChecks
 * ADDRESS  : 0x00405898 .. 0x0040596a   (IDA ea 0x405898)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcVitc.c:29   (CU ../../../../I2JR_libtsii/TwcShm/TwcVitc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xeceb
 * STATUS   : ok (hexrays)
 * SUMMARY  : unchecked packed-VITC -> serial frame count (NDF or drop-frame math)
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: unsigned int vitcToSerialTcNoChecks(unsigned int vitc, int drop))
 * ========================================================================= */
static int vitcToSerialTcNoChecks(unsigned int vitc, int drop)
{
  unsigned int v2;
  unsigned int v3;
  int v4;
  int v5;
  unsigned int v6;
  unsigned int v7;
  unsigned int v8;

  v2 = HIBYTE(vitc);
  v3 = BYTE2(vitc);
  v4 = BYTE1(vitc);
  v5 = (guint8)vitc;
  if ( drop == 0 )
    /* NDF: frames = 108000*hh + 1800*mm + 30*ss + ff (constants per field) */
    return (guint8)vitc + 108000 * v2 + 1800 * BYTE2(vitc) + 30 * BYTE1(vitc);
  v6 = 17982 * (BYTE2(vitc) / 0xAu) + 107892 * v2;
  v7 = v3 % 0xA;
  if ( v7 == 0 )
    return v5 + 30 * v4 + v6;
  v8 = 1798 * v7 + 30 * v4 + 2 + v6;
  if ( v4 != 0 )
    return v5 + v8 - 2;
  else
    return v8 + v5 - 2;
}

/* ===========================================================================
 * FUNCTION : vitcToSerialTc
 * ADDRESS  : 0x0040596c .. 0x004059c8   (IDA ea 0x40596c)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcVitc.c:93   (CU ../../../../I2JR_libtsii/TwcShm/TwcVitc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xee1f
 * STATUS   : ok (hexrays)
 * SUMMARY  : validate a packed VITC word (frames<=29, seconds<=59, hours<=23, drop-frame illegal values) and convert to serial TC; (unsigned)-1 on invalid input
 * ========================================================================= */
unsigned int vitcToSerialTc(unsigned int vitc, int drop)
{
  if ( (guint8)vitc > 0x1Du
    || BYTE1(vitc) > 0x3Bu
    || vitc > 0x17FFFFFF
    || drop != 0 && BYTE1(vitc) == 0 && BYTE2(vitc) % 0xAu != 0 && (guint8)vitc <= 1u )
  {
    return -1;
  }
  else
  {
    return vitcToSerialTcNoChecks(vitc, drop);
  }
}

/* ===========================================================================
 * FUNCTION : vitcToNextValidSerialTc
 * ADDRESS  : 0x004059c8 .. 0x00405aaa   (IDA ea 0x4059c8)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcVitc.c:111   (CU ../../../../I2JR_libtsii/TwcShm/TwcVitc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xef58
 * STATUS   : ok (hexrays)
 * SUMMARY  : repair an out-of-range VITC (roll fields up, force frames>=2 in the drop-frame minute holes) and return its serial TC
 * ========================================================================= */
unsigned int vitcToNextValidSerialTc(unsigned int vitc, int drop)
{
  unsigned int v2;
  int v3;
  unsigned int v4;
  unsigned int v5;
  unsigned int v7; // [esp+0h] [ebp-1Ch]
  int v8; // [esp+8h] [ebp-14h]

  v2 = vitc;
  v7 = HIBYTE(vitc);
  v3 = BYTE1(vitc);
  v4 = (guint8)vitc;
  if ( (guint8)vitc > 0x1Du )
  {
    if ( BYTE1(vitc) > 0x3Bu )
    {
      v8 = 0;
      v4 = 0;
      v3 = 0;
LABEL_10:
      if ( v7 > 0x17 )
      {
LABEL_4:
        v5 = 0;
        if ( drop == 0 )
        {
LABEL_5:
          v2 = v4 | v5 | v8 | (BYTE2(vitc) << 16);
          return vitcToSerialTcNoChecks(v2, drop);
        }
LABEL_12:
        if ( v3 == 0 && BYTE2(vitc) % 0xAu != 0 && v4 <= 1 )
          v4 = 2;
        goto LABEL_5;
      }
LABEL_11:
      v5 = v7 << 24;
      if ( drop == 0 )
        goto LABEL_5;
      goto LABEL_12;
    }
    v4 = 0;
LABEL_9:
    v8 = BYTE1(vitc) << 8;
    goto LABEL_10;
  }
  if ( BYTE1(vitc) > 0x3Bu )
  {
    v8 = 0;
    v3 = 0;
    if ( v7 > 0x17 )
      goto LABEL_4;
    goto LABEL_11;
  }
  if ( HIBYTE(vitc) > 0x17u || drop != 0 && BYTE1(vitc) == 0 && BYTE2(vitc) % 0xAu != 0 && (guint8)vitc <= 1u )
    goto LABEL_9;
  return vitcToSerialTcNoChecks(v2, drop);
}

/* ===========================================================================
 * FUNCTION : serialTcToVitc
 * ADDRESS  : 0x00405aac .. 0x00405be6   (IDA ea 0x405aac)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcVitc.c:137   (CU ../../../../I2JR_libtsii/TwcShm/TwcVitc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf0b6
 * STATUS   : ok (hexrays)
 * SUMMARY  : serial frame count -> packed VITC word (modulo a day; NDF or drop-frame cadence)
 * ========================================================================= */
unsigned int serialTcToVitc(unsigned int stc, int drop)
{
  unsigned int v2;
  unsigned int v3;
  unsigned int v4;
  unsigned int v5;
  unsigned int v6;
  unsigned int v7;
  unsigned int v8;

  if ( drop == 0 )
  {
    v2 = stc % 0x278D00 / 0x1A5E0;
    v4 = stc % 0x278D00 % 0x1A5E0 / 0x708;
    v7 = stc % 0x278D00 % 0x1A5E0 % 0x708;
LABEL_6:
    v8 = v7 / 0x1E;
    v7 %= 0x1Eu;
    return (v8 << 8) | v7 | (v4 << 16) | (v2 << 24);
  }
  v2 = stc % 0x2782E0 / 0x1A574;
  v3 = stc % 0x2782E0 % 0x1A574 / 0x463E;
  v4 = 10 * v3;
  v5 = stc % 0x2782E0 % 0x1A574 % 0x463E;
  if ( stc % 0x2782E0 % 0x1A574 == 17982 * v3 || v5 == 1 )
  {
    v7 = stc % 0x2782E0 % 0x1A574 % 0x463E;
    v8 = 0;
    return (v8 << 8) | v7 | (v4 << 16) | (v2 << 24);
  }
  v6 = v5 - 2;
  v4 += v6 / 0x706;
  v6 %= 0x706u;
  v7 = v6 + 2;
  if ( v6 > 0x1B )
    goto LABEL_6;
  v8 = 0;
  return (v8 << 8) | v7 | (v4 << 16) | (v2 << 24);
}

/* ===========================================================================
 * FUNCTION : VitcFromTod
 * ADDRESS  : 0x00405be8 .. 0x00405cfa   (IDA ea 0x405be8)
 * SOURCE   : ../../../../I2JR_libtsii/TwcShm/TwcVitc.c:217   (CU ../../../../I2JR_libtsii/TwcShm/TwcVitc.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xf167
 * STATUS   : ok (hexrays)
 * SUMMARY  : build a VITC word from the Windows wall clock (GetSystemTime), applying the 1000/1001 NTSC pull-down adjustment and drop-frame hole repair; prints 'VitcFromTod: vitc bad' when the result would be illegal
 * ========================================================================= */
unsigned int VitcFromTod(void)
{
  int v0;
  int v1;
  unsigned int v2;
  int v3;
  SYSTEMTIME tc; // [esp+20h] [ebp-2Ch]

  /* [INFERRED] 30*(ms + 1000*(sec + 60*(min %% 10)))/1001 converts wall-clock 1/100 s to 30/1001 s NTSC frames within each 10-minute drop-frame block */
  GetSystemTime(&tc);
  v0 = (int)(30 * (tc.wMilliseconds + 1000 * (tc.wSecond + 60 * (tc.wMinute % 0xAu)))) / 1001;
  v1 = v0 + 2 * ((v0 - 2) / 1798);
  v2 = tc.wMinute - tc.wMinute % 0xAu + v1 / 1800 % 60;
  v3 = (v2 << 16) | ((v1 / 30 % 60) << 8) | (v1 % 30) | (tc.wHour << 24);
  if ( tc.wHour <= 0x17u && (v1 / 30 % 60 != 0 || v2 % 0xA == 0 || (unsigned int)(v1 % 30) > 1) )
    return (v2 << 16) | ((v1 / 30 % 60) << 8) | (v1 % 30) | (tc.wHour << 24);
  puts("VitcFromTod: vitc bad");
  return v3;
}

