/* ===========================================================================
 * TwcStarDataBin.c -- TwcStarDataBin: GstBin-style container that receives Star data (Viz/graphics side-channel) PIDs from the broadcast TS
 * TwcStarDataBin (GType "TwcStarDataBin", plain GObject base) builds and owns a
 * small GStreamer bin that pulls *Star data* -- the side-channel UDP/MPE data the
 * IntelliStar 2 HD uses for Viz graphics and other host traffic -- out of the
 * broadcast transport stream:
 *
 *     twctssrc ("ts_udp_src%s", TwcTsSrc)  ->  fakesink ("ts_demux%s")
 *
 * The twctssrc element does the work: it is configured with the broadcast input
 * (uri / multicast-iface / multicast-src, reuse=TRUE, buffer-size=6750000,
 * do-timestamp=TRUE), all PIDs are routed to the data path
 * (twc_ts_src_route_pids(0, 8190, 0, 0)) and each Star data PID is installed
 * with its TwcTsMpeFilter table (twc_ts_src_install_udp_data_pid). The trailing
 * "fakesink" leg merely drains the demuxed elementary side.
 *
 * Per-PID state (starDataPid[8]: pid/filters/numFilters) is registered through
 * twc_star_data_bin_install_star_pid (max 8; "TwcStarDataBin: Too many star data
 * pids"). Stats counters are borrowed from the TwcTsSrc
 * (twc_star_data_bin_get_stats_ptr maps TwcStarDataBinStatsIx -> TwcTsSrcStatsIx).
 *
 * Note on the raw: self->sfx is set from decompiler label &unk_49DC21 -- the
 * byte at 0x49DC21 in the binary is a NUL, i.e. the empty string (the element
 * name suffix is empty by default); "ts_udp_src" / "ts_demux" are the separate
 * literal prefixes.  _open is vtable slot +17 of TwcBarAvBin's base class.
 *
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jGstLib/TwcStarDataBin.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/TwcStarDataBin.c
 * ========================================================================= */

#include <glib.h>
#include <gst/gst.h>
#include "TwcStarDataBin.h"
#include "TwcTsSrc.h"   /* twc_ts_src_route_pids, _install_udp_data_pid, _get_stats_ptr */

/* ---- file-scope objects (DWARF DW_TAG_variable) ---- */

static volatile gsize g_define_type_id__volatile;  /* DWARF None:12 originally function-scope; one shared object, hoisted */
static guint32 dummy0;  /* DWARF None:71 originally function-scope; one shared object, hoisted */
static gpointer twc_star_data_bin_parent_class;  /* DWARF None:12  */

/* ---- file-static functions (forward declarations) ---- */

static gboolean _open(TwcStarDataBin * self);  /* ../I2jGstLib/TwcStarDataBin.c:119 */
static void twc_star_data_bin_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcStarDataBin.c:12 */
static void twc_star_data_bin_dispose(GObject * object);  /* ../I2jGstLib/TwcStarDataBin.c:184 */
static void twc_star_data_bin_finalize(GObject * object);  /* ../I2jGstLib/TwcStarDataBin.c:205 */
static void twc_star_data_bin_init(TwcStarDataBin * self);  /* ../I2jGstLib/TwcStarDataBin.c:230 */

/* ===========================================================================
 * FUNCTION : twc_star_data_bin_init
 * ADDRESS  : 0x0043f878 .. 0x0043f892   (IDA ea 0x43f878)
 * SOURCE   : ../I2jGstLib/TwcStarDataBin.c:230   (CU ../I2jGstLib/TwcStarDataBin.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe9aec
 * STATUS   : ok (hexrays)
 * SUMMARY  : instance init: name="StarDataBin1", sfx="" (0x49DC21), traceFlags=0
 * ========================================================================= */
static void twc_star_data_bin_init(TwcStarDataBin * self)
{
  self->name = "StarDataBin1";
  self->sfx = "";
  self->traceFlags = 0;
}

/* ===========================================================================
 * FUNCTION : twc_star_data_bin_class_intern_init
 * ADDRESS  : 0x0043f894 .. 0x0043f8d3   (IDA ea 0x43f894)
 * SOURCE   : ../I2jGstLib/TwcStarDataBin.c:12   (CU ../I2jGstLib/TwcStarDataBin.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe9b7b
 * STATUS   : ok (hexrays)
 * SUMMARY  : GClassInitFunc: cache parent; install _open at vtable slot +17 and chain dispose/finalize to the parent class
 * ========================================================================= */
