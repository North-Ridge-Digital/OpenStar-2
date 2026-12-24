/* TwcHdSdOutMgr.c
 * ============================================================================
 * TwcHdSdOutMgr -- combined HD + SD output manager (TwcOutMgr subclass).
 *
 * Purpose in the pipeline: builds the SD downconvert chain
 *   hdsd_vid_queue -> [hdsd_vid_crop | twcvideoscaler] -> hdsd_vid_scale ->
 *   hdsd_vid_caps_709 (720/704x480, PAR 1:1 / 10:11 / 8:9) ->
 *   [hdsd_vid_cc + hdsd_vid_caps_601]  and  hdsd_aud_downmix -> hdsd_aud_caps
 * plus per-pad-id tees ("hdsd_<padname>") so that an HD and an SD child
 * output manager can be attached (twc_hdsd_out_mgr_attach_output_mgr) and
 * linked either from the tee (HD) or from the scaled SD tail.  Animated
 * zoom/crop ("zoom" over N frames from a start time) runs in the `crop_probe`
 * buffer probe.  See include/TwcHdSdOutMgr.h for the chain/field inventory.
 *
 * Crop element contract (recovered from the name tables at 0x48DC00/0x48DC10):
 *   crop_props_gst  = {"left","right","top","bottom"}   for "videocrop",
 *   crop_props_twc  = {"crop-left","crop-right","crop-top","crop-bottom"}
 *                     for "twcvideoscaler".
 *   crop() and zoom() drive all four edges (full g_object_set/get lists
 *   recovered from the disassembly at 0x00449068..0x004491d9).
 *
 * RECONSTRUCTION NOTES:
 * - gst_caps_new_simple's vararg tail was truncated by Hex-Rays; recovered
 *   from 0x0044867f..0x004486ea ("colorimetry", G_TYPE_STRING, "bt709").
 *   The GType marshaling values in the raw (24 = G_TYPE_INT) are rendered
 *   with their real names.
 * - crop_probe interpolates all four crop edges; only the left edge's
 *   expression was recovered individually
 *   (bgn + ((frame * (goal - bgn) / frames) & ~1), 0x00447df8..0x00447f47).
 *   The right/top/bottom values feeding g_object_set (registers edi/ebp/ebx)
 *   were not separately recovered -- the same interpolation is applied and
 *   marked INFERRED at the call site.
 *
 * Traceability: binary I2JPipeline.exe, CU ../I2jGstLib/TwcHdSdOutMgr.c,
 * 13 functions at 0x00447d8c..0x004491d9.  Original header: TwcHdSdOutMgr.h.
 * The static vmethods carry their DWARF names in the comments (_open,
 * _get_pad, _set_ccq, _set_a52q, _discard).  G_DEFINE_TYPE boilerplate elided
 * at cast sites (registration values in twc_hdsd_out_mgr_get_type).
 * ============================================================================
 */

#include <glib.h>
#include <gst/gst.h>
#include "TwcHdSdOutMgr.h"
#include "TwcOutMgr.h"

static gpointer twc_hdsd_out_mgr_parent_class = NULL;
static volatile gsize g_define_type_id__volatile = 0;

/* crop property names (recovered from .data -- see file header) */
static const char *const crop_props_gst[4] = {
    "left", "right", "top", "bottom"
};
static const char *const crop_props_twc[4] = {
    "crop-left", "crop-right", "crop-top", "crop-bottom"
};

/* forward decls for the vmethods installed by class_init */
static GstPad * _get_pad(TwcOutMgr *self_, TwcOutMgrPadId padId);
static gboolean _open(TwcOutMgr *self_, GstBin *bin);
static void _set_ccq(TwcOutMgr *self_, TwcCcQueue *masterCcq);
static void _set_a52q(TwcOutMgr *self_, TwcA52MetaQueue *masterA52q);
static void _discard(TwcOutMgr *self_, gboolean discard);

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_hdsd_out_mgr_init             (GObject instance init)
 * ADDRESS  : 0x00447d8c .. 0x00447da6   (IDA ea 0x447d8c)
 * SOURCE   : TwcHdSdOutMgr.c:762
 * SUMMARY  : Defaults: build the audio chain (aud_opt=1), build the DPI tee
 *            (dpi_opt=1), no options.
 * ------------------------------------------------------------------------- */
