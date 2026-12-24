/* ===========================================================================
 * TwcLocalOutMgr.c - "TwcLocalOutMgr" GObject: local preview output manager
 *              (TWC IntelliStar 2 HD I2 Pipeline, I2jGstLib).
 * ---------------------------------------------------------------------------
 * Purpose in the pipeline
 *   Subclass of TwcOutMgr (output-manager base class).  open() instantiates a
 *   per-instance local output chain inside the pipeline bin:
 *     video: queue(vid_local_queue<N>) -> videoconvert(vid_local_convert<N>)
 *            -> [deinterlace(vid_local_deinterlace<N>)] -> <video sink>
 *     audio: queue(aud_local_queue<N>) -> audioconvert(aud_local_convert<N>)
 *            -> audioresample(aud_local_resample<N>) -> <audio sink>
 *   where <N> = inst_no (a monotonically increasing counter handed out by the
 *   class).  The video link queue->convert is forced to
 *   "video/x-raw,format=YUY2".  Sink elements depend on vid_out_type /
 *   aud_out_type (see include/TwcLocalOutMgr.h): fakesink / d3dvideosink /
 *   autovideosink, and a factory picked from the CSWTCH_11 name table /
 *   "autoaudiosink".  get_pad() exposes the chain's "sink" pads (VID -> video
 *   queue, AUD -> audio queue).
 *
 * Key data structures
 *   TwcLocalOutMgr / TwcLocalOutMgrClass - see include/TwcLocalOutMgr.h.
 *   GType "TwcLocalOutMgr" (parent twc_out_mgr_get_type()), class size 104,
 *   instance size 80, class_init twc_local_out_mgr_class_intern_init,
 *   instance_init twc_local_out_mgr_init (g_type_register_static_simple).
 *
 * GStreamer hooks
 *   Not an element itself - it instantiates elements (queue, videoconvert,
 *   deinterlace, fakesink/d3dvideosink/autovideosink, audioconvert,
 *   audioresample, audio sinks) and links them into the GstBin given to the
 *   TwcOutMgrClass.open() vfunc.  deinterlace properties set:
 *     "mode"   = 2 - (deinterlace != 0)      (2=disabled, 1=interlaced)
 *     "method" = deinterlace_method          (default 4)
 *   d3dvideosink properties set:
 *     "enable-last-sample" = 0, "qos", and "window-title" = title when set.
 *   audio queue properties set: "max-size-buffers" = 0, "max-size-bytes" ...
 *
 *   NOTE (Hex-Rays): several vararg calls (g_object_set, gst_bin_add_many,
 *   gst_element_link_many) are only partially recovered in the raw output -
 *   their trailing property values / element pointers / NULL terminator are
 *   missing.  Each such call is marked; the visible arguments are kept
 *   verbatim.
 *
 * Traceability
 * ------------
 * Original CU : ../I2jGstLib/TwcLocalOutMgr.c
 *               (DWARF v2 CU in I2JPipeline.exe, MinGW/GCC 4.7.0, base 0x400000)
 * Refined from: decomp_raw/hd/TwcLocalOutMgr.c (Hex-Rays export)
 * Every function keeps its address + original name + original source line.
 * INFERRED statements are marked at the point of inference.
 * ========================================================================= */

#include <glib.h>    /* GObject boilerplate, g_strdup_printf, g_printerr */
#include <gst/gst.h> /* gst_element_factory_make, gst_bin_add_many, ... */
#include "TwcLocalOutMgr.h"
#include "TwcOutMgr.h"   /* twc_out_mgr_get_type (TwcOutMgr.c:8) */

/* --- file-scope statics (G_DEFINE_TYPE boilerplate) ---------------------- */

/* Parent class vtable pointer (raw name: twc_local_out_mgr_parent_class). */
static gpointer twc_local_out_mgr_parent_class = NULL;

/* Registered GType id (raw name: g_define_type_id__volatile_16118). */
static GType twc_local_out_mgr_type_id = 0;

/* Audio sink factory names indexed by aud_out_type - 1 (WAVEFORM/AUTO/FAKE):
 * GCC's CSWTCH table for a switch, .rdata 0x48ff1c, read from the exe; the
 * out-of-range default in _open() is "autoaudiosink". */
static const gchar *const CSWTCH_11[3] = { "waveformsink", "autoaudiosink", "fakesink" };

/* Class vfuncs installed by twc_local_out_mgr_class_intern_init (raw body
 * names: get_pad_0 / open; DWARF/original names: _get_pad / _open). */
static gboolean _open(TwcOutMgr *self_, GstBin *bin);
static GstPad *_get_pad(TwcOutMgr *self_, TwcOutMgrPadId padId);

