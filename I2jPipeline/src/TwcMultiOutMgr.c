/* ===========================================================================
 * TwcMultiOutMgr.c -- TwcMultiOutMgr: composite TwcOutMgr that fans one output slot out to several child output managers through a GStreamer tee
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
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jGstLib/TwcMultiOutMgr.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/TwcMultiOutMgr.c
 * ========================================================================= */

#include <glib.h>
#include <gst/gst.h>
#include "TwcMultiOutMgr.h"
#include "TwcOutMgr.h"   /* twc_out_mgr_* (TwcOutMgr.h) */

/* ---- file-scope objects (DWARF DW_TAG_variable) ---- */

static int n_moms;  /* DWARF None:216 originally function-scope; one shared object, hoisted */
static volatile gsize g_define_type_id__volatile;  /* DWARF None:8  */
static gpointer twc_multi_out_mgr_parent_class;  /* DWARF None:8  */

/* ---- file-static functions (forward declarations) ---- */

static void _discard(TwcOutMgr * self_, gboolean discard);  /* ../I2jGstLib/TwcMultiOutMgr.c:180 */
static GstPad * _get_pad(TwcOutMgr * self_, TwcOutMgrPadId padId);  /* ../I2jGstLib/TwcMultiOutMgr.c:68 */
static gboolean _open(TwcOutMgr * self_, GstBin * bin);  /* ../I2jGstLib/TwcMultiOutMgr.c:36 */
static void _set_a52q(TwcOutMgr * self_, TwcA52MetaQueue * masterA52q);  /* ../I2jGstLib/TwcMultiOutMgr.c:163 */
static void _set_ccq(TwcOutMgr * self_, TwcCcQueue * masterCcq);  /* ../I2jGstLib/TwcMultiOutMgr.c:146 */
static gboolean _uses_pad_id(TwcOutMgr * self_, TwcOutMgrPadId padId);  /* ../I2jGstLib/TwcMultiOutMgr.c:48 */
static void twc_multi_out_mgr_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcMultiOutMgr.c:8 */
static void twc_multi_out_mgr_init(TwcMultiOutMgr * self);  /* ../I2jGstLib/TwcMultiOutMgr.c:214 */

/* ===========================================================================
 * FUNCTION : twc_multi_out_mgr_init
 * ADDRESS  : 0x004066e8 .. 0x004066fb   (IDA ea 0x4066e8)
 * SOURCE   : ../I2jGstLib/TwcMultiOutMgr.c:214   (CU ../I2jGstLib/TwcMultiOutMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1c154
 * STATUS   : ok (hexrays)
 * SUMMARY  : instance init: stamp self->inst from the n_moms serial counter and post-increment it
 * ========================================================================= */
static void twc_multi_out_mgr_init(TwcMultiOutMgr * self)
{
  int v1;

  v1 = n_moms;
  self->inst = n_moms;
  n_moms = v1 + 1;
}

/* ===========================================================================
 * FUNCTION : twc_multi_out_mgr_class_intern_init
 * ADDRESS  : 0x004066fc .. 0x00406750   (IDA ea 0x4066fc)
 * SOURCE   : ../I2jGstLib/TwcMultiOutMgr.c:8   (CU ../I2jGstLib/TwcMultiOutMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1c1fd
 * STATUS   : ok (hexrays)
 * SUMMARY  : GClassInitFunc: cache parent class, override the TwcOutMgr vtable (uses_pad_id/get_pad/open/set_ccq/set_a52q/discard)
 * ========================================================================= */
static void twc_multi_out_mgr_class_intern_init(gpointer klass)
{
  twc_multi_out_mgr_parent_class = (gpointer)g_type_class_peek_parent(klass);
  g_type_check_class_cast(klass, 80);
  *((guint32 *)klass + 17) = _uses_pad_id;
  *((guint32 *)klass + 18) = _get_pad;
  *((guint32 *)klass + 19) = _open;
  *((guint32 *)klass + 20) = _set_ccq;
  *((guint32 *)klass + 21) = _set_a52q;
  *((guint32 *)klass + 24) = _discard;
}

