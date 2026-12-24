/* ===========================================================================
 * TwcTsMuxEss.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *                  I2JPipeline.exe; original source
 *                  ../I2jGstLib/TwcTsMuxEss.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * One encoder-output leg of the IntelliStar 2 HD head-end: a TwcEss
 * ("elementary stream source") implementation that builds and owns the
 * output chain of one encoder instance --
 *   twcmpegtsmux ("enc_mux_<n>") -> queue ("enc_ts_queue_<n>") ->
 *   [rtpmp2tpay ("enc_ts_pay_<n>") ->] (udpsink|twcudpsink|filesink)
 * ("enc_udp_<n>" / "enc_file_sink_<n>"), plus the DPI/SCTE-35 side chain
 *   (external) -> tee ("enc_dpi_tee_<n>") -> queue ("enc_dpi_queue_<n>")
 *        -> mux request pad "dpi_0", and in dual-DPI mode a second
 *          queue ("enc_dpi_queue_dupe_<n>") -> mux request pad "dpi_1".
 * Each mux sink pad is named "sink_<pid>" and recorded in the mux's
 * "prog-map" GstStructure (pad name -> program number).
 *
 * Key data structures
 * -------------------
 * TwcTsMuxEss       -- the leg: TwcEss base + UDP/file destination config,
 *                      DPI config and the owned element pointers.
 * TwcTsMuxEssClass  -- TwcEssClass with the six ESS vfuncs overridden.
 * TwcTsMuxEssDest   -- output destination selector.
 *
 * GStreamer contract
 * ------------------
 * This module defines no element of its own (GType TwcTsMuxEss derives from
 * TwcEss, a plain GObject); it instantiates standard elements plus the TWC
 * "twcmpegtsmux" (props: prog-map, dpi-immediate, dpi-duration, dpi-pids) and
 * "twcudpsink" (opt bit 0x4 selects it over the stock "udpsink"; the mux
 * instance name convention "enc_*_<n>" matches resources/props.cfg).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcTsMuxEss.c (11 functions; the static
 *          twc_ts_mux_ess_class_init at .c:488 was inlined into
 *          twc_ts_mux_ess_class_intern_init and is restored in the .c)
 * Struct/prototype provenance comments below are DWARF decl_file:decl_line.
 * =========================================================================== */
#ifndef TWCTSMUXESS_H_INCLUDED
#define TWCTSMUXESS_H_INCLUDED

#include <glib.h>
#include <gst/gst.h>
#include "TwcEss.h"       /* TwcEss/TwcEssClass/TwcEssPadId (../I2jGstLib/TwcEss.h) */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* ../I2jGstLib/TwcTsMuxEss.h:32 .. :39 */

/* ../I2jGstLib/TwcTsMuxEss.h:70 */

/* ../I2jGstLib/TwcTsMuxEss.h:111 */

/* GType (def ../I2jGstLib/TwcTsMuxEss.c:12, ea 0x44a140). */
GType twc_ts_mux_ess_get_type(void);

/* ../I2jGstLib/TwcTsMuxEss.h:117  (def ../I2jGstLib/TwcTsMuxEss.c:19,
 * ea 0x44a1cc) -- create one leg; pgm_map starts as an empty structure named
 * "pgm-map". */
TwcTsMuxEss *twc_ts_mux_ess_new(void);

#endif /* TWCTSMUXESS_H_INCLUDED */
