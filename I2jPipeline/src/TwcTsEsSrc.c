/* TwcTsEsSrc.c
 * ============================================================================
 * TwcTsEsSrc GObject helper (TwcGstLib) -- TS receive branch builder.
 *
 * Purpose in the pipeline: builds the "twctssrc -> [queue] -> twctsdemux"
 * receive chain inside a GstBin (see include/TwcTsEsSrc.h), forwards demux
 * pad add/remove events to the owning decode bin through the client_cb
 * callback (TwcTsEsSrcCbp), auto-links the DPI (ATSC/SCTE-35 trigger) stream
 * to the DPI queue ghost pad ("dpi_src"), and hands out per-PID ghost pads
 * ("EsSrcPid_<pid>") for the elementary streams.  Star-data PIDs (MPE/Udp
 * overlays) are installed on TwcTsSrc before opening.
 *
 * Traceability: binary I2JPipeline.exe, CU ../I2jGstLib/TwcTsEsSrc.c,
 * 15 functions at 0x0045afe0..0x0045ba5a.  Original header: TwcTsEsSrc.h
 * (DWARF decl lines 25..159).  G_DEFINE_TYPE once-init boilerplate is elided
 * at cast sites (registration values in twc_ts_es_src_get_type).
 * ============================================================================
 */

#include <stdio.h>       /* sscanf (6.15.1 demux_remove_pad_cb) */
#include <string.h>
#include <glib.h>
#include <gst/gst.h>
#include "TwcTsEsSrc.h"
#include "TwcDecodeBin.h"
#include "TwcTsMpe.h"
#include "TwcTsSrc.h"    /* TwcTsSrc, twc_ts_src_install_udp_data_pid */
#include "TwcSys.h"
#include "I2jBuildConfig.h"  /* I2J_V615 */

static gpointer twc_ts_es_src_parent_class = NULL;
static volatile gsize g_define_type_id__volatile = 0;
static guint32 dummy0_46231;   /* stats dummy (single-member enum) */

static gboolean _open(TwcTsEsSrc *self);   /* vfunc (DWARF name _open) */
static void twc_ts_es_src_dispose(GObject *object);
static void twc_ts_es_src_finalize(GObject *object);

/* ---------------------------------------------------------------------------
 * FUNCTION : ts_es_src_cb
 * ADDRESS  : 0x0045afe0 .. 0x0045afe1   (IDA ea 0x45afe0)
 * SOURCE   : TwcTsEsSrc.c:108
 * SUMMARY  : Default client_cb: ignore all pad events.
 * ------------------------------------------------------------------------- */
