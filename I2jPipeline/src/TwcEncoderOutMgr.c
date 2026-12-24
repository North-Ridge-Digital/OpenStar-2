/* TwcEncoderOutMgr.c -- refined source reconstruction
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 * CU     : ../I2jGstLib/TwcEncoderOutMgr.c
 *
 * PURPOSE: TwcOutMgr subclass that builds an encode leg (QuickSync/MPEG-2 video
 * + Dolby/AC-3 audio with A/52 metadata sidechain and optional Nielsen
 * watermarking) and links its ES outputs into a TwcEss transport.  Full element
 * and option-bit contract in include/TwcEncoderOutMgr.h.
 *
 * KEY STRUCTURES: TwcEncoderOutMgr (include/TwcEncoderOutMgr.h; the Dolby
 * metadata consumer TwcA52MetaQueueConsumer sits at +176).
 *
 * GStreamer hook-in: lazy GObject type "TwcEncoderOutMgr" (TwcOutMgr subclass).
 * Consumed elements/properties: TwcMSDKEnc ("use-software", "target-bitrate",
 * "dar"), avenc_mpeg2video ("bitrate"), twc_dby_enc/avenc_ac3 ("bitrate",
 * "coding-mode", "bitstream-mode", plus the Dolby metadata properties applied
 * by a52_probe: "dec-acmod", "dec-lfeon", "dialnorm", "center-mix-level",
 * "preferred-downmix", "LtRt-center-mix-level", "dolby-surround-ex-mode",
 * "dolby-headphone-mode"), twcvideoayuvtonv12 ("pad-bottom", "trim-left"),
 * twcaudiolevel ("gain"), TwcNielsenEncoder ("sid", "watermark-type"), tee
 * ("pull-mode", "src_%u" request pads).
 *
 * TRACEABILITY: raw output decomp_raw/hd/TwcEncoderOutMgr.c; address comments per
 * function.  DECOMPILE NOTES inline: Hex-Rays truncated several
 * g_object_set/gst_bin_add_many/gst_element_link_many vararg tails; all are
 * recovered from the disassembly with addresses cited; the Dolby metadata
 * byte offsets in a52_probe are taken from the asm (TwcA52b_bsi_t layout is
 * in the external TwcA52b.h); the
 * per-vfunc G_TYPE_CHECK_INSTANCE_CAST prologue is factored into enc_of()
 * [INFERRED factoring].
 */

#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>
#include "TwcEncoderOutMgr.h"

/* External modules (sibling groups): TwcA52MetaQueue.h/TwcA52b.h (real
 * reconstructed headers, pulled in by TwcEncoderOutMgr.h). */
#include "TwcA52MetaQueue.h"
#include "TwcA52b.h"
typedef struct TwcA52b_ebsi_s TwcA52b_bsi_t_local_alias_unused__;

/* TwcOutMgr base type accessor (external: ../I2jGstLib/TwcOutMgr.c). */
GType twc_out_mgr_get_type(void);

void      twc_ess_set_ccq(TwcEss *self, TwcCcQueue *masterCcq);
void      twc_ess_discard(TwcEss *self, gboolean discard);
GstPad   *twc_ess_get_pad(TwcEss *self, TwcEssPadId padId, int pgm, int pid);
gboolean  twc_ess_link_pad(TwcEss *self, TwcEssPadId padId, GstPad *pad, int pgm, int pid);
gboolean  twc_ess_set_bps(TwcEss *self, int pid, int bps);
int       mpegtsmux_VideoBpsWithOverhead(int vidBps);
int       mpegtsmux_AudioBpsWithOverhead(int audBps);

/* G_DEFINE_TYPE-style lazy type id (DWARF static g_define_type_id__volatile_16860). */
static gsize    g_define_type_id__volatile_16860;
static gpointer twc_encoder_out_mgr_parent_class;

