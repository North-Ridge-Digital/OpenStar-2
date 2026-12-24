/* ===========================================================================
 * TwcLeakCheck.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *                   I2JPipeline.exe; original source
 *                   ../I2jGstLib/TwcLeakCheck.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * Debug memory-leak tracker: replaces the GLib GMemVTable (malloc/realloc/
 * free) with logging wrappers that record every live allocation (address,
 * size, allocating stack address, second-granularity timestamp) in a caller-
 * supplied entry table.  A telnet/console "dump" command
 * (TwcLeakCheck_Dump "<start_ts> <end_ts> <trap_sp> <trap_mask> <trap_size>")
 * prints the counters and old allocations, and can arm a targeted
 * __debugbreak trap on future allocations matching (stack XOR mask, size).
 * Tracking is delayed `delay_secs` seconds after start (TwcLeakCheck_OneHz
 * driven from the 1 Hz timer) so startup churn is ignored.
 *
 * Key data structures
 * -------------------
 * TwcLeakCheckEntry -- one live allocation record.
 * TwcLeakCheck      -- the tracker state (lock, entry table, counters, trap).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcLeakCheck.c (6 exported functions; 3 static
 *          helpers inlined away at build time, restored in the .c)
 * Struct/prototype provenance comments below are DWARF decl_file:decl_line.
 * =========================================================================== */
#ifndef TWCLEAKCHECK_H_INCLUDED
#define TWCLEAKCHECK_H_INCLUDED

#include <glib.h>
#include "TwcShmIpc.h"    /* TwcLocalMutex (../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* ../I2jGstLib/TwcLeakCheck.h:10 .. :16 */

/* ../I2jGstLib/TwcLeakCheck.h:21 .. :38 */

/* ../I2jGstLib/TwcLeakCheck.c:293  (ea 0x4117f4) -- CU-only decl in DWARF
 * (not in TwcLeakCheck.h).  Installs the tracking GMemVTable. */
void TwcLeakCheck_Init(TwcLeakCheckEntry *entrys, int max_ents, int delay_secs);
/* ../I2jGstLib/TwcLeakCheck.c:331  (ea 0x411898) -- 1 Hz tick; enables
 * tracking once delay_secs elapsed. */
void TwcLeakCheck_OneHz(void);
/* ../I2jGstLib/TwcLeakCheck.c:431  (ea 0x4118cc) -- debug-command handler:
 * dump counters/old allocations and optionally arm the trap. */
void TwcLeakCheck_Dump(char *prms);
/* Tracking allocator wrappers installed via g_mem_set_vtable()
 * (defs ../I2jGstLib/TwcLeakCheck.c:105/:146/:188, ea 0x411710/0x4114d8/
 * 0x411560). */
gpointer TwcLeakCheck_Malloc(gsize n_bytes);
void TwcLeakCheck_Free(gpointer mem);
gpointer TwcLeakCheck_Realloc(gpointer mem, gsize n_bytes);

#endif /* TWCLEAKCHECK_H_INCLUDED */
