/* ===========================================================================
 * TwcNullOutMgr.c -- 'null' TwcOutMgr backend (discard outputs)
 *
 * Purpose in the pipeline
 * -----------------------
 * TwcOutMgr subclass (GType "TwcNullOutMgr", derived from TwcOutMgr via
 * twc_out_mgr_get_type) that sinks every requested output path into
 * queue -> fakesink chains instead of a real encoder/SDI/Cirrus output.
 * Used for runs where an output is configured but intentionally not played
 * (e.g. audio-only checks): it still exposes TwcOutMgr pads so the upstream
 * frame/audio muxers stay identical, but the data goes nowhere.  Each
 * instance numbers its elements ("nullout_*_<instance>").
 *
 * Key data structures
 * -------------------
 * - TwcNullOutMgr (../I2jGstLib/TwcNullOutMgr.h:30, size 64): TwcOutMgr base
 *   + do_audio/do_audio_em/do_dpi switches + per-path queue/sink element
 *   pairs (vid_frame_queue/vid_sink, aud_frame_queue[2]/aud_sink[2],
 *   dpi_queue/dpi_sink) + instance ordinal.
 * - TwcOutMgrClass vfuncs installed by the (GCC-inlined) class_init:
 *   get_pad (+72), open (+76), set_ccq (+80).
 *
 * GStreamer hooks: no element of its own; it builds stock "queue" and
 * "fakesink" elements inside the caller's GstBin.  No pads/properties/signals
 * are registered here (pads come from TwcOutMgr's contract: TWC_OUT_MGR_PAD_ID
 * _VID/_AUD/_AUD_EM/_DPI -> each chain head's "sink" pad).
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcNullOutMgr.c   Funcs: 8 @ 0x00447548 .. 0x00447d8c
 * Each function keeps address + original source line + DWARF DIE locator.
 * IDA renamed the file-static helpers with dedup suffixes (get_pad_4, open_4,
 * set_ccq_3); they are restored to their DWARF names (_get_pad, _open,
 * _set_ccq) below.
 * ===========================================================================*/

#include "TwcNullOutMgr.h"
#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>
#include "TwcOutMgr.h"
#include "TwcCcQueue.h"

/* File-scope statics (IDA data symbols; _NNNN suffixes are IDA dedup tags).
 * Table values live in .data and were not part of the function export. */
static int inst_16150;                    /* instance ordinal counter */
static const gchar *name_queue_16118[2] = {   /* name_queue :41, .rdata 0x4a0254 */
  "nullout_aud_frame_queue", "nullout_aud_em_frame_queue" };
static const gchar *name_sink_16119[2] = {    /* name_sink :42, .rdata 0x4a0284 */
  "nullout_aud_sink", "nullout_aud_em_sink" };
static GType g_define_type_id__volatile_16097;  /* G_DEFINE_TYPE_ONCE storage */
static gpointer twc_null_out_mgr_parent_class;  /* cached parent class */
static GstPad *__cdecl _get_pad(TwcOutMgr *self_, TwcOutMgrPadId padId);  /* TwcNullOutMgr.c */
static gboolean __cdecl _open(TwcOutMgr *self_, GstBin *bin);
static void __cdecl _set_ccq(TwcOutMgr *self_, TwcCcQueue *masterCcq);

/* NOTE: twc_null_out_mgr_class_init (../I2jGstLib/TwcNullOutMgr.c:223) has no
 * standalone body in the binary: GCC inlined it into
 * twc_null_out_mgr_class_intern_init below (the three vfunc stores). */

/* twc_null_out_mgr_init @ 0x447548   [0x00447548 .. 0x0044755b]
 *   orig ../I2jGstLib/TwcNullOutMgr.c:236   DWARF .debug_info+0x11aa71
 *   Instance init: hand out the next instance ordinal from the file-static
 *     counter (used in the generated element names).
 */
void __cdecl twc_null_out_mgr_init(TwcNullOutMgr *self)
{
  /* per-instance ordinal; feeds the 'nullout_*_%d' element names */
  self->instance = inst_16150++;
}

/* twc_null_out_mgr_class_intern_init @ 0x44755c   [0x0044755c .. 0x0044759b]
 *   orig ../I2jGstLib/TwcNullOutMgr.c:6   DWARF .debug_info+0x11ab27
 *   GType intern-init (G_DEFINE_TYPE boilerplate): cache the parent class,
 *     then -- with twc_null_out_mgr_class_init inlined -- install the three
 *     TwcOutMgrClass vfuncs get_pad/open/set_ccq.
 */