static void     twc_encoder_out_mgr_init(TwcEncoderOutMgr *self);
static void     twc_encoder_out_mgr_class_intern_init(gpointer klass);
static gboolean uses_pad_id_1(TwcOutMgr *self_, TwcOutMgrPadId padId);
static GstPad * get_pad_2(TwcOutMgr *self_, TwcOutMgrPadId padId);
static gboolean open_1(TwcOutMgr *self_, GstBin *bin);
static void     set_ccq_1(TwcOutMgr *self_, TwcCcQueue *masterCcq);
static void     set_a52q_1(TwcOutMgr *self_, TwcA52MetaQueue *masterA52q);
static void     nielsen_config_0(TwcOutMgr *self_, int nielsenOpt, const gchar *sid);
static void     nielsen_switch_0(TwcOutMgr *self_, const gchar *sid, gint64 pts);
static void     discard_1(TwcOutMgr *self_, gboolean discard);
static GstPadProbeReturn a52_probe(GstPad *pad, GstPadProbeInfo *info, gpointer user_data);

/* The per-vfunc G_TYPE_CHECK_INSTANCE_CAST(id) prologue [INFERRED factoring]. */
static TwcEncoderOutMgr *enc_of(TwcOutMgr *self_)
{
    return (TwcEncoderOutMgr *)g_type_check_instance_cast(
            (GTypeInstance *)self_, twc_encoder_out_mgr_get_type());
}

/* ===========================================================================
 * FUNCTION : twc_encoder_out_mgr_init
 * ADDRESS  : 0x00406e98 .. 0x00406eb9   (IDA ea 0x406e98)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:795
 * SUMMARY  : instance_init: video+audio on, aud_bsmod -1, gain -1 (no level).
 * ========================================================================= */
static void twc_encoder_out_mgr_init(TwcEncoderOutMgr *self)
{
    self->do_video = 1;
    self->do_audio = 1;
    self->aud_bsmod = -1;
    self->aud_gain = -1.0;
}

/* ===========================================================================
 * FUNCTION : twc_encoder_out_mgr_class_intern_init
 * ADDRESS  : 0x00406ebc .. 0x00406f1e   (IDA ea 0x406ebc)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:27
 * SUMMARY  : class_init: install the FULL TwcOutMgrClass vtable (uses_pad_id,
 *            get_pad, open, set_ccq, set_a52q, nielsen_config, nielsen_switch,
 *            discard).
 * ========================================================================= */
static void twc_encoder_out_mgr_class_intern_init(gpointer klass)
{
    TwcOutMgrClass *oc;

    twc_encoder_out_mgr_parent_class = g_type_class_peek_parent(klass);
    oc = (TwcOutMgrClass *)G_OBJECT_CLASS(klass);   /* checked cast to GType 80 = G_TYPE_OBJECT */
    oc->uses_pad_id    = uses_pad_id_1;
    oc->get_pad        = get_pad_2;
    oc->open           = open_1;
    oc->set_ccq        = set_ccq_1;
    oc->set_a52q       = set_a52q_1;
    oc->nielsen_config = nielsen_config_0;
    oc->nielsen_switch = nielsen_switch_0;
    oc->discard        = discard_1;
}

/* ===========================================================================
 * FUNCTION : a52_probe
 * ADDRESS  : 0x00406f20 .. 0x00407300   (IDA ea 0x406f20)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:586
 * SUMMARY  : Buffer probe on the audio encoder's sink pad.  For each buffer it
 *            (a) looks up the A/52 (Dolby) metadata valid at the buffer PTS in
 *            the TwcA52MetaQueueConsumer sidechain and applies it to the
 *            encoder ("dialnorm"/"bitstream-mode"/downmix/... properties --
 *            unless do_audio&NoMd, in which case the metadata is only dumped
 *            when do_audio&LogMd), and (b) performs a pending Nielsen SID
 *            switch (niel_switch) once the stream PTS passes niel_pts.
 *            user_data is the TwcEncoderOutMgr*.
 * ========================================================================= */