/* ===========================================================================
 * FUNCTION : twc_local_out_mgr_init
 * ADDRESS  : 0x00405f24 .. 0x00405f4a   (IDA ea 0x405f24)
 * SOURCE   : ../I2jGstLib/TwcLocalOutMgr.c:265
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17667
 * SUMMARY  : Instance defaults: aud_out_type = AUTO, inst_no taken from (and
 *            incrementing) the class counter, deinterlace off,
 *            deinterlace_method = 4.
 * ========================================================================= */
void __cdecl twc_local_out_mgr_init(TwcLocalOutMgr *self)
{
  /* Class counter at class+100 (DWARF _TwcLocalOutMgrClass.inst_no); raw
   * reaches it as g_class[25].g_type. */
  TwcLocalOutMgrClass *klass = (TwcLocalOutMgrClass *)self->base.base.g_type_instance.g_class;

  self->aud_out_type = TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_AUTO;
  self->inst_no = klass->inst_no;
  klass->inst_no = klass->inst_no + 1;
  self->deinterlace = 0;
  self->deinterlace_method = 4;
}

/* ===========================================================================
 * FUNCTION : twc_local_out_mgr_class_intern_init
 * ADDRESS  : 0x00405f4c .. 0x00405f84   (IDA ea 0x405f4c)
 * SOURCE   : ../I2jGstLib/TwcLocalOutMgr.c:10
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1770f
 * SUMMARY  : Class init: save the parent class pointer and override the
 *            TwcOutMgrClass.get_pad (+72) and .open (+76) vfuncs.
 * ========================================================================= */
void __cdecl twc_local_out_mgr_class_intern_init(gpointer klass)
{
  TwcOutMgrClass *out_cls = (TwcOutMgrClass *)klass;

  twc_local_out_mgr_parent_class = (gpointer)g_type_class_peek_parent(klass);
  g_type_check_class_cast(klass, 80);   /* G_TYPE_CHECK_CLASS_CAST expansion;
                                         * 80 as decompiled (kept faithful) */
  out_cls->get_pad = _get_pad;          /* raw: dword offset 18 (== +72) */
  out_cls->open   = _open;              /* raw: dword offset 19 (== +76) */
}

/* ===========================================================================
 * FUNCTION : _open
 * ADDRESS  : 0x00405f84 .. 0x004064d8   (IDA ea 0x405f84)
 * SOURCE   : ../I2jGstLib/TwcLocalOutMgr.c:28
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1781b
 * SUMMARY  : TwcOutMgrClass.open: build + link the local video (and, unless
 *            aud_out_type == NONE, audio) element chain in *bin.  Returns
 *            TRUE on success; prints "Elements could not be linked
 *            (twc_local_out_mgrt)" / "Audio Elements could not be linked
 *            (twc_local_out_mgrt)" / "Can't create audio elements
 *            (twc_local_out_mgrt)" and returns FALSE on the failure paths.
 * ========================================================================= */