static void twc_star_data_bin_class_intern_init(gpointer klass)
{
  int v1;

  twc_star_data_bin_parent_class = (gpointer)g_type_class_peek_parent(klass);
  v1 = g_type_check_class_cast(klass, 80);
  *((guint32 *)klass + 17) = _open;
  *(guint32 *)(v1 + 20) = twc_star_data_bin_dispose;
  *(guint32 *)(v1 + 24) = twc_star_data_bin_finalize;
}

/* ===========================================================================
 * FUNCTION : twc_star_data_bin_finalize
 * ADDRESS  : 0x0043f8d4 .. 0x0043f8fe   (IDA ea 0x43f8d4)
 * SOURCE   : ../I2jGstLib/TwcStarDataBin.c:205   (CU ../I2jGstLib/TwcStarDataBin.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe9c1c
 * STATUS   : ok (hexrays)
 * SUMMARY  : chain up to the parent GObject finalize vfunc
 * ========================================================================= */
static void twc_star_data_bin_finalize(GObject * object)
{
  int v1;

  v1 = g_type_check_class_cast(twc_star_data_bin_parent_class, 80);
  (*(void (__cdecl **)(GObject *))(v1 + 24))(object);
}

/* ===========================================================================
 * FUNCTION : twc_star_data_bin_dispose
 * ADDRESS  : 0x0043f900 .. 0x0043f940   (IDA ea 0x43f900)
 * SOURCE   : ../I2jGstLib/TwcStarDataBin.c:184   (CU ../I2jGstLib/TwcStarDataBin.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe9c7a
 * STATUS   : ok (hexrays)
 * SUMMARY  : unref the built bin (+24 ref_count slot) once, then chain up
 * ========================================================================= */
static void twc_star_data_bin_dispose(GObject * object)
{
  int v1;

  if ( object[3].ref_count != 0 )
  {
    g_object_unref((TwcBarAvBin *)object[3].ref_count);
    /* [INFERRED] decompiler field-slot idiom (GObject array indexing on a TwcStarDataBin field); ref_count is const-qualified in DWARF so the write goes through a cast */
    *(guint *)&*(guint *)&object[3].ref_count = 0;
  }
  v1 = g_type_check_class_cast(twc_star_data_bin_parent_class, 80);
  (*(void (__cdecl **)(GObject *))(v1 + 20))(object);
}

/* ===========================================================================
 * FUNCTION : _open
 * ADDRESS  : 0x0043f940 .. 0x0043fc1c   (IDA ea 0x43f940)
 * SOURCE   : ../I2jGstLib/TwcStarDataBin.c:119   (CU ../I2jGstLib/TwcStarDataBin.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xe9d3f
 * STATUS   : ok (hexrays)
 * SUMMARY  : build the bin: twctssrc (uri/multicast/reuse/buffer-size/do-timestamp properties, PID routing + Star PIDs) linked to a fakesink; asserts on missing elements, TRUE on link success
 * ========================================================================= */
