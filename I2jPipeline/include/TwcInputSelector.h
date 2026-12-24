/* TwcInputSelector.h -- 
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
 * Reconstructed from I2JPipeline.exe DWARF (CU ../I2jGstLib/TwcInputSelector.c).
 * Types owned by this CU render with their DWARF member layout;
 * foreign types are forward declarations (full dumps: include_raw/hd/types_*.h).
 */
#pragma once

#include <glib.h>
#include <gst/gst.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */















/* ---- public API (DWARF decl lines in comments) ---- */

extern TwcEvtFwd TwcEvtFwd_EvalEventType(TwcInputSelector * self, GstEventType evty);  /* ../I2jGstLib/TwcInputSelector.c:238 */
extern gboolean TwcEvtFwd_ShouldFwd(TwcInputSelector * self, GstEventType evty);  /* ../I2jGstLib/TwcInputSelector.c:261 */
extern gboolean TwcInputSelector_FlushPad(GstElement * sel_, GstPad * pad_, gboolean flush);  /* ../I2jGstLib/TwcInputSelector.c:2041 */
extern gboolean TwcInputSelector_SwitchNextFrom(GstElement * sel_, GstPad * from_pad);  /* ../I2jGstLib/TwcInputSelector.c:1986 */
extern gboolean TwcInputSelector_TimedSwitch(GstElement * sel_, GstPad * pad, gint64 switch_time);  /* ../I2jGstLib/TwcInputSelector.c:1968 */
extern gboolean TwcInputSelector_TimedSwitchPending(GstElement * sel_);  /* ../I2jGstLib/TwcInputSelector.c:2033 */
extern GType gst_input_selector_get_type(void);  /* ../I2jGstLib/TwcInputSelector.c:1260 */
extern GType gst_selector_pad_get_type(void);  /* ../I2jGstLib/TwcInputSelector.c:225 */
extern void twc_input_selector_install(void);  /* ../I2jGstLib/TwcInputSelector.c:1933 */

/* File-static in the original build (defined in TwcInputSelector.c, not exported):
 *   forward_sticky_events, gst_input_selector_activate_sinkpad, gst_input_selector_active_pad_changed, gst_input_selector_block, gst_input_selector_change_state, gst_input_selector_class_intern_init, gst_input_selector_dispose, gst_input_selector_event, gst_input_selector_finalize, gst_input_selector_get_property, gst_input_selector_init, gst_input_selector_query, gst_input_selector_release_pad, gst_input_selector_request_new_pad, gst_input_selector_set_active_pad, gst_input_selector_set_property, gst_selector_pad_chain, gst_selector_pad_class_intern_init, gst_selector_pad_event, gst_selector_pad_finalize, gst_selector_pad_get_property, gst_selector_pad_get_running_time, gst_selector_pad_init, gst_selector_pad_iterate_linked_pads, gst_selector_pad_query, gst_selector_pad_set_property, plugin_init
 */
