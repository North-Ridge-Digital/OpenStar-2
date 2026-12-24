/* ===========================================================================
 * TwcInputSelector.c -- twc-input-selector GStreamer element: N-to-1 input stream selector with timed switching, sticky-event forwarding and buffer caching
 * GStreamer element "twc-input-selector" ("An input stream selector element",
 * origin http://weather.com/): a fork/extension of the gst-plugins-base
 * inputselector, with TWC additions for frame-accurate switches between the
 * broadcast/file/graphics legs of the pipeline.
 *
 * Two GTypes: TwcInputSelector (the element) and TwcSelectorPad (its request
 * pads). Public control API (also reachable from I2jPipeline's console):
 *     TwcInputSelector_TimedSwitch(sel, pad, switch_time)  -- switch at running time
 *     TwcInputSelector_TimedSwitchPending(sel)            -- query pending switch
 *     TwcInputSelector_SwitchNextFrom(sel, from_pad)      -- advance to the next pad
 *     TwcInputSelector_FlushPad(sel, pad, flush)          -- flush control
 *
 * ELEMENT PROPERTIES (element, PROP_* ids from the file-local enum, DWARF):
 *     n-pads        (PROP_N_PADS,        uint  ro)  "Number of Pads"
 *     active-pad    (PROP_ACTIVE_PAD,    object)    "Active pad"
 *     sync-streams  (PROP_SYNC_STREAMS,  boolean, default TRUE)  "Sync Streams"
 *     sync-mode     (PROP_SYNC_MODE,     enum, default 0)  "Sync mode"
 *                   (GstInputSelectorSyncMode, TwcInputSelector.h:66)
 *     cache-buffers (PROP_CACHE_BUFFERS, boolean, default FALSE) "Cache Buffers"
 *
 * PAD PROPERTIES (TwcSelectorPad, PROP_PAD_* ids):
 *     running-time (PROP_PAD_RUNNING_TIME) running time of the pad
 *     tags         (PROP_PAD_TAGS, boxed)  "Tags"
 *     active       (PROP_PAD_ACTIVE, boolean, default FALSE) "Active"
 *     always-ok    (PROP_PAD_ALWAYS_OK, boolean, default TRUE) "Always OK"
 *
 * SIGNALS (file-local SIGNAL_* enum):
 *     "block"  (SIGNAL_BLOCK)  -- emitted around blocking/switch transitions
 *     "switch" (SIGNAL_SWITCH) -- emitted when the active pad changes
 *
 * Buffer flow: gst_selector_pad_chain on each sink pad; non-active pads cache
 * buffers ("Cache Buffers" mode: gst_selector_pad_cache_buffer, "Freeing cached
 * buffers", gst_input_selector_cleanup_old_cached_buffers) so the switch can
 * replay from cache without a gap. gst_input_selector_wait_running_time blocks
 * pushing until the pad's running time catches up ("running time: ..." /
 * "peer latency min/max..." debug). Sticky events are re-sent per pad
 * (forward_sticky_events / gst_selector_pad_iterate_linked_pads); latency is
 * aggregated through the gst_input_selector_query path. TwcEvtFwd_EvalEventType
 * classifies GstEventTypes into the TwcEvtFwd forwarding policy
 * (TwcEvtFwd_ShouldFwd).
 *
 * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,
 * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:
 *   ../I2jGstLib/TwcInputSelector.c
 * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.
 * Types are normalized to GLib spellings; DWARF names kept; renamed
 * Hex-Rays temporaries only where marked [INFERRED]. Raw output:
 *   decomp_raw/hd/TwcInputSelector.c
 * ========================================================================= */

#include <glib.h>
#include <gst/gst.h>
#include "TwcInputSelector.h"

/* ---- file-scope objects (DWARF DW_TAG_variable) ---- */

/* gst_input_selector_sync_mode_get_type (:67, inlined into class_init), as
 * upstream input-selector; block statics type (:69, .bss) and data (:70,
 * .rdata 0x498d60, values read from the exe). */
static GType gst_input_selector_sync_mode_get_type(void)
{
  static GType type = 0;
  static const GEnumValue data[] = {
    { 0, "Sync using the current active segment", "active-segment" },
    { 1, "Sync using the clock", "clock" },
    { 0, NULL, NULL }
  };

  if (!type)
    type = g_enum_register_static("TwcInputSelectorSyncMode", data);
  return type;
}
static volatile gsize g_define_type_id__volatile;  /* DWARF None:1260  */
/* G_DEFINE_TYPE storage of TwcSelectorPad (:225, .bss 0x4d53c0); the element's
 * (:1260) is 0x4d53c4.  Hex-Rays named both g_define_type_id__volatile. */
static volatile gsize selector_pad_type_id;
static GstDebugCategory * input_selector_debug;  /* DWARF None:62  */
/* gst_input_selector_sink_factory (TwcInputSelector.c:92, .data 0x48d580) */
static GstStaticPadTemplate gst_input_selector_sink_factory = GST_STATIC_PAD_TEMPLATE("sink_%u", GST_PAD_SINK, GST_PAD_REQUEST,
    GST_STATIC_CAPS_ANY);
/* gst_input_selector_src_factory (TwcInputSelector.c:98, .data 0x48d5c0) */
static GstStaticPadTemplate gst_input_selector_src_factory = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS_ANY);
static guint gst_input_selector_signals[2];  /* DWARF None:135  */
static gpointer gst_selector_pad_parent_class;  /* DWARF None:225  */
static gpointer parent_class;  /* DWARF None:1260  */

/* ---- file-static functions (forward declarations) ---- */

static gboolean forward_sticky_events(GstPad * sinkpad, GstEvent * * event, gpointer user_data);  /* ../I2jGstLib/TwcInputSelector.c:812 */
static GstPad *gst_input_selector_activate_sinkpad(TwcInputSelector *sel, GstPad *pad);  /* ../I2jGstLib/TwcInputSelector.c:1728 */
static void gst_input_selector_active_pad_changed(TwcInputSelector * sel, GParamSpec * pspec, gpointer user_data);  /* ../I2jGstLib/TwcInputSelector.c:1517 */
static gint64 gst_input_selector_block(TwcInputSelector * self);  /* ../I2jGstLib/TwcInputSelector.c:1895 */
static GstStateChangeReturn gst_input_selector_change_state(GstElement * element, GstStateChange transition);  /* ../I2jGstLib/TwcInputSelector.c:1855 */
static void gst_input_selector_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcInputSelector.c:1260 */
static void gst_input_selector_dispose(GObject * object);  /* ../I2jGstLib/TwcInputSelector.c:1398 */
static gboolean gst_input_selector_event(GstPad * pad, GstObject * parent, GstEvent * event);  /* ../I2jGstLib/TwcInputSelector.c:1583 */
static void gst_input_selector_finalize(GObject * object);  /* ../I2jGstLib/TwcInputSelector.c:1410 */
static void gst_input_selector_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcInputSelector.c:1527 */
static void gst_input_selector_init(TwcInputSelector * sel);  /* ../I2jGstLib/TwcInputSelector.c:1370 */
static gboolean gst_input_selector_query(GstPad * pad, GstObject * parent, GstQuery * query);  /* ../I2jGstLib/TwcInputSelector.c:1643 */
static void gst_input_selector_release_pad(GstElement * element, GstPad * pad);  /* ../I2jGstLib/TwcInputSelector.c:1808 */
static GstPad * gst_input_selector_request_new_pad(GstElement * element, GstPadTemplate * templ, const gchar * unused, const GstCaps * caps);  /* ../I2jGstLib/TwcInputSelector.c:1761 */
static gboolean gst_input_selector_set_active_pad(TwcInputSelector *self, GstPad *pad);  /* ../I2jGstLib/TwcInputSelector.c:1423 */
static void gst_input_selector_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcInputSelector.c:1462 */
static GstFlowReturn gst_selector_pad_chain(GstPad * pad, GstObject * parent, GstBuffer * buf);  /* ../I2jGstLib/TwcInputSelector.c:1003 */
static void gst_selector_pad_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcInputSelector.c:225 */
static gboolean gst_selector_pad_event(GstPad * pad, GstObject * parent, GstEvent * event);  /* ../I2jGstLib/TwcInputSelector.c:500 */
static void gst_selector_pad_finalize(GObject * object);  /* ../I2jGstLib/TwcInputSelector.c:319 */
static void gst_selector_pad_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcInputSelector.c:351 */
static int gst_selector_pad_get_running_time(TwcSelectorPad *pad);  /* ../I2jGstLib/TwcInputSelector.c:387 */
static void gst_selector_pad_init(TwcSelectorPad * pad);  /* ../I2jGstLib/TwcInputSelector.c:312 */
static GstIterator * gst_selector_pad_iterate_linked_pads(GstPad * pad, GstObject * parent);  /* ../I2jGstLib/TwcInputSelector.c:478 */
static gboolean gst_selector_pad_query(GstPad * pad, GstObject * parent, GstQuery * query);  /* ../I2jGstLib/TwcInputSelector.c:639 */
static void gst_selector_pad_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcInputSelector.c:333 */
static gboolean plugin_init(GstPlugin * plugin);  /* ../I2jGstLib/TwcInputSelector.c:1921 */

/* File-local enum (DWARF ../I2jGstLib/TwcInputSelector.c:105): kept .c-local as in the original
 * build -- its enumerator names collide with other TUs' copies. */
enum {
    PROP_0 = 0,
    PROP_N_PADS = 1,
    PROP_ACTIVE_PAD = 2,
    PROP_SYNC_STREAMS = 3,
    PROP_SYNC_MODE = 4,
    PROP_CACHE_BUFFERS = 5,
};

/* File-local enum (DWARF ../I2jGstLib/TwcInputSelector.c:120): kept .c-local as in the original
 * build -- its enumerator names collide with other TUs' copies. */
enum {
    PROP_PAD_0 = 0,
    PROP_PAD_RUNNING_TIME = 1,
    PROP_PAD_TAGS = 2,
    PROP_PAD_ACTIVE = 3,
    PROP_PAD_ALWAYS_OK = 4,
};

/* File-local enum (DWARF ../I2jGstLib/TwcInputSelector.c:129): kept .c-local as in the original
 * build -- its enumerator names collide with other TUs' copies. */
enum {
    SIGNAL_BLOCK = 0,
    SIGNAL_SWITCH = 1,
    LAST_SIGNAL = 2,
};

/* ===========================================================================
 * FUNCTION : gst_input_selector_active_pad_changed
 * ADDRESS  : 0x0042cb9c .. 0x0042cbba   (IDA ea 0x42cb9c)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1517   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xa805c
 * STATUS   : ok (hexrays)
 * SUMMARY  : notify handler keeping the 'active-pad' property and the pad state in sync
 * ========================================================================= */
static void gst_input_selector_active_pad_changed(TwcInputSelector * sel, GParamSpec * pspec, gpointer user_data)
{
  if ( sel->sync_streams != 0 )
    g_cond_broadcast(&sel->cond);
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_set_active_pad
 * ADDRESS  : 0x0042cbbc .. 0x0042cd0c   (IDA ea 0x42cbbc)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1423   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xa80db
 * STATUS   : ok (hexrays)
 * SUMMARY  : switch the active pad (emits the 'switch' signal)
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: gboolean gst_input_selector_set_active_pad(TwcInputSelector * self, GstPad * pad))
 * ========================================================================= */
static gboolean gst_input_selector_set_active_pad(TwcInputSelector *self, GstPad *pad)
{
  GstPad *active_sinkpad;
  gchar *name;
  GstObject *parent;
  const char *v8;

  active_sinkpad = self->active_sinkpad;
  if ( active_sinkpad == pad )
    return 0;
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
  {
    if ( pad != NULL )
    {
      name = pad->object.name;
      if ( name == NULL )
        name = "";
      parent = pad->object.parent;
      if ( parent != NULL )
      {
        v8 = parent->name;
        if ( v8 == NULL )
          v8 = "";
      }
      else
      {
        v8 = "''";
      }
    }
    else
    {
      name = "''";
      v8 = "''";
    }
    gst_debug_log(
      input_selector_debug,
      5,
      "../I2jGstLib/TwcInputSelector.c",
      "gst_input_selector_set_active_pad",
      1435,
      self,
      "setting active pad to %s:%s",
      v8,
      name);
  }
  if ( active_sinkpad != NULL )
    *(guint *)&active_sinkpad[1].object.object.ref_count = 0;
  if ( pad != NULL )
  {
    *(guint *)&pad[1].object.object.ref_count = 0;
    pad[1].activatemodefunc = (GstPadActivateModeFunction)1;
  }
  gst_object_replace(&self->active_sinkpad, pad);
  if ( self->master_sinkpad != pad )
    self->master_first = 0;
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      input_selector_debug,
      5,
      "../I2jGstLib/TwcInputSelector.c",
      "gst_input_selector_set_active_pad",
      1456,
      self,
      "New active pad is %p",
      self->active_sinkpad);
  return 1;
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_init
 * ADDRESS  : 0x0042cd0c .. 0x0042ce81   (IDA ea 0x42cd0c)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1370   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xa8274
 * STATUS   : ok (hexrays)
 * SUMMARY  : instance init: defaults, pad list
 * ========================================================================= */
