/* ===========================================================================
 * TwcPadMonitor.c -- TwcPadMonitor: per-pad buffer/event statistics probes + buffer-pool inventory for the 'pools'/'probes' console commands
 * Light-weight instrumentation for the I2jPipeline console diagnostics ("probes",
 * "pools", "probeflags" debug commands feed TwcPadMonitorMgr_PrintStatsProbes /
 * TwcPadMonitor_PrintPools / TwcPadMonitorMgr_UpdateFlags).
 *
 * TwcPadMonitor is a plain struct (not a GObject; g_malloc0(64)) hung on a GstPad
 * via gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER | GST_PAD_PROBE_TYPE_EVENT_UPSTREAM, TwcPadMonitor_probe, mon, 0):
 * mask 144 = GST_PAD_PROBE_TYPE_BUFFER (0x10) | GST_PAD_PROBE_TYPE_EVENT_UPSTREAM (0x80; the LATENCY event travels upstream)
 * (0x80).  Per monitored pad it keeps: name, flags (bit0=print every buffer,
 * bit1=quiet, bit2=apply clock offset), buffer count, pooled count, last pts,
 * last-print state, latency (from the GST_EVENT_LATENCY event: type word 56321).
 *
 * TwcPadMonitor_probe:
 *   * BUFFER probes update the running time and, when bit0 is set, print
 *     "Probe %s: pts=..., dts=..., dur=..., ff=..., rff=..." (the Y/N + T/B flag
 *     strings live at 0x48F0E4..0x48F0EB in the binary).
 *   * a running-time jump larger than 0x23C34600 - 100000000 ns prints
 *     "Time jump on %s, ...".
 *   * buffers are attributed to their GstBufferPool; pools are tracked in the
 *     global bp_hash under bp_lock with a weak ref (Bp_Unregister) so pool
 *     teardown cleans up.
 *
 * TwcPadMonitorMgr aggregates up to max_mons monitors (indexed by PID) plus a
 * GSList of all stats_probes. TwcPadMonitor_Print prints one monitor's row
 * (n, pooled, dt or absolute t, latency, delta, rate) and advances its
 * last-print snapshot.
 *
 * The time values are printed as %u:%02u:%02u.%09u by dividing the 64-bit ns
 * value by 0x3B9ACA00 (1e9), 0xDF8475800 (60e9), 0x34630B8A000 (3600e9); the
 * decompiler renders the 64-bit math with __PAIR64__ and _mm_* temporaries
 * (kept verbatim; see the [GST-DEBUG-GUARD]/Hex-Rays notes).
 *
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jGstLib/TwcPadMonitor.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/TwcPadMonitor.c
 * ========================================================================= */

#include <glib.h>
#include <gst/gst.h>
#include "TwcPadMonitor.h"

/* ../I2jGstLib/TwcPadMonitor.c:12/:13 -- external globals (DWARF), .bss
 * 0x4d7a54 / 0x4d7a50. */
GMutex bp_lock;
GHashTable *bp_hash;

/* Exported by the TWC build of libgstreamer-1.0 (in the shipped DLL's export
 * table and in our .def-generated import lib) but not declared by the
 * upstream 1.0.7 headers.  INFERRED: returns the pool's current buffer count
 * (used as an int multiplier with the config size at 0x40260c). */
extern guint gst_buffer_pool_get_cur_buffers(GstBufferPool *pool);

/* ---- file-static functions (forward declarations) ---- */

static void Bp_Unregister(gpointer data, GObject * where_the_object_was);  /* ../I2jGstLib/TwcPadMonitor.c:18 */

/* ===========================================================================
 * FUNCTION : Bp_Unregister
 * ADDRESS  : 0x00401f54 .. 0x00401f8a   (IDA ea 0x401f54)
 * SOURCE   : ../I2jGstLib/TwcPadMonitor.c:18   (CU ../I2jGstLib/TwcPadMonitor.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x5108
 * STATUS   : ok (hexrays)
 * SUMMARY  : GWeakNotify: drop a destroyed GstBufferPool from the global bp_hash
 * ========================================================================= */