static GstPadProbeReturn a52_probe(GstPad *pad, GstPadProbeInfo *info, gpointer user_data)
{
    TwcEncoderOutMgr *self = (TwcEncoderOutMgr *)user_data;
    GstBuffer *buf;
    GstClockTime pts;
    TwcA52b_bsi_t *md;
    int audopt;

    if ((info->type & 0x10) == 0)                 /* GST_PAD_PROBE_TYPE_BUFFER */
        return GST_PAD_PROBE_OK;
    buf = GST_PAD_PROBE_INFO_BUFFER(info);        /* raw: info->data */
    if (buf == NULL)
        return GST_PAD_PROBE_OK;
    pts = GST_BUFFER_PTS(buf);                    /* raw: data[5] @ +40 */

    md = TwcA52MetaQueueConsumer_FindMd(&self->a52Mdc, (gint64)pts);
    if (md != NULL) {
        audopt = self->do_audio;
        if ((audopt & TwcEncoderOutMgr_AudOpt_LogMd) != 0) {
            g_printerr("EncoderOutMgr: Dolby metadata update at %f\n",
                       (double)pts / 1000000000.0);
            audopt = self->do_audio;
        }
        if ((audopt & TwcEncoderOutMgr_AudOpt_NoMd) != 0) {
            /* metadata deliberately ignored */
            /* 406f7d..406fb5 */
            g_object_set(self->aud_enc, "dec-acmod", *((unsigned char *)md + 6) & 7,
                         "dec-lfeon", (*((unsigned char *)md + 7) >> 2) & 3,
                         NULL);
            if ((*((unsigned char *)self + 24) & 8) != 0) {
                g_printerr("IGNORED Dolby Metadata:\n");
                TwcA52b_DumpMeta(md);
            }
        } else {
#define MDB(n) (*((unsigned char *)md + (n)))
            /* apply the metadata to the encoder (byte offsets per the asm;
             * TwcA52b_bsi_t bit layout lives in the external TwcA52b.h).
             * 407070..407181 */
            g_object_set(self->aud_enc,
                         "dialnorm",             MDB(8) & 0x1F,
                         "center-mix-level",     (MDB(6) >> 3) & 3,
                         "surround-mix-level",   (MDB(6) >> 5) & 3,
                         "dolby-surround-mode",  MDB(7) & 3,
                         "production-info",      MDB(0xc) & 1,
                         "production-mix-level", (MDB(0xc) >> 1) & 0x1F,
                         "room-type",            MDB(0xc) >> 6,
                         "copyrighted",          MDB(0x12) & 1,
                         "original",             (MDB(0x12) >> 1) & 1,
                         "extended-bitstream-1", (MDB(0x12) >> 2) & 1,
                         "extended-bitstream-2", (MDB(0x14) >> 3) & 1,
                         "dec-acmod",            MDB(6) & 7,
                         "dec-lfeon",            (MDB(7) >> 2) & 3,
                         NULL);
            if (self->aud_bsmod < 0)                                  /* 4072c8..4072ee */
                g_object_set(self->aud_enc,
                             "bitstream-mode", MDB(5) >> 5, NULL);
            if ((MDB(18) & 4) != 0)                                   /* 40720c..407280 */
                g_object_set(self->aud_enc,
                             "preferred-downmix",       (MDB(0x12) >> 3) & 3,
                             "LtRt-center-mix-level",   MDB(0x12) >> 5,
                             "LtRt-surround-mix-level", MDB(0x13) & 7,
                             "LoRo-center-mix-level",   (MDB(0x13) >> 3) & 7,
                             "LoRo-surround-mix-level", MDB(0x14) & 7,
                             NULL);
            if ((MDB(20) & 8) != 0)                                   /* 40719d..4071ea */
                g_object_set(self->aud_enc,
                             "dolby-surround-ex-mode", (MDB(0x14) >> 4) & 3,
                             "dolby-headphone-mode",   MDB(0x14) >> 6,
                             "adc-type",               MDB(0x15) & 1,
                             NULL);
#undef MDB
            if ((*((unsigned char *)self + 24) & 8) != 0) {
                g_printerr("Applied Dolby Metadata:\n");
                TwcA52b_DumpMeta(md);
            }
        }
    }

    /* deferred Nielsen SID switch */
    if (self->niel_switch == 0
        || (self->niel_pts != 0 && self->niel_pts >= (gint64)pts))
        return GST_PAD_PROBE_OK;
    self->nielsenSid = self->niel_next_sid;
    g_object_set(self->aud_niel_enc, "sid", self->nielsenSid, NULL);
    self->niel_switch = 0;
    g_printerr("EncoderOutMgr: Nielsen switch at %f, to %s\n",
               (double)pts / 1000000000.0, self->nielsenSid);
    return GST_PAD_PROBE_OK;
}

