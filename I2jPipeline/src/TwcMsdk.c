/* ===========================================================================
 * TwcMsdk.c -- refined source reconstruction
 * Binary : I2JPipeline.exe build 'jr' (PE32 i386 MinGW/GCC 4.7.0, DWARF v2,
 *          base 0x400000), E:\Program Files (x86)\TWC\I2JrPipeline\I2jPipeline.exe,
 *          "Built Oct 16 2015 12:00:59"
 * CU     : ../I2jGstLib/TwcMsdk.c   (7 functions, 0x0047e1c8 .. 0x0047e581)
 *
 * JR BUILD ONLY.  This CU exists only in the Jr build; the HD build's DWARF
 * has no trace of it.  It is compiled only when I2J_BUILD_JR is set (the build
 * system selects the file -- include/I2jBuildConfig.h, I2J_HAVE_MSDK); the
 * source itself carries no #if for that.
 *
 * 6.15.1 (I2J_V615, jr615 build): TwcMsdkSession_Start logs
 * "MSDKVersion:%d.%d (%s)" (line-table row :172, between the rows of 6.14.1
 * :168 / :177 = 6.15.1 :170 / :179, so no net line added: INFERRED it
 * replaced a blank or commented-out line).  The line table also
 * shows 2 lines added inside TwcMsdkSession_EvalAdapter (its lines 79 / 82
 * become 80 / 84) with identical machine code (0x47e1c8 / 0x4802c0, 0x173
 * bytes each):
 * INFERRED blank or comment lines, not reproduced.
 *
 * PURPOSE: Intel Media SDK session helper shared by the "TwcMSDKEnc" encoder
 * (TwcMSDKEncoder.c) and the "twcvideoscaler" element (TwcVideoScaler.c).
 * All SDK calls go through the TWC wrapper DLL TwcMSDKApi.dll
 * (wrappers/TwcMSDKApi/TwcMSDKApi.h; the binary imports them as
 * _TwcMSDKApi_MFX*).  The requested API version is 1.7 (0x00010007).
 *
 * KEY STRUCTURES: MSDKAccel, TwcMsdkSession, TwcMsdkExtParams
 * (include/TwcMsdk.h).
 *
 * TRACEABILITY: raw Hex-Rays export decomp_raw/jr/TwcMsdk.c; types
 * include_raw/jr/types_twc.h; .ida/jr/cu_manifest.json.  Data recovered from
 * the binary: MSDKAccel_ToString table (CSWTCH_8 @ 0x4b2128) and
 * last_accelType's initial value -1 (.data 0x4950a0).
 * =========================================================================== */

#include <string.h>
#include <glib.h>
#include "TwcMsdk.h"
#include "I2jBuildConfig.h"
#if I2J_V615
#include <gst/gst.h>   /* 6.15.1 TwcMsdkSession_Start logs (GST_CAT_DEFAULT) */
#endif

/* mfxIMPL values used below (Intel Media SDK mfxvideo.h; not in the DWARF,
 * which only shows the integers).  INFERRED: names. */
#define TWC_MFX_IMPL_SOFTWARE   1
#define TWC_MFX_IMPL_HARDWARE   2
#define TWC_MFX_IMPL_HARDWARE2  5
#define TWC_MFX_IMPL_HARDWARE3  6
#define TWC_MFX_IMPL_HARDWARE4  7

/* Requested API version 1.7 (raw: ver.Version = 65543). */
#define TWC_MSDK_API_VERSION    0x00010007u

/* ===========================================================================
 * FUNCTION : TwcMsdkSession_EvalAdapter
 * ADDRESS  : 0x0047e1c8 .. 0x0047e33b   (IDA ea 0x47e1c8)
 * SOURCE   : ../I2jGstLib/TwcMsdk.c:12
 * SUMMARY  : diagnostic probe of one MSDKAccel: MFXInit with the matching
 *            MFX_IMPL, print the actual implementation and version, run
 *            MFXVideoENCODE_Query for MPEG-2 and close the session.  Prints
 *            "trying %s %x", "init returned %d", "TwcMsdk: actual impl=%X",
 *            "ver maj=%d, min=%d, ver=%X", "enc query sts=%d".  Always TRUE.
 * NOTE     : as in the binary, `impl` has no value for an out-of-range
 *            accelType and `sess.session` is not cleared before MFXInit.
 * ========================================================================= */