/* ===========================================================================
 * FUNCTION : _discard
 * ADDRESS  : 0x00406750 .. 0x00406815   (IDA ea 0x406750)
 * SOURCE   : ../I2jGstLib/TwcMultiOutMgr.c:180   (CU ../I2jGstLib/TwcMultiOutMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1c309
 * STATUS   : ok (hexrays)
 * SUMMARY  : vfunc: broadcast twc_out_mgr_discard to all children
 * ========================================================================= */
static void _discard(TwcOutMgr * self_, gboolean discard)
{
  int v2;
  int i;
  int v4;
  GType type;
  int v6;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v4 = g_intern_static_string("TwcMultiOutMgr");
    type = twc_out_mgr_get_type();
    v6 = g_type_register_static_simple(
           type,
           v4,
           100,
           twc_multi_out_mgr_class_intern_init,
           104,
           twc_multi_out_mgr_init,
           0);
    g_once_init_leave(&g_define_type_id__volatile, v6);
  }
  v2 = g_type_check_instance_cast(self_, g_define_type_id__volatile);
  for ( i = 0; *(guint32 *)(v2 + 100) > i; ++i )
    twc_out_mgr_discard(*(TwcOutMgr **)(v2 + 4 * i + 68), discard);
}

/* ===========================================================================
 * FUNCTION : _set_a52q
 * ADDRESS  : 0x00406818 .. 0x004068dd   (IDA ea 0x406818)
 * SOURCE   : ../I2jGstLib/TwcMultiOutMgr.c:163   (CU ../I2jGstLib/TwcMultiOutMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1c482
 * STATUS   : ok (hexrays)
 * SUMMARY  : vfunc: broadcast twc_out_mgr_set_a52q (A/52 metadata queue)
 * ========================================================================= */
static void _set_a52q(TwcOutMgr * self_, TwcA52MetaQueue * masterA52q)
{
  int v2;
  int i;
  int v4;
  GType type;
  int v6;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v4 = g_intern_static_string("TwcMultiOutMgr");
    type = twc_out_mgr_get_type();
    v6 = g_type_register_static_simple(
           type,
           v4,
           100,
           twc_multi_out_mgr_class_intern_init,
           104,
           twc_multi_out_mgr_init,
           0);
    g_once_init_leave(&g_define_type_id__volatile, v6);
  }
  v2 = g_type_check_instance_cast(self_, g_define_type_id__volatile);
  for ( i = 0; *(guint32 *)(v2 + 100) > i; ++i )
    twc_out_mgr_set_a52q(*(TwcOutMgr **)(v2 + 4 * i + 68), masterA52q);
}

/* ===========================================================================
 * FUNCTION : _set_ccq
 * ADDRESS  : 0x004068e0 .. 0x004069a5   (IDA ea 0x4068e0)
 * SOURCE   : ../I2jGstLib/TwcMultiOutMgr.c:146   (CU ../I2jGstLib/TwcMultiOutMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1c5ff
 * STATUS   : ok (hexrays)
 * SUMMARY  : vfunc: broadcast twc_out_mgr_set_ccq (closed-caption queue)
 * ========================================================================= */
static void _set_ccq(TwcOutMgr * self_, TwcCcQueue * masterCcq)
{
  int v2;
  int i;
  int v4;
  GType type;
  int v6;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v4 = g_intern_static_string("TwcMultiOutMgr");
    type = twc_out_mgr_get_type();
    v6 = g_type_register_static_simple(
           type,
           v4,
           100,
           twc_multi_out_mgr_class_intern_init,
           104,
           twc_multi_out_mgr_init,
           0);
    g_once_init_leave(&g_define_type_id__volatile, v6);
  }
  v2 = g_type_check_instance_cast(self_, g_define_type_id__volatile);
  for ( i = 0; *(guint32 *)(v2 + 100) > i; ++i )
    twc_out_mgr_set_ccq(*(TwcOutMgr **)(v2 + 4 * i + 68), masterCcq);
}

/* ===========================================================================
 * FUNCTION : _open
 * ADDRESS  : 0x004069a8 .. 0x00406a50   (IDA ea 0x4069a8)
 * SOURCE   : ../I2jGstLib/TwcMultiOutMgr.c:36   (CU ../I2jGstLib/TwcMultiOutMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1c77a
 * STATUS   : ok (hexrays)
 * SUMMARY  : vfunc: remember the target GstBin (+12) and return TRUE (children are opened separately)
 * ========================================================================= */
