/* ===========================================================================
 * TwcEss.c -- TwcEss GObject base class: elementary-stream output slot API (vtable: link_pad/get_pad/set_bps/set_ccq/discard/open)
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
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jGstLib/TwcEss.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/TwcEss.c
 * ========================================================================= */

#include <glib.h>
#include <gst/gst.h>
#include "TwcEss.h"

/* ---- file-scope objects (DWARF DW_TAG_variable) ---- */

static volatile gsize g_define_type_id__volatile;  /* DWARF None:8 originally function-scope; one shared object, hoisted */
static gpointer twc_ess_parent_class;  /* DWARF None:8  */


/* ---- file-static functions (forward declarations) ---- */

static void _discard(TwcEss * self, gboolean discard);  /* ../I2jGstLib/TwcEss.c:128 */
static GstPad * _get_pad(TwcEss * self, TwcEssPadId padId, int pgm, int pid);  /* ../I2jGstLib/TwcEss.c:111 */
static gboolean _link_pad(TwcEss * self, TwcEssPadId padId, GstPad * srcPad, int pgm, int pid);  /* ../I2jGstLib/TwcEss.c:94 */
static gboolean _set_bps(TwcEss * self, int pid, int bps);  /* ../I2jGstLib/TwcEss.c:103 */
static void _set_ccq(TwcEss * self, TwcCcQueue * masterCcq);  /* ../I2jGstLib/TwcEss.c:120 */
static void twc_ess_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcEss.c:8 */
static void twc_ess_init(TwcEss * self);  /* ../I2jGstLib/TwcEss.c:152 */

/* ===========================================================================
 * FUNCTION : _set_bps
 * ADDRESS  : 0x004491dc .. 0x004491e2   (IDA ea 0x4491dc)
 * SOURCE   : ../I2jGstLib/TwcEss.c:103   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125818
 * STATUS   : ok (hexrays)
 * SUMMARY  : base vfunc set_bps: accept and ignore (returns TRUE)
 * ========================================================================= */
static gboolean _set_bps(TwcEss * self, int pid, int bps)
{
  return 1;
}

/* ===========================================================================
 * FUNCTION : twc_ess_init
 * ADDRESS  : 0x004491e4 .. 0x004491e5   (IDA ea 0x4491e4)
 * SOURCE   : ../I2jGstLib/TwcEss.c:152   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125864
 * STATUS   : ok (hexrays)
 * SUMMARY  : instance init: no fields (all state lives in subclasses)
 * ========================================================================= */
static void twc_ess_init(TwcEss * self)
{
  ;
}

/* ===========================================================================
 * FUNCTION : twc_ess_class_intern_init
 * ADDRESS  : 0x004491e8 .. 0x00449235   (IDA ea 0x4491e8)
 * SOURCE   : ../I2jGstLib/TwcEss.c:8   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1258df
 * STATUS   : ok (hexrays)
 * SUMMARY  : GClassInitFunc: cache parent class and fill the TwcEssClass vtable slots with the static default vfuncs
 * ========================================================================= */
static void twc_ess_class_intern_init(gpointer klass)
{
  twc_ess_parent_class = (gpointer)g_type_class_peek_parent(klass);
  g_type_check_class_cast(klass, 80);
  *((guint32 *)klass + 17) = _link_pad;
  *((guint32 *)klass + 19) = _get_pad;
  *((guint32 *)klass + 20) = _set_ccq;
  *((guint32 *)klass + 22) = _discard;
  *((guint32 *)klass + 18) = _set_bps;
}

/* ===========================================================================
 * FUNCTION : _discard
 * ADDRESS  : 0x00449238 .. 0x00449245   (IDA ea 0x449238)
 * SOURCE   : ../I2jGstLib/TwcEss.c:128   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125974
 * STATUS   : ok (hexrays)
 * SUMMARY  : base vfunc discard: warn 'Ess(base class) discard called'
 * ========================================================================= */
static void _discard(TwcEss * self, gboolean discard)
{
  g_printerr("Ess(base class) discard called\n");
}

