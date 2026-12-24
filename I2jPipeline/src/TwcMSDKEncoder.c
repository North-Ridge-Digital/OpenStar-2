/* ===========================================================================
 * TwcMSDKEncoder.c -- "TwcMSDKEnc" Intel Media SDK (QuickSync) MPEG-2 video
 *                     encoder (GstVideoEncoder) -- refined source reconstruction
 * Binary : I2JPipeline.exe build 'jr' (PE32 i386 MinGW/GCC 4.7.0, DWARF v2,
 *          base 0x400000), E:\Program Files (x86)\TWC\I2JrPipeline\I2jPipeline.exe,
 *          "Built Oct 16 2015 12:00:59"
 * CU     : ../I2jGstLib/TwcMSDKEncoder.c  (26 functions, 0x00478e3c .. 0x0047c5e3)
 *
 * JR BUILD ONLY.  This CU exists only in the Jr build; the HD build's DWARF
 * has no trace of it.  It is compiled only when I2J_BUILD_JR is set (the build
 * system selects the file -- include/I2jBuildConfig.h, I2J_HAVE_MSDK); the
 * source itself carries no #if for that.
 *
 * 6.15.1 (I2J_V615, jr615 build, 0x47aa44 .. 0x47e5e3; decomp_raw/jr615):
 * GOP time_code repair in twc_msdk_enc_adjustAU (+ TwcMSDKEnc.time_code_error),
 * the "dump" debug command prints the rate-control parameters, and the
 * source lines moved (+2 before :128, +10 in twc_msdk_enc_debug_cmd, +53 in
 * adjustAU: MSDKENC_LN, the G_STRLOC strings).  handle_frame, finish,
 * set_format, start, stop, finalize, get_property and the allocators were
 * compared with 6.14.1 (Hex-Rays; handle_frame 0x47bedc from its
 * disassembly -- same calls, same constants but the line numbers and the
 * input_state offset 0x244 -> 0x248): no other change; the machine-code
 * differences are -mstackrealign / frame-pointer code generation.
 * INFERRED: the 2 lines added before :128 (not visible in the binary).
 *
 * Purpose
 * -------
 * Encodes NV12 (zero-copy: the mapped GstVideoFrame planes are handed to the
 * SDK and kept mapped until the surface is unlocked) or another planar 4:2:0
 * input (copied into SDK-allocated NV12 system-memory surfaces, ConvertToNV12)
 * to MPEG-2 video (MFX_CODEC_MPEG2, main profile, CBR, top-field-first
 * interlaced 29.97 Hz, IDR every GOP).  Output bitstreams of up to
 * response.NumFrameActual frames are kept in flight in a ring of
 * TwcMSDKEncUserData (asyncBuffers, oldestIdx/numAsync); FlushOldestOutput
 * syncs the oldest one, patches the MPEG-2 sequence/picture headers
 * (twc_msdk_enc_adjustAU: 1088->1080 lines, 720/704 x 480, aspect ratio from
 * "dar", VBV size, vbv_delay = 0xFFFF) and pushes it with
 * gst_video_encoder_finish_frame.  Optional SCTE-20 / SCTE-21 (A/53 "GA94")
 * closed-caption placeholder payloads are attached to every frame through
 * mfxEncodeCtrl ("user-data-opt").  A system-memory frame/buffer allocator
 * (MSDKFrameAllocator_* / MSDKBufferAllocator_*) follows the Intel Media SDK
 * sample "sysmem_allocator" design.  Per-stage QueryPerformanceCounter
 * accounting is logged at INFO every 300 frames.
 * See include/TwcMSDKEncoder.h for the element contract.
 *
 * Restored helpers (no address; inlined by GCC, DWARF DW_AT_inline 1, decl
 * lines known): dar_get_type (:616), twc_msdk_enc_class_init (:640),
 * twc_msdk_enc_adjustAU (:2304), GetFreeOutput (:2542),
 * twc_msdk_enc_buffer_to_image (:1811), GetFreeSurface (:2183),
 * ConvertToNV12 (:2564), twc_msdk_enc_debug_cmd (:776).  twc_msdk_enc_cc_init
 * (:518) and MSDKFrameAllocator_Unlock (:2031) are inlined *and* have
 * out-of-line copies.  The split of inlined code between the helpers is
 * INFERRED from their DWARF signatures; the statements are the raw's.
 *
 * Conventions
 * -----------
 * Raw Hex-Rays: decomp_raw/jr/TwcMSDKEncoder.c.  Raw integer offsets are the
 * DWARF members of TwcMSDKEnc / MSDKRes_t / mfx* at the same offsets (e.g.
 * v3[128] = encoder->sdk, sdk+452 = bufferAlloc.Alloc, sdk+196 =
 * par.mfx.CodecId).  SDK entry points are TwcMSDKApi_* (imported as
 * _TwcMSDKApi_*).  Logging: every gst_debug_log of this CU passes the literal
 * file name "TwcMSDKEnc.c" (also the two warnings inside the element-error
 * expansion), while gst_element_message_full and the invalid-property
 * warnings carry "../I2jGstLib/TwcMSDKEncoder.c" -- MSDKENC_LOG /
 * MSDKENC_ELEMENT_ERROR reproduce both with the binary's line numbers and the
 * GST_CAT_LEVEL_LOG level gate (raw "_gst_debug_min >= 4 && != 4" == "> 4").
 * Linkage: vfuncs and allocator callbacks static (INFERRED);
 * FlushOldestOutput is a register-argument local call (static);
 * twc_msdk_enc_cc_init external (out-of-line copy although only inlined).
 * =========================================================================== */

#include <stdio.h>            /* sscanf */
#include <stdlib.h>           /* calloc */
#include <string.h>
#include <windows.h>          /* QueryPerformanceCounter/Frequency, Sleep */
#include <glib.h>
#include <gst/gst.h>
#include <gst/video/video.h>
#include <gst/video/gstvideoencoder.h>
#include <gst/video/gstvideometa.h>  /* GST_VIDEO_META_API_TYPE; in the Jr CU line table */
#include "TwcMsdk.h"
#include "TwcMSDKEncoder.h"

/* ---- logging (see file header) ------------------------------------------- */
#define MSDKENC_LOG_FILE "TwcMSDKEnc.c"
#define MSDKENC_SRC_FILE "../I2jGstLib/TwcMSDKEncoder.c"

/* Source line numbers passed to the log calls.  Call sites carry the 6.14.1
 * numbers. */
#if I2J_V615
/* 6.15.1: the source grew by 2 lines before :128 (twc_msdkenc_debug :128 ->
 * :130, twc_msdk_enc_init's "init" 719 -> 721), by 10 inside
 * twc_msdk_enc_debug_cmd (:776 -> :778, twc_msdk_enc_set_property :818 ->
 * :830, "../I2jGstLib/TwcMSDKEncoder.c:862" -> ":874") and by 53 inside
 * twc_msdk_enc_adjustAU (:2316, GetFreeOutput :2542 -> :2607).  Every
 * 6.15.1 log line number is the 6.14.1 one + 2 / + 12 (decomp_raw/jr615:
 * 721, 757, 839, 936, 954, 968, 1026 .. 1415, 1454, 1469; handle_frame
 * 0x47bedc immediates 1523, 1546 .. 1559, 1573, 1592, 1612, 1665). */
#  define MSDKENC_LN(line) ((line) < 776 ? (line) + 2 : (line) < 2304 ? (line) + 12 : (line) + 65)
#else
#  define MSDKENC_LN(line) (line)
#endif

#define MSDKENC_LOG_RAW(lvl, obj, line, ...)                                  \
    gst_debug_log(twc_msdkenc_debug, (lvl), MSDKENC_LOG_FILE, __func__,       \
                  MSDKENC_LN(line), (GObject *)(obj), __VA_ARGS__)

#define MSDKENC_LOG(lvl, obj, line, ...)                                      \
    G_STMT_START {                                                            \
        if ((lvl) <= _gst_debug_min)                                          \
            MSDKENC_LOG_RAW((lvl), (obj), (line), __VA_ARGS__);               \
    } G_STMT_END

#if I2J_V615
/* 6.15.1-only log calls: the line is already the 6.15.1 one. */
#define MSDKENC_LOG_AT(lvl, obj, line, ...)                                   \
    G_STMT_START {                                                            \
        if ((lvl) <= _gst_debug_min)                                          \
            gst_debug_log(twc_msdkenc_debug, (lvl), MSDKENC_LOG_FILE,         \
                          __func__, (line), (GObject *)(obj), __VA_ARGS__);   \
    } G_STMT_END
#endif

/* GST_ELEMENT_ERROR(el, LIBRARY, ENCODE, (text), ("%d", line)) as expanded in
 * the binary (GStreamer 1.x of 2015).  INFERRED: the debug argument was
 * ("%d", __LINE__) -- the binary shows the literal line number. */
#define MSDKENC_ELEMENT_ERROR(el, text, line)                                 \
    G_STMT_START {                                                            \
        gchar *__txt = _gst_element_error_printf(text);                       \
        gchar *__dbg = _gst_element_error_printf("%d", MSDKENC_LN(line));     \
        if (__txt)                                                            \
            MSDKENC_LOG(GST_LEVEL_WARNING, (el), (line), "error: %s", __txt); \
        if (__dbg)                                                            \
            MSDKENC_LOG(GST_LEVEL_WARNING, (el), (line), "error: %s", __dbg); \
        gst_element_message_full(GST_ELEMENT(el), GST_MESSAGE_ERROR,          \
                                 GST_LIBRARY_ERROR, GST_LIBRARY_ERROR_ENCODE, \
                                 __txt, __dbg, MSDKENC_SRC_FILE, __func__,    \
                                 MSDKENC_LN(line));                           \
    } G_STMT_END

/* G_OBJECT_WARN_INVALID_PROPERTY_ID with the binary's G_STRLOC string. */
#define MSDKENC_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec, strloc)      \
    g_log(NULL, G_LOG_LEVEL_WARNING,                                          \
          "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",             \
          (strloc), "property", (guint)(prop_id), (pspec)->name,              \
          g_type_name(G_PARAM_SPEC_TYPE(pspec)),                              \
          g_type_name(G_OBJECT_TYPE(object)))

/* ---- allocator constants (Intel Media SDK sample sysmem_allocator design;
 * INFERRED: macro names; values from the binary) -------------------------- */
#define MSDK_ALIGN32(X)  (((mfxU32)((X) + 31)) & (~(mfxU32)31))
#define ID_BUFFER        0x46465542u   /* 'B','U','F','F' (raw 1179014466) */
#define ID_FRAME         0x454D4146u   /* 'F','A','M','E' (raw 1162695238) */

/* GetFreeSurface "none free" value.  INFERRED: the binary only shows the
 * not-found path merged into the retry loop. */
#define TWC_NO_FREE_SURFACE ((mfxU16)0xFFFF)

/* ---- property ids -- ../I2jGstLib/TwcMSDKEncoder.c:298 (anonymous enum) -- */
enum {
    PROP_0                 = 0,
    PROP_GOP_SIZE          = 1,
    PROP_MAX_BFRAMES       = 2,
    PROP_RC_TARGET_BITRATE = 3,
    PROP_USE_SW            = 4,
    PROP_USER_DATA_OPT     = 5,
    PROP_DAR               = 6,
    PROP_DEBUG_STR         = 7
};

/* ---- "dar" values -- ../I2jGstLib/TwcMSDKEncoder.c:606 (anonymous enum).
 * Written into the MPEG-2 aspect_ratio_information nibble (0 -> default:
 * 3 = 16:9 for HD, 2 = 4:3 for SD). */
enum {
    TwcMSDKEncoderDar_Auto   = 0,
    TwcMSDKEncoderDar_Square = 1,
    TwcMSDKEncoderDar_4x3    = 2,
    TwcMSDKEncoderDar_16x9   = 3,
    TwcMSDKEncoderDar_221x1  = 4
};

/* ---- TwcMSDKEncUserData -- TwcMSDKEncoder.c:137 (struct), typedef :162 --
 * One in-flight output bitstream. */
