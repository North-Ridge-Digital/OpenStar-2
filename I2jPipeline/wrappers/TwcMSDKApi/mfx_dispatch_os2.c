/* mfx_dispatch_os2.c -- our own Media SDK dispatcher for TwcMSDKApi (OwnDispatch build).
 *
 * The stock TwcMSDKApi.dll links Intel's dispatcher (libmfx.lib, Media SDK 2014/2015: classes
 * MFX::MFXPluginsInHive / MFXPluginsInFS, D3D9Device / DXGI1Device, registry
 * Software\Intel\MediaSDK\Dispatch, plugin.cfg).  That library is vendor code and is not on the
 * unit; this file replaces it for the 20 entry points the wrapper forwards, written from the
 * public MFX API (mfxsession.h / mfxvideo.h), not from the vendor code.
 *
 * Library search, in the dispatcher's order (MFX_CURRENT_USER_KEY, MFX_LOCAL_MACHINE_KEY,
 * MFX_APP_FOLDER):
 *   1. HKCU then HKLM Software\Intel\MediaSDK\Dispatch\<any subkey> with values Path (REG_SZ),
 *      APIVersion, Merit, VendorID, DeviceID (DWORD): software entries have VendorID/DeviceID 0,
 *      hardware entries VendorID 0x8086; within a hive, higher Merit first.  (A 32-bit process
 *      sees HKLM\SOFTWARE\WOW6432Node through registry redirection, as the original did.)
 *   2. the folder of the process executable: libmfxsw32.dll / libmfxhw32.dll;
 *   3. the bare library name through the standard DLL search order (PATH).
 * The first library whose own MFXInit succeeds owns the session.
 * impl base type -> library: SOFTWARE -> sw; HARDWARE, HARDWARE_ANY, HARDWARE2..4 -> hw;
 * AUTO / AUTO_ANY -> hw first, then sw.  The impl value (with its VIA bits) is passed unchanged.
 * Not reproduced (unused by I2JPipeline): plugin loading (Software\Intel\MediaSDK\Plugin,
 * plugin.cfg), the audio library, adapter DeviceID matching through D3D9/DXGI (any Intel
 * hardware entry is accepted).
 *
 * The session handed back is our handle; every other entry point unwraps it.
 */
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "TwcMSDKApi.h"

#define MFX_ERR_NONE            0
#define MFX_ERR_NULL_PTR       (-2)
#define MFX_ERR_UNSUPPORTED    (-3)
#define MFX_ERR_INVALID_HANDLE (-6)
#define IMPL_BASE(i)  ((i) & 0xFF)
enum { IMPL_AUTO = 0, IMPL_SOFTWARE = 1, IMPL_HARDWARE = 2, IMPL_AUTO_ANY = 3, IMPL_HARDWARE_ANY = 4,
       IMPL_HARDWARE2 = 5, IMPL_HARDWARE3 = 6, IMPL_HARDWARE4 = 7 };

typedef mfxStatus (*fn_t)();     /* called with the real session + the caller's arguments */
enum { F_Init, F_Close, F_QueryIMPL, F_QueryVersion, F_SetFrameAllocator, F_SyncOperation,
       F_ENC_Close, F_ENC_EncodeFrameAsync, F_ENC_GetVideoParam, F_ENC_Init, F_ENC_Query, F_ENC_QueryIOSurf,
       F_VPP_Close, F_VPP_GetVPPStat, F_VPP_GetVideoParam, F_VPP_Init, F_VPP_Query, F_VPP_QueryIOSurf,
       F_VPP_Reset, F_VPP_RunFrameVPPAsync, F_COUNT };
static const char *const fn_names[F_COUNT] = {
    "MFXInit", "MFXClose", "MFXQueryIMPL", "MFXQueryVersion", "MFXVideoCORE_SetFrameAllocator",
    "MFXVideoCORE_SyncOperation", "MFXVideoENCODE_Close", "MFXVideoENCODE_EncodeFrameAsync",
    "MFXVideoENCODE_GetVideoParam", "MFXVideoENCODE_Init", "MFXVideoENCODE_Query", "MFXVideoENCODE_QueryIOSurf",
    "MFXVideoVPP_Close", "MFXVideoVPP_GetVPPStat", "MFXVideoVPP_GetVideoParam", "MFXVideoVPP_Init",
    "MFXVideoVPP_Query", "MFXVideoVPP_QueryIOSurf", "MFXVideoVPP_Reset", "MFXVideoVPP_RunFrameVPPAsync" };

#define HANDLE_MAGIC 0x4F53324Du  /* 'OS2M' */
typedef struct {
    DWORD magic;
    HMODULE lib;
    mfxSession real;
    fn_t fn[F_COUNT];
} DISP;

typedef struct { WCHAR path[MAX_PATH]; DWORD merit; } CAND;