/* ===========================================================================
 * FUNCTION : _set_ccq
 * ADDRESS  : 0x00449248 .. 0x00449255   (IDA ea 0x449248)
 * SOURCE   : ../I2jGstLib/TwcEss.c:120   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1259c3
 * STATUS   : ok (hexrays)
 * SUMMARY  : base vfunc set_ccq: warn 'Ess(base class) set_ccq called'
 * ========================================================================= */
static void _set_ccq(TwcEss * self, TwcCcQueue * masterCcq)
{
  g_printerr("Ess(base class) set_ccq called\n");
}

/* ===========================================================================
 * FUNCTION : _get_pad
 * ADDRESS  : 0x00449258 .. 0x0044926d   (IDA ea 0x449258)
 * SOURCE   : ../I2jGstLib/TwcEss.c:111   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125a12
 * STATUS   : ok (hexrays)
 * SUMMARY  : base vfunc get_pad: warn and return NULL
 * ========================================================================= */
static GstPad * _get_pad(TwcEss * self, TwcEssPadId padId, int pgm, int pid)
{
  g_printerr("Ess(base class) get_pad called\n");
  return NULL;
}

/* ===========================================================================
 * FUNCTION : _link_pad
 * ADDRESS  : 0x00449270 .. 0x00449285   (IDA ea 0x449270)
 * SOURCE   : ../I2jGstLib/TwcEss.c:94   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125a81
 * STATUS   : ok (hexrays)
 * SUMMARY  : base vfunc link_pad: warn and return FALSE
 * ========================================================================= */
static gboolean _link_pad(TwcEss * self, TwcEssPadId padId, GstPad * srcPad, int pgm, int pid)
{
  g_printerr("Ess(base class) link_pad called\n");
  return 0;
}

/* ===========================================================================
 * FUNCTION : twc_ess_get_type
 * ADDRESS  : 0x00449288 .. 0x0044930a   (IDA ea 0x449288)
 * SOURCE   : ../I2jGstLib/TwcEss.c:8   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125b65
 * STATUS   : ok (hexrays)
 * SUMMARY  : G_DEFINE_TYPE-style lazy GType registration of "TwcEss"
 * ========================================================================= */
GType twc_ess_get_type(void)
{
  int v1;
  int v2;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v1 = g_intern_static_string("TwcEss");
    v2 = g_type_register_static_simple(80, v1, 92, twc_ess_class_intern_init, 16, twc_ess_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v2);
  }
  return g_define_type_id__volatile;
}

/* ===========================================================================
 * FUNCTION : twc_ess_new
 * ADDRESS  : 0x0044930c .. 0x0044939e   (IDA ea 0x44930c)
 * SOURCE   : ../I2jGstLib/TwcEss.c:15   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125c42
 * STATUS   : ok (hexrays)
 * SUMMARY  : g_object_new(TWC_TYPE_ESS) constructor
 * ========================================================================= */
TwcEss * twc_ess_new(void)
{
  int v1;
  int v2;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v1 = g_intern_static_string("TwcEss");
    v2 = g_type_register_static_simple(80, v1, 92, twc_ess_class_intern_init, 16, twc_ess_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v2);
  }
  return g_object_new(g_define_type_id__volatile, 0);
}

/* ===========================================================================
 * FUNCTION : twc_ess_open
 * ADDRESS  : 0x004493a0 .. 0x004493ab   (IDA ea 0x4493a0)
 * SOURCE   : ../I2jGstLib/TwcEss.c:25   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125d67
 * STATUS   : ok (hexrays)
 * SUMMARY  : tail-dispatch to TwcEssClass vfunc open (slot +21)
 * ========================================================================= */
gboolean twc_ess_open(TwcEss * self, GstBin * bin)
{
  /* [INFERRED] tail call through the vtable slot -- arguments (self, bin) pass through as at the call site; Hex-Rays prints the thunk argument-less because the compiler emitted a jmp */
  return ((gboolean (*)(void))self->base.g_type_instance.g_class[21].g_type)();
}

