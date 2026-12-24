/* TwcCirrusOutMgr.c -- refined source reconstruction
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 * CU     : ../I2jGstLib/TwcCirrusOutMgr.c
 *
 * PURPOSE: TwcOutMgr subclass that builds the Cirrus-card output leg
 * (twcframemux -> twccirrussink, video + primary/EM audio + DPI; full element
 * inventory in include/TwcCirrusOutMgr.h).  Implements the TwcOutMgrClass
 * vtable: get_pad / open / set_ccq / nielsen_config / nielsen_switch / discard.
 *
 * KEY STRUCTURES: TwcCirrusOutMgr, TwcCirrusOutMgrAudio (include/TwcCirrusOutMgr.h).
 *
 * GStreamer hook-in: lazy GObject type "TwcCirrusOutMgr" (TwcOutMgr subclass).
 * Consumes elements: twcframemux ("gpi-pid" property, "dpi_%u" request pads),
 * twccirrussink ("enable-last-sample", "discard"), twcaudiolevel ("gain"),
 * TwcNielsenEncoder ("sid", "watermark-type") -- see the header contract.
 *
 * TRACEABILITY: raw output decomp_raw/hd/TwcCirrusOutMgr.c; address comments per
 * function.  DECOMPILE NOTES kept inline: g_object_set/gst_bin_add_many vararg
 * tails truncated by Hex-Rays are recovered from the disassembly (addresses
 * cited at each call); the G_TYPE_CHECK_INSTANCE_CAST dance every vfunc starts
 * with is factored into cirrus_of() [INFERRED factoring, same semantics].
 */

#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>
#include "TwcCirrusOutMgr.h"

/* TwcCcQueueConsumer / TwcFrameMux_SetCcq come from the real reconstructed
 * TwcCcQueue.h / TwcFrameMux.h (pulled in by TwcCirrusOutMgr.h). */

/* TwcOutMgr base type accessor (external: ../I2jGstLib/TwcOutMgr.c). */
GType twc_out_mgr_get_type(void);

/* G_DEFINE_TYPE-style lazy type id (DWARF static g_define_type_id__volatile_16121). */
static gsize   g_define_type_id__volatile_16121;
static gpointer twc_cirrus_out_mgr_parent_class;

static void     twc_cirrus_out_mgr_init(TwcCirrusOutMgr *self);
static void     twc_cirrus_out_mgr_class_intern_init(gpointer klass);
static GstPad * get_pad_3(TwcOutMgr *self_, TwcOutMgrPadId padId);
static gboolean open_2(TwcOutMgr *self_, GstBin *bin);
static void     set_ccq_2(TwcOutMgr *self_, TwcCcQueue *masterCcq);
static void     nielsen_config_1(TwcOutMgr *self_, int nielsenOpt, const gchar *sid);
static void     nielsen_switch_1(TwcOutMgr *self_, const gchar *sid, gint64 pts);
static void     discard_2(TwcOutMgr *self_, gboolean discard);
static GstPadProbeReturn aud_probe(GstPad *pad, GstPadProbeInfo *info, gpointer user_data);
static gboolean open_audio_section(TwcCirrusOutMgr *self, GstBin *bin,
                                   TwcCirrusOutMgrAudio *as, const char *suffix,
                                   double gain, int nielsenOpt);

/* The per-vfunc G_TYPE_CHECK_INSTANCE_CAST(id) prologue [INFERRED factoring]. */
static TwcCirrusOutMgr *cirrus_of(TwcOutMgr *self_)
{
    return (TwcCirrusOutMgr *)g_type_check_instance_cast(
            (GTypeInstance *)self_, twc_cirrus_out_mgr_get_type());
}

/* ===========================================================================
 * FUNCTION : twc_cirrus_out_mgr_init
 * ADDRESS  : 0x0040f198 .. 0x0040f1ab   (IDA ea 0x40f198)
 * SOURCE   : ../I2jGstLib/TwcCirrusOutMgr.c:441
 * SUMMARY  : instance_init: audio on, gain -1 (no twcaudiolevel).
 * ========================================================================= */
static void twc_cirrus_out_mgr_init(TwcCirrusOutMgr *self)
{
    self->do_audio = 1;
    self->aud_gain = -1.0;
}

