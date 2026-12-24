/* TwcTsDecodeBin.c -- refined source reconstruction
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 * CU     : ../I2jGstLib/TwcTsDecodeBin.c
 *
 * PURPOSE: stack TwcTsEsSrc (TS/UDP source + PID selection + Star-Data MPE
 * filters) on top of TwcEsDecodeBin (ES decoders) inside one GstBin and expose
 * "vid_src"/"aud_src"/"dpi_src" ghost pads -- see include/TwcTsDecodeBin.h for
 * the full bin/pad and client-callback contracts.  The TsEsSrcCallBack below is
 * the glue that links newly discovered ES pads and reports them to the owner
 * (I2JPipeline) through client_cb.
 *
 * KEY STRUCTURES: TwcTsDecodeBin / TwcTsDecodeBinClass (include/TwcTsDecodeBin.h),
 * TwcTsEsSrcCbp.
 *
 * GStreamer hook-in: lazy GObject type "TwcTsDecodeBin" (static GstBin
 * subclass, class vfunc `open` builds the graph).  Not a registry element.
 *
 * TRACEABILITY: raw output decomp_raw/hd/TwcTsDecodeBin.c; address comments per
 * function.  KNOWN DECOMPILE GAP: the two gst_pad_link() calls lost their 2nd
 * operand (sink pad) in Hex-Rays (see TsEsSrcCallBack); kept as an explicit
 * unrecovered placeholder with a comment rather than guessed.
 */

#include <string.h>
#include <glib.h>
#include <glib-object.h>
#include <gst/gst.h>
#include "TwcTsDecodeBin.h"
#include "TwcTsEsSrc.h"      /* external: ../I2jGstLib/TwcTsEsSrc.h */
#include "TwcEsDecodeBin.h"  /* external: ../I2jGstLib/TwcEsDecodeBin.h */

/* TwcSys_RemoveDeadThreads -- ../I2jGstLib/TwcOs/TwcSys.c (external). */
void TwcSys_RemoveDeadThreads(void);

/* G_DEFINE_TYPE-style lazy type id (DWARF static g_define_type_id__volatile_46372). */
static gsize g_define_type_id__volatile_46372;

/* Stats stub storage (DWARF static dummy0_46396): get_stats_ptr always returns
 * this single counter -- the stats plumbing is unfinished in this build. */
static guint32 dummy0_46396;

static gpointer twc_ts_decode_bin_parent_class;

static void     twc_ts_decode_bin_init(TwcTsDecodeBin *self);
static void     twc_ts_decode_bin_class_intern_init(gpointer klass);
static void     twc_ts_decode_bin_dispose(GObject *object);
static void     twc_ts_decode_bin_finalize(GObject *object);
static gboolean open_9(TwcTsDecodeBin *self);        /* = _open (class vfunc) */
static void     TsEsSrcCallBack(unsigned char *client_ptr, TwcTsEsSrc *tses,
                                int reason, TwcTsEsSrcCbp *prms);

/* ===========================================================================
 * FUNCTION : decode_bin_cb
 * ADDRESS  : 0x0045cf00 .. 0x0045cf01   (IDA ea 0x45cf00)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:78
 * SUMMARY  : default client_cb: no-op (owners install their own).
 * ========================================================================= */
static void decode_bin_cb(unsigned char *client_ptr, int reason, int p1)
{
    (void)client_ptr; (void)reason; (void)p1;
}

/* ===========================================================================
 * FUNCTION : twc_ts_decode_bin_init
 * ADDRESS  : 0x0045cf04 .. 0x0045cf25   (IDA ea 0x45cf04)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:348
 * SUMMARY  : instance_init: name "Unnamed", empty suffix, no-op callback,
 *            traceFlags = 1.
 * ========================================================================= */
static void twc_ts_decode_bin_init(TwcTsDecodeBin *self)
{
    self->name = "Unnamed";
    self->sfx = "";                 /* raw: (char *)&unk_4A3A8C (empty string) */
    self->client_cb = decode_bin_cb;
    self->traceFlags = 1;
}

/* ===========================================================================
 * FUNCTION : twc_ts_decode_bin_class_intern_init
 * ADDRESS  : 0x0045cf28 .. 0x0045cf67   (IDA ea 0x45cf28)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:12
 * SUMMARY  : class_init: parent pointer + dispose/finalize + `open` vfunc
 *            (TwcTsDecodeBinClass.open at klass+68).
 * ========================================================================= */