static int cmp_merit(const void *a, const void *b)
{
    DWORD x = ((const CAND *)a)->merit, y = ((const CAND *)b)->merit;
    return x < y ? 1 : x > y ? -1 : 0;
}

static DWORD reg_dword(HKEY k, const WCHAR *name, DWORD def)
{
    DWORD v, sz = sizeof v, type;
    return RegQueryValueExW(k, name, NULL, &type, (BYTE *)&v, &sz) == ERROR_SUCCESS && type == REG_DWORD ? v : def;
}

/* registry candidates of one hive for software (hw == 0) or Intel hardware (hw == 1) */
static int reg_candidates(HKEY root, int hw, CAND *out, int max)
{
    HKEY disp;
    int n = 0;
    DWORD i;
    if (RegOpenKeyExW(root, L"Software\\Intel\\MediaSDK\\Dispatch", 0, KEY_READ, &disp) != ERROR_SUCCESS) return 0;
    for (i = 0; n < max; i++) {
        WCHAR sub[256];
        DWORD len = 256, type, sz;
        HKEY k;
        if (RegEnumKeyExW(disp, i, sub, &len, NULL, NULL, NULL, NULL) != ERROR_SUCCESS) break;
        if (RegOpenKeyExW(disp, sub, 0, KEY_READ, &k) != ERROR_SUCCESS) continue;
        sz = sizeof out[n].path;
        if (RegQueryValueExW(k, L"Path", NULL, &type, (BYTE *)out[n].path, &sz) == ERROR_SUCCESS && type == REG_SZ) {
            DWORD vendor = reg_dword(k, L"VendorID", 0), device = reg_dword(k, L"DeviceID", 0);
            out[n].path[MAX_PATH - 1] = 0;
            out[n].merit = reg_dword(k, L"Merit", 0);
            if (hw ? vendor == 0x8086 : (vendor == 0 && device == 0)) n++;
        }
        RegCloseKey(k);
    }
    RegCloseKey(disp);
    qsort(out, n, sizeof *out, cmp_merit);
    return n;
}

static int app_folder(const WCHAR *lib, CAND *out)
{
    WCHAR *slash;
    if (!GetModuleFileNameW(NULL, out->path, MAX_PATH)) return 0;
    slash = wcsrchr(out->path, L'\\');
    if (!slash || (size_t)(slash + 1 - out->path) + wcslen(lib) >= MAX_PATH) return 0;
    wcscpy(slash + 1, lib);
    out->merit = 0;
    return 1;
}

static mfxStatus try_lib(const WCHAR *path, mfxIMPL impl, mfxVersion *ver, DISP **res)
{
    DISP *d;
    mfxStatus sts;
    int i;
    HMODULE m = LoadLibraryExW(path, NULL, 0);
    if (!m) return MFX_ERR_UNSUPPORTED;
    d = (DISP *)calloc(1, sizeof *d);
    if (!d) { FreeLibrary(m); return MFX_ERR_UNSUPPORTED; }
    for (i = 0; i < F_COUNT; i++) d->fn[i] = (fn_t)GetProcAddress(m, fn_names[i]);
    if (!d->fn[F_Init] || !d->fn[F_Close]) { free(d); FreeLibrary(m); return MFX_ERR_UNSUPPORTED; }
    sts = d->fn[F_Init](impl, ver, &d->real);
    if (sts < MFX_ERR_NONE) { free(d); FreeLibrary(m); return sts; }
    d->magic = HANDLE_MAGIC;
    d->lib = m;
    *res = d;
    return sts;
}

static mfxStatus search(int hw, mfxIMPL impl, mfxVersion *ver, DISP **res)
{
    static const HKEY roots[2] = { HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE };
    CAND c[16];
    mfxStatus sts, last = MFX_ERR_UNSUPPORTED;
    int r, i, n;
    for (r = 0; r < 2; r++) {
        n = reg_candidates(roots[r], hw, c, 16);
        for (i = 0; i < n; i++)
            if ((sts = try_lib(c[i].path, impl, ver, res)) >= MFX_ERR_NONE) return sts; else last = sts;
    }
    if (app_folder(hw ? L"libmfxhw32.dll" : L"libmfxsw32.dll", c)) {
        if ((sts = try_lib(c[0].path, impl, ver, res)) >= MFX_ERR_NONE) return sts;
        last = sts;
    }
    /* last: the bare name through the standard DLL search order (PATH), as the dispatcher's
     * default-library step does */
    if ((sts = try_lib(hw ? L"libmfxhw32.dll" : L"libmfxsw32.dll", impl, ver, res)) >= MFX_ERR_NONE) return sts;
    return sts == MFX_ERR_UNSUPPORTED ? last : sts;
}

