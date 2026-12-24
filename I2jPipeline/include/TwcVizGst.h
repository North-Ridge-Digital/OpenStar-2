/* ===========================================================================
 * TwcVizGst.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *                I2JPipeline.exe; original source
 *                ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * Shared-memory frame handoff between the I2jPipeline GStreamer side ("gst")
 * and the VIZ graphics compositor side of the IntelliStar 2 HD ("viz"), both
 * living in the I2JR appliance process set.  A small named shared memory
 * ("VizGst", 128 bytes header) holds TwcVizGstShm: frame geometry, a
 * ready[role] handshake per role, per-role timestamps (PTS + VITC) and a
 * TwcShmQueue ("VizGstFrames") of raw video/audio frame slots with
 * TwcVizGstFrameHeader headers.  Roles: Pipeline (master/producer of frames),
 * Viz (compositor client/consumer), Observer (read-only slave).
 *
 * Key data structures
 * -------------------
 * TwcVizGstClient       -- per-process client object (see struct below).
 * TwcVizGstShm          -- the 128-byte shared control block.
 * TwcVizGstFrameHeader  -- per-frame header (timestamp, duration, audio
 *                          format/samples/levels, fillFrame flag).
 * TwcVizGstTimestamp    -- PTS + VITC (+VITC serial) stamp.
 * TwcVizGstClientRole / TwcVizGstAudFmt -- enums.
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c (4 functions)
 * Struct/prototype provenance comments below are DWARF decl_file:decl_line.
 * =========================================================================== */
#ifndef TWCVIZGST_H_INCLUDED
#define TWCVIZGST_H_INCLUDED

#include <windows.h>        /* UINT8 */
#include "TwcShmIpc.h"      /* TwcShmMemory/Mutex/Event/Queue (libtsii) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:13 .. :18 */

/* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:24 .. :32 */

/* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:39 .. :50 */

/* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:70 .. :99 */

/* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:106 .. :110 */

/* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:112 .. :125 */
/* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:125 */

/* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.h:128
 * (def ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c:135, ea 0x4039d8)
 * Master-side setup: create the "VizGst" shm + frame queue, publish geometry
 * and initialize the frame I/O paths.  Returns 0 on success, 1 on failure. */
int TwcVizGstClient_PipelineInit(TwcVizGstClient *m, int numFrames,
                                 int frameSize, int vidWidth, int vidHeight,
                                 int vidOffset, int audOffset, int audChans);

/* CU-only declarations in DWARF (no header prototypes; kept here for the
 * source tree):
 *   ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c:101 (ea 0x403930) */
int TwcVizGstClient_Init(TwcVizGstClient *m, TwcVizGstClientRole role);
/*   ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c:176 (ea 0x403b40) */
int TwcVizGstClient_UpgradeToVizRole(TwcVizGstClient *m);

#endif /* TWCVIZGST_H_INCLUDED */
