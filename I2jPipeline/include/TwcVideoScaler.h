/* ===========================================================================
 * TwcVideoScaler.h -- RECONSTRUCTED HEADER (DWARF of I2JPipeline.exe build
 *                     'jr'; original header ../I2jGstLib/TwcVideoScaler.h).
 *
 * JR BUILD ONLY.  ../I2jGstLib/TwcVideoScaler.c exists only in the Jr build
 * ("Built Oct 16 2015 12:00:59"); the build system compiles it only when
 * I2J_BUILD_JR is set (include/I2jBuildConfig.h: I2J_HAVE_MSDK).  Nothing in
 * this header is conditional on that switch.
 *
 * Purpose in the pipeline
 * -----------------------
 * "twcvideoscaler" element (GstVideoFilter): NV12 -> NV12 scaler/cropper run
 * on the Intel Media SDK VPP (TwcMSDKApi.dll).  The input is cropped by the
 * crop-* properties (and 1088-line input is treated as 1080 lines); the output
 * either keeps the aspect ratio with borders ("add-borders", default TRUE) or
 * fills the output minus the safe-left/safe-right reservation.  VPP denoise,
 * detail and ProcAmp are explicitly disabled (DONOTUSE ext buffer).
 *
 * GStreamer contract (element inventory)
 * --------------------------------------
 * Factory "twcvideoscaler" (rank NONE); static plugin "twc_video_scaler",
 * "Video Scaler", 0.0.1/LGPL/"Twc"/"http://weather.com/"/"origin"
 * (twc_video_scaler_install; TwcGstPlugIns_Install bit TwcGstPlugIn_VideoScale
 * 0x100000).  Metadata "Video format converter" / "Filter/Converter/Video" /
 * "Converts Scales AYUV video" [sic] / "Michael Rubinstein
 * <mrubinstein@weather.com>".  Debug category "twcvideoscaler" ("Video Scaler").
 * Pads (src and sink identical): "video/x-raw, format = (string) NV12, width =
 * (int) [ 1, max ], height = (int) [ 1, max ], framerate = (fraction) [ 0, max ]".
 * Properties (flags 227 = READWRITE|STATIC_STRINGS unless noted):
 *   1 "debug-str"    string, default "", flags 2 (WRITABLE): "dump"
 *   2 "crop-left"    int 0..4096, default 0     3 "crop-right"  int 0..4096, 0
 *   4 "crop-top"     int 0..4096, default 0     5 "crop-bottom" int 0..4096, 0
 *   6 "add-borders"  boolean, default TRUE ("Maintain aspect ratio")
 *   7 "safe-left"    int 0..4096, default 0     8 "safe-right"  int 0..4096, 0
 *   9 "use-software" boolean, default FALSE
 * VFuncs: GObjectClass set_property/get_property/finalize;
 *   GstBaseTransformClass transform_caps (+256), fixate_caps (+260),
 *   filter_meta (+280), start (+296), stop (+300), transform_meta (+320),
 *   passthrough_on_same_caps = TRUE (+248);
 *   GstVideoFilterClass set_info (+416), transform_frame (+420).
 *
 * Traceability: include_raw/jr/types_twc.h / types_enums.h, .ida/jr/
 * dwarf_types.json.  TwcVideoScalerExt, SysSurfPool and TwcVideoScalerState
 * are declared in TwcVideoScaler.c and live in the .c file.  The Jr-only types
 * are NOT in include/TwcDwarfTypes.h (generated from the HD build); guards
 * follow its TWCTYPE_/TWCTAG_ convention, anonymous tags are spelled
 * _twcanon_jr_<hex>.
 * =========================================================================== */
#ifndef TWCVIDEOSCALER_H_INCLUDED
#define TWCVIDEOSCALER_H_INCLUDED

#include <glib.h>
#include <gst/gst.h>
#include <gst/video/video.h>
#include <gst/video/gstvideofilter.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ../I2jGstLib/TwcVideoScaler.h:18 / :19 / :22 */
typedef struct _TwcVideoScaler      TwcVideoScaler;
typedef struct _TwcVideoScalerClass TwcVideoScalerClass;
typedef struct TwcVideoScalerExt_s  TwcVideoScalerExt;  /* body TwcVideoScaler.c:374 */