static void gst_input_selector_init(TwcInputSelector * sel)
{
  GstPad *srcpad;
  int type;
  int v3;

  sel->srcpad = (GstPad *)gst_pad_new("src", 1);
  GST_DEBUG_REGISTER_FUNCPTR(gst_selector_pad_iterate_linked_pads);
  gst_pad_set_iterate_internal_links_function_full(sel->srcpad, gst_selector_pad_iterate_linked_pads, 0, 0);
  GST_DEBUG_REGISTER_FUNCPTR(gst_input_selector_query);
  gst_pad_set_query_function_full(sel->srcpad, gst_input_selector_query, 0, 0);
  GST_DEBUG_REGISTER_FUNCPTR(gst_input_selector_event);
  gst_pad_set_event_function_full(sel->srcpad, gst_input_selector_event, 0, 0);
  srcpad = sel->srcpad;
  srcpad->object.flags |= 0x1000u;
  type = gst_element_get_type();
  v3 = g_type_check_instance_cast(sel, type);
  gst_element_add_pad(v3, srcpad);
  sel->active_sinkpad = NULL;
  sel->padcount = 0;
  sel->sync_streams = 1;
  g_mutex_init(&sel->lock);
  g_cond_init(&sel->cond);
  sel->blocked = 0;
  g_signal_connect_data(sel, "notify::active-pad", gst_input_selector_active_pad_changed, 0, 0, 1);
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_class_intern_init
 * ADDRESS  : 0x0042ce84 .. 0x0042d13a   (IDA ea 0x42ce84)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1260   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xa8503
 * STATUS   : ok (hexrays)
 * SUMMARY  : GClassInitFunc: element vfuncs + properties + signals
 * ========================================================================= */
static void gst_input_selector_class_intern_init(gpointer klass)
{
  guint32 *v1;
  int type;
  guint32 *v3;
  int v4;
  int v5;
  int v6;
  int v7;
  int v8;
  int v9;
  int v10;
  int v11;
  int v12;

  parent_class = (gpointer)g_type_class_peek_parent(klass);
  v1 = (guint32 *)g_type_check_class_cast(klass, 80);
  type = gst_element_get_type();
  v3 = (guint32 *)g_type_check_class_cast(klass, type);
  v1[5] = gst_input_selector_dispose;
  v1[6] = gst_input_selector_finalize;
  v1[3] = gst_input_selector_set_property;
  v1[4] = gst_input_selector_get_property;
  v4 = g_param_spec_uint("n-pads", "Number of Pads", "The number of sink pads", 0, -1, 0, 225);
  g_object_class_install_property(v1, 1, v4);
  v5 = gst_pad_get_type();
  v6 = g_param_spec_object("active-pad", "Active pad", "The currently active sink pad", v5, 227);
  g_object_class_install_property(v1, 2, v6);
  v7 = g_param_spec_boolean(
         "sync-streams",
         "Sync Streams",
         "Synchronize inactive streams to the running time of the active stream or to the current clock",
         1,
         1251);
  g_object_class_install_property(v1, 3, v7);
  v8 = gst_input_selector_sync_mode_get_type();
  v9 = g_param_spec_enum("sync-mode", "Sync mode", "Behavior in sync-streams mode", v8, 0, 1251);
  g_object_class_install_property(v1, 4, v9);
  v10 = g_param_spec_boolean("cache-buffers", "Cache Buffers", "Cache buffers for active-pad", 0, 1251);
  g_object_class_install_property(v1, 5, v10);
  gst_input_selector_signals[0] = g_signal_new(
                                    "block",
                                    *(guint32 *)klass,
                                    34,
                                    248,
                                    0,
                                    0,
                                    &g_cclosure_marshal_generic,
                                    40,
                                    0);
  gst_element_class_set_static_metadata(
    v3,
    "Input selector",
    "Generic",
    "N-to-1 input stream selector",
    "Julien Moutte <julien@moutte.net>, Jan Schmidt <thaytan@mad.scientist.com>, Wim Taymans <wim.taymans@gmail.com>");
  v11 = gst_static_pad_template_get(&gst_input_selector_sink_factory);
  gst_element_class_add_pad_template(v3, v11);
  v12 = gst_static_pad_template_get(&gst_input_selector_src_factory);
  gst_element_class_add_pad_template(v3, v12);
  v3[31] = gst_input_selector_request_new_pad;
  v3[32] = gst_input_selector_release_pad;
  v3[35] = gst_input_selector_change_state;
  GST_DEBUG_REGISTER_FUNCPTR(gst_input_selector_block);
  *((guint32 *)klass + 62) = gst_input_selector_block;
}

/* ===========================================================================
 * FUNCTION : gst_selector_pad_get_running_time
 * ADDRESS  : 0x0042d13c .. 0x0042d307   (IDA ea 0x42d13c)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:387   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xa88d5
 * STATUS   : ok (hexrays)
 * SUMMARY  : running time of the next buffer on this pad
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: gint64 gst_selector_pad_get_running_time(TwcSelectorPad * pad))
 * ========================================================================= */
static int gst_selector_pad_get_running_time(TwcSelectorPad *pad)
{
  GMutex *p_lock;
  guint64 v3; // kr00_8
  GstSegment *p_segment; // [esp+38h] [ebp-24h]

  p_lock = &pad->parent.object.lock;
  g_mutex_lock(&pad->parent.object.lock);
  if ( pad->active != 0 )
  {
    p_segment = &pad->segment;
    v3 = gst_segment_to_running_time(&pad->segment, pad->segment.format, pad->position);
    g_mutex_unlock((TwcA52MetaQueueSrc *)p_lock);
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    {
      if ( (((guint32)(((guint64)(v3)) >> 32)) & (unsigned int)v3) != 0xFFFFFFFF )
        goto LABEL_8;
      gst_debug_log(
        input_selector_debug,
        5,
        "../I2jGstLib/TwcInputSelector.c",
        "gst_selector_pad_get_running_time",
        401,
        pad,
        "running time: %u:%02u:%02u.%09u segment: %p",
        99,
        99,
        99,
        999999999,
        p_segment);
    }
  }
  else
  {
    g_mutex_unlock((TwcA52MetaQueueSrc *)p_lock);
    v3 = 0;
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    {
      p_segment = &pad->segment;
LABEL_8:
      gst_debug_log(
        input_selector_debug,
        5,
        "../I2jGstLib/TwcInputSelector.c",
        "gst_selector_pad_get_running_time",
        401,
        pad,
        "running time: %u:%02u:%02u.%09u segment: %p",
        (unsigned int)(v3 / 0x34630B8A000LL),
        (unsigned int)(v3 / 0xDF8475800LL % 0x3C),
        (unsigned int)(v3 / 0x3B9ACA00 % 0x3C),
        (unsigned int)(v3 % 0x3B9ACA00),
        p_segment);
    }
  }
  return v3;
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_block
 * ADDRESS  : 0x0042d308 .. 0x0042d3f3   (IDA ea 0x42d308)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1895   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xa8a37
 * STATUS   : ok (hexrays)
 * SUMMARY  : block all sinkpads (returns the block generation time)
 * ========================================================================= */
static gint64 gst_input_selector_block(TwcInputSelector * self)
{
  TwcSelectorPad *active_sinkpad;
  int running_time;
  unsigned int v3;
  unsigned int v5; // [esp+28h] [ebp-14h]
  int v6; // [esp+2Ch] [ebp-10h]

  g_mutex_lock(&self->lock);
  if ( self->blocked != 0 && GST_LEVEL_WARNING <= _gst_debug_min )
    gst_debug_log(
      input_selector_debug,
      2,
      "../I2jGstLib/TwcInputSelector.c",
      "gst_input_selector_block",
      1903,
      self,
      "switch already blocked");
  self->blocked = 1;
  active_sinkpad = (TwcSelectorPad *)self->active_sinkpad;
  if ( active_sinkpad != NULL )
  {
    running_time = gst_selector_pad_get_running_time(active_sinkpad);
  }
  else
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        input_selector_debug,
        5,
        "../I2jGstLib/TwcInputSelector.c",
        "gst_input_selector_block",
        1911,
        self,
        "no active pad while blocking");
    running_time = 0;
    v3 = 0;
  }
  v6 = running_time;
  v5 = v3;
  g_mutex_unlock((TwcA52MetaQueueSrc *)&self->lock);
  return ((guint64)(((guint64)(guint32)(v5) << 32) | (guint32)(v6)));
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_activate_sinkpad
 * ADDRESS  : 0x0042d3f4 .. 0x0042d540   (IDA ea 0x42d3f4)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1728   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xa8baa
 * STATUS   : ok (hexrays)
 * SUMMARY  : resolve which sinkpad becomes active (or the default)
 * NOTE     : __usercall register-arg ABI in the binary; signature kept as decompiled (DWARF prototype: GstPad * gst_input_selector_activate_sinkpad(TwcInputSelector * sel, GstPad * pad))
 * ========================================================================= */
static GstPad *gst_input_selector_activate_sinkpad(TwcInputSelector *sel, GstPad *pad)
{
  GstPad *active_sinkpad;
  int i;
  int v6;
  const char *name;
  GstObject *parent;
  const char *v9;
  GValue item; // [esp+38h] [ebp-34h]

  pad[1].object.object.g_type_instance.g_class = (GTypeClass *)1;
  active_sinkpad = sel->active_sinkpad;
  if ( active_sinkpad != NULL )
    return sel->active_sinkpad;
  memset(&item, 0, sizeof(item));
  for ( i = gst_element_iterate_sink_pads(sel); ; gst_iterator_resync(i) )
  {
    v6 = gst_iterator_next(i, &item);
    if ( v6 != 2 )
      break;
  }
  if ( v6 == 1 )
  {
    active_sinkpad = (GstPad *)g_value_dup_object(&item);
    sel->active_sinkpad = active_sinkpad;
    g_value_reset(&item);
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    {
      if ( active_sinkpad != NULL )
      {
        name = active_sinkpad->object.name;
        if ( name == NULL )
          name = "";
        parent = active_sinkpad->object.parent;
        if ( parent != NULL )
        {
          v9 = parent->name;
          if ( v9 == NULL )
            v9 = "";
        }
        else
        {
          v9 = "''";
        }
      }
      else
      {
        name = "''";
        v9 = "''";
      }
      gst_debug_log(
        input_selector_debug,
        5,
        "../I2jGstLib/TwcInputSelector.c",
        "gst_input_selector_activate_sinkpad",
        1751,
        sel,
        "Activating pad %s:%s",
        v9,
        name);
    }
  }
  else if ( GST_LEVEL_WARNING <= _gst_debug_min )
  {
    gst_debug_log(
      input_selector_debug,
      2,
      "../I2jGstLib/TwcInputSelector.c",
      "gst_input_selector_activate_sinkpad",
      1753,
      sel,
      "Couldn't find a default sink pad");
  }
  gst_iterator_free(i);
  return active_sinkpad;
}

/* ===========================================================================
 * FUNCTION : gst_selector_pad_class_intern_init
 * ADDRESS  : 0x0042d540 .. 0x0042d698   (IDA ea 0x42d540)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:225   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xa8e07
 * STATUS   : ok (hexrays)
 * SUMMARY  : GClassInitFunc for TwcSelectorPad (pad properties)
 * ========================================================================= */
static void gst_selector_pad_class_intern_init(gpointer klass)
{
  int v1;
  int type;
  int v3;
  int v4;
  int v5;

  gst_selector_pad_parent_class = (gpointer)g_type_class_peek_parent(klass);
  *((guint32 *)klass + 6) = gst_selector_pad_finalize;
  *((guint32 *)klass + 4) = gst_selector_pad_get_property;
  *((guint32 *)klass + 3) = gst_selector_pad_set_property;
  /* min 0, max G_MAXINT64 (0x7FFFFFFF:FFFFFFFF), default 0, flags 225 */
  v1 = g_param_spec_int64(
         "running-time",
         "Running time",
         "Running time of stream on pad",
         0,
         G_MAXINT64,
         0,
         225);
  g_object_class_install_property(klass, 1, v1);
  type = gst_tag_list_get_type();
  v3 = g_param_spec_boxed("tags", "Tags", "The currently active tags on the pad", type, 225);
  g_object_class_install_property(klass, 2, v3);
  v4 = g_param_spec_boolean("active", "Active", "If the pad is currently active", 0, 225);
  g_object_class_install_property(klass, 3, v4);
  v5 = g_param_spec_boolean("always-ok", "Always OK", "Make an inactive pad return OK instead of NOT_LINKED", 1, 227);
  g_object_class_install_property(klass, 4, v5);
}

/* ===========================================================================
 * FUNCTION : gst_selector_pad_set_property
 * ADDRESS  : 0x0042d698 .. 0x0042d741   (IDA ea 0x42d698)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:333   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xa8fd8
 * STATUS   : ok (hexrays)
 * SUMMARY  : setter for running-time/tags/active/always-ok
 * ========================================================================= */
static void gst_selector_pad_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec)
{
  const char *v4;
  const char *v5;

  if ( prop_id == 4 )
  {
    g_mutex_lock(&object[1]);
    *(guint *)&object[27].ref_count = g_value_get_boolean(value);
    g_mutex_unlock((TwcA52MetaQueueSrc *)&object[1]);
  }
  else
  {
    v4 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
    v5 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
    g_log(
      0,
      16,
      "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
      "../I2jGstLib/TwcInputSelector.c:345",
      "property",
      prop_id,
      pspec->name,
      v5,
      v4);
  }
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_release_pad
 * ADDRESS  : 0x0042d744 .. 0x0042d998   (IDA ea 0x42d744)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1808   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xa914e
 * STATUS   : ok (hexrays)
 * SUMMARY  : release a request pad
 * ========================================================================= */
static void gst_input_selector_release_pad(GstElement * element, GstPad * pad)
{
  int v2;
  gchar *name;
  GstObject *parent;
  const char *v5;
  TwcA52MdCapture *v6;
  int v7;
  GstElement *v8;
  gchar *v9;
  GstObject *v10;
  const char *v11;
  int v12;
  int type;
  int v14;
  GstElement *v15; // [esp+4h] [ebp-38h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v12 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v14 = g_type_register_static_simple(
            type,
            v12,
            252,
            gst_input_selector_class_intern_init,
            296,
            gst_input_selector_init,
            0);
    if ( input_selector_debug == NULL )
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
    g_once_init_leave(&g_define_type_id__volatile, v14);
  }
  v2 = g_type_check_instance_cast(element, g_define_type_id__volatile);
  if ( GST_LEVEL_LOG <= _gst_debug_min )
  {
    if ( pad != NULL )
    {
      name = pad->object.name;
      if ( name == NULL )
        name = "";
      parent = pad->object.parent;
      if ( parent != NULL )
      {
        v5 = parent->name;
        if ( v5 == NULL )
          v5 = "";
      }
      else
      {
        v5 = "''";
      }
    }
    else
    {
      name = "''";
      v5 = "''";
    }
    gst_debug_log(
      input_selector_debug,
      6,
      "../I2jGstLib/TwcInputSelector.c",
      "gst_input_selector_release_pad",
      1813,
      v2,
      "Releasing pad %s:%s",
      v5,
      name);
  }
  g_mutex_lock(v2 + 212);
  v6 = *(TwcA52MdCapture **)(v2 + 188);
  if ( v6 == (TwcA52MdCapture *)pad )
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    {
      if ( pad != NULL )
      {
        v9 = pad->object.name;
        if ( v9 == NULL )
          v9 = "";
        v10 = pad->object.parent;
        if ( v10 != NULL )
        {
          v11 = v10->name;
          if ( v11 == NULL )
            v11 = "";
        }
        else
        {
          v11 = "''";
        }
      }
      else
      {
        v9 = "''";
        v11 = "''";
      }
      gst_debug_log(
        input_selector_debug,
        5,
        "../I2jGstLib/TwcInputSelector.c",
        "gst_input_selector_release_pad",
        1818,
        v2,
        "Deactivating pad %s:%s",
        v11,
        v9);
      v6 = *(TwcA52MdCapture **)(v2 + 188);
    }
    gst_object_unref(v6);
    *(guint32 *)(v2 + 188) = 0;
  }
  --*(guint32 *)(v2 + 192);
  gst_pad_set_active(pad, FALSE);   /* 42d80e: arg 0 */
  v7 = gst_element_get_type();
  v8 = (GstElement *)g_type_check_instance_cast(v2, v7);
  gst_element_remove_pad(v8, pad);
  g_mutex_unlock((TwcA52MetaQueueSrc *)(v2 + 212));
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_request_new_pad
 * ADDRESS  : 0x0042d998 .. 0x0042dd32   (IDA ea 0x42d998)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1761   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xa947e
 * STATUS   : ok (hexrays)
 * SUMMARY  : create a TwcSelectorPad request pad
 * ========================================================================= */