static void Bp_Unregister(gpointer data, GObject * where_the_object_was)
{
  g_mutex_lock(&bp_lock);
  g_hash_table_remove(bp_hash, where_the_object_was);
  g_mutex_unlock(&bp_lock);
}

/* ===========================================================================
 * FUNCTION : TwcPadMonitor_probe
 * ADDRESS  : 0x00401f8c .. 0x004024d1   (IDA ea 0x401f8c)
 * SOURCE   : ../I2jGstLib/TwcPadMonitor.c:127   (CU ../I2jGstLib/TwcPadMonitor.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x51ba
 * STATUS   : ok (hexrays)
 * SUMMARY  : the pad probe: per-buffer accounting, optional buffer print, running-time jump detection, latency-event capture, buffer-pool registration with weak refs; returns GST_PAD_PROBE_OK
 * ========================================================================= */
GstPadProbeReturn TwcPadMonitor_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data)
{
  /* Rewritten from the disassembly (0x401f8c..0x4024d1). */
  TwcPadMonitor *self = (TwcPadMonitor *)user_data;
  GstBuffer *buffer;
  GstBufferPool *bp;
  GstClockTime t, last;
  const char *tff, *rff;
  GstEvent *ev;

  if ( info->type & GST_PAD_PROBE_TYPE_BUFFER )
  {
    buffer = GST_PAD_PROBE_INFO_BUFFER(info);
    if ( buffer == NULL )
      return GST_PAD_PROBE_OK;
    last = self->last_timestamp;
    t = GST_BUFFER_PTS(buffer);
    bp = buffer->pool;
    if ( self->flags & 4 )                       /* apply clock offset */
    {
      t += self->pts_adj;
      GST_BUFFER_PTS(buffer) = t;
    }
    ++self->buffers;
    if ( bp != NULL )
    {
      ++self->pooled;
      if ( bp != self->last_pool )
      {
        self->last_pool = bp;
        if ( GST_IS_BUFFER_POOL(bp) )
        {
          g_mutex_lock(&bp_lock);
          if ( bp_hash == NULL )
            bp_hash = g_hash_table_new_full(g_direct_hash, g_direct_equal, NULL, NULL);
          if ( !g_hash_table_contains(bp_hash, bp) )
          {
            g_hash_table_insert(bp_hash, bp, self);
            g_object_weak_ref(G_OBJECT(bp), Bp_Unregister, NULL);
          }
          g_mutex_unlock(&bp_lock);
        }
        else
        {
          g_printerr("not a pool\n");
        }
      }
    }
    /* running-time jump: |t - last| outside [-100 ms, +500 ms] (0x4021ac) */
    if ( last != 0 && !(self->flags & 2)
      && (guint64)(t - last + 100000000) > 600000000 )
      g_printerr("Time jump on %s, n=%d, from=%u:%02u:%02u.%09u to=%u:%02u:%02u.%09u\n",
                 self->name, self->buffers, GST_TIME_ARGS(last), GST_TIME_ARGS(t));
    if ( self->flags & 1 )
    {
      /* TWC buffer flags (GST_BUFFER_FLAG_LAST << 1 / << 2); strings at 0x48f0e4.. */
      rff = (GST_MINI_OBJECT_FLAGS(buffer) & 0x400000) ? "Y" : "N";
      tff = (GST_MINI_OBJECT_FLAGS(buffer) & 0x200000) ? "T" : "B";
      g_printerr("Probe %s: pts=%d(%d), dts=%d, dur=%d, ff=%s, rff=%s\n",
                 self->name,
                 (int)(GST_BUFFER_PTS(buffer) / 1000000),
                 (int)((GST_BUFFER_PTS(buffer) - self->last_timestamp) / 1000000),
                 (int)(GST_BUFFER_DTS(buffer) / 1000000),
                 (int)(GST_BUFFER_DURATION(buffer) / 1000000),
                 tff, rff);
    }
    self->last_timestamp = t;
  }
  else if ( info->type & GST_PAD_PROBE_TYPE_EVENT_UPSTREAM )   /* raw 0x402180: and $0x80 */
  {
    ev = GST_PAD_PROBE_INFO_EVENT(info);
    if ( ev != NULL && GST_EVENT_TYPE(ev) == GST_EVENT_LATENCY )   /* 0xdc01 */
      gst_event_parse_latency(ev, &self->latency);
  }
  return GST_PAD_PROBE_OK;
}

