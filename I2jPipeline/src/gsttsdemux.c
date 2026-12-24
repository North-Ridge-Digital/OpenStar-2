/* gsttsdemux.c
 * ============================================================================
 * Static-plugin glue for the TWC-enhanced mpegtsdemux plugin bundle.
 *
 * Purpose in the pipeline: registers one GStreamer plugin,
 * "twcmpegtsdemux" ("mpegtsdemux w/twc enhancements"), whose plugin_init
 * chains the three element initializers of the vendored
 * I2jGstLib/mpegtsdemux module:
 *   gst_mpegtsbase_plugin_init  (mpegtsbase.c  - "twctsdemux" base class)
 *   gst_mpegtsparse_plugin_init (mpegtsparse.c - TS parser element)
 *   gst_ts_demux_plugin_init    (tsdemux.c     - TS demux element)
 * The combined element set feeds TwcTsEsSrc (which builds
 * twctssrc -> [queue] -> twctsdemux receive branches).
 *
 * GStreamer contract (plugin inventory as passed to
 * gst_plugin_register_static at 0x0045fd3c):
 *   name "twcmpegtsdemux", description "mpegtsdemux w/twc enhancements",
 *   version "0.0.1", license "LGPL", source "Twc", package
 *   "http://weather.com/", origin "origin" (the release string is the
 *   literal "origin" in this build).
 *
 * Traceability: binary I2JPipeline.exe, CU
 * ../I2jGstLib/mpegtsdemux/gsttsdemux.c, 2 functions at
 * 0x0045fcfc..0x0045fda7.  No companion header (plugin_init is file-local;
 * twc_mpegtsdemux_install is called from TwcGstPlugIns.c's installer list).
 * ============================================================================
 */

#include <glib.h>
#include <gst/gst.h>

/* element initializers of the three sibling CUs in mpegtsdemux/ */
extern gboolean gst_mpegtsbase_plugin_init(GstPlugin *plugin);   /* mpegtsbase.c */
extern gboolean gst_mpegtsparse_plugin_init(GstPlugin *plugin);  /* mpegtsparse.c */
extern gboolean gst_ts_demux_plugin_init(GstPlugin *plugin);     /* tsdemux.c */

/* ---------------------------------------------------------------------------
 * FUNCTION : plugin_init            (IDA-named plugin_init_6 in the export)
 * ADDRESS  : 0x0045fcfc .. 0x0045fd39   (IDA ea 0x45fcfc)
 * SOURCE   : gsttsdemux.c:31
 * SUMMARY  : Register base + parse + demux elements; TRUE only when all
 *            three succeed (short-circuit && chain).
 * ------------------------------------------------------------------------- */
static gboolean plugin_init(GstPlugin *plugin)
{
  return gst_mpegtsbase_plugin_init(plugin) != 0
      && gst_mpegtsparse_plugin_init(plugin) != 0
      && gst_ts_demux_plugin_init(plugin) != 0;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_mpegtsdemux_install
 * ADDRESS  : 0x0045fd3c .. 0x0045fda7   (IDA ea 0x45fd3c)
 * SOURCE   : gsttsdemux.c:52
 * SUMMARY  : gst_plugin_register_static() wrapper; logs to stderr on
 *            failure.  (Hex-Rays renders the string arguments with (int)
 *            casts -- register_static is varargs-free here; the casts are
 *            call-convention artifacts and are dropped.)
 * ------------------------------------------------------------------------- */
void twc_mpegtsdemux_install(void)
{
  if ( gst_plugin_register_static(
         1,                       /* GST_PLUGIN_DEFINE_FLAG_TWC-inlined rank arg */
         0,
         "twcmpegtsdemux",
         "mpegtsdemux w/twc enhancements",
         plugin_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install mpegtsdemux\n");
}
