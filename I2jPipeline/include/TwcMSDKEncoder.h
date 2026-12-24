/* ===========================================================================
 * TwcMSDKEncoder.h -- RECONSTRUCTED HEADER (DWARF of I2JPipeline.exe build
 *                     'jr'; original header ../I2jGstLib/TwcMSDKEncoder.h).
 *
 * JR BUILD ONLY.  ../I2jGstLib/TwcMSDKEncoder.c exists only in the Jr build
 * ("Built Oct 16 2015 12:00:59"); the build system compiles it only when
 * I2J_BUILD_JR is set (include/I2jBuildConfig.h: I2J_HAVE_MSDK).  Nothing in
 * this header is conditional on that switch.  I2J_V615 (6.15.1, jr615
 * build; include/I2jBuildConfig.h) adds TwcMSDKEnc.time_code_error.
 *
 * Purpose in the pipeline
 * -----------------------
 * "TwcMSDKEnc" GStreamer element: a GstVideoEncoder subclass that encodes
 * NV12 (or planar 4:2:0, converted to NV12 in system memory) to **MPEG-2
 * video** elementary stream with the Intel Media SDK ("QuickSync") through
 * TwcMSDKApi.dll.  Despite the generic name it is configured for
 * MFX_CODEC_MPEG2 / main profile and its output caps are "video/mpeg,
 * mpegversion=2" (src/TwcMSDKEncoder.c twc_msdk_enc_set_format).  The encoder
 * output manager uses it as the QuickSync video encoder "enc_vid_enc_%d"
 * (include/TwcEncoderOutMgr.h, option encoutopt 1-QS / 2-SW = "use-software").
 *
 * GStreamer contract (element inventory)
 * --------------------------------------
 * Factory "TwcMSDKEnc" (rank NONE); static plugin "TwcMSDKEnc", "Encodes video
 * wth Intel media SDK" [sic], 0.0.1/LGPL/"Twc"/"http://weather.com/"/"origin"
 * (twc_msdkenc_install).  Metadata "GStreamer wrapper around Intel Media SDK
 * Encoding Engine" / "Codec/Encoder/Video" / "Encodes video using media SDK" /
 * "Michael Rubinstein <mrubinstein@weather.com>".  Debug category
 * "TwcMSDKEnc" ("Generates compressed video bitstreams").
 * Interfaces: GstTagSetter, GstPreset.
 * Pads: sink "video/x-raw, format = (string) { NV12 }, width = (int) [ 1, max ],
 *       height = (int) [ 1, max ], framerate = (fraction) [ 0, max ]";
 *       src  "video/mpeg, mpegversion = (int) {2, 4},systemstream = (boolean) false".
 * Properties (flags 227 = READWRITE|STATIC_STRINGS unless noted):
 *   1 "gop-size"       int 1..300, default 15
 *   2 "max-bframes"    int 0..300, default 2
 *   3 "target-bitrate" int 0..G_MAXINT bits/s, default 12000000 (stored /1000)
 *   4 "use-software"   boolean, default FALSE
 *   5 "user-data-opt"  int 0..G_MAXINT, default 0 (TwcMSDKEncUserDataOpt bits)
 *   6 "dar"            enum "TwcMSDKEncoderDar", default 0 (auto)
 *   7 "debug-str"      string, default "", flags 2 (WRITABLE): "dump", "trace <hex>"
 *
 * Traceability: include_raw/jr/types_twc.h / types_enums.h, .ida/jr/
 * dwarf_types.json.  Types declared in TwcMSDKEncoder.c (MSDKRes_s,
 * GstFrameInfo_s, TwcMSDKEncUserData, sBuffer, sFrame) live in the .c file.
 * The Jr-only types are NOT in include/TwcDwarfTypes.h (generated from the HD
 * build); guards follow its TWCTYPE_/TWCTAG_ convention, anonymous tags are
 * spelled _twcanon_jr_<hex>.
 * =========================================================================== */
#ifndef TWCMSDKENCODER_H_INCLUDED
#define TWCMSDKENCODER_H_INCLUDED

#include <glib.h>
#include <gst/gst.h>
#include <gst/video/video.h>
#include <gst/video/gstvideoencoder.h>
#include "TwcMsdk.h"          /* MSDKAccel, TwcMsdkSession, mfx types */
#include "I2jBuildConfig.h"   /* I2J_V615 */