void __cdecl twc_null_out_mgr_class_intern_init(gpointer klass)
{
  twc_null_out_mgr_parent_class = (gpointer)g_type_class_peek_parent(klass);
  TwcOutMgrClass *oc = (TwcOutMgrClass *)G_OBJECT_CLASS(klass);   /* checked cast to GType 80 = G_TYPE_OBJECT */
  /* twc_null_out_mgr_class_init (../I2jGstLib/TwcNullOutMgr.c:223) is inlined
   * here; these are its TwcOutMgrClass vfunc installs (offsets +72/+76/+80): */
  oc->get_pad = _get_pad;
  oc->open    = _open;
  oc->set_ccq = _set_ccq;
}

/* _open_audio @ 0x44759c   [0x0044759c .. 0x0044770a]
 *   orig ../I2jGstLib/TwcNullOutMgr.c:38   DWARF .debug_info+0x11ac24
 *   Build one audio discard chain (ix 0 = audio, 1 = EM audio):
 *     name_queue/name_sink-derived 'queue' + 'fakesink' instance names,
 *     2-buffer queue, synced fakesink, added to bin and linked.
 *   ABI (asm): register args open_audio in %eax, self in %eax, ix in %edx, bin in %ecx
 */
gboolean _open_audio(TwcNullOutMgr *self, int ix, GstBin *bin)
{
  TwcGstThreadInfo *v6;
  int v7;
  TwcGstThreadInfo *v8;
  GstElement *v10;
  int v11;

  v6 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", name_queue_16118[ix], self->instance);
  v10 = (GstElement *)gst_element_factory_make("queue", v6);
  g_free(v6);
  self->aud_frame_queue[ix] = v10;               /* chain head; raw v7 = ix+8 addressed it via base offsets */
  v8 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", name_sink_16119[ix], self->instance);
  v11 = gst_element_factory_make("fakesink", v8);
  g_free(v8);
  self->aud_sink[ix] = (GstElement *)v11;
  /* 447634..44767b */
  g_object_set(self->aud_frame_queue[ix], "max-size-buffers", 2, "max-size-bytes", 0,
               "max-size-time", (guint64)0, NULL);
  g_object_set(self->aud_sink[ix], "sync", 1, NULL);
  gst_bin_add_many(bin, self->aud_frame_queue[ix], self->aud_sink[ix], NULL);   /* 4476a4 */
  if ( gst_element_link_many(self->aud_frame_queue[ix], self->aud_sink[ix], NULL) != 0 )
    return 1;
  g_printerr("Elements could not be linked (twc_null_out_mgr).");
  return 0;
}

/* _set_ccq @ 0x44770c   [0x0044770c .. 0x004477a5]
 *   orig ../I2jGstLib/TwcNullOutMgr.c:214   DWARF .debug_info+0x11af2a
 *   TwcOutMgrClass.set_ccq override: type-check only -- the null backend
 *     deliberately drops the CC queue (nothing is stored; matches the asm).
 */
static void __cdecl _set_ccq(TwcOutMgr *self_, TwcCcQueue *masterCcq)
{
  int v2;
  GType type;
  int v4;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_16097) == 0
    && g_once_init_enter(&g_define_type_id__volatile_16097) != 0 )
  {
    v2 = g_intern_static_string("TwcNullOutMgr");
    type = twc_out_mgr_get_type();
    v4 = g_type_register_static_simple(type, v2, 100, twc_null_out_mgr_class_intern_init, 64, twc_null_out_mgr_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_16097, v4);
  }
  /* INFERRED (marked): G_TYPE_CHECK_INSTANCE_CAST(self_,
   * twc_null_out_mgr_get_type(), TwcNullOutMgr).  _set_ccq is a no-op
   * override: the null backend deliberately drops the CC queue. */
  g_type_check_instance_cast(self_, (TwcCcQueue *)g_define_type_id__volatile_16097);
}

