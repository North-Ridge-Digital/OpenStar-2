/* ===========================================================================
 * TwcCcQueue.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *                 I2JPipeline.exe; original source
 *                 ../I2jGstLib/TwcCcQueue.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * Timestamped ring of VBI (vertical blanking interval -- closed caption /
 * teletext / XDS) records shared between producers and consumers of the
 * broadcast pipeline.  Producers ("sources": the broadcast decoder leg as
 * master, window/graphics legs with PTS windows as slaves) append
 * (PTS, VBIData_t) entries; consumers (caption insertion paths) look up the
 * VBI record that belongs to a given output PTS within a +/-frame window.
 *
 * Key data structures
 * -------------------
 * TwcCcQueue         -- the ring (ents[numEnts] of 128-byte entries,
 *                       nextAdd write cursor, nextPts lookahead, GMutex,
 *                       mainSrc + winSrcs source lists).
 * TwcCcQueueEntry    -- one record: PTS + VBIData_t (120 bytes).
 * TwcCcQueueSrc      -- producer registration with an optional PTS window
 *                       [start_ts, stop_ts) and a base_ts PTS anchor used to
 *                       remap a window leg's PTS onto the master timeline.
 * TwcCcQueueConsumer -- consumer cursor: lastIx/lastPts plus a 5-entry
 *                       "recently returned" exclusion list (TSM variant).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcCcQueue.c (10 exported functions; the ring-append
 *          helper TwcCcQueue_AddVbi at .c:190 was inlined at both call sites
 *          and is restored in the .c)
 * Struct/prototype provenance comments below are DWARF decl_file:decl_line.
 * =========================================================================== */
#ifndef TWCCCQUEUE_H_INCLUDED
#define TWCCCQUEUE_H_INCLUDED

#include <glib.h>
#include "TwcMpeg.h"   /* VBIData_t (../I2jGstLib/TwcMpeg.h:25..33) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */


/* ../I2jGstLib/TwcCcQueue.h:21 -- one ring record (size 128). */

/* ../I2jGstLib/TwcCcQueue.h:26 .. :40 */

/* ../I2jGstLib/TwcCcQueue.h:56 */

/* ../I2jGstLib/TwcCcQueue.h:80 .. :89 */

/* ../I2jGstLib/TwcCcQueue.h:40  (def ../I2jGstLib/TwcCcQueue.c:30, ea 0x411f54) */
void TwcCcQueueSrc_Init(TwcCcQueueSrc *self, TwcCcQueue *ccq, gboolean is_master);
/* ../I2jGstLib/TwcCcQueue.h:43  (def ../I2jGstLib/TwcCcQueue.c:40, ea 0x411f70) */
void TwcCcQueueSrc_Activate(TwcCcQueueSrc *self);
/* ../I2jGstLib/TwcCcQueue.h:46  (def ../I2jGstLib/TwcCcQueue.c:63, ea 0x411fb8) */
void TwcCcQueueSrc_Deactivate(TwcCcQueueSrc *self);
/* ../I2jGstLib/TwcCcQueue.h:49  (def ../I2jGstLib/TwcCcQueue.c:100, ea 0x412020)
 * Append one VBI record: the master records at `pts' when no window source
 * covers it; a window source records at the window-remapped PTS
 * start_ts + (pts - base_ts) when inside its window. */
void TwcCcQueueSrc_AddVbi(TwcCcQueueSrc *self, long long int pts,
                          VBIData_t *vbiData);
/* ../I2jGstLib/TwcCcQueue.h:70  (def ../I2jGstLib/TwcCcQueue.c:143, ea 0x412194) */
void TwcCcQueue_Init(TwcCcQueue *self, int numEnts);
/* CU-only decl in DWARF (def ../I2jGstLib/TwcCcQueue.c:164, ea 0x4121fc). */
void TwcCcQueue_Destroy(TwcCcQueue *self);
/* CU-only decl in DWARF (def ../I2jGstLib/TwcCcQueue.c:176, ea 0x412220) --
 * prints each entry PTS in ms ("%d\n" per entry). */
void TwcCcQueue_Dump(TwcCcQueue *self);
/* ../I2jGstLib/TwcCcQueue.h:92  (def ../I2jGstLib/TwcCcQueue.c:212, ea 0x41227c) */
void TwcCcQueueConsumer_Init(TwcCcQueueConsumer *self, TwcCcQueue *master);
/* ../I2jGstLib/TwcCcQueue.h:95  (def ../I2jGstLib/TwcCcQueue.c:221, ea 0x412294)
 * Find the best VBI record for `pts': records strictly after lastPts whose
 * PTS lies in (pts, pts + 2 frames] (closest first; within 1 frame is an
 * immediate hit). */
VBIData_t *TwcCcQueueConsumer_FindVbi(TwcCcQueueConsumer *self,
                                      long long int pts);
/* ../I2jGstLib/TwcCcQueue.h:98  (def ../I2jGstLib/TwcCcQueue.c:303, ea 0x4123ec)
 * As FindVbi but for the TSM path: no lastPts monotonicity check, a 1.5-frame
 * accept window, and the 5 most recently returned slots are skipped
 * (re-delivery suppression). */
VBIData_t *TwcCcQueueConsumer_FindVbiTsm(TwcCcQueueConsumer *self,
                                         long long int pts);

#endif /* TWCCCQUEUE_H_INCLUDED */
