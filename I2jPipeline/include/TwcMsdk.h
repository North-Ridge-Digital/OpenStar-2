/* ===========================================================================
 * TwcMsdk.h -- RECONSTRUCTED HEADER (DWARF of I2JPipeline.exe build 'jr';
 *              original header ../I2jGstLib/TwcMsdk.h).
 *
 * JR BUILD ONLY.  The CUs that use this header (TwcMsdk.c, TwcMSDKEncoder.c,
 * TwcVideoScaler.c) exist only in the Jr build ("Built Oct 16 2015 12:00:59",
 * E:\Program Files (x86)\TWC\I2JrPipeline\I2jPipeline.exe); the HD build's
 * DWARF has none of them.  The build system compiles them only when
 * I2J_BUILD_JR is set (include/I2jBuildConfig.h: I2J_HAVE_MSDK); nothing in
 * this header is conditional on that switch.
 *
 * Purpose
 * -------
 * Small shared layer over the Intel Media SDK (reached through the TWC
 * wrapper DLL TwcMSDKApi.dll, wrappers/TwcMSDKApi): open an MSDK session on
 * the first working adapter / implementation (TwcMsdkSession_Start), and build
 * the mfxExtBuffer list a VPP/ENCODE mfxVideoParam carries (TwcMsdkExtParams_*,
 * used by the "twcvideoscaler" element to switch off denoise/detail/procamp).
 *
 * Types
 * -----
 * The Intel Media SDK types come from wrappers/TwcMSDKApi/TwcMSDKApi.h: the
 * real SDK headers when TWC_HAVE_INTEL_MEDIA_SDK is defined, otherwise the
 * DWARF layout reconstruction wrappers/boundary/mfx_dwarf.h.  The Jr-only TWC
 * types below are NOT in include/TwcDwarfTypes.h (that umbrella was generated
 * from the HD build); they carry TWCTYPE_/TWCTAG_ guards in the same style.
 * Anonymous DWARF tags are spelled _twcanon_jr_<hex> (Jr DIE offset) so they
 * cannot collide with the HD _twcanon_<hex> names.
 *
 * Traceability: include_raw/jr/types_twc.h, types_enums.h; .ida/jr/
 * dwarf_types.json (decl_file/decl_line quoted per declaration).
 * =========================================================================== */
#ifndef TWCMSDK_H_INCLUDED
#define TWCMSDK_H_INCLUDED

#include <glib.h>
#include "../wrappers/TwcMSDKApi/TwcMSDKApi.h"   /* TwcMSDKApi_* + mfx types */

