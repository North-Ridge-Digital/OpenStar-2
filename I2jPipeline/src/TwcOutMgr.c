/* TwcOutMgr.c
 * ============================================================================
 * TwcOutMgr base class -- vtable plumbing for TWC output managers.
 *
 * Purpose in the pipeline: defines the abstract output-manager contract used
 * by I2JPipeline to fan broadcast outputs (HD/SD, Cirrus card, encoder,
 * local, null, TS-to-UDP, ...) off the master caption queue (TwcCcQueue),
 * the A52 metadata queue (TwcA52MetaQueue) and Nielsen control.  This CU
 * contains only the base implementations (mostly no-ops) and the public
 * one-line vtable dispatchers; concrete behavior lives in the subclasses
 * (TwcHdSdOutMgr, TwcCirrusOutMgr, ...).
 *
 * Key data structures: TwcOutMgr / TwcOutMgrClass (include/TwcOutMgr.h).
 * The class vtable slots are installed in twc_out_mgr_class_intern_init at
 * dword offsets 17/18/20..24 of the class struct (byte offsets 68/72/80/84/
 * 88/92/96 -- see the header's annotated vtable).  Slot 19 (`open`, +76) is
 * deliberately left to subclasses: TwcHdSdOutMgr installs its own.
 *
 * Traceability: binary I2JPipeline.exe, CU ../I2jGstLib/TwcOutMgr.c,
 * 20 functions at 0x00405cfc..0x00405f23.  DWARF gives every static its
 * underscore-prefixed name (_uses_pad_id at TwcOutMgr.c:112 etc.); the
 * exported wrappers use the plain names.  G_DEFINE_TYPE boilerplate is
 * expanded in the binary (g_once_init_enter/g_type_register_static_simple
 * with class size 100 / instance size 16); it is written below with the real
 * macros for readability (INFERRED macro form, same registration values).
 * ============================================================================
 */

#include <glib.h>
#include <gst/gst.h>
#include "TwcOutMgr.h"


static gpointer twc_out_mgr_parent_class = NULL;

/* vtable accessor used by the dispatchers below (the original fetched raw
 * class-struct slots, e.g. g_class[19].g_type for `open` at +76; the macro
 * names those slots via the DWARF-recovered TwcOutMgrClass). */
#define TWC_OUT_MGR_CLASS_GET(o) ((TwcOutMgrClass *)G_OBJECT_GET_CLASS(o))

/* ---------------------------------------------------------------------------
 * Base-class default vmethods (DWARF names _uses_pad_id ... _discard;
 * each is the identity/no-op implementation installed by class_init).
 * ------------------------------------------------------------------------- */

/* _uses_pad_id -- 0x00405cfc .. 0x00405d02 | TwcOutMgr.c:112
 * SUMMARY: base uses every pad id. */
static gboolean uses_pad_id(TwcOutMgr *self, TwcOutMgrPadId padId)
{
  return 1;
}

/* _set_ccq -- 0x00405d04 .. 0x00405d05 | TwcOutMgr.c:129
 * SUMMARY: base ignores the master caption queue. */
static void set_ccq(TwcOutMgr *self, TwcCcQueue *masterCcq)
{
  ;
}

/* _set_a52q -- 0x00405d08 .. 0x00405d09 | TwcOutMgr.c:137
 * SUMMARY: base ignores the master A52 metadata queue. */
static void set_a52q(TwcOutMgr *self, TwcA52MetaQueue *masterA52q)
{
  ;
}

/* _nielsen_config -- 0x00405d0c .. 0x00405d0d | TwcOutMgr.c:145
 * SUMMARY: base ignores Nielsen configuration. */
static void nielsen_config(TwcOutMgr *self, int nielsenOpt, const gchar *sid)
{
  ;
}

/* _nielsen_switch -- 0x00405d10 .. 0x00405d11 | TwcOutMgr.c:152
 * SUMMARY: base ignores Nielsen SID switches. */
static void nielsen_switch(TwcOutMgr *self, const gchar *sid, gint64 pts)
{
  ;
}

/* _discard -- 0x00405d14 .. 0x00405d15 | TwcOutMgr.c:159
 * SUMMARY: base has nothing to discard. */
