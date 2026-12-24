/* TwcAc3EncConfig.h -- reconstructed from DWARF (original:
 * ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.h, decl lines 8..116 recovered
 * from type-DIE annotations in include_raw/hd/types_*.h).
 *
 * Purpose: configuration block for the Dolby AC-3 encoder ("DolbyEncoder"
 * GStreamer audio encoder, TwcAc3Enc / gstdbyenc).  Holds every knob that is
 * written into the AC-3 bitstream (bit allocation, DRC, downmix metadata,
 * sample-rate / frame-size codes) plus the "opt" fields the TwcAc3Enc element
 * exposes as GStreamer properties.
 *
 * Binary traceability: I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base
 * 0x400000).  Struct TwcAc3EncConfig = DWARF struct at .debug_info rendering
 * "struct _twcanon_bcdfc" (size 212), field offsets preserved verbatim.
 *
 * Everything below is taken from DWARF type records; nothing is invented.
 * Field names/offsets are exact.  The enum at original line 109 is the AC-3
 * sample-rate code enum.
 */
#ifndef TWC_AC3_ENC_CONFIG_H
#define TWC_AC3_ENC_CONFIG_H

#include <glib.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif

/* AC-3 sample-rate codes (sampratecod); original TwcAc3EncConfig.h:109.
 * Body canonicalized to the umbrella's tag _twcanon_bd27e and split so the
 * umbrella's enum body suppresses the duplicate enumerator set (F1 dedupe)
 * while the typedef name survives either way. */
#ifndef TWCTAG__twcanon_bd27e_DEFINED
#define TWCTAG__twcanon_bd27e_DEFINED
enum _twcanon_bd27e {
    FS48      = 0,   /* 48 kHz */
    FS441     = 1,   /* 44.1 kHz */
    FS32      = 2,   /* 32 kHz */
    FSRESERVE = 3
};
#endif /* TWCTAG__twcanon_bd27e_DEFINED */
#ifndef TWCTYPE_TwcAc3EncSampleRateCode_DEFINED
#define TWCTYPE_TwcAc3EncSampleRateCode_DEFINED
typedef enum _twcanon_bd27e TwcAc3EncSampleRateCode;
#endif /* TWCTYPE_TwcAc3EncSampleRateCode_DEFINED */

/* Dolby encoder configuration.  Original TwcAc3EncConfig.h:8, size 212. */
#ifndef TWCTYPE_TwcAc3EncConfig_DEFINED
#define TWCTYPE_TwcAc3EncConfig_DEFINED
typedef struct _TwcAc3EncConfig {            /* offsets are DWARF-exact */
    int usedeemph;           /* +0   */
    int usephase90;          /* +4   */
    int byteswapoutput;      /* +8   */
    int bsmode;              /* +12  */
    int suratton;            /* +16  */
    int dialnormInit;        /* +20  */
    int cmixlevel;           /* +24  */
    int surmixlevel;         /* +28  */
    int dsurmode;            /* +32  */
    int copyrightbit;        /* +36  */
    int originalbs;          /* +40  */
    int audprodinfoflag;     /* +44  */
    int roomtype;            /* +48  */
    int mixinglevel;         /* +52  */
    int xbsi1ex;             /* +56  */
    int lorocmixlevel;       /* +60  */
    int lorosurmixlevel;     /* +64  */
    int dmixmode;            /* +68  */
    int ltrtcmixlevel;       /* +72  */
    int ltrtsurmixlevel;     /* +76  */
    int xbsi2ex;             /* +80  */
    int dsurexmode;          /* +84  */
    int dheadphonemode;      /* +88  */
    int adconvtype;          /* +92  */
    int advDRCinuse;         /* +96  */
    int sampratecod;         /* +100  FS48/FS441/FS32 */
    int compchar;            /* +104 */
    int lofreqeffon;         /* +108 LFE on */
    int audcodmod;           /* +112 acmod (low 3 bits used) */
    int fsizecod;            /* +116 frame-size / bitrate code */
    int bwfiltinuse;         /* +120 */
    int lfefiltinuse;        /* +124 */
    int dcfiltinuse;         /* +128 */
    int audbwcode;           /* +132 */
    int cplinuse;            /* +136 */
    int cplbegfreqcode;      /* +140 */
    int dcomp;               /* +144 */
    int d2comp;              /* +148 */
    int ccomp;               /* +152 */
    int c2comp;              /* +156 */
    int auxlength;           /* +160 */
    int debug_arg;           /* +164 */
    int drcopt;              /* +168 DRC mode option */
    int samprateopt;         /* +172 */
    int codingmodeopt;       /* +176 */
    int couplingopt;         /* +180 */
    int chanmapovr;          /* +184 */
    unsigned char chanmap[6];/* +188 */
    int dec_acmod;           /* +196 decoded-stream acmod override */
    int dec_lfeon;           /* +200 decoded-stream lfeon override */
    int fixed_stereo_enc;    /* +204 */
    char * lang;             /* +208 ISO-639 language (g_strdup'ed) */
} TwcAc3EncConfig;                          /* size 212 */
#endif /* TWCTYPE_TwcAc3EncConfig_DEFINED */

/* Per-audio-coding-mode table entry (file-scope table `acmod[]` in
 * TwcAc3EncConfig.c).  Original TwcAc3EncConfig.c:200, size 2. */

/* --- API (prototype locations are the original header decl lines) -------- */
void TwcAc3EncConfig_SetDefaults(TwcAc3EncConfig *cfg);              /* h:77 */
void TwcAc3EncConfig_SetCertificationDefaults(TwcAc3EncConfig *cfg); /* h:80 */
int  TwcAc3EncConfig_SetSampleRate(TwcAc3EncConfig *cfg, int bps);   /* h:83 */
int  TwcAc3EncConfig_SetEncBitRate(TwcAc3EncConfig *cfg, int bps);   /* c:172 (INFERRED: was likely also at h:85-86) */
int  TwcAc3EncConfig_GetSampleRate(TwcAc3EncConfig *cfg);            /* c:137 (INFERRED: was likely also in the header) */
int  TwcAc3EncConfig_GetEncBitRate(TwcAc3EncConfig *cfg);            /* h:88 */
void TwcAc3EncConfig_FixBadBitRate(TwcAc3EncConfig *cfg);            /* h:91 */
int  TwcAc3EncConfig_GetEncChans(TwcAc3EncConfig *cfg);              /* h:94 */
int  TwcAc3EncConfig_GetEncOutBytes(TwcAc3EncConfig *cfg);           /* h:97 */

#ifdef __cplusplus
}
#endif
#endif /* TWC_AC3_ENC_CONFIG_H */