/* ---- TwcVideoScalerQsCrop -- TwcVideoScaler.h:27 (struct), typedef :33 ----
 * Crop rectangle in mfxFrameInfo CropX/CropY/CropW/CropH order. */
#ifndef TWCTAG__twcanon_jr_1c8c7c_DEFINED
#define TWCTAG__twcanon_jr_1c8c7c_DEFINED
struct _twcanon_jr_1c8c7c {        /* ../I2jGstLib/TwcVideoScaler.h:27, size 8 */
    guint16 CropX;                 /* +0 */
    guint16 CropY;                 /* +2 */
    guint16 CropW;                 /* +4 */
    guint16 CropH;                 /* +6 */
};
#endif
#ifndef TWCTYPE_TwcVideoScalerQsCrop_DEFINED
#define TWCTYPE_TwcVideoScalerQsCrop_DEFINED
typedef struct _twcanon_jr_1c8c7c TwcVideoScalerQsCrop;  /* ../I2jGstLib/TwcVideoScaler.h:33 */
#endif

/* ---- TwcVideoScaler -- ../I2jGstLib/TwcVideoScaler.h:44 (size 944) ------- */
#ifndef TWCTAG__TwcVideoScaler_DEFINED
#define TWCTAG__TwcVideoScaler_DEFINED
struct _TwcVideoScaler {
    GstVideoFilter       element;        /* +0   */
    int                  crop_left;      /* +640 */
    int                  crop_right;     /* +644 */
    int                  crop_top;       /* +648 */
    int                  crop_bottom;    /* +652 */
    gboolean             add_borders;    /* +656 */
    int                  safe_left;      /* +660 */
    int                  safe_right;     /* +664 */
    gboolean             use_sw;         /* +668 */
    GstVideoInfo         in_vi;          /* +672 (set_info) */
    GstVideoInfo         out_vi;         /* +784 (set_info) */
    TwcVideoScalerQsCrop in_crop;        /* +896 */
    TwcVideoScalerQsCrop out_crop;       /* +904 */
    gboolean             init_done;      /* +912 VPP initialised */
    TwcVideoScalerExt   *ext;            /* +916 MSDK state */
    gint64               cpu_uspf;       /* +920 accumulated us */
    gint64               cpu_last;       /* +928 cpu_uspf at the last report */
    gint                 cpu_log_cnt;    /* +936 */
    gint                 cpu_last_frame; /* +940 us of the last frame */
};
#endif

/* ---- TwcVideoScalerClass -- ../I2jGstLib/TwcVideoScaler.h:78 (size 444) -- */
#ifndef TWCTAG__TwcVideoScalerClass_DEFINED
#define TWCTAG__TwcVideoScalerClass_DEFINED
struct _TwcVideoScalerClass {
    GstVideoFilterClass parent_class;    /* +0 */
};
#endif

/* GObject boilerplate (INFERRED names; the CU only inlines the get_type body). */
#define TWC_TYPE_VIDEO_SCALER         (twc_video_scaler_get_type())
#define TWC_VIDEO_SCALER(obj)         (G_TYPE_CHECK_INSTANCE_CAST((obj), TWC_TYPE_VIDEO_SCALER, TwcVideoScaler))
#define TWC_VIDEO_SCALER_CLASS(klass) (G_TYPE_CHECK_CLASS_CAST((klass), TWC_TYPE_VIDEO_SCALER, TwcVideoScalerClass))
#define TWC_IS_VIDEO_SCALER(obj)      (G_TYPE_CHECK_INSTANCE_TYPE((obj), TWC_TYPE_VIDEO_SCALER))

/* GType (def ../I2jGstLib/TwcVideoScaler.c:81, ea 0x47e03c). */
GType twc_video_scaler_get_type(void);
/* Register the static plugin "twc_video_scaler" (def TwcVideoScaler.c:1219,
 * ea 0x47e15c). */
void twc_video_scaler_install(void);

#ifdef __cplusplus
}
#endif
#endif /* TWCVIDEOSCALER_H_INCLUDED */
