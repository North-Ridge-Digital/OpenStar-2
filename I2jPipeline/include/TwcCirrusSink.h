/* TwcCirrusSink.h -- reconstructed from DWARF (original:
 * ../I2jGstLib/TwcCirrusSink.h, decl lines 35..76).
 *
 * Purpose: "twccirrussink" GStreamer sink (GstBaseSink subclass) that hands
 * composited video (and optionally PCM audio) to the IntelliStar 2 "Cirrus"
 * output card through the TS_II_BUS "Blender" kernel driver
 * (CreateFileA("\\\\.\\TS_II_BUS\\Blender") + DeviceIoControl).  render()
 * exchanges frame buffers with the driver (IOCTLs 0x222482 get-frame,
 * 0x222485 send-frame, 0x22248A blender-start) and carries the TsiiUserFrame
 * wire structure; it tracks launch margin / skips / waits statistics and can
 * dump raw PCM to "Audio.pcm" via the debug-str command.
 *
 * GStreamer contract (element "twccirrussink", plugin "twccirrussink",
 * static init cirrussink_init / install twc_cirrus_sink_install):
 *   metadata : long-name "Cirrus Sink", class "Sink",
 *              description "Sink for Cirrus Card",
 *              author "Michael Rubinstein",
 *   pads     : one sink pad from static template `sinktemplate`,
 *   vfuncs   : render / event / query (GstBaseSink), change_state
 *              (GstElement), set_property / get_property / finalize
 *              (GObject), handoff + preroll_handoff slots in the class
 *              struct are present (from a basesink template lineage) but
 *              unreferenced in this CU,
 *   properties (prop_id 1/2):
 *     "discard"    boolean, default FALSE, flags 227 -- drop rendered frames
 *     "debug-str"  string, default "" (empty .rdata string at 0x491160),
 *                  flags 2 -- "debug command" console: `dump` (print stats),
 *                  `drop <n>` (set drop_frames), `too_late <n>` (set
 *                  too_late threshold in ms), `audfile` (toggle Audio.pcm
 *                  capture); anything else prints "Unknown cmd".
 *
 * Binary traceability: I2JPipeline.exe, CU ../I2jGstLib/TwcCirrusSink.c
 * (13 functions at 0x0040db14..0x0040f197).  Instance "struct _TwcCirrusSink"
 * (size 552) / class "struct _TwcCirrusSinkClass" (size 408) offsets are
 * DWARF-exact below.
 */
#ifndef TWC_CIRRUS_SINK_H
#define TWC_CIRRUS_SINK_H

#include <glib.h>
#include <gst/gst.h>
#include <gst/base/gstbasesink.h>
#include <windows.h>   /* HANDLE, VideoGetParams/TsiiUserFrame are TS_II_BUS
                        * driver types (tsii_user_msg_structure.h)           */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif


/* TS_II_BUS Blender frame descriptor (common/src/messages/
 * tsii_user_msg_structure.h -- not part of this reconstruction's include
 * set).  DWARF gives VideoGetParams size 8 (carried as two opaque words) and
 * TsiiUserFrame only as a pointer. */



/* --- API ----------------------------------------------------------------- */
GType twc_cirrus_sink_get_type(void);
void  twc_cirrus_sink_install(void);                    /* static plugin glue */
void  TwcCirrusSink_SetFlashPop(TwcCirrusSink *self, gboolean flashPopMode);

#ifdef __cplusplus
}
#endif
#endif /* TWC_CIRRUS_SINK_H */