static void ts_es_src_cb(unsigned char *client_ptr, TwcTsEsSrc *tdb,
                         int reason, TwcTsEsSrcCbp *prms)
{
  ;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_ts_es_src_init              (GObject instance init)
 * ADDRESS  : 0x0045afe4 .. 0x0045b00c   (IDA ea 0x45b004)
 * SOURCE   : TwcTsEsSrc.c:447
 * SUMMARY  : Defaults: name "Unnamed", empty suffix, null callback,
 *            useTsUdpQueue on, traceFlags = 1 (log pad add/remove).
 * ------------------------------------------------------------------------- */
static void twc_ts_es_src_init(TwcTsEsSrc *self)
{
  self->name = "Unnamed";
  self->sfx = "";                    /* .rdata 0x4A33B8 == "" */
  self->client_cb = ts_es_src_cb;
  self->useTsUdpQueue = 1;
  self->traceFlags = 1;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_ts_es_src_class_intern_init (GObject class init)
 * ADDRESS  : 0x0045b00c .. 0x0045b04b   (IDA ea 0x45b00c)
 * SOURCE   : TwcTsEsSrc.c:13
 * SUMMARY  : Install the `open` virtual (class slot +68) and chain
 *            dispose/finalize.
 * ------------------------------------------------------------------------- */
static void twc_ts_es_src_class_intern_init(gpointer klass)
{
  GObjectClass *gobject_class;

  twc_ts_es_src_parent_class = g_type_class_peek_parent(klass);
  gobject_class = (GObjectClass *)
      g_type_check_class_cast((GTypeClass *)klass, G_TYPE_OBJECT);
  ((TwcTsEsSrcClass *)klass)->open = _open;             /* +68 */
  gobject_class->dispose  = twc_ts_es_src_dispose;      /* +20 */
  gobject_class->finalize = twc_ts_es_src_finalize;     /* +24 */
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_ts_es_src_finalize
 * ADDRESS  : 0x0045b04c .. 0x0045b078   (IDA ea 0x45b04c)
 * SOURCE   : TwcTsEsSrc.c:419
 * SUMMARY  : Chain to GObject finalize, then TwcSys_RemoveDeadThreads().
 * ------------------------------------------------------------------------- */
static void twc_ts_es_src_finalize(GObject *object)
{
  GObjectClass *parent = (GObjectClass *)
      g_type_check_class_cast((GTypeClass *)twc_ts_es_src_parent_class,
                              G_TYPE_OBJECT);
  parent->finalize(object);
  TwcSys_RemoveDeadThreads();
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_ts_es_src_dispose
 * ADDRESS  : 0x0045b078 .. 0x0045b101   (IDA ea 0x45b078)
 * SOURCE   : TwcTsEsSrc.c:389
 * SUMMARY  : Disconnect the two demux signal handlers and unref self->bin.
 *            (Raw output reaches the fields through GObject offset puns;
 *            the DWARF field names are used here -- identical addresses.)
 * ------------------------------------------------------------------------- */
static void twc_ts_es_src_dispose(GObject *object)
{
  TwcTsEsSrc *self = (TwcTsEsSrc *)object;
  GObjectClass *parent;

  if ( self->bin != NULL )
  {
    if ( self->ts_demux_pad_added_cb_id != 0 )
    {
      g_signal_handler_disconnect(self->ts_demux,
                                  self->ts_demux_pad_added_cb_id);
      self->ts_demux_pad_added_cb_id = 0;
    }
    if ( self->ts_demux_pad_removed_cb_id != 0 )
    {
      g_signal_handler_disconnect(self->ts_demux,
                                  self->ts_demux_pad_removed_cb_id);
      self->ts_demux_pad_removed_cb_id = 0;
    }
    g_object_unref(self->bin);
    self->bin = NULL;
  }
  parent = (GObjectClass *)
      g_type_check_class_cast((GTypeClass *)twc_ts_es_src_parent_class,
                              G_TYPE_OBJECT);
  parent->dispose(object);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : demux_remove_pad_cb             (signal "pad-removed")
 * ADDRESS  : 0x0045b104 .. 0x0045b201   (IDA ea 0x45b104)
 * SOURCE   : TwcTsEsSrc.c:205
 * SUMMARY  : Classify the vanished pad from its name (video/audio/Dpi +
 *            pid) and report TwcTsEsSrcCbe_PadRemoved to the client.  A lost
 *            DPI pad additionally clears self->dpiLinked ("DPI unlinked.").
 * 6.15.1   : 0x0045c940 (TwcTsEsSrc.c:208..265): the event's pgm is taken
 *            from bcstPgm or the first bcstPgms entry, both printed; the
 *            trace line adds padType/pgm.  _open and the following functions
 *            are otherwise unchanged (+16 lines only).
 * ------------------------------------------------------------------------- */
static void demux_remove_pad_cb(GstElement *element, GstPad *pad, gpointer data)
{
  TwcTsEsSrc *self = (TwcTsEsSrc *)data;
  TwcTsEsSrcCbp cbp;
  gchar *name;

  cbp.PadRemoved.padType = TwcDecodeBinPt_;      /* "unknown" until parsed */
#if I2J_V615
  /* 6.15.1 0x45c95a, TwcTsEsSrc.c:214 -- pgm starts at 1 (movl $0x1) and is
   * filled in from bcstPgm / the first entry of bcstPgms below. */
  cbp.PadRemoved.pgm = 1;
#else
  cbp.PadRemoved.pgm = self->bcstPgm;
#endif
  cbp.PadRemoved.pid = -1;
  cbp.PadRemoved.pad = pad;
  name = (gchar *)gst_object_get_name((GstObject *)pad);
  TwcDecodeBinPadTypeAndPidFromName(name, (TwcDecodeBinPt *)&cbp,
                                    (int *)&cbp.PadRemoved.pid);

#if I2J_V615
  /* 6.15.1 0x45c990..0x45ca8f, TwcTsEsSrc.c:225..240 (16 lines added after
   * line 221; everything below moves +16, e.g. "DPI unlinked." 232 -> 248).
   * The removed pad's program number is now reported: single-program mode
   * uses self->bcstPgm, multi-program mode ("program-numbers" list) the first
   * number of self->bcstPgms.  Both are printed unconditionally with g_print
   * (not gated by traceFlags).  If sscanf matches nothing, first[0] is left
   * uninitialised, as in the binary.  INFERRED: local names (stack slots
   * 0x30..0x3c, four ints passed to sscanf). */
  if ( self->bcstPgm != 0 )
  {
    g_print("%s:  self->bcstPgm=%d\n", self->name, self->bcstPgm);
    cbp.PadRemoved.pgm = self->bcstPgm;
  }
  else if ( self->bcstPgms != NULL )
  {
    int first[4];
    int numprogs;

    numprogs = sscanf(self->bcstPgms, "%d,%d,%d,%d",
                      &first[0], &first[1], &first[2], &first[3]);
    g_print("%s:  self->bcstPgms=[%s] numprogs=%d first=%d\n",
            self->name, self->bcstPgms, numprogs, first[0]);
    cbp.PadRemoved.pgm = first[0];
  }

  if ( (self->traceFlags & 1) != 0 )
    g_printerr("%s:  A pad %s was removed padType=%d pgm=%d\n", self->name,
               name, (int)cbp.PadRemoved.padType, cbp.PadRemoved.pgm);
#else
  if ( (self->traceFlags & 1) != 0 )
    g_printerr("%s:  A pad %s was removed\n", self->name, name);
#endif

  if ( cbp.PadRemoved.padType == TwcDecodeBinPt_Dpi )
  {
    if ( self->dpiLinked == 0 )
    {
      cbp.PadRemoved.padType = TwcDecodeBinPt_;   /* ignore: never linked */
      g_free(name);
      return;
    }
    if ( (self->traceFlags & 1) != 0 )
      g_printerr("%s:  DPI unlinked.\n", self->name);
    self->dpiLinked = 0;
  }
  if ( cbp.PadRemoved.padType != TwcDecodeBinPt_ )
    self->client_cb(self->client_ptr, self, TwcTsEsSrcCbe_PadRemoved, &cbp);
  g_free(name);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : demux_new_pad_cb                (signal "pad-added")
 * ADDRESS  : 0x0045b204 .. 0x0045b3ec   (IDA ea 0x45b204)
 * SOURCE   : TwcTsEsSrc.c:116
 * SUMMARY  : Classify the new pad (name -> pad type + pid; caps -> "program"
 *            field) and report TwcTsEsSrcCbe_PadAdded to the client with the
 *            ghost pad to use.  A DPI pad is auto-linked to the DPI queue
 *            ("DPI linked." / "Couldn't link DPI to decoder chain, plr=%d")
 *            and self->dpi_out_pad is passed back as the event's pad.
 * NOTES    : gst_pad_link's two arguments are truncated in the raw output;
 *            the link is (new pad -> dpi queue sink pad) per the surrounding
 *            get_static_pad("sink") call.
 * ------------------------------------------------------------------------- */
static void demux_new_pad_cb(GstElement *element, GstPad *pad, gpointer data)
{
  TwcTsEsSrc *self = (TwcTsEsSrc *)data;
  TwcTsEsSrcCbp cbp;
  gchar *name;
  GstCaps *caps;

  cbp.PadAdded.padType = TwcDecodeBinPt_;        /* 3 = unknown */
  cbp.PadAdded.pgm = -1;
  cbp.PadAdded.pid = -1;
  cbp.PadAdded.pad = pad;
  name = (gchar *)gst_object_get_name((GstObject *)pad);
  TwcDecodeBinPadTypeAndPidFromName(name, (TwcDecodeBinPt *)&cbp,
                                    (int *)&cbp.PadAdded.pid);

  caps = gst_pad_get_current_caps(pad);
  if ( caps != NULL )
  {
    if ( (self->traceFlags & 1) != 0 )
    {
      gchar *caps_str = gst_caps_to_string(caps);
      g_printerr("%s:  A new pad %s was created, caps=%s\n",
                 self->name, name, caps_str);
      g_free(caps_str);
    }
    {
      GstStructure *s = gst_caps_get_structure(caps, 0);
      gst_structure_get_int(s, "program", &cbp.PadAdded.pgm);
    }
    gst_mini_object_unref((GstMiniObject *)caps);
  }

  if ( cbp.PadAdded.padType == TwcDecodeBinPt_Dpi )
  {
    GstPad *static_pad;
    GstPadLinkReturn plr;

    if ( self->dpiLinked != 0 || self->bcst_dpi == NULL )
    {
      cbp.PadAdded.padType = TwcDecodeBinPt_;     /* already have a DPI pad */
      g_free(name);
      return;
    }
    static_pad = gst_element_get_static_pad(self->bcst_dpi, "sink");
    plr = (GstPadLinkReturn)gst_pad_link(pad, static_pad);
    gst_object_unref((GstObject *)static_pad);
    if ( plr != 0 )
    {
      cbp.PadAdded.padType = TwcDecodeBinPt_;
      g_printerr("%s:  Couldn't link DPI to decoder chain, plr=%d\n",
                 self->name, (int)plr);
    }
    else
    {
      cbp.PadAdded.pad = self->dpi_out_pad;   /* hand back the ghost pad */
      self->dpiLinked = 1;
      if ( (self->traceFlags & 1) != 0 )
        g_printerr("%s:  DPI linked.\n", self->name);
    }
  }
  if ( cbp.PadAdded.padType != TwcDecodeBinPt_ )
    self->client_cb(self->client_ptr, self, TwcTsEsSrcCbe_PadAdded, &cbp);
  g_free(name);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : _open                           (vfunc `open`, DWARF _open)
 * ADDRESS  : 0x0045b3ec .. 0x0045b878   (IDA ea 0x45b3ec)
 * SOURCE   : TwcTsEsSrc.c:269
 * SUMMARY  : Build the receive chain: "twctsdemux" configured with either
 *            "program-numbers" (multi, self->bcstPgms) or "program-number"
 *            (single, self->bcstPgm), optional "dpi-pids" + DPI queue ghost
 *            pad, and "twctssrc" ("uri" = self->udpPath, optional
 *            "multicast-iface"/"multicast-src", "reuse"=1) with the
 *            star-data PIDs installed; then link
 *            [src -> [queue] ->] demux.  TRUE on success.  The ts_demux
 *            element is g_assert()ed non-NULL (line 291).
 * NOTES    : the raw output truncates one g_object_set vararg list
 *            ("buffer-size" value at TwcTsEsSrc.c:~330 is not recovered).
 * ------------------------------------------------------------------------- */
static gboolean _open(TwcTsEsSrc *self)
{
  GstElement *bin;
  char *n;
  int i;

  n = g_strdup_printf("%s%s", self->name, self->sfx);
  bin = gst_bin_new(n);
  g_free(n);
  self->bin = bin;
  g_object_ref_sink(bin);

  n = g_strdup_printf("%s%s", "ts_demux", self->sfx);
  self->ts_demux = gst_element_factory_make("twctsdemux", n);
  g_free(n);
  if ( self->ts_demux == NULL )
  {
    g_assertion_message_expr(0, "../I2jGstLib/TwcTsEsSrc.c", 291, "_open",
                             "self->ts_demux != 0");
    return twc_ts_es_src_get_type();    /* unreached (assert aborts) */
  }

  if ( self->bcstPgms != NULL )
    g_object_set(self->ts_demux, "program-numbers", self->bcstPgms, NULL);
  else
    g_object_set(self->ts_demux, "program-number", self->bcstPgm, NULL);

  self->ts_demux_pad_added_cb_id = g_signal_connect_data(
      self->ts_demux, "pad-added", demux_new_pad_cb, self, NULL, 0);
  self->ts_demux_pad_removed_cb_id = g_signal_connect_data(
      self->ts_demux, "pad-removed", demux_remove_pad_cb, self, NULL, 0);

  gst_bin_add((GstBin *)bin, self->ts_demux);

  if ( self->dpiInPids != NULL && *self->dpiInPids != 0 )
  {
    n = g_strdup_printf("%s%s", "bcst_dpi_queue", self->sfx);
    self->bcst_dpi_queue = gst_element_factory_make("queue", n);
    g_free(n);
    self->bcst_dpi = self->bcst_dpi_queue;
    g_object_set(self->ts_demux, "dpi-pids", self->dpiInPids, NULL);
    gst_bin_add_many((GstBin *)bin, self->bcst_dpi_queue, NULL);
    {
      GstPad *static_pad = gst_element_get_static_pad(self->bcst_dpi_queue,
                                                      "src");
      self->dpi_out_pad = (GstPad *)gst_ghost_pad_new("dpi_src", static_pad);
      gst_element_add_pad((GstElement *)bin, self->dpi_out_pad);
      gst_object_unref((GstObject *)static_pad);
    }
  }

  n = g_strdup_printf("%s%s", "ts_udp_src", self->sfx);
  self->ts_udp_src = gst_element_factory_make("twctssrc", n);
  g_free(n);

  for ( i = 0; self->starDataPids > i; ++i )
  {
    twc_ts_src_install_udp_data_pid((TwcTsSrc *)self->ts_udp_src,
                                    self->starDataPid[i].pid,
                                    self->starDataPid[i].filters,
                                    self->starDataPid[i].numFilters);
  }

  g_object_set(self->ts_udp_src, "uri", self->udpPath, NULL);
  if ( self->bcstInIf != NULL )
    g_object_set(self->ts_udp_src, "multicast-iface", self->bcstInIf, NULL);
  if ( self->bcstInSrc != NULL )
    g_object_set(self->ts_udp_src, "multicast-src", self->bcstInSrc, NULL);
  /* full list from the disassembly (Hex-Rays truncated it): 0x45cf55 (jr615) */
  g_object_set(self->ts_udp_src, "reuse", 1, "buffer-size", 6750000,
               "do-timestamp", 1, NULL);

  gst_bin_add((GstBin *)bin, self->ts_udp_src);

  if ( self->useTsUdpQueue != 0 )
  {
    n = g_strdup_printf("%s%s", "ts_udp_queue", self->sfx);
    self->ts_udp_queue = gst_element_factory_make("queue", n);
    g_free(n);
    gst_bin_add((GstBin *)bin, self->ts_udp_queue);
    if ( gst_element_link_many(self->ts_udp_src, self->ts_udp_queue,
                               self->ts_demux, NULL) != 0 )
      return 1;
  }
  else if ( gst_element_link_many(self->ts_udp_src, self->ts_demux, NULL) != 0 )
  {
    return 1;
  }
  g_printerr("TwcTsEsSrc %s Error: %s\n", self->name,
             "Elements could not be linked.");
  return 0;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_ts_es_src_get_type
 * ADDRESS  : 0x0045b878 .. 0x0045b8fa   (IDA ea 0x45b878)
 * SOURCE   : TwcTsEsSrc.c:13
 * SUMMARY  : G_DEFINE_TYPE accessor: "TwcTsEsSrc" under GObject (GType 80),
 *            class size 72, instance size 208.
 * ------------------------------------------------------------------------- */
GType twc_ts_es_src_get_type(void)
{
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    GType v = g_type_register_static_simple(
        80, g_intern_static_string("TwcTsEsSrc"),
        72, twc_ts_es_src_class_intern_init,
        208, (GInstanceInitFunc)twc_ts_es_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v);
  }
  return (GType)g_define_type_id__volatile;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_ts_es_src_new
 * ADDRESS  : 0x0045b8fc .. 0x0045b98e   (IDA ea 0x45b8fc)
 * SOURCE   : TwcTsEsSrc.c:20
 * SUMMARY  : g_object_new() of the type (DWARF return type TwcBarAvBin* is a
 *            stale prototype; the object is a TwcTsEsSrc).
 * ------------------------------------------------------------------------- */
TwcTsEsSrc *twc_ts_es_src_new(void)
{
  return (TwcTsEsSrc *)g_object_new(twc_ts_es_src_get_type(), NULL);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_ts_es_src_destroy
 * ADDRESS  : 0x0045b990 .. 0x0045b995   (IDA ea 0x45b990)
 * SOURCE   : TwcTsEsSrc.c:30
 * SUMMARY  : Unref the object (thunk).
 * ------------------------------------------------------------------------- */
void twc_ts_es_src_destroy(TwcTsEsSrc *self)
{
  g_object_unref(self);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_ts_es_src_get_pad
 * ADDRESS  : 0x0045b998 .. 0x0045b9f8   (IDA ea 0x45b998)
 * SOURCE   : TwcTsEsSrc.c:38
 * SUMMARY  : Wrap `pad` in a named ghost pad ("EsSrcPid_<pid>"), activate it
 *            and add it to the bin; returns the ghost pad.
 * ------------------------------------------------------------------------- */
GstPad *twc_ts_es_src_get_pad(TwcTsEsSrc *self, GstPad *pad, int pid)
{
  gchar *n = g_strdup_printf("EsSrcPid_%d", pid);
  GstPad *ghost = (GstPad *)gst_ghost_pad_new(n, pad);
  gst_pad_set_active(ghost, TRUE);   /* 0x45b9c5: push 1 */
  g_free(n);
  gst_element_add_pad(self->bin, (GstPad *)ghost);
  return ghost;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_ts_es_src_install_star_pid
 * ADDRESS  : 0x0045b9f8 .. 0x0045ba45   (IDA ea 0x45b9f8)
 * SOURCE   : TwcTsEsSrc.c:56
 * SUMMARY  : Register one star-data (MPE/Udp) PID + filter list for
 *            extraction; max 8 ("TwcTsEsSrc: Too many star data pids").
 * ------------------------------------------------------------------------- */
void twc_ts_es_src_install_star_pid(TwcTsEsSrc *self, int pid,
                                    TwcTsMpeFilter *filters, int numFilters)
{
  int ix = self->starDataPids;

  if ( ix > 7 )
  {
    g_printerr("TwcTsEsSrc: Too many star data pids\n");
  }
  else
  {
    self->starDataPid[ix].pid = pid;
    self->starDataPid[ix].filters = filters;
    self->starDataPid[ix].numFilters = numFilters;
    self->starDataPids = ix + 1;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_ts_es_src_open
 * ADDRESS  : 0x0045ba48 .. 0x0045ba53   (IDA ea 0x45ba48)
 * SOURCE   : TwcTsEsSrc.c:80
 * SUMMARY  : Dispatch the `open` virtual (class slot +68).
 * ------------------------------------------------------------------------- */
gboolean twc_ts_es_src_open(TwcTsEsSrc *self)
{
  return ((TwcTsEsSrcClass *)G_OBJECT_GET_CLASS(self))->open(self);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_ts_es_src_get_stats_ptr
 * ADDRESS  : 0x0045ba54 .. 0x0045ba5a   (IDA ea 0x45ba54)
 * SOURCE   : TwcTsEsSrc.c:88
 * SUMMARY  : Stats accessor; always the shared dummy slot in this build.
 * ------------------------------------------------------------------------- */
guint32 *twc_ts_es_src_get_stats_ptr(TwcTsEsSrc *self, TwcTsEsSrcStatsIx ix)
{
  return &dummy0_46231;
}
