/* I2jTimeKeeper.h -- reconstructed from DWARF of I2JPipeline.exe
 * Original header: ../I2jPipeline/I2jTimeKeeper.h
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 *
 * Stream VITC -> wall clock discipline for the IntelliStar 2 HD pipeline.
 * The timekeeper thread samples the current PTS+VITC pair (from the H.264 SEI
 * user-data path when pipeline->h264 is set, else from MPEG user-data), predicts
 * the serial timecode (29.97 fps frames-per-day space, 2589408/day) the output
 * should currently carry, and publishes {pts, vitc, serial} into the VizGst
 * shared timestamp block (TwcVizGstShm->timestamp[0]) under the shared mutex --
 * that is how the Viz/blender side locks "air time" to the incoming stream.
 *
 * Struct layout (DWARF struct _twcanon_1bcc1e, I2jTimeKeeper.h:15, size 56) with
 * the ORIGINAL DWARF member names (verbatim; semantics annotated where the
 * decompiled usage makes them clear):
 */
#ifndef I2JTIMEKEEPER_H
#define I2JTIMEKEEPER_H

#include <windows.h>
#include <glib.h>
#include <gst/gst.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "TwcMpeg.h"       /* TwcPtsAndVitc {pts, vitc} (this group) */
#include "TwcVizGst.h"      /* TwcVizGstShm/Client timestamp block (external) */
#include "TwcShmIpc.h"      /* TwcShmMutex (this group) */
#include "TwcVitc.h"        /* VITC<->serial helpers (external) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* Forward decl of the app object (../I2jPipeline/I2JPipeline.h, external). */


void   I2jTimeKeeper_Init(I2jTimeKeeper *self, I2JPipeline *pipeline);
void   I2jTimeKeeper_SetLatency(I2jTimeKeeper *self, GstClockTimeDiff latency);
void   I2jTimeKeeper_Start(I2jTimeKeeper *self);
DWORD WINAPI I2jTimeKeeper_TimerThread(LPVOID lpParam);   /* lpParam == I2jTimeKeeper* */

/* VITC helpers come from TwcVitc.h (included above): packed VITC is
 * 0xHHMMSSTT (hour:minute:second:frame as bytes); "serial tc" is frames since
 * midnight at 30000/1001 fps (mod 2589408 = SERIAL_TC_PER_DAY). */


#ifdef __cplusplus
}
#endif
#endif /* I2JTIMEKEEPER_H */
