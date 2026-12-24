/* TwcMSDKApi vendor stub -- NOT Intel code.  Every dispatcher entry point
 * returns MFX_ERR_UNSUPPORTED.  Linked only in the VerifyStub configuration so
 * the TWC wrapper can be built and its export table compared without the
 * Intel Media SDK (libmfx.lib).  See docs/WRAPPERS.md. */
#include "../TwcMSDKApi/TwcMSDKApi.h"

mfxStatus MFXClose(mfxSession session)
{
    (void)session;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXInit(mfxIMPL impl, mfxVersion *ver, mfxSession *session)
{
    (void)impl; (void)ver; (void)session;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXQueryIMPL(mfxSession session, mfxIMPL *impl)
{
    (void)session; (void)impl;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXQueryVersion(mfxSession session, mfxVersion *version)
{
    (void)session; (void)version;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoCORE_SetFrameAllocator(mfxSession session, mfxFrameAllocator *allocator)
{
    (void)session; (void)allocator;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoCORE_SyncOperation(mfxSession session, mfxSyncPoint syncp, mfxU32 wait)
{
    (void)session; (void)syncp; (void)wait;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoENCODE_Close(mfxSession session)
{
    (void)session;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoENCODE_EncodeFrameAsync(mfxSession session, mfxEncodeCtrl *ctrl, mfxFrameSurface1 *surface, mfxBitstream *bs, mfxSyncPoint *syncp)
{
    (void)session; (void)ctrl; (void)surface; (void)bs; (void)syncp;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoENCODE_GetVideoParam(mfxSession session, mfxVideoParam *par)
{
    (void)session; (void)par;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoENCODE_Init(mfxSession session, mfxVideoParam *par)
{
    (void)session; (void)par;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoENCODE_Query(mfxSession session, mfxVideoParam *in, mfxVideoParam *out)
{
    (void)session; (void)in; (void)out;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoENCODE_QueryIOSurf(mfxSession session, mfxVideoParam *par, mfxFrameAllocRequest *request)
{
    (void)session; (void)par; (void)request;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoVPP_Close(mfxSession session)
{
    (void)session;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoVPP_GetVPPStat(mfxSession session, mfxVPPStat *stat)
{
    (void)session; (void)stat;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoVPP_GetVideoParam(mfxSession session, mfxVideoParam *par)
{
    (void)session; (void)par;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoVPP_Init(mfxSession session, mfxVideoParam *par)
{
    (void)session; (void)par;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoVPP_Query(mfxSession session, mfxVideoParam *in, mfxVideoParam *out)
{
    (void)session; (void)in; (void)out;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoVPP_QueryIOSurf(mfxSession session, mfxVideoParam *par, mfxFrameAllocRequest request[2])
{
    (void)session; (void)par; (void)request;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoVPP_Reset(mfxSession session, mfxVideoParam *par)
{
    (void)session; (void)par;
    return MFX_ERR_UNSUPPORTED;
}

mfxStatus MFXVideoVPP_RunFrameVPPAsync(mfxSession session, mfxFrameSurface1 *in, mfxFrameSurface1 *out, mfxExtVppAuxData *aux, mfxSyncPoint *syncp)
{
    (void)session; (void)in; (void)out; (void)aux; (void)syncp;
    return MFX_ERR_UNSUPPORTED;
}