gboolean __cdecl _open(TwcOutMgr *self_, GstBin *bin)
{
  TwcLocalOutMgr *self;
  gchar *vid_queue_name;
  gchar *vid_convert_name;
  gchar *vid_deinterlace_name;
  gchar *vid_sink_name;
  gchar *aud_queue_name;
  gchar *aud_cvt_name;
  gchar *aud_resample_name;
  gchar *aud_sink_name;
  const gchar *aud_sink_factory;
  GstCaps *caps;
  unsigned int aud_sel;

  /* One-time GType registration (G_DEFINE_TYPE boilerplate). */
  if ( g_atomic_pointer_get(&twc_local_out_mgr_type_id) == 0
    && g_once_init_enter(&twc_local_out_mgr_type_id) != 0 )
  {
    GType parent_type = twc_out_mgr_get_type();
    GType new_type = g_type_register_static_simple(
            parent_type,
            g_intern_static_string("TwcLocalOutMgr"),
            104,                                /* class size */
            twc_local_out_mgr_class_intern_init,
            80,                                 /* instance size */
            twc_local_out_mgr_init,
            0);
    g_once_init_leave(&twc_local_out_mgr_type_id, new_type);
  }
  self = (TwcLocalOutMgr *)g_type_check_instance_cast(self_, twc_local_out_mgr_type_id);

  /* Element names, all suffixed with the instance number. */
  vid_queue_name     = g_strdup_printf("vid_local_queue%d", self->inst_no);
  vid_convert_name   = g_strdup_printf("vid_local_convert%d", self->inst_no);
  vid_deinterlace_name = g_strdup_printf("vid_local_deinterlace%d", self->inst_no);
  vid_sink_name      = g_strdup_printf("vid_local_sink%d", self->inst_no);
  aud_queue_name     = g_strdup_printf("aud_local_queue%d", self->inst_no);
  aud_cvt_name       = g_strdup_printf("aud_local_convert%d", self->inst_no);
  aud_resample_name  = g_strdup_printf("aud_local_resample%d", self->inst_no);
  aud_sink_name      = g_strdup_printf("aud_local_sink%d", self->inst_no);

  self->base.bin = bin;

  /* ---- video chain ---------------------------------------------------- */
  self->vid_out_queue   = gst_element_factory_make("queue", vid_queue_name);
  self->vid_convert     = gst_element_factory_make("videoconvert", vid_convert_name);
  self->vid_deinterlace = gst_element_factory_make("deinterlace", vid_deinterlace_name);
  /* 4060a8..4060e9 (Hex-Rays had truncated the varargs) */
  g_object_set(self->vid_deinterlace,
               "mode", 2 - (self->deinterlace != 0),
               "method", self->deinterlace_method,
               "tff", 1, NULL);

  switch ( self->vid_out_type )
  {
    case TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_FAKE:
      self->vid_sink = gst_element_factory_make("fakesink", vid_sink_name);
      break;
    case TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_D3D:
      self->vid_sink = gst_element_factory_make("d3dvideosink", vid_sink_name);
      if ( self->vid_sink != NULL )
      {
        /* 4061b7..406200 */
        g_object_set(self->vid_sink, "enable-last-sample", 0, "qos", 0,
                     "maximize", self->maximize,
                     "enable-navigation-events", self->nav_events, NULL);
      }
      if ( self->title != NULL )
      {
        /* Faithful to the raw: self->vid_sink may be NULL here (the
         * d3dvideosink creation failure path above). */
        g_object_set(self->vid_sink, "window-title", self->title, NULL);
      }
      break;
    case TWC_LOCAL_OUT_MGR_VID_OUT_TYPE_FILE:
      break;                                   /* no local sink in FILE mode */
    default:
      self->vid_sink = gst_element_factory_make("autovideosink", vid_sink_name);
      break;
  }

  /* 406121..406149 */
  gst_bin_add_many(bin, self->vid_out_queue, self->vid_convert,
                   self->vid_deinterlace, self->vid_sink, NULL);
  caps = gst_caps_from_string("video/x-raw,format=YUY2");
  if ( gst_element_link_filtered(self->vid_out_queue, self->vid_convert, caps) == 0
    || gst_element_link_many(self->vid_convert, self->vid_deinterlace, self->vid_sink, NULL) == 0 )
  {
    gst_mini_object_unref(caps);   /* == gst_caps_unref(caps) */
    g_printerr("Elements could not be linked (twc_local_out_mgrt).");
    return 0;
  }
  gst_mini_object_unref(caps);

  if ( self->aud_out_type == TWC_LOCAL_OUT_MGR_AUD_OUT_TYPE_NONE )
    goto CLEANUP;                  /* no audio chain requested */

  /* ---- audio chain ---------------------------------------------------- */
  self->aud_out_queue = gst_element_factory_make("queue", aud_queue_name);
  self->aud_convert   = gst_element_factory_make("audioconvert", aud_cvt_name);
  self->aud_resample  = gst_element_factory_make("audioresample", aud_resample_name);
  aud_sel = self->aud_out_type - 1;
  if ( aud_sel > 2 )
    aud_sink_factory = "autoaudiosink";
  else
    aud_sink_factory = CSWTCH_11[aud_sel];   /* WAVEFORM / AUTO / FAKE names */
  self->aud_sink = gst_element_factory_make(aud_sink_factory, aud_sink_name);

  if ( self->aud_out_queue != NULL && self->aud_convert != NULL
    && self->aud_resample != NULL && self->aud_sink != NULL )
  {
    /* 406389..4063cc: max-size-time 500 ms */
    g_object_set(self->aud_out_queue, "max-size-buffers", 0, "max-size-bytes", 0,
                 "max-size-time", (guint64)500000000, NULL);
    /* 4063d1..4063fc */
    gst_bin_add_many(bin, self->aud_out_queue, self->aud_convert, self->aud_resample,
                     self->aud_sink, NULL);
    /* 406401..406424 */
    if ( gst_element_link_many(self->aud_out_queue, self->aud_convert, self->aud_resample,
                               self->aud_sink, NULL) != 0 )
    {
CLEANUP:
      g_free(vid_queue_name);
      g_free(vid_convert_name);
      g_free(vid_sink_name);
      g_free(aud_queue_name);
      g_free(aud_cvt_name);
      g_free(aud_resample_name);
      g_free(aud_sink_name);
      /* NOTE (faithful): vid_deinterlace_name is not freed in the raw
       * output either (7 of the 8 name strings are freed). */
      return 1;
    }
    g_printerr("Audio Elements could not be linked (twc_local_out_mgrt).");
    return 0;
  }
  else
  {
    g_printerr("Can't create audio elements (twc_local_out_mgrt)\n");
    return 0;
  }
}

