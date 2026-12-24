#ifndef I2J_RECON_TWCNULLOUTMGR_H
#define I2J_RECON_TWCNULLOUTMGR_H

/* ===========================================================================
 * TwcNullOutMgr.h -- reconstructed interface of ../I2jGstLib/TwcNullOutMgr.c
 *
 * The discard backend of the TwcOutMgr family (see TwcOutMgr.h): builds
 * queue->fakesink chains per output path so mux/encode paths run unchanged
 * while the data is dropped.  Types reconstructed from .debug_info
 * (original header ../I2jGstLib/TwcNullOutMgr.h not recovered; +off = offset).
 * ===========================================================================*/

#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>
#include "TwcOutMgr.h"

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
gboolean _open_audio(TwcNullOutMgr * self, int ix, GstBin * bin);  /* ../I2jGstLib/TwcNullOutMgr.c:38 ea=0x44759c */
void twc_null_out_mgr_class_init(TwcNullOutMgrClass * klass);  /* ../I2jGstLib/TwcNullOutMgr.c:223 */
void twc_null_out_mgr_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcNullOutMgr.c:6 ea=0x44755c */
GType twc_null_out_mgr_get_type(void);  /* ../I2jGstLib/TwcNullOutMgr.c:6 ea=0x447c64 */
void twc_null_out_mgr_init(TwcNullOutMgr * self);  /* ../I2jGstLib/TwcNullOutMgr.c:236 ea=0x447548 */
TwcNullOutMgr * twc_null_out_mgr_new(void);  /* ../I2jGstLib/TwcNullOutMgr.c:13 ea=0x447cf0 */

#endif /* I2J_RECON_TWCNULLOUTMGR_H */
