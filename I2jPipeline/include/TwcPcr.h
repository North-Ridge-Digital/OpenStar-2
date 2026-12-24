/* ===========================================================================
 * TwcPcr.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *             I2JPipeline.exe; original source ../I2jGstLib/TwcPcr.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * PCR (Program Clock Reference) sink for the IntelliStar 2 HD: hooks the
 * mpegtsdemux ("set-callbacks" action signal) to receive each PCR with its
 * measured skew, feeds it to the TS-III card driver (\\.\TS_II_BUS\Board,
 * IOCTL 0x222466) so the hardware transport-stream clock tracks the incoming
 * stream, and feeds the software stream clock (TwcStreamClock) with the
 * accumulated skew for PTS correction.
 *
 * Key data structures
 * -------------------
 * TwcPcr           -- per-stream PCR tracker (pid, demux element, driver
 *                     handle, skew accumulator, statistics counters).
 * GstMpegTSBaseCallbacks -- callback table passed to the demux's
 *                     "set-callbacks" signal (pcr_received + adj_pts_by_skew
 *                     flag; declared in TwcPcr.c itself per DWARF).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcPcr.c  (6 exported functions; 3 static driver
 *          helpers inlined away at build time, restored in the .c)
 * Struct/prototype provenance comments below are DWARF decl_file:decl_line.
 * =========================================================================== */
#ifndef TWCPcr_H_INCLUDED
#define TWCPcr_H_INCLUDED

#include <glib.h>
#include <gst/gst.h>        /* GstElement */
#include <windows.h>        /* HANDLE, DeviceIoControl */
#include "TwcStreamClock.h" /* TwcStreamClock (decl ../I2jGstLib/TwcStreamClock.h:22) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* ../I2jGstLib/TwcPcr.h:15 .. :33 */

/* ../I2jGstLib/TwcPcr.h:40  (def ../I2jGstLib/TwcPcr.c:62,  ea 0x4101a4) */
void TwcPcr_Init(TwcPcr *self);
/* ../I2jGstLib/TwcPcr.h:43  (def ../I2jGstLib/TwcPcr.c:71,  ea 0x4101c0) */
void TwcPcr_Start(TwcPcr *self, GstElement *demux, gboolean sendToDriver);
/* CU-only decl (../I2jGstLib/TwcPcr.c:108, ea 0x410294) -- no header prototype
 * in DWARF; likely invoked across CUs via a local declaration. */
void TwcPcr_Stop(TwcPcr *self);
/* ../I2jGstLib/TwcPcr.h:46  (def ../I2jGstLib/TwcPcr.c:92,  ea 0x41027c) */
void TwcPcr_SetPid(TwcPcr *self, int pcrPid);
/* ../I2jGstLib/TwcPcr.h:49  (def ../I2jGstLib/TwcPcr.c:100, ea 0x410288) */
void TwcPcr_SetMasterClock(TwcPcr *self, TwcStreamClock *twcStreamClock);

#endif /* TWCPcr_H_INCLUDED */
