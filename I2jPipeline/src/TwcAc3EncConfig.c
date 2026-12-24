/* TwcAc3EncConfig.c
 * ============================================================================
 * Dolby AC-3 encoder configuration helpers (TwcGstLib/DolbyEncoder).
 *
 * Purpose in the pipeline: fills and queries the TwcAc3EncConfig block that
 * the "DolbyEncoder" audio encoder (TwcAc3Enc.c / gstdbyenc.c) feeds to the
 * Dolby encoder SDK (DolbyEncSdk/include/enc_api.h).  Maps host sample rates
 * and bitrates to the AC-3 sampratecod / fsizecod codes, computes encoded
 * frame sizes and channel counts, and provides the two canned setups used at
 * startup: "SetDefaults" (broadcast defaults) and
 * "SetCertificationDefaults" (certification-lab profile).
 *
 * Key data structures:
 *   TwcAc3EncConfig       - see include/TwcAc3EncConfig.h (DWARF-exact).
 *   file-static tables, contents read from the HD exe's .rdata:
 *     TwcAc3EncConfig_EncBitRate[19]  - fsizecod -> bps          (0x499480, :149)
 *     rates[3]                        - sampratecod -> Hz         (0x4994cc, :139,
 *                                       block static of GetSampleRate)
 *     acmod[8]                        - (audcodmod&7) -> {min_fscod,
 *                                       num_chans}                (0x4994d8, :206)
 *     TwcAc3EncConfig_EncOutWds[3][19]- 2x = encoded frame bytes  (0x499500, :235)
 *
 * Traceability: binary I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base
 * 0x400000), CU ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c, 9 functions at
 * 0x00434b5c..0x00434e06.  Original headers referenced by DWARF:
 * TwcAc3EncConfig.h.  Every function below keeps its address / DWARF name.
 * ============================================================================
 */

#include <string.h>            /* memset */
#include <glib.h>              /* g_strdup */
#include "TwcAc3EncConfig.h"

/* File-static tables (DWARF: static, const; values from .rdata). */
static const int TwcAc3EncConfig_EncBitRate[19] = {    /* :149, 0x499480 */
  32000, 40000, 48000, 56000, 64000, 80000, 96000, 112000, 128000, 160000,
  192000, 224000, 256000, 320000, 384000, 448000, 512000, 576000, 640000
};
static const int rates_16188[3] = { 48000, 44100, 32000 };  /* "rates", :139, 0x4994cc */
static const TwcAc3EncConfigAcmod acmod[8] = {          /* :206, 0x4994d8 */
  { 3, 2 }, { 3, 1 }, { 6, 2 }, { 9, 3 }, { 9, 3 }, { 10, 4 }, { 10, 4 }, { 11, 5 }
};
static const int TwcAc3EncConfig_EncOutWds[3][19] = {   /* :235, 0x499500 */
  {  64,  80,  96, 112, 128, 160, 192, 224, 256, 320, 384, 448,  512,  640,  768,  896, 1024, 1152, 1280 },
  {  69,  87, 104, 121, 139, 174, 208, 243, 278, 348, 417, 487,  557,  696,  835,  975, 1114, 1253, 1393 },
  {  96, 120, 144, 168, 192, 240, 288, 336, 384, 480, 576, 672,  768,  960, 1152, 1344, 1536, 1728, 1920 }
};

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcAc3EncConfig_SetDefaults
 * ADDRESS  : 0x00434b5c .. 0x00434c81   (IDA ea 0x434b5c)
 * SOURCE   : TwcAc3EncConfig.c:28
 * SUMMARY  : Zero the config, then apply the house broadcast defaults
 *            (48 kHz code 0 set later by the caller, 384 kbps default frame
 *            code 15, dialnorm 24, full band/LFE/DC filters, line-level
 *            downmix metadata, language "eng").
 * ------------------------------------------------------------------------- */
