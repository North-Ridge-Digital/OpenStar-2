/* ===========================================================================
 * TwcStreamClock.c -- GstSystemClock subclass that tracks the broadcast
 *                     stream clock ("twcstreamclock" element).
 *
 * Purpose in the pipeline
 * -----------------------
 * The pipeline synchronizes against the incoming broadcast, not the host
 * machine: TwcStreamClock exposes a GstClock whose time comes from a slave
 * clock (typically the system/monotonic clock) shifted by the measured PCR
 * skew (gst_clock_set_calibration with cexternal = skew).  TwcPcr pushes the
 * skew; an optional gst_clock_set_master link lets the slave clock follow
 * this one.
 *
 * GStreamer contract (element inventory)
 * --------------------------------------
 * Factory name : "twcstreamclock"   (gst_element_register in plugin_init)
 * Plugin       : static plugin "twcstreamclock", version 0.0.1, license LGPL,
 *                source "Twc", package "http://weather.com/", origin "origin"
 *                (gst_plugin_register_static in twc_stream_clock_install).
 * GType        : TwcStreamClock : GstSystemClock (class size 164, instance
 *                size 136; g_type_class_add_private 4 bytes).
 * Properties   : NONE -- set_property/get_property exist only to emit
 *                G_OBJECT_WARN_INVALID_PROPERTY_ID (raw g_log lines at
 *                ../I2jGstLib/TwcStreamClock.c:103 and :119).
 * Signals      : none.
 * VMethods     : GObjectClass: set_property, get_property, finalize;
 *                GstClockClass: get_internal_time (delegates to the slave).
 * Debug cat    : "twcstreamclock" (color 0,
 *                "TWC GstClock that tracks broadcast stream").
 *
 * Key data structures
 * -------------------
 * TwcStreamClock / TwcStreamClockClass (include/TwcStreamClock.h);
 * TwcStreamClockPrivate -- defined here (incomplete type in DWARF).
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcStreamClock.c (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcStreamClock.c (Hex-Rays 9.4 export)
 * The CU is G_DEFINE_TYPE_WITH_CODE boilerplate: the raw export shows the
 * type-registration block inlined into every caller of
 * twc_stream_clock_get_type(), and the static twc_stream_clock_class_init
 * (DWARF decl ../I2jGstLib/TwcStreamClock.c:52) inlined into
 * twc_stream_clock_class_intern_init; both are restored below (INFER: macro
 * reconstruction).  IDA labels parent_class_2 and
 * g_define_type_id__volatile_15825 map to the conventional
 * twc_stream_clock_parent_class / g_define_type_id__volatile.
 * Functions are __cdecl (dropped).  Hex-Rays' bogus (I2JPipeline *) casts on
 * format strings and (TwcOutMgr *)/(TwcCcQueue *) casts on GObject calls are
 * decompiler artifacts and are dropped.
 * =========================================================================== */

#include <glib.h>
#include <gst/gst.h>
#include <gst/gstclock.h>
#include "TwcStreamClock.h"

#define GST_CAT_DEFAULT twc_stream_clock_debug

/* Shared debug category (GST_DEBUG_CATEGORY_INIT expansion, see get_type and
 * plugin_init below). */
static GstDebugCategory *twc_stream_clock_debug;

/* ../I2jGstLib/TwcStreamClock.c (size 4 per g_type_class_add_private):
 * INFER: DWARF lost the body (incomplete type); usage in the .c shows exactly
 * one member at +0, the slave clock, spelled `slave' by the decompiler (the
 * umbrella copy carries the same INFERRED member).  Guarded by the umbrella's
 * TWCTAG macro (F1 dedupe). */
#ifndef TWCTAG__TwcStreamClockPrivate_DEFINED
#define TWCTAG__TwcStreamClockPrivate_DEFINED
struct _TwcStreamClockPrivate {
    GstClock * slave;      /* +0 clock this clock reads its time from */
};
#endif /* TWCTAG__TwcStreamClockPrivate_DEFINED */

/* Parent class pointer for the finalize chain-up (IDA: parent_class_2). */
static gpointer twc_stream_clock_parent_class;

/* The GType, registered once (G_DEFINE_TYPE_WITH_CODE machinery).
 * IDA: g_define_type_id__volatile_15825. */
static volatile gsize g_define_type_id__volatile;

/* CU-local declarations (DWARF decl lines; all but _install and _new are
 * file-static in the G_DEFINE_TYPE pattern). */
static void twc_stream_clock_class_intern_init(gpointer klass);   /* .c:37 */
static void twc_stream_clock_class_init(TwcStreamClockClass *klass); /* .c:52 */
static void twc_stream_clock_init(TwcStreamClock *self);          /* .c:73 */
static void twc_stream_clock_finalize(GObject *object);           /* .c:85 */
static void twc_stream_clock_set_property(GObject *object, guint prop_id,
                                          const GValue *value,
                                          GParamSpec *pspec);      /* .c:96 */
static void twc_stream_clock_get_property(GObject *object, guint prop_id,
                                          GValue *value,
                                          GParamSpec *pspec);      /* .c:112 */
