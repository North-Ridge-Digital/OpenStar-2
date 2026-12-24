/* ===========================================================================
 * TwcDecodeBin.c -- decode-bin shared pad-name parsing.
 *
 * Purpose in the pipeline
 * -----------------------
 * Small utility CU of I2jGstLib used by the Twc decode-bin family
 * (TwcFileDecodeBin / TwcTsDecodeBin / TwcEsDecodeBin): maps the name of a
 * dynamically added decode-bin output pad back to the elementary-stream kind
 * and the MPEG-TS PID it was demultiplexed from.  Pad-name grammar (observed
 * in the code below): "video<hex pid>", "audio<hex pid>" (the 6-character
 * prefix is skipped and the remainder parsed with "%x"), or the literal "dpi"
 * (Digital Program Insertion / SCTE-35 data stream, no PID suffix).
 *
 * Key data structures
 * -------------------
 * TwcDecodeBinPt / TwcDecodeBinIn / TwcDecodeBinInOpt / TwcDecodeBinCb
 * (see include/TwcDecodeBin.h).
 *
 * GStreamer hooks
 * ---------------
 * None directly (plain helper); consumed by the decode-bin elements'
 * "pad-added" handlers.
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcDecodeBin.c   (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcDecodeBin.c (Hex-Rays 9.4 export)
 * Conventions: all functions __cdecl per DWARF (keyword dropped);
 * Hex-Rays temporaries renamed only where DWARF names or semantics fix them.
 * =========================================================================== */

#include <stdio.h>     /* sscanf */
#include <glib.h>      /* gchar, g_str_has_prefix, g_strcmp0 */
#include "TwcDecodeBin.h"

/* ---------------------------------------------------------------------------
 * TwcDecodeBinPadTypeAndPidFromName  @ 0x42caf0 .. 0x42cb9a
 * (src ../I2jGstLib/TwcDecodeBin.c:14)
 * Classify a decode-bin pad name; for video/audio pads also parse the hex PID
 * that follows the 6-char "videoX"/"audioX" prefix.  Unknown names leave the
 * out-params untouched (no error return).
 * --------------------------------------------------------------------------- */
void TwcDecodeBinPadTypeAndPidFromName(gchar *name, TwcDecodeBinPt *padType,
                                       int *pid)
{
  if ( g_str_has_prefix(name, "video") != 0 )
  {
    sscanf(name + 6, "%x", pid);        /* skip "videoX" (6 chars) -> hex pid */
    *padType = TwcDecodeBinPt_Video;
  }
  else if ( g_str_has_prefix(name, "audio") != 0 )
  {
    sscanf(name + 6, "%x", pid);        /* skip "audioX" (6 chars) -> hex pid */
    *padType = TwcDecodeBinPt_Audio;
  }
  else if ( g_strcmp0(name, "dpi") == 0 )
  {
    *padType = TwcDecodeBinPt_Dpi;
  }
}