/* ===========================================================================
 * FUNCTION : _set_ccq   (IDA set_ccq_1)
 * ADDRESS  : 0x00407300 .. 0x004073c0   (IDA ea 0x407300)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:484
 * SUMMARY  : TwcOutMgrClass.set_ccq: forward the caption queue to the TwcEss
 *            (captions carried in the muxed output).
 * ========================================================================= */
static void set_ccq_1(TwcOutMgr *self_, TwcCcQueue *masterCcq)
{
    TwcEncoderOutMgr *self = enc_of(self_);

    if (self->ess != NULL)
        twc_ess_set_ccq(self->ess, masterCcq);
}

/* ===========================================================================
 * FUNCTION : _get_pad   (IDA get_pad_2)
 * ADDRESS  : 0x004073c0 .. 0x00407547   (IDA ea 0x4073c0)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:435
 * SUMMARY  : TwcOutMgrClass.get_pad: input sink pad for a TwcOutMgrPadId (the
 *            full selection rules are documented in the header).  Prints
 *            "TWC_OUT_MGR_PAD_ID_AUD pad NOT returned" /
 *            "TWC_OUT_MGR_PAD_ID_AUD_EM pad NOT returned" when unavailable.
 * ========================================================================= */
static GstPad *get_pad_2(TwcOutMgr *self_, TwcOutMgrPadId padId)
{
    TwcEncoderOutMgr *self = enc_of(self_);

    if (padId == TWC_OUT_MGR_PAD_ID_AUD) {
        if ((self->do_audio & 3) == 0 || self->num_audio_em != 0) {
            g_print("TWC_OUT_MGR_PAD_ID_AUD pad NOT returned\n");
            return NULL;
        }
        return gst_element_get_static_pad(self->aud_frame_queue, "sink");
    }
    if (padId == TWC_OUT_MGR_PAD_ID_VID) {
        if (self->do_video != 0)
            return gst_element_get_static_pad(self->vid_frame_queue, "sink");
        return NULL;
    }
    if (padId == TWC_OUT_MGR_PAD_ID_DPI) {
        GstPad *pad = self->dpi_pad;
        if (pad == NULL) {
            pad = twc_ess_get_pad(self->ess, TWC_ESS_PAD_ID_DPI, 0, 0);
            self->dpi_pad = pad;
        }
        return pad;
    }
    if (padId == TWC_OUT_MGR_PAD_ID_AUD_EM) {
        if ((self->do_audio & 3) == 0 || self->num_audio_em <= 0) {
            g_print("TWC_OUT_MGR_PAD_ID_AUD_EM pad NOT returned\n");
            return NULL;
        }
        return gst_element_get_static_pad(self->aud_frame_queue, "sink");
    }
    return NULL;
}

/* ===========================================================================
 * FUNCTION : _uses_pad_id   (IDA uses_pad_id_1)
 * ADDRESS  : 0x00407548 .. 0x00407692   (IDA ea 0x407548)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:395
 * SUMMARY  : TwcOutMgrClass.uses_pad_id: does this manager consume the given
 *            pad id?  (Selection rules mirror get_pad; DPI asks the TwcEss and
 *            caches the answer in dpi_pad.)
 * ========================================================================= */
static gboolean uses_pad_id_1(TwcOutMgr *self_, TwcOutMgrPadId padId)
{
    TwcEncoderOutMgr *self = enc_of(self_);

    switch (padId) {
    case TWC_OUT_MGR_PAD_ID_AUD:
        return (self->do_audio & 3) != 0 && self->num_audio_em == 0;
    case TWC_OUT_MGR_PAD_ID_VID:
        return self->do_video != 0;
    case TWC_OUT_MGR_PAD_ID_DPI: {
        GstPad *pad = self->dpi_pad;
        if (pad == NULL) {
            pad = twc_ess_get_pad(self->ess, TWC_ESS_PAD_ID_DPI, 0, 0);
            self->dpi_pad = pad;
        }
        return pad != NULL;
    }
    default:
        return padId == TWC_OUT_MGR_PAD_ID_AUD_EM
               && (self->do_audio & 3) != 0 && self->num_audio_em > 0;
    }
}