/* ===========================================================================
 * FUNCTION : twc_cirrus_out_mgr_class_intern_init
 * ADDRESS  : 0x0040f1ac .. 0x0040f200   (IDA ea 0x40f1ac)
 * SOURCE   : ../I2jGstLib/TwcCirrusOutMgr.c:11
 * SUMMARY  : class_init: install the TwcOutMgrClass vfuncs (uses_pad_id and
 *            set_a52q stay inherited from the base).
 * ========================================================================= */
static void twc_cirrus_out_mgr_class_intern_init(gpointer klass)
{
    TwcOutMgrClass *oc;

    twc_cirrus_out_mgr_parent_class = g_type_class_peek_parent(klass);
    oc = (TwcOutMgrClass *)G_OBJECT_CLASS(klass);   /* checked cast to GType 80 = G_TYPE_OBJECT */
    oc->get_pad        = get_pad_3;
    oc->open           = open_2;
    oc->set_ccq        = set_ccq_2;
    oc->nielsen_config = nielsen_config_1;
    oc->nielsen_switch = nielsen_switch_1;
    oc->discard        = discard_2;
}

/* ===========================================================================
 * FUNCTION : aud_probe
 * ADDRESS  : 0x0040f200 .. 0x0040f2b4   (IDA ea 0x40f200)
 * SOURCE   : ../I2jGstLib/TwcCirrusOutMgr.c:331
 * SUMMARY  : Buffer probe on the Nielsen encoder's sink pad: performs the
 *            deferred SID switch (nielsen_switch vfunc) once the stream PTS
 *            passes niel_pts (0 = immediately).  user_data is the
 *            TwcCirrusOutMgr*.
 * ========================================================================= */
static GstPadProbeReturn aud_probe(GstPad *pad, GstPadProbeInfo *info, gpointer user_data)
{
    TwcCirrusOutMgr *self = (TwcCirrusOutMgr *)user_data;
    GstBuffer *buf;
    GstClockTime pts;

    if ((info->type & 0x10) == 0)                 /* GST_PAD_PROBE_TYPE_BUFFER */
        return GST_PAD_PROBE_OK;
    buf = GST_PAD_PROBE_INFO_BUFFER(info);        /* raw: info->data */
    if (buf == NULL)
        return GST_PAD_PROBE_OK;
    pts = GST_BUFFER_PTS(buf);                    /* raw: data[5] @ +40 */
    if (!self->niel_switch
        || (self->niel_pts != 0 && self->niel_pts >= (gint64)pts))
        return GST_PAD_PROBE_OK;

    self->nielsenSid = self->niel_next_sid;
    g_object_set(self->aud_niel_enc, "sid", self->nielsenSid, NULL);
    self->niel_switch = 0;
    g_printerr("CirrusOutMgr: Nielsen switch at %f, to %s\n",
               (double)pts / 1000000000.0, self->nielsenSid);
    return GST_PAD_PROBE_OK;
}

/* ===========================================================================
 * FUNCTION : _open_audio_section   (IDA open_audio_section)
 * ADDRESS  : 0x0040f2b4 .. 0x0040f563   (IDA ea 0x40f2b4)
 * SOURCE   : ../I2jGstLib/TwcCirrusOutMgr.c:47
 * SUMMARY  : Build one audio chain ("cirrus_aud<sfx>_frame_queue" queue ->
 *            [twcaudiolevel] -> [TwcNielsenEncoder]) and link its tail into the
 *            frame mux.  FALSE + "Elements could not be linked
 *            (twc_cirrus_out_mgr)." on link failure; refuses a second Nielsen
 *            encoder ("Only one nielsen encoder per Cirrus.").
 * ========================================================================= */