static void discard(TwcOutMgr *self, gboolean discarda)
{
  ;
}

/* _get_pad -- 0x00405d78 .. 0x00405d8d | TwcOutMgr.c:120
 * SUMMARY: base has no pads; complain and return NULL. */
static GstPad *get_pad(TwcOutMgr *self, TwcOutMgrPadId padId)
{
  g_printerr("OutMgr(base class) get_pad called\n");
  return NULL;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_out_mgr_init                (GObject instance init)
 * ADDRESS  : 0x00405d18 .. 0x00405d19   (IDA ea 0x405d18)
 * SOURCE   : TwcOutMgr.c:184
 * SUMMARY  : Empty instance initializer.
 * ------------------------------------------------------------------------- */
static void twc_out_mgr_init(TwcOutMgr *self)
{
  ;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_out_mgr_class_intern_init   (GObject class init)
 * ADDRESS  : 0x00405d1c .. 0x00405d77   (IDA ea 0x405d1c)
 * SOURCE   : TwcOutMgr.c:8   (G_DEFINE_TYPE expansion site)
 * SUMMARY  : Cache the parent class and install the base vtable defaults
 *            into slots +68 .. +96 (slot +76 `open` intentionally unset).
 * ------------------------------------------------------------------------- */
static void twc_out_mgr_class_intern_init(gpointer klass)
{
  twc_out_mgr_parent_class = g_type_class_peek_parent(klass);
  {
    TwcOutMgrClass *oclass = (TwcOutMgrClass *)
        g_type_check_class_cast((GTypeClass *)klass, G_TYPE_OBJECT);
    oclass->uses_pad_id    = uses_pad_id;    /* +68 */
    oclass->get_pad        = get_pad;        /* +72 */
    /* +76 open: provided by subclasses */
    oclass->set_ccq        = set_ccq;        /* +80 */
    oclass->set_a52q       = set_a52q;       /* +84 */
    oclass->nielsen_config = nielsen_config; /* +88 */
    oclass->nielsen_switch = nielsen_switch; /* +92 */
    oclass->discard        = discard;        /* +96 */
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_out_mgr_get_type
 * ADDRESS  : 0x00405d90 .. 0x00405e12   (IDA ea 0x405d90)
 * SOURCE   : TwcOutMgr.c:8
 * SUMMARY  : G_DEFINE_TYPE accessor: register "TwcOutMgr" under GObject
 *            (GType 80 in this build), class size 100, instance size 16.
 * ------------------------------------------------------------------------- */
GType twc_out_mgr_get_type(void)
{
  static volatile gsize g_define_type_id__volatile = 0;
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    GType type = g_type_register_static_simple(
        80 /* G_TYPE_OBJECT */,
        g_intern_static_string("TwcOutMgr"),
        100,                                   /* class size  */
        (GClassInitFunc)twc_out_mgr_class_intern_init,
        16,                                    /* instance size */
        (GInstanceInitFunc)twc_out_mgr_init,
        0);
    g_once_init_leave(&g_define_type_id__volatile, type);
  }
  return (GType)g_define_type_id__volatile;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_out_mgr_new
 * ADDRESS  : 0x00405e14 .. 0x00405ea6   (IDA ea 0x405e14)
 * SOURCE   : TwcOutMgr.c:15
 * SUMMARY  : g_object_new(twc_out_mgr_get_type(), NULL).  (Return type is
 *            TwcBarAvBin* in the DWARF record -- a stale prototype from
 *            another module; the object is a TwcOutMgr.)
 * ------------------------------------------------------------------------- */
TwcOutMgr *twc_out_mgr_new(void)
{
  return (TwcOutMgr *)g_object_new(twc_out_mgr_get_type(), NULL);
}

/* ---------------------------------------------------------------------------
 * The public API is pure vtable dispatch.  The decompiler renders each call
 * as a slot fetch through the instance's GTypeInstance (e.g. slot +76 as
 * g_class[19].g_type); the vfunc name per slot is fixed by TwcOutMgrClass.
 * ------------------------------------------------------------------------- */

/* twc_out_mgr_open -- 0x00405ea8 .. 0x00405eb3 | TwcOutMgr.c:25
 * SUMMARY: dispatch `open(bin)` (vtable +76). */
gboolean twc_out_mgr_open(TwcOutMgr *self, GstBin *bin)
{
  return TWC_OUT_MGR_CLASS_GET(self)->open(self, bin);
}

/* twc_out_mgr_set_ccq -- 0x00405eb4 .. 0x00405ebf | TwcOutMgr.c:33
 * SUMMARY: dispatch `set_ccq` (vtable +80). */
void twc_out_mgr_set_ccq(TwcOutMgr *self, TwcCcQueue *masterCcq)
{
  TWC_OUT_MGR_CLASS_GET(self)->set_ccq(self, masterCcq);
}

/* twc_out_mgr_set_a52q -- 0x00405ec0 .. 0x00405ecb | TwcOutMgr.c:41
 * SUMMARY: dispatch `set_a52q` (vtable +84). */
void twc_out_mgr_set_a52q(TwcOutMgr *self, TwcA52MetaQueue *masterA52q)
{
  TWC_OUT_MGR_CLASS_GET(self)->set_a52q(self, masterA52q);
}

/* twc_out_mgr_uses_pad_id -- 0x00405ecc .. 0x00405ed7 | TwcOutMgr.c:49
 * SUMMARY: dispatch `uses_pad_id` (vtable +68). */
gboolean twc_out_mgr_uses_pad_id(TwcOutMgr *self, TwcOutMgrPadId padId)
{
  return TWC_OUT_MGR_CLASS_GET(self)->uses_pad_id(self, padId);
}

/* twc_out_mgr_get_pad -- 0x00405ed8 .. 0x00405ee3 | TwcOutMgr.c:57
 * SUMMARY: dispatch `get_pad` (vtable +72). */
GstPad *twc_out_mgr_get_pad(TwcOutMgr *self, TwcOutMgrPadId padId)
{
  return TWC_OUT_MGR_CLASS_GET(self)->get_pad(self, padId);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_out_mgr_get_pad_name
 * ADDRESS  : 0x00405ee4 .. 0x00405efe   (IDA ea 0x405ee4)
 * SOURCE   : TwcOutMgr.c:65
 * SUMMARY  : Static pad-id -> name lookup (CSWTCH table); out-of-range ids
 *            yield "unknown_out_tee".
 * ------------------------------------------------------------------------- */
const gchar *twc_out_mgr_get_pad_name(TwcOutMgr *self, TwcOutMgrPadId padId)
{
  /* A switch in the source: GCC made it the CSWTCH table at .rdata 0x48fca4
   * = {"vid_out","aud_out","dpi_out","aud_out_em"}, default 0x48fc71. */
  switch ( padId )
  {
    case TWC_OUT_MGR_PAD_ID_VID:    return "vid_out";
    case TWC_OUT_MGR_PAD_ID_AUD:    return "aud_out";
    case TWC_OUT_MGR_PAD_ID_DPI:    return "dpi_out";
    case TWC_OUT_MGR_PAD_ID_AUD_EM: return "aud_out_em";
    default:                        return "unknown_out_tee";
  }
}

/* twc_out_mgr_nielsen_config -- 0x00405f00 .. 0x00405f0b | TwcOutMgr.c:88
 * SUMMARY: dispatch `nielsen_config` (vtable +88). */
void twc_out_mgr_nielsen_config(TwcOutMgr *self, int nielsenOpt, const gchar *sid)
{
  TWC_OUT_MGR_CLASS_GET(self)->nielsen_config(self, nielsenOpt, sid);
}

/* twc_out_mgr_nielsen_switch -- 0x00405f0c .. 0x00405f17 | TwcOutMgr.c:96
 * SUMMARY: dispatch `nielsen_switch` (vtable +92). */
void twc_out_mgr_nielsen_switch(TwcOutMgr *self, const gchar *sid, gint64 pts)
{
  TWC_OUT_MGR_CLASS_GET(self)->nielsen_switch(self, sid, pts);
}

/* twc_out_mgr_discard -- 0x00405f18 .. 0x00405f23 | TwcOutMgr.c:104
 * SUMMARY: dispatch `discard` (vtable +96). */
void twc_out_mgr_discard(TwcOutMgr *self, gboolean discard)
{
  TWC_OUT_MGR_CLASS_GET(self)->discard(self, discard);
}