gboolean TwcMsdkSession_EvalAdapter(MSDKAccel accelType)
{
    mfxVersion     ver;
    mfxIMPL        impl;
    mfxIMPL        actualImpl;
    TwcMsdkSession sess;
    mfxVideoParam  out;
    mfxStatus      sts;

    ver.Version = TWC_MSDK_API_VERSION;
    switch (accelType) {
    case MSDKAccel_Hardware2: impl = TWC_MFX_IMPL_HARDWARE2; break;
    case MSDKAccel_Hardware1: impl = TWC_MFX_IMPL_HARDWARE;  break;
    case MSDKAccel_Hardware3: impl = TWC_MFX_IMPL_HARDWARE3; break;
    case MSDKAccel_Hardware4: impl = TWC_MFX_IMPL_HARDWARE4; break;
    case MSDKAccel_Software:  impl = TWC_MFX_IMPL_SOFTWARE;  break;
    default:                  break;   /* impl left unset (binary) */
    }
    g_printerr("trying %s %x\n", MSDKAccel_ToString(accelType), impl);
    sts = TwcMSDKApi_MFXInit(impl, &ver, &sess.session);
    g_printerr("init returned %d\n", sts);
    if (sess.session != NULL) {
        TwcMSDKApi_MFXQueryIMPL(sess.session, &actualImpl);
        g_printerr("TwcMsdk: actual impl=%X\n", actualImpl);
        TwcMSDKApi_MFXQueryVersion(sess.session, &ver);
        sess.msdkVer = ver;
        sess.msdkAccel = accelType;
        g_printerr("ver maj=%d, min=%d, ver=%X\n", ver.Major, ver.Minor, ver.Version);
        memset(&out, 0, sizeof(out));
        out.mfx.CodecId = MFX_CODEC_MPEG2;
        sts = TwcMSDKApi_MFXVideoENCODE_Query(sess.session, NULL, &out);
        g_printerr("enc query sts=%d\n", sts);
        TwcMSDKApi_MFXClose(sess.session);
    }
    return TRUE;
}

/* ===========================================================================
 * FUNCTION : TwcMsdkSession_Start
 * ADDRESS  : 0x0047e33c .. 0x0047e49a   (IDA ea 0x47e33c)
 * SOURCE   : ../I2jGstLib/TwcMsdk.c:96
 * SUMMARY  : open an MSDK session into self.
 *            use_sw: MFX_IMPL_SOFTWARE only.
 *            otherwise: try the MSDKAccel values in enum order Hardware2,
 *            Hardware1, Hardware3, Hardware4, Software (MFX_IMPL 5, 2, 6, 7, 1)
 *            until MFXInit succeeds -- but once a previous call succeeded,
 *            every attempt uses the remembered last_accelType (function
 *            static, initially -1).  On success prints "TwcMsdk: actual
 *            impl=%X", stores the queried version and the accel type, and
 *            returns self->session != NULL; on failure closes and clears the
 *            session and returns FALSE.
 * NOTE     : with last_accelType >= 0 and MFXInit failing, the loop retries
 *            the same implementation until last_accelType + 1 > Software
 *            (i.e. only last_accelType == Software terminates) -- binary
 *            behaviour, kept.
 * ========================================================================= */
gboolean TwcMsdkSession_Start(TwcMsdkSession *self, gboolean use_sw)
{
    static int last_accelType = -1;   /* ../I2jGstLib/TwcMsdk.c:102, .data 0x4950a0 */
    mfxVersion ver;
    mfxIMPL    actualImpl;
    mfxIMPL    impl;
    MSDKAccel  accel;
    MSDKAccel  next;

    if (use_sw == 0) {
        next = MSDKAccel_Hardware2;
        for (;;) {
            accel = (last_accelType < 0) ? next : (MSDKAccel)last_accelType;
            ver.Version = TWC_MSDK_API_VERSION;
            switch (accel) {
            case MSDKAccel_Hardware2: impl = TWC_MFX_IMPL_HARDWARE2; break;
            case MSDKAccel_Hardware1: impl = TWC_MFX_IMPL_HARDWARE;  break;
            case MSDKAccel_Hardware3: impl = TWC_MFX_IMPL_HARDWARE3; break;
            case MSDKAccel_Hardware4: impl = TWC_MFX_IMPL_HARDWARE4; break;
            case MSDKAccel_Software:  impl = TWC_MFX_IMPL_SOFTWARE;  break;
            default:                  break;   /* not reachable: accel <= 4 */
            }
            if (TwcMSDKApi_MFXInit(impl, &ver, &self->session) == MFX_ERR_NONE)
                goto started;
            if (self->session != NULL)
                TwcMSDKApi_MFXClose(self->session);
            self->session = NULL;
            next = (MSDKAccel)(accel + 1);
            if (next > MSDKAccel_Software)
                return FALSE;
        }
    }

    ver.Version = TWC_MSDK_API_VERSION;
    if (TwcMSDKApi_MFXInit(TWC_MFX_IMPL_SOFTWARE, &ver, &self->session) != MFX_ERR_NONE) {
        if (self->session != NULL)
            TwcMSDKApi_MFXClose(self->session);
        self->session = NULL;
        return FALSE;
    }
    accel = MSDKAccel_Software;

started:
    TwcMSDKApi_MFXQueryIMPL(self->session, &actualImpl);
    g_printerr("TwcMsdk: actual impl=%X\n", actualImpl);
    TwcMSDKApi_MFXQueryVersion(self->session, &ver);
    self->msdkVer = ver;
    self->msdkAccel = accel;
    last_accelType = accel;
#if I2J_V615
    /* 6.15.1 TwcMsdkSession_Start 0x480434 (:98), DWARF line 172 (new;
     * logged line 173): GST_WARNING in the default category (import
     * GST_CAT_DEFAULT -- this CU has no category of its own), object NULL,
     * file "../I2jGstLib/TwcMsdk.c".  Both success paths. */
    if (GST_LEVEL_WARNING <= _gst_debug_min)
        gst_debug_log(GST_CAT_DEFAULT, GST_LEVEL_WARNING, "../I2jGstLib/TwcMsdk.c",
                      "TwcMsdkSession_Start", 173, NULL, "MSDKVersion:%d.%d (%s)",
                      ver.Major, ver.Minor, MSDKAccel_ToString(accel));
#endif
    return self->session != NULL;
}