/* ===========================================================================
 * FUNCTION : _discard   (IDA discard_1)
 * ADDRESS  : 0x00407694 .. 0x00407754   (IDA ea 0x407694)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:683
 * SUMMARY  : TwcOutMgrClass.discard: forward to twc_ess_discard (stop/hold the
 *            outgoing stream).
 * ========================================================================= */
static void discard_1(TwcOutMgr *self_, gboolean discard)
{
    TwcEncoderOutMgr *self = enc_of(self_);

    if (self->ess != NULL)
        twc_ess_discard(self->ess, discard);
}

/* ===========================================================================
 * FUNCTION : _nielsen_switch   (IDA nielsen_switch_0)
 * ADDRESS  : 0x00407754 .. 0x00407818   (IDA ea 0x407754)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:668
 * SUMMARY  : TwcOutMgrClass.nielsen_switch: stash {sid, pts} for a52_probe to
 *            apply at the right PTS on the Nielsen encoder.
 * ========================================================================= */
static void nielsen_switch_0(TwcOutMgr *self_, const gchar *sid, gint64 pts)
{
    TwcEncoderOutMgr *self = enc_of(self_);

    if (self->aud_niel_enc != NULL) {
        self->niel_next_sid = sid;
        self->niel_pts = pts;
        self->niel_switch = 1;
    }
}

/* ===========================================================================
 * FUNCTION : _nielsen_config   (IDA nielsen_config_0)
 * ADDRESS  : 0x00407818 .. 0x004078c0   (IDA ea 0x407818)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:657
 * SUMMARY  : TwcOutMgrClass.nielsen_config: store the enable flag + initial SID.
 * ========================================================================= */
static void nielsen_config_0(TwcOutMgr *self_, int nielsenOpt, const gchar *sid)
{
    TwcEncoderOutMgr *self = enc_of(self_);

    self->nielsenOpt = nielsenOpt;
    self->nielsenSid = sid;
}

/* ===========================================================================
 * FUNCTION : _set_a52q   (IDA set_a52q_1)
 * ADDRESS  : 0x004078c0 .. 0x004079e0   (IDA ea 0x4078c0)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:635
 * SUMMARY  : TwcOutMgrClass.set_a52q: hook the Dolby metadata sidechain onto the
 *            audio encoder's sink pad: init the TwcA52MetaQueueConsumer (+176),
 *            set its delay (dmdDelay samples) and add a52_probe as a buffer
 *            probe.
 * ========================================================================= */
static void set_a52q_1(TwcOutMgr *self_, TwcA52MetaQueue *masterA52q)
{
    TwcEncoderOutMgr *self = enc_of(self_);

    if (self->aud_enc != NULL) {
        GstPad *sinkpad = gst_element_get_static_pad(self->aud_enc, "sink");
        TwcA52MetaQueueConsumer_Init(&self->a52Mdc, masterA52q);
        TwcA52MetaQueueConsumer_SetDelaySamples(&self->a52Mdc, self->dmdDelay);
        gst_pad_add_probe(sinkpad, 0x10 /* GST_PAD_PROBE_TYPE_BUFFER */,
                          a52_probe, self, NULL);
        gst_object_unref(sinkpad);
    }
}

/* ===========================================================================
 * FUNCTION : _open   (IDA open_1)
 * ADDRESS  : 0x004079e0 .. 0x0040836f   (IDA ea 0x4079e0)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:60
 * SUMMARY  : Build the encode leg (element inventory + option bits in the
 *            header).  Error prints:
 *            "Elements could not be linked (twc_encoder_out_mgr).",
 *            "_open: tee -> aud_ac3_queue could not be linked. plr=%d",
 *            "_open: tee -> aud_ac3_queue_dupe could not be linked. plr=%d".
 * NOTE     : the gst_bin_add_many/gst_element_link_many/g_object_set vararg
 *            tails Hex-Rays truncated are recovered from the disassembly
 *            (addresses cited at each call).
 * ========================================================================= */
