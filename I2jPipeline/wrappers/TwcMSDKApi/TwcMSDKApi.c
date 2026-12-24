/* TwcMSDKApi.c -- forwarders TwcMSDKApi_<fn> -> Intel Media SDK <fn>.
 *
 * Every export of the original DLL is an incremental-link thunk (JMP) to a
 * body of the same shape (MSVC 2010 /Od /RTC1, verified with capstone, see
 * docs/WRAPPERS.md):  push the caller's arguments in order, call the SDK
 * dispatcher entry point through its own ILT thunk, add esp, _RTC_CheckEsp, ret.
 * Nothing else happens in TWC code: the remaining ~76 KB of .text is the
 * statically linked Intel Media SDK dispatcher (libmfx.lib: MFX::MFXPluginsInHive,
 * MFX::MFXPluginsInFS, D3D9Device/DXGI1Device, registry
 * Software\Intel\MediaSDK\Dispatch, loads libmfxhw32.dll / libmfxsw32.dll)
 * plus MSVCR100 start-up code.  That part is vendor code and is not
 * reconstructed; it is linked from the SDK's libmfx.lib, or from
 * wrappers/vendor_stubs/mfx_stub.c for export/ABI verification builds.
 *
 * Per function: export-table entry (an ILT JMP thunk), the forwarder body it
 * jumps to, and the vendor function the body calls (image base 0x10000000).
 */
#define TWC_MSDK_API_EXPORTS
#include "TwcMSDKApi.h"

#ifndef TWC_HAVE_INTEL_MEDIA_SDK
/* Dispatcher entry points (mfxsession.h / mfxvideo.h); provided by libmfx.lib. */
mfxStatus MFXClose(mfxSession session);
mfxStatus MFXInit(mfxIMPL impl, mfxVersion *ver, mfxSession *session);
mfxStatus MFXQueryIMPL(mfxSession session, mfxIMPL *impl);
mfxStatus MFXQueryVersion(mfxSession session, mfxVersion *version);
mfxStatus MFXVideoCORE_SetFrameAllocator(mfxSession session, mfxFrameAllocator *allocator);
mfxStatus MFXVideoCORE_SyncOperation(mfxSession session, mfxSyncPoint syncp, mfxU32 wait);
mfxStatus MFXVideoENCODE_Close(mfxSession session);
mfxStatus MFXVideoENCODE_EncodeFrameAsync(mfxSession session, mfxEncodeCtrl *ctrl, mfxFrameSurface1 *surface, mfxBitstream *bs, mfxSyncPoint *syncp);
mfxStatus MFXVideoENCODE_GetVideoParam(mfxSession session, mfxVideoParam *par);
mfxStatus MFXVideoENCODE_Init(mfxSession session, mfxVideoParam *par);
mfxStatus MFXVideoENCODE_Query(mfxSession session, mfxVideoParam *in, mfxVideoParam *out);
mfxStatus MFXVideoENCODE_QueryIOSurf(mfxSession session, mfxVideoParam *par, mfxFrameAllocRequest *request);
mfxStatus MFXVideoVPP_Close(mfxSession session);
mfxStatus MFXVideoVPP_GetVPPStat(mfxSession session, mfxVPPStat *stat);
mfxStatus MFXVideoVPP_GetVideoParam(mfxSession session, mfxVideoParam *par);
mfxStatus MFXVideoVPP_Init(mfxSession session, mfxVideoParam *par);
mfxStatus MFXVideoVPP_Query(mfxSession session, mfxVideoParam *in, mfxVideoParam *out);
mfxStatus MFXVideoVPP_QueryIOSurf(mfxSession session, mfxVideoParam *par, mfxFrameAllocRequest request[2]);
mfxStatus MFXVideoVPP_Reset(mfxSession session, mfxVideoParam *par);
mfxStatus MFXVideoVPP_RunFrameVPPAsync(mfxSession session, mfxFrameSurface1 *in, mfxFrameSurface1 *out, mfxExtVppAuxData *aux, mfxSyncPoint *syncp);
#endif

/* @1  export thunk 0x100111A9 -> body 0x10012200; calls vendor 0x10012AF0 */
mfxStatus TwcMSDKApi_MFXClose(mfxSession session)
{
    return MFXClose(session);
}

/* @2  export thunk 0x10011546 -> body 0x100120F0; calls vendor 0x100142C0 */
mfxStatus TwcMSDKApi_MFXInit(mfxIMPL impl, mfxVersion *ver, mfxSession *session)
{
    return MFXInit(impl, ver, session);
}

/* @3  export thunk 0x10011613 -> body 0x10012250; calls vendor 0x10012C70 */
mfxStatus TwcMSDKApi_MFXQueryIMPL(mfxSession session, mfxIMPL *impl)
{
    return MFXQueryIMPL(session, impl);
}

/* @4  export thunk 0x10011492 -> body 0x10012150; calls vendor 0x10012CB0 */
mfxStatus TwcMSDKApi_MFXQueryVersion(mfxSession session, mfxVersion *version)
{
    return MFXQueryVersion(session, version);
}