static GstPad * gst_input_selector_request_new_pad(GstElement * element, GstPadTemplate * templ, const gchar * unused, const GstCaps * caps)
{
  int v5;
  int v6;
  TwcGstThreadInfo *v7;
  GstPad *v8;
  int v9;
  int v10;
  int v11;
  int v12;
  int type;
  int v14;
  int v15;
  int v16;
  int v17; // [esp+28h] [ebp-24h]

  if ( templ->direction == GST_PAD_SINK )
  {
    if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
      && g_once_init_enter(&g_define_type_id__volatile) != 0 )
    {
      v12 = g_intern_static_string("TwcInputSelector");
      type = gst_element_get_type();
      v14 = g_type_register_static_simple(
              type,
              v12,
              252,
              gst_input_selector_class_intern_init,
              296,
              gst_input_selector_init,
              0);
      if ( input_selector_debug == NULL )
        input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                     "twc-input-selector",
                                                     0,
                                                     "An input stream selector element");
      g_once_init_leave(&g_define_type_id__volatile, v14);
    }
    v5 = g_type_check_instance_cast(element, g_define_type_id__volatile);
    g_mutex_lock(v5 + 212);
    if ( GST_LEVEL_LOG <= _gst_debug_min )
      gst_debug_log(
        input_selector_debug,
        6,
        "../I2jGstLib/TwcInputSelector.c",
        "gst_input_selector_request_new_pad",
        1774,
        v5,
        "Creating new pad %d",
        *(guint32 *)(v5 + 196));
    v6 = *(guint32 *)(v5 + 196);
    *(guint32 *)(v5 + 196) = v6 + 1;
    v7 = (TwcGstThreadInfo *)g_strdup_printf("sink_%u", v6);
    if ( g_atomic_pointer_get(&selector_pad_type_id) == 0
      && g_once_init_enter(&selector_pad_type_id) != 0 )
    {
      v17 = g_intern_static_string("TwcSelectorPad");
      v15 = gst_pad_get_type();
      v16 = g_type_register_static_simple(
              v15,
              v17,
              116,
              gst_selector_pad_class_intern_init,
              464,
              gst_selector_pad_init,
              0);
      g_once_init_leave(&selector_pad_type_id, v16);
    }
    /* 42da95..42dacd: name, direction (templ+0x44), template, NULL */
    v8 = (GstPad *)g_object_new(selector_pad_type_id,
                                "name", (gchar *)v7,
                                "direction", GST_PAD_TEMPLATE_DIRECTION(templ),
                                "template", templ, NULL);
    g_free(v7);
    v9 = *(guint32 *)(v5 + 192) + 1;
    *(guint32 *)(v5 + 192) = v9;
    if ( v9 == 1 )
    {
      *(guint32 *)(v5 + 240) = v8;
      *(guint32 *)(v5 + 244) = 1;
    }
    GST_DEBUG_REGISTER_FUNCPTR(gst_selector_pad_event);
    gst_pad_set_event_function_full(v8, gst_selector_pad_event, 0, 0);
    GST_DEBUG_REGISTER_FUNCPTR(gst_selector_pad_query);
    gst_pad_set_query_function_full(v8, gst_selector_pad_query, 0, 0);
    GST_DEBUG_REGISTER_FUNCPTR(gst_selector_pad_chain);
    gst_pad_set_chain_function_full(v8, gst_selector_pad_chain, 0, 0);
    GST_DEBUG_REGISTER_FUNCPTR(gst_selector_pad_iterate_linked_pads);
    gst_pad_set_iterate_internal_links_function_full(v8, gst_selector_pad_iterate_linked_pads, 0, 0);
    v8->object.flags |= 0x3000u;
    gst_pad_set_active(v8, TRUE);   /* 42dbc7: arg 1 */
    v10 = gst_element_get_type();
    v11 = g_type_check_instance_cast(v5, v10);
    gst_element_add_pad(v11, v8);
    g_mutex_unlock((TwcA52MetaQueueSrc *)(v5 + 212));
    return v8;
  }
  else
  {
    g_return_if_fail_warning(0, "gst_input_selector_request_new_pad", "templ->direction == GST_PAD_SINK");
    return NULL;
  }
}

/* ===========================================================================
 * FUNCTION : gst_selector_pad_chain
 * ADDRESS  : 0x0042dd34 .. 0x0042fabb   (IDA ea 0x42dd34)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1003   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xa9e2c
 * STATUS   : ok (hexrays)
 * SUMMARY  : chain function on a selector pad: forward/cache/drop per active state and sync mode
 * ========================================================================= */
static GstFlowReturn gst_selector_pad_chain(GstPad * pad, GstObject * parent, GstBuffer * buf)
{
  int v3;
  GstPad *v4;
  GDestroyNotify activatemodenotify;
  const void **v6;
  GstBuffer **v7;
  GList *v8;
  unsigned int v9;
  guint64 v10; // rax
  unsigned int pts;
  unsigned int pts_high;
  GstPad *v13;
  int v14;
  unsigned int v15;
  unsigned int v16;
  guint64 v17; // rax
  int v18;
  volatile guint ref_count;
  guint v21;
  guint v22;
  GstClockTime v23; // rax
  GstClockTime v24; // kr00_8
  gint64 v25; // rax
  unsigned int v26;
  gpointer element_private;
  guint64 v28; // kr18_8
  int v29;
  gint64 v30; // kr08_8
  gint64 v31; // rax
  int v32;
  unsigned int v33;
  int v34;
  int v35;
  GstPad *v36;
  gint64 v37; // rax
  double v38; // st7
  int v39;
  int v40;
  int type;
  int v42;
  GstPad *v43;
  int v44;
  int v45;
  guint32 *j;
  int v47;
  guint32 *v48;
  guint64 v49; // rcx
  unsigned int v50;
  guint64 v51; // rax
  gint64 v52; // rcx
  guint64 v53; // rax
  guint32 *k;
  guint32 *v55;
  int clock;
  TwcA52MdCapture *v57;
  gint64 v58; // rax
  GstBuffer **v59;
  gboolean (__cdecl *pad_4)(GstPad *, GstEvent **, gpointer); // [esp+4h] [ebp-138h]
  void *v61; // [esp+8h] [ebp-134h]
  double v62; // [esp+2Ch] [ebp-110h]
  double v63; // [esp+34h] [ebp-108h]
  gint64 v64; // [esp+50h] [ebp-ECh]
  GstPad *v65; // [esp+58h] [ebp-E4h]
  GstPad *v66; // [esp+58h] [ebp-E4h]
  GstPad *v67; // [esp+58h] [ebp-E4h]
  unsigned int v68; // [esp+58h] [ebp-E4h]
  unsigned int v69; // [esp+58h] [ebp-E4h]
  int v70; // [esp+58h] [ebp-E4h]
  guint64 v71; // [esp+60h] [ebp-DCh]
  GstPad *v72; // [esp+60h] [ebp-DCh]
  gint64 v73; // [esp+60h] [ebp-DCh]
  int v74; // [esp+60h] [ebp-DCh]
  gint64 time; // [esp+60h] [ebp-DCh]
  const char *v76; // [esp+68h] [ebp-D4h]
  guint64 *v77; // [esp+68h] [ebp-D4h]
  GstSegment *p_control_rate; // [esp+6Ch] [ebp-D0h]
  int v79; // [esp+6Ch] [ebp-D0h]
  int v80; // [esp+6Ch] [ebp-D0h]
  unsigned int v81; // [esp+6Ch] [ebp-D0h]
  int v82; // [esp+6Ch] [ebp-D0h]
  TwcA52MetaQueueSrc *v83; // [esp+70h] [ebp-CCh]
  GstFlowReturn res; // [esp+74h] [ebp-C8h]
  GstFlowReturn resa; // [esp+74h] [ebp-C8h]
  GstFlowReturn resb; // [esp+74h] [ebp-C8h]
  GstFlowReturn resc; // [esp+74h] [ebp-C8h]
  GstFlowReturn resd; // [esp+74h] [ebp-C8h]
  GstClockTime duration; // [esp+78h] [ebp-C4h]
  int v90; // [esp+78h] [ebp-C4h]
  const char *name; // [esp+78h] [ebp-C4h]
  guint64 v92; // [esp+78h] [ebp-C4h]
  GstPad *prev_active_sinkpad; // [esp+80h] [ebp-BCh]
  GstPad *prev_active_sinkpada; // [esp+80h] [ebp-BCh]
  TwcA52MdCapture *v95; // [esp+84h] [ebp-B8h]
  guint32 *i; // [esp+84h] [ebp-B8h]
  unsigned int v97; // [esp+88h] [ebp-B4h]
  int v98; // [esp+88h] [ebp-B4h]
  int v99; // [esp+8Ch] [ebp-B0h]
  GstSegment saved_segment; // [esp+B8h] [ebp-84h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v40 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v42 = g_type_register_static_simple(
            type,
            v40,
            252,
            gst_input_selector_class_intern_init,
            296,
            gst_input_selector_init,
            0);
    if ( input_selector_debug == NULL )
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
    g_once_init_leave(&g_define_type_id__volatile, v42);
  }
  v3 = g_type_check_instance_cast(parent, g_define_type_id__volatile);
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
  {
    if ( (((guint32)(((guint64)(buf->pts)) >> 32)) & buf->pts) == -1 )
      gst_debug_log(
        input_selector_debug,
        5,
        "../I2jGstLib/TwcInputSelector.c",
        "gst_selector_pad_chain",
        1017,
        pad,
        "entering chain for buf %p with timestamp %u:%02u:%02u.%09u",
        buf,
        99,
        99,
        99,
        999999999);
    else
      gst_debug_log(
        input_selector_debug,
        5,
        "../I2jGstLib/TwcInputSelector.c",
        "gst_selector_pad_chain",
        1017,
        pad,
        "entering chain for buf %p with timestamp %u:%02u:%02u.%09u",
        buf,
        (unsigned int)(buf->pts / 0x34630B8A000LL),
        (unsigned int)(buf->pts / 0xDF8475800LL % 0x3C),
        (unsigned int)(buf->pts / 0x3B9ACA00 % 0x3C),
        (unsigned int)(buf->pts % 0x3B9ACA00));
  }
  v83 = (TwcA52MetaQueueSrc *)(v3 + 212);
  g_mutex_lock(v3 + 212);
  if ( *(guint32 *)(v3 + 232) != 0 )
  {
    if ( *(guint32 *)(v3 + 236) != 0 )
    {
LABEL_191:
      g_mutex_unlock(v83);
      goto flushing;
    }
    if ( pad[1].object.name != NULL )
      goto LABEL_14;
    while ( 1 )
    {
      g_cond_wait(v3 + 220, v83);
      if ( *(guint32 *)(v3 + 232) == 0 )
        break;
      if ( *(guint32 *)(v3 + 236) != 0 )
        goto LABEL_191;
      if ( pad[1].object.name != NULL )
        goto LABEL_14;
    }
  }
  if ( *(guint32 *)(v3 + 236) != 0 )
    goto LABEL_191;
LABEL_14:
  if ( GST_LEVEL_LOG <= _gst_debug_min )
    gst_debug_log(
      input_selector_debug,
      6,
      "../I2jGstLib/TwcInputSelector.c",
      "gst_selector_pad_chain",
      1026,
      pad,
      "getting active pad");
  if ( *(guint64 *)(v3 + 264) != 0 )
  {
    prev_active_sinkpad = *(GstPad **)(v3 + 188);
    if ( prev_active_sinkpad != pad )
      goto LABEL_18;
    pts = buf->pts;
    pts_high = ((guint32)(((guint64)(buf->pts)) >> 32));
    if ( *(guint64 *)(v3 + 264) >= ((gint64)(((guint64)(guint32)(pts_high) << 32) | (guint32)(pts))) )
      goto LABEL_18;
    v13 = *(GstPad **)(v3 + 272);
    *(guint32 *)(v3 + 280) = pts;
    *(guint32 *)(v3 + 284) = pts_high;
    gst_input_selector_set_active_pad((TwcInputSelector *)v3, v13);
    v14 = *(guint32 *)(v3 + 268);
    *(guint32 *)(v3 + 288) = *(guint32 *)(v3 + 264);
    *(guint32 *)(v3 + 292) = v14;
    *(guint32 *)(v3 + 264) = 0;
    *(guint32 *)(v3 + 268) = 0;
    *(guint32 *)(v3 + 272) = 0;
    g_cond_broadcast((GCond *)(v3 + 220));
    if ( _gst_debug_min < GST_LEVEL_WARNING )
    {
      prev_active_sinkpad = *(GstPad **)(v3 + 188);
      goto LABEL_18;
    }
    name = v13->object.name;
    v15 = buf->pts;
    v16 = ((guint32)(((guint64)(buf->pts)) >> 32));
    if ( (v16 & v15) == 0xFFFFFFFF )
    {
      resb = 99;
      v80 = 99;
      v18 = 999999999;
      v17 = (v17 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(99) << 0);
    }
    else
    {
      v80 = ((guint64)(((guint64)(guint32)(v16) << 32) | (guint32)(v15))) / 0x3B9ACA00 % 0x3C;
      resb = ((guint64)(((guint64)(guint32)(v16) << 32) | (guint32)(v15))) / 0xDF8475800LL % 0x3C;
      v17 = ((guint64)(((guint64)(guint32)(v16) << 32) | (guint32)(v15))) / 0x34630B8A000LL;
      v18 = ((guint64)(((guint64)(guint32)(v16) << 32) | (guint32)(v15))) % 0x3B9ACA00;
    }
    gst_debug_log(
      input_selector_debug,
      2,
      "../I2jGstLib/TwcInputSelector.c",
      "gst_selector_pad_chain",
      1050,
      prev_active_sinkpad,
      "Timed switch, buftime %u:%02u:%02u.%09u %s to %s",
      (guint32)v17,
      resb,
      v80,
      v18,
      prev_active_sinkpad->object.name,
      name);
  }
  prev_active_sinkpad = *(GstPad **)(v3 + 188);
LABEL_18:
  v4 = gst_input_selector_activate_sinkpad((TwcInputSelector *)v3, pad);
  if ( *(guint32 *)(v3 + 200) == 0 )
    goto LABEL_39;
  if ( v4 == pad && pad[1].object.object.ref_count != 0 )
    goto LABEL_38;
  activatemodenotify = pad[1].activatemodenotify;
  if ( activatemodenotify != NULL && pad[1].activatemodedata == NULL )
  {
    p_control_rate = (GstSegment *)&pad[1].object.control_rate;
    saved_segment = *(GstSegment *)&pad[1].object.control_rate;
    pad[1].activatemodedata = (gpointer)1;
    res = v3;
    while ( *(guint32 *)(res + 236) == 0 )
    {
      if ( pad[1].object.name != NULL )
        goto LABEL_29;
      v6 = (const void **)g_queue_pop_head(activatemodenotify);
      v7 = (GstBuffer **)v6;
      if ( v6 == NULL )
        break;
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          input_selector_debug,
          5,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_selector_pad_chain",
          1075,
          pad,
          "Cached buffers found, invoking chain for cached buffer %p",
          *v6);
      memcpy(p_control_rate, v7 + 2, sizeof(GstSegment));
      pad[1].activatemodefunc = (GstPadActivateModeFunction)1;
      g_mutex_unlock(v83);
      gst_selector_pad_chain(pad, parent, *v7);
      g_mutex_lock(v83);
      activatemodenotify = pad[1].activatemodenotify;
      if ( activatemodenotify == NULL )
      {
LABEL_29:
        v3 = res;
        goto LABEL_30;
      }
    }
    v3 = res;
