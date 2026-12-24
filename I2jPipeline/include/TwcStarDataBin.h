/* TwcStarDataBin.h -- Star-data receive bin (twctssrc -> fakesink)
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
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jGstLib/TwcStarDataBin.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <gst/gst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */











#ifndef TWCTAG__twcanon_e9156_DEFINED
#define TWCTAG__twcanon_e9156_DEFINED
struct _twcanon_e9156 {  /* ../I2jGstLib/TwcStarDataBin.h:45 */
    int pid;  /* +0 */
    TwcTsMpeFilter * filters;  /* +4 */
    int numFilters;  /* +8 */
};
#endif






/* ---- public API (DWARF decl lines in comments) ---- */

extern void twc_star_data_bin_destroy(TwcStarDataBin * self);  /* ../I2jGstLib/TwcStarDataBin.c:29 */
extern guint32 * twc_star_data_bin_get_stats_ptr(TwcStarDataBin * self, TwcStarDataBinStatsIx ix);  /* ../I2jGstLib/TwcStarDataBin.c:69 */
extern GType twc_star_data_bin_get_type(void);  /* ../I2jGstLib/TwcStarDataBin.c:12 */
extern void twc_star_data_bin_install_star_pid(TwcStarDataBin * self, int pid, TwcTsMpeFilter * filters, int numFilters);  /* ../I2jGstLib/TwcStarDataBin.c:37 */
extern TwcStarDataBin * twc_star_data_bin_new(void);  /* ../I2jGstLib/TwcStarDataBin.c:19 */
extern gboolean twc_star_data_bin_open(TwcStarDataBin * self);  /* ../I2jGstLib/TwcStarDataBin.c:61 */

/* File-static in the original build (defined in TwcStarDataBin.c, not exported):
 *   _open, twc_star_data_bin_class_intern_init, twc_star_data_bin_dispose, twc_star_data_bin_finalize, twc_star_data_bin_init
 */