static GstClockTime twc_stream_clock_get_internal_time(GstClock *clock); /* .c:128 */
static gboolean twc_stream_clock_plugin_init(GstPlugin *plugin);  /* .c:214 */
void twc_stream_clock_install(void);                              /* .c:227 */

/* Conventional G_DEFINE_TYPE cast helpers (INFER: original macro spellings
 * are not in DWARF). */
#define TWC_STREAM_CLOCK(o) \
  (G_TYPE_CHECK_INSTANCE_CAST((o), twc_stream_clock_get_type(), TwcStreamClock))
#define TWC_STREAM_CLOCK_CLASS(k) \
  (G_TYPE_CHECK_CLASS_CAST((k), twc_stream_clock_get_type(), TwcStreamClockClass))

/* ---------------------------------------------------------------------------
 * twc_stream_clock_class_intern_init  @ 0x4102f0 .. 0x41034a
 * (src ../I2jGstLib/TwcStreamClock.c:37)
 * G_DEFINE_TYPE class-intern hook: stash the parent class and run the class
 * initializer (twc_stream_clock_class_init below was inlined here).
 * --------------------------------------------------------------------------- */
static void twc_stream_clock_class_intern_init(gpointer klass)
{
  twc_stream_clock_parent_class = g_type_class_peek_parent(klass);
  twc_stream_clock_class_init((TwcStreamClockClass *)klass);
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_class_init  (src ../I2jGstLib/TwcStreamClock.c:52)
 * INFER: static class initializer, inlined into
 * twc_stream_clock_class_intern_init in the binary; body re-expanded from
 * that site.  Install the vfuncs; no properties are installed.
 * --------------------------------------------------------------------------- */
static void twc_stream_clock_class_init(TwcStreamClockClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS(klass);   /* raw: cast to GType
                                                          * 80 == G_TYPE_OBJECT */
  GstClockClass *gstclock_class = (GstClockClass *)klass;

  g_type_class_add_private(klass, sizeof(TwcStreamClockPrivate)); /* raw: 4 */
  gobject_class->finalize = twc_stream_clock_finalize;
  gobject_class->get_property = twc_stream_clock_get_property;
  gobject_class->set_property = twc_stream_clock_set_property;
  gstclock_class->get_internal_time = twc_stream_clock_get_internal_time;
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_plugin_init  @ 0x41034c .. 0x410450
 * (src ../I2jGstLib/TwcStreamClock.c:214)
 * Plugin init (passed to gst_plugin_register_static): create the debug
 * category and register the "twcstreamclock" element factory (rank NONE).
 * --------------------------------------------------------------------------- */
static gboolean twc_stream_clock_plugin_init(GstPlugin *plugin)
{
  GST_DEBUG_CATEGORY_INIT(twc_stream_clock_debug, "twcstreamclock", 0,
                          "TWC GstClock that tracks broadcast stream");
  return gst_element_register(plugin, "twcstreamclock", 0 /* GST_RANK_NONE */,
                              twc_stream_clock_get_type());
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_init  @ 0x410450 .. 0x41051d
 * (src ../I2jGstLib/TwcStreamClock.c:73)
 * Instance init: fetch the 4-byte instance-private struct.
 * --------------------------------------------------------------------------- */
static void twc_stream_clock_init(TwcStreamClock *self)
{
  self->priv = G_TYPE_INSTANCE_GET_PRIVATE(self, twc_stream_clock_get_type(),
                                           TwcStreamClockPrivate);
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_get_internal_time  @ 0x410520 .. 0x410608
 * (src ../I2jGstLib/TwcStreamClock.c:128)
 * GstClockClass.get_internal_time: the "internal" time of this clock is the
 * internal time of the slave clock (or 0 when no slave is attached).  The
 * calibration mapping (see twc_stream_clock_set_skew) then shifts it into
 * external/stream time.
 * --------------------------------------------------------------------------- */
static GstClockTime twc_stream_clock_get_internal_time(GstClock *clock)
{
  TwcStreamClock *self = TWC_STREAM_CLOCK(clock);
  GstClock *slave = self->priv->slave;

  if ( slave != NULL )
    return GST_CLOCK_GET_CLASS(slave)->get_internal_time(slave);
  return 0;
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_set_property  @ 0x410608 .. 0x410738
 * (src ../I2jGstLib/TwcStreamClock.c:96)
 * No properties exist on this class: every id is invalid (raw g_log warning
 * at line 103 == the G_OBJECT_WARN_INVALID_PROPERTY_ID macro).
 * --------------------------------------------------------------------------- */
static void twc_stream_clock_set_property(GObject *object, guint prop_id,
                                          const GValue *value,
                                          GParamSpec *pspec)
{
  G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_get_property  @ 0x410738 .. 0x410868
 * (src ../I2jGstLib/TwcStreamClock.c:112)
 * As set_property: no properties, every id is invalid (raw g_log warning at
 * line 119).
 * --------------------------------------------------------------------------- */
static void twc_stream_clock_get_property(GObject *object, guint prop_id,
                                          GValue *value, GParamSpec *pspec)
{
  G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_finalize  @ 0x410868 .. 0x410950
 * (src ../I2jGstLib/TwcStreamClock.c:85)
 * Chain up to the parent (GstSystemClock/GObject) finalize.  The 4-byte
 * private struct holds only the slave pointer and is owned by the GObject
 * private mechanism (nothing to free here).
 * --------------------------------------------------------------------------- */
static void twc_stream_clock_finalize(GObject *object)
{
  G_OBJECT_CLASS(twc_stream_clock_parent_class)->finalize(object);
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_get_type  @ 0x410950 .. 0x410a0d
 * (src ../I2jGstLib/TwcStreamClock.c:37)
 * G_DEFINE_TYPE_WITH_CODE expansion: register the type once against
 * GST_TYPE_SYSTEM_CLOCK (class size 164, instance size 136) and initialize
 * the debug category inside the once block (as inlined in the binary).
 * --------------------------------------------------------------------------- */
GType twc_stream_clock_get_type(void)
{
  if ( g_once_init_enter(&g_define_type_id__volatile) )
  {
    GType id;
    id = g_type_register_static_simple(
        gst_system_clock_get_type(),
        g_intern_static_string("TwcStreamClock"),
        sizeof(TwcStreamClockClass), twc_stream_clock_class_intern_init,
        sizeof(TwcStreamClock), twc_stream_clock_init,
        0 /* GTypeFlags */);
    GST_DEBUG_CATEGORY_INIT(twc_stream_clock_debug, "twcstreamclock", 0,
                            "TWC GstClock that tracks broadcast stream");
    g_once_init_leave(&g_define_type_id__volatile, id);
  }
  return g_define_type_id__volatile;
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_new  @ 0x410a10 .. 0x410b4c
 * (src ../I2jGstLib/TwcStreamClock.c:147)
 * Create a named TwcStreamClock with an identity calibration mapping.
 * INFER: g_object_new's varargs after the "name" property name were dropped
 * by the decompiler ("name", name, NULL); the calibration call's packed
 * 64-bit arguments decode to (0, 0, 1, 1).
 * --------------------------------------------------------------------------- */
TwcStreamClock *twc_stream_clock_new(gchar *name)
{
  TwcStreamClock *self;

  self = g_object_new(twc_stream_clock_get_type(), "name", name, NULL);
  gst_clock_set_calibration(GST_CLOCK(self), 0, 0, 1, 1);
  return self;
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_set_skew  @ 0x410b4c .. 0x410bb4
 * (src ../I2jGstLib/TwcStreamClock.c:164)
 * Shift this clock by `skew' ns via the calibration mapping:
 * external = internal + skew (rate 1/1).  Called from TwcPcr_pcr_received
 * with the negated accumulated PCR skew.
 * --------------------------------------------------------------------------- */
void twc_stream_clock_set_skew(TwcStreamClock *self, gint64 skew)
{
  gst_clock_set_calibration(GST_CLOCK(self), 0, skew, 1, 1);
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_set_slave  @ 0x410bb4 .. 0x410bc2
 * (src ../I2jGstLib/TwcStreamClock.c:172)
 * Attach the slave clock this clock delegates its internal time to.
 * --------------------------------------------------------------------------- */
void twc_stream_clock_set_slave(TwcStreamClock *self, GstClock *slave)
{
  self->priv->slave = slave;
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_set_slave_control  @ 0x410bc4 .. 0x410c3f
 * (src ../I2jGstLib/TwcStreamClock.c:180)
 * When the slave exists: set its sync timeout to 100 ms, set the flag bits
 * 0x1200 on the slave's GstObject.flags (as shipped; INFER: capability bits
 * the slave must advertise for master/slave operation) and make/break its
 * gst_clock_set_master() link to this clock.
 * --------------------------------------------------------------------------- */
void twc_stream_clock_set_slave_control(TwcStreamClock *self,
                                        gboolean control_it)
{
  GstClock *slave;
  GstClock *master;

  slave = self->priv->slave;
  if ( slave == NULL )
    return;
  gst_clock_set_timeout(slave, 100000000);   /* 100 ms */
  slave->object.flags |= 0x1200u;            /* raw: |= 0x1200 */
  if ( control_it != 0 )
    master = GST_CLOCK(self);
  else
    master = NULL;
  if ( gst_clock_set_master(slave, master) == 0 )
    g_printerr("twc_stream_clock_set_slave_control failed\n");
}

/* ---------------------------------------------------------------------------
 * twc_stream_clock_install  @ 0x410c40 .. 0x410cab
 * (src ../I2jGstLib/TwcStreamClock.c:227)
 * Register the static "twcstreamclock" plugin (version 0.0.1, LGPL, source
 * "Twc", package "http://weather.com/", origin "origin").  Called from the
 * application, not from TwcGstPlugIns_Install (no bit selects it there).
 * --------------------------------------------------------------------------- */
void twc_stream_clock_install(void)
{
  if ( gst_plugin_register_static(
         1, 0,
         "twcstreamclock",
         "TWC GstClock that tracks broadcast stream",
         twc_stream_clock_plugin_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install TwcStreamClock\n");
}
