#ifndef I2J_RECON_TWCTSCCCHECKER_H
#define I2J_RECON_TWCTSCCCHECKER_H

/* ===========================================================================
 * TwcTsCcChecker.h -- reconstructed interface of ../I2jGstLib/TwcTsCcChecker.c
 *
 * Per-PID MPEG-2 TS continuity-counter statistics (8192 PIDs).  DWARF type
 * reconstructed from .debug_info (original header ../I2jGstLib/TwcTsCcChecker.h
 * was not recovered); member offsets are marked +off where non-obvious.
 * ===========================================================================*/

#include <glib.h>

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
void TwcTsCcChecker_Check(TwcTsCcChecker * self, int pid, unsigned char * p);  /* ../I2jGstLib/TwcTsCcChecker.h:22 */
void TwcTsCcChecker_Init(TwcTsCcChecker * self);  /* ../I2jGstLib/TwcTsCcChecker.c:11 ea=0x43e524 */
void TwcTsCcChecker_Print(TwcTsCcChecker * self);  /* ../I2jGstLib/TwcTsCcChecker.c:21 ea=0x43e54c */
void TwcTsCcChecker_Reset(TwcTsCcChecker * self, int rstErrs, int rstCnts);  /* ../I2jGstLib/TwcTsCcChecker.c:37 ea=0x43e59c */

#endif /* I2J_RECON_TWCTSCCCHECKER_H */