/* ===========================================================================
 * FUNCTION : TwcPadMonitor_PrintPools
 * ADDRESS  : 0x004024d4 .. 0x004026c6   (IDA ea 0x4024d4)
 * SOURCE   : ../I2jGstLib/TwcPadMonitor.c:52   (CU ../I2jGstLib/TwcPadMonitor.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x5430
 * STATUS   : ok (hexrays)
 * SUMMARY  : print the tracked GstBufferPool inventory table (min/max/size/N/MB) with a 'Total' row
 * ========================================================================= */
void TwcPadMonitor_PrintPools(void)
{
  /* Rewritten from the disassembly (0x4024d4..0x4026c6). */
  GList *keys, *l;
  GstBufferPool *bp;
  GstStructure *cfg;
  GstCaps *caps;
  guint size, min_buffers, max_buffers, cur_buffers;
  TwcPadMonitor *pm;
  int total_bytes;

  if ( bp_hash == NULL )
    return;
  g_mutex_lock(&bp_lock);
  keys = g_hash_table_get_keys(bp_hash);
  g_mutex_unlock(&bp_lock);
  if ( keys == NULL )
    return;
  g_printerr("        Pool                Probe         min max    size   N Total MB\n");
  g_printerr("-------------------- -------------------- --- --- _---___  __ -___.___\n");
  total_bytes = 0;
  for ( l = g_list_first(keys); l != NULL; l = l->next )
  {
    bp = (GstBufferPool *)l->data;
    if ( !GST_IS_BUFFER_POOL(bp) )
    {
      g_printerr("Not a pool\n");
      continue;
    }
    cfg = gst_buffer_pool_get_config(bp);
    gst_buffer_pool_config_get_params(cfg, &caps, &size, &min_buffers, &max_buffers);
    gst_structure_free(cfg);
    cur_buffers = gst_buffer_pool_get_cur_buffers(bp);
    g_mutex_lock(&bp_lock);
    pm = (TwcPadMonitor *)g_hash_table_lookup(bp_hash, bp);
    g_mutex_unlock(&bp_lock);
    g_printerr("%20s %20s %3d %3d %7d %3d %8.3f\n",
               GST_OBJECT_NAME(bp),
               pm != NULL ? pm->name : "?",
               min_buffers, max_buffers, size, cur_buffers,
               (double)(size * cur_buffers) * (1.0 / 1048576.0));   /* fmuls 2^-20 */
    total_bytes += size * cur_buffers;
  }
  g_list_free(keys);
  g_printerr("%20s %20s                     %8.3f\n", "Total", "",
             (1.0 / 1048576.0) * (double)total_bytes);
}

/* ===========================================================================
 * FUNCTION : TwcPadMonitor_Print
 * ADDRESS  : 0x004026c8 .. 0x00402942   (IDA ea 0x4026c8)
 * SOURCE   : ../I2jGstLib/TwcPadMonitor.c:225   (CU ../I2jGstLib/TwcPadMonitor.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x5553
 * STATUS   : ok (hexrays)
 * SUMMARY  : print one monitor's stats row (n, pooled, dt or t=hh:mm:ss.ns, latency, delta[, rate]) and snapshot the counters
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: void TwcPadMonitor_Print(TwcPadMonitor * self, gint64 refTime))
 * ========================================================================= */
