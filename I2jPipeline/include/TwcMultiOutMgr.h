/* TwcMultiOutMgr.h -- TwcMultiOutMgr composite output manager
 * TwcMultiOutMgr is a TwcOutMgr subclass (GType "TwcMultiOutMgr") that groups N
 * child TwcOutMgr instances (twc_multi_out_mgr_attach_output_mgr, max 8) and
 * presents them as ONE output manager upstream: each requested output slot
 * (TwcOutMgrPadId) is answered by
 *
 *   * exactly one child interested in the slot  -> delegate straight to the child
 *   * several children interested in the slot   -> insert a GStreamer "tee"
 *     element named "mom_%s_%d" (pad base name, instance serial) into the
 *     pipeline bin, hand the tee's sink as the slot pad and link one request pad
 *     ("src_%u") per interested child
 *   * no child interested                        -> NULL pad
 *
 * Operations (open/set_ccq/set_a52q/discard) broadcast to every child
 * (twc_out_mgr_* on each children[i]); uses_pad_id is the OR over the children.
 *
 * Key fields (DWARF struct TwcMultiOutMgr_s, see include/TwcMultiOutMgr.h):
 * children[8] at +68, num_children at +100, bin at +12; per-slot caches for
 * 'got' flag / tee / pad follow the TwcOutMgr base. The raw bodies access these
 * via the i386 decompiler's slot-idiom (*((_DWORD *)&v2[1].base.ref_count +
 * padId)) -- offsets in the DWARF struct match (see include_raw/hd/types_twc.h).
 *
 * File statics: n_moms_16179 is the instance serial counter assigned in
 * twc_multi_out_mgr_init (self->inst).
 *
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jGstLib/TwcMultiOutMgr.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <gst/gst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */





/* ---- public API (DWARF decl lines in comments) ---- */

extern gboolean twc_multi_out_mgr_attach_output_mgr(TwcMultiOutMgr * self, TwcOutMgr * out_mgr);  /* ../I2jGstLib/TwcMultiOutMgr.c:25 */
extern GType twc_multi_out_mgr_get_type(void);  /* ../I2jGstLib/TwcMultiOutMgr.c:8 */
extern TwcMultiOutMgr * twc_multi_out_mgr_new(void);  /* ../I2jGstLib/TwcMultiOutMgr.c:15 */

/* File-static in the original build (defined in TwcMultiOutMgr.c, not exported):
 *   _discard, _get_pad, _open, _set_a52q, _set_ccq, _uses_pad_id, twc_multi_out_mgr_class_intern_init, twc_multi_out_mgr_init
 */