LABEL_30:
    pad[1].activatemodedata = NULL;
    *p_control_rate = saved_segment;
    pad[1].activatemodefunc = (GstPadActivateModeFunction)1;
    v4 = gst_input_selector_activate_sinkpad((TwcInputSelector *)v3, pad);
  }
  if ( v4 == pad )
  {
LABEL_38:
    v4 = gst_input_selector_activate_sinkpad((TwcInputSelector *)v3, pad);
LABEL_39:
    v8 = (GList *)buf->pts;
    v9 = ((guint32)(((guint64)(buf->pts)) >> 32));
    if ( ((guint32)v9 & (guint32)v8) != 0xFFFFFFFF )
    {
      if ( GST_LEVEL_LOG <= _gst_debug_min )
      {
        v65 = v4;
        gst_debug_log(
          input_selector_debug,
          6,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_selector_pad_chain",
          1115,
          pad,
          "received start time %u:%02u:%02u.%09u",
          (unsigned int)(((guint64)(((guint64)(guint32)(v9) << 32) | (guint32)(v8))) / 0x34630B8A000LL),
          (unsigned int)(((guint64)(((guint64)(guint32)(v9) << 32) | (guint32)(v8))) / 0xDF8475800LL % 0x3C),
          (unsigned int)(((guint64)(((guint64)(guint32)(v9) << 32) | (guint32)(v8))) / 0x3B9ACA00 % 0x3C),
          (unsigned int)(((guint64)(((guint64)(guint32)(v9) << 32) | (guint32)(v8))) % 0x3B9ACA00));
        v4 = v65;
      }
      duration = buf->duration;
      if ( (((guint32)(((guint64)(duration)) >> 32)) & (unsigned int)duration) != 0xFFFFFFFF
        && GST_LEVEL_LOG <= _gst_debug_min )
      {
        v71 = ((guint64)(((guint64)(guint32)(v9) << 32) | (guint32)(v8))) + duration;
        if ( (((((guint64)(((guint64)(guint32)(v9) << 32) | (guint32)(v8))) + duration) >> 32) & (unsigned int)(v8 + duration)) == 0xFFFFFFFF )
        {
          resa = 99;
          v90 = 99;
          v79 = 999999999;
          v10 = (v10 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(99) << 0);
        }
        else
        {
          v79 = v71 % 0x3B9ACA00;
          v90 = v71 / 0x3B9ACA00 % 0x3C;
          resa = v71 / 0xDF8475800LL % 0x3C;
          v10 = v71 / 0x34630B8A000LL;
        }
        v66 = v4;
        gst_debug_log(
          input_selector_debug,
          6,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_selector_pad_chain",
          1118,
          pad,
          "received end time %u:%02u:%02u.%09u",
          (guint32)v10,
          resa,
          v90,
          v79);
        v4 = v66;
      }
      v67 = v4;
      g_mutex_lock(&pad->object.lock);
      pad[1].object.control_bindings = v8;
      *((guint32 *)&pad[1].object.control_bindings + 1) = v9;
      pad[1].probes.hooks = (GHook *)v8;
      pad[1].probes.dummy3 = (gpointer)v9;
      g_mutex_unlock((TwcA52MetaQueueSrc *)&pad->object.lock);
      v4 = v67;
    }
    if ( pad != v4 )
    {
      ref_count = v4[1].object.object.ref_count;
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          input_selector_debug,
          5,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_selector_pad_chain",
          1209,
          pad,
          "Pad not active, discard buffer %p",
          buf);
      pad[1].object.lock.i[1] = 1;
      g_mutex_unlock(v83);
      gst_mini_object_unref(buf);
      g_mutex_lock(&pad->object.lock);
      if ( pad[1].object.parent != NULL || ref_count == 0 )
        resc = GST_FLOW_OK;
      else
        resc = GST_FLOW_NOT_LINKED;
      g_mutex_unlock((TwcA52MetaQueueSrc *)&pad->object.lock);
      return resc;
    }
    if ( *(guint32 *)(v3 + 200) != 0 )
      g_cond_broadcast((GCond *)(v3 + 220));
    g_mutex_unlock(v83);
    if ( pad == prev_active_sinkpad )
    {
      if ( pad[1].activatemodefunc == NULL )
      {
LABEL_105:
        if ( pad[1].object.lock.i[1] != 0 )
        {
          buf = (GstBuffer *)gst_mini_object_make_writable(buf);
          v33 = _gst_debug_min;
          if ( GST_LEVEL_DEBUG <= _gst_debug_min )
          {
            gst_debug_log(
              input_selector_debug,
              5,
              "../I2jGstLib/TwcInputSelector.c",
              "gst_selector_pad_chain",
              1151,
              pad,
              "Marking discont buffer %p",
              buf);
            v33 = _gst_debug_min;
          }
          buf->mini_object.flags |= 0x40u;
          pad[1].object.lock.i[1] = 0;
        }
        else
        {
          v33 = _gst_debug_min;
        }
        if ( v33 > 5 )
        {
          if ( (((guint32)(((guint64)(buf->pts)) >> 32)) & buf->pts) == -1 )
            gst_debug_log(
              input_selector_debug,
              6,
              "../I2jGstLib/TwcInputSelector.c",
              "gst_selector_pad_chain",
              1158,
              pad,
              "Forwarding buffer %p with timestamp %u:%02u:%02u.%09u",
              buf,
              99,
              99,
              99,
              999999999);
          else
            gst_debug_log(
              input_selector_debug,
              6,
              "../I2jGstLib/TwcInputSelector.c",
              "gst_selector_pad_chain",
              1158,
              pad,
              "Forwarding buffer %p with timestamp %u:%02u:%02u.%09u",
              buf,
              (unsigned int)(buf->pts / 0x34630B8A000LL),
              (unsigned int)(buf->pts / 0xDF8475800LL % 0x3C),
              (unsigned int)(buf->pts / 0x3B9ACA00 % 0x3C),
              (unsigned int)(buf->pts % 0x3B9ACA00));
        }
        if ( (gint64)buf->pts > *(guint64 *)(v3 + 256) )
        {
          v34 = gst_mini_object_ref(buf);
          v35 = gst_pad_push(*(guint32 *)(v3 + 184), v34);
          resd = v35;
          if ( GST_LEVEL_LOG <= _gst_debug_min )
            gst_debug_log(
              input_selector_debug,
              6,
              "../I2jGstLib/TwcInputSelector.c",
              "gst_selector_pad_chain",
              1165,
              pad,
              "Buffer %p forwarded result=%d",
              buf,
              v35);
          v36 = *(GstPad **)(v3 + 248);
          if ( v36 != pad )
          {
            if ( GST_LEVEL_WARNING <= _gst_debug_min )
            {
              if ( v36 != NULL )
                v76 = v36->object.name;
              else
                v76 = "none";
              v37 = buf->pts;
              v73 = *(guint64 *)(v3 + 256);
              v63 = (double)(gint64)(((guint64)(guint32)((guint64)(v37 - *(guint64 *)(v3 + 288)) >> 32) << 32) | (guint32)((int)v37 - *(guint32 *)(v3 + 288)))
                  / 1000000.0;
              v62 = (double)(gint64)(((guint64)(guint32)((guint64)(v37 - v73) >> 32) << 32) | (guint32)((int)v37 - (int)v73))
                  / 1000000.0;
              v38 = (double)(gint64)(((guint64)(guint32)(((guint32)(((guint64)(v37)) >> 32))) << 32) | (guint32)(v37));
              if ( v37 < 0 )
                v38 = v38 + 1.8446744e19;
              gst_debug_log(
                input_selector_debug,
                2,
                "../I2jGstLib/TwcInputSelector.c",
                "gst_selector_pad_chain",
                1177,
                pad,
                "Switched Pad: new=%3.3f, old=%3.3f, diff=%3.3f, late=%3.3f, %s to %s",
                v38 / 1000000.0,
                (double)v73 / 1000000.0,
                v62,
                v63,
                v76,
                pad->object.name);
            }
            *(guint32 *)(v3 + 248) = pad;
          }
          v39 = ((guint32)(((guint64)(buf->pts)) >> 32));
          *(guint32 *)(v3 + 256) = buf->pts;
          *(guint32 *)(v3 + 260) = v39;
        }
        else
        {
          resd = GST_FLOW_OK;
        }
        g_mutex_lock(v83);
        if ( *(guint32 *)(v3 + 200) == 0 || *(guint32 *)(v3 + 208) == 0 )
        {
          *(guint *)&pad[1].object.object.ref_count = 1;
          gst_mini_object_unref(buf);
LABEL_128:
          g_mutex_unlock(v83);
          return resd;
        }
        if ( gst_input_selector_activate_sinkpad((TwcInputSelector *)v3, pad) == pad )
          *(guint *)&pad[1].object.object.ref_count = 1;
        if ( pad[1].element_private == (gpointer)3 )
        {
          if ( GST_LEVEL_DEBUG <= _gst_debug_min )
            gst_debug_log(
              input_selector_debug,
              5,
              "../I2jGstLib/TwcInputSelector.c",
              /* buffer caching path for cache-buffers mode: non-active pads stash buffers (bounded) and replay them across a switch */
              "gst_selector_pad_cache_buffer",
              452,
              pad,
              "Caching buffer %p",
              buf);
          if ( pad[1].activatemodenotify == NULL )
            pad[1].activatemodenotify = (GDestroyNotify)g_queue_new();
          v59 = (GstBuffer **)g_slice_alloc(112);
          *v59 = buf;
          memcpy(v59 + 2, &pad[1].object.control_rate, 0x68u);
          g_queue_push_tail(pad[1].activatemodenotify, v59);
        }
        else if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        {
          gst_debug_log(
            input_selector_debug,
            5,
            "../I2jGstLib/TwcInputSelector.c",
            "gst_selector_pad_cache_buffer",
            448,
            pad,
            "Buffer %p with segment not in time format, not caching",
            buf);
        }
        if ( *(guint32 *)(v3 + 204) == 1 )
        {
          clock = gst_element_get_clock(v3);
          v57 = (TwcA52MdCapture *)clock;
          if ( clock == 0 )
            goto LABEL_128;
          time = gst_clock_get_time(clock);
          v58 = gst_element_get_base_time(v3);   /* 42ec16: full 64-bit edx:eax compare */
          if ( time < v58 )
            v92 = 0;
          else
            v92 = time - v58;
          gst_object_unref(v57);
        }
        else
        {
          v43 = gst_input_selector_activate_sinkpad((TwcInputSelector *)v3, pad);
          if ( v43[1].element_private != (gpointer)3 )
            goto LABEL_128;
          v92 = gst_segment_to_running_time((const GstSegment *)&v43[1].object.control_rate, GST_FORMAT_TIME, *(guint64 *)&v43[1].probes.hooks);
        }
        if ( (((guint32)(((guint64)(v92)) >> 32)) & (unsigned int)v92) != 0xFFFFFFFF )
        {
          if ( GST_LEVEL_DEBUG <= _gst_debug_min )
            gst_debug_log(
              input_selector_debug,
              5,
              "../I2jGstLib/TwcInputSelector.c",
              "gst_input_selector_cleanup_old_cached_buffers",
              917,
              v3,
              "Cleaning up old cached buffers");
          for ( i = *(guint32 **)(v3 + 156); i != NULL; i = (guint32 *)i[1] )
          {
            v44 = *(guint32 *)(*i + 460);
            if ( v44 != 0 )
            {
              prev_active_sinkpada = (GstPad *)(*i + 344);
              v74 = 0;
              v45 = 0;
              for ( j = (guint32 *)*i; ; v44 = j[115] )
              {
                v47 = g_queue_peek_nth(v44, v74);
                v48 = (guint32 *)v47;
                if ( v47 == 0 )
                  break;
                v77 = *(guint64 **)v47;
                v49 = *(guint64 *)(*(guint32 *)v47 + 40);
                if ( (((guint32)(((guint64)(v49)) >> 32)) & *(guint32 *)(*(guint32 *)v47 + 40)) == -1 )
                {
                  v45 = g_slist_append(v45, v47);
                  v74 = g_slist_length(v45);
                }
                else
                {
                  v64 = v77[7];
                  if ( (((guint32)(((guint64)(v64)) >> 32)) & (unsigned int)v64) != 0xFFFFFFFF )
                    v49 += v64;
                  v97 = j[100];
                  v50 = j[101];
                  if ( (v50 & v97) != 0xFFFFFFFF && v49 > ((guint64)(((guint64)(guint32)(v50) << 32) | (guint32)(v97))) )
                    v49 = *((guint64 *)j + 50);
                  v51 = gst_segment_to_running_time((const GstSegment *)prev_active_sinkpada, GST_FORMAT_TIME, v49);
                  v52 = v51;
                  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
                  {
                    if ( (((guint32)(((guint64)(v51)) >> 32)) & (unsigned int)v51) == 0xFFFFFFFF )
                    {
                      v98 = 999999999;
                      v82 = 99;
                      v99 = 99;
                      v53 = (v53 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(99) << 0);
                    }
                    else
                    {
                      v98 = v51 % 0x3B9ACA00;
                      v82 = v51 / 0x3B9ACA00 % 0x3C;
                      v99 = v51 / 0xDF8475800LL % 0x3C;
                      v53 = v51 / 0x34630B8A000LL;
                    }
                    v70 = v52;
                    gst_debug_log(
                      input_selector_debug,
                      5,
                      "../I2jGstLib/TwcInputSelector.c",
                      "gst_input_selector_cleanup_old_cached_buffers",
                      966,
                      j,
                      "checking if buffer %p running time=%u:%02u:%02u.%09u >= stream time=%u:%02u:%02u.%09u",
                      v77,
                      (guint32)v53,
                      v99,
                      v82,
                      v98,
                      (unsigned int)(v92 / 0x34630B8A000LL),
                      (unsigned int)(v92 / 0xDF8475800LL % 0x3C),
                      (unsigned int)(v92 / 0x3B9ACA00 % 0x3C),
                      (unsigned int)(v92 % 0x3B9ACA00));
                    v52 = (v52 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(v70) << 0);
                  }
                  if ( (gint64)v92 <= v52 )
                    break;
                  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
                    gst_debug_log(
                      input_selector_debug,
                      5,
                      "../I2jGstLib/TwcInputSelector.c",
                      "gst_input_selector_cleanup_old_cached_buffers",
                      971,
                      j,
                      "Removing old cached buffer %p",
                      v77);
                  g_queue_pop_nth(j[115], v74);
                  gst_mini_object_unref(*v48);
                  g_slice_free1(112, v48);
                  for ( k = (guint32 *)v45; k != NULL; k = (guint32 *)k[1] )
                  {
                    v55 = (guint32 *)*k;
                    g_queue_remove(j[115], *k);
                    gst_mini_object_unref(*v55);
                    g_slice_free1(112, v55);
                  }
                  g_slist_free(v45);
                  v74 = 0;
                  v45 = 0;
                }
              }
              g_slist_free(v45);
              if ( g_queue_is_empty(j[115]) != 0 )
              {
                g_queue_free(j[115]);
                j[115] = 0;
              }
            }
          }
        }
        goto LABEL_128;
      }
    }
    else
    {
      v32 = g_type_check_instance_cast(v3, 80);
      g_object_notify(v32, "active-pad");
    }
    pad_4 = forward_sticky_events;
    gst_pad_sticky_events_foreach(pad, forward_sticky_events, v3);   /* 42ed13..42ed22 */
    pad[1].activatemodefunc = NULL;
    goto LABEL_105;
  }
  g_mutex_unlock(v83);
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      input_selector_debug,
      5,
      "../I2jGstLib/TwcInputSelector.c",
      "gst_input_selector_wait_running_time",
      694,
      pad,
      "entering wait for buffer %p",
      buf);
  if ( (((guint32)(((guint64)(buf->pts)) >> 32)) & buf->pts) == -1 )
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        input_selector_debug,
        5,
        "../I2jGstLib/TwcInputSelector.c",
        "gst_input_selector_wait_running_time",
        699,
        pad,
        "leaving wait for buffer with invalid timestamp");
    goto LABEL_37;
  }
  g_mutex_lock(v83);
  while ( 1 )
  {
    v72 = gst_input_selector_activate_sinkpad((TwcInputSelector *)v3, pad);
    if ( pad[1].element_private != (gpointer)3 )
    {
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          input_selector_debug,
          5,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_input_selector_wait_running_time",
          727,
          pad,
          "Not waiting because we don't have a TIME segment");
      goto LABEL_146;
    }
    v21 = buf->pts;
    v22 = ((guint32)(((guint64)(buf->pts)) >> 32));
    v23 = buf->duration;
    if ( (((guint32)(((guint64)(v23)) >> 32)) & buf->duration) != -1 )
    {
      v24 = v23 + ((guint64)(((guint64)(guint32)(v22) << 32) | (guint32)(v21)));
      v22 = (v23 + ((guint64)(((guint64)(guint32)(v22) << 32) | (guint32)(v21)))) >> 32;
      v21 = v24;
    }
    if ( (pad[1].block_cond.i[1] & pad[1].block_cond.i[0]) != -1
      && ((guint64)(((guint64)(guint32)(v22) << 32) | (guint32)(v21))) > *(guint64 *)pad[1].block_cond.i )
    {
      v21 = pad[1].block_cond.i[0];
      v22 = pad[1].block_cond.i[1];
    }
    v25 = gst_segment_to_running_time((const GstSegment *)&pad[1].object.control_rate, GST_FORMAT_TIME,
                              ((guint64)v22 << 32) | (guint32)v21);
    v26 = ((guint32)(((guint64)(v25)) >> 32));
    v81 = v25;
    if ( (((guint32)(((guint64)(v25)) >> 32)) & (unsigned int)v25) == 0xFFFFFFFF )
    {
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          input_selector_debug,
          5,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_input_selector_wait_running_time",
          748,
          pad,
          "Not waiting because buffer is outside segment");
      goto LABEL_146;
    }
    if ( *(guint32 *)(v3 + 204) != 1 )
    {
      element_private = v72[1].element_private;
      if ( element_private == (gpointer)3 )
      {
        v69 = ((guint32)(((guint64)(v25)) >> 32));
        v28 = gst_segment_to_running_time((const GstSegment *)&v72[1].object.control_rate, GST_FORMAT_TIME, *(guint64 *)&v72[1].probes.hooks);
        v26 = v69;
        goto LABEL_76;
      }
      if ( element_private != NULL )
      {
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
          gst_debug_log(
            input_selector_debug,
            5,
            "../I2jGstLib/TwcInputSelector.c",
            "gst_input_selector_wait_running_time",
            778,
            pad,
            "Not waiting because active segment isn't in TIME format");
LABEL_146:
        g_mutex_unlock(v83);
        goto LABEL_37;
      }
LABEL_75:
      v28 = -1;
      goto LABEL_76;
    }
    v68 = ((guint32)(((guint64)(v25)) >> 32));
    v29 = gst_element_get_clock(v3);
    v95 = (TwcA52MdCapture *)v29;
    v26 = v68;
    if ( v29 == 0 )
      goto LABEL_75;
    v30 = gst_clock_get_time(v29);
    v31 = gst_element_get_base_time(v3);   /* 42f976: full 64-bit edx:eax compare */
    v28 = v30 >= v31 ? v30 - v31 : 0LL;
    gst_object_unref(v95);
    v26 = v68;
