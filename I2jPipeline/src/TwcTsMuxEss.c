/* ===========================================================================
 * TwcTsMuxEss.c -- encoder-output leg: builds the mux->queue->sink chain and
 *                  the DPI side chain of one encoder instance.
 *
 * Purpose in the pipeline
 * -----------------------
 * TwcEss implementation for the MPEG-TS encoder output ("ess" = per-output
 * elementary-stream bundle).  _open creates one encoder instance's element
 * chain inside the caller's GstBin (see include/TwcTsMuxEss.h for the element
 * inventory), _link_pad routes VID/AUD/EM-AUD pads onto dynamically requested
 * "sink_<pid>" mux pads and updates the program map, _get_pad hands out the
 * DPI input (tee sink) once, _set_bps/_set_ccq/_discard forward to the mux
 * or the UDP sink.
 *
 * Key data structures
 * -------------------
 * TwcTsMuxEss / TwcTsMuxEssClass / TwcTsMuxEssDest (include/TwcTsMuxEss.h);
 * TwcEss base + vfunc table (TwcEss.h, offsets +68..+88).
 *
 * GStreamer hooks
 * ----------------
 * No element of its own; instantiates "twcmpegtsmux" (properties prog-map,
 * dpi-immediate, dpi-duration, dpi-pids), "queue", "tee", "rtpmp2tpay",
 * "udpsink"/"twcudpsink"/"fakesink"/"filesink" and request pads "sink_%d",
 * "dpi_0", "dpi_1", "src_%u".
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/TwcTsMuxEss.c (DWARF .debug_info CU)
 * Raw    : decomp_raw/hd/TwcTsMuxEss.c (Hex-Rays 9.4 export)
 * Static helpers: the six ESS vfuncs (_open/_link_pad/_get_pad/_set_bps/
 * _set_ccq/_discard) are file-static (their DWARF decls are CU-only; IDA
 * labels open_6 etc. map back to the DWARF names _open etc.), and
 * twc_ts_mux_ess_class_init (DWARF decl .c:488) was inlined into
 * twc_ts_mux_ess_class_intern_init (restored, INFER).  G_DEFINE_TYPE type
 * registration blocks inlined into every get_type() caller are folded back
 * into twc_ts_mux_ess_get_type().  VARIADIC CALLS (g_object_set,
 * gst_bin_add_many, gst_element_link_many, gst_element_get_request_pad) lost
 * their trailing arguments in the decompilation; the tails below are
 * reconstructed (INFER, marked at each site).  _link_to_mux_with_pid is a
 * __usercall in the binary (args in eax/edx/ecx), reconstructed as a normal
 * static C function.  Functions otherwise __cdecl (dropped).
 * =========================================================================== */

#include <glib.h>
#include <gst/gst.h>
#include "TwcTsMuxEss.h"
#include "TwcCcQueue.h"   /* TwcCcQueue (../I2jGstLib/TwcCcQueue.h) */

/* --- cross-module declarations (owner: ../I2jGstLib/mpegtsmux/mpegtsmux.h) */
typedef struct TwcMpegTsMux TwcMpegTsMux;   /* the TWC mpegtsmux element */
/* mux-side helpers defined in ../I2jGstLib/mpegtsmux/mpegtsmux.c */
void mpegtsmux_set_bps(TwcMpegTsMux *self, int pid, int bps);
void TwcMpegTsMux_SetCcq(TwcMpegTsMux *self, TwcCcQueue *ccq);

/* Parent class pointer (G_DEFINE_TYPE). */
static gpointer twc_ts_mux_ess_parent_class;
/* Registered GType. IDA: g_define_type_id__volatile_16767. */
static volatile gsize g_define_type_id__volatile;

/* CU-local declarations (DWARF decl lines; all file-static). */
static void twc_ts_mux_ess_class_intern_init(gpointer klass);    /* .c:12 */
static void twc_ts_mux_ess_class_init(TwcTsMuxEssClass *klass);  /* .c:488 */
static gboolean _link_to_mux_with_pid(TwcTsMuxEss *self, GstPad *srcPad,
                                      int pgm, int pid);         /* .c:30 */
