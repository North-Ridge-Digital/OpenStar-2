/* TwcCcDebug.h -- closed-caption debug tracer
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
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jGstLib/TwcCcDebug.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <TwcMpeg.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifndef TWCTAG__twcanon_2eec1_DEFINED
#define TWCTAG__twcanon_2eec1_DEFINED
struct _twcanon_2eec1 {  /* ../I2jGstLib/TwcCcDebug.h:9 */
    int chan;  /* +0 */
    int sawCC;  /* +4 */
};
#endif


/* ---- public API (DWARF decl lines in comments) ---- */

extern void TwcCcDebug_Init(TwcCcDebug * self);  /* ../I2jGstLib/TwcCcDebug.c:13 */
extern void TwcCcDebug_Trace(TwcCcDebug * self, char c1, char c2);  /* ../I2jGstLib/TwcCcDebug.c:21 */
extern void TwcCcDebug_TraceRaw(VBIData_t * vbi, gint64 pts);  /* ../I2jGstLib/TwcCcDebug.c:70 */