LABEL_76:
    if ( pad == v72 || *(guint32 *)(v3 + 236) != 0 || pad[1].object.name != NULL )
      break;
    if ( *(guint32 *)(v3 + 232) != 0 )
    {
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          input_selector_debug,
          5,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_input_selector_wait_running_time",
          798,
          pad,
          "Waiting for selector to unblock");
    }
    else if ( (((guint32)(((guint64)(v28)) >> 32)) & (unsigned int)v28) == 0xFFFFFFFF )
    {
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          input_selector_debug,
          5,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_input_selector_wait_running_time",
          796,
          pad,
          "Waiting for active streams to advance. %u:%02u:%02u.%09u >= %u:%02u:%02u.%09u",
          (unsigned int)(((guint64)(((guint64)(guint32)(v26) << 32) | (guint32)(v81))) / 0x34630B8A000LL),
          (unsigned int)(((guint64)(((guint64)(guint32)(v26) << 32) | (guint32)(v81))) / 0xDF8475800LL % 0x3C),
          (unsigned int)(((guint64)(((guint64)(guint32)(v26) << 32) | (guint32)(v81))) / 0x3B9ACA00 % 0x3C),
          (unsigned int)(((guint64)(((guint64)(guint32)(v26) << 32) | (guint32)(v81))) % 0x3B9ACA00),
          99,
          99,
          99,
          999999999);
    }
    else
    {
      if ( (gint64)v28 > ((gint64)(((guint64)(guint32)(v26) << 32) | (guint32)(v81))) )
        break;
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          input_selector_debug,
          5,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_input_selector_wait_running_time",
          796,
          pad,
          "Waiting for active streams to advance. %u:%02u:%02u.%09u >= %u:%02u:%02u.%09u",
          (unsigned int)(((guint64)(((guint64)(guint32)(v26) << 32) | (guint32)(v81))) / 0x34630B8A000LL),
          (unsigned int)(((guint64)(((guint64)(guint32)(v26) << 32) | (guint32)(v81))) / 0xDF8475800LL % 0x3C),
          (unsigned int)(((guint64)(((guint64)(guint32)(v26) << 32) | (guint32)(v81))) / 0x3B9ACA00 % 0x3C),
          (unsigned int)(((guint64)(((guint64)(guint32)(v26) << 32) | (guint32)(v81))) % 0x3B9ACA00),
          (unsigned int)(v28 / 0x34630B8A000LL),
          (unsigned int)(v28 / 0xDF8475800LL % 0x3C),
          (unsigned int)(v28 / 0x3B9ACA00 % 0x3C),
          (unsigned int)(v28 % 0x3B9ACA00));
    }
    g_cond_wait(v3 + 220, v83);
  }
  g_mutex_unlock(v83);
  if ( *(guint32 *)(v3 + 236) == 0 && pad[1].object.name == NULL )
  {
LABEL_37:
    g_mutex_lock(v83);
    goto LABEL_38;
  }
flushing:
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      input_selector_debug,
      5,
      "../I2jGstLib/TwcInputSelector.c",
      "gst_selector_pad_chain",
      1227,
      pad,
      "We are flushing, discard buffer %p",
      buf);
  gst_mini_object_unref(buf);
  return GST_FLOW_FLUSHING;
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_get_property
 * ADDRESS  : 0x0042fabc .. 0x0042fd16   (IDA ea 0x42fabc)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1527   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xab35b
 * STATUS   : ok (hexrays)
 * SUMMARY  : getter for n-pads/active-pad/sync-streams/sync-mode/cache-buffers
 * ========================================================================= */
static void gst_input_selector_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec)
{
  int v4;
  const char *v5;
  const char *v6;
  TwcA52MetaQueueSrc *p_qdata;
  guint v8;
  int type;
  int v10;
  GValue *v11; // [esp+8h] [ebp-54h]
  GParamSpec *v12; // [esp+Ch] [ebp-50h]
  int v13; // [esp+3Ch] [ebp-20h]
  int v14; // [esp+3Ch] [ebp-20h]
  int v15; // [esp+3Ch] [ebp-20h]
  int v16; // [esp+3Ch] [ebp-20h]
  int v17; // [esp+3Ch] [ebp-20h]
  int v18; // [esp+3Ch] [ebp-20h]
  int v19; // [esp+3Ch] [ebp-20h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v18 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v10 = g_type_register_static_simple(
            type,
            v18,
            252,
            gst_input_selector_class_intern_init,
            296,
            gst_input_selector_init,
            0);
    if ( input_selector_debug == NULL )
    {
      v19 = v10;
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
      v10 = v19;
    }
    g_once_init_leave(&g_define_type_id__volatile, v10);
  }
  v4 = g_type_check_instance_cast(object, g_define_type_id__volatile);
  switch ( prop_id )
  {
    case 1u:
      v14 = v4;
      g_mutex_lock(&object[17].qdata);
      g_value_set_uint(value, *(guint32 *)(v14 + 192));
      g_mutex_unlock((TwcA52MetaQueueSrc *)&object[17].qdata);
      break;
    case 2u:
      v15 = v4;
      g_mutex_lock(&object[17].qdata);
      g_value_set_object(value, *(guint32 *)(v15 + 188));
      g_mutex_unlock((TwcA52MetaQueueSrc *)&object[17].qdata);
      break;
    case 3u:
      p_qdata = (TwcA52MetaQueueSrc *)&object[17].qdata;
      v16 = v4;
      g_mutex_lock(&object[17].qdata);
      v8 = *(guint32 *)(v16 + 200);
      goto LABEL_6;
    case 4u:
      v17 = v4;
      g_mutex_lock(&object[17].qdata);
      g_value_set_enum(value, *(guint32 *)(v17 + 204));
      g_mutex_unlock((TwcA52MetaQueueSrc *)&object[17].qdata);
      break;
    case 5u:
      p_qdata = (TwcA52MetaQueueSrc *)&object[17].qdata;
      v13 = v4;
      g_mutex_lock(&object[17].qdata);
      v8 = *(guint32 *)(v13 + 208);
LABEL_6:
      g_value_set_boolean(value, v8);
      g_mutex_unlock(p_qdata);
      break;
    default:
      v5 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
      v6 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
      g_log(
        0,
        16,
        "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
        "../I2jGstLib/TwcInputSelector.c:1559",
        "property",
        prop_id,
        pspec->name,
        v6,
        v5);
      break;
  }
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_set_property
 * ADDRESS  : 0x0042fd18 .. 0x0042ff6f   (IDA ea 0x42fd18)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1462   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xab677
 * STATUS   : ok (hexrays)
 * SUMMARY  : setter for the element properties
 * ========================================================================= */
static void gst_input_selector_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec)
{
  int v4;
  int v5;
  TwcA52MetaQueueSrc *p_qdata;
  const char *v7;
  const char *v8;
  TwcA52MetaQueueSrc *v9;
  GstPad *v10;
  TwcA52MetaQueueSrc *v11;
  int type;
  int v13;
  int v14; // [esp+38h] [ebp-24h]
  int v15; // [esp+38h] [ebp-24h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v14 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v13 = g_type_register_static_simple(
            type,
            v14,
            252,
            gst_input_selector_class_intern_init,
            296,
            gst_input_selector_init,
            0);
    if ( input_selector_debug == NULL )
    {
      v15 = v13;
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
      v13 = v15;
    }
    g_once_init_leave(&g_define_type_id__volatile, v13);
  }
  v4 = g_type_check_instance_cast(object, g_define_type_id__volatile);
  v5 = v4;
  if ( prop_id == 3 )
  {
    v11 = (TwcA52MetaQueueSrc *)(v4 + 212);
    g_mutex_lock(v4 + 212);
    *(guint32 *)(v5 + 200) = g_value_get_boolean(value);
    g_mutex_unlock(v11);
  }
  else
  {
    if ( prop_id <= 3 )
    {
      if ( prop_id == 2 )
      {
        v10 = (GstPad *)g_value_get_object(value);
        if ( v10 == NULL )
          v10 = *(GstPad **)(v5 + 240);
        p_qdata = (TwcA52MetaQueueSrc *)(v5 + 212);
        g_mutex_lock(v5 + 212);
        *(guint32 *)(v5 + 264) = 0;
        *(guint32 *)(v5 + 268) = 0;
        gst_input_selector_set_active_pad((TwcInputSelector *)v5, v10);
        goto LABEL_7;
      }
      goto LABEL_9;
    }
    if ( prop_id != 4 )
    {
      if ( prop_id == 5 )
      {
        p_qdata = (TwcA52MetaQueueSrc *)&object[17].qdata;
        g_mutex_lock(&object[17].qdata);
        *(guint32 *)(v5 + 208) = g_value_get_boolean(value);
LABEL_7:
        g_mutex_unlock(p_qdata);
        return;
      }
LABEL_9:
      v7 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
      v8 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
      g_log(
        0,
        16,
        "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
        "../I2jGstLib/TwcInputSelector.c:1511",
        "property",
        prop_id,
        pspec->name,
        v8,
        v7);
      return;
    }
    v9 = (TwcA52MetaQueueSrc *)(v4 + 212);
    g_mutex_lock(v4 + 212);
    *(guint32 *)(v5 + 204) = g_value_get_enum(value);
    g_mutex_unlock(v9);
  }
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_finalize
 * ADDRESS  : 0x0042ff70 .. 0x00430074   (IDA ea 0x42ff70)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1410   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xab9a8
 * STATUS   : ok (hexrays)
 * SUMMARY  : free the selector state
 * ========================================================================= */
static void gst_input_selector_finalize(GObject * object)
{
  int v1;
  int v2;
  int v3;
  int type;
  int v5;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v3 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v5 = g_type_register_static_simple(
           type,
           v3,
           252,
           gst_input_selector_class_intern_init,
           296,
           gst_input_selector_init,
           0);
    if ( input_selector_debug == NULL )
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
    g_once_init_leave(&g_define_type_id__volatile, v5);
  }
  v1 = g_type_check_instance_cast(object, g_define_type_id__volatile);
  g_mutex_clear(v1 + 212);
  g_cond_clear(v1 + 220);
  v2 = g_type_check_class_cast(parent_class, 80);
  (*(void (__cdecl **)(GObject *))(v2 + 24))(object);
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_dispose
 * ADDRESS  : 0x00430074 .. 0x00430178   (IDA ea 0x430074)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1398   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xabb65
 * STATUS   : ok (hexrays)
 * SUMMARY  : drop pad/object references
 * ========================================================================= */
static void gst_input_selector_dispose(GObject * object)
{
  int v1;
  TwcA52MdCapture *v2;
  int v3;
  int v4;
  int type;
  int v6;
  GstElement *v7; // [esp+4h] [ebp-28h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v4 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v6 = g_type_register_static_simple(
           type,
           v4,
           252,
           gst_input_selector_class_intern_init,
           296,
           gst_input_selector_init,
           0);
    if ( input_selector_debug == NULL )
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
    g_once_init_leave(&g_define_type_id__volatile, v6);
  }
  v1 = g_type_check_instance_cast(object, g_define_type_id__volatile);
  v2 = *(TwcA52MdCapture **)(v1 + 188);
  if ( v2 != NULL )
  {
    gst_object_unref(v2);
    *(guint32 *)(v1 + 188) = 0;
  }
  v3 = g_type_check_class_cast(parent_class, 80);
  (*(void (__cdecl **)(GObject *))(v3 + 20))(object);
}

/* ===========================================================================
 * FUNCTION : plugin_init
 * ADDRESS  : 0x00430178 .. 0x00430258   (IDA ea 0x430178)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1921   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xabcff
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstPluginInit: register twc-input-selector
 * ========================================================================= */
static gboolean plugin_init(GstPlugin * plugin)
{
  int v2;
  int type;
  int v4;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v2 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v4 = g_type_register_static_simple(
           type,
           v2,
           252,
           gst_input_selector_class_intern_init,
           296,
           gst_input_selector_init,
           0);
    if ( input_selector_debug == NULL )
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
    g_once_init_leave(&g_define_type_id__volatile, v4);
  }
  return gst_element_register(plugin, "twc-input-selector", 0, g_define_type_id__volatile) != 0;
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_event
 * ADDRESS  : 0x00430258 .. 0x0043043a   (IDA ea 0x430258)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1583   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xabe75
 * STATUS   : ok (hexrays)
 * SUMMARY  : src-pad event handler (latency/seek/tag aggregation)
 * ========================================================================= */
