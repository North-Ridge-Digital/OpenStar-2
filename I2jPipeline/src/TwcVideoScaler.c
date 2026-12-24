/* ===========================================================================
 * TwcVideoScaler.c -- "twcvideoscaler" NV12 scaler/cropper on the Intel Media
 *                     SDK VPP (GstVideoFilter) -- refined source reconstruction
 * Binary : I2JPipeline.exe build 'jr' (PE32 i386 MinGW/GCC 4.7.0, DWARF v2,
 *          base 0x400000), E:\Program Files (x86)\TWC\I2JrPipeline\I2jPipeline.exe,
 *          "Built Oct 16 2015 12:00:59"
 * CU     : ../I2jGstLib/TwcVideoScaler.c  (19 functions, 0x0047c5e4 .. 0x0047e1c7)
 *
 * JR BUILD ONLY.  This CU exists only in the Jr build; the HD build's DWARF
 * has no trace of it.  It is compiled only when I2J_BUILD_JR is set (the build
 * system selects the file -- include/I2jBuildConfig.h, I2J_HAVE_MSDK); the
 * source itself carries no #if.
 *
 * Purpose
 * -------
 * On the first frame (twc_video_scaler_vpp_init) an MSDK session is opened
 * (TwcMsdk.c), VPP in/out mfxFrameInfo are built from the negotiated
 * GstVideoInfo (NV12, 16-aligned width, 32-aligned height), the crop
 * rectangles are computed (twc_video_scaler_update_crop), system-memory
 * surface pools are created from MFXVideoVPP_QueryIOSurf, denoise / detail /
 * ProcAmp are put on the DONOTUSE list and MFXVideoVPP_Init runs.  Each frame:
 * the input frame's planes are pointed at by a free input surface, the output
 * goes to a private work buffer (wk_buf) which is copied into the output frame
 * after SyncOperation.  A CPU meter prints "twcvideoscaler CPU: %5.3f
 * ms/frame" every 30 frames when the category threshold is >= INFO.
 * See include/TwcVideoScaler.h for the element contract.
 *
 * Restored helpers (no address; inlined by GCC, DWARF DW_AT_inline 1, their
 * decl lines known): twc_video_scaler_class_init (:780),
 * twc_video_scaler_debug_cmd (:883), SysSurfPool_Init (:150),
 * SysSurfPool_GetFree (:183), PointSurfToFrame (:203),
 * SysSurfPool_GetFreeMapFrame (:214), twc_video_scaler_vpp_init (:389 -- its
 * name is also in the log calls), GetTicks (:107), TicksToUs (:119).  The
 * split of the inlined code between them is INFERRED from those signatures;
 * the statements are the raw's.
 *
 * Conventions
 * -----------
 * Raw Hex-Rays: decomp_raw/jr/TwcVideoScaler.c.  Raw "filter[1].element..."
 * member puns are the TwcVideoScaler fields at the same offsets (e.g.
 * filter[1].element.segment.position = init_done/ext, .segment.stop /
 * .segment.time = in_crop / out_crop, .segment.duration = cpu_uspf).  Logging
 * goes through SCALER_LOG which reproduces gst_debug_log with the binary's
 * literal file name / line numbers and the same level gate as
 * GST_CAT_LEVEL_LOG.  The gst_structure_set vararg tails in
 * twc_video_scaler_transform_caps were read from the disassembly
 * (0x47cc47..0x47cce3), not inferred.  Linkage: functions reached only
 * through vfunc pointers, plugin_init and update_crop (register-argument
 * local call) are static; INFERRED for the vfuncs.
 * =========================================================================== */

#include <string.h>
#include <windows.h>          /* QueryPerformanceCounter/Frequency, Sleep */
#include <glib.h>
#include <gst/gst.h>
#include <gst/video/video.h>
#include <gst/video/gstvideofilter.h>
#include "TwcMsdk.h"
#include "TwcVideoScaler.h"

/* gst_debug_log with the binary's literal file string and line; level gate
 * as GST_CAT_LEVEL_LOG (raw: _gst_debug_min compare). */
#define SCALER_LOG(lvl, obj, line, ...)                                       \
    G_STMT_START {                                                            \
        if ((lvl) <= _gst_debug_min)                                          \
            gst_debug_log(twcvideoscale_debug, (lvl),                         \
                          "../I2jGstLib/TwcVideoScaler.c", __func__, (line),  \
                          (GObject *)(obj), __VA_ARGS__);                     \
    } G_STMT_END

/* G_OBJECT_WARN_INVALID_PROPERTY_ID with the binary's G_STRLOC string. */
#define SCALER_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec, strloc)       \
    g_log(NULL, G_LOG_LEVEL_WARNING,                                          \
          "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",             \
          (strloc), "property", (guint)(prop_id), (pspec)->name,              \
          g_type_name(G_PARAM_SPEC_TYPE(pspec)),                              \
          g_type_name(G_OBJECT_TYPE(object)))

/* ---- property ids -- ../I2jGstLib/TwcVideoScaler.c:64 (anonymous enum) ---- */
enum {
    PROP_0            = 0,
    PROP_DEBUG_STR    = 1,
    PROP_CROP_LEFT    = 2,
    PROP_CROP_RIGHT   = 3,
    PROP_CROP_TOP     = 4,
    PROP_CROP_BOTTOM  = 5,
    PROP_ADD_BORDERS  = 6,
    PROP_SAFE_LEFT    = 7,
    PROP_SAFE_RIGHT   = 8,
    PROP_USE_SW       = 9
};

/* ---- SysSurfPool -- TwcVideoScaler.c:141 (struct), typedef :145 ---------- */
typedef struct _twcanon_jr_1c9118 {   /* size 8 */
    mfxFrameSurface1 **surfs;         /* +0 */
    int                n_surfs;       /* +4 */
} SysSurfPool;

