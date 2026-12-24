/* TwcPadMonitor.h -- pad statistics probes (TwcPadMonitor / TwcPadMonitorMgr)
 * Light-weight instrumentation for the I2jPipeline console diagnostics ("probes",
 * "pools", "probeflags" debug commands feed TwcPadMonitorMgr_PrintStatsProbes /
 * TwcPadMonitor_PrintPools / TwcPadMonitorMgr_UpdateFlags).
 *
 * TwcPadMonitor is a plain struct (not a GObject; g_malloc0(64)) hung on a GstPad
 * via gst_pad_add_probe(pad, 144, TwcPadMonitor_probe, mon, 0):
 * mask 144 = GST_PAD_PROBE_TYPE_BUFFER (0x10) | GST_PAD_PROBE_TYPE_EVENT_DOWNSTREAM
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
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jGstLib/TwcPadMonitor.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <gst/gst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */



#ifndef TWCTAG__twcanon_4ee5_DEFINED
#define TWCTAG__twcanon_4ee5_DEFINED
struct _twcanon_4ee5 {  /* ../I2jGstLib/TwcPadMonitor.h:21 */
    const char * name;  /* +0 */
    int flags;  /* +4 */
    long long int pts_adj;  /* +8 */
    int buffers;  /* +16 */
    int pooled;  /* +20 */
    GstClockTime last_timestamp;  /* +24 */
    GstClockTime latency;  /* +32 */
    int last_buffers;  /* +40 */
    long long int last_refTime;  /* +48 */
    GstBufferPool * last_pool;  /* +56 */
};
#endif

#ifndef TWCTAG__twcanon_4fc1_DEFINED
#define TWCTAG__twcanon_4fc1_DEFINED
struct _twcanon_4fc1 {  /* ../I2jGstLib/TwcPadMonitor.h:51 */
    GstBin * bin;  /* +0 */
    int max_mons;  /* +4 */
    GSList * stats_probes;  /* +8 */
    TwcPadMonitor * * padMonitors;  /* +12 */
};
#endif



/* ---- public API (DWARF decl lines in comments) ---- */

extern TwcPadMonitor * TwcPadMonitorMgr_FindProbeByName(TwcPadMonitorMgr * self, const char * name);  /* ../I2jGstLib/TwcPadMonitor.c:350 */
extern void TwcPadMonitorMgr_Init(TwcPadMonitorMgr * self, int max_mons, GstBin * bin);  /* ../I2jGstLib/TwcPadMonitor.c:261 */
extern TwcPadMonitor * TwcPadMonitorMgr_InstallStatsProbe(TwcPadMonitorMgr * self, GstPad * pad, const char * name, int pid);  /* ../I2jGstLib/TwcPadMonitor.c:273 */
extern TwcPadMonitor * TwcPadMonitorMgr_InstallStatsProbeByBinAndName(TwcPadMonitorMgr * self, GstBin * bin, const char * eleName, const char * padName, const char * name, int pid);  /* ../I2jGstLib/TwcPadMonitor.c:317 */
extern TwcPadMonitor * TwcPadMonitorMgr_InstallStatsProbeByElement(TwcPadMonitorMgr * self, GstElement * elem, const char * padName, const char * name, int pid);  /* ../I2jGstLib/TwcPadMonitor.c:294 */
extern TwcPadMonitor * TwcPadMonitorMgr_InstallStatsProbeByName(TwcPadMonitorMgr * self, const char * eleName, const char * padName, const char * name, int pid);  /* ../I2jGstLib/TwcPadMonitor.c:334 */
extern void TwcPadMonitorMgr_PrintStatsProbes(TwcPadMonitorMgr * self);  /* ../I2jGstLib/TwcPadMonitor.c:369 */
extern void TwcPadMonitorMgr_UpdateFlags(TwcPadMonitorMgr * self, int set, int clear);  /* ../I2jGstLib/TwcPadMonitor.c:397 */
extern void TwcPadMonitor_Print(TwcPadMonitor * self, gint64 refTime);  /* ../I2jGstLib/TwcPadMonitor.c:225 (stack cdecl, verified at 0x402d74) */
extern void TwcPadMonitor_PrintPools(void);  /* ../I2jGstLib/TwcPadMonitor.c:52 */
extern GstPadProbeReturn TwcPadMonitor_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jGstLib/TwcPadMonitor.c:127 */

/* File-static in the original build (defined in TwcPadMonitor.c, not exported):
 *   Bp_Unregister
 */