static gboolean gst_input_selector_event(GstPad * pad, GstObject * parent, GstEvent * event)
{
  int v3;
  int v4;
  int v5;
  int object;
  int v8;
  int type;
  int v10;
  gboolean v11; // [esp+2Ch] [ebp-40h]
  GValue item; // [esp+38h] [ebp-34h]

  memset(&item, 0, sizeof(item));
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v8 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v10 = g_type_register_static_simple(
            type,
            v8,
            252,
            gst_input_selector_class_intern_init,
            296,
            gst_input_selector_init,
            0);
    if ( input_selector_debug == NULL )
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
    g_once_init_leave(&g_define_type_id__volatile, v10);
  }
  v3 = g_type_check_instance_cast(parent, g_define_type_id__volatile);
  v4 = gst_element_iterate_sink_pads(v3);
  v11 = 0;
  while ( 1 )
  {
    while ( 1 )
    {
      v5 = gst_iterator_next(v4, &item);
      if ( v5 != 1 )
        break;
      object = g_value_get_object(&item);
      if ( g_list_find(0, object) == 0 )
      {
        gst_mini_object_ref(event);
        v11 |= gst_pad_push_event(object, event);
      }
      g_value_reset(&item);
    }
    if ( v5 == 0 )
      break;
    if ( v5 == 2 )
    {
      gst_iterator_resync(v4);
    }
    else if ( v5 == 3 )
    {
      if ( GST_LEVEL_ERROR <= _gst_debug_min )
        gst_debug_log(
          input_selector_debug,
          1,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_input_selector_event",
          1622,
          pad,
          "Could not iterate over sinkpads");
      break;
    }
  }
  g_value_unset(&item);
  gst_iterator_free(v4);
  g_list_free(0);
  gst_mini_object_unref(event);
  return v11;
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_query
 * ADDRESS  : 0x0043043c .. 0x00430c7d   (IDA ea 0x43043c)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1643   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xac234
 * STATUS   : ok (hexrays)
 * SUMMARY  : src-pad query handler (latency/position/duration aggregation)
 * ========================================================================= */
static gboolean gst_input_selector_query(GstPad * pad, GstObject * parent, GstQuery * query)
{
  int v3;
  gboolean result;
  GList *sinkpads;
  gboolean v6;
  gpointer data;
  int v8;
  gboolean v9;
  int v10;
  int v11;
  int v12;
  int v13;
  int v14;
  int type;
  int v16;
  guint64 v17; // rax
  guint64 resmax; // [esp+50h] [ebp-8Ch]
  int resmaxa; // [esp+50h] [ebp-8Ch]
  gboolean reslive; // [esp+5Ch] [ebp-80h]
  guint64 resmin; // [esp+60h] [ebp-7Ch]
  TwcInputSelector *sel; // [esp+68h] [ebp-74h]
  TwcA52MetaQueueSrc *v23; // [esp+6Ch] [ebp-70h]
  int v24; // [esp+6Ch] [ebp-70h]
  int v25; // [esp+70h] [ebp-6Ch]
  int v26; // [esp+74h] [ebp-68h]
  int v27; // [esp+78h] [ebp-64h]
  int v28; // [esp+7Ch] [ebp-60h]
  gboolean live[4]; // [esp+90h] [ebp-4Ch]
  guint64 min; // [esp+A0h] [ebp-3Ch]
  guint64 max; // [esp+B0h] [ebp-2Ch]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v14 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v16 = g_type_register_static_simple(
            type,
            v14,
            252,
            gst_input_selector_class_intern_init,
            296,
            gst_input_selector_init,
            0);
    if ( input_selector_debug == NULL )
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
    g_once_init_leave(&g_define_type_id__volatile, v16);
  }
  v3 = g_type_check_instance_cast(parent, g_define_type_id__volatile);
  sel = (TwcInputSelector *)v3;
  if ( query->type != GST_QUERY_LATENCY )
    return gst_pad_query_default(pad, parent, query);
  v23 = (TwcA52MetaQueueSrc *)(v3 + 212);
  g_mutex_lock(v3 + 212);
  sinkpads = sel->element.sinkpads;
  if ( sinkpads != NULL )
  {
    reslive = 0;
    resmax = -1;
    resmin = 0;
    v6 = 0;
    do
    {
      while ( 1 )
      {
        data = sinkpads->data;
        if ( gst_pad_peer_query(sinkpads->data, query) != 0 )
          break;
        sinkpads = sinkpads->next;
        if ( sinkpads == NULL )
          goto LABEL_23;
      }
      gst_query_parse_latency(query, live, &min, &max);
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      {
        if ( (((guint32)(((guint64)(max)) >> 32)) & (unsigned int)max) == 0xFFFFFFFF )
        {
          v28 = 99;
          v27 = 99;
          v26 = 999999999;
          v8 = 99;
        }
        else
        {
          v26 = max % 0x3B9ACA00;
          v27 = max / 0x3B9ACA00 % 0x3C;
          v28 = max / 0xDF8475800LL % 0x3C;
          v8 = max / 0x34630B8A000LL;
        }
        if ( (((guint32)(((guint64)(min)) >> 32)) & (unsigned int)min) == 0xFFFFFFFF )
          gst_debug_log(
            input_selector_debug,
            5,
            "../I2jGstLib/TwcInputSelector.c",
            "gst_input_selector_query",
            1679,
            data,
            "peer latency min %u:%02u:%02u.%09u, max %u:%02u:%02u.%09u, live %d",
            99,
            99,
            99,
            999999999,
            v8,
            v28,
            v27,
            v26,
            live[0]);
        else
          gst_debug_log(
            input_selector_debug,
            5,
            "../I2jGstLib/TwcInputSelector.c",
            "gst_input_selector_query",
            1679,
            data,
            "peer latency min %u:%02u:%02u.%09u, max %u:%02u:%02u.%09u, live %d",
            (unsigned int)(min / 0x34630B8A000LL),
            (unsigned int)(min / 0xDF8475800LL % 0x3C),
            (unsigned int)(min / 0x3B9ACA00 % 0x3C),
            (unsigned int)(min % 0x3B9ACA00),
            v8,
            v28,
            v27,
            v26,
            live[0]);
      }
      v9 = live[0];
      if ( live[0] != 0 )
      {
        if ( resmin < min )
          resmin = min;
        if ( (((guint32)(((guint64)(resmax)) >> 32)) & (unsigned int)resmax) == 0xFFFFFFFF )
        {
          resmax = max;
          if ( reslive != 0 )
            v9 = reslive;
          reslive = v9;
        }
        else
        {
          if ( resmax > max )
            resmax = max;
          if ( reslive != 0 )
            v9 = reslive;
          reslive = v9;
        }
      }
      v6 = 1;
      sinkpads = sinkpads->next;
    }
    while ( sinkpads != NULL );
LABEL_23:
    g_mutex_unlock(v23);
    result = v6;
    if ( v6 != 0 )
    {
      gst_query_set_latency(query, reslive, resmin, resmax);
      result = v6;
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      {
        if ( (((guint32)(((guint64)(resmax)) >> 32)) & (unsigned int)resmax) == 0xFFFFFFFF )
        {
          v11 = 99;
          v13 = 99;
          v10 = 999999999;
          v12 = 99;
        }
        else
        {
          v10 = resmax % 0x3B9ACA00;
          v11 = resmax / 0xDF8475800LL % 0x3C;
          v12 = resmax / 0x34630B8A000LL;
          v13 = resmax / 0x3B9ACA00 % 0x3C;
        }
        if ( resmin == -1 )
        {
          v25 = 99;
          v24 = 99;
          resmaxa = 999999999;
          v17 = (v17 & ~((guint64)0xFFFFFFFFu << 0)) | ((guint64)(guint32)(99) << 0);
        }
        else
        {
          resmaxa = resmin % 0x3B9ACA00;
          v24 = resmin / 0x3B9ACA00 % 0x3C;
          v25 = resmin / 0xDF8475800LL % 0x3C;
          v17 = resmin / 0x34630B8A000LL;
        }
        gst_debug_log(
          input_selector_debug,
          5,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_input_selector_query",
          1700,
          sel,
          "total latency min %u:%02u:%02u.%09u, max %u:%02u:%02u.%09u, live %d",
          (guint32)v17,
          v25,
          v24,
          resmaxa,
          v12,
          v11,
          v13,
          v10,
          reslive);
        return v6;
      }
    }
  }
  else
  {
    g_mutex_unlock(v23);
    return 0;
  }
  return result;
}

/* ===========================================================================
 * FUNCTION : gst_selector_pad_iterate_linked_pads
 * ADDRESS  : 0x00430c80 .. 0x00430e01   (IDA ea 0x430c80)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:478   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xac69a
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstPadIterateLinkedPadsFunction for the selector's src side
 * ========================================================================= */
static GstIterator * gst_selector_pad_iterate_linked_pads(GstPad * pad, GstObject * parent)
{
  int v2;
  TwcA52MetaQueueSrc *v3;
  GstPad *v4;
  int v6;
  int v7;
  int v8;
  int type;
  int v10;
  GstIterator *v11; // [esp+2Ch] [ebp-40h]
  GValue val; // [esp+38h] [ebp-34h]

  memset(&val, 0, sizeof(val));
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v8 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v10 = g_type_register_static_simple(
            type,
            v8,
            252,
            gst_input_selector_class_intern_init,
            296,
            gst_input_selector_init,
            0);
    if ( input_selector_debug == NULL )
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
    g_once_init_leave(&g_define_type_id__volatile, v10);
  }
  v2 = g_type_check_instance_cast(parent, g_define_type_id__volatile);
  v3 = (TwcA52MetaQueueSrc *)(v2 + 212);
  g_mutex_lock(v2 + 212);
  v4 = *(GstPad **)(v2 + 184);
  if ( pad == v4 )
  {
    v4 = *(GstPad **)(v2 + 188);
  }
  else if ( pad != *(GstPad **)(v2 + 188) )
  {
LABEL_4:
    g_mutex_unlock(v3);
    return NULL;
  }
  if ( v4 == NULL )
    goto LABEL_4;
  gst_object_ref(v4);
  g_mutex_unlock(v3);
  v6 = gst_pad_get_type();
  g_value_init(&val, v6);
  g_value_set_object(&val, v4);
  v7 = gst_pad_get_type();
  v11 = gst_iterator_new_single(v7, &val);   /* 430d38: (GST_TYPE_PAD, &val) */
  g_value_unset(&val);
  gst_object_unref(v4);   /* 430d50..430d53 */
  return v11;
}

/* ===========================================================================
 * FUNCTION : gst_selector_pad_query
 * ADDRESS  : 0x00430e04 .. 0x00430f34   (IDA ea 0x430e04)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:639   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xac972
 * STATUS   : ok (hexrays)
 * SUMMARY  : per-pad query handler (running-time etc.)
 * ========================================================================= */
static gboolean gst_selector_pad_query(GstPad * pad, GstObject * parent, GstQuery * query)
{
  int v4;
  TwcA52MetaQueueSrc *v5;
  int v6;
  int type;
  int v8;
  TwcInputSelector *v9; // [esp+2Ch] [ebp-20h]
  GstPad *v10; // [esp+2Ch] [ebp-20h]

  if ( query->type != GST_QUERY_ALLOCATION )
    return gst_pad_query_default(pad, parent, query);
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v6 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v8 = g_type_register_static_simple(
           type,
           v6,
           252,
           gst_input_selector_class_intern_init,
           296,
           gst_input_selector_init,
           0);
    if ( input_selector_debug == NULL )
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
    g_once_init_leave(&g_define_type_id__volatile, v8);
  }
  v4 = g_type_check_instance_cast(parent, g_define_type_id__volatile);
  if ( pad->direction == GST_PAD_SINK
    && (v5 = (TwcA52MetaQueueSrc *)(v4 + 212),
        v9 = (TwcInputSelector *)v4,
        g_mutex_lock(v4 + 212),
        v10 = gst_input_selector_activate_sinkpad(v9, pad),
        g_mutex_unlock(v5),
        pad != v10) )
  {
    return 0;
  }
  else
  {
    return gst_pad_query_default(pad, parent, query);
  }
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_change_state
 * ADDRESS  : 0x00430f34 .. 0x004312ae   (IDA ea 0x430f34)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1855   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xacc4c
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstElement state change vfunc
 * ========================================================================= */
static GstStateChangeReturn gst_input_selector_change_state(GstElement * element, GstStateChange transition)
{
  int v2;
  int v3;
  int v4;
  int v5;
  TwcA52MetaQueueSrc *v7;
  int v8;
  int v9;
  int v10;
  int v11;
  guint32 *i;
  guint32 *v13;
  TwcA52MetaQueueSrc *v14;
  int v15;
  guint32 *v16;
  guint32 *v17;
  int v18;
  int type;
  int v20;
  GParamSpec *v21; // [esp+4h] [ebp-48h]
  void *v22; // [esp+8h] [ebp-44h]
  GstStateChangeReturn v23; // [esp+28h] [ebp-24h]
  TwcA52MetaQueueSrc *v24; // [esp+2Ch] [ebp-20h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v18 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v20 = g_type_register_static_simple(
            type,
            v18,
            252,
            gst_input_selector_class_intern_init,
            296,
            gst_input_selector_init,
            0);
    if ( input_selector_debug == NULL )
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
    g_once_init_leave(&g_define_type_id__volatile, v20);
  }
  v2 = g_type_check_instance_cast(element, g_define_type_id__volatile);
  v3 = v2;
  if ( transition == GST_STATE_CHANGE_READY_TO_PAUSED )
  {
    v7 = (TwcA52MetaQueueSrc *)(v2 + 212);
    g_mutex_lock(v2 + 212);
    *(guint32 *)(v3 + 232) = 0;
    *(guint32 *)(v3 + 236) = 0;
    g_mutex_unlock(v7);
    v8 = gst_element_get_type();
    v9 = g_type_check_class_cast(parent_class, v8);
    return (*(GstStateChangeReturn (__cdecl **)(GstElement *, int))(v9 + 140))(element, 19);
  }
  else if ( transition == GST_STATE_CHANGE_PAUSED_TO_READY )
  {
    v24 = (TwcA52MetaQueueSrc *)(v2 + 212);
    g_mutex_lock(v2 + 212);
    *(guint32 *)(v3 + 232) = 0;
    *(guint32 *)(v3 + 236) = 1;
    g_cond_broadcast((GCond *)(v3 + 220));
    g_mutex_unlock(v24);
    v10 = gst_element_get_type();
    v11 = g_type_check_class_cast(parent_class, v10);
    v23 = (*(int (__cdecl **)(GstElement *))(v11 + 140))(element);
    g_mutex_lock(v24);
    if ( *(guint32 *)(v3 + 188) != 0 )
    {
      gst_object_unref(*(gpointer *)(v3 + 188));
      *(guint32 *)(v3 + 188) = 0;
    }
    for ( i = *(guint32 **)(v3 + 156); i != NULL; i = (guint32 *)i[1] )
    {
      v13 = (guint32 *)*i;
      v14 = (TwcA52MetaQueueSrc *)(*i + 12);
      g_mutex_lock(v14);
      v13[76] = 0;
      v13[77] = 0;
      v13[78] = 0;
      v13[79] = 0;
      v13[113] = 0;
      v13[80] = 0;
      v13[81] = 0;
      v13[84] = -1;
      v13[85] = -1;
      gst_segment_init(v13 + 86, 0);
      v13[114] = 0;
      v15 = v13[115];
      if ( v15 != 0 )
      {
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        {
          gst_debug_log(
            input_selector_debug,
            5,
            "../I2jGstLib/TwcInputSelector.c",
            "gst_selector_pad_free_cached_buffers",
            468,
            v13,
            "Freeing cached buffers");
          v15 = v13[115];
        }
        while ( 1 )
        {
          v16 = (guint32 *)g_queue_pop_head(v15);
          v17 = v16;
          if ( v16 == NULL )
            break;
          gst_mini_object_unref(*v16);
          g_slice_free1(112, v17);
          v15 = v13[115];
        }
        g_queue_free(v13[115]);
        v13[115] = 0;
      }
      g_mutex_unlock(v14);
      if ( v13[83] != 0 )
      {
        gst_mini_object_unref(v13[83]);
        v13[83] = 0;
      }
    }
    g_mutex_unlock(v24);
    return v23;
  }
  else
  {
    v4 = gst_element_get_type();
    v5 = g_type_check_class_cast(parent_class, v4);
    return (*(int (__cdecl **)(GstElement *, GstStateChange))(v5 + 140))(element, transition);
  }
}