/* ---- TwcVideoScalerState -- TwcVideoScaler.c:353 (enum), typedef :362 ----- */
typedef enum _twcanon_jr_1c9156 {
    TwcVideoScalerState_Idle       = 0,
    TwcVideoScalerState_Get_InBuf  = 1,
    TwcVideoScalerState_Get_OutBuf = 2,
    TwcVideoScalerState_Run        = 3,
    TwcVideoScalerState_Busy       = 4,
    TwcVideoScalerState_Sync       = 5,
    TwcVideoScalerState_           = 6
} TwcVideoScalerState;

/* TwcVideoScaler.c:364, .rdata 0x4b1fe8 (6 entries recovered from the binary). */
static const char *const TwcVideoScalerState_Names[TwcVideoScalerState_] = {
    "Idle", "Get_InBuf", "Get_OutBuf", "Run", "Busy", "Sync"
};

/* ---- TwcVideoScalerExt -- TwcVideoScaler.c:374 (size 344) --------------- */
struct TwcVideoScalerExt_s {
    TwcMsdkSession      sess;         /* +0   */
    mfxVideoParam       vppPrms;      /* +12  */
    TwcMsdkExtParams    extPrms;      /* +208 */
    SysSurfPool         in_pool;      /* +316 */
    SysSurfPool         out_pool;     /* +324 */
    guint8             *wk_buf_base;  /* +332 g_malloc'ed */
    guint8             *wk_buf;       /* +336 wk_buf_base rounded up to 256 */
    TwcVideoScalerState state;        /* +340 */
};

/* ---- file-scope data (DWARF decl lines; addresses in the Jr binary) ------- */
GST_DEBUG_CATEGORY(twcvideoscale_debug);   /* :77, 0x4de890 (external) */
static gpointer parent_class;               /* :81, 0x4de898 */
static GQuark   _colorspace_quark;          /* :83, 0x4de8a8 */
static gint64   ticksPerSec;                /* :102, 0x4de8a0 */
static gsize    g_define_type_id__volatile; /* :81, 0x4de894 */

/* Pad templates: .c:45 / .c:52, 0x495020 / 0x495060 (caps from .rdata). */
static GstStaticPadTemplate twc_video_scaler_src_template =
    GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
        GST_STATIC_CAPS("video/x-raw, format = (string) NV12, width = (int) [ 1, max ], "
                        "height = (int) [ 1, max ], framerate = (fraction) [ 0, max ]"));
static GstStaticPadTemplate twc_video_scaler_sink_template =
    GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
        GST_STATIC_CAPS("video/x-raw, format = (string) NV12, width = (int) [ 1, max ], "
                        "height = (int) [ 1, max ], framerate = (fraction) [ 0, max ]"));

/* ---- CU-local declarations ---------------------------------------------- */
static gboolean twc_video_scaler_filter_meta(GstBaseTransform *trans, GstQuery *query,
                                             GType api, const GstStructure *params);
static gboolean twc_video_scaler_set_info(GstVideoFilter *filter, GstCaps *incaps,
                                          GstVideoInfo *in_info, GstCaps *outcaps,
                                          GstVideoInfo *out_info);
static gboolean twc_video_scaler_start(GstBaseTransform *trans);
static gboolean twc_video_scaler_stop(GstBaseTransform *trans);
static void     twc_video_scaler_init(TwcVideoScaler *self);
static void     twc_video_scaler_class_intern_init(gpointer klass);
static gboolean twc_video_scaler_transform_meta(GstBaseTransform *trans, GstBuffer *outbuf,
                                                GstMeta *meta, GstBuffer *inbuf);
static GstCaps *twc_video_scaler_fixate_caps(GstBaseTransform *trans, GstPadDirection direction,
                                             GstCaps *caps, GstCaps *othercaps);
static GstCaps *twc_video_scaler_transform_caps(GstBaseTransform *trans, GstPadDirection direction,
                                                GstCaps *from, GstCaps *filter);
static void     twc_video_scaler_update_crop(TwcVideoScaler *self);
static void     twc_video_scaler_finalize(GObject *obj);
static void     twc_video_scaler_get_property(GObject *object, guint property_id,
                                              GValue *value, GParamSpec *pspec);
static void     twc_video_scaler_set_property(GObject *object, guint property_id,
                                              const GValue *value, GParamSpec *pspec);
static GstFlowReturn twc_video_scaler_transform_frame(GstVideoFilter *filter,
                                                      GstVideoFrame *in_frame,
                                                      GstVideoFrame *out_frame);
/* INFERRED external linkage: both have out-of-line copies although every
 * use in this CU is inlined. */
void TwcVideoScalerQsCrop_Init(TwcVideoScalerQsCrop *self, int x, int y, int w, int h);
void TwcVideoScalerQsCrop_Fix(TwcVideoScalerQsCrop *self, unsigned int w, unsigned int h);

/* ===========================================================================
 * FUNCTION : twc_video_scaler_filter_meta
 * ADDRESS  : 0x0047c5e4 .. 0x0047c5ea   (IDA ea 0x47c5e4)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:618
 * SUMMARY  : accept every allocation meta.
 * ========================================================================= */