void TwcPadMonitor_Print(TwcPadMonitor * self, gint64 refTime)
{
  /* Rewritten from the disassembly (0x4026c8..0x402942); plain cdecl
   * (self, refTime) as in the DWARF prototype -- the caller at 0x402d74
   * pushes (mon, lo, hi). */
  double dt, rate;
  int delta;

  if ( refTime > 0 )
  {
    dt = (double)(refTime - self->last_refTime) / 1000000000.0;
    delta = self->buffers - self->last_buffers;
    rate = dt > 0.0 ? delta / dt : 0.0;
    g_print("%20s: n=%6d, pooled=%6d, dt=%7.3f latency=%d ms., delta=%d (%3.1f/s)\n",
            self->name, self->buffers, self->pooled,
            (double)(gint64)(self->last_timestamp - refTime) / 1000000000.0,
            (int)(self->latency / 1000000),
            delta, rate);
    self->last_refTime = refTime;
    self->last_buffers = self->buffers;
  }
  else
  {
    delta = self->buffers - self->last_buffers;
    g_print("%20s: n=%6d, pooled=%6d, t=%u:%02u:%02u.%09u latency=%d ms., delta=%d\n",
            self->name, self->buffers, self->pooled,
            GST_TIME_ARGS(self->last_timestamp),
            (int)(self->latency / 1000000),
            delta);
    self->last_buffers = self->buffers;
  }
}

/* ===========================================================================
 * FUNCTION : TwcPadMonitorMgr_Init
 * ADDRESS  : 0x00402944 .. 0x00402979   (IDA ea 0x402944)
 * SOURCE   : ../I2jGstLib/TwcPadMonitor.c:261   (CU ../I2jGstLib/TwcPadMonitor.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x55c5
 * STATUS   : ok (hexrays)
 * SUMMARY  : zero-init a manager for max_mons PID-indexed monitors on a GstBin
 * ========================================================================= */
void TwcPadMonitorMgr_Init(TwcPadMonitorMgr * self, int max_mons, GstBin * bin)
{
  memset(self, 0, sizeof(TwcPadMonitorMgr));
  self->bin = bin;
  self->max_mons = max_mons;
  self->padMonitors = (TwcPadMonitor **)g_malloc0(4 * max_mons);
}

/* ===========================================================================
 * FUNCTION : TwcPadMonitorMgr_InstallStatsProbe
 * ADDRESS  : 0x0040297c .. 0x004029f0   (IDA ea 0x40297c)
 * SOURCE   : ../I2jGstLib/TwcPadMonitor.c:273   (CU ../I2jGstLib/TwcPadMonitor.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x56a9
 * STATUS   : ok (hexrays)
 * SUMMARY  : allocate a TwcPadMonitor on a pad, install the probe (mask 144), list + optional PID-index it
 * ========================================================================= */
TwcPadMonitor * TwcPadMonitorMgr_InstallStatsProbe(TwcPadMonitorMgr * self, GstPad * pad, const char * name, int pid)
{
  TwcPadMonitor *v4;

  v4 = (TwcPadMonitor *)g_malloc0(64);
  v4->name = name;
  self->stats_probes = (GSList *)g_slist_append(self->stats_probes, v4);
  gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER | GST_PAD_PROBE_TYPE_EVENT_UPSTREAM, TwcPadMonitor_probe, v4, NULL);
  if ( pid >= 0 && pid < self->max_mons )
    self->padMonitors[pid] = v4;
  return v4;
}

/* ===========================================================================
 * FUNCTION : TwcPadMonitorMgr_InstallStatsProbeByElement
 * ADDRESS  : 0x004029f0 .. 0x00402a98   (IDA ea 0x4029f0)
 * SOURCE   : ../I2jGstLib/TwcPadMonitor.c:294   (CU ../I2jGstLib/TwcPadMonitor.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x57d5
 * STATUS   : ok (hexrays)
 * SUMMARY  : same, resolving the pad by element + pad name first
 * ========================================================================= */