/* _get_pad @ 0x4477a8   [0x004477a8 .. 0x004478f0]
 *   orig ../I2jGstLib/TwcNullOutMgr.c:174   DWARF .debug_info+0x11b06c
 *   TwcOutMgrClass.get_pad override: hand out the 'sink' pad of the queue at
 *     the head of the requested chain (VID/AUD/AUD_EM/DPI), honouring the
 *     do_audio/do_audio_em/do_dpi switches; NULL when the path is off.
 */
static GstPad *__cdecl _get_pad(TwcOutMgr *self_, TwcOutMgrPadId padId)
{
  TwcNullOutMgr *v2;   /* was 'int v2; // eax': the dropped cast result */
  int v4;
  GType type;
  int v6;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_16097) == 0
    && g_once_init_enter(&g_define_type_id__volatile_16097) != 0 )
  {
    v4 = g_intern_static_string("TwcNullOutMgr");
    type = twc_out_mgr_get_type();
    v6 = g_type_register_static_simple(type, v4, 100, twc_null_out_mgr_class_intern_init, 64, twc_null_out_mgr_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_16097, v6);
  }
  /* INFERRED (marked): G_TYPE_CHECK_INSTANCE_CAST(self_,
   * twc_null_out_mgr_get_type(), TwcNullOutMgr).  Hex-Rays dropped the
   * cast-result assignment that defines v2 below (v2 == self_); recovered
   * from use, field names per the DWARF layout of TwcNullOutMgr. */
  v2 = (TwcNullOutMgr *)g_type_check_instance_cast(self_, (TwcCcQueue *)g_define_type_id__volatile_16097);
  switch ( padId )
  {
    case TWC_OUT_MGR_PAD_ID_AUD:
      if ( v2->do_audio == 0 )
        return NULL;
      return gst_element_get_static_pad((GstElement *)v2->aud_frame_queue[0], "sink");
    case TWC_OUT_MGR_PAD_ID_VID:
      return gst_element_get_static_pad((GstElement *)v2->vid_frame_queue, "sink");
    case TWC_OUT_MGR_PAD_ID_DPI:
      if ( v2->do_dpi == 0 )
        return NULL;
      return gst_element_get_static_pad((GstElement *)v2->dpi_queue, "sink");
    default:
      if ( padId == TWC_OUT_MGR_PAD_ID_AUD_EM && v2->do_audio != 0 && v2->do_audio_em != 0 )
        return gst_element_get_static_pad((GstElement *)v2->aud_frame_queue[1], "sink");
      return NULL;
  }
}

/* _open @ 0x4478f0   [0x004478f0 .. 0x00447c64]
 *   orig ../I2jGstLib/TwcNullOutMgr.c:77   DWARF .debug_info+0x11b1f4
 *   TwcOutMgrClass.open override: build the video queue->fakesink chain,
 *     optionally the audio/EM-audio chains (_open_audio) and the DPI chain,
 *     all named 'nullout_*_<instance>' and linked inside the caller's bin.
 */