/* ===========================================================================
 * FUNCTION : _get_pad
 * ADDRESS  : 0x004064d8 .. 0x004065c0   (IDA ea 0x4064d8)
 * SOURCE   : ../I2jGstLib/TwcLocalOutMgr.c:227
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x17f02
 * SUMMARY  : TwcOutMgrClass.get_pad: the "sink" pad of the video queue (VID)
 *            or of the audio queue (AUD, when the audio chain exists); NULL
 *            otherwise.
 * ========================================================================= */
GstPad *__cdecl _get_pad(TwcOutMgr *self_, TwcOutMgrPadId padId)
{
  TwcLocalOutMgr *self;

  /* One-time GType registration (same boilerplate as _open). */
  if ( g_atomic_pointer_get(&twc_local_out_mgr_type_id) == 0
    && g_once_init_enter(&twc_local_out_mgr_type_id) != 0 )
  {
    GType parent_type = twc_out_mgr_get_type();
    GType new_type = g_type_register_static_simple(
           parent_type,
           g_intern_static_string("TwcLocalOutMgr"),
           104,
           twc_local_out_mgr_class_intern_init,
           80,
           twc_local_out_mgr_init,
           0);
    g_once_init_leave(&twc_local_out_mgr_type_id, new_type);
  }
  self = (TwcLocalOutMgr *)g_type_check_instance_cast(self_, twc_local_out_mgr_type_id);

  if ( padId == TWC_OUT_MGR_PAD_ID_VID )
    return gst_element_get_static_pad(self->vid_out_queue, "sink");
  if ( padId == TWC_OUT_MGR_PAD_ID_AUD )
  {
    if ( self->aud_out_queue != NULL )
      return gst_element_get_static_pad(self->aud_out_queue, "sink");
  }
  return NULL;
}

/* ===========================================================================
 * FUNCTION : twc_local_out_mgr_get_type
 * ADDRESS  : 0x004065c0 .. 0x00406649   (IDA ea 0x4065c0)
 * SOURCE   : ../I2jGstLib/TwcLocalOutMgr.c:10
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x18078
 * SUMMARY  : G_DEFINE_TYPE getter: register "TwcLocalOutMgr" once and return
 *            its GType.
 * ========================================================================= */
GType twc_local_out_mgr_get_type(void)
{
  if ( g_atomic_pointer_get(&twc_local_out_mgr_type_id) == 0
    && g_once_init_enter(&twc_local_out_mgr_type_id) != 0 )
  {
    GType parent_type = twc_out_mgr_get_type();
    GType new_type = g_type_register_static_simple(
           parent_type,
           g_intern_static_string("TwcLocalOutMgr"),
           104,
           twc_local_out_mgr_class_intern_init,
           80,
           twc_local_out_mgr_init,
           0);
    g_once_init_leave(&twc_local_out_mgr_type_id, new_type);
  }
  return twc_local_out_mgr_type_id;
}

/* ===========================================================================
 * FUNCTION : twc_local_out_mgr_new
 * ADDRESS  : 0x0040664c .. 0x004066e8   (IDA ea 0x40664c)
 * SOURCE   : ../I2jGstLib/TwcLocalOutMgr.c:18
 * DWARF    : DW_TAG_subprogram DIE @ .debug_info+0x1815f
 * SUMMARY  : g_object_new() a TwcLocalOutMgr (DWARF return type is
 *            TwcLocalOutMgr *; the raw shows a spurious TwcBarAvBin * from
 *            IDA's g_object_new typing).
 * ========================================================================= */
TwcLocalOutMgr *twc_local_out_mgr_new(void)
{
  /* Same one-time GType registration as twc_local_out_mgr_get_type(). */
  if ( g_atomic_pointer_get(&twc_local_out_mgr_type_id) == 0
    && g_once_init_enter(&twc_local_out_mgr_type_id) != 0 )
  {
    GType parent_type = twc_out_mgr_get_type();
    GType new_type = g_type_register_static_simple(
           parent_type,
           g_intern_static_string("TwcLocalOutMgr"),
           104,
           twc_local_out_mgr_class_intern_init,
           80,
           twc_local_out_mgr_init,
           0);
    g_once_init_leave(&twc_local_out_mgr_type_id, new_type);
  }
  return g_object_new(twc_local_out_mgr_type_id, 0);
}
