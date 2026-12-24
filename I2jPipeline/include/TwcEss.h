/* TwcEss.h -- TwcEss base class (elementary-stream output slots)
 * TwcEss is the TWC GObject base class (GType "TwcEss", derived from G_TYPE_OBJECT
 * via G_DEFINE_TYPE-style registration) that models one *elementary stream output*
 * inside the encoder path: it owns named output slots (TwcEssPadId: ENC0..DPI,
 * see enum TwcEssPadId in TwcEss.h) and knows how to link a source pad to a slot
 * for a given (pgm, pid), report per-PID bitrates (bps) to the downstream TS mux,
 * attach the master closed-caption queue (TwcCcQueue) and discard output.
 *
 * class_init installs the default (debug-stub) virtual methods into
 * TwcEssClass vtable slots (offsets in dwords from the class struct):
 *     +17 link_pad   +18 set_bps   +19 get_pad   +20 set_ccq   +21 open
 *     +22 discard
 * Subclasses (TwcBarAvBin and friends) override them; the *_NN suffixes in the
 * raw function names (get_pad_6, set_ccq_5, ...) are IDA's per-CU disambiguation
 * of the static _get_pad/_set_ccq/... helpers -- the DWARF names are the
 * underscore-prefixed ones used here.
 *
 * The twc_ess_*() public wrappers are one-instruction tail dispatchers: they jump
 * through the instance's class vtable slot with the arguments passing through
 * untouched (this is why Hex-Rays prints them argument-less).
 *
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jGstLib/TwcEss.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <gst/gst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */










/* ---- public API (DWARF decl lines in comments) ---- */

extern void twc_ess_discard(TwcEss * self, gboolean discard);  /* ../I2jGstLib/TwcEss.c:65 */
extern GstPad * twc_ess_get_pad(TwcEss * self, TwcEssPadId padId, int pgm, int pid);  /* ../I2jGstLib/TwcEss.c:49 */
extern const gchar * twc_ess_get_pad_name(TwcEss * self, TwcEssPadId padId);  /* ../I2jGstLib/TwcEss.c:73 */
extern GType twc_ess_get_type(void);  /* ../I2jGstLib/TwcEss.c:8 */
extern gboolean twc_ess_link_pad(TwcEss * self, TwcEssPadId padId, GstPad * srcPad, int pgm, int pid);  /* ../I2jGstLib/TwcEss.c:33 */
extern TwcEss * twc_ess_new(void);  /* ../I2jGstLib/TwcEss.c:15 */
extern gboolean twc_ess_open(TwcEss * self, GstBin * bin);  /* ../I2jGstLib/TwcEss.c:25 */
extern gboolean twc_ess_set_bps(TwcEss * self, int pid, int bps);  /* ../I2jGstLib/TwcEss.c:41 */
extern void twc_ess_set_ccq(TwcEss * self, TwcCcQueue * masterCcq);  /* ../I2jGstLib/TwcEss.c:57 */

/* File-static in the original build (defined in TwcEss.c, not exported):
 *   _discard, _get_pad, _link_pad, _set_bps, _set_ccq, twc_ess_class_intern_init, twc_ess_init
 */