static gboolean _open(TwcStarDataBin * self)
{
  GstElement *v1;
  TwcPrcMgr *v2;
  GstElement *v3;
  char *bcstInIf;
  char *bcstInSrc;
  int i;
  TwcPrcMgr *v7;
  GstElement *v8;
  GstElement *ts_demux;
  GstElement *ts_udp_src;
  TwcCcQueue *type;

  v1 = (GstElement *)gst_bin_new(self->name);
  self->bin = v1;
  g_object_ref_sink(v1);
  v2 = (TwcPrcMgr *)g_strdup_printf("%s%s", "ts_udp_src", self->sfx);
  v3 = (GstElement *)gst_element_factory_make("twctssrc", v2);
  g_free(v2);
  self->ts_udp_src = v3;
  if ( v3 == NULL )
    goto LABEL_13;
  g_object_set(v3, "uri", self->udpPath, NULL);
  bcstInIf = self->bcstInIf;
  if ( bcstInIf != NULL )
    g_object_set(self->ts_udp_src, "multicast-iface", bcstInIf, NULL);
  bcstInSrc = self->bcstInSrc;
  if ( bcstInSrc != NULL )
    g_object_set(self->ts_udp_src, "multicast-src", bcstInSrc, NULL);
  g_object_set(self->ts_udp_src, "reuse", 1, NULL);
  g_object_set(self->ts_udp_src, "buffer-size", 6750000, NULL);
  g_object_set(self->ts_udp_src, "do-timestamp", 1, NULL);
  twc_ts_src_route_pids((TwcTsSrc *)self->ts_udp_src, 0, 8190, 0, 0);
  for ( i = 0; self->starDataPids > i; ++i )
    twc_ts_src_install_udp_data_pid(
      (TwcTsSrc *)self->ts_udp_src,
      self->starDataPid[i].pid,
      self->starDataPid[i].filters,
      self->starDataPid[i].numFilters);
  v7 = (TwcPrcMgr *)g_strdup_printf("%s%s", "ts_demux", self->sfx);
  v8 = (GstElement *)gst_element_factory_make("fakesink", v7);
  g_free(v7);
  self->ts_demux = v8;
  if ( v8 == NULL )
  {
    g_assertion_message_expr(0, "../I2jGstLib/TwcStarDataBin.c", 165, "_open", "self->ts_demux != 0");
LABEL_13:
    g_assertion_message_expr(0, "../I2jGstLib/TwcStarDataBin.c", 132, "_open", "self->ts_udp_src != 0");
    return twc_star_data_bin_get_type();
  }
  g_object_set(v8, "async", 0, NULL);
  ts_demux = self->ts_demux;
  ts_udp_src = self->ts_udp_src;
  type = (TwcCcQueue *)gst_bin_get_type();
  /* 43fb48..43fb6c: GST_BIN(v1) cast result is the add_many bin argument */
  gst_bin_add_many((GstBin *)g_type_check_instance_cast((GTypeInstance *)v1, (GType)type),
                   ts_udp_src, ts_demux, NULL);
  if ( gst_element_link_many(self->ts_udp_src, self->ts_demux, NULL) != 0 )
    return 1;
  g_printerr("TwcStarDataBin %s Error: %s\n", self->name, "Elements could not be linked.");
  return 0;
}

/* ===========================================================================
 * FUNCTION : twc_star_data_bin_get_type
 * ADDRESS  : 0x0043fc1c .. 0x0043fc9e   (IDA ea 0x43fc1c)
 * SOURCE   : ../I2jGstLib/TwcStarDataBin.c:12   (CU ../I2jGstLib/TwcStarDataBin.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xea239
 * STATUS   : ok (hexrays)
 * SUMMARY  : G_DEFINE_TYPE-style lazy GType registration of "TwcStarDataBin"
 * ========================================================================= */
GType twc_star_data_bin_get_type(void)
{
  int v1;
  int v2;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v1 = g_intern_static_string("TwcStarDataBin");
    v2 = g_type_register_static_simple(80, v1, 72, twc_star_data_bin_class_intern_init, 152, twc_star_data_bin_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v2);
  }
  return g_define_type_id__volatile;
}

/* ===========================================================================
 * FUNCTION : twc_star_data_bin_new
 * ADDRESS  : 0x0043fca0 .. 0x0043fd32   (IDA ea 0x43fca0)
 * SOURCE   : ../I2jGstLib/TwcStarDataBin.c:19   (CU ../I2jGstLib/TwcStarDataBin.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xea317
 * STATUS   : ok (hexrays)
 * SUMMARY  : g_object_new(TWC_TYPE_STAR_DATA_BIN) constructor
 * ========================================================================= */
TwcStarDataBin * twc_star_data_bin_new(void)
{
  int v1;
  int v2;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v1 = g_intern_static_string("TwcStarDataBin");
    v2 = g_type_register_static_simple(80, v1, 72, twc_star_data_bin_class_intern_init, 152, twc_star_data_bin_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v2);
  }
  return g_object_new(g_define_type_id__volatile, 0);
}

/* ===========================================================================
 * FUNCTION : twc_star_data_bin_destroy
 * ADDRESS  : 0x0043fd34 .. 0x0043fd39   (IDA ea 0x43fd34)
 * SOURCE   : ../I2jGstLib/TwcStarDataBin.c:29   (CU ../I2jGstLib/TwcStarDataBin.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xea447
 * STATUS   : ok (hexrays)
 * SUMMARY  : g_object_unref(self) convenience (thunk)
 * ========================================================================= */