mfxStatus MFXInit(mfxIMPL impl, mfxVersion *ver, mfxSession *session)
{
    DISP *d = NULL;
    mfxStatus sts;
    int base = IMPL_BASE(impl);
    if (!session) return MFX_ERR_NULL_PTR;
    *session = NULL;
    switch (base) {
    case IMPL_SOFTWARE: sts = search(0, impl, ver, &d); break;
    case IMPL_HARDWARE: case IMPL_HARDWARE_ANY: case IMPL_HARDWARE2: case IMPL_HARDWARE3: case IMPL_HARDWARE4:
        sts = search(1, impl, ver, &d); break;
    case IMPL_AUTO: case IMPL_AUTO_ANY:
        sts = search(1, impl, ver, &d);
        if (sts < MFX_ERR_NONE) sts = search(0, impl, ver, &d);
        break;
    default: return MFX_ERR_UNSUPPORTED;
    }
    if (sts >= MFX_ERR_NONE) *session = (mfxSession)d;
    return sts;
}

static DISP *unwrap(mfxSession s)
{
    DISP *d = (DISP *)s;
    return d && d->magic == HANDLE_MAGIC ? d : NULL;
}

mfxStatus MFXClose(mfxSession session)
{
    DISP *d = unwrap(session);
    mfxStatus sts;
    if (!d) return MFX_ERR_INVALID_HANDLE;
    sts = d->fn[F_Close](d->real);
    if (sts >= MFX_ERR_NONE) {
        d->magic = 0;
        FreeLibrary(d->lib);
        free(d);
    }
    return sts;
}

#define FWD(F, name, params, args)                               \
    mfxStatus name params                                        \
    {                                                            \
        DISP *d = unwrap(session);                               \
        if (!d) return MFX_ERR_INVALID_HANDLE;                   \
        if (!d->fn[F]) return MFX_ERR_UNSUPPORTED;               \
        return d->fn[F] args;                                    \
    }

FWD(F_QueryIMPL, MFXQueryIMPL, (mfxSession session, mfxIMPL *impl), (d->real, impl))
FWD(F_QueryVersion, MFXQueryVersion, (mfxSession session, mfxVersion *version), (d->real, version))
FWD(F_SetFrameAllocator, MFXVideoCORE_SetFrameAllocator, (mfxSession session, mfxFrameAllocator *a), (d->real, a))
FWD(F_SyncOperation, MFXVideoCORE_SyncOperation, (mfxSession session, mfxSyncPoint syncp, mfxU32 wait), (d->real, syncp, wait))
FWD(F_ENC_Close, MFXVideoENCODE_Close, (mfxSession session), (d->real))
FWD(F_ENC_EncodeFrameAsync, MFXVideoENCODE_EncodeFrameAsync,
    (mfxSession session, mfxEncodeCtrl *ctrl, mfxFrameSurface1 *surface, mfxBitstream *bs, mfxSyncPoint *syncp),
    (d->real, ctrl, surface, bs, syncp))
FWD(F_ENC_GetVideoParam, MFXVideoENCODE_GetVideoParam, (mfxSession session, mfxVideoParam *par), (d->real, par))
FWD(F_ENC_Init, MFXVideoENCODE_Init, (mfxSession session, mfxVideoParam *par), (d->real, par))
FWD(F_ENC_Query, MFXVideoENCODE_Query, (mfxSession session, mfxVideoParam *in, mfxVideoParam *out), (d->real, in, out))
FWD(F_ENC_QueryIOSurf, MFXVideoENCODE_QueryIOSurf, (mfxSession session, mfxVideoParam *par, mfxFrameAllocRequest *req),
    (d->real, par, req))
FWD(F_VPP_Close, MFXVideoVPP_Close, (mfxSession session), (d->real))
FWD(F_VPP_GetVPPStat, MFXVideoVPP_GetVPPStat, (mfxSession session, mfxVPPStat *stat), (d->real, stat))
FWD(F_VPP_GetVideoParam, MFXVideoVPP_GetVideoParam, (mfxSession session, mfxVideoParam *par), (d->real, par))
FWD(F_VPP_Init, MFXVideoVPP_Init, (mfxSession session, mfxVideoParam *par), (d->real, par))
FWD(F_VPP_Query, MFXVideoVPP_Query, (mfxSession session, mfxVideoParam *in, mfxVideoParam *out), (d->real, in, out))
FWD(F_VPP_QueryIOSurf, MFXVideoVPP_QueryIOSurf, (mfxSession session, mfxVideoParam *par, mfxFrameAllocRequest request[2]),
    (d->real, par, request))
FWD(F_VPP_Reset, MFXVideoVPP_Reset, (mfxSession session, mfxVideoParam *par), (d->real, par))
FWD(F_VPP_RunFrameVPPAsync, MFXVideoVPP_RunFrameVPPAsync,
    (mfxSession session, mfxFrameSurface1 *in, mfxFrameSurface1 *out, mfxExtVppAuxData *aux, mfxSyncPoint *syncp),
    (d->real, in, out, aux, syncp))
