/* ===========================================================================
 * TwcSys.c -- pipeline-wide registration hooks for the TwcShm/Viz shared-memory client (I2JR_libtsii/TwcShm)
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
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jPipeline/TwcSys.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/TwcSys.c
 * ========================================================================= */

#include <glib.h>
#include <TwcVizGst.h>
#include "TwcSys.h"

/* ---- file-scope objects (DWARF DW_TAG_variable) ---- */

static I2JPipeline * pipeline;  /* DWARF None:10  */
static TwcVizGstClient * vizGstClient;  /* DWARF None:11  */

/* ===========================================================================
 * FUNCTION : TwcSys_GetVitcPts
 * ADDRESS  : 0x0047b598 .. 0x0047b630   (IDA ea 0x47b598)
 * SOURCE   : ../I2jPipeline/TwcSys.c:16   (CU ../I2jPipeline/TwcSys.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1f3d30
 * STATUS   : ok (hexrays)
 * SUMMARY  : copy the shm timestamp[0]=system / timestamp[1]=Viz pair out of the Viz shm area (optionally locked); -1 if no client is registered
 * ========================================================================= */
int TwcSys_GetVitcPts(TwcVizGstTimestamp * sysTs, TwcVizGstTimestamp * vizTs, gboolean do_locking)
{
  if ( vizGstClient == NULL )
    return -1;
  if ( do_locking != 0 )
    TwcShmMutex_Lock(&vizGstClient->shmMutex, -1);
  if ( sysTs != NULL )
    *sysTs = vizGstClient->shm->timestamp[0];
  if ( vizTs != NULL )
    *vizTs = vizGstClient->shm->timestamp[1];
  if ( do_locking != 0 )
    TwcShmMutex_Unlock(&vizGstClient->shmMutex);
  return 0;
}

/* ===========================================================================
 * FUNCTION : TwcSys_RegisterPipeline
 * ADDRESS  : 0x0047b630 .. 0x0047b63a   (IDA ea 0x47b630)
 * SOURCE   : ../I2jPipeline/TwcSys.c:45   (CU ../I2jPipeline/TwcSys.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1f3db2
 * STATUS   : ok (hexrays)
 * SUMMARY  : store the I2JPipeline pointer in the file static 'pipeline' (called from main())
 * ========================================================================= */
void TwcSys_RegisterPipeline(unsigned char * pl)
{
  /* param type is guint8 * in DWARF (opaque handle); the body casts to I2JPipeline * [type from DWARF struct I2JPipeline_s] */
  pipeline = (I2JPipeline *)pl;
}

/* ===========================================================================
 * FUNCTION : TwcSys_RegisterTwcVizGstClient
 * ADDRESS  : 0x0047b63c .. 0x0047b646   (IDA ea 0x47b63c)
 * SOURCE   : ../I2jPipeline/TwcSys.c:51   (CU ../I2jPipeline/TwcSys.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1f3ded
 * STATUS   : ok (hexrays)
 * SUMMARY  : store the TwcVizGstClient pointer in the file static 'vizGstClient'
 * ========================================================================= */
void TwcSys_RegisterTwcVizGstClient(TwcVizGstClient * vgc_)
{
  vizGstClient = vgc_;
}