/* @5  export thunk 0x10011703 -> body 0x100122B0; calls vendor 0x10012DE0 */
mfxStatus TwcMSDKApi_MFXVideoCORE_SetFrameAllocator(mfxSession session, mfxFrameAllocator *allocator)
{
    return MFXVideoCORE_SetFrameAllocator(session, allocator);
}

/* @6  export thunk 0x10011627 -> body 0x10012500; calls vendor 0x10012E70 */
mfxStatus TwcMSDKApi_MFXVideoCORE_SyncOperation(mfxSession session, mfxSyncPoint syncp, mfxU32 wait)
{
    return MFXVideoCORE_SyncOperation(session, syncp, wait);
}

/* @7  export thunk 0x100117CB -> body 0x100121B0; calls vendor 0x10012F60 */
mfxStatus TwcMSDKApi_MFXVideoENCODE_Close(mfxSession session)
{
    return MFXVideoENCODE_Close(session);
}

/* @8  export thunk 0x1001114A -> body 0x10012490; calls vendor 0x10012FF0 */
mfxStatus TwcMSDKApi_MFXVideoENCODE_EncodeFrameAsync(mfxSession session, mfxEncodeCtrl *ctrl, mfxFrameSurface1 *surface, mfxBitstream *bs, mfxSyncPoint *syncp)
{
    return MFXVideoENCODE_EncodeFrameAsync(session, ctrl, surface, bs, syncp);
}

/* @9  export thunk 0x1001151E -> body 0x10012430; calls vendor 0x10012F90 */
mfxStatus TwcMSDKApi_MFXVideoENCODE_GetVideoParam(mfxSession session, mfxVideoParam *par)
{
    return MFXVideoENCODE_GetVideoParam(session, par);
}

/* @10  export thunk 0x100113AC -> body 0x100123D0; calls vendor 0x10012F00 */
mfxStatus TwcMSDKApi_MFXVideoENCODE_Init(mfxSession session, mfxVideoParam *par)
{
    return MFXVideoENCODE_Init(session, par);
}

/* @11  export thunk 0x1001108C -> body 0x10012310; calls vendor 0x10012EA0 */
mfxStatus TwcMSDKApi_MFXVideoENCODE_Query(mfxSession session, mfxVideoParam *in, mfxVideoParam *out)
{
    return MFXVideoENCODE_Query(session, in, out);
}

/* @12  export thunk 0x10011839 -> body 0x10012370; calls vendor 0x10012ED0 */
mfxStatus TwcMSDKApi_MFXVideoENCODE_QueryIOSurf(mfxSession session, mfxVideoParam *par, mfxFrameAllocRequest *request)
{
    return MFXVideoENCODE_QueryIOSurf(session, par, request);
}

/* @13  export thunk 0x10011294 -> body 0x100126E0; calls vendor 0x100132F0 */
mfxStatus TwcMSDKApi_MFXVideoVPP_Close(mfxSession session)
{
    return MFXVideoVPP_Close(session);
}

/* @14  export thunk 0x10011825 -> body 0x10012790; calls vendor 0x10013350 */
mfxStatus TwcMSDKApi_MFXVideoVPP_GetVPPStat(mfxSession session, mfxVPPStat *stat)
{
    return MFXVideoVPP_GetVPPStat(session, stat);
}

/* @15  export thunk 0x1001100A -> body 0x10012730; calls vendor 0x10013320 */
mfxStatus TwcMSDKApi_MFXVideoVPP_GetVideoParam(mfxSession session, mfxVideoParam *par)
{
    return MFXVideoVPP_GetVideoParam(session, par);
}

/* @16  export thunk 0x1001155A -> body 0x10012620; calls vendor 0x10013290 */
mfxStatus TwcMSDKApi_MFXVideoVPP_Init(mfxSession session, mfxVideoParam *par)
{
    return MFXVideoVPP_Init(session, par);
}

/* @17  export thunk 0x100117C6 -> body 0x10012560; calls vendor 0x10013230 */
mfxStatus TwcMSDKApi_MFXVideoVPP_Query(mfxSession session, mfxVideoParam *in, mfxVideoParam *out)
{
    return MFXVideoVPP_Query(session, in, out);
}

/* @18  export thunk 0x100116EA -> body 0x100125C0; calls vendor 0x10013260 */
mfxStatus TwcMSDKApi_MFXVideoVPP_QueryIOSurf(mfxSession session, mfxVideoParam *par, mfxFrameAllocRequest request[2])
{
    return MFXVideoVPP_QueryIOSurf(session, par, request);
}

/* @19  export thunk 0x100117E4 -> body 0x10012680; calls vendor 0x100132C0 */
mfxStatus TwcMSDKApi_MFXVideoVPP_Reset(mfxSession session, mfxVideoParam *par)
{
    return MFXVideoVPP_Reset(session, par);
}

/* @20  export thunk 0x10011762 -> body 0x100127F0; calls vendor 0x10013380 */
mfxStatus TwcMSDKApi_MFXVideoVPP_RunFrameVPPAsync(mfxSession session, mfxFrameSurface1 *in, mfxFrameSurface1 *out, mfxExtVppAuxData *aux, mfxSyncPoint *syncp)
{
    return MFXVideoVPP_RunFrameVPPAsync(session, in, out, aux, syncp);
}