/* ===========================================================================
 * FUNCTION : TwcMsdkExtParams_Init
 * ADDRESS  : 0x0047e49c .. 0x0047e4ac   (IDA ea 0x47e49c)
 * SOURCE   : ../I2jGstLib/TwcMsdk.c:186
 * SUMMARY  : zero the ext-buffer builder.
 * ========================================================================= */
void TwcMsdkExtParams_Init(TwcMsdkExtParams *self)
{
    memset(self, 0, sizeof(TwcMsdkExtParams));
}

/* ===========================================================================
 * FUNCTION : TwcMsdkExtParams_DoUse
 * ADDRESS  : 0x0047e4ac .. 0x0047e4be   (IDA ea 0x47e4ac)
 * SOURCE   : ../I2jGstLib/TwcMsdk.c:194
 * SUMMARY  : append an algorithm id to the DOUSE list (no bounds check; the
 *            table holds 8).
 * ========================================================================= */
void TwcMsdkExtParams_DoUse(TwcMsdkExtParams *self, mfxU32 id)
{
    self->tabDoUseAlg[self->n_do_use++] = id;
}

/* ===========================================================================
 * FUNCTION : TwcMsdkExtParams_DoNotUse
 * ADDRESS  : 0x0047e4c0 .. 0x0047e4d4   (IDA ea 0x47e4c0)
 * SOURCE   : ../I2jGstLib/TwcMsdk.c:202
 * SUMMARY  : append an algorithm id to the DONOTUSE list (no bounds check).
 * ========================================================================= */
void TwcMsdkExtParams_DoNotUse(TwcMsdkExtParams *self, mfxU32 id)
{
    self->tabDoNotUseAlg[self->n_do_not_use++] = id;
}

/* ===========================================================================
 * FUNCTION : TwcMsdkExtParams_NewBuffer
 * ADDRESS  : 0x0047e4d4 .. 0x0047e503   (IDA ea 0x47e4d4)
 * SOURCE   : ../I2jGstLib/TwcMsdk.c:210
 * SUMMARY  : allocate a zeroed ext buffer of `size` bytes, fill its header
 *            (BufferId = id, BufferSz = size) and append it to ext_bufs.
 *            Also inlined into TwcMsdkExtParams_Finish (DW_AT_inline 1).
 * ========================================================================= */
mfxExtBuffer *TwcMsdkExtParams_NewBuffer(TwcMsdkExtParams *self, mfxU32 id, int size)
{
    mfxExtBuffer *buf = (mfxExtBuffer *)g_malloc0(size);

    buf->BufferId = id;
    buf->BufferSz = size;
    self->ext_bufs[self->n_bufs++] = buf;
    return buf;
}

/* ===========================================================================
 * FUNCTION : TwcMsdkExtParams_Finish
 * ADDRESS  : 0x0047e504 .. 0x0047e581   (IDA ea 0x47e504)
 * SOURCE   : ../I2jGstLib/TwcMsdk.c:226
 * SUMMARY  : turn the collected id lists into MFX_EXTBUFF_VPP_DOUSE
 *            (0x45535544) / MFX_EXTBUFF_VPP_DONOTUSE (0x4553554E) buffers of
 *            16 bytes pointing at tabDoUseAlg / tabDoNotUseAlg.  (Raw stores
 *            AlgList before NumAlg; same here.)
 * ========================================================================= */
void TwcMsdkExtParams_Finish(TwcMsdkExtParams *self)
{
    if (self->n_do_use != 0) {
        mfxExtVPPDoUse *du = (mfxExtVPPDoUse *)TwcMsdkExtParams_NewBuffer(
            self, MFX_EXTBUFF_VPP_DOUSE, sizeof(mfxExtVPPDoUse));
        du->AlgList = self->tabDoUseAlg;
        du->NumAlg = self->n_do_use;
    }
    if (self->n_do_not_use != 0) {
        mfxExtVPPDoNotUse *dnu = (mfxExtVPPDoNotUse *)TwcMsdkExtParams_NewBuffer(
            self, MFX_EXTBUFF_VPP_DONOTUSE, sizeof(mfxExtVPPDoNotUse));
        dnu->AlgList = self->tabDoNotUseAlg;
        dnu->NumAlg = self->n_do_not_use;
    }
}