static gboolean open_1(TwcOutMgr *self_, GstBin *bin)
{
    TwcEncoderOutMgr *self = enc_of(self_);
    gchar *nm;
    GstElement *tail;
    GstPad *sinkpad, *srcpad;
    GstPadLinkReturn plr;

    self->base.bin = bin;

    if (self->do_video != 0) {
        nm = g_strdup_printf("%s_%d", "enc_vid_frame_queue", self->inst_no);
        self->vid_frame_queue = gst_element_factory_make("queue", nm);
        g_free(nm);

        nm = g_strdup_printf("%s_%d", "enc_vid_cvt", self->inst_no);
        if ((self->opt & TwcEncoderOutMgr_Opt_TwcAyuvToNv12) != 0) {
            self->vid_convert = gst_element_factory_make("twcvideoayuvtonv12", nm);
            /* 407f10..407f8d: trim = sd_704 ? 8 : 0 (both edges) */
            gint trim = self->sd_704 ? 8 : 0;
            g_object_set(self->vid_convert, "pad-bottom", self->pad_bottom,
                         "trim-left", trim, "trim-right", trim, NULL);
        } else {
            self->vid_convert = gst_element_factory_make("videoconvert", nm);
        }
        g_free(nm);

        nm = g_strdup_printf("%s_%d", "enc_vid_frame_queue_fc", self->inst_no);
        self->vid_frame_queue_fc = gst_element_factory_make("queue", nm);
        g_free(nm);

        nm = g_strdup_printf("%s_%d", "enc_vid_enc", self->inst_no);
        if ((self->opt & TwcEncoderOutMgr_Opt_QuickSync) != 0) {
            self->vid_enc = gst_element_factory_make("TwcMSDKEnc", nm);
            if ((self->opt & TwcEncoderOutMgr_Opt_QuickSyncSw) != 0) {
                g_object_set(self->vid_enc, "use-software", 1, NULL);
            }
            /* 40801d..40804e: dar = sd_16x9 ? 3 : 0 */
            g_object_set(self->vid_enc, "target-bitrate", self->vid_bitrate,
                         "dar", self->sd_16x9 ? 3 : 0, NULL);
        } else {
            self->vid_enc = gst_element_factory_make("avenc_mpeg2video", nm);
            g_object_set(self->vid_enc, "bitrate", self->vid_bitrate, NULL);
        }
        g_free(nm);

        nm = g_strdup_printf("%s_%d", "enc_mpeg_queue", self->inst_no);
        self->vid_mpeg_queue = gst_element_factory_make("queue", nm);
        g_free(nm);

        /* 4080f3..408139 */
        g_object_set(self->vid_frame_queue_fc,
                     "max-size-buffers", 4, "max-size-bytes", (guint)0,
                     "max-size-time", (guint64)0, NULL);

        /* 40813e..408172 */
        gst_bin_add_many(GST_BIN(bin), self->vid_frame_queue, self->vid_convert,
                         self->vid_frame_queue_fc, self->vid_enc,
                         self->vid_mpeg_queue, NULL);
        /* 408177..4081a7 */
        if (!gst_element_link_many(self->vid_frame_queue, self->vid_convert,
                                   self->vid_frame_queue_fc, self->vid_enc,
                                   self->vid_mpeg_queue, NULL))
            goto lbl_link_err;
    }

    if ((self->do_audio & 3) == 0)
        return TRUE;

    /* ---- audio leg ------------------------------------------------------ */
    nm = g_strdup_printf("%s_%d", "enc_aud_frame_queue", self->inst_no);
    self->aud_frame_queue = gst_element_factory_make("queue", nm);
    g_free(nm);

    nm = g_strdup_printf("%s_%d", "enc_aud_cvt", self->inst_no);
    self->aud_convert = gst_element_factory_make("audioconvert", nm);
    g_free(nm);

    nm = g_strdup_printf("%s_%d", "enc_aud_enc", self->inst_no);
    self->aud_enc = gst_element_factory_make(
            (self->do_audio & TwcEncoderOutMgr_AudOpt_New) != 0 ? "twc_dby_enc" : "avenc_ac3",
            nm);
    g_free(nm);

    nm = g_strdup_printf("%s_%d", "enc_ac3_tee", self->inst_no);
    self->aud_ac3_tee = gst_element_factory_make("tee", nm);
    g_free(nm);
    g_object_set(self->aud_ac3_tee, "pull-mode", 0, NULL);

    nm = g_strdup_printf("%s_%d", "enc_ac3_queue", self->inst_no);
    self->aud_ac3_queue = gst_element_factory_make("queue", nm);
    g_free(nm);

    if (self->num_audio_em > 1) {
        nm = g_strdup_printf("%s_%d", "enc_ac3_queue_dupe", self->inst_no);
        self->aud_ac3_queue_dupe = gst_element_factory_make("queue", nm);
        g_free(nm);
        gst_bin_add_many(GST_BIN(bin), self->aud_ac3_queue_dupe, NULL);
    }

    /* 407bea..407c33: 1 s time limit */
    g_object_set(self->aud_frame_queue,
                 "max-size-buffers", 0, "max-size-bytes", (guint)0,
                 "max-size-time", (guint64)1000000000, NULL);
    /* 407c38..407c80: lang defaults to "eng" */
    g_object_set(self->aud_enc, "bitrate", self->aud_bitrate,
                 "coding-mode", self->aud_codmod,
                 "lang", self->aud_lang != NULL ? self->aud_lang : "eng", NULL);
    if (self->aud_bsmod >= 0)
        g_object_set(self->aud_enc, "bitstream-mode", self->aud_bsmod, NULL);

    /* 407cae..407ceb (asm order: ..., aud_enc, aud_ac3_queue, aud_ac3_tee) */
    gst_bin_add_many(GST_BIN(bin), self->aud_frame_queue, self->aud_convert,
                     self->aud_enc, self->aud_ac3_queue, self->aud_ac3_tee, NULL);

    tail = self->aud_frame_queue;
    if (self->aud_gain >= 0.0) {
        nm = g_strdup_printf("%s_%d", "enc_aud_level", self->inst_no);
        self->aud_level = gst_element_factory_make("twcaudiolevel", nm);
        g_free(nm);
        g_object_set(self->aud_level, "gain", self->aud_gain, NULL);
        gst_bin_add(GST_BIN(bin), self->aud_level);
        if (!gst_element_link(tail, self->aud_level))
            goto lbl_link_err;
        tail = self->aud_level;
    }
    if (self->nielsenOpt != 0) {
        nm = g_strdup_printf("%s_%d", "aud_niel_enc", self->inst_no);
        self->aud_niel_enc = gst_element_factory_make("TwcNielsenEncoder", nm);
        g_free(nm);
        /* 4081ff..408228: watermark-type = nielsenOpt (+84) */
        g_object_set(self->aud_niel_enc, "sid", self->nielsenSid,
                     "watermark-type", self->nielsenOpt, NULL);
        gst_bin_add(GST_BIN(bin), self->aud_niel_enc);
        if (!gst_element_link(tail, self->aud_niel_enc))
            goto lbl_link_err;
        tail = self->aud_niel_enc;
    }

    /* tee fan-out to the AC3 queue(s) (each gets a "src_%u" request pad) */
    if (self->aud_ac3_queue != NULL) {
        sinkpad = gst_element_get_static_pad(self->aud_ac3_queue, "sink");
        /* raw: gst_element_get_request_pad(aud_ac3_tee, "src_%u", <spurious>) */
        srcpad = gst_element_get_request_pad(self->aud_ac3_tee, "src_%u");
        plr = gst_pad_link(srcpad, sinkpad);
        gst_object_unref(srcpad);
        gst_object_unref(sinkpad);
        if (plr != GST_PAD_LINK_OK) {
            g_printerr("_open: tee -> aud_ac3_queue could not be linked. plr=%d\n", plr);
            return FALSE;
        }
    }
    if (self->aud_ac3_queue_dupe != NULL) {
        sinkpad = gst_element_get_static_pad(self->aud_ac3_queue_dupe, "sink");
        srcpad = gst_element_get_request_pad(self->aud_ac3_tee, "src_%u");
        plr = gst_pad_link(srcpad, sinkpad);
        gst_object_unref(srcpad);
        gst_object_unref(sinkpad);
        if (plr != GST_PAD_LINK_OK) {
            g_printerr("_open: tee -> aud_ac3_queue_dupe could not be linked. plr=%d\n", plr);
            return FALSE;
        }
    }

    /* 407e7e..407ea7 */
    if (gst_element_link_many(tail, self->aud_convert, self->aud_enc,
                              self->aud_ac3_tee, NULL))
        return TRUE;
lbl_link_err:
    g_printerr("Elements could not be linked (twc_encoder_out_mgr).");
    return FALSE;
}