void TwcAc3EncConfig_SetDefaults(TwcAc3EncConfig *cfg)
{
  memset(cfg, 0, sizeof(TwcAc3EncConfig));
  cfg->xbsi2ex = 1;
  cfg->xbsi1ex = 1;
  cfg->dialnormInit = 24;
  cfg->copyrightbit = 1;
  cfg->originalbs = 1;
  cfg->roomtype = 2;
  cfg->mixinglevel = 25;
  cfg->lorocmixlevel = 4;
  cfg->lorosurmixlevel = 4;
  cfg->ltrtcmixlevel = 4;
  cfg->ltrtsurmixlevel = 4;
  cfg->compchar = 1;
  cfg->lofreqeffon = 1;                 /* LFE on */
  cfg->audcodmod = 7;                   /* 3/2 (5.1) */
  cfg->fsizecod = 15;                   /* 384 kbps */
  cfg->bwfiltinuse = 1;
  cfg->lfefiltinuse = 1;
  cfg->dcfiltinuse = 1;
  cfg->audbwcode = -1;                  /* "not specified" sentinels */
  cfg->cplinuse = -1;
  cfg->dcomp = 1;
  cfg->d2comp = 1;
  cfg->ccomp = 1;
  cfg->c2comp = 1;
  cfg->drcopt = 1;
  cfg->samprateopt = 8;
  cfg->codingmodeopt = 99;
  cfg->couplingopt = -1;
  cfg->dec_acmod = -1;
  cfg->dec_lfeon = -1;
  cfg->lang = g_strdup("eng");          /* .rdata 0x499460 == "eng" */
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcAc3EncConfig_SetCertificationDefaults
 * ADDRESS  : 0x00434c84 .. 0x00434d01   (IDA ea 0x434c84)
 * SOURCE   : TwcAc3EncConfig.c:88
 * SUMMARY  : Certification-lab profile: no de-emphasis/phase90, force the
 *            384 kbps frame code (lookup in TwcAc3EncConfig_EncBitRate),
 *            dialnorm 31, all filters off, advanced DRC on, no heavy
 *            compression.
 * ------------------------------------------------------------------------- */
void TwcAc3EncConfig_SetCertificationDefaults(TwcAc3EncConfig *cfg)
{
  int ix;

  cfg->usedeemph = 0;
  cfg->usephase90 = 0;
  /* find the fsizecod for 384000 bps (loop bound 19 = table size) */
  ix = 0;
  while ( TwcAc3EncConfig_EncBitRate[ix] != 384000 )
  {
    if ( ++ix == 19 )
      goto bitrate_done;                /* leave fsizecod unchanged */
  }
  cfg->fsizecod = ix;
bitrate_done:
  cfg->dialnormInit = 31;
  cfg->lfefiltinuse = 0;
  cfg->dcfiltinuse = 0;
  cfg->bwfiltinuse = 0;
  cfg->advDRCinuse = 1;
  cfg->dcomp = 0;
  cfg->d2comp = 0;
  cfg->ccomp = 0;
  cfg->c2comp = 0;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcAc3EncConfig_SetSampleRate
 * ADDRESS  : 0x00434d04 .. 0x00434d52   (IDA ea 0x434d04)
 * SOURCE   : TwcAc3EncConfig.c:112
 * SUMMARY  : Map a host sample rate in Hz to the AC-3 sampratecod.
 *            Returns 0 on success, -1 for unsupported rates.
 * ------------------------------------------------------------------------- */
int TwcAc3EncConfig_SetSampleRate(TwcAc3EncConfig *cfg, int bps)
{
  switch ( bps )
  {
    case 44100:
      cfg->sampratecod = FS441;
      return 0;
    case 48000:
      cfg->sampratecod = FS48;
      return 0;
    case 32000:
      cfg->sampratecod = FS32;
      return 0;
    default:
      return -1;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcAc3EncConfig_GetSampleRate
 * ADDRESS  : 0x00434d54 .. 0x00434d6e   (IDA ea 0x434d54)
 * SOURCE   : TwcAc3EncConfig.c:137
 * SUMMARY  : Inverse of SetSampleRate via rates_16188[]; -1 when the stored
 *            code is out of range.
 * ------------------------------------------------------------------------- */
int TwcAc3EncConfig_GetSampleRate(TwcAc3EncConfig *cfg)
{
  int sampratecod = cfg->sampratecod;
  if ( sampratecod > 2 )
    return -1;
  else
    return rates_16188[sampratecod];
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcAc3EncConfig_SetEncBitRate
 * ADDRESS  : 0x00434d70 .. 0x00434d9a   (IDA ea 0x434d70)
 * SOURCE   : TwcAc3EncConfig.c:172
 * SUMMARY  : Map a target bitrate in bps to the fsizecod index by linear
 *            search of TwcAc3EncConfig_EncBitRate[]; 0 / -1.
 * ------------------------------------------------------------------------- */
int TwcAc3EncConfig_SetEncBitRate(TwcAc3EncConfig *cfg, int bps)
{
  int ix = 0;
  while ( TwcAc3EncConfig_EncBitRate[ix] != bps )
  {
    if ( ++ix == 19 )
      return -1;
  }
  cfg->fsizecod = ix;
  return 0;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcAc3EncConfig_GetEncBitRate
 * ADDRESS  : 0x00434d9c .. 0x00434db6   (IDA ea 0x434d9c)
 * SOURCE   : TwcAc3EncConfig.c:188
 * SUMMARY  : Current fsizecod -> bitrate in bps; -1 when out of range.
 * ------------------------------------------------------------------------- */
int TwcAc3EncConfig_GetEncBitRate(TwcAc3EncConfig *cfg)
{
  int fsizecod = cfg->fsizecod;
  if ( fsizecod > 18 )
    return -1;
  else
    return TwcAc3EncConfig_EncBitRate[fsizecod];
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcAc3EncConfig_FixBadBitRate
 * ADDRESS  : 0x00434db8 .. 0x00434dd3   (IDA ea 0x434db8)
 * SOURCE   : TwcAc3EncConfig.c:218
 * SUMMARY  : Clamp fsizecod up to the minimum the selected coding mode
 *            (acmod) can carry (e.g. 5.1 needs a higher frame code than
 *            stereo).
 * ------------------------------------------------------------------------- */
void TwcAc3EncConfig_FixBadBitRate(TwcAc3EncConfig *cfg)
{
  int min_fscod = acmod[cfg->audcodmod & 7].min_fscod;
  if ( min_fscod > cfg->fsizecod )
    cfg->fsizecod = min_fscod;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcAc3EncConfig_GetEncChans
 * ADDRESS  : 0x00434dd4 .. 0x00434dea   (IDA ea 0x434dd4)
 * SOURCE   : TwcAc3EncConfig.c:227
 * SUMMARY  : Encoded channel count = acmod channels + LFE flag.
 * ------------------------------------------------------------------------- */
int TwcAc3EncConfig_GetEncChans(TwcAc3EncConfig *cfg)
{
  return cfg->lofreqeffon + acmod[cfg->audcodmod & 7].num_chans;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : TwcAc3EncConfig_GetEncOutBytes
 * ADDRESS  : 0x00434dec .. 0x00434e06   (IDA ea 0x434dec)
 * SOURCE   : TwcAc3EncConfig.c:260
 * SUMMARY  : Encoded frame size in bytes (table holds words: x2).
 * ------------------------------------------------------------------------- */
int TwcAc3EncConfig_GetEncOutBytes(TwcAc3EncConfig *cfg)
{
  return 2 * TwcAc3EncConfig_EncOutWds[cfg->sampratecod][cfg->fsizecod];
}