static void twc_ts_mux_ess_init(TwcTsMuxEss *self);              /* .c:504 */
static gboolean _open(TwcEss *self_, GstBin *bin);               /* .c:80 */
static gboolean _link_pad(TwcEss *self_, TwcEssPadId padId,
                          GstPad *srcPad, int pgm, int pid);     /* .c:381 */
static void _discard(TwcEss *self_, gboolean discard);           /* .c:366 */
static gboolean _set_bps(TwcEss *self_, int pid, int bps);       /* .c:430 */
static GstPad *_get_pad(TwcEss *self_, TwcEssPadId padId,
                        int pgm, int pid);                       /* .c:442 */
static void _set_ccq(TwcEss *self_, TwcCcQueue *masterCcq);      /* .c:471 */

#define TWC_TS_MUX_ESSE(o) \
  (G_TYPE_CHECK_INSTANCE_CAST((o), twc_ts_mux_ess_get_type(), TwcTsMuxEss))

/* ---------------------------------------------------------------------------
 * twc_ts_mux_ess_init  @ 0x449404 .. 0x44941e
 * (src ../I2jGstLib/TwcTsMuxEss.c:504)
 * Instance defaults: audio on, RTP output, UDP TTL 1.
 * --------------------------------------------------------------------------- */
static void twc_ts_mux_ess_init(TwcTsMuxEss *self)
{
  self->do_audio = 1;
  self->dest = TwcTsMuxEssDest_Rtp;
  self->udp_ttl = 1;
}

/* ---------------------------------------------------------------------------
 * twc_ts_mux_ess_class_intern_init  @ 0x449420 .. 0x449474
 * (src ../I2jGstLib/TwcTsMuxEss.c:12)
 * G_DEFINE_TYPE class-intern hook; runs the class initializer (inlined in the
 * binary, restored below).  The raw export casts the class to G_TYPE_OBJECT
 * (type id 80) whose result is discarded before the vfunc table writes.
 * --------------------------------------------------------------------------- */
static void twc_ts_mux_ess_class_intern_init(gpointer klass)
{
  twc_ts_mux_ess_parent_class = g_type_class_peek_parent(klass);
  twc_ts_mux_ess_class_init((TwcTsMuxEssClass *)klass);
}

/* ---------------------------------------------------------------------------
 * twc_ts_mux_ess_class_init  (src ../I2jGstLib/TwcTsMuxEss.c:488)
 * INFER: static class initializer, inlined into
 * twc_ts_mux_ess_class_intern_init in the binary; body re-expanded from that
 * site.  Install the six TwcEssClass vfuncs (slot offsets +68..+88).
 * --------------------------------------------------------------------------- */
static void twc_ts_mux_ess_class_init(TwcTsMuxEssClass *klass)
{
  TwcEssClass *ess_class = (TwcEssClass *)klass;

  ess_class->link_pad = _link_pad;    /* +68 */
  ess_class->set_bps = _set_bps;      /* +72 */
  ess_class->get_pad = _get_pad;      /* +76 */
  ess_class->set_ccq = _set_ccq;      /* +80 */
  ess_class->open = _open;            /* +84 */
  ess_class->discard = _discard;      /* +88 */
}

/* ---------------------------------------------------------------------------
 * _link_to_mux_with_pid  @ 0x449474 .. 0x44956f
 * (src ../I2jGstLib/TwcTsMuxEss.c:30)
 * Request a "sink_<pid>" pad on the mux, link `srcPad' to it and record the
 * program number of that pad in the mux's program map ("prog-map" property).
 * INFER (variadic tails lost in the decompilation): gst_pad_link(srcPad,
 * mux_pad) and g_object_set(mux, "prog-map", pgm_map, NULL).
 * --------------------------------------------------------------------------- */