#ifdef __cplusplus
extern "C" {
#endif

/* ---- MSDKAccel -- ../I2jGstLib/TwcMsdk.h:19 (enum), typedef :27 ----------
 * Order in which TwcMsdkSession_Start tries the implementations (the
 * MFX_IMPL_* value each maps to is in TwcMsdk.c). */
#ifndef TWCTAG__twcanon_jr_1bb59e_DEFINED
#define TWCTAG__twcanon_jr_1bb59e_DEFINED
enum _twcanon_jr_1bb59e {          /* ../I2jGstLib/TwcMsdk.h:19 */
    MSDKAccel_Hardware2 = 0,       /* MFX_IMPL_HARDWARE2 (5) */
    MSDKAccel_Hardware1 = 1,       /* MFX_IMPL_HARDWARE  (2) */
    MSDKAccel_Hardware3 = 2,       /* MFX_IMPL_HARDWARE3 (6) */
    MSDKAccel_Hardware4 = 3,       /* MFX_IMPL_HARDWARE4 (7) */
    MSDKAccel_Software  = 4,       /* MFX_IMPL_SOFTWARE  (1) */
    MSDKAccel_          = 5
};
#endif
#ifndef TWCTYPE_MSDKAccel_DEFINED
#define TWCTYPE_MSDKAccel_DEFINED
typedef enum _twcanon_jr_1bb59e MSDKAccel;   /* ../I2jGstLib/TwcMsdk.h:27 */
#endif

/* ---------------------------------------------------------------------------
 * FUNCTION : MSDKAccel_ToString
 * ADDRESS  : none -- inlined into every caller (DW_AT_inline 1 in TwcMsdk.c,
 *            TwcMSDKEncoder.c and TwcVideoScaler.c); each CU got its own
 *            5-entry string table (Hex-Rays CSWTCH_8 / CSWTCH_39 / CSWTCH_25,
 *            .rdata 0x4b2128 / 0x4b1774 / 0x4b2034).
 * SOURCE   : ../I2jGstLib/TwcMsdk.h:30
 * SUMMARY  : name of an MSDKAccel value; "?" when out of range (the default
 *            strings at 0x4b2060 / 0x4b1cac are "?").
 * INFERRED : `static` linkage (the header body is inlined in three CUs and no
 *            out-of-line copy exists).
 * ------------------------------------------------------------------------- */
static inline const gchar *MSDKAccel_ToString(MSDKAccel acc)
{
    switch (acc) {
    case MSDKAccel_Hardware2: return "Hardware2";
    case MSDKAccel_Hardware1: return "Hardware1";
    case MSDKAccel_Hardware3: return "Hardware3";
    case MSDKAccel_Hardware4: return "Hardware4";
    case MSDKAccel_Software:  return "Software";
    default:                  return "?";
    }
}

/* ---- TwcMsdkSession -- ../I2jGstLib/TwcMsdk.h:47 (struct), typedef :55 ---- */
#ifndef TWCTAG__twcanon_jr_1bb632_DEFINED
#define TWCTAG__twcanon_jr_1bb632_DEFINED
struct _twcanon_jr_1bb632 {        /* ../I2jGstLib/TwcMsdk.h:47, size 12 */
    mfxSession session;            /* +0 */
    mfxVersion msdkVer;            /* +4 */
    MSDKAccel  msdkAccel;          /* +8 */
};
#endif
#ifndef TWCTYPE_TwcMsdkSession_DEFINED
#define TWCTYPE_TwcMsdkSession_DEFINED
typedef struct _twcanon_jr_1bb632 TwcMsdkSession;   /* ../I2jGstLib/TwcMsdk.h:55 */
#endif

/* ---- TwcMsdkExtParams -- ../I2jGstLib/TwcMsdk.h:70 (struct), typedef :80 --- */
#ifndef TWCTAG__twcanon_jr_1c6fa7_DEFINED
#define TWCTAG__twcanon_jr_1c6fa7_DEFINED
struct _twcanon_jr_1c6fa7 {        /* ../I2jGstLib/TwcMsdk.h:70, size 108 */
    int           n_do_use;        /* +0  */
    int           n_do_not_use;    /* +4  */
    mfxU32        tabDoUseAlg[8];  /* +8  */
    mfxU32        tabDoNotUseAlg[8]; /* +40 */
    int           n_bufs;          /* +72 */
    mfxExtBuffer *ext_bufs[8];     /* +76 */
};
#endif
#ifndef TWCTYPE_TwcMsdkExtParams_DEFINED
#define TWCTYPE_TwcMsdkExtParams_DEFINED
typedef struct _twcanon_jr_1c6fa7 TwcMsdkExtParams;  /* ../I2jGstLib/TwcMsdk.h:80 */
#endif

/* ---- mfxExtVPPDoUse / mfxExtVPPDoNotUse (EXTERNAL: Intel Media SDK
 * mfxstructures.h) -- not described by the DWARF (TwcMsdkExtParams_Finish
 * writes +8/+12 of a 16-byte buffer).  Layout from the public SDK API 1.x
 * header; only needed without the real SDK headers.  INFERRED: names. ---- */
#ifndef TWC_HAVE_INTEL_MEDIA_SDK
#ifndef TWCTYPE_mfxExtVPPDoUse_DEFINED
#define TWCTYPE_mfxExtVPPDoUse_DEFINED
typedef struct {                   /* size 16 */
    mfxExtBuffer Header;           /* +0  */
    mfxU32       NumAlg;           /* +8  */
    mfxU32      *AlgList;          /* +12 */
} mfxExtVPPDoUse;
#endif
#ifndef TWCTYPE_mfxExtVPPDoNotUse_DEFINED
#define TWCTYPE_mfxExtVPPDoNotUse_DEFINED
typedef struct {                   /* size 16 */
    mfxExtBuffer Header;           /* +0  */
    mfxU32       NumAlg;           /* +8  */
    mfxU32      *AlgList;          /* +12 */
} mfxExtVPPDoNotUse;
#endif
#endif /* !TWC_HAVE_INTEL_MEDIA_SDK */

/* ---- prototypes ----------------------------------------------------------
 * Header decl lines from the DWARF declarations seen in the calling CUs
 * (TwcMSDKEncoder.c / TwcVideoScaler.c).  EvalAdapter, DoUse and NewBuffer are
 * called by no other CU, so their header declarations are INFERRED (the
 * definitions are external in TwcMsdk.c). */
gboolean      TwcMsdkSession_EvalAdapter(MSDKAccel accelType);        /* def TwcMsdk.c:12 */
gboolean      TwcMsdkSession_Start(TwcMsdkSession *self, gboolean use_sw);  /* TwcMsdk.h:62 */
void          TwcMsdkExtParams_Init(TwcMsdkExtParams *self);          /* TwcMsdk.h:87 */
void          TwcMsdkExtParams_DoUse(TwcMsdkExtParams *self, mfxU32 id);    /* def TwcMsdk.c:194 */
void          TwcMsdkExtParams_DoNotUse(TwcMsdkExtParams *self, mfxU32 id); /* TwcMsdk.h:93 */
mfxExtBuffer *TwcMsdkExtParams_NewBuffer(TwcMsdkExtParams *self, mfxU32 id, int size); /* def TwcMsdk.c:210 */
void          TwcMsdkExtParams_Finish(TwcMsdkExtParams *self);        /* TwcMsdk.h:99 */

#ifdef __cplusplus
}
#endif
#endif /* TWCMSDK_H_INCLUDED */