static gboolean _open(TwcOutMgr * self_, GstBin * bin)
{
  int v3;
  GType type;
  int v5;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v3 = g_intern_static_string("TwcMultiOutMgr");
    type = twc_out_mgr_get_type();
    v5 = g_type_register_static_simple(
           type,
           v3,
           100,
           twc_multi_out_mgr_class_intern_init,
           104,
           twc_multi_out_mgr_init,
           0);
    g_once_init_leave(&g_define_type_id__volatile, v5);
  }
  /* +12 is a byte offset (TwcOutMgr.bin); the cast result is a GTypeInstance
   * pointer, so it must not take part in the arithmetic itself (the earlier
   * `cast + 12` wrote 48 bytes in, over tee[3], and left bin NULL: with two
   * outputs -- e.g. local monitor + --encout -- the mom_* tees were never
   * added to the pipeline and nothing was linked). */
  ((TwcOutMgr *)g_type_check_instance_cast(self_, g_define_type_id__volatile))->bin = bin;
  return 1;
}

/* ===========================================================================
 * FUNCTION : _get_pad
 * ADDRESS  : 0x00406a50 .. 0x00406c78   (IDA ea 0x406a50)
 * SOURCE   : ../I2jGstLib/TwcMultiOutMgr.c:68   (CU ../I2jGstLib/TwcMultiOutMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1c8c1
 * STATUS   : ok (hexrays)
 * SUMMARY  : vfunc: resolve a TwcOutMgrPadId to a GstPad -- delegate to the only interested child, or build a 'tee' fan-out (named mom_%s_%d) when several children want the slot; caches the result per slot
 * ========================================================================= */
static GstPad * _get_pad(TwcOutMgr * self_, TwcOutMgrPadId padId)
{
  /* Rewritten from the disassembly (0x406a50..0x406c78) with the DWARF
   * TwcMultiOutMgr layout (pp_done/tee/sinkPad/children/num_children). */
  TwcMultiOutMgr *self = (TwcMultiOutMgr *)g_type_check_instance_cast((GTypeInstance *)self_,
                                                                     twc_multi_out_mgr_get_type());
  TwcOutMgr *child = NULL;
  GstElement *tee;
  GstPad *pad, *srcPad;
  gchar *name;
  int i, users;

  if ( self->pp_done[padId] )
    return self->sinkPad[padId];
  users = 0;
  for ( i = 0; i < self->num_children; ++i )
  {
    if ( twc_out_mgr_uses_pad_id(self->children[i], padId) )
    {
      ++users;
      child = self->children[i];
    }
  }
  if ( users == 1 )
  {
    self->sinkPad[padId] = twc_out_mgr_get_pad(child, padId);
  }
  else if ( users > 1 )
  {
    name = g_strdup_printf("mom_%s_%d", twc_out_mgr_get_pad_name(&self->base, padId), self->inst);
    tee = gst_element_factory_make("tee", name);
    self->tee[padId] = tee;
    g_free(name);
    gst_bin_add_many(self->base.bin, tee, NULL);
    self->sinkPad[padId] = gst_element_get_static_pad(tee, "sink");
    for ( i = 0; i < self->num_children; ++i )
    {
      pad = twc_out_mgr_get_pad(self->children[i], padId);
      if ( pad != NULL )
      {
        srcPad = gst_element_get_request_pad(tee, "src_%u");
        gst_pad_link(srcPad, pad);
        gst_object_unref(srcPad);
        gst_object_unref(pad);
      }
    }
  }
  self->pp_done[padId] = TRUE;
  return self->sinkPad[padId];
}

/* ===========================================================================
 * FUNCTION : _uses_pad_id
 * ADDRESS  : 0x00406c78 .. 0x00406d51   (IDA ea 0x406c78)
 * SOURCE   : ../I2jGstLib/TwcMultiOutMgr.c:48   (CU ../I2jGstLib/TwcMultiOutMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1cc2d
 * STATUS   : ok (hexrays)
 * SUMMARY  : vfunc: TRUE if any child reports twc_out_mgr_uses_pad_id for the slot
 * ========================================================================= */