static gboolean twc_video_scaler_filter_meta(GstBaseTransform *trans, GstQuery *query,
                                             GType api, const GstStructure *params)
{
    (void)trans; (void)query; (void)api; (void)params;
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_set_info
 * ADDRESS  : 0x0047c5ec .. 0x0047c619   (IDA ea 0x47c5ec)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:730
 * SUMMARY  : remember the negotiated input/output video info (112 bytes
 *            each).  No type-checked cast in the binary.
 * ========================================================================= */
static gboolean twc_video_scaler_set_info(GstVideoFilter *filter, GstCaps *incaps,
                                          GstVideoInfo *in_info, GstCaps *outcaps,
                                          GstVideoInfo *out_info)
{
    TwcVideoScaler *self = (TwcVideoScaler *)filter;

    (void)incaps; (void)outcaps;
    self->in_vi = *in_info;
    self->out_vi = *out_info;
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_start
 * ADDRESS  : 0x0047c61c .. 0x0047c622   (IDA ea 0x47c61c)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:745
 * SUMMARY  : nothing to do (the VPP is set up lazily on the first frame).
 * ========================================================================= */
static gboolean twc_video_scaler_start(GstBaseTransform *trans)
{
    (void)trans;
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_stop
 * ADDRESS  : 0x0047c624 .. 0x0047c62a   (IDA ea 0x47c624)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:755
 * SUMMARY  : nothing to do (the session is never closed).
 * ========================================================================= */
static gboolean twc_video_scaler_stop(GstBaseTransform *trans)
{
    (void)trans;
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_init
 * ADDRESS  : 0x0047c62c .. 0x0047c655   (IDA ea 0x47c62c)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:872
 * SUMMARY  : instance init: allocate the zeroed MSDK state (344 bytes) and
 *            default add-borders to TRUE.
 * ========================================================================= */
static void twc_video_scaler_init(TwcVideoScaler *self)
{
    self->ext = (TwcVideoScalerExt *)g_malloc0(sizeof(TwcVideoScalerExt));
    self->add_borders = TRUE;
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_class_init
 * ADDRESS  : none -- inlined into twc_video_scaler_class_intern_init
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:780
 * SUMMARY  : vfuncs, the nine properties, pad templates, metadata.  The
 *            binary uses plain (unchecked) class casts here.
 * ========================================================================= */
static void twc_video_scaler_class_init(TwcVideoScalerClass *klass)
{
    GObjectClass          *gobject_class   = (GObjectClass *)klass;
    GstElementClass       *element_class   = (GstElementClass *)klass;
    GstBaseTransformClass *trans_class     = (GstBaseTransformClass *)klass;
    GstVideoFilterClass   *filter_class    = (GstVideoFilterClass *)klass;

    gobject_class->set_property = twc_video_scaler_set_property;
    gobject_class->get_property = twc_video_scaler_get_property;

    g_object_class_install_property(gobject_class, PROP_DEBUG_STR,
        g_param_spec_string("debug-str", "debug-str", "debug command", "",
                            G_PARAM_WRITABLE));
    g_object_class_install_property(gobject_class, PROP_CROP_LEFT,
        g_param_spec_int("crop-left", "Crop Left", "Trim pixels from left",
                         0, 4096, 0, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_CROP_RIGHT,
        g_param_spec_int("crop-right", "Crop Right", "Trim pixels from right",
                         0, 4096, 0, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_CROP_TOP,
        g_param_spec_int("crop-top", "Crop Top", "Trim pixels from top",
                         0, 4096, 0, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_CROP_BOTTOM,
        g_param_spec_int("crop-bottom", "Crop Bottom", "Trim pixels from bottom",
                         0, 4096, 0, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_ADD_BORDERS,
        g_param_spec_boolean("add-borders", "Add Borders", "Maintain aspect ratio",
                             TRUE, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_SAFE_LEFT,
        g_param_spec_int("safe-left", "Safe Left", "Reserve pixels on left",
                         0, 4096, 0, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_SAFE_RIGHT,
        g_param_spec_int("safe-right", "Safe Right", "Reserve pixels on right",
                         0, 4096, 0, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_USE_SW,
        g_param_spec_boolean("use-software", "Use software implementaion",
                             "Use software implementaion",
                             FALSE, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

    gobject_class->finalize = twc_video_scaler_finalize;

    gst_element_class_add_pad_template(element_class,
        gst_static_pad_template_get(&twc_video_scaler_src_template));
    gst_element_class_add_pad_template(element_class,
        gst_static_pad_template_get(&twc_video_scaler_sink_template));
    gst_element_class_set_static_metadata(element_class,
        "Video format converter", "Filter/Converter/Video",
        "Converts Scales AYUV video",
        "Michael Rubinstein <mrubinstein@weather.com>");

    trans_class->transform_caps = GST_DEBUG_FUNCPTR(twc_video_scaler_transform_caps);
    trans_class->fixate_caps    = GST_DEBUG_FUNCPTR(twc_video_scaler_fixate_caps);
    trans_class->filter_meta    = GST_DEBUG_FUNCPTR(twc_video_scaler_filter_meta);
    trans_class->transform_meta = GST_DEBUG_FUNCPTR(twc_video_scaler_transform_meta);
    trans_class->start          = GST_DEBUG_FUNCPTR(twc_video_scaler_start);
    trans_class->stop           = GST_DEBUG_FUNCPTR(twc_video_scaler_stop);
    trans_class->passthrough_on_same_caps = TRUE;

    filter_class->set_info        = GST_DEBUG_FUNCPTR(twc_video_scaler_set_info);
    filter_class->transform_frame = GST_DEBUG_FUNCPTR(twc_video_scaler_transform_frame);
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_class_intern_init
 * ADDRESS  : 0x0047c658 .. 0x0047ca79   (IDA ea 0x47c658)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:81   (type boilerplate line)
 * SUMMARY  : store the parent class, then the (inlined) class_init.
 * ========================================================================= */
static void twc_video_scaler_class_intern_init(gpointer klass)
{
    parent_class = g_type_class_peek_parent(klass);
    twc_video_scaler_class_init((TwcVideoScalerClass *)klass);
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_transform_meta
 * ADDRESS  : 0x0047ca7c .. 0x0047caa5   (IDA ea 0x47ca7c)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:709
 * SUMMARY  : copy every meta except those tagged "colorspace".
 * ========================================================================= */
static gboolean twc_video_scaler_transform_meta(GstBaseTransform *trans, GstBuffer *outbuf,
                                                GstMeta *meta, GstBuffer *inbuf)
{
    (void)trans; (void)outbuf; (void)inbuf;
    return gst_meta_api_type_has_tag(meta->info->api, _colorspace_quark) == 0;
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_fixate_caps
 * ADDRESS  : 0x0047caa8 .. 0x0047cb48   (IDA ea 0x47caa8)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:584
 * SUMMARY  : fixate the intersection of othercaps and caps, or othercaps
 *            itself when the intersection is empty.  (Raw shows extra
 *            arguments to gst_caps_fixate -- decompiler artifact; raw
 *            gst_mini_object_unref == gst_caps_unref, DWARF inline :227.)
 * ========================================================================= */
static GstCaps *twc_video_scaler_fixate_caps(GstBaseTransform *trans, GstPadDirection direction,
                                             GstCaps *caps, GstCaps *othercaps)
{
    GstCaps *result;

    (void)direction;
    SCALER_LOG(GST_LEVEL_LOG, trans, 589, "fixating caps %p", othercaps);
    result = gst_caps_intersect(othercaps, caps);
    if (gst_caps_is_empty(result)) {
        gst_caps_unref(result);
        return gst_caps_fixate(othercaps);
    }
    gst_caps_unref(othercaps);
    return gst_caps_fixate(result);
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_transform_caps
 * ADDRESS  : 0x0047cb48 .. 0x0047cd7c   (IDA ea 0x47cb48)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:629
 * SUMMARY  : for each (non-duplicate) structure: open width and height to
 *            [1, G_MAXINT], open pixel-aspect-ratio (if present) to
 *            [1/G_MAXINT, G_MAXINT/1], drop colorimetry; then intersect with
 *            the filter (GST_CAPS_INTERSECT_FIRST).  The vararg tails were
 *            read from the disassembly (Hex-Rays truncated them).
 * ========================================================================= */
static GstCaps *twc_video_scaler_transform_caps(GstBaseTransform *trans, GstPadDirection direction,
                                                GstCaps *from, GstCaps *filter)
{
    GstCaps *ret;
    GstStructure *structure;
    gint i, n;

    SCALER_LOG(GST_LEVEL_LOG, trans, 639, "Transforming caps %p in direction %s",
               from, (direction == GST_PAD_SINK) ? "sink" : "src");

    gst_caps_ref(from);
    ret = gst_caps_new_empty();
    n = gst_caps_get_size(from);
    for (i = 0; i < n; i++) {
        structure = gst_caps_get_structure(from, i);
        if (i > 0 && gst_caps_is_subset_structure(ret, structure))
            continue;
        structure = gst_structure_copy(structure);
        gst_structure_set(structure,
                          "width",  GST_TYPE_INT_RANGE, 1, G_MAXINT,
                          "height", GST_TYPE_INT_RANGE, 1, G_MAXINT,
                          NULL);
        if (gst_structure_has_field(structure, "pixel-aspect-ratio"))
            gst_structure_set(structure, "pixel-aspect-ratio",
                              GST_TYPE_FRACTION_RANGE, 1, G_MAXINT, G_MAXINT, 1,
                              NULL);
        gst_structure_remove_field(structure, "colorimetry");
        gst_caps_append_structure(ret, structure);
    }
    if (filter != NULL) {
        GstCaps *tmp = gst_caps_intersect_full(filter, ret, GST_CAPS_INTERSECT_FIRST);
        gst_caps_unref(ret);
        ret = tmp;
    }
    gst_caps_unref(from);

    SCALER_LOG(GST_LEVEL_LOG, trans, 700, "returning caps: %p", ret);
    return ret;
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_update_crop
 * ADDRESS  : 0x0047cd7c .. 0x0047d09b   (IDA ea 0x47cd7c; register argument
 *            self@eax -> local (static) function)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:257
 * SUMMARY  : compute in_crop / out_crop.
 *            in : crop-* trimmed from the input (1088-line input counts as
 *                 1080 lines);
 *            out: add_borders -> largest rectangle of the input aspect
 *                 (using the output pixel-aspect-ratio) inside the output
 *                 width minus safe-left/right, centred (pillar- or
 *                 letter-boxed); otherwise the full output, or -- when a safe
 *                 area is set -- width minus the safe area, height reduced by
 *                 2/3 of it and vertically centred.
 *            Both are then clamped with TwcVideoScalerQsCrop_Fix (inlined
 *            twice, as is TwcVideoScalerQsCrop_Init) against the real
 *            frame sizes.  Integer arithmetic exactly as in the raw
 *            (signed int divisions, 16-bit stores).
 * ========================================================================= */
static void twc_video_scaler_update_crop(TwcVideoScaler *self)
{
    unsigned int width  = self->in_vi.width;
    unsigned int height = self->in_vi.height;
    int ih_full = (height == 1088) ? 1080 : (int)height;
    int iw = (int)width - (self->crop_right + self->crop_left);
    int ih = ih_full - (self->crop_top + self->crop_bottom);

    TwcVideoScalerQsCrop_Init(&self->in_crop, self->crop_left, self->crop_top, iw, ih);

    if (self->add_borders != 0) {
        int ow    = self->out_vi.width;
        int oh    = self->out_vi.height;
        int par_n = self->out_vi.par_n;
        int par_d = self->out_vi.par_d;
        int oww   = ow - (self->safe_right + self->safe_left);
        int w     = (par_d * iw * oh) / (ih * par_n);
        int x, y, h;

        if (oww >= w) {                /* pillar-box */
            x = (oww - w) / 2;
            y = 0;
            h = oh;
        } else {                       /* letter-box */
            h = par_n * ih * oww / (iw * par_d);
            y = (oh - h) / 2;
            w = oww;
            x = 0;
        }
        TwcVideoScalerQsCrop_Init(&self->out_crop, self->safe_left + x, y, w, h);
    } else {
        int safe = self->safe_left + self->safe_right;

        if (safe <= 0)
            TwcVideoScalerQsCrop_Init(&self->out_crop, 0, 0,
                                      self->out_vi.width, self->out_vi.height);
        else
            TwcVideoScalerQsCrop_Init(&self->out_crop, self->safe_left,
                                      2 * safe / 3 / 2,
                                      self->out_vi.width - safe,
                                      self->out_vi.height + 2 * safe / -3);
    }

    TwcVideoScalerQsCrop_Fix(&self->in_crop, width, height);
    TwcVideoScalerQsCrop_Fix(&self->out_crop, self->out_vi.width, self->out_vi.height);
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_finalize
 * ADDRESS  : 0x0047d09c .. 0x0047d17c   (IDA ea 0x47d09c)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:766
 * SUMMARY  : free the work buffer and the MSDK state, chain up.  (Surface
 *            pools, ext buffers and the MSDK session are not released -- as
 *            in the binary.)
 * ========================================================================= */
static void twc_video_scaler_finalize(GObject *obj)
{
    TwcVideoScaler *self = TWC_VIDEO_SCALER(obj);

    g_free(self->ext->wk_buf_base);
    g_free(self->ext);
    G_OBJECT_CLASS(parent_class)->finalize(obj);
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_get_property
 * ADDRESS  : 0x0047d17c .. 0x0047d306   (IDA ea 0x47d17c)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:984
 * SUMMARY  : property getters (debug-str is write-only and falls into the
 *            invalid-id warning).
 * ========================================================================= */
static void twc_video_scaler_get_property(GObject *object, guint property_id,
                                          GValue *value, GParamSpec *pspec)
{
    TwcVideoScaler *self = TWC_VIDEO_SCALER(object);

    switch (property_id) {
    case PROP_CROP_LEFT:   g_value_set_int(value, self->crop_left);       break;
    case PROP_CROP_RIGHT:  g_value_set_int(value, self->crop_right);      break;
    case PROP_CROP_TOP:    g_value_set_int(value, self->crop_top);        break;
    case PROP_CROP_BOTTOM: g_value_set_int(value, self->crop_bottom);     break;
    case PROP_ADD_BORDERS: g_value_set_boolean(value, self->add_borders); break;
    case PROP_SAFE_LEFT:   g_value_set_int(value, self->safe_left);       break;
    case PROP_SAFE_RIGHT:  g_value_set_int(value, self->safe_right);      break;
    case PROP_USE_SW:      g_value_set_boolean(value, self->use_sw);      break;
    default:
        SCALER_WARN_INVALID_PROPERTY_ID(object, property_id, pspec,
                                        "../I2jGstLib/TwcVideoScaler.c:1024");
        break;
    }
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_debug_cmd
 * ADDRESS  : none -- inlined into twc_video_scaler_set_property
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:883
 * SUMMARY  : "debug-str" command.  The first blank-separated word is cut
 *            off (blanks overwritten with NULs); only "dump" is known: print
 *            the MSDK acceleration, version, both crop rectangles and the
 *            VPP state.  Anything else prints "Unknown cmd".
 * NOTE     : the raw's two-branch blank scanner is written as the equivalent
 *            pair of loops (normalized; same bytes are cleared).  The
 *            argument part is not used by this command set.
 * ========================================================================= */
static void twc_video_scaler_debug_cmd(TwcVideoScaler *self, const char *cmd_)
{
    char *cmd = g_strdup(cmd_);
    char *arg = cmd;

    while (*arg != '\0' && *arg != ' ')
        arg++;
    while (*arg == ' ')
        *arg++ = '\0';

    if (strcmp(cmd, "dump") == 0) {
        TwcVideoScalerExt *ext = self->ext;
        g_printerr("Video scaler:\n"
                   "Acceleration:      %s\n"
                   "Version:           %d.%d\n"
                   "Crop In:           x=%d, y=%d, w=%d, h=%d\n"
                   "Crop Out:          x=%d, y=%d, w=%d, h=%d\n"
                   "State:             %s\n",
                   MSDKAccel_ToString(ext->sess.msdkAccel),
                   ext->sess.msdkVer.Major, ext->sess.msdkVer.Minor,
                   self->in_crop.CropX, self->in_crop.CropY,
                   self->in_crop.CropW, self->in_crop.CropH,
                   self->out_crop.CropX, self->out_crop.CropY,
                   self->out_crop.CropW, self->out_crop.CropH,
                   TwcVideoScalerState_Names[ext->state]);
    } else {
        g_printerr("Unknown cmd\n");
    }
    g_free(cmd);
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_set_property
 * ADDRESS  : 0x0047d308 .. 0x0047d681   (IDA ea 0x47d308)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:925
 * SUMMARY  : property setters.  Only "crop-bottom" recomputes the crop
 *            rectangles (under the object lock); the others take effect at
 *            the next update_crop (i.e. VPP init) -- as in the binary.
 * ========================================================================= */
static void twc_video_scaler_set_property(GObject *object, guint property_id,
                                          const GValue *value, GParamSpec *pspec)
{
    TwcVideoScaler *self = TWC_VIDEO_SCALER(object);

    switch (property_id) {
    case PROP_DEBUG_STR:
        twc_video_scaler_debug_cmd(self, g_value_get_string(value));
        break;
    case PROP_CROP_LEFT:
        self->crop_left = g_value_get_int(value);
        break;
    case PROP_CROP_RIGHT:
        self->crop_right = g_value_get_int(value);
        break;
    case PROP_CROP_TOP:
        self->crop_top = g_value_get_int(value);
        break;
    case PROP_CROP_BOTTOM:
        self->crop_bottom = g_value_get_int(value);
        GST_OBJECT_LOCK(self);
        twc_video_scaler_update_crop(self);
        GST_OBJECT_UNLOCK(self);
        break;
    case PROP_ADD_BORDERS:
        self->add_borders = g_value_get_boolean(value);
        break;
    case PROP_SAFE_LEFT:
        self->safe_left = g_value_get_int(value);
        break;
    case PROP_SAFE_RIGHT:
        self->safe_right = g_value_get_int(value);
        break;
    case PROP_USE_SW:
        self->use_sw = g_value_get_boolean(value);
        break;
    default:
        SCALER_WARN_INVALID_PROPERTY_ID(object, property_id, pspec,
                                        "../I2jGstLib/TwcVideoScaler.c:975");
        break;
    }
}

/* ===========================================================================
 * FUNCTION : plugin_init
 * ADDRESS  : 0x0047d684 .. 0x0047d770   (IDA ea 0x47d684; IDA name
 *            plugin_init_7 -- several CUs have a static plugin_init)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:1205
 * SUMMARY  : debug category "twcvideoscaler", the "colorspace" quark, and
 *            register factory "twcvideoscaler" (rank NONE).
 * ========================================================================= */
static gboolean plugin_init(GstPlugin *plugin)
{
    GST_DEBUG_CATEGORY_INIT(twcvideoscale_debug, "twcvideoscaler", 0, "Video Scaler");
    _colorspace_quark = g_quark_from_static_string("colorspace");
    return gst_element_register(plugin, "twcvideoscaler", GST_RANK_NONE,
                                TWC_TYPE_VIDEO_SCALER);
}

/* ===========================================================================
 * FUNCTION : SysSurfPool_Init
 * ADDRESS  : none -- inlined into twc_video_scaler_transform_frame (via
 *            twc_video_scaler_vpp_init)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:150
 * SUMMARY  : n_surfs zeroed system-memory surfaces with Info = *fi and
 *            Data.Pitch = width rounded up to 32.  Plane pointers are set per
 *            frame (PointSurfToFrame / the work buffer).
 * ========================================================================= */
static void SysSurfPool_Init(SysSurfPool *self, mfxFrameInfo *fi, int n_surfs)
{
    mfxU16 pitch = (mfxU16)(32 * ((fi->Width + 31) >> 5));
    int i;

    self->surfs = (mfxFrameSurface1 **)g_malloc(sizeof(mfxFrameSurface1 *) * n_surfs);
    self->n_surfs = n_surfs;
    for (i = 0; i < n_surfs; i++) {
        mfxFrameSurface1 *surf = (mfxFrameSurface1 *)g_malloc0(sizeof(mfxFrameSurface1));
        self->surfs[i] = surf;
        surf->Info = *fi;
        surf->Data.Pitch = pitch;
    }
}

/* ===========================================================================
 * FUNCTION : SysSurfPool_GetFree
 * ADDRESS  : none -- inlined into twc_video_scaler_transform_frame
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:183
 * SUMMARY  : first surface with Data.Locked == 0; polls with Sleep(1) until
 *            one is free (no timeout).
 * ========================================================================= */
static mfxFrameSurface1 *SysSurfPool_GetFree(SysSurfPool *self)
{
    int i;

    for (;;) {
        for (i = 0; i < self->n_surfs; i++) {
            if (self->surfs[i]->Data.Locked == 0)
                return self->surfs[i];
        }
        Sleep(1);
    }
}

/* ===========================================================================
 * FUNCTION : PointSurfToFrame
 * ADDRESS  : none -- inlined into twc_video_scaler_transform_frame
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:203
 * SUMMARY  : point the surface's Pitch/Y/UV/V at the mapped GstVideoFrame
 *            (component 0/1/2 data = data[plane[c]] + poffset[c]).
 * ========================================================================= */
static void PointSurfToFrame(mfxFrameSurface1 *surf, GstVideoFrame *frame)
{
    surf->Data.Pitch = (mfxU16)GST_VIDEO_FRAME_COMP_STRIDE(frame, 0);
    surf->Data.Y  = (mfxU8 *)GST_VIDEO_FRAME_COMP_DATA(frame, 0);
    surf->Data.UV = (mfxU8 *)GST_VIDEO_FRAME_COMP_DATA(frame, 1);
    surf->Data.V  = (mfxU8 *)GST_VIDEO_FRAME_COMP_DATA(frame, 2);
}

/* ===========================================================================
 * FUNCTION : SysSurfPool_GetFreeMapFrame
 * ADDRESS  : none -- inlined into twc_video_scaler_transform_frame
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:214
 * SUMMARY  : GetFree + PointSurfToFrame.
 * ========================================================================= */
static mfxFrameSurface1 *SysSurfPool_GetFreeMapFrame(SysSurfPool *self, GstVideoFrame *frame)
{
    mfxFrameSurface1 *surf = SysSurfPool_GetFree(self);

    PointSurfToFrame(surf, frame);
    return surf;
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_vpp_init
 * ADDRESS  : none -- inlined into twc_video_scaler_transform_frame
 *            (0x47d770.. first block; the function name survives in its
 *            gst_debug_log calls)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:389
 * SUMMARY  : open the MSDK session ("Session start failed"), describe VPP
 *            in/out as NV12 4:2:0 progressive frames of the negotiated
 *            sizes / rates / pixel aspect (Width 16-aligned, Height
 *            32-aligned), allocate the 256-aligned work buffer (3/2 * W * H +
 *            256), compute the crops, size the surface pools from
 *            MFXVideoVPP_QueryIOSurf (NumFrameSuggested of request[0]/[1]),
 *            system-memory IO pattern, DONOTUSE denoise ('DNIS'), detail
 *            ('DET ') and ProcAmp ('PAMP'), MFXVideoVPP_Init ("VPP_Init failed
 *            with %d").
 * ========================================================================= */
static gboolean twc_video_scaler_vpp_init(TwcVideoScaler *self)
{
    TwcVideoScalerExt   *ext = self->ext;
    mfxFrameInfo        *in  = &ext->vppPrms.vpp.In;
    mfxFrameInfo        *out = &ext->vppPrms.vpp.Out;
    mfxFrameAllocRequest request[2];
    mfxStatus            sts;

    if (!TwcMsdkSession_Start(&ext->sess, self->use_sw)) {
        SCALER_LOG(GST_LEVEL_ERROR, NULL, 400, "Session start failed");
        return FALSE;
    }

    in->FourCC        = MFX_FOURCC_NV12;
    in->ChromaFormat  = MFX_CHROMAFORMAT_YUV420;
    in->CropX         = 0;
    in->CropY         = 0;
    in->CropW         = (mfxU16)self->in_vi.width;
    in->CropH         = (mfxU16)self->in_vi.height;
    in->PicStruct     = MFX_PICSTRUCT_PROGRESSIVE;
    in->FrameRateExtN = self->in_vi.fps_n;
    in->FrameRateExtD = self->in_vi.fps_d;
    in->Width         = (mfxU16)((self->in_vi.width + 15) & 0xFFF0);
    in->Height        = (mfxU16)((self->in_vi.height + 31) & 0xFFE0);
    in->AspectRatioW  = (mfxU16)self->in_vi.par_n;
    in->AspectRatioH  = (mfxU16)self->in_vi.par_d;

    out->FourCC        = MFX_FOURCC_NV12;
    out->ChromaFormat  = MFX_CHROMAFORMAT_YUV420;
    out->CropX         = 0;
    out->CropY         = 0;
    out->CropW         = (mfxU16)self->out_vi.width;
    out->CropH         = (mfxU16)self->out_vi.height;
    out->PicStruct     = MFX_PICSTRUCT_PROGRESSIVE;
    out->FrameRateExtN = self->out_vi.fps_n;
    out->FrameRateExtD = self->out_vi.fps_d;
    out->Width         = (mfxU16)((self->out_vi.width + 15) & 0xFFF0);
    out->Height        = (mfxU16)((self->out_vi.height + 31) & 0xFFE0);
    out->AspectRatioW  = (mfxU16)self->out_vi.par_n;
    out->AspectRatioH  = (mfxU16)self->out_vi.par_d;

    ext->wk_buf_base = (guint8 *)g_malloc(((3 * out->Height * out->Width) >> 1) + 256);
    ext->wk_buf = (guint8 *)((((guintptr)ext->wk_buf_base + 255) >> 8) << 8);

    twc_video_scaler_update_crop(self);

    memset(request, 0, sizeof(request));
    TwcMSDKApi_MFXVideoVPP_QueryIOSurf(ext->sess.session, &ext->vppPrms, request);
    SysSurfPool_Init(&ext->in_pool,  in,  request[0].NumFrameSuggested);
    SysSurfPool_Init(&ext->out_pool, out, request[1].NumFrameSuggested);

    ext->vppPrms.IOPattern = MFX_IOPATTERN_IN_SYSTEM_MEMORY | MFX_IOPATTERN_OUT_SYSTEM_MEMORY;
    TwcMsdkExtParams_Init(&ext->extPrms);
    TwcMsdkExtParams_DoNotUse(&ext->extPrms, MFX_EXTBUFF_VPP_DENOISE);   /* 0x53494E44 */
    TwcMsdkExtParams_DoNotUse(&ext->extPrms, MFX_EXTBUFF_VPP_DETAIL);    /* 0x20544544 */
    TwcMsdkExtParams_DoNotUse(&ext->extPrms, MFX_EXTBUFF_VPP_PROCAMP);   /* 0x504D4150 */
    TwcMsdkExtParams_Finish(&ext->extPrms);
    ext->vppPrms.ExtParam = ext->extPrms.ext_bufs;
    ext->vppPrms.NumExtParam = (mfxU16)ext->extPrms.n_bufs;

    sts = TwcMSDKApi_MFXVideoVPP_Init(ext->sess.session, &ext->vppPrms);
    if (sts != MFX_ERR_NONE) {
        SCALER_LOG(GST_LEVEL_ERROR, NULL, 552, "VPP_Init failed with %d", sts);
        return FALSE;
    }
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : GetTicks
 * ADDRESS  : none -- inlined into twc_video_scaler_transform_frame
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:107
 * SUMMARY  : QueryPerformanceCounter as a 64-bit tick count.
 * ========================================================================= */
static gint64 GetTicks(void)
{
    LARGE_INTEGER t;

    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

/* ===========================================================================
 * FUNCTION : TicksToUs
 * ADDRESS  : none -- inlined into twc_video_scaler_transform_frame
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:119
 * SUMMARY  : ticks -> microseconds; the counter frequency is queried once
 *            into the file-static ticksPerSec.
 * ========================================================================= */
static gint64 TicksToUs(gint64 ticks)
{
    if (ticksPerSec == 0)
        QueryPerformanceFrequency((LARGE_INTEGER *)&ticksPerSec);
    return 1000000 * ticks / ticksPerSec;
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_transform_frame
 * ADDRESS  : 0x0047d770 .. 0x0047e03c   (IDA ea 0x47d770)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:1067
 * SUMMARY  : lazy VPP init (GST_FLOW_ERROR on failure); take a free input
 *            surface pointing at in_frame and a free output surface pointing
 *            at the work buffer; copy the crop rectangles under the object
 *            lock; RunFrameVPPAsync (retried with Sleep(1) while
 *            MFX_WRN_DEVICE_BUSY; "RunFrame returned %d" on error),
 *            SyncOperation with 60 s timeout ("Sync returned %d"), copy the
 *            work buffer to out_frame->data[0] (info.size bytes), CPU meter.
 *            ext->state tracks the step for "debug-str dump".  Returns
 *            GST_FLOW_OK even when VPP / sync failed (binary behaviour).
 *            No type-checked cast in the binary.
 * ========================================================================= */
static GstFlowReturn twc_video_scaler_transform_frame(GstVideoFilter *filter,
                                                      GstVideoFrame *in_frame,
                                                      GstVideoFrame *out_frame)
{
    TwcVideoScaler    *self = (TwcVideoScaler *)filter;
    TwcVideoScalerExt *ext;
    mfxFrameSurface1  *in_surf;
    mfxFrameSurface1  *out_surf;
    mfxSyncPoint       syncp;
    mfxStatus          sts;
    gint64             t0;
    gint64             us;

    if (self->init_done == 0) {
        if (!twc_video_scaler_vpp_init(self))
            return GST_FLOW_ERROR;
        self->init_done = TRUE;
    }

    t0 = GetTicks();

    ext = self->ext;
    ext->state = TwcVideoScalerState_Get_InBuf;
    in_surf = SysSurfPool_GetFreeMapFrame(&ext->in_pool, in_frame);
    ext->state = TwcVideoScalerState_Get_OutBuf;
    out_surf = SysSurfPool_GetFreeMapFrame(&ext->out_pool, out_frame);

    GST_OBJECT_LOCK(self);
    in_surf->Info.CropX  = self->in_crop.CropX;
    in_surf->Info.CropY  = self->in_crop.CropY;
    in_surf->Info.CropW  = self->in_crop.CropW;
    in_surf->Info.CropH  = self->in_crop.CropH;
    out_surf->Info.CropX = self->out_crop.CropX;
    out_surf->Info.CropY = self->out_crop.CropY;
    out_surf->Info.CropW = self->out_crop.CropW;
    out_surf->Info.CropH = self->out_crop.CropH;
    GST_OBJECT_UNLOCK(self);

    /* the VPP writes into the private work buffer, not into out_frame */
    ext = self->ext;
    out_surf->Data.Y  = ext->wk_buf;
    out_surf->Data.UV = ext->wk_buf + out_surf->Info.Height * out_surf->Info.Width;
    out_surf->Data.V  = out_surf->Data.UV + 1;

    ext->state = TwcVideoScalerState_Run;
    for (;;) {
        sts = TwcMSDKApi_MFXVideoVPP_RunFrameVPPAsync(ext->sess.session, in_surf, out_surf,
                                                      NULL, &syncp);
        if (sts != MFX_WRN_DEVICE_BUSY)
            break;
        self->ext->state = TwcVideoScalerState_Busy;
        Sleep(1);
        ext = self->ext;
    }
    if (sts != MFX_ERR_NONE)
        SCALER_LOG(GST_LEVEL_WARNING, NULL, 1149, "RunFrame returned %d", sts);

    ext = self->ext;
    ext->state = TwcVideoScalerState_Sync;
    sts = TwcMSDKApi_MFXVideoCORE_SyncOperation(ext->sess.session, syncp, 60000);
    if (sts != MFX_ERR_NONE)
        SCALER_LOG(GST_LEVEL_WARNING, NULL, 1157, "Sync returned %d", sts);
    self->ext->state = TwcVideoScalerState_Idle;

    memcpy(out_frame->data[0], out_surf->Data.Y, out_frame->info.size);

    /* CPU meter */
    us = TicksToUs(GetTicks() - t0);
    self->cpu_uspf += us;
    self->cpu_last_frame = (gint)us;
    if (++self->cpu_log_cnt >= 30) {
        if (twcvideoscale_debug->threshold > GST_LEVEL_FIXME)
            g_printerr("twcvideoscaler CPU: %5.3f ms/frame\n",
                       (double)(self->cpu_uspf - self->cpu_last) / 30.0 / 1000.0);
        self->cpu_last = self->cpu_uspf;
        self->cpu_log_cnt = 0;
    }
    return GST_FLOW_OK;
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_get_type
 * ADDRESS  : 0x0047e03c .. 0x0047e0c5   (IDA ea 0x47e03c; also inlined into
 *            finalize / get_property / set_property / plugin_init)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:81
 * SUMMARY  : register "TwcVideoScaler" (parent GstVideoFilter; i386 class
 *            size 444, instance size 944).
 * ========================================================================= */
GType twc_video_scaler_get_type(void)
{
    if (g_once_init_enter(&g_define_type_id__volatile)) {
        GType type = g_type_register_static_simple(
            gst_video_filter_get_type(),
            g_intern_static_string("TwcVideoScaler"),
            sizeof(TwcVideoScalerClass),
            (GClassInitFunc)twc_video_scaler_class_intern_init,
            sizeof(TwcVideoScaler),
            (GInstanceInitFunc)twc_video_scaler_init,
            (GTypeFlags)0);
        g_once_init_leave(&g_define_type_id__volatile, type);
    }
    return g_define_type_id__volatile;
}

/* ===========================================================================
 * FUNCTION : TwcVideoScalerQsCrop_Init
 * ADDRESS  : 0x0047e0c8 .. 0x0047e0ec   (IDA ea 0x47e0c8; also inlined)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:230
 * SUMMARY  : set the rectangle (16-bit truncation of each value).
 * ========================================================================= */
void TwcVideoScalerQsCrop_Init(TwcVideoScalerQsCrop *self, int x, int y, int w, int h)
{
    self->CropX = (guint16)x;
    self->CropY = (guint16)y;
    self->CropW = (guint16)w;
    self->CropH = (guint16)h;
}

/* ===========================================================================
 * FUNCTION : TwcVideoScalerQsCrop_Fix
 * ADDRESS  : 0x0047e0ec .. 0x0047e159   (IDA ea 0x47e0ec; also inlined)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:241
 * SUMMARY  : clamp W/H to the frame size, make H and Y even, then pull X / Y
 *            back so the rectangle ends inside the frame.
 * ========================================================================= */
void TwcVideoScalerQsCrop_Fix(TwcVideoScalerQsCrop *self, unsigned int w, unsigned int h)
{
    guint16 cropH;

    if (self->CropW > w)
        self->CropW = (guint16)w;
    cropH = self->CropH;
    if (cropH > h)
        cropH = (guint16)h;
    self->CropH = cropH & 0xFFFE;
    self->CropY = self->CropY & 0xFFFE;
    if (w < (unsigned int)self->CropX + self->CropW)
        self->CropX = (guint16)(w - self->CropW);
    if (h < (unsigned int)self->CropH + self->CropY)
        self->CropY = (guint16)(h - self->CropH);
}

/* ===========================================================================
 * FUNCTION : twc_video_scaler_install
 * ADDRESS  : 0x0047e15c .. 0x0047e1c7   (IDA ea 0x47e15c)
 * SOURCE   : ../I2jGstLib/TwcVideoScaler.c:1219
 * SUMMARY  : register the static plugin "twc_video_scaler" (GStreamer 1.0).
 * ========================================================================= */
void twc_video_scaler_install(void)
{
    if (!gst_plugin_register_static(1, 0, "twc_video_scaler", "Video Scaler",
                                    plugin_init, "0.0.1", "LGPL", "Twc",
                                    "http://weather.com/", "origin"))
        g_printerr("Failed to install twc_video_scaler\n");
}