typedef struct _twcanon_jr_1bc63f {   /* size 80 */
    TwcMSDKEnc   *owner;              /* +0  */
    mfxBitstream  bs;                 /* +8  (8-aligned: mfxI64 members) */
    mfxSyncPoint  sync;               /* +72 */
    char          used;               /* +76 (not referenced) */
} TwcMSDKEncUserData;

/* ---- GstFrameInfo_t -- TwcMSDKEncoder.c:164 (struct), typedef :174 --------
 * NV12 zero-copy: input frame held while its surface is locked by the SDK. */
typedef struct GstFrameInfo_s {       /* size 376 */
    GstVideoCodecFrame *frame;        /* +0   */
    GstVideoFrame       vframe;       /* +4   */
    int                 used;         /* +372 */
} GstFrameInfo_t;

/* ---- MSDKRes_t body -- TwcMSDKEncoder.c:176 (size 624) ----------------- */
struct MSDKRes_s {
    LARGE_INTEGER          ticF;            /* +0   QPC frequency */
    LARGE_INTEGER          ticLast;         /* +8   start of the 300-frame window */
    LARGE_INTEGER          tic;             /* +16  end of the last handle_frame */
    LARGE_INTEGER          other;           /* +24  time outside handle_frame */
    LARGE_INTEGER          surface;         /* +32  waiting for a surface */
    LARGE_INTEGER          cvrt;            /* +40  colour conversion */
    LARGE_INTEGER          encSubmit;       /* +48  EncodeFrameAsync */
    LARGE_INTEGER          encWait;         /* +56  waiting for an output buffer */
    LARGE_INTEGER          encOther;        /* +64  rest */
    unsigned int           nLast;           /* +72  frames in the window */
    mfxSession             session;         /* +76  */
    mfxVideoParam          par;             /* +80  */
    mfxFrameAllocRequest   request;         /* +276 */
    mfxFrameAllocResponse  response;        /* +368 */
    mfxFrameAllocator      frameAlloc;      /* +392 */
    mfxBufferAllocator     bufferAlloc;     /* +432 */
    mfxFrameSurface1      *encSurfaces;     /* +468 */
    GstFrameInfo_t        *frameStore;      /* +472 */
    int                    inputIsNV12;     /* +476 */
    TwcMSDKEncUserData    *asyncBuffers;    /* +480 */
    int                    outBufferMaxBytes; /* +484 */
    int                    maxAsync;        /* +488 */
    int                    numAsync;        /* +492 */
    int                    oldestIdx;       /* +496 */
    int                    externalAlloc;   /* +500 */
    mfxPayload             cc608Payload;    /* +504 */
    mfxPayload             cc708Payload;    /* +532 */
    mfxPayload            *payloads[2];     /* +560 */
    mfxEncodeCtrl          encodeCtrl;      /* +568 */
    mfxVersion             msdkVer;         /* +616 */
    MSDKAccel              msdkAccel;       /* +620 */
};

/* ---- sBuffer -- TwcMSDKEncoder.c:318 (struct), typedef :323 --------------
 * Header of an MSDKBufferAllocator block; payload at +MSDK_ALIGN32(12) = 32. */
typedef struct _twcanon_jr_1bc7ab {   /* size 12 */
    mfxU32 id;                        /* +0 ID_BUFFER */
    mfxU32 nbytes;                    /* +4 */
    mfxU16 type;                      /* +8 */
} sBuffer;

/* ---- sFrame -- TwcMSDKEncoder.c:326 (struct), typedef :330 ---------------
 * Header of an MSDKFrameAllocator frame (inside a buffer); planes at
 * +MSDK_ALIGN32(72) = 96. */
typedef struct _twcanon_jr_1bc7f1 {   /* size 72 */
    mfxU32       id;                  /* +0 ID_FRAME */
    mfxFrameInfo info;                /* +4 */
} sFrame;

/* ---- file-scope data ----------------------------------------------------- */
GST_DEBUG_CATEGORY_STATIC(twc_msdkenc_debug);   /* :128, 0x4de880 */
static gpointer twc_msdk_enc_parent_class;      /* :461, 0x4de884 */
static gsize    g_define_type_id__volatile;     /* :457, 0x4de870 */

/* Pad templates :440 / :446 (0x494fe0 / 0x494fa0; caps from .rdata). */
static GstStaticPadTemplate twc_msdk_enc_sink_template =
    GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
        GST_STATIC_CAPS("video/x-raw, format = (string) { NV12 }, width = (int) [ 1, max ], "
                        "height = (int) [ 1, max ], framerate = (fraction) [ 0, max ]"));
static GstStaticPadTemplate twc_msdk_enc_src_template =
    GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
        GST_STATIC_CAPS("video/mpeg, mpegversion = (int) {2, 4},systemstream = (boolean) false"));

/* SCTE-21 / ATSC A/53 caption placeholder (:472, .rdata 0x4b16c0, 68 bytes =
 * 544 bits): "GA94", user_data_type_code 3, cc_count 20 (0xD4), em_data
 * 0xFF, cc_data: fc 80 80 / fd 80 80 / 18 x fa 00 00, marker 0xFF. */
static const guint8 ccPlaceholderSCTE21[68] = {
    0x47, 0x41, 0x39, 0x34, 0x03, 0xd4, 0xff,
    0xfc, 0x80, 0x80,  0xfd, 0x80, 0x80,
    0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,
    0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,
    0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,
    0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,
    0xfa, 0x00, 0x00,  0xfa, 0x00, 0x00,
    0xff
};
/* SCTE-20 caption placeholder (:501, .rdata 0x4b16b4, 48 bits).  INFERRED:
 * array length 6 (= BufSize/NumBit of its payload; the next 6 bytes up to
 * the 32-aligned SCTE21 table are zero). */
static const guint8 ccPlaceholderSCTE20[6] = {
    0x03, 0x01, 0x08, 0xac, 0x04, 0x06
};

/* ---- CU-local declarations ---------------------------------------------- */
static mfxStatus MSDKFrameAllocator_Alloc(mfxHDL pthis, mfxFrameAllocRequest *request,
                                          mfxFrameAllocResponse *response);
static mfxStatus MSDKFrameAllocator_Lock(mfxHDL pthis, mfxMemId mid, mfxFrameData *ptr);
static mfxStatus MSDKFrameAllocator_Unlock(mfxHDL pthis, mfxMemId mid, mfxFrameData *ptr);
static mfxStatus MSDKFrameAllocator_GetHDL(mfxHDL pthis, mfxMemId mid, mfxHDL *handle);
static mfxStatus MSDKFrameAllocator_Free(mfxHDL pthis, mfxFrameAllocResponse *response);
static mfxStatus MSDKBufferAllocator_Alloc(mfxHDL pthis, mfxU32 nbytes, mfxU16 type,
                                           mfxMemId *mid);
static mfxStatus MSDKBufferAllocator_Lock(mfxHDL pthis, mfxMemId mid, mfxU8 **ptr);
static mfxStatus MSDKBufferAllocator_Unlock(mfxHDL pthis, mfxMemId mid);
static mfxStatus MSDKBufferAllocator_Free(mfxHDL pthis, mfxMemId mid);
static void     twc_msdk_enc_init(TwcMSDKEnc *twc_msdk_enc);
static void     twc_msdk_enc_class_intern_init(gpointer klass);
static gboolean twc_msdk_enc_propose_allocation(GstVideoEncoder *encoder, GstQuery *query);
static int      FlushOldestOutput(TwcMSDKEnc *encoder);
static gboolean twc_msdkenc_init(GstPlugin *twc_msdkenc);
static gboolean twc_msdk_enc_sink_event(GstVideoEncoder *benc, GstEvent *event);
static GstFlowReturn twc_msdk_enc_finish(GstVideoEncoder *video_encoder);
static GstFlowReturn twc_msdk_enc_handle_frame(GstVideoEncoder *video_encoder,
                                               GstVideoCodecFrame *frame);
static gboolean twc_msdk_enc_stop(GstVideoEncoder *video_encoder);
static gboolean twc_msdk_enc_start(GstVideoEncoder *video_encoder);
static void     twc_msdk_enc_finalize(GObject *object);
static void     twc_msdk_enc_get_property(GObject *object, guint prop_id,
                                          GValue *value, GParamSpec *pspec);
static void     twc_msdk_enc_set_property(GObject *object, guint prop_id,
                                          const GValue *value, GParamSpec *pspec);
static gboolean twc_msdk_enc_set_format(GstVideoEncoder *video_encoder,
                                        GstVideoCodecState *state);
void            twc_msdk_enc_cc_init(TwcMSDKEnc *twc_msdk_enc);

/* ===========================================================================
 * FUNCTION : MSDKFrameAllocator_GetHDL
 * ADDRESS  : 0x00478e3c .. 0x00478e42   (IDA ea 0x478e3c)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:2058
 * SUMMARY  : no native handles for system memory.
 * ========================================================================= */