/* ===========================================================================
 * FUNCTION : twc_encoder_out_mgr_get_type
 * ADDRESS  : 0x00408370 .. 0x004083f9   (IDA ea 0x408370)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:27
 * SUMMARY  : lazy GType registration ("TwcEncoderOutMgr", TwcOutMgr subclass,
 *            class 100 B, instance 200 B).
 * ========================================================================= */
GType twc_encoder_out_mgr_get_type(void)
{
    if (g_atomic_pointer_get(&g_define_type_id__volatile_16860) == 0
        && g_once_init_enter(&g_define_type_id__volatile_16860) != 0) {
        GType t = g_type_register_static_simple(
                twc_out_mgr_get_type(), g_intern_static_string("TwcEncoderOutMgr"),
                sizeof(struct _TwcEncoderOutMgrClass), twc_encoder_out_mgr_class_intern_init,
                sizeof(TwcEncoderOutMgr), twc_encoder_out_mgr_init,
                0);
        g_once_init_leave(&g_define_type_id__volatile_16860, t);
    }
    return g_define_type_id__volatile_16860;
}

/* ===========================================================================
 * FUNCTION : twc_encoder_out_mgr_new
 * ADDRESS  : 0x004083fc .. 0x00408498   (IDA ea 0x4083fc)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:34
 * SUMMARY  : g_object_new of the registered type (raw mis-types the return as
 *            TwcBarAvBin*; DWARF value type is TwcEncoderOutMgr*).
 * ========================================================================= */