TwcPadMonitor * TwcPadMonitorMgr_InstallStatsProbeByElement(TwcPadMonitorMgr * self, GstElement * elem, const char * padName, const char * name, int pid)
{
  GstPad *static_pad;
  TwcPadMonitor *v6;

  if ( elem == NULL )
    return NULL;
  /* [INFERRED] decompiler cast noise (TwcOutMgrPadId) on the pad-name argument removed; gst_element_get_static_pad takes const gchar * */
  static_pad = gst_element_get_static_pad(elem, padName);
  if ( static_pad == NULL )
    return NULL;
  v6 = (TwcPadMonitor *)g_malloc0(64);
  v6->name = name;
  self->stats_probes = (GSList *)g_slist_append(self->stats_probes, v6);
  gst_pad_add_probe(static_pad, GST_PAD_PROBE_TYPE_BUFFER | GST_PAD_PROBE_TYPE_EVENT_UPSTREAM, TwcPadMonitor_probe, v6, NULL);
  if ( pid >= 0 && pid < self->max_mons )
    self->padMonitors[pid] = v6;
  gst_object_unref(static_pad);
  return v6;
}

/* ===========================================================================
 * FUNCTION : TwcPadMonitorMgr_InstallStatsProbeByBinAndName
 * ADDRESS  : 0x00402a98 .. 0x00402b5c   (IDA ea 0x402a98)
 * SOURCE   : ../I2jGstLib/TwcPadMonitor.c:317   (CU ../I2jGstLib/TwcPadMonitor.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x5904
 * STATUS   : ok (hexrays)
 * SUMMARY  : same, resolving the element by name inside a GstBin first
 * ========================================================================= */
TwcPadMonitor * TwcPadMonitorMgr_InstallStatsProbeByBinAndName(TwcPadMonitorMgr * self, GstBin * bin, const char * eleName, const char * padName, const char * name, int pid)
{
  GstElement *v6;
  GstPad *static_pad;
  TwcPadMonitor *v8;

  v6 = gst_bin_get_by_name(bin, eleName);
  if ( v6 == NULL )
    return NULL;
  static_pad = gst_element_get_static_pad(v6, padName);
  if ( static_pad != NULL )
  {
    v8 = (TwcPadMonitor *)g_malloc0(64);
    v8->name = name;
    self->stats_probes = (GSList *)g_slist_append(self->stats_probes, v8);
    gst_pad_add_probe(static_pad, GST_PAD_PROBE_TYPE_BUFFER | GST_PAD_PROBE_TYPE_EVENT_UPSTREAM, TwcPadMonitor_probe, v8, NULL);
    if ( pid >= 0 && pid < self->max_mons )
      self->padMonitors[pid] = v8;
    gst_object_unref(static_pad);
  }
  else
  {
    v8 = NULL;
  }
  gst_object_unref(v6);
  return v8;
}

/* ===========================================================================
 * FUNCTION : TwcPadMonitorMgr_InstallStatsProbeByName
 * ADDRESS  : 0x00402b5c .. 0x00402c1c   (IDA ea 0x402b5c)
 * SOURCE   : ../I2jGstLib/TwcPadMonitor.c:334   (CU ../I2jGstLib/TwcPadMonitor.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x5b26
 * STATUS   : ok (hexrays)
 * SUMMARY  : same, resolving the element by name inside the manager's bin
 * ========================================================================= */
TwcPadMonitor * TwcPadMonitorMgr_InstallStatsProbeByName(TwcPadMonitorMgr * self, const char * eleName, const char * padName, const char * name, int pid)
{
  GstElement *v5;
  GstPad *static_pad;
  TwcPadMonitor *v7;

  v5 = gst_bin_get_by_name(self->bin, eleName);
  if ( v5 == NULL )
    return NULL;
  static_pad = gst_element_get_static_pad(v5, padName);
  if ( static_pad != NULL )
  {
    v7 = (TwcPadMonitor *)g_malloc0(64);
    v7->name = name;
    self->stats_probes = (GSList *)g_slist_append(self->stats_probes, v7);
    gst_pad_add_probe(static_pad, GST_PAD_PROBE_TYPE_BUFFER | GST_PAD_PROBE_TYPE_EVENT_UPSTREAM, TwcPadMonitor_probe, v7, NULL);
    if ( pid >= 0 && pid < self->max_mons )
      self->padMonitors[pid] = v7;
    gst_object_unref(static_pad);
  }
  else
  {
    v7 = NULL;
  }
  gst_object_unref(v5);
  return v7;
}

