/* TwcSys.h -- TwcSys registration hooks (shared-memory client + pipeline)
 * TwcSys.c exposes three registration hooks used by the I2jPipeline host to bind
 * the shared-memory Viz client (TwcVizGst, the TSII host-card link) and the
 * pipeline object into the library-visible globals of the TwcShm library.
 *
 * Objects (file statics, see src/TwcSys.c):
 *   * pipeline    -- the running I2JPipeline (set once by main() at startup)
 *   * vizGstClient -- TwcVizGstClient, the shm client carrying the two timestamp
 *                     words (system + Viz) used for VITC/PTS alignment
 *
 * TwcSys_GetVitcPts() reads the pair of TwcVizGstTimestamp words out of the shm
 * area, optionally under the client's TwcShmMutex.
 *
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jPipeline/TwcSys.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <TwcVizGst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */


/* ---- public API (DWARF decl lines in comments) ---- */

extern int TwcSys_GetVitcPts(TwcVizGstTimestamp * sysTs, TwcVizGstTimestamp * vizTs, gboolean do_locking);  /* ../I2jPipeline/TwcSys.c:16 */
extern void TwcSys_RegisterPipeline(unsigned char * pl);  /* ../I2jPipeline/TwcSys.c:45 */
extern void TwcSys_RegisterTwcVizGstClient(TwcVizGstClient * vgc_);  /* ../I2jPipeline/TwcSys.c:51 */
/* Defined in ../I2jPipeline/I2JPipeline.c (:303/:313), declared here per the
 * DWARF declaration DIEs (../I2jGstLib/TwcSys.h:32/:35; :35 has no prototype). */
extern void TwcSys_RegisterThread(const char * name, int id);  /* ../I2jGstLib/TwcSys.h:32 */
extern void TwcSys_RemoveDeadThreads();  /* ../I2jGstLib/TwcSys.h:35 (unprototyped in the original) */