static gboolean __cdecl _open(TwcOutMgr *self_, GstBin *bin)
{
  TwcNullOutMgr *v2;
  TwcNullOutMgr *v3;
  TwcGstThreadInfo *v4;
  int v5;
  TwcGstThreadInfo *v6;
  int v7;
  TwcGstThreadInfo *v9;
  int v10;
  TwcGstThreadInfo *v11;
  int v12;
  int v13;
  GType type;
  int v15;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_16097) == 0
    && g_once_init_enter(&g_define_type_id__volatile_16097) != 0 )
  {
    v13 = g_intern_static_string("TwcNullOutMgr");
    type = twc_out_mgr_get_type();
    v15 = g_type_register_static_simple(
            type,
            v13,
            100,
            twc_null_out_mgr_class_intern_init,
            64,
            twc_null_out_mgr_init,
            0);
    g_once_init_leave(&g_define_type_id__volatile_16097, v15);
  }
  /* INFERRED (marked): G_TYPE_CHECK_INSTANCE_CAST(self_,
   * twc_null_out_mgr_get_type(), TwcNullOutMgr); Hex-Rays dropped the
   * cast-result assignment that defines v2 below (v2 == self_). */
  v2 = (TwcNullOutMgr *)g_type_check_instance_cast(self_, (TwcCcQueue *)g_define_type_id__volatile_16097);
  v3 = v2;
  v2->base.bin = bin;
  v4 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", "nullout_vid_frame_queue", v2->instance);
  v5 = gst_element_factory_make("queue", v4);
  g_free(v4);
  v3->vid_frame_queue = (GstElement *)v5;
  v6 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", "nullout_vid_sink", v3->instance);
  v7 = gst_element_factory_make("fakesink", v6);
  g_free(v6);
  v3->vid_sink = (GstElement *)v7;
  /* 44799d..4479e3 */
  g_object_set(v3->vid_frame_queue, "max-size-buffers", 2, "max-size-bytes", 0,
               "max-size-time", (guint64)0, NULL);
  g_object_set(v3->vid_sink, "sync", 1, NULL);
  gst_bin_add_many(bin, v3->vid_frame_queue, v3->vid_sink, NULL);   /* 447a0b */
  if ( gst_element_link_many(v3->vid_frame_queue, v3->vid_sink, NULL) != 0
    && (v3->do_audio == 0
     || _open_audio(v3, 0, bin) != 0 && (v3->do_audio == 0 || v3->do_audio_em == 0 || _open_audio(v3, 1, bin) != 0)) )
  {
    if ( v3->do_dpi == 0 )
      return 1;
    v9 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", "nullout_dpi_queue", v3->instance);
    v10 = gst_element_factory_make("queue", v9);
    g_free(v9);
    v3->dpi_queue = (GstElement *)v10;
    v11 = (TwcGstThreadInfo *)g_strdup_printf("%s_%d", "nullout_dpi_sink", v3->instance);
    v12 = gst_element_factory_make("fakesink", v11);
    g_free(v11);
    v3->dpi_sink = (GstElement *)v12;
    /* 447ae0..447b26 */
    g_object_set(v3->dpi_queue, "max-size-buffers", 2, "max-size-bytes", 0,
                 "max-size-time", (guint64)0, NULL);
    g_object_set(v3->dpi_sink, "sync", 0, "async", 0, NULL);   /* 447b2b..447b59 */
    gst_bin_add_many(bin, v3->dpi_queue, v3->dpi_sink, NULL);   /* 447b5e */
    if ( gst_element_link_many(v3->dpi_queue, v3->dpi_sink, NULL) != 0 )
      return 1;
  }
  g_printerr("Elements could not be linked (twc_null_out_mgr).");
  return 0;
}

/* twc_null_out_mgr_get_type @ 0x447c64   [0x00447c64 .. 0x00447ced]
 *   orig ../I2jGstLib/TwcNullOutMgr.c:6   DWARF .debug_info+0x11b747
 *   G_DEFINE_TYPE_ONCE boilerplate: register 'TwcNullOutMgr' as a static
 *     GType deriving from twc_out_mgr_get_type() (class size 100, instance
 *     size 64).
 */
gsize twc_null_out_mgr_get_type()
{
  int v1;
  GType type;
  int v3;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_16097) == 0
    && g_once_init_enter(&g_define_type_id__volatile_16097) != 0 )
  {
    v1 = g_intern_static_string("TwcNullOutMgr");
    type = twc_out_mgr_get_type();
    v3 = g_type_register_static_simple(type, v1, 100, twc_null_out_mgr_class_intern_init, 64, twc_null_out_mgr_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_16097, v3);
  }
  return g_define_type_id__volatile_16097;
}

/* twc_null_out_mgr_new @ 0x447cf0   [0x00447cf0 .. 0x00447d8c]
 *   orig ../I2jGstLib/TwcNullOutMgr.c:13   DWARF .debug_info+0x11b82e
 *   g_object_new() wrapper returning a fresh TwcNullOutMgr (DWARF prototype:
 *     TwcNullOutMgr * twc_null_out_mgr_new(void) -- include_raw/hd/
 *     types_prototypes.h:978/.h decl :60 agree; the TwcBarAvBin* spelling was
 *     a Hex-Rays return-type guess and clashed with the header).
 */
TwcNullOutMgr *twc_null_out_mgr_new(void)
{
  int v1;
  GType type;
  int v3;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_16097) == 0
    && g_once_init_enter(&g_define_type_id__volatile_16097) != 0 )
  {
    v1 = g_intern_static_string("TwcNullOutMgr");
    type = twc_out_mgr_get_type();
    v3 = g_type_register_static_simple(type, v1, 100, twc_null_out_mgr_class_intern_init, 64, twc_null_out_mgr_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_16097, v3);
  }
  return g_object_new(g_define_type_id__volatile_16097, 0);
}