static gboolean _link_to_mux_with_pid(TwcTsMuxEss *self, GstPad *srcPad,
                                      int pgm, int pid)
{
  GstPadTemplate *pad_template;
  gchar *pad_name;
  GstPad *mux_pad;
  gboolean linked;

  pad_template = gst_element_class_get_pad_template(
      GST_ELEMENT_GET_CLASS(self->mux), "sink_%d");
  if ( pad_template == NULL )
    return 0;
  pad_name = g_strdup_printf("sink_%d", pid);
  mux_pad = gst_element_request_pad(self->mux, pad_template, pad_name, NULL);
  if ( mux_pad == NULL || srcPad == NULL )
    return 0;
  linked = ( gst_pad_link(srcPad, mux_pad) == 0 /* GST_PAD_LINK_OK */ );
  if ( linked )
  {
    /* pad name -> program number in the mux's program map */
    gst_structure_set(self->pgm_map, pad_name, 24 /* G_TYPE_INT */, pgm, NULL);
    g_object_set(self->mux, "prog-map", self->pgm_map, NULL);
  }
  gst_object_unref(mux_pad);
  g_free(pad_name);
  return linked;
}

/* ---------------------------------------------------------------------------
 * _discard  @ 0x449570 .. 0x4495e4(+)
 * (src ../I2jGstLib/TwcTsMuxEss.c:366)
 * TwcEssClass.discard: forward to the UDP sink's "discard" property (raw:
 * g_object_set(udp_sink, "discard", discard, NULL) when a UDP sink exists).
 * --------------------------------------------------------------------------- */
static void _discard(TwcEss *self_, gboolean discard)
{
  TwcTsMuxEss *self = TWC_TS_MUX_ESSE(self_);

  if ( self->udp_sink != NULL )
    g_object_set(self->udp_sink, "discard", discard, NULL);
}

/* ---------------------------------------------------------------------------
 * _set_ccq  @ 0x449634 .. 0x4496f4
 * (src ../I2jGstLib/TwcTsMuxEss.c:471)
 * TwcEssClass.set_ccq: hand the master closed-caption queue to the mux.
 * --------------------------------------------------------------------------- */
static void _set_ccq(TwcEss *self_, TwcCcQueue *masterCcq)
{
  TwcTsMuxEss *self = TWC_TS_MUX_ESSE(self_);

  if ( self->mux != NULL )
    TwcMpegTsMux_SetCcq((TwcMpegTsMux *)self->mux, masterCcq);
}

/* ---------------------------------------------------------------------------
 * _get_pad  @ 0x4496f4 .. 0x4497cc
 * (src ../I2jGstLib/TwcTsMuxEss.c:442)
 * TwcEssClass.get_pad: only the DPI input is handed out, exactly once
 * (dpi_returned latch) and only when the DPI chain is enabled: returns the
 * "sink" pad of the DPI tee ("enc_dpi_tee_<n>") for the caller to feed.
 * --------------------------------------------------------------------------- */
static GstPad *_get_pad(TwcEss *self_, TwcEssPadId padId, int pgm, int pid)
{
  TwcTsMuxEss *self = TWC_TS_MUX_ESSE(self_);
  GstPad *result;

  if ( padId != TWC_ESS_PAD_ID_DPI
    || self->do_dpi == 0
    || self->dpi_returned != 0 )
    return NULL;
  result = gst_element_get_static_pad(self->dpi_tee, "sink");
  self->dpi_returned = 1;
  return result;
}

/* ---------------------------------------------------------------------------
 * _set_bps  @ 0x4497cc .. 0x449888
 * (src ../I2jGstLib/TwcTsMuxEss.c:430)
 * TwcEssClass.set_bps: forward the per-PID bitrate to the mux (always TRUE).
 * --------------------------------------------------------------------------- */
static gboolean _set_bps(TwcEss *self_, int pid, int bps)
{
  TwcTsMuxEss *self = TWC_TS_MUX_ESSE(self_);

  mpegtsmux_set_bps((TwcMpegTsMux *)self->mux, pid, bps);
  return 1;
}

/* ---------------------------------------------------------------------------
 * _link_pad  @ 0x449888 .. 0x44997e
 * (src ../I2jGstLib/TwcTsMuxEss.c:381)
 * TwcEssClass.link_pad: video always links onto its "sink_<pid>" mux pad;
 * audio and the two EM-audio ids (AUD_EM=3, AUD_EM_DUPE=4) link only when
 * their bits are enabled in do_audio (bit mask & 3); everything else fails.
 * --------------------------------------------------------------------------- */