static mfxStatus MSDKFrameAllocator_GetHDL(mfxHDL pthis, mfxMemId mid, mfxHDL *handle)
{
    (void)pthis; (void)mid; (void)handle;
    return MFX_ERR_UNSUPPORTED;
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_init
 * ADDRESS  : 0x00478e44 .. 0x00478f55   (IDA ea 0x478e44)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:717
 * SUMMARY  : instance init: property defaults (GOP 15, 2 B-frames, 12000
 *            kbps), allocate the zeroed MSDKRes_t, read the QPC frequency,
 *            install the frame/buffer allocator callbacks (pthis = the
 *            element), init encoder_lock.
 * ========================================================================= */
static void twc_msdk_enc_init(TwcMSDKEnc *twc_msdk_enc)
{
    MSDKRes_t *sdk;

    MSDKENC_LOG(GST_LEVEL_LOG, twc_msdk_enc, 719, "init");
    twc_msdk_enc->gop_size = 15;
    twc_msdk_enc->max_bframes = 2;
    twc_msdk_enc->rc_target_bitrate = 12000;

    sdk = (MSDKRes_t *)g_malloc(sizeof(MSDKRes_t));
    twc_msdk_enc->sdk = sdk;
    memset(sdk, 0, sizeof(MSDKRes_t));
    QueryPerformanceFrequency(&sdk->ticF);

    sdk = twc_msdk_enc->sdk;
    sdk->frameAlloc.pthis  = twc_msdk_enc;
    sdk->frameAlloc.Alloc  = MSDKFrameAllocator_Alloc;
    sdk->frameAlloc.Free   = MSDKFrameAllocator_Free;
    sdk->frameAlloc.Lock   = MSDKFrameAllocator_Lock;
    sdk->frameAlloc.Unlock = MSDKFrameAllocator_Unlock;
    sdk->frameAlloc.GetHDL = MSDKFrameAllocator_GetHDL;
    sdk->bufferAlloc.pthis  = twc_msdk_enc;
    sdk->bufferAlloc.Alloc  = MSDKBufferAllocator_Alloc;
    sdk->bufferAlloc.Free   = MSDKBufferAllocator_Free;
    sdk->bufferAlloc.Lock   = MSDKBufferAllocator_Lock;
    sdk->bufferAlloc.Unlock = MSDKBufferAllocator_Unlock;
    g_mutex_init(&twc_msdk_enc->encoder_lock);
}

/* ===========================================================================
 * FUNCTION : dar_get_type
 * ADDRESS  : none -- inlined into twc_msdk_enc_class_intern_init
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:616
 * SUMMARY  : register the "TwcMSDKEncoderDar" enum once (enum_type :618,
 *            0x4de888; enum_values :620, .rdata 0x4b1840 -- rows recovered
 *            from the binary).
 * ========================================================================= */
static GType dar_get_type(void)
{
    static GType enum_type = 0;
    static const GEnumValue enum_values[] = {
        { TwcMSDKEncoderDar_Auto,   "Automatic",     "auto"   },
        { TwcMSDKEncoderDar_Square, "Square pixels", "square" },
        { TwcMSDKEncoderDar_4x3,    "4x3",           "4x3"    },
        { TwcMSDKEncoderDar_16x9,   "16x9",          "16x9"   },
        { TwcMSDKEncoderDar_221x1,  "2.21x1",        "221x1"  },
        { 0, NULL, NULL }
    };

    if (enum_type == 0)
        enum_type = g_enum_register_static("TwcMSDKEncoderDar", enum_values);
    return enum_type;
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_class_init
 * ADDRESS  : none -- inlined into twc_msdk_enc_class_intern_init
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:640
 * SUMMARY  : GObject vfuncs, pad templates, metadata, GstVideoEncoder
 *            vfuncs (start/stop/set_format/handle_frame/finish/sink_event/
 *            propose_allocation) and the seven properties.
 * ========================================================================= */
static void twc_msdk_enc_class_init(TwcMSDKEncClass *klass)
{
    GObjectClass         *gobject_class   = G_OBJECT_CLASS(klass);
    GstElementClass      *element_class   = GST_ELEMENT_CLASS(klass);
    GstVideoEncoderClass *base_class      = GST_VIDEO_ENCODER_CLASS(klass);

    gobject_class->set_property = twc_msdk_enc_set_property;
    gobject_class->get_property = twc_msdk_enc_get_property;
    gobject_class->finalize     = twc_msdk_enc_finalize;

    gst_element_class_add_pad_template(element_class,
        gst_static_pad_template_get(&twc_msdk_enc_src_template));
    gst_element_class_add_pad_template(element_class,
        gst_static_pad_template_get(&twc_msdk_enc_sink_template));
    gst_element_class_set_static_metadata(element_class,
        "GStreamer wrapper around Intel Media SDK Encoding Engine",
        "Codec/Encoder/Video",
        "Encodes video using media SDK",
        "Michael Rubinstein <mrubinstein@weather.com>");

    base_class->start              = twc_msdk_enc_start;
    base_class->stop               = twc_msdk_enc_stop;
    base_class->handle_frame       = twc_msdk_enc_handle_frame;
    base_class->set_format         = twc_msdk_enc_set_format;
    base_class->finish             = twc_msdk_enc_finish;
    base_class->sink_event         = twc_msdk_enc_sink_event;
    base_class->propose_allocation = twc_msdk_enc_propose_allocation;

    g_object_class_install_property(gobject_class, PROP_GOP_SIZE,
        g_param_spec_int("gop-size", "GOP size", "GOP size in pictures",
                         1, 300, 15, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_MAX_BFRAMES,
        g_param_spec_int("max-bframes", "Max B-Frames", "Maximum consecutive B-Frames",
                         0, 300, 2, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_RC_TARGET_BITRATE,
        g_param_spec_int("target-bitrate", "Target bitrate", "Target bitrate (in bits/sec)",
                         0, G_MAXINT, 12000000, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_USE_SW,
        g_param_spec_boolean("use-software", "Use software implementaion",
                             "Use software implementaion",
                             FALSE, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_USER_DATA_OPT,
        g_param_spec_int("user-data-opt", "User Data Options", "User data options.  1-CC",
                         0, G_MAXINT, 0, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_DAR,
        g_param_spec_enum("dar", "display-aspect-ratio", "Display Aspect Ratio",
                          dar_get_type(), TwcMSDKEncoderDar_Auto,
                          G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property(gobject_class, PROP_DEBUG_STR,
        g_param_spec_string("debug-str", "debug-str", "debug command", "",
                            G_PARAM_WRITABLE));
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_class_intern_init
 * ADDRESS  : 0x00478f58 .. 0x00479287   (IDA ea 0x478f58)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:461   (G_DEFINE_TYPE line)
 * SUMMARY  : store the parent class, then the (inlined) class_init.
 * ========================================================================= */
static void twc_msdk_enc_class_intern_init(gpointer klass)
{
    twc_msdk_enc_parent_class = g_type_class_peek_parent(klass);
    twc_msdk_enc_class_init((TwcMSDKEncClass *)klass);
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_propose_allocation
 * ADDRESS  : 0x00479288 .. 0x004792d9   (IDA ea 0x479288)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:1802
 * SUMMARY  : advertise GstVideoMeta support, chain up.
 * ========================================================================= */
static gboolean twc_msdk_enc_propose_allocation(GstVideoEncoder *encoder, GstQuery *query)
{
    gst_query_add_allocation_meta(query, GST_VIDEO_META_API_TYPE, NULL);
    return GST_VIDEO_ENCODER_CLASS(twc_msdk_enc_parent_class)->propose_allocation(encoder, query);
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_adjustAU
 * ADDRESS  : none -- inlined into FlushOldestOutput
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:2304
 * SUMMARY  : patch the MPEG-2 headers of one access unit in place, scanning
 *            start codes until the first slice (00 00 01 01..AF):
 *            sequence_header (B3), HD (vid_fmt & HD): vertical_size 0x438
 *              = 1080, aspect = dar ? dar : 3 (16:9), and the 10-bit
 *              vbv_buffer_size field bits in bytes 10/11 (0x32 / 0xA8);
 *            sequence_header, SD: horizontal_size 0x2D0 = 720 (0x2C0 = 704
 *              with SD704), vertical_size 0x1E0 = 480, aspect = dar ? dar : 2
 *              (4:3);
 *            picture_header (00): vbv_delay = 0xFFFF;
 *            extension (B5) / GOP (B8): skipped; other codes: skipped.
 *            6.15.1 (I2J_V615; :2316, 53 lines longer): GOP (B8) time_code
 *            check / repair, see the case.
 * ========================================================================= */
static void twc_msdk_enc_adjustAU(TwcMSDKEnc *encoder, unsigned char *buffer, unsigned int buflen)
{
    unsigned char *p = buffer;
    int n = (int)buflen;

    while (n > 4) {
        if (p[0] == 0 && p[1] == 0 && p[2] == 1) {
            unsigned char code = p[3];

            if ((unsigned char)(code - 1) <= 0xAE)   /* slice: done */
                break;
            switch (code) {
            case 0xB3: {                              /* sequence_header */
                int dar = encoder->dar;
                n -= 4;
                if ((encoder->vid_fmt & TwcMSDKEncVidFmt_HD) != 0) {
                    p[5] = (p[5] & 0xF0) | 4;
                    p[6] = 56;
                    p[7] = (unsigned char)((dar != 0 ? 16 * dar : 48) | (p[7] & 0xF));
                    p[10] = (p[10] & 0xC0) | 0x32;
                    p[11] = (p[11] & 7) | 0xA8;
                } else {
                    p[4] = (unsigned char)(45 - ((encoder->vid_fmt & TwcMSDKEncVidFmt_SD704) != 0));
                    p[5] = 1;
                    p[6] = 0xE0;
                    p[7] = (unsigned char)((dar != 0 ? 16 * dar : 32) | (p[7] & 0xF));
                }
                p += 4;
                break;
            }
            case 0x00:                                /* picture_header */
                n -= 4;
                p[5] |= 7;
                p[6] = 0xFF;
                p[7] |= 0xF8;
                p += 4;
                break;
#if I2J_V615
            case 0xB5:                                /* extension */
                n -= 4;
                p += 4;
                break;
            case 0xB8: {                              /* group_of_pictures */
                /* 6.15.1 FlushOldestOutput 0x47aee4 (adjustAU inlined;
                 * locals at DWARF :2475 .. :2483, log lines 2508 / 2530,
                 * +53 source lines): parse the GOP time_code (13818-2
                 * 6.2.2.6: drop_frame_flag, hours, minutes, marker,
                 * seconds, pictures); trace_flags 0x10 prints it.  A set
                 * drop_frame_flag (never right for this 29.97 Hz NDF
                 * stream) latches encoder->time_code_error; from then on
                 * the time_code is rewritten with its fields reversed --
                 * hours <- pictures, minutes <- seconds, seconds <- minutes,
                 * pictures <- hours:drop_frame_flag (6 bits), drop 0,
                 * marker 1 -- i.e. the MSDK wrote the fields in the
                 * reverse order; trace_flags 0x20 prints the result.
                 * INFERRED: the expression forms (the shifts/masks are the
                 * binary's); the local names are DWARF's. */
                int drop_frame_flag, time_code_hours, time_code_minutes;
                int time_code_seconds, time_code_pictures;
                int tc_hours, tc_minutes, tc_seconds, tc_pictures;

                n -= 4;
                drop_frame_flag    = p[4] >> 7;
                time_code_hours    = (p[4] >> 2) & 0x1F;
                time_code_minutes  = ((p[4] & 3) << 4) | (p[5] >> 4);
                time_code_seconds  = ((p[5] & 7) << 3) | (p[6] >> 5);
                time_code_pictures = ((p[6] & 0x1F) << 1) | (p[7] >> 7);
                if ((encoder->trace_flags & 0x10) != 0)
                    g_printerr("MSDK tc = %d %d:%d:%d %d  %2x:%2x:%2x:%2x\n",
                               drop_frame_flag, time_code_hours, time_code_minutes,
                               time_code_seconds, time_code_pictures,
                               p[4], p[5], p[6], p[7]);
                if (drop_frame_flag == 1) {
                    encoder->time_code_error = TRUE;
                    MSDKENC_LOG_AT(GST_LEVEL_WARNING, NULL, 2508,
                                   "Time code in GOP is incorrect: drop_frame flag should not be set\n");
                }
                if (encoder->time_code_error) {
                    tc_hours    = time_code_pictures;
                    tc_minutes  = time_code_seconds;
                    tc_seconds  = time_code_minutes;
                    tc_pictures = drop_frame_flag + 2 * time_code_hours;
                    p[4] = (unsigned char)(((tc_hours << 2) & 0x7C) | (tc_minutes >> 4));
                    p[5] = (unsigned char)((tc_minutes << 4) | 8 | (tc_seconds >> 3));
                    p[6] = (unsigned char)((tc_seconds << 5) | time_code_hours);
                    p[7] = (unsigned char)((tc_pictures << 7) | (p[7] & 0x7F));
                    if (tc_hours > 24)
                        MSDKENC_LOG_AT(GST_LEVEL_WARNING, NULL, 2530,
                                       "Time code in GOP is incorrect: hours = %d \n", tc_hours);
                    if ((encoder->trace_flags & 0x20) != 0)
                        g_printerr("Fixed tc = %d %d:%d:%d %d  %2x:%2x:%2x:%2x\n",
                                   0, tc_hours, tc_minutes, tc_seconds, tc_pictures,
                                   p[4], p[5], p[6], p[7]);
                }
                p += 4;
                break;
            }
#else
            case 0xB5:                                /* extension */
            case 0xB8:                                /* group_of_pictures */
                n -= 4;
                p += 4;
                break;
#endif
            default:
                p += 3;
                n -= 3;
                break;
            }
        }
        --n;
        ++p;
    }
}

/* ===========================================================================
 * FUNCTION : FlushOldestOutput
 * ADDRESS  : 0x004792dc .. 0x00479687   (IDA ea 0x4792dc; register argument
 *            encoder@eax -> local (static) function; the raw's second
 *            "a2@ebp" argument is a Hex-Rays artifact)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:2242
 * SUMMARY  : if anything is in flight: SyncOperation(oldest, 1 ms) until not
 *            MFX_WRN_IN_EXECUTION; on success patch the AU (adjustAU), copy
 *            it into a new GstBuffer, attach it to the oldest pending codec
 *            frame and finish it; with trace_flags & 2 print
 *            "Out dts=... pts=..." (input and output timestamps in 29.97 Hz
 *            frames); advance the ring.  Returns 1 if a frame was output,
 *            else 0.
 * ========================================================================= */
static int FlushOldestOutput(TwcMSDKEnc *encoder)
{
    MSDKRes_t          *sdk = encoder->sdk;
    TwcMSDKEncUserData *out;
    GstVideoCodecFrame *frame;
    GstBuffer          *outbuf;
    GstBuffer          *inbuf = NULL;
    mfxStatus           sts;
    int                 len;

    if (sdk->numAsync == 0)
        return 0;
    for (;;) {
        sts = TwcMSDKApi_MFXVideoCORE_SyncOperation(sdk->session,
                                                    sdk->asyncBuffers[sdk->oldestIdx].sync, 1);
        if (sts != MFX_WRN_IN_EXECUTION)
            break;
        sdk = encoder->sdk;
    }
    if (sts != MFX_ERR_NONE)
        return 0;

    out = &encoder->sdk->asyncBuffers[encoder->sdk->oldestIdx];
    twc_msdk_enc_adjustAU(encoder, &out->bs.Data[out->bs.DataOffset], out->bs.DataLength);
    len = out->bs.DataLength;
    outbuf = gst_buffer_new_wrapped(g_memdup(&out->bs.Data[out->bs.DataOffset], len), len);

    frame = gst_video_encoder_get_oldest_frame(GST_VIDEO_ENCODER(encoder));
    frame->output_buffer = outbuf;
    if ((encoder->trace_flags & 2) != 0) {
        inbuf = gst_buffer_ref(frame->input_buffer);
        gst_buffer_ref(outbuf);
    }
    gst_video_encoder_finish_frame(GST_VIDEO_ENCODER(encoder), frame);
    if ((encoder->trace_flags & 2) != 0) {
        g_printerr("Out dts=%3.1f, pts=%3.1f dts=%3.1f, pts=%3.1f frames\n",
                   (double)inbuf->dts / 1000000000.0 * 30.0 * 1000.0 / 1001.0,
                   (double)inbuf->pts / 1000000000.0 * 30.0 * 1000.0 / 1001.0,
                   (double)outbuf->dts / 1000000000.0 * 30.0 * 1000.0 / 1001.0,
                   (double)outbuf->pts / 1000000000.0 * 30.0 * 1000.0 / 1001.0);
        gst_buffer_unref(inbuf);
        gst_buffer_unref(outbuf);
    }

    sdk = encoder->sdk;
    if (++sdk->oldestIdx == sdk->maxAsync)
        sdk->oldestIdx = 0;
    --sdk->numAsync;
    return 1;
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_get_type
 * ADDRESS  : 0x00479688 .. 0x00479774   (IDA ea 0x479688)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:461
 * SUMMARY  : register "TwcMSDKEnc" (parent GstVideoEncoder; i386 class size
 *            388, instance size 584; 6.15.1: 592) implementing GstTagSetter and GstPreset
 *            (G_DEFINE_TYPE_WITH_CODE + G_IMPLEMENT_INTERFACE expansion).
 * ========================================================================= */
GType twc_msdk_enc_get_type(void)
{
    if (g_once_init_enter(&g_define_type_id__volatile)) {
        GType type = g_type_register_static_simple(
            GST_TYPE_VIDEO_ENCODER,
            g_intern_static_string("TwcMSDKEnc"),
            sizeof(TwcMSDKEncClass),
            (GClassInitFunc)twc_msdk_enc_class_intern_init,
            sizeof(TwcMSDKEnc),
            (GInstanceInitFunc)twc_msdk_enc_init,
            (GTypeFlags)0);
        {
            const GInterfaceInfo g_implement_interface_info = { NULL, NULL, NULL };
            g_type_add_interface_static(type, GST_TYPE_TAG_SETTER, &g_implement_interface_info);
        }
        {
            const GInterfaceInfo g_implement_interface_info = { NULL, NULL, NULL };
            g_type_add_interface_static(type, GST_TYPE_PRESET, &g_implement_interface_info);
        }
        g_once_init_leave(&g_define_type_id__volatile, type);
    }
    return g_define_type_id__volatile;
}

/* ===========================================================================
 * FUNCTION : twc_msdkenc_init
 * ADDRESS  : 0x00479774 .. 0x004797cf   (IDA ea 0x479774)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:1834
 * SUMMARY  : plugin init: debug category "TwcMSDKEnc", register factory
 *            "TwcMSDKEnc" (rank NONE).
 * ========================================================================= */
static gboolean twc_msdkenc_init(GstPlugin *twc_msdkenc)
{
    GST_DEBUG_CATEGORY_INIT(twc_msdkenc_debug, "TwcMSDKEnc", 0,
                            "Generates compressed video bitstreams");
    return gst_element_register(twc_msdkenc, "TwcMSDKEnc", GST_RANK_NONE, TWC_TYPE_MSDK_ENC);
}

/* ===========================================================================
 * FUNCTION : MSDKBufferAllocator_Unlock
 * ADDRESS  : 0x004797d0 .. 0x0047980a   (IDA ea 0x4797d0)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:2154
 * SUMMARY  : validate the block header; nothing to unlock.
 * ========================================================================= */
static mfxStatus MSDKBufferAllocator_Unlock(mfxHDL pthis, mfxMemId mid)
{
    TwcMSDKEnc *encoder = TWC_MSDK_ENC(pthis);   /* checked cast only */
    sBuffer *bs = (sBuffer *)mid;

    (void)encoder;
    if (bs == NULL || bs->id != ID_BUFFER)
        return MFX_ERR_INVALID_HANDLE;
    return MFX_ERR_NONE;
}

/* ===========================================================================
 * FUNCTION : MSDKBufferAllocator_Lock
 * ADDRESS  : 0x0047980c .. 0x0047985e   (IDA ea 0x47980c)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:2133
 * SUMMARY  : *ptr = payload (block + 32).
 * ========================================================================= */
static mfxStatus MSDKBufferAllocator_Lock(mfxHDL pthis, mfxMemId mid, mfxU8 **ptr)
{
    TwcMSDKEnc *encoder = TWC_MSDK_ENC(pthis);   /* checked cast only */
    sBuffer *bs = (sBuffer *)mid;

    (void)encoder;
    if (ptr == NULL)
        return MFX_ERR_NULL_PTR;
    if (bs == NULL || bs->id != ID_BUFFER)
        return MFX_ERR_INVALID_HANDLE;
    *ptr = (mfxU8 *)bs + MSDK_ALIGN32(sizeof(sBuffer));
    return MFX_ERR_NONE;
}

/* ===========================================================================
 * FUNCTION : MSDKBufferAllocator_Free
 * ADDRESS  : 0x00479860 .. 0x004798a2   (IDA ea 0x479860)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:2168
 * SUMMARY  : validate and free the block (g_free of a calloc'ed block, as in
 *            the binary).
 * ========================================================================= */
static mfxStatus MSDKBufferAllocator_Free(mfxHDL pthis, mfxMemId mid)
{
    TwcMSDKEnc *encoder = TWC_MSDK_ENC(pthis);   /* checked cast only */
    sBuffer *bs = (sBuffer *)mid;

    (void)encoder;
    if (bs == NULL || bs->id != ID_BUFFER)
        return MFX_ERR_INVALID_HANDLE;
    g_free(bs);
    return MFX_ERR_NONE;
}

/* ===========================================================================
 * FUNCTION : MSDKBufferAllocator_Alloc
 * ADDRESS  : 0x004798a4 .. 0x0047991d   (IDA ea 0x4798a4)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:2102
 * SUMMARY  : system memory only (type & MFX_MEMTYPE_SYSTEM_MEMORY): calloc a
 *            32-byte sBuffer header + nbytes; *mid = the block.
 * ========================================================================= */
static mfxStatus MSDKBufferAllocator_Alloc(mfxHDL pthis, mfxU32 nbytes, mfxU16 type,
                                           mfxMemId *mid)
{
    TwcMSDKEnc *encoder = TWC_MSDK_ENC(pthis);   /* checked cast only */
    sBuffer *bs;

    (void)encoder;
    if (mid == NULL)
        return MFX_ERR_NULL_PTR;
    if ((type & MFX_MEMTYPE_SYSTEM_MEMORY) == 0)
        return MFX_ERR_UNSUPPORTED;
    bs = (sBuffer *)calloc(nbytes + MSDK_ALIGN32(sizeof(sBuffer)), 1);
    if (bs == NULL)
        return MFX_ERR_MEMORY_ALLOC;
    bs->id = ID_BUFFER;
    bs->type = type;
    bs->nbytes = nbytes;
    *mid = bs;
    return MFX_ERR_NONE;
}

/* ===========================================================================
 * FUNCTION : MSDKFrameAllocator_Unlock
 * ADDRESS  : 0x00479920 .. 0x0047998f   (IDA ea 0x479920; also inlined)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:2031
 * SUMMARY  : unlock the frame's buffer and clear the plane pointers.
 * ========================================================================= */
static mfxStatus MSDKFrameAllocator_Unlock(mfxHDL pthis, mfxMemId mid, mfxFrameData *ptr)
{
    TwcMSDKEnc *encoder = TWC_MSDK_ENC(pthis);
    MSDKRes_t *sdk = encoder->sdk;
    mfxStatus sts;

    if (sdk->bufferAlloc.Alloc == NULL)
        return MFX_ERR_NOT_INITIALIZED;
    sts = sdk->bufferAlloc.Unlock(pthis, mid);
    if (sts == MFX_ERR_NONE && ptr != NULL) {
        ptr->Pitch = 0;
        ptr->Y = NULL;
        ptr->UV = NULL;
        ptr->V = NULL;
    }
    return sts;
}

/* ===========================================================================
 * FUNCTION : MSDKFrameAllocator_Lock
 * ADDRESS  : 0x00479990 .. 0x00479ac0   (IDA ea 0x479990)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:1973
 * SUMMARY  : lock the frame's buffer and fill Y/UV/V/Pitch for NV12 (pitch =
 *            width rounded up to 32, UV after 32-aligned height lines).
 *            With NV12 input the planes stay NULL (handle_frame points the
 *            surface at the GStreamer frame instead).
 * ========================================================================= */
static mfxStatus MSDKFrameAllocator_Lock(mfxHDL pthis, mfxMemId mid, mfxFrameData *ptr)
{
    sFrame *fs = NULL;
    TwcMSDKEnc *encoder = TWC_MSDK_ENC(pthis);
    MSDKRes_t *sdk = encoder->sdk;
    mfxStatus sts;

    if (sdk->bufferAlloc.Alloc == NULL)
        return MFX_ERR_NOT_INITIALIZED;
    if (ptr == NULL)
        return MFX_ERR_NULL_PTR;
    sts = sdk->bufferAlloc.Lock(pthis, mid, (mfxU8 **)&fs);
    if (sts != MFX_ERR_NONE)
        return sts;
    if (fs->id != ID_FRAME) {
        encoder->sdk->bufferAlloc.Unlock(pthis, mid);
        return MFX_ERR_INVALID_HANDLE;
    }
    {
        mfxU16 Width  = fs->info.Width;
        mfxU16 Height = fs->info.Height;

        if (encoder->sdk->inputIsNV12 != 0) {
            ptr->Y = NULL;
            ptr->UV = NULL;
            ptr->V = NULL;
        } else {
            mfxU8 *sptr = (mfxU8 *)fs + MSDK_ALIGN32(sizeof(sFrame));
            ptr->Y = sptr;
            if (fs->info.FourCC != MFX_FOURCC_NV12)
                return MFX_ERR_UNSUPPORTED;
            {
                mfxU16 pitch = (mfxU16)MSDK_ALIGN32(Width);
                ptr->UV = sptr + MSDK_ALIGN32(Height) * pitch;
                ptr->V = ptr->UV + 1;
                ptr->Pitch = pitch;
            }
        }
    }
    return sts;
}

/* ===========================================================================
 * FUNCTION : MSDKFrameAllocator_Free
 * ADDRESS  : 0x00479ac0 .. 0x00479b5b   (IDA ea 0x479ac0)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:2066
 * SUMMARY  : free every mid of the response through the buffer allocator
 *            (first error returned as is), then the mid array.
 * ========================================================================= */
static mfxStatus MSDKFrameAllocator_Free(mfxHDL pthis, mfxFrameAllocResponse *response)
{
    TwcMSDKEnc *encoder = TWC_MSDK_ENC(pthis);
    mfxU32 i;
    mfxStatus sts;

    if (response == NULL)
        return MFX_ERR_NULL_PTR;
    if (encoder->sdk->bufferAlloc.Alloc == NULL)
        return MFX_ERR_NOT_INITIALIZED;
    if (response->mids != NULL) {
        for (i = 0; i < response->NumFrameActual; i++) {
            if (response->mids[i] != NULL) {
                sts = encoder->sdk->bufferAlloc.Free(pthis, response->mids[i]);
                if (sts != MFX_ERR_NONE)
                    return sts;
            }
        }
    }
    g_free(response->mids);
    response->mids = NULL;
    return MFX_ERR_NONE;
}

/* ===========================================================================
 * FUNCTION : MSDKFrameAllocator_Alloc
 * ADDRESS  : 0x00479b5c .. 0x00479d1d   (IDA ea 0x479b5c)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:1902
 * SUMMARY  : NV12 only.  Allocate NumFrameSuggested buffers of 96 + frame
 *            bytes (32-aligned NV12 size; 0 with NV12 input, whose planes
 *            come from GStreamer), stamp each with an sFrame header (ID_FRAME
 *            + request->Info).  Fewer than NumFrameMin -> MFX_ERR_MEMORY_ALLOC
 *            (the mid array is not freed -- binary behaviour).
 * ========================================================================= */
static mfxStatus MSDKFrameAllocator_Alloc(mfxHDL pthis, mfxFrameAllocRequest *request,
                                          mfxFrameAllocResponse *response)
{
    mfxU32 Width  = request->Info.Width;
    mfxU32 Height = request->Info.Height;
    TwcMSDKEnc *encoder = TWC_MSDK_ENC(pthis);
    mfxU32 nbytes;
    mfxU32 numAllocated;
    mfxMemId *mids;
    sFrame *fs;

    if (encoder->sdk->bufferAlloc.Alloc == NULL)
        return MFX_ERR_NOT_INITIALIZED;
    if (request->Info.FourCC != MFX_FOURCC_NV12)
        return MFX_ERR_UNSUPPORTED;
    if (encoder->sdk->inputIsNV12 != 0)
        nbytes = 0;
    else
        nbytes = MSDK_ALIGN32(Width) * MSDK_ALIGN32(Height)
               + 2 * (MSDK_ALIGN32(Width) >> 1) * (MSDK_ALIGN32(Height) >> 1);

    mids = (mfxMemId *)g_malloc(sizeof(mfxMemId) * request->NumFrameSuggested);
    if (mids == NULL)
        return MFX_ERR_MEMORY_ALLOC;

    for (numAllocated = 0; numAllocated < request->NumFrameSuggested; numAllocated++) {
        if (encoder->sdk->bufferAlloc.Alloc(pthis, nbytes + MSDK_ALIGN32(sizeof(sFrame)),
                                            request->Type, &mids[numAllocated]) != MFX_ERR_NONE)
            break;
        if (encoder->sdk->bufferAlloc.Lock(pthis, mids[numAllocated], (mfxU8 **)&fs) != MFX_ERR_NONE)
            break;
        fs->id = ID_FRAME;
        fs->info = request->Info;
        encoder->sdk->bufferAlloc.Unlock(pthis, mids[numAllocated]);
    }

    if (numAllocated < request->NumFrameMin)
        return MFX_ERR_MEMORY_ALLOC;
    response->NumFrameActual = (mfxU16)numAllocated;
    response->mids = mids;
    return MFX_ERR_NONE;
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_sink_event
 * ADDRESS  : 0x00479d20 .. 0x00479db9   (IDA ea 0x479d20)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:1778
 * SUMMARY  : merge TAG events into the GstTagSetter, chain up.
 * ========================================================================= */
static gboolean twc_msdk_enc_sink_event(GstVideoEncoder *benc, GstEvent *event)
{
    TwcMSDKEnc *enc = TWC_MSDK_ENC(benc);

    if (GST_EVENT_TYPE(event) == GST_EVENT_TAG) {
        GstTagSetter *setter = GST_TAG_SETTER(enc);
        GstTagMergeMode mode = gst_tag_setter_get_tag_merge_mode(setter);
        GstTagList *list;

        gst_event_parse_tag(event, &list);
        gst_tag_setter_merge_tags(setter, list, mode);
    }
    return GST_VIDEO_ENCODER_CLASS(twc_msdk_enc_parent_class)->sink_event(benc, event);
}

/* ===========================================================================
 * FUNCTION : GetFreeOutput
 * ADDRESS  : none -- inlined into twc_msdk_enc_finish and
 *            twc_msdk_enc_handle_frame
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:2542
 * SUMMARY  : index of the next free asyncBuffers slot; when the ring is full
 *            the oldest output is flushed first; -1 if that fails.
 * ========================================================================= */
static int GetFreeOutput(TwcMSDKEnc *encoder)
{
    MSDKRes_t *sdk = encoder->sdk;
    int idx;

    if (sdk->numAsync == sdk->maxAsync) {
        if (!FlushOldestOutput(encoder))
            return -1;
        sdk = encoder->sdk;
    }
    idx = sdk->oldestIdx + sdk->numAsync;
    if (idx >= sdk->maxAsync)
        idx -= sdk->maxAsync;
    return idx;
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_finish
 * ADDRESS  : 0x00479dbc .. 0x0047a054   (IDA ea 0x479dbc)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:1436
 * SUMMARY  : drain: EncodeFrameAsync(NULL surface) into free output slots
 *            until the SDK stops returning MFX_ERR_NONE (normally
 *            MFX_ERR_MORE_DATA), then flush every pending output.  No free
 *            slot -> element error "Could not find free output buffer".
 *            Always GST_FLOW_OK.
 * ========================================================================= */
static GstFlowReturn twc_msdk_enc_finish(GstVideoEncoder *video_encoder)
{
    TwcMSDKEnc *encoder;
    MSDKRes_t *sdk;
    mfxStatus sts;
    int idx;

    MSDKENC_LOG(GST_LEVEL_LOG, video_encoder, 1442, "finish");
    encoder = TWC_MSDK_ENC(video_encoder);
    g_mutex_lock(&encoder->encoder_lock);
    if (encoder->sdk->maxAsync != 0) {
        for (;;) {
            idx = GetFreeOutput(encoder);
            if (idx == -1) {
                MSDKENC_ELEMENT_ERROR(encoder, "Could not find free output buffer", 1457);
                break;
            }
            sdk = encoder->sdk;
            sdk->asyncBuffers[idx].bs.DataOffset = 0;
            sdk->asyncBuffers[idx].bs.DataLength = 0;
            for (;;) {
                sts = TwcMSDKApi_MFXVideoENCODE_EncodeFrameAsync(sdk->session, NULL, NULL,
                                                                 &sdk->asyncBuffers[idx].bs,
                                                                 &sdk->asyncBuffers[idx].sync);
                if (sts != MFX_WRN_DEVICE_BUSY)
                    break;
                Sleep(1);
                sdk = encoder->sdk;
            }
            if (sts != MFX_ERR_NONE)
                break;
            encoder->sdk->numAsync++;
        }
        while (FlushOldestOutput(encoder) != 0)
            ;
    }
    g_mutex_unlock(&encoder->encoder_lock);
    return GST_FLOW_OK;
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_buffer_to_image
 * ADDRESS  : none -- inlined into twc_msdk_enc_handle_frame
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:1811
 * SUMMARY  : component 0/1/2 data pointers and strides of a mapped frame
 *            (data[plane[c]] + poffset[c], stride[plane[c]]).
 * ========================================================================= */
static msdk_image_t twc_msdk_enc_buffer_to_image(TwcMSDKEnc *enc, GstVideoFrame *frame)
{
    msdk_image_t image;

    (void)enc;
    image.planes[0] = (unsigned char *)GST_VIDEO_FRAME_COMP_DATA(frame, 0);
    image.stride[0] = GST_VIDEO_FRAME_COMP_STRIDE(frame, 0);
    image.planes[1] = (unsigned char *)GST_VIDEO_FRAME_COMP_DATA(frame, 1);
    image.stride[1] = GST_VIDEO_FRAME_COMP_STRIDE(frame, 1);
    image.planes[2] = (unsigned char *)GST_VIDEO_FRAME_COMP_DATA(frame, 2);
    image.stride[2] = GST_VIDEO_FRAME_COMP_STRIDE(frame, 2);
    return image;
}

/* ===========================================================================
 * FUNCTION : GetFreeSurface
 * ADDRESS  : none -- inlined into twc_msdk_enc_handle_frame
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:2183
 * SUMMARY  : NV12 input: first release every held GStreamer frame whose
 *            surface the SDK has unlocked (unmap + unref).  Then return the
 *            first surface that is neither locked nor holding a frame, or
 *            TWC_NO_FREE_SURFACE.
 * ========================================================================= */
static mfxU16 GetFreeSurface(TwcMSDKEnc *encoder)
{
    MSDKRes_t *sdk = encoder->sdk;
    mfxU16 i;

    if (sdk->inputIsNV12 != 0) {
        for (i = 0; i < sdk->response.NumFrameActual; i++) {
            if (sdk->encSurfaces[i].Data.Locked == 0 && sdk->frameStore[i].used == 1) {
                sdk->frameStore[i].used = 0;
                gst_video_frame_unmap(&sdk->frameStore[i].vframe);
                gst_video_codec_frame_unref(encoder->sdk->frameStore[i].frame);
                sdk = encoder->sdk;
            }
        }
    }
    for (i = 0; i < sdk->response.NumFrameActual; i++) {
        if (sdk->encSurfaces[i].Data.Locked == 0 && sdk->frameStore[i].used == 0)
            return i;
    }
    return TWC_NO_FREE_SURFACE;
}

/* ===========================================================================
 * FUNCTION : ConvertToNV12
 * ADDRESS  : none -- inlined into twc_msdk_enc_handle_frame
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:2564
 * SUMMARY  : copy a planar 4:2:0 image into the surface's NV12 planes at
 *            (CropX, CropY): luma line by line, chroma interleaved U,V.  The
 *            area is CropW x CropH, or Width x Height when no crop is set.
 * NOTE     : the raw interleave has an SSE2 path (_mm_unpacklo/hi_epi8 over
 *            16-byte blocks when the planes do not overlap) plus the scalar
 *            loop; both store exactly the scalar loop's bytes -- normalized
 *            to the scalar loop (arithmetic and 16-bit counters unchanged).
 * ========================================================================= */
static void ConvertToNV12(mfxFrameSurface1 *pSurface, msdk_image_t *image)
{
    mfxU16 w, h, i, j;
    mfxU16 pitch;
    mfxU8 *dst;
    mfxU8 *uv;

    if (pSurface->Info.CropH != 0 && pSurface->Info.CropW != 0) {
        w = pSurface->Info.CropW;
        h = pSurface->Info.CropH;
    } else {
        w = pSurface->Info.Width;
        h = pSurface->Info.Height;
    }
    pitch = pSurface->Data.Pitch;

    /* luma */
    dst = pSurface->Data.Y + pSurface->Info.CropX + pitch * pSurface->Info.CropY;
    for (i = 0; i < h; i++)
        memcpy(dst + i * pitch, image->planes[0] + i * image->stride[0], w);

    /* chroma: U and V planes -> interleaved UV */
    uv = pSurface->Data.UV + (pSurface->Info.CropY >> 1) * pitch + pSurface->Info.CropX;
    for (i = 0; i < (mfxU16)(h >> 1); i++) {
        for (j = 0; j < (mfxU16)(w >> 1); j++) {
            uv[i * pitch + 2 * j]     = image->planes[1][i * image->stride[1] + j];
            uv[i * pitch + 2 * j + 1] = image->planes[2][i * image->stride[2] + j];
        }
    }
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_handle_frame
 * ADDRESS  : 0x0047a054 .. 0x0047b1b6   (IDA ea 0x47a054)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:1495
 * SUMMARY  : one input frame:
 *            1. trace_flags & 1: "In dts=... pts=..." (29.97 Hz frames);
 *               stage accounting; every 300 frames the INFO block "Time to
 *               encode 300 frames ..." with the share of each stage;
 *            2. map the frame (GST_MAP_READ), take the encoder lock, find a
 *               free surface (Sleep(10) with the lock dropped, at most 13000
 *               tries -> "Could not find free surface");
 *            3. find a free output slot (flushing the oldest when full; none
 *               -> "Could not find free output buffer");
 *            4. NV12 input: hand the mapped planes to the surface and keep
 *               frame + mapping in frameStore (released in GetFreeSurface);
 *               otherwise ConvertToNV12 into the surface;
 *            5. EncodeFrameAsync with encodeCtrl (CC payloads), retried while
 *               MFX_WRN_DEVICE_BUSY; MFX_ERR_NONE -> numAsync++,
 *               MFX_ERR_MORE_DATA -> ok, anything else -> "Encoder failed with
 *               unrecoverable error";
 *            6. unlock; non-NV12 input: unmap and unref the frame (its output
 *               is matched later by FlushOldestOutput via get_oldest_frame).
 * NOTE     : on the "no free output buffer" path the binary clears
 *            DataOffset/DataLength of asyncBuffers[-1] (index -1 is stored
 *            before it is checked) -- kept.
 *            The 300-frame block is one level check in the binary
 *            (_gst_debug_min >= INFO) around eight direct gst_debug_log
 *            calls; reproduced so.  `elapsed` is a float, the accounted sum
 *            converted as unsigned 64-bit (raw conversions).
 * ========================================================================= */
static GstFlowReturn twc_msdk_enc_handle_frame(GstVideoEncoder *video_encoder,
                                               GstVideoCodecFrame *frame)
{
    TwcMSDKEnc       *encoder;
    MSDKRes_t        *sdk;
    mfxFrameSurface1 *pSurf;
    GstVideoFrame     vframe;
    msdk_image_t      image;
    LARGE_INTEGER     tic, tic_0, toc;
    mfxU16            nSurfIdx;
    int               nOutIdx;
    int               wait_count;      /* INFERRED name */
    int               failed;
    mfxStatus         sts;

    encoder = TWC_MSDK_ENC(video_encoder);
    MSDKENC_LOG(GST_LEVEL_LOG, video_encoder, 1511, "handle_frame");
    if ((encoder->trace_flags & 1) != 0)
        g_printerr("In dts=%3.1f, pts=%3.1f frames\n",
                   (double)frame->input_buffer->dts / 1000000000.0 * 30.0 * 1000.0 / 1001.0,
                   (double)frame->input_buffer->pts / 1000000000.0 * 30.0 * 1000.0 / 1001.0);

    /* ---- 1. stage accounting ---- */
    QueryPerformanceCounter(&toc);
    sdk = encoder->sdk;
    tic = toc;
    sdk->other.QuadPart += toc.QuadPart - sdk->tic.QuadPart;
    ++encoder->n_frames;
    if (sdk->nLast == 300) {
        if (GST_LEVEL_INFO <= _gst_debug_min) {
            float   elapsed = (float)(tic.QuadPart - sdk->ticLast.QuadPart);
            guint64 accounted;

            MSDKENC_LOG_RAW(GST_LEVEL_INFO, NULL, 1534, "Time to encode 300 frames %f seconds",
                            elapsed / (double)sdk->ticF.QuadPart);
            MSDKENC_LOG_RAW(GST_LEVEL_INFO, NULL, 1535, "Outside encode handler  = %f",
                            (double)encoder->sdk->other.QuadPart / elapsed);
            accounted = encoder->sdk->other.QuadPart;
            MSDKENC_LOG_RAW(GST_LEVEL_INFO, NULL, 1537, "Waiting for a surface   = %f",
                            (double)encoder->sdk->surface.QuadPart / elapsed);
            accounted += encoder->sdk->surface.QuadPart;
            MSDKENC_LOG_RAW(GST_LEVEL_INFO, NULL, 1539, "Color conversion        = %f",
                            (double)encoder->sdk->cvrt.QuadPart / elapsed);
            accounted += encoder->sdk->cvrt.QuadPart;
            MSDKENC_LOG_RAW(GST_LEVEL_INFO, NULL, 1541, "Encode submit           = %f",
                            (double)encoder->sdk->encSubmit.QuadPart / elapsed);
            accounted += encoder->sdk->encSubmit.QuadPart;
            MSDKENC_LOG_RAW(GST_LEVEL_INFO, NULL, 1543, "Encode wait             = %f",
                            (double)encoder->sdk->encWait.QuadPart / elapsed);
            accounted += encoder->sdk->encWait.QuadPart;
            MSDKENC_LOG_RAW(GST_LEVEL_INFO, NULL, 1545, "Encode other            = %f",
                            (double)encoder->sdk->encOther.QuadPart / elapsed);
            accounted += encoder->sdk->encOther.QuadPart;
            MSDKENC_LOG_RAW(GST_LEVEL_INFO, NULL, 1547, "Unaccounted for?        = %f",
                            (elapsed - (float)accounted) / elapsed);
            sdk = encoder->sdk;
        }
        sdk->ticLast = tic;
        sdk->nLast = 0;
        sdk->other.QuadPart = 0;
        sdk->surface.QuadPart = 0;
        sdk->cvrt.QuadPart = 0;
        sdk->encSubmit.QuadPart = 0;
        sdk->encWait.QuadPart = 0;
        sdk->encOther.QuadPart = 0;
    }
    sdk->nLast++;

    MSDKENC_LOG(GST_LEVEL_LOG, video_encoder, 1561, "size %d %d",
                encoder->input_state->info.width, encoder->input_state->info.height);

    /* ---- 2. map the input, find a free surface ---- */
    gst_video_frame_map(&vframe, &encoder->input_state->info, frame->input_buffer, GST_MAP_READ);
    image = twc_msdk_enc_buffer_to_image(encoder, &vframe);
    g_mutex_lock(&encoder->encoder_lock);

    wait_count = 13000;
    for (;;) {
        nSurfIdx = GetFreeSurface(encoder);
        if (nSurfIdx != TWC_NO_FREE_SURFACE)
            break;
        g_mutex_unlock(&encoder->encoder_lock);
        Sleep(10);
        g_mutex_lock(&encoder->encoder_lock);
        if (--wait_count == 0) {
            MSDKENC_ELEMENT_ERROR(encoder, "Could not find free surface", 1580);
            failed = 1;
            goto done;
        }
    }
    QueryPerformanceCounter(&toc);
    sdk = encoder->sdk;
    tic_0 = toc;
    sdk->surface.QuadPart += toc.QuadPart - tic.QuadPart;
    pSurf = &sdk->encSurfaces[nSurfIdx];
    pSurf->Info.FrameId.DependencyId = 0;

    /* ---- 3. free output slot ---- */
    nOutIdx = GetFreeOutput(encoder);
    QueryPerformanceCounter(&toc);
    sdk = encoder->sdk;
    tic = toc;
    sdk->encWait.QuadPart += toc.QuadPart - tic_0.QuadPart;
    sdk->asyncBuffers[nOutIdx].bs.DataOffset = 0;   /* also for nOutIdx == -1 (binary) */
    sdk->asyncBuffers[nOutIdx].bs.DataLength = 0;
    if (nOutIdx == -1) {
        MSDKENC_ELEMENT_ERROR(encoder, "Could not find free output buffer", 1600);
        failed = 1;
        goto done;
    }

    /* ---- 4. surface contents ---- */
    if (sdk->inputIsNV12 != 0) {
        GstFrameInfo_t *fi = &sdk->frameStore[nSurfIdx];
        fi->frame = frame;
        fi->vframe = vframe;
        fi->used = 1;
        pSurf->Data.Pitch = (mfxU16)image.stride[0];
        pSurf->Data.Y  = image.planes[0];
        pSurf->Data.UV = image.planes[1];
        pSurf->Data.V  = image.planes[2];
    } else {
        ConvertToNV12(pSurf, &image);
    }
    QueryPerformanceCounter(&toc);
    sdk = encoder->sdk;
    tic_0 = toc;
    sdk->cvrt.QuadPart += toc.QuadPart - tic.QuadPart;

    /* ---- 5. encode ---- */
    for (;;) {
        sts = TwcMSDKApi_MFXVideoENCODE_EncodeFrameAsync(sdk->session, &sdk->encodeCtrl, pSurf,
                                                         &sdk->asyncBuffers[nOutIdx].bs,
                                                         &sdk->asyncBuffers[nOutIdx].sync);
        if (sts != MFX_WRN_DEVICE_BUSY)
            break;
        Sleep(1);
        sdk = encoder->sdk;
    }
    QueryPerformanceCounter(&toc);
    sdk = encoder->sdk;
    tic = toc;
    sdk->encSubmit.QuadPart += toc.QuadPart - tic_0.QuadPart;
    if (sts == MFX_ERR_NONE) {
        ++sdk->numAsync;
        failed = 0;
    } else if (sts == MFX_ERR_MORE_DATA) {
        failed = 0;
    } else {
        MSDKENC_ELEMENT_ERROR(encoder, "Encoder failed with unrecoverable error", 1653);
        failed = 1;
    }

done:
    /* ---- 6. release ---- */
    g_mutex_unlock(&encoder->encoder_lock);
    if (encoder->sdk->inputIsNV12 == 0) {
        gst_video_frame_unmap(&vframe);
        gst_video_codec_frame_unref(frame);
    }
    if (failed)
        return GST_FLOW_ERROR;
    QueryPerformanceCounter(&toc);
    sdk = encoder->sdk;
    sdk->encOther.QuadPart += toc.QuadPart - tic.QuadPart;
    sdk->tic = toc;
    return GST_FLOW_OK;
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_stop
 * ADDRESS  : 0x0047b1b8 .. 0x0047b33c   (IDA ea 0x47b1b8)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:952
 * SUMMARY  : if initialised: ENCODE_Close, free the output buffers, release
 *            the frames through frameAlloc.Free, free surfaces / frameStore /
 *            the coding-option ext buffer.  Always MFXClose; reset tags.
 * ========================================================================= */
static gboolean twc_msdk_enc_stop(GstVideoEncoder *video_encoder)
{
    TwcMSDKEnc *encoder;
    MSDKRes_t *sdk;
    int i;

    MSDKENC_LOG(GST_LEVEL_LOG, video_encoder, 956, "stop");
    encoder = TWC_MSDK_ENC(video_encoder);
    g_mutex_lock(&encoder->encoder_lock);
    if (encoder->inited != 0) {
        TwcMSDKApi_MFXVideoENCODE_Close(encoder->sdk->session);
        sdk = encoder->sdk;
        for (i = 0; i < sdk->maxAsync; i++) {
            g_free(sdk->asyncBuffers[i].bs.Data);
            sdk = encoder->sdk;
        }
        g_free(sdk->asyncBuffers);
        encoder->sdk->frameAlloc.Free(encoder->sdk->frameAlloc.pthis, &encoder->sdk->response);
        g_free(encoder->sdk->encSurfaces);
        g_free(encoder->sdk->frameStore);
        {
            mfxExtBuffer **ext = encoder->sdk->par.ExtParam;
            g_free(ext[0]);
            g_free(ext);
        }
        encoder->inited = FALSE;
    }
    TwcMSDKApi_MFXClose(encoder->sdk->session);
    g_mutex_unlock(&encoder->encoder_lock);
    gst_tag_setter_reset_tags(GST_TAG_SETTER(encoder));
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_start
 * ADDRESS  : 0x0047b33c .. 0x0047b457   (IDA ea 0x47b33c)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:920
 * SUMMARY  : open the MSDK session (TwcMsdkSession_Start, "use-software"),
 *            keep session / version / accel in sdk, WARNING-level log
 *            "MSDKVersion:%d.%d (%s)".
 * ========================================================================= */
static gboolean twc_msdk_enc_start(GstVideoEncoder *video_encoder)
{
    TwcMSDKEnc *encoder = TWC_MSDK_ENC(video_encoder);
    TwcMsdkSession sess_obj;
    MSDKRes_t *sdk;

    MSDKENC_LOG(GST_LEVEL_LOG, video_encoder, 924, "start");
    if (!TwcMsdkSession_Start(&sess_obj, encoder->use_sw))
        return FALSE;
    sdk = encoder->sdk;
    sdk->session = sess_obj.session;
    sdk->msdkVer = sess_obj.msdkVer;
    sdk->msdkAccel = sess_obj.msdkAccel;
    MSDKENC_LOG(GST_LEVEL_WARNING, NULL, 942, "MSDKVersion:%d.%d (%s)",
                sdk->msdkVer.Major, sdk->msdkVer.Minor, MSDKAccel_ToString(sdk->msdkAccel));
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_finalize
 * ADDRESS  : 0x0047b458 .. 0x0047b550   (IDA ea 0x47b458)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:751
 * SUMMARY  : drop input_state, clear the lock, free sdk, chain up.
 * ========================================================================= */
static void twc_msdk_enc_finalize(GObject *object)
{
    TwcMSDKEnc *encoder;

    MSDKENC_LOG(GST_LEVEL_LOG, object, 755, "finalize");
    g_return_if_fail (TWC_IS_MSDK_ENC (object));
    encoder = TWC_MSDK_ENC(object);
    if (encoder->input_state != NULL)
        gst_video_codec_state_unref(encoder->input_state);
    g_mutex_clear(&encoder->encoder_lock);
    if (encoder->sdk != NULL)
        g_free(encoder->sdk);
    G_OBJECT_CLASS(twc_msdk_enc_parent_class)->finalize(object);
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_get_property
 * ADDRESS  : 0x0047b550 .. 0x0047b73e   (IDA ea 0x47b550)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:881
 * SUMMARY  : getters under encoder_lock; target-bitrate reported in bit/s
 *            (1000 * kbps).  debug-str (write-only) -> invalid-id warning.
 * ========================================================================= */
static void twc_msdk_enc_get_property(GObject *object, guint prop_id,
                                      GValue *value, GParamSpec *pspec)
{
    TwcMSDKEnc *encoder;

    g_return_if_fail (TWC_IS_MSDK_ENC (object));
    encoder = TWC_MSDK_ENC(object);
    g_mutex_lock(&encoder->encoder_lock);
    switch (prop_id) {
    case PROP_GOP_SIZE:
        g_value_set_int(value, encoder->gop_size);
        break;
    case PROP_MAX_BFRAMES:
        g_value_set_int(value, encoder->max_bframes);
        break;
    case PROP_RC_TARGET_BITRATE:
        g_value_set_int(value, 1000 * encoder->rc_target_bitrate);
        break;
    case PROP_USE_SW:
        g_value_set_boolean(value, encoder->use_sw);
        break;
    case PROP_USER_DATA_OPT:
        g_value_set_int(value, encoder->user_data_opt);
        break;
    case PROP_DAR:
        g_value_set_enum(value, encoder->dar);
        break;
    default:
#if I2J_V615
        /* 6.15.1 0x47d518 (get_property :893): G_STRLOC + 12 lines */
        MSDKENC_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec,
                                         "../I2jGstLib/TwcMSDKEncoder.c:922");
#else
        MSDKENC_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec,
                                         "../I2jGstLib/TwcMSDKEncoder.c:910");
#endif
        break;
    }
    g_mutex_unlock(&encoder->encoder_lock);
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_debug_cmd
 * ADDRESS  : none -- inlined into twc_msdk_enc_set_property
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:776
 * SUMMARY  : "debug-str" commands (prefix match):
 *              "dump"        print acceleration, MSDK version, rate (bit/s)
 *                            and outBufferMaxBytes (only once sdk exists);
 *              "trace <hex>" set trace_flags (1: input timestamps,
 *                            2: output timestamps);
 *              else          "Unknown cmd".
 * NOTE     : the raw's two-branch blank scanner (cut the first word, clear
 *            the following blanks, `arg` = rest) is written as the equivalent
 *            pair of loops (normalized; same bytes are cleared).
 * ========================================================================= */
static void twc_msdk_enc_debug_cmd(TwcMSDKEnc *self, const char *cmd_)
{
    char *cmd = g_strdup(cmd_);
    char *arg = cmd;

    while (*arg != '\0' && *arg != ' ')
        arg++;
    while (*arg == ' ')
        *arg++ = '\0';

    if (g_str_has_prefix(cmd, "dump")) {
        MSDKRes_t *sdk = self->sdk;
#if I2J_V615
        /* 6.15.1 twc_msdk_enc_set_property 0x47d708 (debug_cmd inlined,
         * :778, +10 source lines): "Rate:" (bits/s) replaced by the
         * transport-stream rate in kbps and the MSDK rate-control
         * parameters of sdk->par.mfx (+216 RateControlMethod, +218
         * InitialDelayInKB, +220 BufferSizeInKB, +222 TargetKbps, +224
         * MaxKbps).  outBufferMaxBytes moved up. */
        if (sdk != NULL)
            g_printerr("\n"
                       "Acceleration:      %s\n"
                       "Version:           %d.%d\n"
                       "outBufferMaxBytes: %d\n"
                       "TS Bit Rate Kbps:  %d\n"
                       "TargetKbps:        %d\n"
                       "RateControlMethod: %d\n"
                       "BufferSizeInKB:    %d\n"
                       "InitialDelayInKB:  %d\n"
                       "MaxKbps:           %d\n",
                       MSDKAccel_ToString(sdk->msdkAccel),
                       sdk->msdkVer.Major, sdk->msdkVer.Minor,
                       sdk->outBufferMaxBytes,
                       self->rc_target_bitrate,
                       sdk->par.mfx.TargetKbps,
                       sdk->par.mfx.RateControlMethod,
                       sdk->par.mfx.BufferSizeInKB,
                       sdk->par.mfx.InitialDelayInKB,
                       sdk->par.mfx.MaxKbps);
#else
        if (sdk != NULL)
            g_printerr("\n"
                       "Acceleration:      %s\n"
                       "Version:           %d.%d\n"
                       "Rate:              %d\n"
                       "outBufferMaxBytes: %d\n",
                       MSDKAccel_ToString(sdk->msdkAccel),
                       sdk->msdkVer.Major, sdk->msdkVer.Minor,
                       1000 * self->rc_target_bitrate,
                       sdk->outBufferMaxBytes);
#endif
    } else if (g_str_has_prefix(cmd, "trace")) {
        sscanf(arg, "%x", (unsigned int *)&self->trace_flags);
    } else {
        g_printerr("Unknown cmd\n");
    }
    g_free(cmd);
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_set_property
 * ADDRESS  : 0x0047b740 .. 0x0047bacf   (IDA ea 0x47b740)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:818
 * SUMMARY  : setters under encoder_lock (target-bitrate stored in kbps =
 *            value / 1000).  debug-str runs with the lock released.
 * ========================================================================= */
static void twc_msdk_enc_set_property(GObject *object, guint prop_id,
                                      const GValue *value, GParamSpec *pspec)
{
    TwcMSDKEnc *encoder;

    g_return_if_fail (TWC_IS_MSDK_ENC (object));
    encoder = TWC_MSDK_ENC(object);
    MSDKENC_LOG(GST_LEVEL_LOG, object, 827, "twc_msdk_enc_set_property");
    g_mutex_lock(&encoder->encoder_lock);
    switch (prop_id) {
    case PROP_GOP_SIZE:
        encoder->gop_size = g_value_get_int(value);
        break;
    case PROP_MAX_BFRAMES:
        encoder->max_bframes = g_value_get_int(value);
        break;
    case PROP_RC_TARGET_BITRATE:
        encoder->rc_target_bitrate = g_value_get_int(value) / 1000;
        break;
    case PROP_USE_SW:
        encoder->use_sw = g_value_get_boolean(value);
        break;
    case PROP_USER_DATA_OPT:
        encoder->user_data_opt = g_value_get_int(value);
        break;
    case PROP_DAR:
        encoder->dar = g_value_get_enum(value);
        break;
    case PROP_DEBUG_STR:
        g_mutex_unlock(&encoder->encoder_lock);
        twc_msdk_enc_debug_cmd(encoder, g_value_get_string(value));
        g_mutex_lock(&encoder->encoder_lock);
        break;
    default:
#if I2J_V615
        /* 6.15.1 0x47d708 (set_property :830): G_STRLOC + 12 lines */
        MSDKENC_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec,
                                         "../I2jGstLib/TwcMSDKEncoder.c:874");
#else
        MSDKENC_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec,
                                         "../I2jGstLib/TwcMSDKEncoder.c:862");
#endif
        break;
    }
    g_mutex_unlock(&encoder->encoder_lock);
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_set_format
 * ADDRESS  : 0x0047bad0 .. 0x0047c4b3   (IDA ea 0x47bad0)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:1000
 * SUMMARY  : one-shot configuration (renegotiation refused):
 *            vid_fmt from the width (720 SD, 704 SD|SD704, 1920 HD, other
 *            -> ERROR "Unexpected width=%d" and HD);
 *            mfxVideoParam: system-memory input, AsyncDepth 0, coding option
 *            ext buffer (FramePicture ON), MPEG-2 main profile, level high
 *            (HD) / main (SD), TargetUsage 1 (best quality), GOP gop_size /
 *            RefDist max_bframes + 1, IdrInterval 1, CBR at
 *            rc_target_bitrate kbps, VBV 1194 KB (HD) / 224 KB (SD), NV12
 *            16x32-aligned frame with crop = the real size, 30000/1001,
 *            top field first, 4:2:0;
 *            QueryIOSurf -> frameAlloc.Alloc -> surfaces (Info copied, planes
 *            locked through frameAlloc.Lock) -> ENCODE_Init (PARTIAL_
 *            ACCELERATION only warned) -> GetVideoParam for the output buffer
 *            size (BufferSizeInKB * 1024, else 100 * kbps) -> CC payloads
 *            (twc_msdk_enc_cc_init, inlined here) -> one output bitstream per
 *            surface.  Output caps video/mpeg mpegversion 2, systemstream
 *            false; negotiate.
 * NOTE     : raw strcpy(&sdk->par.mfx.CodecId, "MPG2@") is GCC's merged
 *            store of CodecId = 'MPG2' (MFX_CODEC_MPEG2) and CodecProfile =
 *            0x0040 (MFX_PROFILE_MPEG2_MAIN); the 32-bit store over
 *            Height/CropX sets CropX = 0.  Written as member stores.
 * ========================================================================= */
static gboolean twc_msdk_enc_set_format(GstVideoEncoder *video_encoder,
                                        GstVideoCodecState *state)
{
    TwcMSDKEnc         *encoder = TWC_MSDK_ENC(video_encoder);
    MSDKRes_t          *sdk;
    mfxExtCodingOption *coding_option;
    mfxExtBuffer      **ext_params;
    mfxVideoParam       par;
    mfxStatus           sts;
    GstCaps            *caps;
    int                 hd;
    int                 i, j;

    MSDKENC_LOG(GST_LEVEL_LOG, video_encoder, 1014, "set_format");
    if (encoder->inited != 0) {
        MSDKENC_LOG(GST_LEVEL_LOG, video_encoder, 1017, "refusing renegotiation");
        return FALSE;
    }
    g_mutex_lock(&encoder->encoder_lock);

    switch (state->info.width) {
    case 720:
        encoder->vid_fmt = TwcMSDKEncVidFmt_SD;
        break;
    case 704:
        encoder->vid_fmt = TwcMSDKEncVidFmt_SD | TwcMSDKEncVidFmt_SD704;
        break;
    default:
        MSDKENC_LOG(GST_LEVEL_ERROR, video_encoder, 1034, "Unexpected width=%d",
                    state->info.width);
        /* fall through */
    case 1920:
        encoder->vid_fmt = TwcMSDKEncVidFmt_HD;
        break;
    }

    sdk = encoder->sdk;
    sdk->inputIsNV12 = GST_VIDEO_INFO_FORMAT(&state->info) == GST_VIDEO_FORMAT_NV12;
    sdk->par.AsyncDepth = 0;
    sdk->par.IOPattern = MFX_IOPATTERN_IN_SYSTEM_MEMORY;

    coding_option = (mfxExtCodingOption *)g_malloc(sizeof(mfxExtCodingOption));
    ext_params = (mfxExtBuffer **)g_malloc(sizeof(mfxExtBuffer *));
    memset(coding_option, 0, sizeof(mfxExtCodingOption));
    coding_option->Header.BufferId = MFX_EXTBUFF_CODING_OPTION;
    coding_option->Header.BufferSz = sizeof(mfxExtCodingOption);
    coding_option->FramePicture = MFX_CODINGOPTION_ON;
    ext_params[0] = &coding_option->Header;

    sdk = encoder->sdk;
    sdk->par.ExtParam = ext_params;
    sdk->par.NumExtParam = 1;
    sdk->par.mfx.BRCParamMultiplier = 0;
    sdk->par.mfx.CodecId = MFX_CODEC_MPEG2;
    sdk->par.mfx.CodecProfile = MFX_PROFILE_MPEG2_MAIN;
    hd = encoder->vid_fmt & TwcMSDKEncVidFmt_HD;
    sdk->par.mfx.CodecLevel = hd ? MFX_LEVEL_MPEG2_HIGH : MFX_LEVEL_MPEG2_MAIN;
    sdk->par.mfx.NumThread = 0;
    sdk->par.mfx.TargetUsage = MFX_TARGETUSAGE_BEST_QUALITY;
    sdk->par.mfx.GopPicSize = (mfxU16)encoder->gop_size;
    sdk->par.mfx.GopRefDist = (mfxU16)(encoder->max_bframes + 1);
    sdk->par.mfx.GopOptFlag = 0;
    sdk->par.mfx.IdrInterval = 1;
    sdk->par.mfx.RateControlMethod = MFX_RATECONTROL_CBR;
    sdk->par.mfx.InitialDelayInKB = 0;
    sdk->par.mfx.BufferSizeInKB = hd ? 1194 : 224;
    sdk->par.mfx.MaxKbps = (mfxU16)encoder->rc_target_bitrate;
    sdk->par.mfx.TargetKbps = (mfxU16)encoder->rc_target_bitrate;
    sdk->par.mfx.EncodedOrder = 0;
    sdk->par.mfx.FrameInfo.FourCC = MFX_FOURCC_NV12;
    sdk->par.mfx.FrameInfo.Width = (mfxU16)((state->info.width + 15) & 0xFFF0);
    sdk->par.mfx.FrameInfo.Height = (mfxU16)(((mfxU16)state->info.height + 31) & 0xFFE0);
    sdk->par.mfx.FrameInfo.CropX = 0;
    sdk->par.mfx.FrameInfo.CropY = 0;
    sdk->par.mfx.FrameInfo.CropW = (mfxU16)state->info.width;
    sdk->par.mfx.FrameInfo.CropH = (mfxU16)state->info.height;
    sdk->par.mfx.FrameInfo.FrameRateExtD = 1001;
    sdk->par.mfx.FrameInfo.FrameRateExtN = 30000;
    sdk->par.mfx.FrameInfo.PicStruct = MFX_PICSTRUCT_FIELD_TFF;
    sdk->par.mfx.FrameInfo.ChromaFormat = MFX_CHROMAFORMAT_YUV420;
    sdk->externalAlloc = 0;
    memset(&sdk->request, 0, sizeof(mfxFrameAllocRequest));

    sts = TwcMSDKApi_MFXVideoENCODE_QueryIOSurf(encoder->sdk->session, &encoder->sdk->par,
                                                &encoder->sdk->request);
    if (sts != MFX_ERR_NONE) {
        g_mutex_unlock(&encoder->encoder_lock);
        MSDKENC_LOG(GST_LEVEL_ERROR, NULL, 1282,
                    "Could not determine required number of buffers, sts=%d", sts);
        return FALSE;
    }

    sdk = encoder->sdk;
    if (sdk->frameAlloc.Alloc(sdk->frameAlloc.pthis, &sdk->request, &sdk->response) != MFX_ERR_NONE) {
        g_mutex_unlock(&encoder->encoder_lock);
        MSDKENC_LOG(GST_LEVEL_ERROR, NULL, 1292, "Could not allocate buffers\n");
        return FALSE;
    }

    sdk = encoder->sdk;
    sdk->encSurfaces = (mfxFrameSurface1 *)g_malloc(sizeof(mfxFrameSurface1)
                                                    * sdk->response.NumFrameActual);
    sdk = encoder->sdk;
    sdk->frameStore = (GstFrameInfo_t *)g_malloc(sizeof(GstFrameInfo_t)
                                                 * sdk->response.NumFrameActual);
    sdk = encoder->sdk;
    if (sdk->encSurfaces == NULL || sdk->frameStore == NULL) {
        g_mutex_unlock(&encoder->encoder_lock);
        MSDKENC_LOG(GST_LEVEL_ERROR, NULL, 1304, "Could not allocate surfaces\n");
        return FALSE;
    }
    memset(sdk->frameStore, 0, sizeof(GstFrameInfo_t) * sdk->response.NumFrameActual);

    sdk = encoder->sdk;
    for (j = 0; j < sdk->response.NumFrameActual; j++) {
        memset(&sdk->encSurfaces[j], 0, sizeof(mfxFrameSurface1));
        encoder->sdk->encSurfaces[j].Info = encoder->sdk->par.mfx.FrameInfo;
        sdk = encoder->sdk;
        if (sdk->externalAlloc != 0) {
            sdk->encSurfaces[j].Data.MemId = sdk->response.mids[j];
        } else {
            if (sdk->frameAlloc.Lock(sdk->frameAlloc.pthis, sdk->response.mids[j],
                                     &sdk->encSurfaces[j].Data) != MFX_ERR_NONE) {
                g_mutex_unlock(&encoder->encoder_lock);
                MSDKENC_LOG(GST_LEVEL_ERROR, NULL, 1334, "Could not configure surfaces\n");
                return FALSE;
            }
            sdk = encoder->sdk;
        }
    }

    sts = TwcMSDKApi_MFXVideoENCODE_Init(sdk->session, &sdk->par);
    if (sts == MFX_WRN_PARTIAL_ACCELERATION) {
        MSDKENC_LOG(GST_LEVEL_WARNING, NULL, 1347,
                    "Full acceleration is not being used for MSDK encoder\n");
    } else if (sts != MFX_ERR_NONE) {
        g_mutex_unlock(&encoder->encoder_lock);
        MSDKENC_LOG(GST_LEVEL_ERROR, NULL, 1353, "Could not initialize encoder\n");
        return FALSE;
    }

    memset(&par, 0, sizeof(par));
    sts = TwcMSDKApi_MFXVideoENCODE_GetVideoParam(encoder->sdk->session, &par);
    sdk = encoder->sdk;
    sdk->outBufferMaxBytes = 100 * encoder->rc_target_bitrate;
    if (sts == MFX_ERR_NONE)
        sdk->outBufferMaxBytes = par.mfx.BufferSizeInKB << 10;

    twc_msdk_enc_cc_init(encoder);   /* inlined in the binary */

    sdk->maxAsync = sdk->response.NumFrameActual;
    sdk->numAsync = 0;
    sdk->oldestIdx = 0;
    sdk->asyncBuffers = (TwcMSDKEncUserData *)g_malloc(sizeof(TwcMSDKEncUserData)
                                                        * sdk->maxAsync);
    sdk = encoder->sdk;
    if (sdk->asyncBuffers == NULL) {
        g_mutex_unlock(&encoder->encoder_lock);
        MSDKENC_LOG(GST_LEVEL_ERROR, NULL, 1388, "Could not initialize output resources\n");
        return FALSE;
    }
    for (i = 0; i < sdk->maxAsync; i++) {
        int max_bytes = sdk->outBufferMaxBytes;
        TwcMSDKEncUserData *ud;

        memset(&sdk->asyncBuffers[i], 0, sizeof(TwcMSDKEncUserData));
        ud = &encoder->sdk->asyncBuffers[i];
        ud->owner = encoder;
        ud->bs.MaxLength = max_bytes;
        ud->bs.Data = (mfxU8 *)g_malloc(max_bytes);
        sdk = encoder->sdk;
        if (sdk->asyncBuffers[i].bs.Data == NULL) {
            g_mutex_unlock(&encoder->encoder_lock);
            MSDKENC_LOG(GST_LEVEL_ERROR, NULL, 1403, "Could not initialize output buffers\n");
            return FALSE;
        }
    }

    caps = gst_caps_new_simple("video/mpeg",
                               "mpegversion", G_TYPE_INT, 2,
                               "systemstream", G_TYPE_BOOLEAN, FALSE,
                               NULL);
    encoder->inited = TRUE;
    if (encoder->input_state != NULL)
        gst_video_codec_state_unref(encoder->input_state);
    encoder->input_state = gst_video_codec_state_ref(state);
    g_mutex_unlock(&encoder->encoder_lock);

    gst_video_codec_state_unref(gst_video_encoder_set_output_state(video_encoder, caps, state));
    gst_video_encoder_negotiate(GST_VIDEO_ENCODER(encoder));
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : twc_msdk_enc_cc_init
 * ADDRESS  : 0x0047c4b4 .. 0x0047c576   (IDA ea 0x47c4b4; also inlined into
 *            twc_msdk_enc_set_format)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:518
 * SUMMARY  : set up the two caption payloads (payload Type 434 each) and
 *            attach them to encodeCtrl:
 *              (SD and SD608CC) or (HD and HD608CC)
 *                    -> payloads = [SCTE-20, SCTE-21], NumPayload 2;
 *              else 708CC -> payloads = [SCTE-21], NumPayload 1;
 *              else       -> encodeCtrl left without payloads.
 * ========================================================================= */
void twc_msdk_enc_cc_init(TwcMSDKEnc *twc_msdk_enc)
{
    MSDKRes_t *sdk = twc_msdk_enc->sdk;
    int vid_fmt;
    int user_data_opt;
    mfxU16 n;
    int idx;

    sdk->cc608Payload.Data    = (mfxU8 *)ccPlaceholderSCTE20;
    sdk->cc608Payload.NumBit  = 48;
    sdk->cc608Payload.Type    = 434;
    sdk->cc608Payload.BufSize = 6;
    sdk->cc708Payload.Data    = (mfxU8 *)ccPlaceholderSCTE21;
    sdk->cc708Payload.NumBit  = 544;
    sdk->cc708Payload.Type    = 434;
    sdk->cc708Payload.BufSize = 68;

    vid_fmt = twc_msdk_enc->vid_fmt;
    user_data_opt = twc_msdk_enc->user_data_opt;
    if (((vid_fmt & TwcMSDKEncVidFmt_SD) != 0 && (user_data_opt & TwcMSDKEncUserDataOpt_SD608CC) != 0)
        || ((vid_fmt & TwcMSDKEncVidFmt_HD) != 0 && (user_data_opt & TwcMSDKEncUserDataOpt_HD608CC) != 0)) {
        sdk->payloads[0] = &sdk->cc608Payload;
        n = 2;
        idx = 1;
    } else {
        if ((user_data_opt & TwcMSDKEncUserDataOpt_708CC) == 0)
            return;
        n = 1;
        idx = 0;
    }
    sdk->payloads[idx] = &sdk->cc708Payload;
    sdk->encodeCtrl.Payload = sdk->payloads;
    sdk->encodeCtrl.NumPayload = n;
}

/* ===========================================================================
 * FUNCTION : twc_msdkenc_install
 * ADDRESS  : 0x0047c578 .. 0x0047c5e3   (IDA ea 0x47c578)
 * SOURCE   : ../I2jGstLib/TwcMSDKEncoder.c:1864
 * SUMMARY  : register the static plugin "TwcMSDKEnc" (GStreamer 1.0).
 * ========================================================================= */
void twc_msdkenc_install(void)
{
    if (!gst_plugin_register_static(1, 0, "TwcMSDKEnc", "Encodes video wth Intel media SDK",
                                    twc_msdkenc_init, "0.0.1", "LGPL", "Twc",
                                    "http://weather.com/", "origin"))
        g_printerr("Failed to install TWCMSDKEnc\n");
}