/* ===========================================================================
 * FUNCTION : TwcPadMonitorMgr_FindProbeByName
 * ADDRESS  : 0x00402c1c .. 0x00402c63   (IDA ea 0x402c1c)
 * SOURCE   : ../I2jGstLib/TwcPadMonitor.c:350   (CU ../I2jGstLib/TwcPadMonitor.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x5d2b
 * STATUS   : ok (hexrays)
 * SUMMARY  : linear search of stats_probes by monitor name
 * ========================================================================= */
TwcPadMonitor * TwcPadMonitorMgr_FindProbeByName(TwcPadMonitorMgr * self, const char * name)
{
  GSList *stats_probes;
  TwcPadMonitor *data;

  stats_probes = self->stats_probes;
  if ( stats_probes == NULL )
    return NULL;
  while ( 1 )
  {
    data = (TwcPadMonitor *)stats_probes->data;
    if ( strcmp(name, *(const char **)stats_probes->data) == 0 )
      break;
    stats_probes = stats_probes->next;
    if ( stats_probes == NULL )
      return NULL;
  }
  return data;
}

/* ===========================================================================
 * FUNCTION : TwcPadMonitorMgr_PrintStatsProbes
 * ADDRESS  : 0x00402c64 .. 0x00402db6   (IDA ea 0x402c64)
 * SOURCE   : ../I2jGstLib/TwcPadMonitor.c:369   (CU ../I2jGstLib/TwcPadMonitor.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x5dbf
 * STATUS   : ok (hexrays)
 * SUMMARY  : print 'Clock Time' from the pipeline clock, then every monitor's row
 * ========================================================================= */
void TwcPadMonitorMgr_PrintStatsProbes(TwcPadMonitorMgr * self)
{
  /* Rewritten from the disassembly (0x402c64..0x402db6). */
  GstClockTime now;
  GstClock *clock;
  GSList *l;

  if ( self->bin == NULL )
    return;
  clock = GST_ELEMENT_CLOCK(self->bin);
  if ( clock != NULL )
  {
    now = gst_clock_get_time(clock);
    g_print("Clock Time:    %u:%02u:%02u.%09u\n", GST_TIME_ARGS(now));
  }
  else
  {
    now = 0;
  }
  for ( l = self->stats_probes; l != NULL; l = l->next )
    TwcPadMonitor_Print((TwcPadMonitor *)l->data, (gint64)now);
}

/* ===========================================================================
 * FUNCTION : TwcPadMonitorMgr_UpdateFlags
 * ADDRESS  : 0x00402db8 .. 0x00402de6   (IDA ea 0x402db8)
 * SOURCE   : ../I2jGstLib/TwcPadMonitor.c:397   (CU ../I2jGstLib/TwcPadMonitor.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x5e8a
 * STATUS   : ok (hexrays)
 * SUMMARY  : flags = ~clear & (set | flags) across all monitors (console 'probeflags' command)
 * ========================================================================= */
void TwcPadMonitorMgr_UpdateFlags(TwcPadMonitorMgr * self, int set, int clear)
{
  GSList *i;

  for ( i = self->stats_probes; i != NULL; i = i->next )
    ((TwcPadMonitor *)i->data)->flags = ~clear & (set | ((TwcPadMonitor *)i->data)->flags);
}


/* [ARG-COUNT-NOT-RECOVERED] calls wrapped in an old-style () cast where the visible argument list contradicts the DWARF prototype: TwcPadMonitor_Print, gst_object_unref (scripts/group0_refine.py wrap_degenerate_calls) */