static gboolean _link_pad(TwcEss *self_, TwcEssPadId padId, GstPad *srcPad,
                          int pgm, int pid)
{
  TwcTsMuxEss *self = TWC_TS_MUX_ESSE(self_);

  if ( padId != TWC_ESS_PAD_ID_AUD )
  {
    if ( padId == TWC_ESS_PAD_ID_VID )
      return _link_to_mux_with_pid(self, srcPad, pgm, pid);
    if ( (unsigned int)(padId - 3) > 1 )      /* not AUD_EM / AUD_EM_DUPE */
      return 0;
  }
  if ( (self->do_audio & 3) != 0 )
    return _link_to_mux_with_pid(self, srcPad, pgm, pid);
  return 0;
}

/* ---------------------------------------------------------------------------
 * _open  @ 0x449980 .. 0x44a13f
 * (src ../I2jGstLib/TwcTsMuxEss.c:80)
 * TwcEssClass.open: instantiate the output chain of one encoder instance
 * (element inventory in include/TwcTsMuxEss.h):
 *   mux = "twcmpegtsmux" as "enc_mux_<n>" with dpi-immediate/dpi-duration;
 *   ts_queue = "queue" as "enc_ts_queue_<n>";
 *   dpi_tee = "tee" as "enc_dpi_tee_<n>", dpi_queue = "queue" as
 *   "enc_dpi_queue_<n>", and in dual-DPI mode dpi_queue_dupe = "queue" as
 *   "enc_dpi_queue_dupe_<n>" (gated by the mux's do_dual_dpi flag at +544);
 * destination legs by self->dest:
 *   Rtp(1)   : rtpmp2tpay "enc_ts_pay_<n>" + udpsink "enc_udp_<n>";
 *   File(2)  : filesink "enc_file_sink_<n>" ("location" = file_path);
 *   Udp(0)   : udpsink -- or "twcudpsink" when opt bit 0x4 is set -- as
 *              "enc_udp_<n>", falling back to "fakesink" if the factory is
 *              missing ("port", "host", optional "multicast-iface");
 *   EsFile(3): no output leg here.
 * Defaults applied when unset: udp_host = "127.0.0.1", udp_port = 1234.
 * Then the DPI chain (do_dpi set and dest != EsFile): "dpi-pids" on the mux,
 * dpi_queue "src" -> mux request pad "dpi_0", tee "src_%u" -> dpi_queue
 * "sink"; in dual-DPI mode dpi_queue_dupe likewise to "dpi_1".
 * INFER (variadic tails lost in the decompilation): gst_bin_add_many lists
 * the same elements as the following gst_element_link_many chain (mux ->
 * ts_queue -> [payloader ->] sink, NULL-terminated), and
 * g_object_set's pairs after the first property name
 * ("dpi-duration"/"host"/...) were dropped by the decompiler and restored
 * here from the field names.
 * --------------------------------------------------------------------------- */
