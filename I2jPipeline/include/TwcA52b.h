#ifndef I2J_RECON_TWCA52B_H
#define I2J_RECON_TWCA52B_H

/* ===========================================================================
 * TwcA52b.h -- reconstructed interface of ../I2jGstLib/TwcA52b.c
 *
 * Dolby AC-3 (A/52 Annex E) E-BSI record + parser/dump/compare.  The struct
 * and typedef are the DWARF originals (../I2jGstLib/TwcA52b.h:23/85; the
 * header itself was not recovered).  Bitfield widths follow the A/52 BSI
 * syntax (values marked 'bitfield' pack several fields per byte; +off is the
 * DWARF byte offset of that pack).
 * ===========================================================================*/

#include <glib.h>

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
void TwcA52b_DumpMeta(TwcA52b_bsi_t * meta);  /* ../I2jGstLib/TwcA52b.c:219 ea=0x43a50c */
int TwcA52b_IsSame(TwcA52b_bsi_t * bsil, TwcA52b_bsi_t * bsir);  /* ../I2jGstLib/TwcA52b.c:211 ea=0x43a4e0 */
int TwcA52b_ParseBsi(unsigned char * p, TwcA52b_bsi_t * bsi, int include_volatile);  /* ../I2jGstLib/TwcA52b.c:89 ea=0x4399c4 */
unsigned int _getbits(_bitstate_t * p, int n);  /* ../I2jGstLib/TwcA52b.c:66 */

#endif /* I2J_RECON_TWCA52B_H */