/* ===========================================================================
 * FUNCTION : gst_selector_pad_init
 * ADDRESS  : 0x004312b0 .. 0x00431405   (IDA ea 0x4312b0)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:312   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xad0ca
 * STATUS   : ok (hexrays)
 * SUMMARY  : instance init for a selector pad
 * ========================================================================= */
static void gst_selector_pad_init(TwcSelectorPad * pad)
{
  GQueue *cached_buffers;
  guint32 *i;

  pad->always_ok = 1;
  g_mutex_lock(&pad->parent.object.lock);
  pad->active = 0;
  pad->pushed = 0;
  pad->eos = 0;
  pad->eos_sent = 0;
  pad->events_pending = 0;
  pad->discont = 0;
  pad->flushing = 0;
  pad->position = -1;
  gst_segment_init(&pad->segment, 0);
  pad->sending_cached_buffers = 0;
  cached_buffers = pad->cached_buffers;
  if ( cached_buffers != NULL )
  {
    if ( _gst_debug_min < GST_LEVEL_DEBUG )
      goto LABEL_5;
    gst_debug_log(
      input_selector_debug,
      5,
      "../I2jGstLib/TwcInputSelector.c",
      "gst_selector_pad_free_cached_buffers",
      468,
      pad,
      "Freeing cached buffers");
    for ( i = (guint32 *)g_queue_pop_head(pad->cached_buffers); i != NULL; i = (guint32 *)g_queue_pop_head(cached_buffers) )
    {
      gst_mini_object_unref(*i);
      g_slice_free1(112, i);
      cached_buffers = pad->cached_buffers;
LABEL_5:
      ;
    }
    g_queue_free(pad->cached_buffers);
    pad->cached_buffers = NULL;
  }
  g_mutex_unlock((TwcA52MetaQueueSrc *)&pad->parent.object.lock);
}

/* ===========================================================================
 * FUNCTION : gst_selector_pad_finalize
 * ADDRESS  : 0x00431408 .. 0x004314f1   (IDA ea 0x431408)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:319   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xad267
 * STATUS   : ok (hexrays)
 * SUMMARY  : free per-pad state incl. cached buffers
 * ========================================================================= */
static void gst_selector_pad_finalize(GObject * object)
{
  volatile guint ref_count;
  guint32 *i;
  int v3;

  if ( object[27].qdata != NULL )
    gst_mini_object_unref(object[27].qdata);
  ref_count = object[38].ref_count;
  if ( ref_count != 0 )
  {
    if ( _gst_debug_min < GST_LEVEL_DEBUG )
      goto LABEL_7;
    gst_debug_log(
      input_selector_debug,
      5,
      "../I2jGstLib/TwcInputSelector.c",
      "gst_selector_pad_free_cached_buffers",
      468,
      object,
      "Freeing cached buffers");
    for ( i = (guint32 *)g_queue_pop_head(object[38].ref_count); i != NULL; i = (guint32 *)g_queue_pop_head(ref_count) )
    {
      gst_mini_object_unref(*i);
      g_slice_free1(112, i);
      ref_count = object[38].ref_count;
LABEL_7:
      ;
    }
    g_queue_free(object[38].ref_count);
    *(guint *)&object[38].ref_count = 0;
  }
  v3 = g_type_check_class_cast(gst_selector_pad_parent_class, 80);
  (*(void (__cdecl **)(GObject *))(v3 + 24))(object);
}

/* ===========================================================================
 * FUNCTION : gst_selector_pad_get_property
 * ADDRESS  : 0x004314f4 .. 0x0043171c   (IDA ea 0x4314f4)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:351   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xad452
 * STATUS   : ok (hexrays)
 * SUMMARY  : getter for running-time/tags/active/always-ok
 * ========================================================================= */
static void gst_selector_pad_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec)
{
  const char *v4;
  const char *v5;
  volatile gsize v6;
  int parent;
  int v8;
  guint v9;
  gint64 running_time;   /* was guint: truncated the 64-bit result (431667/43166b store both halves) */
  GValue *v11;
  int v12;
  int type;
  int v14;

  if ( prop_id == 2 )
  {
    g_mutex_lock(&object[1]);
    g_value_set_boxed(value, object[27].qdata);
    g_mutex_unlock((TwcA52MetaQueueSrc *)&object[1]);
  }
  else if ( prop_id <= 2 )
  {
    if ( prop_id != 1 )
    {
LABEL_7:
      v4 = (const char *)g_type_name(object->g_type_instance.g_class->g_type);
      v5 = (const char *)g_type_name(pspec->g_type_instance.g_class->g_type);
      g_log(
        0,
        16,
        "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
        "../I2jGstLib/TwcInputSelector.c:381",
        "property",
        prop_id,
        pspec->name,
        v5,
        v4);
      return;
    }
    running_time = gst_selector_pad_get_running_time((TwcSelectorPad *)object);
    g_value_set_int64(value, running_time);   /* 431662..431673: 64-bit edx:eax */
  }
  else
  {
    if ( prop_id != 3 )
    {
      if ( prop_id == 4 )
      {
        g_mutex_lock(&object[1]);
        g_value_set_boolean((GObject *)value, object[27].ref_count);
        g_mutex_unlock((TwcA52MetaQueueSrc *)&object[1]);
        return;
      }
      goto LABEL_7;
    }
    if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
      && g_once_init_enter(&g_define_type_id__volatile) != 0 )
    {
      v12 = g_intern_static_string("TwcInputSelector");
      type = gst_element_get_type();
      v14 = g_type_register_static_simple(
              type,
              v12,
              252,
              gst_input_selector_class_intern_init,
              296,
              gst_input_selector_init,
              0);
      if ( input_selector_debug == NULL )
        input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                     "twc-input-selector",
                                                     0,
                                                     "An input stream selector element");
      g_once_init_leave(&g_define_type_id__volatile, v14);
    }
    v6 = g_define_type_id__volatile;
    parent = gst_object_get_parent(object);
    v8 = g_type_check_instance_cast(parent, v6);
    g_mutex_lock(v8 + 212);
    v9 = object == *(GObject **)(v8 + 188);
    g_mutex_unlock((TwcA52MetaQueueSrc *)(v8 + 212));
    g_value_set_boolean((GObject *)value, v9);
    gst_object_unref((gpointer)v8);   /* 2nd arg was stack residue */
  }
}

/* ===========================================================================
 * FUNCTION : forward_sticky_events
 * ADDRESS  : 0x0043171c .. 0x0043199f   (IDA ea 0x43171c)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:812   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xad7d1
 * STATUS   : ok (hexrays)
 * SUMMARY  : GstPadForeachFunction pushing sticky events to the newly linked downstream side
 * ========================================================================= */
static gboolean forward_sticky_events(GstPad * sinkpad, GstEvent * * event, gpointer user_data)
{
  guint32 *v3;
  guint32 *v4;
  GstEventType v5;
  int v6;
  const char *name;
  int v9;
  int type;
  int v11;
  int v12;
  int v13;
  int v14;
  int v15;
  int v16;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v9 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v11 = g_type_register_static_simple(
            type,
            v9,
            252,
            gst_input_selector_class_intern_init,
            296,
            gst_input_selector_init,
            0);
    if ( input_selector_debug == NULL )
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
    g_once_init_leave(&g_define_type_id__volatile, v11);
  }
  v3 = (guint32 *)g_type_check_instance_cast(user_data, g_define_type_id__volatile);
  v4 = v3;
  v5 = (*event)->type;
  if ( v5 != GST_EVENT_CAPS )
  {
    if ( v5 == GST_EVENT_TAG )
      return 1;
    if ( v5 != GST_EVENT_STREAM_START )
      goto LABEL_5;
  }
  if ( v3[47] == v3[60] && v3[61] != 0 )
  {
LABEL_5:
    if ( v5 == GST_EVENT_SEGMENT )
    {
      if ( g_atomic_pointer_get(&selector_pad_type_id) == 0
        && g_once_init_enter(&selector_pad_type_id) != 0 )
      {
        v14 = g_intern_static_string("TwcSelectorPad");
        v15 = gst_pad_get_type();
        v16 = g_type_register_static_simple(
                v15,
                v14,
                116,
                gst_selector_pad_class_intern_init,
                464,
                gst_selector_pad_init,
                0);
        g_once_init_leave(&selector_pad_type_id, v16);
      }
      v12 = g_type_check_instance_cast(sinkpad, selector_pad_type_id);
      v13 = gst_event_new_segment(v12 + 344);
      gst_event_set_seqnum(v13, sinkpad[1].activatenotify);
      gst_pad_push_event(v4[46], v13);
    }
    else if ( v5 != GST_EVENT_STREAM_START )
    {
      v6 = gst_mini_object_ref(*event);
      gst_pad_push_event(v4[46], v6);
    }
    return 1;
  }
  if ( _gst_debug_min < GST_LEVEL_INFO )
    return 1;
  name = (const char *)gst_event_type_get_name((*event)->type);
  gst_debug_log(
    input_selector_debug,
    4,
    "../I2jGstLib/TwcInputSelector.c",
    "forward_sticky_events",
    822,
    sinkpad,
    "Dropped sticky event: %s",
    name);
  return 1;
}

/* ===========================================================================
 * FUNCTION : gst_selector_pad_event
 * ADDRESS  : 0x004319a0 .. 0x00432198   (IDA ea 0x4319a0)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:500   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xadbf6
 * STATUS   : ok (hexrays)
 * SUMMARY  : per-pad event handler (sticky-event bookkeeping, segment)
 * ========================================================================= */
static gboolean gst_selector_pad_event(GstPad * pad, GstObject * parent, GstEvent * event)
{
  int v3;
  GstPad *v4;
  GstPad *v5;
  GstEventType v6;
  gboolean v7; // cc
  unsigned int v8;
  GHook *hooks;
  gpointer dummy3;
  const char *name;
  GDestroyNotify activatemodenotify;
  guint32 *v14;
  GstEvent *v15;
  int v16;
  int type;
  int v18;
  int v19;
  guint32 flags;
  const void *v21;
  int v22;
  int v23;
  int v24;
  int v25;
  GParamSpec *v26; // [esp+4h] [ebp-58h]
  void *v27; // [esp+8h] [ebp-54h]
  GstPad *v28; // [esp+24h] [ebp-38h]
  const void *v29; // [esp+24h] [ebp-38h]
  int v30; // [esp+24h] [ebp-38h]
  gboolean forward; // [esp+28h] [ebp-34h]
  GHook *control_bindings; // [esp+2Ch] [ebp-30h]
  GstTagList *tags; // [esp+3Ch] [ebp-20h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    v16 = g_intern_static_string("TwcInputSelector");
    type = gst_element_get_type();
    v18 = g_type_register_static_simple(
            type,
            v16,
            252,
            gst_input_selector_class_intern_init,
            296,
            gst_input_selector_init,
            0);
    if ( input_selector_debug == NULL )
      input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                   "twc-input-selector",
                                                   0,
                                                   "An input stream selector element");
    g_once_init_leave(&g_define_type_id__volatile, v18);
  }
  v3 = g_type_check_instance_cast(parent, g_define_type_id__volatile);
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      input_selector_debug,
      5,
      "../I2jGstLib/TwcInputSelector.c",
      "gst_selector_pad_event",
      512,
      pad,
      "received event %p",
      event);
  g_mutex_lock(v3 + 212);
  v4 = *(GstPad **)(v3 + 188);
  v28 = gst_input_selector_activate_sinkpad((TwcInputSelector *)v3, pad);
  g_mutex_unlock((TwcA52MetaQueueSrc *)(v3 + 212));
  if ( v4 != v28 && pad == v28 )
  {
    v19 = g_type_check_instance_cast(v3, 80);
    g_object_notify(v19, "active-pad");
  }
  g_mutex_lock(v3 + 212);
  v5 = gst_input_selector_activate_sinkpad((TwcInputSelector *)v3, pad);
  v6 = event->type;
  if ( pad != v5 )
  {
LABEL_25:
    forward = 0;
    v7 = (unsigned int)v6 <= GST_EVENT_SEGMENT;
    if ( v6 == GST_EVENT_SEGMENT )
      goto LABEL_12;
    goto LABEL_26;
  }
  switch ( v6 )
  {
    case GST_EVENT_CAPS:
      goto LABEL_66;
    case GST_EVENT_TAG:
      goto LABEL_47;
    case GST_EVENT_STREAM_START:
LABEL_66:
      if ( *(guint32 *)(v3 + 188) != *(guint32 *)(v3 + 240) || *(guint32 *)(v3 + 244) == 0 )
      {
        if ( GST_LEVEL_INFO <= _gst_debug_min )
        {
          name = (const char *)gst_event_type_get_name(event->type);
          gst_debug_log(
            input_selector_debug,
            4,
            "../I2jGstLib/TwcInputSelector.c",
            "gst_selector_pad_event",
            536,
            pad,
            "Dropped sticky event: %s",
            name);
          v6 = event->type;
        }
        goto LABEL_25;
      }
      break;
    default:
      break;
  }
  forward = 1;
  v7 = (unsigned int)v6 <= GST_EVENT_SEGMENT;
  if ( v6 == GST_EVENT_SEGMENT )
  {
LABEL_12:
    gst_event_copy_segment(event, &pad[1].object.control_rate);
    pad[1].activatenotify = (GDestroyNotify)gst_event_get_seqnum(event);
    control_bindings = (GHook *)pad[1].object.control_bindings;
    v8 = *((guint32 *)&pad[1].object.control_bindings + 1);
    hooks = pad[1].probes.hooks;
    dummy3 = pad[1].probes.dummy3;
    if ( ((guint32)v8 & (guint32)control_bindings) == 0xFFFFFFFF )
      goto LABEL_49;
    if ( v8 > (unsigned int)dummy3 )
      goto LABEL_14;
    if ( v8 < (unsigned int)dummy3 || control_bindings < hooks )
    {
LABEL_49:
      pad[1].object.control_bindings = (GList *)hooks;
      *((guint32 *)&pad[1].object.control_bindings + 1) = dummy3;
    }
    else if ( ((guint64)(((guint64)(guint32)(v8) << 32) | (guint32)(control_bindings))) > ((guint64)(((guint64)(guint32)((unsigned int)dummy3) << 32) | (guint32)(hooks))) )
    {
LABEL_14:
      pad[1].probes.hooks = control_bindings;
      pad[1].probes.dummy3 = (gpointer)v8;
      if ( forward != 0 )
      {
        gst_mini_object_unref(event);
        event = (GstEvent *)gst_event_new_segment(&pad[1].object.control_rate);
        gst_event_set_seqnum(event, pad[1].activatenotify);
      }
    }
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        input_selector_debug,
        5,
        "../I2jGstLib/TwcInputSelector.c",
        "gst_selector_pad_event",
        569,
        pad,
        "configured SEGMENT %p",
        &pad[1].object.control_rate);
    goto LABEL_18;
  }