TwcEncoderOutMgr *twc_encoder_out_mgr_new(void)
{
    return g_object_new(twc_encoder_out_mgr_get_type(), NULL);
}

/* ===========================================================================
 * FUNCTION : twc_encoder_out_mgr_link_pad_to_ess
 * ADDRESS  : 0x00408498 .. 0x004085ed   (IDA ea 0x408498)
 * SOURCE   : ../I2jGstLib/TwcEncoderOutMgr.c:696
 * SUMMARY  : Wire one of this manager's ES outputs into the TwcEss and declare
 *            its bitrate (with mux overhead): VID from vid_mpeg_queue "src"
 *            (VideoBpsWithOverhead), AUD/AUD_EM from aud_ac3_queue "src" and
 *            AUD_EM_DUPE from aud_ac3_queue_dupe "src"
 *            (AudioBpsWithOverhead).
 * ========================================================================= */
gboolean twc_encoder_out_mgr_link_pad_to_ess(TwcEncoderOutMgr *self, TwcEss *ess,
                                             TwcEssPadId padId, int pgm, int pid)
{
    GstPad *srcpad = NULL;
    gboolean result;
    int bps;
    GstElement *queue;

    if (padId == TWC_ESS_PAD_ID_VID) {
        srcpad = gst_element_get_static_pad(self->vid_mpeg_queue, "src");
        result = twc_ess_link_pad(ess, TWC_ESS_PAD_ID_VID, srcpad, pgm, pid);
        if (result) {
            bps = mpegtsmux_VideoBpsWithOverhead(self->vid_bitrate);
            result = twc_ess_set_bps(ess, pid, bps);
        }
    } else {
        if (padId == TWC_ESS_PAD_ID_AUD_EM_DUPE) {
            queue = self->aud_ac3_queue_dupe;
            if (queue == NULL)
                return FALSE;
        } else if (padId == TWC_ESS_PAD_ID_AUD || padId == TWC_ESS_PAD_ID_AUD_EM) {
            queue = self->aud_ac3_queue;
            if (queue == NULL)
                return FALSE;
        } else {
            return FALSE;
        }
        srcpad = gst_element_get_static_pad(queue, "src");
        result = twc_ess_link_pad(ess, padId, srcpad, pgm, pid);
        if (result) {
            bps = mpegtsmux_AudioBpsWithOverhead(self->aud_bitrate);
            result = twc_ess_set_bps(ess, pid, bps);
        }
    }
    if (srcpad != NULL) {
        gboolean ret = result;
        gst_object_unref(srcpad);
        return ret;
    }
    return result;
}
