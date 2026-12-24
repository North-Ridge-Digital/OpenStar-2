/* TwcVitc.h -- VITC / serial-timecode conversions (30 Hz, NDF + drop-frame)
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
 * Reconstructed from I2JPipeline.exe DWARF (CU ../../../../I2JR_libtsii/TwcShm/TwcVitc.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <windows.h>
#include <stdio.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* ---- public API (DWARF decl lines in comments) ---- */

extern unsigned int VitcFromTod(void);  /* ../../../../I2JR_libtsii/TwcShm/TwcVitc.c:217 */
extern unsigned int serialTcToVitc(unsigned int stc, int drop);  /* ../../../../I2JR_libtsii/TwcShm/TwcVitc.c:137 */
extern unsigned int vitcToNextValidSerialTc(unsigned int vitc, int drop);  /* ../../../../I2JR_libtsii/TwcShm/TwcVitc.c:111 */
extern unsigned int vitcToSerialTc(unsigned int vitc, int drop);  /* ../../../../I2JR_libtsii/TwcShm/TwcVitc.c:93 */

/* File-static in the original build (defined in TwcVitc.c, not exported):
 *   vitcToSerialTcNoChecks
 */
