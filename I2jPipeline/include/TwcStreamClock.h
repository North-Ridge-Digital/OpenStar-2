/* ===========================================================================
 * TwcStreamClock.h -- RECONSTRUCTED HEADER (refine pass over DWARF of
 *                     I2JPipeline.exe; original source
 *                     ../I2jGstLib/TwcStreamClock.h).
 *
 * Purpose in the pipeline
 * -----------------------
 * A GstSystemClock subclass ("twcstreamclock" element factory) whose readings
 * track the *broadcast* stream clock rather than the host clock: it reads its
 * time from a slave clock and applies a skew offset through the GstClock
 * calibration mapping (external = internal + skew).  TwcPcr feeds the
 * measured PCR skew here (twc_stream_clock_set_skew), and the pipeline
 * synchronizes on this clock so program timestamps (PTS) line up with the
 * incoming transport stream.
 *
 * Key data structures
 * -------------------
 * TwcStreamClock       -- instance: GstSystemClock parent + 4-byte private.
 * TwcStreamClockClass  -- class: GstSystemClockClass parent (+ padding).
 * TwcStreamClockPrivate-- instance-private (INCOMPLETE TYPE in DWARF; size 4
 *                         per g_type_class_add_private in the binary; one
 *                         member `slave' at +0 used by the .c -- see src/).
 *
 * GStreamer contract (element inventory)
 * --------------------------------------
 * Factory name : "twcstreamclock"   (gst_element_register in plugin_init)
 * Rank         : GST_RANK_NONE (0)
 * GType        : TwcStreamClock, derived from GST_TYPE_SYSTEM_CLOCK (registered
 *                via g_type_register_static_simple, class size 164,
 *                instance size 136).
 * Properties   : NONE (set/get_property exist only to emit
 *                G_OBJECT_WARN_INVALID_PROPERTY_ID for any id).
 * Signals      : none.
 * VMethods     : GstClockClass.get_internal_time is overridden to delegate to
 *                the slave clock; GObjectClass.finalize/set_property/
 *                get_property are chained/installed.
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcStreamClock.c (13 functions; the static
 *          twc_stream_clock_class_init at .c:52 was inlined and is restored
 *          in the .c)
 * Struct/prototype provenance comments below are DWARF decl_file:decl_line.
 * =========================================================================== */
#ifndef TWCSTREAMCLOCK_H_INCLUDED
#define TWCSTREAMCLOCK_H_INCLUDED

#include <glib.h>
#include <gst/gst.h>
#include <gst/gstclock.h>   /* GstSystemClock, GstClock */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

/* ../I2jGstLib/TwcStreamClock.h:24 -- incomplete type in DWARF (defined in
 * TwcStreamClock.c). */

/* ../I2jGstLib/TwcStreamClock.h:22 .. :29 */

/* ../I2jGstLib/TwcStreamClock.h:23 .. :41 */

/* GType of the class (def ../I2jGstLib/TwcStreamClock.c:37, ea 0x410950;
 * G_DEFINE_TYPE expansion). */
GType twc_stream_clock_get_type(void);

/* ../I2jGstLib/TwcStreamClock.h:55  (def ../I2jGstLib/TwcStreamClock.c:147,
 * ea 0x410a10) -- create a named TwcStreamClock with identity calibration. */
TwcStreamClock *twc_stream_clock_new(gchar *name);
/* ../I2jGstLib/TwcStreamClock.h:58  (def ../I2jGstLib/TwcStreamClock.c:164,
 * ea 0x410b4c) -- apply a skew offset (ns) to the clock's calibration
 * (external = internal + skew).  Called from TwcPcr_pcr_received. */
void twc_stream_clock_set_skew(TwcStreamClock *self, gint64 skew);
/* ../I2jGstLib/TwcStreamClock.h:61  (def ../I2jGstLib/TwcStreamClock.c:172,
 * ea 0x410bb4) -- attach the slave clock this clock reads its time from. */
void twc_stream_clock_set_slave(TwcStreamClock *self, GstClock *slave);
/* ../I2jGstLib/TwcStreamClock.h:64  (def ../I2jGstLib/TwcStreamClock.c:180,
 * ea 0x410bc4) -- make (control_it) or break the slave's gst_clock_set_master
 * link to this clock. */
void twc_stream_clock_set_slave_control(TwcStreamClock *self,
                                        gboolean control_it);

#endif /* TWCSTREAMCLOCK_H_INCLUDED */
