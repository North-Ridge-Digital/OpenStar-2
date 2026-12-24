/* ===========================================================================
 * TwcFileDecodeBin.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *                       I2JPipeline.exe; original source
 *                       ../I2jGstLib/TwcFileDecodeBin.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * Playback source for recorded transport streams (file -> filesrc -> queue ->
 * tsdemux -> TwcEsDecodeBin decode chain) used for standby/test playback and
 * the PRC (playback/record) paths.  Wraps one TS file as a bin with "vid_src"
 * and "aud_src" ghost pads and reports ES link/unlink events to a client
 * callback with the demuxed PIDs.
 *
 * Key data structures
 * -------------------
 * TwcFileDecodeBin       -- the object (config + owned elements + the
 *                           TwcEsDecodeBin decode chain + link state).
 * TwcFileDecodeBinClass  -- GObjectClass + one vfunc: open.
 * TwcFileDecodeBinStatsIx -- stats selector (enum with only the DWARF
 *                           sentinel; get_stats_ptr returns a dummy counter).
 *
 * GStreamer hooks
 * ---------------
 * No element registration; builds "filesrc", "queue" and "tsdemux"
 * ("program-number" property) instances and consumes the demux's
 * "pad-added"/"pad-removed" signals.  Output ghost pads: "vid_src", "aud_src".
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcFileDecodeBin.c (13 functions; static helpers
 *          _open and the two demux signal handlers are named in DWARF;
 *          _TimestampTs at .c:254 was inlined away and its body is not
 *          recoverable -- see src/)
 * Struct/prototype provenance comments below are DWARF decl_file:decl_line.
 * =========================================================================== */
#ifndef TWCFILEDECODEBIN_H_INCLUDED
#define TWCFILEDECODEBIN_H_INCLUDED

#include <glib.h>
#include <gst/gst.h>
#include "TwcDecodeBin.h"    /* TwcDecodeBinCb, TwcDecodeBinInOpt, TwcDecodeBinPt */
#include "TwcCcQueue.h"      /* TwcCcQueue */
#include "TwcA52MetaQueue.h" /* TwcA52MetaQueue */
#include "TwcEsDecodeBin.h"  /* TwcEsDecodeBin */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* ../I2jGstLib/TwcFileDecodeBin.h:31 */

/* ../I2jGstLib/TwcFileDecodeBin.h:96 */

/* ../I2jGstLib/TwcFileDecodeBin.h:115 .. :118 */

/* ../I2jGstLib/TwcFileDecodeBin.h:108  (def ../I2jGstLib/TwcFileDecodeBin.c:19,
 * ea 0x45e664) -- create with an empty TwcEsDecodeBin chain. */
TwcFileDecodeBin *twc_file_decode_bin_new(void);
/* ../I2jGstLib/TwcFileDecodeBin.h:111 (def ../I2jGstLib/TwcFileDecodeBin.c:30,
 * ea 0x45e710) -- unref wrapper. */
void twc_file_decode_bin_destroy(TwcFileDecodeBin *self);
/* ../I2jGstLib/TwcFileDecodeBin.h:123 (def ../I2jGstLib/TwcFileDecodeBin.c:38,
 * ea 0x45e718) -- invoke the class's open vfunc. */
gboolean twc_file_decode_bin_open(TwcFileDecodeBin *self);

/* CU-only declarations in DWARF (kept here for the source tree):
 * GType (def ../I2jGstLib/TwcFileDecodeBin.c:12, ea 0x45e5e0). */
GType twc_file_decode_bin_get_type(void);
/* stats counter accessor (def ../I2jGstLib/TwcFileDecodeBin.c:46,
 * ea 0x45e724) -- returns a dummy counter (see src/). */
guint32 *twc_file_decode_bin_get_stats_ptr(TwcFileDecodeBin *self,
                                           TwcFileDecodeBinStatsIx ix);

#endif /* TWCFILEDECODEBIN_H_INCLUDED */