#ifdef __cplusplus
extern "C" {
#endif

/* ../I2jGstLib/TwcMSDKEncoder.h:20 / :21 */
typedef struct _TwcMSDKEnc      TwcMSDKEnc;
typedef struct _TwcMSDKEncClass TwcMSDKEncClass;

/* ---- msdk_image_t -- TwcMSDKEncoder.h:22 (struct), typedef :26 ------------
 * Plane pointers / strides of one mapped input frame (filled by the inlined
 * twc_msdk_enc_buffer_to_image, consumed by ConvertToNV12). */
#ifndef TWCTAG__twcanon_jr_1bbe36_DEFINED
#define TWCTAG__twcanon_jr_1bbe36_DEFINED
struct _twcanon_jr_1bbe36 {        /* ../I2jGstLib/TwcMSDKEncoder.h:22, size 24 */
    unsigned char *planes[3];      /* +0  */
    unsigned int   stride[3];      /* +12 */
};
#endif
#ifndef TWCTYPE_msdk_image_t_DEFINED
#define TWCTYPE_msdk_image_t_DEFINED
typedef struct _twcanon_jr_1bbe36 msdk_image_t;   /* ../I2jGstLib/TwcMSDKEncoder.h:26 */
#endif

/* ---- video format bits (TwcMSDKEnc.vid_fmt) -- TwcMSDKEncoder.h:29 -------- */
#ifndef TWCTAG__twcanon_jr_1bbe9b_DEFINED
#define TWCTAG__twcanon_jr_1bbe9b_DEFINED
enum _twcanon_jr_1bbe9b {          /* ../I2jGstLib/TwcMSDKEncoder.h:29 */
    TwcMSDKEncVidFmt_SD    = 1,    /* width 720 (or 704) */
    TwcMSDKEncVidFmt_HD    = 2,    /* width 1920 (and the fallback) */
    TwcMSDKEncVidFmt_SD704 = 4,    /* width 704 (set together with _SD) */
    TwcMSDKEncVidFmt_      = 5
};
#endif

/* ---- "user-data-opt" bits -- TwcMSDKEncoder.h:38 -------------------------- */
#ifndef TWCTAG__twcanon_jr_1bbefd_DEFINED
#define TWCTAG__twcanon_jr_1bbefd_DEFINED
enum _twcanon_jr_1bbefd {          /* ../I2jGstLib/TwcMSDKEncoder.h:38 */
    TwcMSDKEncUserDataOpt_708CC   = 1,  /* SCTE-21 (ATSC A/53 "GA94") CC placeholder */
    TwcMSDKEncUserDataOpt_SD608CC = 2,  /* SCTE-20 CC placeholder, SD */
    TwcMSDKEncUserDataOpt_HD608CC = 4,  /* SCTE-20 CC placeholder, HD */
    TwcMSDKEncUserDataOpt_        = 5
};
#endif

/* MSDK resources of one encoder; body in TwcMSDKEncoder.c:176 (size 624). */
typedef struct MSDKRes_s MSDKRes_t;   /* ../I2jGstLib/TwcMSDKEncoder.h:46 */

/* ---- TwcMSDKEnc -- ../I2jGstLib/TwcMSDKEncoder.h:47 (size 584; 6.15.1: 592) */
#ifndef TWCTAG__TwcMSDKEnc_DEFINED
#define TWCTAG__TwcMSDKEnc_DEFINED
struct _TwcMSDKEnc {
    GstVideoEncoder      base_video_encoder;  /* +0   */
    GMutex               encoder_lock;        /* +504 */
    MSDKRes_t           *sdk;                 /* +512 */
    int                  gop_size;            /* +516 "gop-size" */
    int                  max_bframes;         /* +520 "max-bframes" */
    int                  rc_target_bitrate;   /* +524 "target-bitrate" / 1000 (kbps) */
    int                  user_data_opt;       /* +528 "user-data-opt" */
    gboolean             use_sw;              /* +532 "use-software" */
    int                  dar;                 /* +536 "dar" (TwcMSDKEncoderDar) */
    gboolean             inited;              /* +540 set_format done */
    msdk_image_t         image;               /* +544 (not referenced by the code) */
    int                  vid_fmt;             /* +568 TwcMSDKEncVidFmt bits */
    int                  n_frames;            /* +572 */
    int                  trace_flags;         /* +576 debug-str "trace %x" */
#if I2J_V615
    /* 6.15.1 (DWARF jr615 _TwcMSDKEnc, TwcMSDKEncoder.h:47, size 592; the
     * class struct moves :76 -> :77, so this is the one added header line).
     * Set (never cleared) by twc_msdk_enc_adjustAU when the MSDK writes a
     * GOP time_code with drop_frame_flag set; from then on every GOP
     * time_code is rewritten (FlushOldestOutput 0x47aee4, movl $1,0x244). */
    gboolean             time_code_error;     /* +580 */
    GstVideoCodecState  *input_state;         /* +584 */
#else
    GstVideoCodecState  *input_state;         /* +580 */
#endif
};
#endif

/* ---- TwcMSDKEncClass -- ../I2jGstLib/TwcMSDKEncoder.h:76 (6.15.1 :77) (size 388) */
#ifndef TWCTAG__TwcMSDKEncClass_DEFINED
#define TWCTAG__TwcMSDKEncClass_DEFINED
struct _TwcMSDKEncClass {
    GstVideoEncoderClass base_video_encoder_class;   /* +0 */
};
#endif

/* GObject boilerplate.  TWC_IS_MSDK_ENC is attested by the g_return_if_fail
 * expression string "TWC_IS_MSDK_ENC (object)"; the other macro names follow
 * the usual pattern (INFERRED). */
#define TWC_TYPE_MSDK_ENC            (twc_msdk_enc_get_type())
#define TWC_MSDK_ENC(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj), TWC_TYPE_MSDK_ENC, TwcMSDKEnc))
#define TWC_MSDK_ENC_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass), TWC_TYPE_MSDK_ENC, TwcMSDKEncClass))
#define TWC_IS_MSDK_ENC(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj), TWC_TYPE_MSDK_ENC))
#define TWC_IS_MSDK_ENC_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), TWC_TYPE_MSDK_ENC))

/* GType (def ../I2jGstLib/TwcMSDKEncoder.c:461, ea 0x479688). */
GType twc_msdk_enc_get_type(void);
/* Register the static plugin "TwcMSDKEnc" (def TwcMSDKEncoder.c:1864,
 * ea 0x47c578; TwcGstPlugIns_Install bit TwcGstPlugIn_QsEncoder 0x8000). */
void twc_msdkenc_install(void);

#ifdef __cplusplus
}
#endif
#endif /* TWCMSDKENCODER_H_INCLUDED */
