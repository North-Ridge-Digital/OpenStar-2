/* TwcOutMgr.h -- reconstructed from DWARF (original: ../I2jGstLib/TwcOutMgr.h,
 * decl lines 26..52 and the vtable member list at :52).
 *
 * Purpose: abstract base class ("TwcOutMgr", a plain GObject subclass) for
 * output managers.  An output manager owns a GstBin branch that carries one
 * broadcast output (video / audio / DPI / emergency audio) and is driven by
 * I2JPipeline's output plumbing (TwcHdSdOutMgr, TwcCirrusOutMgr,
 * TwcEncoderOutMgr, TwcLocalOutMgr, TwcMultiOutMgr, TwcNullOutMgr,
 * TwcTsToUdp, ...).  The class vtable is the module's contract: pad naming,
 * per-pad-id GstPad access, and fan-out of the shared CC queue (TwcCcQueue),
 * A52 metadata queue (TwcA52MetaQueue), Nielsen control and discard mode.
 *
 * Pad-id contract (TWC_OUT_MGR_PAD_ID_*): every output manager exposes up to
 * four logical tee points -- video, main audio, DPI (ATSC/SCTE-35 triggers)
 * and emergency audio.  twc_out_mgr_get_pad_name() maps ids to the canonical
 * tee pad names used in pipeline dumps.
 *
 * Binary traceability: I2JPipeline.exe, CU ../I2jGstLib/TwcOutMgr.c (20
 * functions at 0x00405cfc..0x00405f23).  GObject type "TwcOutMgr" registered
 * against parent GType 80 (GObject); class size 100, instance size 16.
 */
#ifndef TWC_OUT_MGR_H
#define TWC_OUT_MGR_H

#include <glib.h>
#include <gst/gst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif



/* Logical output tee points (original TwcOutMgr.h:32). */


/* Virtual-method contract (original TwcOutMgr.h:52, size 100).
 * vfunc offsets in the class struct are 68/72/76/80/84/88/92/96 bytes
 * (slots 17..24 in dword units) -- exactly where the class_init code in
 * src/TwcOutMgr.c stores the base implementations. */

/* --- public wrappers (all are thin vtable dispatchers) ------------------- */
gboolean        twc_out_mgr_uses_pad_id(TwcOutMgr *self, TwcOutMgrPadId padId);
GstPad *        twc_out_mgr_get_pad(TwcOutMgr *self, TwcOutMgrPadId padId);
gboolean        twc_out_mgr_open(TwcOutMgr *self, GstBin *bin);
void            twc_out_mgr_set_ccq(TwcOutMgr *self, TwcCcQueue *masterCcq);
void            twc_out_mgr_set_a52q(TwcOutMgr *self, TwcA52MetaQueue *masterA52q);
void            twc_out_mgr_nielsen_config(TwcOutMgr *self, int nielsenOpt,
                                           const gchar *sid);
void            twc_out_mgr_nielsen_switch(TwcOutMgr *self, const gchar *sid,
                                           gint64 pts);
void            twc_out_mgr_discard(TwcOutMgr *self, gboolean discard);

/* pad-name table accessor (pure; also used by TwcHdSdOutMgr to name tees) */
const gchar *   twc_out_mgr_get_pad_name(TwcOutMgr *self, TwcOutMgrPadId padId);

GType           twc_out_mgr_get_type(void);
TwcOutMgr *     twc_out_mgr_new(void);

#ifdef __cplusplus
}
#endif
#endif /* TWC_OUT_MGR_H */