void twc_star_data_bin_destroy(TwcStarDataBin * self)
{
  g_object_unref((TwcBarAvBin *)self);
}

/* ===========================================================================
 * FUNCTION : twc_star_data_bin_install_star_pid
 * ADDRESS  : 0x0043fd3c .. 0x0043fd89   (IDA ea 0x43fd3c)
 * SOURCE   : ../I2jGstLib/TwcStarDataBin.c:37   (CU ../I2jGstLib/TwcStarDataBin.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xea498
 * STATUS   : ok (hexrays)
 * SUMMARY  : register one Star data PID + its TwcTsMpeFilter table (max 8)
 * ========================================================================= */
void twc_star_data_bin_install_star_pid(TwcStarDataBin * self, int pid, TwcTsMpeFilter * filters, int numFilters)
{
  int starDataPids;
  GstElement **v5;

  starDataPids = self->starDataPids;
  if ( starDataPids > 7 )
  {
    g_printerr("TwcStarDataBin: Too many star data pids\n");
  }
  else
  {
    v5 = &self->ts_demux + 3 * starDataPids;
    self->starDataPids = starDataPids + 1;
    v5[1] = (GstElement *)pid;
    v5[2] = (GstElement *)filters;
    v5[3] = (GstElement *)numFilters;
  }
}

/* ===========================================================================
 * FUNCTION : twc_star_data_bin_open
 * ADDRESS  : 0x0043fd8c .. 0x0043fd97   (IDA ea 0x43fd8c)
 * SOURCE   : ../I2jGstLib/TwcStarDataBin.c:61   (CU ../I2jGstLib/TwcStarDataBin.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xea52f
 * STATUS   : ok (hexrays)
 * SUMMARY  : tail-dispatch to the base-class _open vfunc (slot +17)
 * ========================================================================= */
gboolean twc_star_data_bin_open(TwcStarDataBin * self)
{
  return ((gboolean (*)(void))self->base.g_type_instance.g_class[17].g_type)();
}

/* ===========================================================================
 * FUNCTION : twc_star_data_bin_get_stats_ptr
 * ADDRESS  : 0x0043fd98 .. 0x0043fe2d   (IDA ea 0x43fd98)
 * SOURCE   : ../I2jGstLib/TwcStarDataBin.c:69   (CU ../I2jGstLib/TwcStarDataBin.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xea57d
 * STATUS   : ok (hexrays)
 * SUMMARY  : map a TwcStarDataBinStatsIx counter to the underlying TwcTsSrc counter (twc_ts_src_get_stats_ptr); a dummy counter for unknown ids
 * ========================================================================= */
guint32 * twc_star_data_bin_get_stats_ptr(TwcStarDataBin * self, TwcStarDataBinStatsIx ix)
{
  TwcTsSrc *ts_udp_src;
  guint32 *result;

  ts_udp_src = (TwcTsSrc *)self->ts_udp_src;
  switch ( ix )
  {
    case TwcStarDataBinStatsIx_TsInBits:
      result = twc_ts_src_get_stats_ptr(ts_udp_src, TwcTsSrcStatsIx_TsInBits);
      break;
    case TwcStarDataBinStatsIx_TsInBuffs:
      result = twc_ts_src_get_stats_ptr(ts_udp_src, TwcTsSrcStatsIx_TsInBuffs);
      break;
    case TwcStarDataBinStatsIx_TsInCcErrors:
      result = twc_ts_src_get_stats_ptr(ts_udp_src, TwcTsSrcStatsIx_TsInCcErrors);
      break;
    case TwcStarDataBinStatsIx_TsdCcErrors:
      result = twc_ts_src_get_stats_ptr(ts_udp_src, TwcTsSrcStatsIx_TsdCcErrors);
      break;
    case TwcStarDataBinStatsIx_TsdBitsGoodTx:
      result = twc_ts_src_get_stats_ptr(ts_udp_src, TwcTsSrcStatsIx_TsdBitsGoodTx);
      break;
    case TwcStarDataBinStatsIx_TsdNumGoodTx:
      result = twc_ts_src_get_stats_ptr(ts_udp_src, TwcTsSrcStatsIx_TsdNumGoodTx);
      break;
    default:
      result = &dummy0;
      break;
  }
  return result;
}