static gboolean _open(TwcEss *self_, GstBin *bin)
{
  TwcTsMuxEss *self = TWC_TS_MUX_ESSE(self_);
  gchar *name;
  GstPad *static_pad;
  GstPad *request_pad;
  gboolean ok;

  self->base.bin = bin;

  /* output mux + TS queue + DPI tee/queue (always) */
  name = g_strdup_printf("%s_%d", "enc_mux", self->inst_no);
  self->mux = gst_element_factory_make("twcmpegtsmux", name);
  g_free(name);
  g_object_set(self->mux,
               "dpi-immediate", (self->dpi_opts & 1),
               "dpi-duration", self->dpi_dur,
               "do-dual-dpi", self->dual_dpi,
               NULL);                        /* full list: 0x44ae02 (jr615) */
  name = g_strdup_printf("%s_%d", "enc_ts_queue", self->inst_no);
  self->ts_queue = gst_element_factory_make("queue", name);
  g_free(name);
  name = g_strdup_printf("%s_%d", "enc_dpi_tee", self->inst_no);
  self->dpi_tee = gst_element_factory_make("tee", name);
  g_free(name);
  name = g_strdup_printf("%s_%d", "enc_dpi_queue", self->inst_no);
  self->dpi_queue = gst_element_factory_make("queue", name);
  g_free(name);
  if ( ((TwcMpegTsMux *)self->mux)->do_dual_dpi != 0 )   /* mux +544 */
  {
    name = g_strdup_printf("%s_%d", "enc_dpi_queue_dupe", self->inst_no);
    self->dpi_queue_dupe = gst_element_factory_make("queue", name);
    g_free(name);
  }
  if ( self->udp_host == NULL )
    self->udp_host = "127.0.0.1";
  if ( self->udp_port == 0 )
    self->udp_port = 1234;

  ok = 0;
  switch ( self->dest )
  {
  case TwcTsMuxEssDest_Rtp:                 /* 1: RTP-wrapped TS */
    name = g_strdup_printf("%s_%d", "enc_ts_pay", self->inst_no);
    self->payloader = gst_element_factory_make("rtpmp2tpay", name);
    g_free(name);
    name = g_strdup_printf("%s_%d", "enc_udp", self->inst_no);
    self->udp_sink = gst_element_factory_make("udpsink", name);
    g_free(name);
    g_object_set(self->udp_sink, "port", self->udp_port,
                 "host", self->udp_host, "sync", 1,
                 "buffer-size", 300000, NULL);   /* full list: 0x44b3ad (jr615) */
    gst_bin_add_many(bin, self->mux, self->ts_queue,
                     self->payloader, self->udp_sink,
                     NULL);                       /* INFER: tail restored */
    ok = gst_element_link_many(self->mux, self->ts_queue,
                               self->payloader, self->udp_sink,
                               NULL);             /* INFER: tail restored */
    break;

  case TwcTsMuxEssDest_File:                /* 2: whole TS to a file */
    name = g_strdup_printf("%s_%d", "enc_file_sink", self->inst_no);
    self->file_sink = gst_element_factory_make("filesink", name);
    g_free(name);
    g_object_set(self->file_sink, "location", self->file_path, NULL);
    gst_bin_add_many(bin, self->mux, self->ts_queue, self->file_sink,
                     NULL);                       /* INFER: tail restored */
    ok = gst_element_link_many(self->mux, self->ts_queue, self->file_sink,
                               NULL);             /* INFER: tail restored */
    break;

  case TwcTsMuxEssDest_Udp:                 /* 0: raw UDP */
    name = g_strdup_printf("%s_%d", "enc_udp", self->inst_no);
    if ( (self->opt & 4) != 0 )
      self->udp_sink = gst_element_factory_make("twcudpsink", name);
    else
      self->udp_sink = gst_element_factory_make("udpsink", name);
    g_free(name);
    if ( self->udp_sink == NULL )
    {
      /* fallback if the factory is missing */
      name = g_strdup_printf("%s_%d", "enc_udp", self->inst_no);
      self->udp_sink = gst_element_factory_make("fakesink", name);
      g_free(name);
    }
    g_object_set(self->udp_sink, "port", self->udp_port,
                 "host", self->udp_host, "buffer-size", 300000,
                 "enable-last-sample", 0, "ttl-mc", self->udp_ttl,
                 NULL);                          /* full list: 0x44b17c (jr615) */
    if ( self->udp_if != NULL )
      g_object_set(self->udp_sink, "multicast-iface", self->udp_if, NULL);
    gst_bin_add_many(bin, self->mux, self->ts_queue, self->udp_sink,
                     NULL);                       /* INFER: tail restored */
    ok = gst_element_link_many(self->mux, self->ts_queue, self->udp_sink,
                               NULL);             /* INFER: tail restored */
    break;

  default:                                  /* 3 == EsFile: no output leg */
    goto dpi_chain;
  }
  if ( ok == 0 )
  {
    g_printerr("Elements could not be linked (twc_ts_mux_ess).");
    return 0;
  }

dpi_chain:
  if ( self->do_dpi == 0 || self->dest == TwcTsMuxEssDest_EsFile )
    return 1;
  if ( self->dpi_pids != NULL )
    g_object_set(self->mux, "dpi-pids", self->dpi_pids, NULL);

  if ( self->dpi_queue != NULL )
  {
    gst_bin_add_many(bin, self->dpi_tee, self->dpi_queue, NULL);
    static_pad = gst_element_get_static_pad(self->dpi_queue, "src");
    request_pad = gst_element_get_request_pad(self->mux, "dpi_0");
    ok = ( gst_pad_link(static_pad, request_pad) == 0 );
    gst_object_unref(static_pad);
    gst_object_unref(request_pad);
    if ( ok != 0 )
      goto queue_mux_err;
    request_pad = gst_element_get_request_pad(self->dpi_tee, "src_%u");
    static_pad = gst_element_get_static_pad(self->dpi_queue, "sink");
    ok = ( gst_pad_link(request_pad, static_pad) == 0 );
    gst_object_unref(request_pad);
    gst_object_unref(static_pad);
    if ( ok != 0 )
    {
      g_printerr("Elements Tee-Queue could not be linked (twc_ts_mux_ess).");
      return 0;
    }
  }
  if ( self->dpi_queue_dupe == NULL )
    return 1;
  gst_bin_add_many(bin, self->dpi_queue_dupe, NULL);
  static_pad = gst_element_get_static_pad(self->dpi_queue_dupe, "src");
  request_pad = gst_element_get_request_pad(self->mux, "dpi_1");
  ok = ( gst_pad_link(static_pad, request_pad) == 0 );
  gst_object_unref(static_pad);
  gst_object_unref(request_pad);
  if ( ok != 0 )
    goto queue_mux_err;
  request_pad = gst_element_get_request_pad(self->dpi_tee, "src_%u");
  static_pad = gst_element_get_static_pad(self->dpi_queue_dupe, "sink");
  ok = ( gst_pad_link(request_pad, static_pad) == 0 );
  gst_object_unref(request_pad);
  gst_object_unref(static_pad);
  if ( ok == 0 )
    return 1;
  g_printerr("Elements Queue-Tee could not be linked (twc_ts_mux_ess).");
  return 0;

queue_mux_err:
  /* raw LABEL_35 (shared by the dpi_0/dpi_1 queue->mux link failures); the
   * "%d" argument was a decompiler temporary (INFER: self->inst_no). */
  g_printerr("Elements Queue-Mux %d could not be linked (twc_ts_mux_ess).",
             self->inst_no);
  return 0;
}

