/* api_harness.c -- card-free behaviour checks of the wrapper DLLs, run once
 * against the original DLL directory and once against the rebuilt one; the
 * two transcripts are compared by run_wrapper_tests.py.
 *
 * usage: api_harness <dir> nielsen      Init + every Get/Set export, Stop/Push/Dump
 *                                       while not started (no SDK engine is created)
 *        api_harness <dir> dolby-query  udc_query / enc_query: vendor library
 *                                       version and copyright (original only)
 *        api_harness <dir> msdk-query   MFXInit(SOFTWARE) / QueryIMPL / QueryVersion /
 *                                       MFXClose (original: needs libmfxsw32.dll in <dir>)
 * Never calls TwcNielsenEnc_Start (the SDK would open its socket log) nor any
 * function that needs a card.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "../../wrappers/boundary/udc_api_dwarf.h"
#include "../../wrappers/boundary/enc_api_dwarf.h"

static HMODULE load(const char *dir, const char *name)
{
    char p[MAX_PATH];
    HMODULE h;
    SetDllDirectoryA(dir);
    snprintf(p, sizeof p, "%s\\%s", dir, name);
    h = LoadLibraryExA(p, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!h) { printf("LoadLibrary(%s) failed: %lu\n", p, GetLastError()); exit(2); }
    return h;
}
#define FN(h, T, n) T n = (T)GetProcAddress(h, #n); if (!n) { printf("missing %s\n", #n); return 2; }

typedef void *(*init_t)(void);
typedef int (*get_t)(void *);
typedef void (*set_t)(void *, int);
typedef void (*setsid_t)(void *, int, const char *, int);
typedef void (*getsid_t)(void *, int *, char *, int *);
typedef void (*fmt_t)(void *, int);
typedef void (*v_t)(void *);
typedef void (*push_t)(void *, void *, int);

static int nielsen(const char *dir)
{
    HMODULE h = load(dir, "TwcNielsenApi.dll");
    int sid, isFd, v;
    char chk[8];
    FN(h, init_t, TwcNielsenEnc_Init) FN(h, get_t, TwcNielsenEnc_GetEncOpts)
    FN(h, get_t, TwcNielsenEnc_GetInsertionMode) FN(h, get_t, TwcNielsenEnc_GetNumChans)
    FN(h, get_t, TwcNielsenEnc_GetTime) FN(h, get_t, TwcNielsenEnc_GetTimeCodeType)
    FN(h, getsid_t, TwcNielsenEnc_GetSid) FN(h, setsid_t, TwcNielsenEnc_SetSid)
    FN(h, set_t, TwcNielsenEnc_SetEncOpts) FN(h, set_t, TwcNielsenEnc_SetInsertionMode)
    FN(h, set_t, TwcNielsenEnc_SetNumChans) FN(h, set_t, TwcNielsenEnc_SetTime)
    FN(h, set_t, TwcNielsenEnc_SetTimeCodeType) FN(h, fmt_t, TwcNielsenEnc_SetSampleFormat)
    FN(h, v_t, TwcNielsenEnc_Stop) FN(h, v_t, TwcNielsenEnc_Dump) FN(h, push_t, TwcNielsenEnc_Push)
    void *e = TwcNielsenEnc_Init();
    printf("init: enc!=NULL %d\n", e != NULL);
#define DUMP(tag) do { \
        memset(chk, 0, sizeof chk); TwcNielsenEnc_GetSid(e, &sid, chk, &isFd); \
        printf("%-22s encopts=%d ins=%d chans=%d time=%d tctype=%d sid=%d check=\"%s\" isFd=%d\n", tag, \
               TwcNielsenEnc_GetEncOpts(e), TwcNielsenEnc_GetInsertionMode(e), \
               TwcNielsenEnc_GetNumChans(e), TwcNielsenEnc_GetTime(e), \
               TwcNielsenEnc_GetTimeCodeType(e), sid, chk, isFd); } while (0)
    DUMP("defaults");
    for (v = -1; v <= 4; v++) { TwcNielsenEnc_SetEncOpts(e, v); printf("SetEncOpts(%d) -> %d\n", v, TwcNielsenEnc_GetEncOpts(e)); }
    for (v = -1; v <= 3; v++) { TwcNielsenEnc_SetInsertionMode(e, v); printf("SetInsertionMode(%d) -> %d\n", v, TwcNielsenEnc_GetInsertionMode(e)); }
    for (v = 0; v <= 8; v += 2) { TwcNielsenEnc_SetNumChans(e, v); printf("SetNumChans(%d) -> %d\n", v, TwcNielsenEnc_GetNumChans(e)); }
    TwcNielsenEnc_SetNumChans(e, 70000); printf("SetNumChans(70000) -> %d\n", TwcNielsenEnc_GetNumChans(e));
    for (v = 0; v <= 4; v++) { TwcNielsenEnc_SetTimeCodeType(e, v); printf("SetTimeCodeType(%d) -> %d\n", v, TwcNielsenEnc_GetTimeCodeType(e)); }
    TwcNielsenEnc_SetTime(e, 123456789); printf("SetTime -> %d\n", TwcNielsenEnc_GetTime(e));
    TwcNielsenEnc_SetSampleFormat(e, 2); TwcNielsenEnc_SetSampleFormat(e, 4);
    TwcNielsenEnc_SetSid(e, 1234, "XY", 0); DUMP("SetSid(1234,XY,0)");
    TwcNielsenEnc_SetSid(e, 70001, "Z\0\0", 5); DUMP("SetSid(70001,Z,5)");
    TwcNielsenEnc_SetSid(e, 42, "ABC", 1); DUMP("SetSid(42,ABC,1)");
    TwcNielsenEnc_Stop(e);
    TwcNielsenEnc_Push(e, chk, 1);
    printf("Dump (not started):\n"); fflush(stdout);
    TwcNielsenEnc_Dump(e); fflush(stdout);
    printf("end\n");
    return 0;
}

typedef int (*uq_t)(ddpi_udc_query_op *);
typedef int (*eq_t)(ddpi_enc_query_op *);

static int dolby(const char *dir)
{
    HMODULE hd = load(dir, "TwcDolbyDecoderApi.dll"), he = load(dir, "TwcDolbyEncoderApi.dll");
    ddpi_udc_query_op uq;
    ddpi_enc_query_op eq;
    int r;
    FN(hd, uq_t, TwcDolbyDecoderApi_udc_query) FN(he, eq_t, TwcDolbyEncoderApi_enc_query)
    memset(&uq, 0, sizeof uq);
    r = TwcDolbyDecoderApi_udc_query(&uq);
    printf("udc_query rc=%d version=%u.%u.%u delaysamples=%u debug_build=%d license_required=%d\n",
           r, uq.version_major, uq.version_minor, uq.version_update, uq.delaysamples, uq.debug_build, uq.license_required);
    printf("  backend_name=\"%.32s\" di_version=\"%.10s\"\n  compiler_ver=\"%.128s\"\n  defines=\"%.256s\"\n",
           uq.backend_name, uq.di_version, uq.compiler_ver, uq.defines);
    printf("  copyright=\"%s\"\n", uq.p_copyright ? uq.p_copyright : "(null)");
    memset(&eq, 0, sizeof eq);
    r = TwcDolbyEncoderApi_enc_query(&eq);
    printf("enc_query rc=%d version=%d.%d.%d num_pools=%d max_pgms=%d configflags=0x%X defaultmode=%d\n",
           r, eq.version_major, eq.version_minor, eq.version_update, eq.num_pools, eq.max_pgms, eq.configflags, eq.defaultmode);
    printf("  copyright=\"%s\"\n", eq.p_copyright ? eq.p_copyright : "(null)");
    return 0;
}

typedef int (*mfxinit_t)(int, unsigned short *, void **);
typedef int (*mfxq_t)(void *, int *);
typedef int (*mfxv_t)(void *, unsigned short *);
typedef int (*mfxc_t)(void *);

static int msdk(const char *dir)
{
    HMODULE h = load(dir, "TwcMSDKApi.dll");
    unsigned short ver[2] = { 0, 1 }, got[2] = { 0, 0 };   /* {Minor, Major} = 1.0 */
    void *s = NULL;
    int impl = -1, r;
    FN(h, mfxinit_t, TwcMSDKApi_MFXInit) FN(h, mfxq_t, TwcMSDKApi_MFXQueryIMPL)
    FN(h, mfxv_t, TwcMSDKApi_MFXQueryVersion) FN(h, mfxc_t, TwcMSDKApi_MFXClose)
    r = TwcMSDKApi_MFXInit(1 /* MFX_IMPL_SOFTWARE */, ver, &s);
    printf("MFXInit(SOFTWARE, 1.0) rc=%d session!=NULL %d\n", r, s != NULL);
    if (r == 0) {
        printf("MFXQueryIMPL rc=%d impl=0x%X\n", TwcMSDKApi_MFXQueryIMPL(s, &impl), impl);
        printf("MFXQueryVersion rc=%d version=%u.%u\n", TwcMSDKApi_MFXQueryVersion(s, got), got[1], got[0]);
        printf("MFXClose rc=%d\n", TwcMSDKApi_MFXClose(s));
    }
    return 0;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc != 3) { fprintf(stderr, "usage: %s <dir> nielsen|dolby-query|msdk-query\n", argv[0]); return 2; }
    if (!strcmp(argv[2], "nielsen")) return nielsen(argv[1]);
    if (!strcmp(argv[2], "dolby-query")) return dolby(argv[1]);
    if (!strcmp(argv[2], "msdk-query")) return msdk(argv[1]);
    return 2;
}