static void twc_ts_decode_bin_class_intern_init(gpointer klass)
{
    GObjectClass *gobject_class;

    twc_ts_decode_bin_parent_class = g_type_class_peek_parent(klass);
    gobject_class = G_OBJECT_CLASS(klass) /* GType 80 = G_TYPE_OBJECT */;
    ((TwcTsDecodeBinClass *)klass)->open = open_9;
    gobject_class->dispose  = twc_ts_decode_bin_dispose;
    gobject_class->finalize = twc_ts_decode_bin_finalize;
}

/* ===========================================================================
 * FUNCTION : twc_ts_decode_bin_dispose
 * ADDRESS  : 0x0045cf68 .. 0x0045cfa8   (IDA ea 0x45cf68)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:301
 * SUMMARY  : release self->bin (raw: object[10].ref_count == offset +164) and
 *            chain up dispose.
 * ========================================================================= */
static void twc_ts_decode_bin_dispose(GObject *object)
{
    TwcTsDecodeBin *self = (TwcTsDecodeBin *)object;
    GObjectClass *parent;

    if (self->bin != NULL) {
        g_object_unref(self->bin);
        self->bin = NULL;
    }
    parent = G_OBJECT_CLASS(twc_ts_decode_bin_parent_class) /* GType 80 = G_TYPE_OBJECT */;
    parent->dispose(object);
}

/* ===========================================================================
 * FUNCTION : twc_ts_decode_bin_finalize
 * ADDRESS  : 0x0045cfa8 .. 0x0045cfd4   (IDA ea 0x45cfa8)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:320
 * SUMMARY  : chain up finalize, then prune dead TwcSys thread registrations.
 * ========================================================================= */
static void twc_ts_decode_bin_finalize(GObject *object)
{
    GObjectClass *parent = G_OBJECT_CLASS(twc_ts_decode_bin_parent_class) /* GType 80 = G_TYPE_OBJECT */;

    parent->finalize(object);
    TwcSys_RemoveDeadThreads();
}

/* ===========================================================================
 * FUNCTION : _open   (IDA open_9, TwcTsDecodeBinClass.open)
 * ADDRESS  : 0x0045cfd4 .. 0x0045d1bc   (IDA ea 0x45cfd4)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:203
 * SUMMARY  : Build the graph: configure+open the TsEsSrc ("TsEsSrc", with
 *            useTsUdpQueue forced on and TsEsSrcCallBack wired), add its bin,
 *            optionally ghost its DPI pad as "dpi_src"; then configure+open the
 *            EsDecodeBin ("EsDecodeBin" -- the full parameter forwarding list is
 *            preserved field-for-field below), add its bin and ghost its
 *            "vid_src"/"aud_src".  Always TRUE.
 * ========================================================================= */