static gboolean open_audio_section(TwcCirrusOutMgr *self, GstBin *bin,
                                   TwcCirrusOutMgrAudio *as, const char *suffix,
                                   double gain, int nielsenOpt)
{
    GstElement *tail;
    gchar *nm;

    nm = g_strdup_printf("cirrus_aud%s_frame_queue", suffix);
    as->aud_frame_queue = gst_element_factory_make("queue", nm);
    g_free(nm);
    /* 40f301..40f354: 1 s time limit, leaky=2 (downstream) */
    g_object_set(as->aud_frame_queue,
                 "max-size-buffers", 0, "max-size-bytes", (guint)0,
                 "max-size-time", (guint64)1000000000, "leaky", 2, NULL);
    gst_bin_add_many(GST_BIN(bin), as->aud_frame_queue, NULL);

    tail = as->aud_frame_queue;
    if (gain >= 0.0) {
        nm = g_strdup_printf("cirrus_aud%s_level", suffix);
        as->aud_level = gst_element_factory_make("twcaudiolevel", nm);
        g_free(nm);
        g_object_set(as->aud_level, "gain", gain, NULL);
        gst_bin_add(GST_BIN(bin), as->aud_level);
        if (!gst_element_link(tail, as->aud_level))
            goto lbl_link_err;
        tail = as->aud_level;
    }

    if (nielsenOpt != 0) {
        if (self->aud_niel_enc != NULL) {
            g_printerr("Only one nielsen encoder per Cirrus.");
            return FALSE;
        }
        nm = g_strdup_printf("cirrus_niel%s_enc", suffix);
        as->aud_niel_enc = gst_element_factory_make("TwcNielsenEncoder", nm);
        g_free(nm);
        self->aud_niel_enc = as->aud_niel_enc;
        /* 40f48a..40f4b3: sid = self+0x34, watermark-type = self+0x30
         * (self->nielsenOpt, read from the instance, not the argument) */
        g_object_set(as->aud_niel_enc,
                     "sid", self->nielsenSid,
                     "watermark-type", self->nielsenOpt, NULL);
        gst_bin_add(GST_BIN(bin), as->aud_niel_enc);
        if (!gst_element_link(tail, as->aud_niel_enc)) {
            g_printerr("Elements could not be linked (twc_encoder_out_mgr).");
            return FALSE;
        }
        {
            GstPad *sinkpad = gst_element_get_static_pad(self->aud_niel_enc, "sink");
            gst_pad_add_probe(sinkpad, 0x10 /* GST_PAD_PROBE_TYPE_BUFFER */,
                              aud_probe, self, NULL);
            gst_object_unref(sinkpad);
        }
        tail = as->aud_niel_enc;
    }

    if (gst_element_link_many(tail, self->frame_mux, NULL))
        return TRUE;
lbl_link_err:
    g_printerr("Elements could not be linked (twc_cirrus_out_mgr).");
    return FALSE;
}

/* ===========================================================================
 * FUNCTION : _discard   (IDA discard_2)
 * ADDRESS  : 0x0040f564 .. 0x0040f628   (IDA ea 0x40f564)
 * SOURCE   : ../I2jGstLib/TwcCirrusOutMgr.c:409
 * SUMMARY  : TwcOutMgrClass.discard: forward to twccirrussink "discard".
 * ========================================================================= */
static void discard_2(TwcOutMgr *self_, gboolean discard)
{
    TwcCirrusOutMgr *self = cirrus_of(self_);

    if (self->card_sink != NULL)
        g_object_set(self->card_sink, "discard", discard, NULL);
}

/* ===========================================================================
 * FUNCTION : _nielsen_switch   (IDA nielsen_switch_1)
 * ADDRESS  : 0x0040f628 .. 0x0040f6ec   (IDA ea 0x40f628)
 * SOURCE   : ../I2jGstLib/TwcCirrusOutMgr.c:394
 * SUMMARY  : TwcOutMgrClass.nielsen_switch: stash {sid, pts} and let aud_probe
 *            apply the SID change at that PTS on the Nielsen encoder.
 * ========================================================================= */
static void nielsen_switch_1(TwcOutMgr *self_, const gchar *sid, gint64 pts)
{
    TwcCirrusOutMgr *self = cirrus_of(self_);

    if (self->aud_niel_enc != NULL) {
        self->niel_next_sid = sid;
        self->niel_pts = pts;
        self->niel_switch = 1;
    }
}

/* ===========================================================================
 * FUNCTION : _nielsen_config   (IDA nielsen_config_1)
 * ADDRESS  : 0x0040f6ec .. 0x0040f794   (IDA ea 0x40f6ec)
 * SOURCE   : ../I2jGstLib/TwcCirrusOutMgr.c:383
 * SUMMARY  : TwcOutMgrClass.nielsen_config: store the enable flag + initial SID.
 * ========================================================================= */