/* ---------------------------------------------------------------------------
 * twc_ts_mux_ess_get_type  @ 0x44a140 .. 0x44a1c9
 * (src ../I2jGstLib/TwcTsMuxEss.c:12)
 * G_DEFINE_TYPE expansion: register TwcTsMuxEss under the TwcEss parent type
 * (class size 92, instance size 120).
 * --------------------------------------------------------------------------- */
GType twc_ts_mux_ess_get_type(void)
{
  if ( g_once_init_enter(&g_define_type_id__volatile) )
  {
    GType id;
    id = g_type_register_static_simple(
        twc_ess_get_type(),
        g_intern_static_string("TwcTsMuxEss"),
        sizeof(TwcTsMuxEssClass), twc_ts_mux_ess_class_intern_init,
        sizeof(TwcTsMuxEss), twc_ts_mux_ess_init,
        0 /* GTypeFlags */);
    g_once_init_leave(&g_define_type_id__volatile, id);
  }
  return g_define_type_id__volatile;
}

/* ---------------------------------------------------------------------------
 * twc_ts_mux_ess_new  @ 0x44a1cc .. 0x44a27c
 * (src ../I2jGstLib/TwcTsMuxEss.c:19)
 * Create one leg and its empty "pgm-map" program-map structure.  (The raw
 * prototype says TwcBarAvBin * -- a decompiler type artifact; the DWARF
 * prototype is TwcTsMuxEss *.  The raw field store is typed as the wrong
 * struct member; offset +72 is pgm_map.)
 * --------------------------------------------------------------------------- */
TwcTsMuxEss *twc_ts_mux_ess_new(void)
{
  TwcTsMuxEss *self;

  self = g_object_new(twc_ts_mux_ess_get_type(), NULL);
  self->pgm_map = gst_structure_new_empty("pgm-map");
  return self;
}
