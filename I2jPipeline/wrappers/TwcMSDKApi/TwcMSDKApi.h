/* TwcMSDKApi.h -- TWC wrapper around the Intel Media SDK dispatcher.
 *
 * Reconstructed from TwcMSDKApi.dll (82,944 bytes, PE timestamp 0x56211EF2 =
 * 2015-10-16 15:59:46 UTC, MSVC 2010 linker 10.0, "Debug" configuration, PDB
 * C:\Users\I2Dev\.jenkins\jobs\I2JrPipeline\workspace\i2Jr\pc\src\apps\prod\gstreamer\BuildVs\Debug\TwcMSDKApi.pdb).
 * Identical bytes in the HD tree (G:\i2cards\...\I2JrPipeline) and on the Jr unit (E:).
 *
 * The DLL exists so that the MinGW/GCC-built I2JPipeline.exe can call the
 * Intel Media SDK, whose dispatcher (libmfx.lib) is an MSVC C++ static
 * library.  Every export is a one-line cdecl forwarder; see TwcMSDKApi.c.
 * Callers: Jr-only CUs ../I2jGstLib/TwcMsdk.c, TwcMSDKEncoder.c, TwcVideoScaler.c
 * (14 of the 20 exports are imported by the Jr I2jPipeline.exe).
 *
 * Types: with TWC_HAVE_INTEL_MEDIA_SDK the real SDK headers (../IntelMediaSdk/include,
 * the path recorded in the DWARF of I2jPipeline.exe) are used; otherwise the DWARF
 * layout reconstruction wrappers/boundary/mfx_dwarf.h.
 */
#ifndef TWC_MSDK_API_H
#define TWC_MSDK_API_H

#ifdef TWC_HAVE_INTEL_MEDIA_SDK
#include <mfxvideo.h>
#else
#include <stddef.h>
#include "../boundary/mfx_dwarf.h"
/* Not described by the DWARF (the pipeline never dereferences them); from the
 * public Media SDK API 1.x headers.  INFERRED: SDK 2014 headers (API 1.8-1.10). */
typedef int mfxI32;
typedef mfxI32 mfxIMPL;
typedef struct _mfxVPPStat mfxVPPStat;            /* opaque here */
typedef struct _mfxExtVppAuxData mfxExtVppAuxData; /* opaque here */
#endif

#ifdef TWC_MSDK_API_EXPORTS
#define TWC_MSDK_API __declspec(dllexport)
#else
#define TWC_MSDK_API __declspec(dllimport)
#endif

#ifdef __cplusplus
extern "C" {
#endif
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXClose(mfxSession session);  /* @1 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXInit(mfxIMPL impl, mfxVersion *ver, mfxSession *session);  /* @2 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXQueryIMPL(mfxSession session, mfxIMPL *impl);  /* @3 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXQueryVersion(mfxSession session, mfxVersion *version);  /* @4 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoCORE_SetFrameAllocator(mfxSession session, mfxFrameAllocator *allocator);  /* @5 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoCORE_SyncOperation(mfxSession session, mfxSyncPoint syncp, mfxU32 wait);  /* @6 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoENCODE_Close(mfxSession session);  /* @7 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoENCODE_EncodeFrameAsync(mfxSession session, mfxEncodeCtrl *ctrl, mfxFrameSurface1 *surface, mfxBitstream *bs, mfxSyncPoint *syncp);  /* @8 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoENCODE_GetVideoParam(mfxSession session, mfxVideoParam *par);  /* @9 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoENCODE_Init(mfxSession session, mfxVideoParam *par);  /* @10 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoENCODE_Query(mfxSession session, mfxVideoParam *in, mfxVideoParam *out);  /* @11 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoENCODE_QueryIOSurf(mfxSession session, mfxVideoParam *par, mfxFrameAllocRequest *request);  /* @12 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoVPP_Close(mfxSession session);  /* @13 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoVPP_GetVPPStat(mfxSession session, mfxVPPStat *stat);  /* @14 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoVPP_GetVideoParam(mfxSession session, mfxVideoParam *par);  /* @15 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoVPP_Init(mfxSession session, mfxVideoParam *par);  /* @16 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoVPP_Query(mfxSession session, mfxVideoParam *in, mfxVideoParam *out);  /* @17 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoVPP_QueryIOSurf(mfxSession session, mfxVideoParam *par, mfxFrameAllocRequest request[2]);  /* @18 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoVPP_Reset(mfxSession session, mfxVideoParam *par);  /* @19 */
TWC_MSDK_API mfxStatus TwcMSDKApi_MFXVideoVPP_RunFrameVPPAsync(mfxSession session, mfxFrameSurface1 *in, mfxFrameSurface1 *out, mfxExtVppAuxData *aux, mfxSyncPoint *syncp);  /* @20 */

#ifdef __cplusplus
}
#endif
#endif /* TWC_MSDK_API_H */
