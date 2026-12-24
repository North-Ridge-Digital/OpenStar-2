/* ===========================================================================
 * TwcDecodeBin.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *                 I2JPipeline.exe, TWC IntelliStar 2 HD transport-stream
 *                 pipeline; original source ../I2jGstLib/TwcDecodeBin.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * Shared vocabulary for the "decode bin" helpers: the enums classify which
 * kind of input feeds a decode bin (broadcast TS over UDP, file playback,
 * color bars, raw YUV, ...) and which kind of elementary stream a dynamic
 * output pad carries (video/audio/DPI).  TwcDecodeBinPadTypeAndPidFromName
 * (TwcDecodeBin.c) parses the pad names the decode bins expose ("video<hexpid>",
 * "audio<hexpid>", "dpi") back into (pad type, MPEG-TS PID).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcDecodeBin.c      (1 function, Hex-Rays export)
 * Types below carry DWARF decl_file:decl_line provenance taken from
 * .ida/hd/dwarf_types.json (via scripts/g1_types.py).  Enum value spellings are
 * exactly the DWARF enumerator names; trailing "_" entries are DWARF's
 * (compiler-generated) max-value sentinels and have no source name -- each is
 * marked "DWARF only" in the enum below.
 * All functions in this module are __cdecl (i386 System V/Win32 cdecl per
 * DWARF); the keyword is dropped in the reconstruction for readability.
 * =========================================================================== */
#ifndef TWCDECODEBIN_H_INCLUDED
#define TWCDECODEBIN_H_INCLUDED
/* NOTE: guard name above is a reconstruction artifact (original guard not
 * recoverable from DWARF); contents follow the DWARF exactly. */

#include <glib.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* ../I2jGstLib/TwcDecodeBin.h:12 .. :22 */

/* ../I2jGstLib/TwcDecodeBin.h:36 .. :42 */

/* ../I2jGstLib/TwcDecodeBin.h:57 .. :63 */

/* ../I2jGstLib/TwcDecodeBin.h:80 -- dynamic-pad-added style callback
 * (client_data, pad_type, pid). */
typedef void (*TwcDecodeBinCb)(unsigned char * /*client_data*/,
                               int /*pad_type - TwcDecodeBinPt*/,
                               int /*pid*/);

/* ../I2jGstLib/TwcDecodeBin.h:66 -- parse a decode-bin pad name
 * ("video%04x" / "audio%04x" / "dpi") into (padType[, pid]).
 * Defined at ../I2jGstLib/TwcDecodeBin.c:14  (ea 0x42caf0). */
void TwcDecodeBinPadTypeAndPidFromName(gchar *name, TwcDecodeBinPt *padType,
                                       int *pid);

#endif /* TWCDECODEBIN_H_INCLUDED */