static void twc_hdsd_out_mgr_init(TwcHdSdOutMgr *self)
{
  self->aud_opt = 1;
  self->dpi_opt = 1;
  self->opts = TwcHdSdOutMgrOpt_None;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_hdsd_out_mgr_class_intern_init (GObject class init)
 * ADDRESS  : 0x00447da8 .. 0x00447df5   (IDA ea 0x447da8)
 * SOURCE   : TwcHdSdOutMgr.c:12
 * SUMMARY  : Override the TwcOutMgr vtable slots get_pad/open/set_ccq/
 *            set_a52q/discard (dword slots 18/19/20/21/24 = class offsets
 *            +72/+76/+80/+84/+96).  nielsen_* and uses_pad_id stay at the
 *            base-class defaults.
 * ------------------------------------------------------------------------- */
static void twc_hdsd_out_mgr_class_intern_init(gpointer klass)
{
  TwcOutMgrClass *oclass;

  twc_hdsd_out_mgr_parent_class = g_type_class_peek_parent(klass);
  oclass = (TwcOutMgrClass *)
      g_type_check_class_cast((GTypeClass *)klass, G_TYPE_OBJECT);
  oclass->get_pad  = _get_pad;   /* +72 */
  oclass->open     = _open;      /* +76 */
  oclass->set_ccq  = _set_ccq;   /* +80 */
  oclass->set_a52q = _set_a52q;  /* +84 */
  oclass->discard  = _discard;   /* +96 */
}

/* ---------------------------------------------------------------------------
 * FUNCTION : crop_probe                        (GstPadProbe, probe type 16 =
 *                                              GST_PAD_PROBE_TYPE_BUFFER)
 * ADDRESS  : 0x00447df8 .. 0x00447f47   (IDA ea 0x447df8)
 * SOURCE   : TwcHdSdOutMgr.c:726
 * SUMMARY  : Executes the zoom animation scheduled by
 *            twc_hdsd_out_mgr_zoom: once the buffer PTS reaches
 *            zoom_start_time (state WaitStart -> Active) the crop rectangle
 *            is interpolated from zoom_bgn[] to zoom_goal[] over
 *            zoom_frames frames (even-numbered steps) and applied to the
 *            crop element; when frames run out the goal is applied and the
 *            state returns to Idle.
 * ------------------------------------------------------------------------- */
static GstPadProbeReturn crop_probe(GstPad *pad, GstPadProbeInfo *info,
                                   gpointer user_data)
{
  TwcHdSdOutMgr *self = (TwcHdSdOutMgr *)user_data;
  GstElement *el;
  const char *const *props;
  gint rect[4];
  int i;

  if ( (info->type & 0x10) == 0 )          /* not a buffer probe result */
    return GST_PAD_PROBE_OK;
  if ( info->data == NULL )
    return GST_PAD_PROBE_OK;
  {
    GstBuffer *buf = (GstBuffer *)info->data;
    GstClockTime pts = buf->pts;

    if ( self->zoom_state == TwcHdSdOutMgrZoomState_WaitStart )
    {
      if ( pts < (GstClockTime)self->zoom_start_time )
        return GST_PAD_PROBE_OK;
      self->zoom_state = TwcHdSdOutMgrZoomState_Active;
    }
    else if ( self->zoom_state != TwcHdSdOutMgrZoomState_Active )
    {
      return GST_PAD_PROBE_OK;
    }

    if ( self->zoom_cur_frame >= self->zoom_frames )
    {
      /* animation finished: snap to the goal rectangle */
      self->zoom_state = TwcHdSdOutMgrZoomState_Idle;
      for ( i = 0; i < 4; ++i )
        rect[i] = self->zoom_goal[i];
    }
    else
    {
      /* recovered left-edge expression (see file header):
       *   bgn + ((frame * (goal - bgn) / frames) & ~1) */
      int f = self->zoom_cur_frame;
      for ( i = 0; i < 4; ++i )            /* INFERRED for i > 0 */
        rect[i] = self->zoom_bgn[i]
                + ((f * (self->zoom_goal[i] - self->zoom_bgn[i])
                    / self->zoom_frames) & (int)0xFFFFFFFE);
      ++self->zoom_cur_frame;
    }
  }

  if ( self->vid_crop != NULL )
  {
    el = self->vid_crop;
    props = crop_props_gst;
  }
  else
  {
    el = self->vid_scale;
    props = crop_props_twc;
  }
  g_object_set(el,
               props[0], rect[0],
               props[1], rect[1],
               props[2], rect[2],
               props[3], rect[3],
               NULL);
  return GST_PAD_PROBE_OK;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : _discard        (TwcOutMgr vmethod, DWARF name _discard)
 * ADDRESS  : 0x00447f48 .. 0x00448014   (IDA ea 0x447f48)
 * SOURCE   : TwcHdSdOutMgr.c:560
 * SUMMARY  : Fan `discard` out to every attached child output manager.
 * ------------------------------------------------------------------------- */
static void _discard(TwcOutMgr *self_, gboolean discard)
{
  TwcHdSdOutMgr *self = (TwcHdSdOutMgr *)self_;
  int i;

  for ( i = 0; self->num_children > i; ++i )
    twc_out_mgr_discard(self->children[i], discard);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : _set_a52q       (TwcOutMgr vmethod, DWARF name _set_a52q)
 * ADDRESS  : 0x00448014 .. 0x004480e0   (IDA ea 0x448014)
 * SOURCE   : TwcHdSdOutMgr.c:543
 * SUMMARY  : Fan the master A52 metadata queue out to every child.
 * ------------------------------------------------------------------------- */
static void _set_a52q(TwcOutMgr *self_, TwcA52MetaQueue *masterA52q)
{
  TwcHdSdOutMgr *self = (TwcHdSdOutMgr *)self_;
  int i;

  for ( i = 0; self->num_children > i; ++i )
    twc_out_mgr_set_a52q(self->children[i], masterA52q);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : _set_ccq        (TwcOutMgr vmethod, DWARF name _set_ccq)
 * ADDRESS  : 0x004480e0 .. 0x004481ac   (IDA ea 0x4480e0)
 * SOURCE   : TwcHdSdOutMgr.c:526
 * SUMMARY  : Fan the master caption queue out to every child.
 * ------------------------------------------------------------------------- */
static void _set_ccq(TwcOutMgr *self_, TwcCcQueue *masterCcq)
{
  TwcHdSdOutMgr *self = (TwcHdSdOutMgr *)self_;
  int i;

  for ( i = 0; self->num_children > i; ++i )
    twc_out_mgr_set_ccq(self->children[i], masterCcq);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : _open           (TwcOutMgr vmethod, DWARF name _open)
 * ADDRESS  : 0x004481ac .. 0x00448b3a   (IDA ea 0x4481ac)
 * SOURCE   : TwcHdSdOutMgr.c:112
 * SUMMARY  : Build the SD chain and the per-pad-id tees into `bin` (see the
 *            chain diagram in the header).  Tees are created for VID, DPI
 *            and AUD_EM always and for AUD only when aud_opt != 0.  Video:
 *            queue (2 buffers) -> crop|twcvideoscaler -> videoscale ->
 *            720/704x480 caps (PAR per sd_16x9/sd_704) -> [convert to
 *            bt601]; the crop_probe buffer probe is attached to the crop /
 *            scaler sink pad.  Audio: audioconvert -> channels=2 caps.
 *            TRUE on success; each link/create failure prints a specific
 *            "hdsd_outmgr: ..." message.
 * ------------------------------------------------------------------------- */
static gboolean _open(TwcOutMgr *self_, GstBin *bin)
{
  TwcHdSdOutMgr *self = (TwcHdSdOutMgr *)self_;
  TwcOutMgrPadId padId;
  GstElement *vid_tail;
  GstPad *request_pad, *sink_pad;
  GstPadLinkReturn plr;
  GstCaps *caps;
  int width, par_n, par_d;

  self->base.bin = bin;

  /* ---- per-pad-id tees ------------------------------------------------ */
  for ( padId = TWC_OUT_MGR_PAD_ID_VID; padId <= TWC_OUT_MGR_PAD_ID_AUD_EM;
        ++padId )
  {
    if ( padId == TWC_OUT_MGR_PAD_ID_AUD && self->aud_opt == 0 )
      continue;
    {
      gchar *n = g_strdup_printf("hdsd_%s",
                                 twc_out_mgr_get_pad_name(self_, padId));
      self->tee[padId] = gst_element_factory_make("tee", n);
      g_free(n);
      self->pp_done[padId] = 1;
      gst_bin_add_many(bin, self->tee[padId], NULL);
      self->sinkPad[padId] = gst_element_get_static_pad(self->tee[padId],
                                                        "sink");
    }
  }

  /* ---- video chain ---------------------------------------------------- */
  self->vid_queue = gst_element_factory_make("queue", "hdsd_vid_queue");
  g_object_set(self->vid_queue,
               "max-size-buffers", 2,
               "max-size-bytes", 0,
               "max-size-time", (guint64)0,
               NULL);
  gst_bin_add(bin, self->vid_queue);

  if ( (self->opts & TwcHdSdOutMgrOpt_QsScale) != 0 )
  {
    /* single custom scaler carries the crop (crop-* properties) */
    self->vid_scale = gst_element_factory_make("twcvideoscaler",
                                               "hdsd_vid_scale");
    if ( self->vid_scale == NULL )
    {
      g_printerr("hdsd_outmgr: Not all elements could be created vid_scale.\n");
      return 0;
    }
    g_object_set(self->vid_scale,
                 "add-borders", self->sd_16x9 == 0,
                 "safe-left", self->safe_left,
                 "safe-right", self->safe_right,
                 "use-software", (self->opts & TwcHdSdOutMgrOpt_QsSw) != 0,
                 NULL);   /* full list from 0x44972a..0x44977e (jr615) */
    gst_bin_add(bin, self->vid_scale);
    if ( gst_element_link(self->vid_queue, self->vid_scale) == 0 )
    {
      g_printerr("hdsd_outmgr: could not link queue to vid_scale.\n");
      return 0;
    }
    gst_pad_add_probe(gst_element_get_static_pad(self->vid_scale, "sink"),
                      16, crop_probe, self, NULL);
    vid_tail = self->vid_scale;
  }
  else
  {
    /* videocrop + stock videoscale */
    self->vid_crop = gst_element_factory_make("videocrop", "hdsd_vid_crop");
    if ( self->vid_crop == NULL )
    {
      g_printerr("hdsd_outmgr: Not all elements could be created vid_crop.\n");
      return 0;
    }
    gst_pad_add_probe(gst_element_get_static_pad(self->vid_crop, "sink"),
                      16, crop_probe, self, NULL);
    g_object_set(self->vid_crop,
                 "left", 0, "right", 0, "top", 0, "bottom", 0,
                 NULL);          /* "bottom" pair per the 4-entry name table */
    self->vid_scale = gst_element_factory_make("videoscale", "hdsd_vid_scale");
    if ( self->vid_scale == NULL )
    {
      g_printerr("hdsd_outmgr: Not all elements could be created vid_scale.\n");
      return 0;
    }
    g_object_set(self->vid_scale,
                 "add-borders", self->sd_16x9 == 0,
                 "interlace-opt", 2,
                 NULL);
    gst_bin_add_many(bin, self->vid_crop, self->vid_scale, NULL);
    if ( gst_element_link_many(self->vid_queue, self->vid_crop,
                               self->vid_scale, NULL) == 0 )
    {
      g_printerr("hdsd_outmgr: could not link crop to vid_scale.\n");
      return 0;
    }
    vid_tail = self->vid_scale;
  }

  /* tee[VID] -> vid_queue */
  request_pad = gst_element_get_request_pad(self->tee[TWC_OUT_MGR_PAD_ID_VID],
                                            "src_%u");
  sink_pad = gst_element_get_static_pad(self->vid_queue, "sink");
  plr = (GstPadLinkReturn)gst_pad_link(request_pad, sink_pad);
  gst_object_unref((GstObject *)request_pad);
  gst_object_unref((GstObject *)sink_pad);
  if ( plr != 0 )
  {
    g_printerr("hdsd_outmgr: Elements could not be linked vid_queue");
    return 0;
  }

  /* SD output geometry */
  if ( self->sd_16x9 != 0 )
  {
    par_n = 1;
    par_d = 1;
    width = 720;
  }
  else if ( self->sd_704 != 0 )
  {
    par_n = 10;
    par_d = 11;
    width = ((self->opts & TwcHdSdOutMgrOpt_QsScale) == 0) ? 720 : 704;
  }
  else
  {
    par_n = 8;
    par_d = 9;
    width = 720;
  }
  /* 44867f..4486ea */
  caps = gst_caps_new_simple(
      "video/x-raw",
      "width",  G_TYPE_INT, width,
      "height", G_TYPE_INT, 480,
      "pixel-aspect-ratio", GST_TYPE_FRACTION, par_n, par_d,
      "colorimetry", G_TYPE_STRING, "bt709",
      NULL);
  self->vid_caps_709 = gst_element_factory_make("capsfilter",
                                                 "hdsd_vid_caps_709");
  g_object_set(self->vid_caps_709, "caps", caps, NULL);
  gst_mini_object_unref((GstMiniObject *)caps);
  gst_bin_add_many(bin, self->vid_caps_709, NULL);
  if ( gst_element_link(vid_tail, self->vid_caps_709) == 0 )
  {
    g_printerr("hdsd_outmgr: Elements could not be linked vid_cap_709s.");
    return 0;
  }
  vid_tail = self->vid_caps_709;

  if ( (self->opts & TwcHdSdOutMgrOpt_Cc) != 0 )
  {
    /* convert to bt601 for the SD consumer */
    GstCaps *caps601;
    self->vid_cc = gst_element_factory_make("videoconvert", "hdsd_vid_cc");
    gst_bin_add_many(bin, self->vid_cc, NULL);
    if ( gst_element_link(vid_tail, self->vid_cc) == 0 )
    {
      g_printerr("hdsd_outmgr: Elements could not be linked vid_cc.");
      return 0;
    }
    caps601 = gst_caps_from_string("video/x-raw,colorimetry=bt601");
    self->vid_caps_601 = gst_element_factory_make("capsfilter",
                                                   "hdsd_vid_caps_601");
    g_object_set(self->vid_caps_601, "caps", caps601, NULL);
    gst_mini_object_unref((GstMiniObject *)caps601);
    gst_bin_add_many(bin, self->vid_caps_601, NULL);
    if ( gst_element_link(self->vid_cc, self->vid_caps_601) == 0 )
    {
      g_printerr("hdsd_outmgr: Elements could not be linked vid_caps_601.");
      return 0;
    }
    vid_tail = self->vid_caps_601;
  }
  self->vid_out = vid_tail;

  if ( self->aud_opt == 0 )
    return 1;

  /* ---- audio chain ---------------------------------------------------- */
  {
    GstCaps *aud_caps;
    self->aud_downmix = gst_element_factory_make("audioconvert",
                                                 "hdsd_aud_downmix");
    gst_bin_add_many(bin, self->aud_downmix, NULL);
    request_pad = gst_element_get_request_pad(self->tee[TWC_OUT_MGR_PAD_ID_AUD],
                                              "src_%u");
    sink_pad = gst_element_get_static_pad(self->aud_downmix, "sink");
    plr = (GstPadLinkReturn)gst_pad_link(request_pad, sink_pad);
    gst_object_unref((GstObject *)request_pad);
    gst_object_unref((GstObject *)sink_pad);
    if ( plr != 0 )
    {
      g_printerr("Elements could not be linked aud_downmix.");
      return 0;
    }
    aud_caps = gst_caps_from_string("audio/x-raw,channels=2");
    self->aud_caps = gst_element_factory_make("capsfilter", "hdsd_aud_caps");
    g_object_set(self->aud_caps, "caps", aud_caps, NULL);
    gst_mini_object_unref((GstMiniObject *)aud_caps);
    gst_bin_add_many(bin, self->aud_caps, NULL);
    if ( gst_element_link(self->aud_downmix, self->aud_caps) != 0 )
      return 1;
    g_printerr("hdsd_outmgr: Elements could not be linked aud_caps.");
    return 0;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : _get_pad       (TwcOutMgr vmethod, DWARF name _get_pad)
 * ADDRESS  : 0x00448b3c .. 0x00448dd4   (IDA ea 0x448b3c)
 * SOURCE   : TwcHdSdOutMgr.c:439
 * SUMMARY  : Lazily realize one logical output point.  DPI requires
 *            dpi_opt; AUD/AUD_EM require aud_opt.  Exactly one interested
 *            child -> that child's pad is used directly; several -> a
 *            "hdsd_<padname>" tee fans out to all of them and its sink pad
 *            becomes the entry point.  Caches the result in sinkPad[padId]
 *            and marks pp_done[padId].
 * ------------------------------------------------------------------------- */
static GstPad *_get_pad(TwcOutMgr *self_, TwcOutMgrPadId padId)
{
  TwcHdSdOutMgr *self = (TwcHdSdOutMgr *)self_;
  TwcOutMgr *sole_user = NULL;
  int n_users = 0;
  int i;

  if ( padId == TWC_OUT_MGR_PAD_ID_DPI )
  {
    if ( self->dpi_opt == 0 )
      return NULL;
  }
  else if ( (padId == TWC_OUT_MGR_PAD_ID_AUD_EM
             || padId == TWC_OUT_MGR_PAD_ID_AUD) && self->aud_opt == 0 )
  {
    return NULL;
  }

  if ( self->pp_done[padId] )              /* already realized (in _open or
                                            * a previous _get_pad call) */
    return self->sinkPad[padId];

  for ( i = 0; self->num_children > i; ++i )
  {
    if ( twc_out_mgr_uses_pad_id(self->children[i], padId) != 0 )
    {
      ++n_users;
      sole_user = self->children[i];
    }
  }

  if ( n_users == 1 )
  {
    self->sinkPad[padId] = twc_out_mgr_get_pad(sole_user, padId);
  }
  else if ( n_users > 1 )
  {
    gchar *n = g_strdup_printf("hdsd_%s",
                               twc_out_mgr_get_pad_name(self_, padId));
    self->tee[padId] = gst_element_factory_make("tee", n);
    self->pp_done[padId] = 1;
    g_free(n);
    gst_bin_add_many(self->base.bin, self->tee[padId], NULL);
    self->sinkPad[padId] = gst_element_get_static_pad(self->tee[padId],
                                                      "sink");
    for ( i = 0; self->num_children > i; ++i )
    {
      GstPad *child_pad = twc_out_mgr_get_pad(self->children[i], padId);
      if ( child_pad != NULL )
      {
        GstPad *req = gst_element_get_request_pad(self->tee[padId], "src_%u");
        gst_pad_link(req, child_pad);
        gst_object_unref((GstObject *)req);
        gst_object_unref((GstObject *)child_pad);
      }
    }
  }
  self->pp_done[padId] = 1;
  return self->sinkPad[padId];
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_hdsd_out_mgr_get_type
 * ADDRESS  : 0x00448dd4 .. 0x00448e5d   (IDA ea 0x448dd4)
 * SOURCE   : TwcHdSdOutMgr.c:12
 * SUMMARY  : G_DEFINE_TYPE accessor: "TwcHdSdOutMgr" under TwcOutMgr, class
 *            size 100, instance size 192.
 * ------------------------------------------------------------------------- */
GType twc_hdsd_out_mgr_get_type(void)
{
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    GType v = g_type_register_static_simple(
        twc_out_mgr_get_type(), g_intern_static_string("TwcHdSdOutMgr"),
        100, twc_hdsd_out_mgr_class_intern_init,
        192, (GInstanceInitFunc)twc_hdsd_out_mgr_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v);
  }
  return (GType)g_define_type_id__volatile;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_hdsd_out_mgr_new
 * ADDRESS  : 0x00448e60 .. 0x00448efc   (IDA ea 0x448e60)
 * SOURCE   : TwcHdSdOutMgr.c:19
 * SUMMARY  : g_object_new() of the type.
 * ------------------------------------------------------------------------- */
TwcHdSdOutMgr *twc_hdsd_out_mgr_new(void)
{
  return (TwcHdSdOutMgr *)g_object_new(twc_hdsd_out_mgr_get_type(), NULL);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_hdsd_out_mgr_attach_output_mgr
 * ADDRESS  : 0x00448efc .. 0x00449068   (IDA ea 0x448efc)
 * SOURCE   : TwcHdSdOutMgr.c:29
 * SUMMARY  : Attach a child output manager (max 2: one HD, one SD).  For the
 *            HD channel each pad the child uses is linked from a fresh
 *            "src_%u" request pad of the matching tee; for the SD channel
 *            the child's VID/AUD pads are linked from the scaled video tail
 *            (vid_out) / the audio caps element respectively (other pad ids
 *            are rejected: "hdsd_outmgr: wrong pad_id").
 * ------------------------------------------------------------------------- */
gboolean twc_hdsd_out_mgr_attach_output_mgr(TwcHdSdOutMgr *self,
                                            TwcOutMgr *out_mgr,
                                            TwcHdSdOutMgrChan chan)
{
  TwcOutMgrPadId padId;

  if ( self->num_children > 1 )
  {
    g_printerr("hdsd_outmgr: Too many attaches\n");
    return 0;
  }
  self->children[self->num_children] = out_mgr;
  self->num_children = self->num_children + 1;

  for ( padId = TWC_OUT_MGR_PAD_ID_VID; padId <= TWC_OUT_MGR_PAD_ID_AUD_EM;
        ++padId )
  {
    GstPad *child_pad;
    GstPad *our_pad;
    GstPadLinkReturn plr;

    /* Only VID, and AUD when aud_opt is set, are attached: the original
     * (0x44a2d0, jr615) skips DPI and AUD_EM without asking the child for a
     * pad (padId 2..3 -> next), and AUD when aud_opt == 0. */
    if ( padId == TWC_OUT_MGR_PAD_ID_AUD ? self->aud_opt == 0
                                         : padId != TWC_OUT_MGR_PAD_ID_VID )
      continue;
    child_pad = twc_out_mgr_get_pad(out_mgr, padId);
    if ( child_pad == NULL )
      continue;
    if ( chan != TwcHdSdOutMgrChan_Hd )
    {
      /* SD: fixed taps off the SD chain */
      if ( padId == TWC_OUT_MGR_PAD_ID_VID )
        our_pad = gst_element_get_static_pad(self->vid_out, "src");
      else if ( padId == TWC_OUT_MGR_PAD_ID_AUD )
        our_pad = gst_element_get_static_pad(self->aud_caps, "src");
      else
      {
        g_printerr("hdsd_outmgr: wrong pad_id\n");
        return 0;
      }
    }
    else
    {
      /* HD: fresh tee branch */
      our_pad = gst_element_get_request_pad(self->tee[padId], "src_%u");
    }
    plr = (GstPadLinkReturn)gst_pad_link(our_pad, child_pad);
    gst_object_unref((GstObject *)our_pad);
    gst_object_unref((GstObject *)child_pad);
    if ( plr != 0 )
    {
      g_printerr("hdsd_outmgr: Elements could not be linked (attaching).");
      return 0;
    }
  }
  return 1;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_hdsd_out_mgr_crop
 * ADDRESS  : 0x00449068 .. 0x004490e7   (IDA ea 0x449068)
 * SOURCE   : TwcHdSdOutMgr.c:633
 * SUMMARY  : Jump the crop rectangle to (left,right,top,bottom) on whichever
 *            element carries the crop properties (videocrop vs
 *            twcvideoscaler -- see the name tables).
 * ------------------------------------------------------------------------- */
void twc_hdsd_out_mgr_crop(TwcHdSdOutMgr *self, int left, int right,
                           int top, int bottom)
{
  GstElement *el;
  const char *const *props;

  if ( self->vid_crop != NULL )
  {
    el = self->vid_crop;
    props = crop_props_gst;
  }
  else
  {
    el = self->vid_scale;
    props = crop_props_twc;
  }
  g_object_set(el,
               props[0], left,
               props[1], right,
               props[2], top,
               props[3], bottom,
               NULL);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_hdsd_out_mgr_zoom
 * ADDRESS  : 0x004490e8 .. 0x004491d9   (IDA ea 0x4490e8)
 * SOURCE   : TwcHdSdOutMgr.c:641
 * SUMMARY  : Schedule an animated crop: snapshot the current rectangle into
 *            zoom_bgn[] (g_object_get of all four crop properties), store the
 *            goal and the frame budget, and arm the state machine (Active
 *            immediately when start_time == 0, else WaitStart).  The
 *            animation itself runs in crop_probe.
 * ------------------------------------------------------------------------- */
void twc_hdsd_out_mgr_zoom(TwcHdSdOutMgr *self, int left, int right,
                           int top, int bottom, int frames, gint64 start_time)
{
  GstElement *el;
  const char *const *props;

  self->zoom_state = TwcHdSdOutMgrZoomState_Idle;
  if ( self->vid_crop != NULL )
  {
    el = self->vid_crop;
    props = crop_props_gst;
  }
  else
  {
    el = self->vid_scale;
    props = crop_props_twc;
  }
  g_object_get(el,
               props[0], &self->zoom_bgn[0],
               props[1], &self->zoom_bgn[1],
               props[2], &self->zoom_bgn[2],
               props[3], &self->zoom_bgn[3],
               NULL);
  self->zoom_goal[0] = left;
  self->zoom_goal[1] = right;
  self->zoom_goal[2] = top;
  self->zoom_goal[3] = bottom;
  self->zoom_frames = frames;
  self->zoom_cur_frame = 0;
  self->zoom_start_time = start_time;
  self->zoom_state = (start_time != 0)
                   ? TwcHdSdOutMgrZoomState_WaitStart
                   : TwcHdSdOutMgrZoomState_Active;
}