static gboolean _uses_pad_id(TwcOutMgr * self_, TwcOutMgrPadId padId)
{
  int v2;
  int v3;
  int v5;
  GType type;
  int v7;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v5 = g_intern_static_string("TwcMultiOutMgr");
    type = twc_out_mgr_get_type();
    v7 = g_type_register_static_simple(
           type,
           v5,
           100,
           twc_multi_out_mgr_class_intern_init,
           104,
           twc_multi_out_mgr_init,
           0);
    g_once_init_leave(&g_define_type_id__volatile, v7);
  }
  v2 = g_type_check_instance_cast(self_, g_define_type_id__volatile);
  v3 = 0;
  if ( *(int *)(v2 + 100) <= 0 )
    return 0;
  while ( twc_out_mgr_uses_pad_id(*(TwcOutMgr **)(v2 + 4 * v3 + 68), padId) == 0 )
  {
    if ( *(guint32 *)(v2 + 100) <= ++v3 )
      return 0;
  }
  return 1;
}

/* ===========================================================================
 * FUNCTION : twc_multi_out_mgr_get_type
 * ADDRESS  : 0x00406d54 .. 0x00406ddd   (IDA ea 0x406d54)
 * SOURCE   : ../I2jGstLib/TwcMultiOutMgr.c:8   (CU ../I2jGstLib/TwcMultiOutMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1cd9f
 * STATUS   : ok (hexrays)
 * SUMMARY  : G_DEFINE_TYPE-style lazy GType registration of "TwcMultiOutMgr" (subclass of TwcOutMgr)
 * ========================================================================= */
GType twc_multi_out_mgr_get_type(void)
{
  int v1;
  GType type;
  int v3;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v1 = g_intern_static_string("TwcMultiOutMgr");
    type = twc_out_mgr_get_type();
    v3 = g_type_register_static_simple(
           type,
           v1,
           100,
           twc_multi_out_mgr_class_intern_init,
           104,
           twc_multi_out_mgr_init,
           0);
    g_once_init_leave(&g_define_type_id__volatile, v3);
  }
  return g_define_type_id__volatile;
}

/* ===========================================================================
 * FUNCTION : twc_multi_out_mgr_new
 * ADDRESS  : 0x00406de0 .. 0x00406e7c   (IDA ea 0x406de0)
 * SOURCE   : ../I2jGstLib/TwcMultiOutMgr.c:15   (CU ../I2jGstLib/TwcMultiOutMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1ce86
 * STATUS   : ok (hexrays)
 * SUMMARY  : g_object_new(TWC_TYPE_MULTI_OUT_MGR) constructor
 * ========================================================================= */
TwcMultiOutMgr * twc_multi_out_mgr_new(void)
{
  int v1;
  GType type;
  int v3;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v1 = g_intern_static_string("TwcMultiOutMgr");
    type = twc_out_mgr_get_type();
    v3 = g_type_register_static_simple(
           type,
           v1,
           100,
           twc_multi_out_mgr_class_intern_init,
           104,
           twc_multi_out_mgr_init,
           0);
    g_once_init_leave(&g_define_type_id__volatile, v3);
  }
  return g_object_new(g_define_type_id__volatile, 0);
}

/* ===========================================================================
 * FUNCTION : twc_multi_out_mgr_attach_output_mgr
 * ADDRESS  : 0x00406e7c .. 0x00406e95   (IDA ea 0x406e7c)
 * SOURCE   : ../I2jGstLib/TwcMultiOutMgr.c:25   (CU ../I2jGstLib/TwcMultiOutMgr.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1cfbf
 * STATUS   : ok (hexrays)
 * SUMMARY  : append out_mgr to children[] (TRUE; no bounds check visible in DWARF)
 * ========================================================================= */
gboolean twc_multi_out_mgr_attach_output_mgr(TwcMultiOutMgr * self, TwcOutMgr * out_mgr)
{
  int num_children;

  num_children = self->num_children;
  self->children[num_children] = out_mgr;
  self->num_children = num_children + 1;
  return 1;
}


/* [ARG-COUNT-NOT-RECOVERED] calls wrapped in an old-style () cast where the visible argument list contradicts the DWARF prototype: gst_element_get_request_pad, gst_object_unref, gst_pad_link (scripts/group0_refine.py wrap_degenerate_calls) */
