/* ===========================================================================
 * I2jHealthMon.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *                   I2JPipeline.exe; original source
 *                   ../I2jPipeline/I2jHealthMon.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * Appliance health monitor for the IntelliStar 2 HD: samples the pipeline's
 * counters once per second (TS in/out, CC errors, VITC, codec frame counts,
 * VIZ frames, Cirrus head-end delivery, PCR-to-driver, UDP late buffers,
 * memory and CPU), forms per-second rates and rate deltas, and raises a
 * bitmask of 21 named health events when delivery degrades.  A dedicated
 * Win32 thread (1 Hz) drives the sampling; results feed the periodic health
 * log (I2JPipeline "--healthlogsecs", the "health" console/telnet command and
 * the summary display).
 *
 * Key data structures
 * -------------------
 * I2jHealthMonSample  -- one 128-byte snapshot (2 x i64 stamps, 2 doubles,
 *                        22 counters).
 * I2jHealthMonSampler -- standalone 2-deep sampler (used by other modules).
 * I2jHealthMon        -- the monitor: pipeline ref, timer thread, 2-deep
 *                        sample ring (`samples'), per-second rate slots
 *                        (`data'), rate delta (`dataDelta') and event totals.
 *
 * HEALTH EVENT MASK (bit -> condition; 21 types, from I2jHealthMon_Check)
 * ------------------------------------------------------------------
 * 0x000001 CC errors seen (tsInCcErrs > 0)
 * 0x000002 TS input rate low and rising (tsInBufs <= 99 and delta > 0)
 * 0x000004 VITC MPEG-userdata rate collapsed (delta.vitcMuds < -10, level <= 14)
 * 0x000008 VITC jump (vitcJumps > 0)
 * 0x000010 audio-decode rate collapse (delta.audDecFrms <= -11)
 * 0x000020 video-decode rate collapse (delta < -10, level <= 19)
 * 0x000040 VIZ frame rate collapse (delta < -5, level <= 19)
 * 0x000080 Cirrus frame rate collapse (delta.cirFrms <= -4)
 * 0x000100 Cirrus OK-frame rate collapse (delta.cirFrmsOk <= -4)
 * 0x000200 Cirrus skips (cirSkips > 0)
 * 0x000400 Cirrus waits (cirWaits > 0)
 * 0x000800 Cirrus lates (cirLates > 0)
 * 0x001000 Cirrus too-lates (cirTooLates > 0)
 * 0x002000 audio-enc rate collapse (delta.audEncFrms <= -6)
 * 0x004000 video-enc rate collapse (delta < -5, level <= 9)
 * 0x008000 TS out rate collapse (delta.tsOutBufs <= -21)
 * 0x010000 clock/timestamp sanity (stream ts near the 1 s boundary outside
 *          +/-100 ms, or OS tick step outside 999..1100 ms)
 * 0x020000 UDP output lates (udpOutLates > 0)
 * 0x040000 PCR-driver rate collapse (delta.cirPcrOk <= -5)
 * 0x080000 audio-enc HD rate collapse (delta.audEncFrmsHd <= -6)
 * 0x100000 video-enc HD rate collapse (delta < -5, level <= 9)
 * The bit order matches the (unrecovered) I2jHealthMon_EventStrings[21] name
 * table used for display.
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jPipeline/I2jHealthMon.c (15 functions, Hex-Rays export)
 * Struct/prototype provenance comments below are DWARF decl_file:decl_line.
 * =========================================================================== */
#ifndef I2JHEALTHMON_H_INCLUDED
#define I2JHEALTHMON_H_INCLUDED

#include <glib.h>
#include <windows.h>      /* HANDLE, DWORD, LPVOID */
#include "I2JPipeline.h"  /* I2JPipeline (../I2jPipeline/I2JPipeline.h:33) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* ../I2jPipeline/I2jHealthMon.h:19 .. :50 -- one 128-byte snapshot. */

/* ../I2jPipeline/I2jHealthMon.h:59 .. :64 -- standalone 2-deep sampler. */

/* ../I2jPipeline/I2jHealthMon.h:110 .. :131 -- the monitor. */

/* ../I2jPipeline/I2jHealthMon.h:70  (def ../I2jPipeline/I2jHealthMon.c:286,
 * ea 0x47af28) -- take one sample into the 2-deep ring. */
void I2jHealthMonSampler_Sample(I2jHealthMonSampler *self,
                                I2JPipeline *pipeline);
/* ../I2jPipeline/I2jHealthMon.h:73  (def ../I2jPipeline/I2jHealthMon.c:300,
 * ea 0x47af58) -- newest-minus-previous, scaled to per-second rates. */
void I2jHealthMonSampler_GetDiff(I2jHealthMonSampler *self,
                                 I2jHealthMonSample *s);
/* ../I2jPipeline/I2jHealthMon.h:134 (def ../I2jPipeline/I2jHealthMon.c:341,
 * ea 0x47af98) */
void I2jHealthMon_Init(I2jHealthMon *self, I2JPipeline *pipeline);
/* ../I2jPipeline/I2jHealthMon.h:137 (def ../I2jPipeline/I2jHealthMon.c:352,
 * ea 0x47afb8) -- spawn the 1 Hz sampling thread. */
void I2jHealthMon_Start(I2jHealthMon *self);
/* ../I2jPipeline/I2jHealthMon.h:142 (def ../I2jPipeline/I2jHealthMon.c:382,
 * ea 0x47b0e0) -- print the per-event totals. */
void I2jHealthMon_PrintTotals(I2jHealthMon *self);

/* CU-only declarations in DWARF (kept here for the source tree):
 *   :38  (ea 0x47a9c0) snapshot the whole pipeline */
void I2jHealthMon_TakeSample(I2JPipeline *pl, I2jHealthMonSample *s);
/*   :124 (ea 0x47ab80) field-wise s = l - r (SIMD in the binary) */
void I2jHealthMon_DiffSample(I2jHealthMonSample *s, I2jHealthMonSample *l,
                             I2jHealthMonSample *r);
/*   :159 (ea 0x47ac20) divide rate fields by the elapsed seconds */
void I2jHealthMon_ScaleSample(I2jHealthMonSample *s);
/*   :197 (ea 0x47ad28) multi-line sample dump */
void I2jHealthMon_PrintSample(I2jHealthMonSample *s);
/*   :237 (ea 0x47ae74) one-line sample dump */
void I2jHealthMon_PrintSampleOneLine(I2jHealthMonSample *s);
/*   :278 (ea 0x47af18) */
void I2jHealthMonSampler_Init(I2jHealthMonSampler *self);
/*   :372 (ea 0x47b014) print the newest sample */
void I2jHealthMon_Print(I2jHealthMon *self);
/*   :377 (ea 0x47b030) one-line variant */
void I2jHealthMon_PrintOneLine(I2jHealthMon *self);
/*   :400 (ea 0x47b128) evaluate the health rules (mask above) */
int I2jHealthMon_Check(I2jHealthMon *self);
/*   :468 (ea 0x47b458) the 1 Hz worker thread (never returns) */
DWORD WINAPI I2jHealthMon_TimerThread(LPVOID lpParam);

#endif /* I2JHEALTHMON_H_INCLUDED */