LABEL_26:
  if ( !v7 )
  {
    if ( v6 != GST_EVENT_TAG )
    {
      if ( v6 == GST_EVENT_EOS )
      {
        pad[1].object.object.qdata = (GData *)1;
        if ( forward != 0 )
        {
          pad[1].object.lock.i[0] = 1;
          forward = 1;
        }
        else
        {
          if ( g_atomic_pointer_get(&selector_pad_type_id) == 0
            && g_once_init_enter(&selector_pad_type_id) != 0 )
          {
            v30 = g_intern_static_string("TwcSelectorPad");
            v24 = gst_pad_get_type();
            v25 = g_type_register_static_simple(
                    v24,
                    v30,
                    116,
                    gst_selector_pad_class_intern_init,
                    464,
                    gst_selector_pad_init,
                    0);
            g_once_init_leave(&selector_pad_type_id, v25);
          }
          v23 = g_type_check_instance_cast(v5, selector_pad_type_id);
          if ( *(guint32 *)(v23 + 312) != 0 )
            forward = *(guint32 *)(v23 + 316) == 0;
          *(guint32 *)(v23 + 316) = 1;
        }
        if ( GST_LEVEL_DEBUG <= _gst_debug_min )
          gst_debug_log(
            input_selector_debug,
            5,
            "../I2jGstLib/TwcInputSelector.c",
            "gst_selector_pad_event",
            611,
            pad,
            "received EOS");
      }
      goto LABEL_18;
    }
    if ( forward != 0 )
    {
      gst_event_parse_tag(event, &tags);
      flags = pad[1].object.flags;
      v21 = (const void *)gst_tag_list_merge(flags, tags, 2);
      pad[1].object.flags = v21;
      if ( flags != 0 )
      {
        v29 = v21;
        gst_mini_object_unref(flags);
        v21 = v29;
      }
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
        gst_debug_log(
          input_selector_debug,
          5,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_selector_pad_event",
          587,
          pad,
          "received tags %p",
          v21);
      g_mutex_unlock((TwcA52MetaQueueSrc *)(v3 + 212));
      v22 = g_type_check_instance_cast(pad, 80);
      g_object_notify(v22, "tags");
      goto LABEL_19;
    }
LABEL_47:
    g_mutex_unlock((TwcA52MetaQueueSrc *)(v3 + 212));
    goto LABEL_42;
  }
  if ( v6 == GST_EVENT_FLUSH_START )
  {
    pad[1].object.name = (gchar *)1;
    g_cond_broadcast((GCond *)(v3 + 220));
  }
  else if ( v6 == GST_EVENT_FLUSH_STOP )
  {
    g_mutex_lock(&pad->object.lock);
    pad[1].object.object.g_type_instance.g_class = NULL;
    *(guint *)&pad[1].object.object.ref_count = 0;
    pad[1].object.object.qdata = NULL;
    pad[1].object.lock.i[0] = 0;
    pad[1].activatemodefunc = NULL;
    pad[1].object.lock.i[1] = 0;
    pad[1].object.name = NULL;
    pad[1].object.control_bindings = (GList *)-1;
    *((guint32 *)&pad[1].object.control_bindings + 1) = -1;
    gst_segment_init(&pad[1].object.control_rate, 0);
    pad[1].activatemodedata = NULL;
    activatemodenotify = pad[1].activatemodenotify;
    if ( activatemodenotify != NULL )
    {
      if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      {
        gst_debug_log(
          input_selector_debug,
          5,
          "../I2jGstLib/TwcInputSelector.c",
          "gst_selector_pad_free_cached_buffers",
          468,
          pad,
          "Freeing cached buffers");
        activatemodenotify = pad[1].activatemodenotify;
      }
      while ( 1 )
      {
        v14 = (guint32 *)g_queue_pop_head(activatemodenotify);
        if ( v14 == NULL )
          break;
        gst_mini_object_unref(*v14);
        g_slice_free1(112, v14);
        activatemodenotify = pad[1].activatemodenotify;
      }
      g_queue_free(pad[1].activatemodenotify);
      pad[1].activatemodenotify = NULL;
    }
    g_mutex_unlock((TwcA52MetaQueueSrc *)&pad->object.lock);
    g_mutex_unlock((TwcA52MetaQueueSrc *)(v3 + 212));
    if ( forward != 0 )
      goto LABEL_19;
    goto LABEL_42;
  }
LABEL_18:
  g_mutex_unlock((TwcA52MetaQueueSrc *)(v3 + 212));
  if ( forward != 0 )
  {
LABEL_19:
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        input_selector_debug,
        5,
        "../I2jGstLib/TwcInputSelector.c",
        "gst_selector_pad_event",
        621,
        pad,
        "forwarding event");
    return gst_pad_push_event(*(guint32 *)(v3 + 184), event);
  }
LABEL_42:
  v15 = event;
  if ( (event->type & 8) != 0 )
  {
    pad[1].activatemodefunc = (GstPadActivateModeFunction)1;
    v15 = event;
  }
  gst_mini_object_unref(v15);
  return 1;
}

/* ===========================================================================
 * FUNCTION : gst_selector_pad_get_type
 * ADDRESS  : 0x00432198 .. 0x00432221   (IDA ea 0x432198)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:225   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xae60a
 * STATUS   : ok (hexrays)
 * ========================================================================= */
GType gst_selector_pad_get_type(void)
{
  int v1;
  int type;
  int v3;

  if ( g_atomic_pointer_get(&selector_pad_type_id) == 0
    && g_once_init_enter(&selector_pad_type_id) != 0 )
  {
    v1 = g_intern_static_string("TwcSelectorPad");
    type = gst_pad_get_type();
    v3 = g_type_register_static_simple(type, v1, 116, gst_selector_pad_class_intern_init, 464, gst_selector_pad_init, 0);
    g_once_init_leave(&selector_pad_type_id, v3);
  }
  return selector_pad_type_id;
}

/* ===========================================================================
 * FUNCTION : TwcEvtFwd_EvalEventType
 * ADDRESS  : 0x00432224 .. 0x00432266   (IDA ea 0x432224)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:238   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xae6f2
 * STATUS   : ok (hexrays)
 * SUMMARY  : map a GstEventType to its TwcEvtFwd forwarding policy class
 * ========================================================================= */
TwcEvtFwd TwcEvtFwd_EvalEventType(TwcInputSelector * self, GstEventType evty)
{
  if ( evty == GST_EVENT_CAPS )
    return TwcEvtFwd_MasterFirst;
  if ( (unsigned int)evty <= GST_EVENT_CAPS )
  {
    if ( evty != GST_EVENT_STREAM_START )
      return TwcEvtFwd_Always;
    return TwcEvtFwd_MasterFirst;
  }
  if ( evty != GST_EVENT_TAG )
  {
    if ( evty == GST_EVENT_EOS )
      return TwcEvtFwd_EOS;
    return TwcEvtFwd_Always;
  }
  return TwcEvtFwd_Never;
}

/* ===========================================================================
 * FUNCTION : TwcEvtFwd_ShouldFwd
 * ADDRESS  : 0x00432268 .. 0x004322b0   (IDA ea 0x432268)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:261   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xae718
 * STATUS   : ok (hexrays)
 * SUMMARY  : TRUE when events of this type must be forwarded across a switch
 * ========================================================================= */
gboolean TwcEvtFwd_ShouldFwd(TwcInputSelector * self, GstEventType evty)
{
  if ( evty != GST_EVENT_CAPS )
  {
    if ( evty == GST_EVENT_TAG )
      return 0;
    if ( evty != GST_EVENT_STREAM_START )
      return 1;
  }
  return self->active_sinkpad == self->master_sinkpad && self->master_first != 0;
}

/* ===========================================================================
 * FUNCTION : gst_input_selector_get_type
 * ADDRESS  : 0x004322b0 .. 0x0043236d   (IDA ea 0x4322b0)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1260   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xae78e
 * STATUS   : ok (hexrays)
 * ========================================================================= */
GType gst_input_selector_get_type(void)
{
  int v1;
  int type;
  int v3;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile) != 0
    || g_once_init_enter(&g_define_type_id__volatile) == 0 )
  {
    return g_define_type_id__volatile;
  }
  v1 = g_intern_static_string("TwcInputSelector");
  type = gst_element_get_type();
  v3 = g_type_register_static_simple(
         type,
         v1,
         252,
         gst_input_selector_class_intern_init,
         296,
         gst_input_selector_init,
         0);
  if ( input_selector_debug == NULL )
    input_selector_debug = (GstDebugCategory *)_gst_debug_category_new(
                                                 "twc-input-selector",
                                                 0,
                                                 "An input stream selector element");
  g_once_init_leave(&g_define_type_id__volatile, v3);
  return g_define_type_id__volatile;
}

/* ===========================================================================
 * FUNCTION : twc_input_selector_install
 * ADDRESS  : 0x00432370 .. 0x004323db   (IDA ea 0x432370)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1933   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xae8a5
 * STATUS   : ok (hexrays)
 * SUMMARY  : one-time element registration helper
 * ========================================================================= */
void twc_input_selector_install(void)
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twc-input-selector",
         "input-slector w/twc enhancements",
         plugin_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install Input-Selector\n");
}

/* ===========================================================================
 * FUNCTION : TwcInputSelector_TimedSwitch
 * ADDRESS  : 0x004323dc .. 0x0043243c   (IDA ea 0x4323dc)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1968   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xae964
 * STATUS   : ok (hexrays)
 * SUMMARY  : switch to pad at the given running time (frame-accurate)
 * ========================================================================= */
gboolean TwcInputSelector_TimedSwitch(GstElement * sel_, GstPad * pad, gint64 switch_time)
{
  if ( pad == NULL )
    pad = (GstPad *)sel_[1].object._gst_reserved;
  g_mutex_lock(&sel_[1].object.flags);
  sel_[1].state_cookie = pad;
  *(guint64 *)sel_[1].state_cond.i = switch_time;
  g_mutex_unlock((TwcA52MetaQueueSrc *)&sel_[1].object.flags);
  return 1;
}

/* ===========================================================================
 * FUNCTION : TwcInputSelector_SwitchNextFrom
 * ADDRESS  : 0x0043243c .. 0x004325a3   (IDA ea 0x43243c)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:1986   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xaea0a
 * STATUS   : ok (hexrays)
 * SUMMARY  : schedule a switch to the pad following from_pad
 * ========================================================================= */
gboolean TwcInputSelector_SwitchNextFrom(GstElement * sel_, GstPad * from_pad)
{
  GstPad *ref_count;
  GstPad *state_cookie;
  GParamSpec *v5; // [esp+4h] [ebp-48h]
  void *v6; // [esp+8h] [ebp-44h]
  int v7; // [esp+10h] [ebp-3Ch]
  GstElement *v8; // [esp+14h] [ebp-38h]
  const char *v9; // [esp+18h] [ebp-34h]
  GstPad *v10; // [esp+3Ch] [ebp-10h]

  g_mutex_lock(&sel_[1].object.flags);
  ref_count = (GstPad *)sel_[1].object.object.ref_count;
  if ( ref_count == from_pad )
  {
    if ( *(guint64 *)sel_[1].state_cond.i != 0 )
    {
      state_cookie = (GstPad *)sel_[1].state_cookie;
      sel_[1].state_cookie = 0;
      sel_[1].state_cond.i[0] = 0;
      sel_[1].state_cond.i[1] = 0;
      if ( _gst_debug_min < GST_LEVEL_WARNING )
      {
LABEL_9:
        gst_input_selector_set_active_pad((TwcInputSelector *)sel_, state_cookie);
        g_cond_broadcast((GCond *)(&sel_[1].object.control_bindings + 1));
        goto LABEL_4;
      }
      v9 = "Switch Next early from %s to %s";
      v8 = sel_;
      v7 = 2011;
    }
    else
    {
      state_cookie = (GstPad *)sel_[1].object._gst_reserved;
      if ( _gst_debug_min < GST_LEVEL_WARNING )
        goto LABEL_9;
      v9 = "Switch Next from %s to master %s";
      v8 = sel_;
      v7 = 2020;
    }
    v10 = state_cookie;
    gst_debug_log(
      input_selector_debug,
      2,
      "../I2jGstLib/TwcInputSelector.c",
      "TwcInputSelector_SwitchNextFrom",
      v7,
      v8,
      v9);
    state_cookie = v10;
    goto LABEL_9;
  }
  if ( GST_LEVEL_WARNING <= _gst_debug_min )
    gst_debug_log(
      input_selector_debug,
      2,
      "../I2jGstLib/TwcInputSelector.c",
      "TwcInputSelector_SwitchNextFrom",
      1998,
      sel_,
      "Switch Next from %s ignored %s is active",
      from_pad->object.name,
      ref_count->object.name);
LABEL_4:
  g_mutex_unlock((TwcA52MetaQueueSrc *)&sel_[1].object.flags);
  return 1;
}

/* ===========================================================================
 * FUNCTION : TwcInputSelector_TimedSwitchPending
 * ADDRESS  : 0x004325a4 .. 0x004325bb   (IDA ea 0x4325a4)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:2033   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xaebbe
 * STATUS   : ok (hexrays)
 * SUMMARY  : TRUE while a timed switch is still pending
 * ========================================================================= */
gboolean TwcInputSelector_TimedSwitchPending(GstElement * sel_)
{
  return *(guint64 *)sel_[1].state_cond.i != 0;
}

/* ===========================================================================
 * FUNCTION : TwcInputSelector_FlushPad
 * ADDRESS  : 0x004325bc .. 0x00432602   (IDA ea 0x4325bc)
 * SOURCE   : ../I2jGstLib/TwcInputSelector.c:2041   (CU ../I2jGstLib/TwcInputSelector.c)
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0xaec1c
 * STATUS   : ok (hexrays)
 * SUMMARY  : flush one pad's queue/cache (public control API)
 * ========================================================================= */
gboolean TwcInputSelector_FlushPad(GstElement * sel_, GstPad * pad_, gboolean flush)
{
  g_mutex_lock(&sel_[1].object.flags);
  pad_[1].object.name = (gchar *)flush;
  g_cond_broadcast((TwcInputSelector *)(&sel_[1].object.control_bindings + 1));
  g_mutex_unlock((TwcA52MetaQueueSrc *)&sel_[1].object.flags);
  return 1;
}


/* [ARG-COUNT-RECOVERED] the old-style () cast calls group0_refine.py wrapped here are now typed calls with arguments taken from the disassembly (addresses cited inline). */
