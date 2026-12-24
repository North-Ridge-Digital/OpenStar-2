/* TwcTsPgmMgr.h - types for the TwcTsPgmMgr (transport-stream program
 * manager) CU, ../I2jGstLib/TwcTsPgmMgr.c.  DWARF-derived from
 * I2JPipeline.exe (see src/TwcTsPgmMgr.c header for provenance). */
#ifndef TWCTSPGMGR_H
#define TWCTSPGMGR_H

#include <glib.h>
#include <gst/gst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */


/* DWARF: ../I2jGstLib/TwcTsPgmMgr.h:34 (size 20) - static per-program config
 * (I2JPipeline.pgm_mgr_pgm_prms[4]). */

/* DWARF: ../I2jGstLib/TwcTsPgmMgr.h:46 (size 64) - per-program runtime. */

/* DWARF: ../I2jGstLib/TwcTsPgmMgr.h:73 (size 4) / :81 (size 16) */

/* DWARF: ../I2jGstLib/TwcTsPgmMgr.h:105 (size 160) */

/* DWARF: ../I2jGstLib/TwcTsPgmMgr.h:155 (size 72) */

/* DWARF enums (types_enums.h:758/:765/:771) */

/* ---- prototypes: DWARF declaration DIEs, decl_file ../I2jGstLib/TwcTsPgmMgr.h ---- */
TwcTsPgmMgr    *twc_ts_pgm_mgr_new(void);                                    /* :175 (unprototyped "()" in the original) */
gboolean        twc_ts_pgm_mgr_open(TwcTsPgmMgr *self);                      /* :190 */
void            twc_ts_pgm_mgr_OneHz(TwcTsPgmMgr *self);                     /* :193 */
TwcTsPgmMgrPgm *twc_ts_pgm_mgr_get_prog_by_index(TwcTsPgmMgr *self, int ix); /* :196 */
TwcTsPgmMgrPgm *twc_ts_pgm_mgr_get_prog_by_key(TwcTsPgmMgr *self, int pgmKey); /* :199 */
TwcTsPgmMgrPgm *twc_ts_pgm_mgr_get_prog_cur(TwcTsPgmMgr *self);              /* :202 */
TwcTsPgmMgrRc   twc_ts_pgm_mgr_switch_pgm(TwcTsPgmMgr *self, TwcTsPgmMgrPgm *pgm, gint64 switchTime); /* :205 */
void            twc_ts_pgm_mgr_dump(TwcTsPgmMgr *self, int opts);            /* :208 */

#endif /* TWCTSPGMGR_H */