static void nielsen_config_1(TwcOutMgr *self_, int nielsenOpt, const gchar *sid)
{
    TwcCirrusOutMgr *self = cirrus_of(self_);

    self->nielsenOpt = nielsenOpt;
    self->nielsenSid = sid;
}

/* ===========================================================================
 * FUNCTION : _set_ccq   (IDA set_ccq_2)
 * ADDRESS  : 0x0040f794 .. 0x0040f86c   (IDA ea 0x40f794)
 * SOURCE   : ../I2jGstLib/TwcCirrusOutMgr.c:312
 * SUMMARY  : TwcOutMgrClass.set_ccq: attach a fresh TwcCcQueueConsumer on the
 *            master caption queue to the twcframemux (caption insertion).
 * ========================================================================= */
static void set_ccq_2(TwcOutMgr *self_, TwcCcQueue *masterCcq)
{
    TwcCirrusOutMgr *self = cirrus_of(self_);
    TwcFrameMux *frame_mux = (TwcFrameMux *)self->frame_mux;

    if (frame_mux != NULL) {
        TwcCcQueueConsumer *ccq = (TwcCcQueueConsumer *)g_malloc(40 /* sizeof */);
        TwcCcQueueConsumer_Init(ccq, masterCcq);
        TwcFrameMux_SetCcq(frame_mux, ccq);
    }
}

/* ===========================================================================
 * FUNCTION : _open   (IDA open_2)
 * ADDRESS  : 0x0040f86c .. 0x0040fbec   (IDA ea 0x40f86c)
 * SOURCE   : ../I2jGstLib/TwcCirrusOutMgr.c:138
 * SUMMARY  : Build the full Cirrus leg (inventory in the header).
 *            Error prints: "Can't create primary audio section",
 *            "Can't create EM audio section",
 *            "Elements could not be linked (twc_cirrus_out_mgr)."
 * ========================================================================= */
static gboolean open_2(TwcOutMgr *self_, GstBin *bin)
{
    TwcCirrusOutMgr *self = cirrus_of(self_);
    GstPad *static_pad, *req_pad;
    gboolean ok;

    self->base.bin = bin;
    self->frame_mux   = gst_element_factory_make("twcframemux", "cirrus_frame_mux");
    self->frame_queue = gst_element_factory_make("queue", "cirrus_frame_queue");
    self->card_sink   = gst_element_factory_make("twccirrussink", "cirrus_sink");
    self->vid_frame_queue = gst_element_factory_make("queue", "cirrus_vid_frame_queue");
    self->vid_convert = gst_element_factory_make("videoconvert", "cirrus_vid_cvt");
    self->dpi_queue   = gst_element_factory_make("queue", "cirrus_dpi_queue");

    /* 40f92f..40f975 */
    g_object_set(self->frame_queue,
                 "max-size-buffers", 2, "max-size-bytes", (guint)0,
                 "max-size-time", (guint64)0, NULL);
    g_object_set(self->card_sink, "enable-last-sample", FALSE, NULL);

    /* 40f99d..40f9bd */
    gst_bin_add_many(GST_BIN(bin), self->frame_mux, self->frame_queue, self->card_sink, NULL);
    if (!gst_element_link_many(self->frame_mux, self->frame_queue, self->card_sink, NULL))
        goto lbl_link_err;

    gst_bin_add_many(GST_BIN(bin), self->vid_frame_queue, self->vid_convert, NULL);
    if (!gst_element_link_many(self->vid_frame_queue, self->vid_convert,
                               self->frame_mux, NULL))
        goto lbl_link_err;

    if (self->do_audio != 0
        && !open_audio_section(self, bin, &self->aud_section[TwcCirrusOutMgrAudio_Primary],
                               "" /* [INFERRED: primary suffix as decompiled away] */,
                               self->aud_gain, self->nielsenOpt)) {
        g_printerr("Can't create primary audio section");
        return FALSE;
    }
    if (self->do_audio_em != 0
        && !open_audio_section(self, bin, &self->aud_section[TwcCirrusOutMgrAudio_EM],
                               "_em", self->aud_em_gain, 0)) {
        g_printerr("Can't create EM audio section");
        return FALSE;
    }

    if (self->do_dpi == 0)
        return TRUE;

    gst_bin_add_many(GST_BIN(bin), self->dpi_queue, NULL);
    static_pad = gst_element_get_static_pad(self->dpi_queue, "src");
    /* raw: gst_element_get_request_pad(v2->frame_mux, "dpi_%u", <spurious 3rd>) */
    req_pad = gst_element_get_request_pad(self->frame_mux, "dpi_%u");
    /* raw: gst_pad_link(static_pad) -- 2nd operand dropped by Hex-Rays; here it
     * is unambiguously the request pad just fetched (both are unref'd after). */
    ok = (gst_pad_link(static_pad, req_pad) == GST_PAD_LINK_OK);
    gst_object_unref(static_pad);
    gst_object_unref(req_pad);
    if (ok) {
        g_object_set(self->frame_mux, "gpi-pid", self->dpi_gpi, NULL);
        return TRUE;
    }
lbl_link_err:
    g_printerr("Elements could not be linked (twc_cirrus_out_mgr).");
    return FALSE;
}