static gboolean open_9(TwcTsDecodeBin *self)
{
    GstElement *bin = (GstElement *)gst_bin_new(self->name);
    TwcTsEsSrc *tsEsSrc;
    TwcEsDecodeBin *esDecodeBin;
    GstPad *pad;

    self->bin = bin;
    g_object_ref_sink(bin);

    /* ---- TS/ES source leg ---------------------------------------------- */
    tsEsSrc = self->tsEsSrc;
    tsEsSrc->name = "TsEsSrc";
    tsEsSrc->sfx = self->sfx;
    tsEsSrc->client_ix = self->client_ix;
    tsEsSrc->opts = self->opts;
    tsEsSrc->udpPath = self->udpPath;
    tsEsSrc->bcstInIf = self->bcstInIf;
    tsEsSrc->bcstInSrc = self->bcstInSrc;
    tsEsSrc->bcstPgm = self->bcstPgm;
    tsEsSrc->useTsUdpQueue = 1;
    tsEsSrc->dpiInPids = self->dpiInPids;
    tsEsSrc->traceFlags = self->traceFlags;
    tsEsSrc->client_cb = TsEsSrcCallBack;
    tsEsSrc->client_ptr = (unsigned char *)self;
    twc_ts_es_src_open(tsEsSrc);
    gst_bin_add(GST_BIN(bin), tsEsSrc->bin);
    if (self->dpiInPids != NULL) {
        pad = gst_ghost_pad_new("dpi_src", tsEsSrc->dpi_out_pad);
        self->dpi_out_pad = pad;
        gst_element_add_pad(bin, pad);
    }

    /* ---- ES decode leg -------------------------------------------------- */
    esDecodeBin = self->esDecodeBin;
    esDecodeBin->name = "EsDecodeBin";
    esDecodeBin->sfx = self->sfx;
    esDecodeBin->client_ix = self->client_ix;
    esDecodeBin->frame_width = self->frame_width;
    esDecodeBin->frame_height = self->frame_height;
    esDecodeBin->aspectNum = self->aspectNum;
    esDecodeBin->aspectDen = self->aspectDen;
    esDecodeBin->opts = self->opts;
    esDecodeBin->use = self->use;
    esDecodeBin->useFilmMode = self->useFilmMode;
    esDecodeBin->videoScaleOpt = self->videoScaleOpt;
    esDecodeBin->useVideoBox = self->useVideoBox;
    esDecodeBin->bcstAudio = self->bcstAudio;
    esDecodeBin->downMixOpt = self->downMixOpt;
    esDecodeBin->h264 = self->h264;
    esDecodeBin->vid_out_caps = self->vid_out_caps;
    esDecodeBin->aud_out_caps = self->aud_out_caps;
    esDecodeBin->dropVid = self->dropVid;
    esDecodeBin->dropAud = self->dropAud;
    esDecodeBin->ccQueue = self->ccQueue;
    esDecodeBin->a52MdQueue = self->a52MdQueue;
    esDecodeBin->useOverlay = self->useOverlay;
    esDecodeBin->out_queue_min_delay = self->out_queue_min_delay;   /* guint64 */
    esDecodeBin->postScaleOpt = self->postScaleOpt;
    twc_es_decode_bin_open(esDecodeBin);
    gst_bin_add(GST_BIN(bin), esDecodeBin->bin);

    pad = gst_ghost_pad_new("vid_src", esDecodeBin->vid_out_pad);
    self->vid_out_pad = pad;
    gst_element_add_pad(bin, pad);
    if (esDecodeBin->bcstAudio != 0) {
        pad = gst_ghost_pad_new("aud_src", esDecodeBin->aud_out_pad);
        self->aud_out_pad = pad;
        gst_element_add_pad(bin, pad);
    }
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : _TsEsSrcCallBack   (IDA TsEsSrcCallBack)
 * ADDRESS  : 0x0045d1bc .. 0x0045d34e   (IDA ea 0x45d1bc)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:85
 * SUMMARY  : TwcTsEsSrc event glue.  reason 0 (pad added): for the configured
 *            program, link the first accepted video/audio ES pad into the
 *            EsDecodeBin and report it (client_cb reason 0=video/1=audio with
 *            the pid); DPI pads just set dpiLinked.  reason 1 (pad removed):
 *            if it was one of the linked pids (or the DPI pad), report reason 3
 *            ("lost").
 * NOTE     : gst_pad_link's 2nd operand (the EsDecodeBin sink side) is NOT
 *            recoverable from the decompilation -- placeholder NULL kept and
 *            marked at the call sites.  The raw "Audio link failed" print sits
 *            outside its if (decompiler placement); normalized to the matching
 *            else-branch of the video variant and marked.
 * ========================================================================= */
static void TsEsSrcCallBack(unsigned char *client_ptr, TwcTsEsSrc *tses,
                            int reason, TwcTsEsSrcCbp *prms)
{
    TwcTsDecodeBin *self = (TwcTsDecodeBin *)client_ptr;
    int pid = prms->PadAdded.pid;
    GstPad *pad;
    /* [UNRECOVERED] sink-side operand of gst_pad_link(src, sink): Hex-Rays
     * emitted a 1-operand call.  Resolve from the asm at 0x45d1bc if the exact
     * EsDecodeBin input pad matters. */
    GstPad *esdb_in_pad_unrecovered = NULL;

    if (reason == TWC_TS_ES_SRC_CB_PAD_GONE) {          /* raw reason == 1 */
        if (pid == self->vidLinked || pid == self->audLinked || pid == self->dpiLinked)
            self->client_cb(self->client_ptr, 3, 0);
        return;
    }
    if (reason != TWC_TS_ES_SRC_CB_PAD_ADDED)           /* raw reason == 0 */
        return;
    if (prms->PadAdded.pgm != self->bcstPgm)
        return;

    switch (prms->PadAdded.padType) {
    case TwcDecodeBinPt_Audio:
        if (self->bcstAudio != 0 && self->audLinked == 0) {
            int wantPid = self->bcstInAudPid;
            if (wantPid == 0 || pid == wantPid) {
                pad = twc_ts_es_src_get_pad(tses, prms->PadAdded.pad, prms->PadAdded.pid);
                if (gst_pad_link(pad, esdb_in_pad_unrecovered) == GST_PAD_LINK_OK) {
                    self->client_cb(self->client_ptr, 1, pid);
                    self->audLinked = pid;
                } else {
                    /* raw places this print unconditionally after the if;
                     * [INFERRED placement] as the link-failure message. */
                    g_printerr("Audio link failed\n");
                }
            }
        }
        break;
    case TwcDecodeBinPt_Video:
        if (self->vidLinked == 0) {
            int wantPid = self->bcstInVidPid;
            if (wantPid == 0 || pid == wantPid) {
                pad = twc_ts_es_src_get_pad(tses, prms->PadAdded.pad, prms->PadAdded.pid);
                if (gst_pad_link(pad, esdb_in_pad_unrecovered) != GST_PAD_LINK_OK) {
                    g_printerr("Video link failed\n");
                } else {
                    self->client_cb(self->client_ptr, 0, pid);
                    self->vidLinked = pid;
                }
            }
        }
        break;
    case TwcDecodeBinPt_Dpi:
        self->dpiLinked = 1;
        break;
    default:
        break;
    }
}

/* ===========================================================================
 * FUNCTION : twc_ts_decode_bin_get_type
 * ADDRESS  : 0x0045d350 .. 0x0045d3d2   (IDA ea 0x45d350)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:12
 * SUMMARY  : lazy GType registration ("TwcTsDecodeBin", GstBin subclass,
 *            class 72 B, instance 200 B).
 * ========================================================================= */
GType twc_ts_decode_bin_get_type(void)
{
    if (g_atomic_pointer_get(&g_define_type_id__volatile_46372) == 0
        && g_once_init_enter(&g_define_type_id__volatile_46372) != 0) {
        GType t = g_type_register_static_simple(
                80 /* GST_TYPE_BIN */, g_intern_static_string("TwcTsDecodeBin"),
                sizeof(TwcTsDecodeBinClass), twc_ts_decode_bin_class_intern_init,
                sizeof(TwcTsDecodeBin), twc_ts_decode_bin_init,
                0);
        g_once_init_leave(&g_define_type_id__volatile_46372, t);
    }
    return g_define_type_id__volatile_46372;
}

/* ===========================================================================
 * FUNCTION : twc_ts_decode_bin_new
 * ADDRESS  : 0x0045d3d4 .. 0x0045d485   (IDA ea 0x45d3d4)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:19
 * SUMMARY  : g_object_new + allocate the two child objects (tsEsSrc at +180,
 *            esDecodeBin at +184; raw mis-types the return as TwcBarAvBin* and
 *            indexes through that struct -- offsets verified).
 * ========================================================================= */
TwcTsDecodeBin *twc_ts_decode_bin_new(void)
{
    TwcTsDecodeBin *self = g_object_new(twc_ts_decode_bin_get_type(), NULL);

    self->tsEsSrc = twc_ts_es_src_new();
    self->esDecodeBin = twc_es_decode_bin_new();
    return self;
}

/* ===========================================================================
 * FUNCTION : twc_ts_decode_bin_destroy
 * ADDRESS  : 0x0045d488 .. 0x0045d48d   (IDA ea 0x45d488)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:31
 * SUMMARY  : g_object_unref wrapper (thunk in the binary).
 * ========================================================================= */
void twc_ts_decode_bin_destroy(TwcTsDecodeBin *self)
{
    g_object_unref(self);
}

/* ===========================================================================
 * FUNCTION : twc_ts_decode_bin_install_star_pid
 * ADDRESS  : 0x0045d490 .. 0x0045d4a3   (IDA ea 0x45d490)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:39
 * SUMMARY  : forward a Star-Data PID + MPE filter list to the TsEsSrc
 *            (Star Data = proprietary TWC data carousel over the TS).
 * ========================================================================= */
void twc_ts_decode_bin_install_star_pid(TwcTsDecodeBin *self, int pid,
                                        TwcTsMpeFilter *filters, int numFilters)
{
    twc_ts_es_src_install_star_pid(self->tsEsSrc, pid, filters, numFilters);
}

/* ===========================================================================
 * FUNCTION : twc_ts_decode_bin_open
 * ADDRESS  : 0x0045d4a4 .. 0x0045d4af   (IDA ea 0x45d4a4)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:51
 * SUMMARY  : dispatch to the class `open` vfunc.
 * ========================================================================= */
gboolean twc_ts_decode_bin_open(TwcTsDecodeBin *self)
{
    return TWC_TS_DECODE_BIN_GET_CLASS(self)->open(self);
}

/* ===========================================================================
 * FUNCTION : twc_ts_decode_bin_get_stats_ptr
 * ADDRESS  : 0x0045d4b0 .. 0x0045d4b6   (IDA ea 0x45d4b0)
 * SOURCE   : ../I2jGstLib/TwcTsDecodeBin.c:59
 * SUMMARY  : STUB -- always returns the same dummy counter (&dummy0_46396);
 *            the stats indices were never implemented (enum has one member).
 * ========================================================================= */
guint32 *twc_ts_decode_bin_get_stats_ptr(TwcTsDecodeBin *self, TwcTsDecodeBinStatsIx ix)
{
    (void)self; (void)ix;
    return &dummy0_46396;
}