/* ===========================================================================
 * FUNCTION : twc_ess_link_pad
 * ADDRESS  : 0x004493ac .. 0x004493b7   (IDA ea 0x4493ac)
 * SOURCE   : ../I2jGstLib/TwcEss.c:33   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125dc1
 * STATUS   : ok (hexrays)
 * SUMMARY  : tail-dispatch to vfunc link_pad (slot +17)
 * ========================================================================= */
gboolean twc_ess_link_pad(TwcEss * self, TwcEssPadId padId, GstPad * srcPad, int pgm, int pid)
{
  return ((gboolean (*)(void))self->base.g_type_instance.g_class[17].g_type)();
}

/* ===========================================================================
 * FUNCTION : twc_ess_set_bps
 * ADDRESS  : 0x004493b8 .. 0x004493c3   (IDA ea 0x4493b8)
 * SOURCE   : ../I2jGstLib/TwcEss.c:41   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125e64
 * STATUS   : ok (hexrays)
 * SUMMARY  : tail-dispatch to vfunc set_bps (slot +18)
 * ========================================================================= */
gboolean twc_ess_set_bps(TwcEss * self, int pid, int bps)
{
  return ((gboolean (*)(void))self->base.g_type_instance.g_class[18].g_type)();
}

/* ===========================================================================
 * FUNCTION : twc_ess_get_pad
 * ADDRESS  : 0x004493c4 .. 0x004493cf   (IDA ea 0x4493c4)
 * SOURCE   : ../I2jGstLib/TwcEss.c:49   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125ed7
 * STATUS   : ok (hexrays)
 * SUMMARY  : tail-dispatch to vfunc get_pad (slot +19)
 * ========================================================================= */
GstPad * twc_ess_get_pad(TwcEss * self, TwcEssPadId padId, int pgm, int pid)
{
  return ((GstPad *(*)(void))self->base.g_type_instance.g_class[19].g_type)();
}

/* ===========================================================================
 * FUNCTION : twc_ess_set_ccq
 * ADDRESS  : 0x004493d0 .. 0x004493db   (IDA ea 0x4493d0)
 * SOURCE   : ../I2jGstLib/TwcEss.c:57   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125f60
 * STATUS   : ok (hexrays)
 * SUMMARY  : tail-dispatch to vfunc set_ccq (slot +20)
 * ========================================================================= */
void twc_ess_set_ccq(TwcEss * self, TwcCcQueue * masterCcq)
{
  ((void (*)(void))self->base.g_type_instance.g_class[20].g_type)();
}

/* ===========================================================================
 * FUNCTION : twc_ess_discard
 * ADDRESS  : 0x004493dc .. 0x004493e7   (IDA ea 0x4493dc)
 * SOURCE   : ../I2jGstLib/TwcEss.c:65   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x125fb9
 * STATUS   : ok (hexrays)
 * SUMMARY  : tail-dispatch to vfunc discard (slot +22)
 * ========================================================================= */
void twc_ess_discard(TwcEss * self, gboolean discard)
{
  ((void (*)(void))self->base.g_type_instance.g_class[22].g_type)();
}

/* ===========================================================================
 * FUNCTION : twc_ess_get_pad_name
 * ADDRESS  : 0x004493e8 .. 0x00449402   (IDA ea 0x4493e8)
 * SOURCE   : ../I2jGstLib/TwcEss.c:73   (CU ../I2jGstLib/TwcEss.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x126012
 * STATUS   : ok (hexrays)
 * SUMMARY  : canonical tee/pad base name for a TwcEssPadId (static name table; 'unknown_out_tee' past TWC_ESS_PAD_ID_DPI)
 * ========================================================================= */
const gchar * twc_ess_get_pad_name(TwcEss * self, TwcEssPadId padId)
{
  /* A switch in the source: GCC made it the CSWTCH table at .rdata 0x4a07e4
   * = {"vid_out","aud_out","dpi_out"}. */
  switch ( padId )
  {
    case TWC_ESS_PAD_ID_VID: return "vid_out";
    case TWC_ESS_PAD_ID_AUD: return "aud_out";
    case TWC_ESS_PAD_ID_DPI: return "dpi_out";
    default:                 return "unknown_out_tee";
  }
}