/* ===========================================================================
 * FUNCTION : _get_pad   (IDA get_pad_3)
 * ADDRESS  : 0x0040fbec .. 0x0040fd30   (IDA ea 0x40fbec)
 * SOURCE   : ../I2jGstLib/TwcCirrusOutMgr.c:270
 * SUMMARY  : TwcOutMgrClass.get_pad: the sink pad feeding this manager for a
 *            given TwcOutMgrPadId (contract in the header; AUD/AUD_EM share the
 *            primary queue's sink and are mutually exclusive).
 * ========================================================================= */
static GstPad *get_pad_3(TwcOutMgr *self_, TwcOutMgrPadId padId)
{
    TwcCirrusOutMgr *self = cirrus_of(self_);

    switch (padId) {
    case TWC_OUT_MGR_PAD_ID_AUD:
        if (self->do_audio == 0)
            return NULL;
        return gst_element_get_static_pad(self->aud_section[0].aud_frame_queue, "sink");
    case TWC_OUT_MGR_PAD_ID_VID:
        return gst_element_get_static_pad(self->vid_frame_queue, "sink");
    case TWC_OUT_MGR_PAD_ID_DPI:
        if (self->do_dpi == 0)
            return NULL;
        return gst_element_get_static_pad(self->dpi_queue, "sink");
    default:
        if (padId == TWC_OUT_MGR_PAD_ID_AUD_EM && self->do_audio_em != 0)
            return gst_element_get_static_pad(self->aud_section[1].aud_frame_queue, "sink");
        return NULL;
    }
}

/* ===========================================================================
 * FUNCTION : twc_cirrus_out_mgr_get_type
 * ADDRESS  : 0x0040fd30 .. 0x0040fdb9   (IDA ea 0x40fd30)
 * SOURCE   : ../I2jGstLib/TwcCirrusOutMgr.c:11
 * SUMMARY  : lazy GType registration ("TwcCirrusOutMgr", TwcOutMgr subclass,
 *            class 100 B, instance 128 B).
 * ========================================================================= */
GType twc_cirrus_out_mgr_get_type(void)
{
    if (g_atomic_pointer_get(&g_define_type_id__volatile_16121) == 0
        && g_once_init_enter(&g_define_type_id__volatile_16121) != 0) {
        GType t = g_type_register_static_simple(
                twc_out_mgr_get_type(), g_intern_static_string("TwcCirrusOutMgr"),
                sizeof(struct _TwcCirrusOutMgrClass), twc_cirrus_out_mgr_class_intern_init,
                sizeof(TwcCirrusOutMgr), twc_cirrus_out_mgr_init,
                0);
        g_once_init_leave(&g_define_type_id__volatile_16121, t);
    }
    return g_define_type_id__volatile_16121;
}

/* ===========================================================================
 * FUNCTION : twc_cirrus_out_mgr_new
 * ADDRESS  : 0x0040fdbc .. 0x0040fe58   (IDA ea 0x40fdbc)
 * SOURCE   : ../I2jGstLib/TwcCirrusOutMgr.c:21
 * SUMMARY  : g_object_new of the registered type (raw mis-types the return as
 *            TwcBarAvBin*; the DWARF value type is TwcCirrusOutMgr*).
 * ========================================================================= */
TwcCirrusOutMgr *twc_cirrus_out_mgr_new(void)
{
    return g_object_new(twc_cirrus_out_mgr_get_type(), NULL);
}
