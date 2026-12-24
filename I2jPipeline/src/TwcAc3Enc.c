/* TwcAc3Enc.c -- refined source reconstruction
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)
 * CU     : ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c
 *
 * PURPOSE: wrapper around the Dolby Digital encoder SDK (see
 * include/TwcAc3Enc.h for the API/structure contract).  Start() brings the
 * encoder up for 6 channels / 24624 words-per-frameset; BuildSipPrms()
 * translates TwcAc3EncConfig into the SDK's {param id, value} table ("SIP");
 * Encode() feeds one 1536-sample 6-channel frameset and tracks per-channel
 * peaks ("Peaks: %4.1f ..." line every ~31 frames when trace_flags&1).
 *
 * KEY STRUCTURES: TwcAc3Enc, TwcAc3EncConfig (include/TwcAc3Enc.h +
 * TwcAc3EncConfig.h).
 *
 * GStreamer hook-in: none directly -- the "twc_dby_enc" element (gstdbyenc.c)
 * embeds TwcAc3Enc as GstDbyEnc.twcAc3Enc.
 *
 * TRACEABILITY: raw output decomp_raw/hd/TwcAc3Enc.c; address comments per
 * function.  The raw's SSE channel-pointer fill in TwcAc3Enc_Encode is
 * normalized to the plain per-channel loop it implements (annotated inline).
 *
 * 6.15.1 (I2J_V615): TwcAc3Enc_BuildSipPrms sends parameter 1 = 7 and no
 * longer sends ids 20, 23..29 (+1 source line; later functions :629 ->
 * :630).  TwcAc3Enc_Encode's machine-code difference is -mstackrealign
 * code generation only (same Hex-Rays body); the jr615 DWARF lists a log10
 * DIE in this CU that the jr one lacks -- Encode calls log10 in both builds.
 */

#include <string.h>
#include <stdio.h>
#include <math.h>
#include <glib.h>
#include "TwcAc3Enc.h"
#include "I2jBuildConfig.h"   /* I2J_V615 */

/* ===========================================================================
 * FUNCTION : enc_error
 * ADDRESS  : 0x00434e08 .. 0x00434e96   (IDA ea 0x434e08)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:21
 * SUMMARY  : Dolby SDK error/warning callback: formats a message (with the
 *            stream number from cbdata) and g_printerr's it.
 * ========================================================================= */
static void enc_error(int iserror, const char *p_msg, const char *p_file,
                      int line, void *p_cbdata)
{
    char p_errmsg[2048];

    if (iserror != 0)
        sprintf(p_errmsg,
                "Dolby Encoder: ERROR: %s\nError occurred in %s (line %d), stream %d\n",
                p_msg, p_file, line, (int)(intptr_t)p_cbdata);
    else
        sprintf(p_errmsg, "Dolby Encoder: warning: %s\n(stream %d)\n",
                p_msg, (int)(intptr_t)p_cbdata);
    g_printerr(p_errmsg);
}

/* ===========================================================================
 * FUNCTION : TwcAc3Enc_Init
 * ADDRESS  : 0x00434e98 .. 0x00434eb2   (IDA ea 0x434e98)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:48
 * SUMMARY  : zero the wrapper and load the TwcAc3EncConfig defaults.
 * ========================================================================= */
void TwcAc3Enc_Init(TwcAc3Enc *self)
{
    memset(self, 0, sizeof(TwcAc3Enc));
    TwcAc3EncConfig_SetDefaults(&self->cfg);
}

/* ===========================================================================
 * FUNCTION : TwcAc3Enc_Start
 * ADDRESS  : 0x00434eb4 .. 0x00435073   (IDA ea 0x434eb4)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:58
 * SUMMARY  : query the SDK (default mode 1), configure 6ch/24624-word static
 *            params (the first 40 bytes are overwritten by the SDK mode table
 *            -- raw qmemcpy(staticparams, query_op.p_modes, 40)), ask for the
 *            memory pool, allocate it (g_malloc) and enc_open with enc_error as
 *            callback.  Returns the SDK status (0 = ok); prints
 *            "TwcAc3Enc_Start: err=%d\n" on any failure path.
 * ========================================================================= */
int TwcAc3Enc_Start(TwcAc3Enc *self)
{
    int result;
    int max_pgms;
    void *mem;

    self->encmode = 1;
    self->query_op.defaultmode = 1;
    result = TwcDolbyEncoderApi_enc_query(&self->query_op);
    if (result != 0)
        goto cleanup;
    max_pgms = self->query_op.max_pgms;
    self->staticparams.max_pgms = max_pgms;
    self->staticparams.p_pgm_cfgs = &self->staticpgmcfg;
    self->staticpgmcfg.max_chans = 6;
    self->staticpgmcfg.max_wordsperframeset = 24624;
    self->staticpgmcfg.init_mode = self->query_op.defaultmode;
    memcpy(&self->staticparams, self->query_op.p_modes, 40);
    self->process_ip.npgms = max_pgms;
    self->process_ip.p_pgm_pcm_buffers = &self->inbuf_desc;
    self->inbuf_desc.ppdata = self->inbuf_chan_data;
    self->process_op.p_status = &self->process_status;
    self->process_status.p_peak = self->peak;
    self->querymem_op.p_pool_reqs = &self->pool;
    result = TwcDolbyEncoderApi_enc_querymem(&self->staticparams, &self->querymem_op);
    if (result != 0)
        goto cleanup;
    self->delay_samps = self->querymem_op.delay.latencysamps;
    mem = g_malloc(self->pool.size);
    self->pool.p_mem = mem;
    if (mem == NULL) {
        result = 1;
        goto cleanup;
    }
    result = TwcDolbyEncoderApi_enc_open(&self->p_enc, &self->staticparams,
                                          &self->pool, enc_error, NULL);
    if (result != 0) {
cleanup:
        g_printerr("TwcAc3Enc_Start: err=%d\n", result);
    }
    return result;
}

/* ===========================================================================
 * FUNCTION : TwcAc3Enc_Stop
 * ADDRESS  : 0x00435074 .. 0x004350c8   (IDA ea 0x435074)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:152
 * SUMMARY  : enc_close (if open) and free the memory pool.  Returns the SDK
 *            status (0 = ok).
 * ========================================================================= */
int TwcAc3Enc_Stop(TwcAc3Enc *self)
{
    int result;

    if (self->p_enc != NULL) {
        result = TwcDolbyEncoderApi_enc_close(self->p_enc);
        self->p_enc = NULL;
    } else {
        result = 0;
    }
    if (self->pool.p_mem != NULL) {
        int r = result;
        g_free(self->pool.p_mem);
        self->pool.p_mem = NULL;
        return r;
    }
    return result;
}

/* ===========================================================================
 * FUNCTION : TwcAc3Enc_BuildSipPrms
 * ADDRESS  : 0x004350c8 .. 0x004355d8   (IDA ea 0x4350c8)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:176
 * SUMMARY  : normalize the TwcAc3EncConfig option sentinels (-1/8/99 = "unset")
 *            into concrete encoder settings, then push the full {param id,
 *            value} table to enc_setparams (ids as decompiled; values in the
 *            order the raw stores them):
 *              (1,1) (69,0) (3,bitrate/1000) (4,audcodmod) (18,dialnorm)
 *              (19,dialnorm) (38,dsurmode) (5,lofreqeffon) (7,usephase90)
 *              [(17,drcopt)] (8,suratton) (10,dcfiltinuse) (11,lfefiltinuse)
 *              [(15,ccomp) (16,c2comp) (13,dcomp) (14,d2comp)]
 *              (20,dmixmode) (23,ltrtcmixlevel) (24,ltrtsurmixlevel)
 *              (25,lorocmixlevel) (26,lorosurmixlevel) (27,dsurexmode)
 *              (28,dheadphonemode) (29,adconvtype) (39,audprodinfoflag)
 *              (40,audprodinfoflag) (31,mixinglevel+80) (32,mixinglevel+80)
 *              (33,copyrightbit) (34,originalbs) (35,bsmode) (36,roomtype)
 *              (37,roomtype) (65,4) (66,1) (67,0) (105,dec_acmod<0?audcodmod)
 *            Bracketed pairs are conditional (skipped when the cfg value is
 *            8 = "unset").  Prints "TwcAc3Enc_BuildSipPrms: err=%d\n" on error.
 * ========================================================================= */
void TwcAc3Enc_BuildSipPrms(TwcAc3Enc *self)
{
    int prms[128];
    int n = 0;
    int audcodmod;
#define SIP(id, val) do { prms[n++] = (id); prms[n++] = (val); } while (0)

    /* ---- option-sentinel normalization (raw lines 176..258) ------------- */
    {
        int codingmodeopt = self->cfg.codingmodeopt;
        if (codingmodeopt == 99) {
            audcodmod = self->cfg.audcodmod;
        } else {
            audcodmod = self->cfg.codingmodeopt & 7;
            self->cfg.audcodmod = audcodmod;
            self->cfg.lofreqeffon = (codingmodeopt & 8) != 0;
        }
    }
    if (self->cfg.couplingopt != -1) {
        self->cfg.cplinuse = 1;
        self->cfg.cplbegfreqcode = self->cfg.couplingopt;
    }
    if (self->cfg.xbsi1ex == 0) {
        if (self->cfg.cmixlevel == -1)
            self->cfg.cmixlevel = 0;
        if (self->cfg.surmixlevel == -1)
            self->cfg.surmixlevel = 0;
    } else {
        if (self->cfg.dmixmode == -1)
            self->cfg.dmixmode = 0;
        if (self->cfg.ltrtcmixlevel == -1) {
            if ((audcodmod & 1) == 0 || audcodmod == 1)
                self->cfg.ltrtcmixlevel = 0;
            else
                self->cfg.ltrtcmixlevel = 4;
        }
        if (self->cfg.ltrtsurmixlevel == -1)
            self->cfg.ltrtsurmixlevel = 4 * (audcodmod >= 4);
        if (self->cfg.lorocmixlevel == -1) {
            if ((audcodmod & 1) == 0 || audcodmod == 1)
                self->cfg.lorocmixlevel = 0;
            else
                self->cfg.lorocmixlevel = 4;
        }
        if (self->cfg.lorosurmixlevel == -1)
            self->cfg.lorosurmixlevel = 4 * (audcodmod >= 4);
        self->cfg.surmixlevel = 0;
        self->cfg.cmixlevel = 0;
    }
    if (audcodmod != 2 && self->cfg.dsurmode == -1)
        self->cfg.dsurmode = 0;
    if (self->cfg.dheadphonemode == -1)
        self->cfg.dheadphonemode = 0;
    if (self->cfg.samprateopt != 8)
        self->cfg.sampratecod = self->cfg.samprateopt;
    TwcAc3EncConfig_FixBadBitRate(&self->cfg);
    if (self->cfg.dec_acmod != -1 && self->cfg.dec_acmod != 2
        && self->cfg.audcodmod == 2)
        self->cfg.dsurmode = (self->cfg.dmixmode != 2) + 1;
    if (self->cfg.fixed_stereo_enc != 0 && self->cfg.audcodmod == 2) {
        self->cfg.drcopt = 0;
        self->cfg.dcomp = 0;
        self->cfg.d2comp = 0;
        self->cfg.ccomp = 0;
        self->cfg.c2comp = 0;
        self->cfg.dialnormInit = 31;
    }

    /* ---- {param id, value} table (order preserved from the raw) --------- */
#if I2J_V615
    /* 6.15.1 TwcAc3Enc_BuildSipPrms 0x436298 (:176), DWARF row :386/:387
     * (line unchanged): parameter 1 is set to 7 instead of 1
     * (movl $0x7,0x14(%esp) at 0x436393).  INFERRED: what parameter 1 /
     * value 7 mean in the Dolby encoder SIP API (not named in the binary). */
    SIP(1, 7);
#else
    SIP(1, 1);
#endif
    SIP(69, 0);
    SIP(3, TwcAc3EncConfig_GetEncBitRate(&self->cfg) / 1000);
    SIP(4, self->cfg.audcodmod);
    SIP(18, self->cfg.dialnormInit);
    SIP(19, self->cfg.dialnormInit);
    SIP(38, self->cfg.dsurmode);
    SIP(5, self->cfg.lofreqeffon);
    SIP(7, self->cfg.usephase90);
    if (self->cfg.drcopt != 8)
        SIP(17, self->cfg.drcopt);
    SIP(8, self->cfg.suratton);
    SIP(10, self->cfg.dcfiltinuse);
    SIP(11, self->cfg.lfefiltinuse);
    if (self->cfg.ccomp != 8)
        SIP(15, self->cfg.ccomp);
    if (self->cfg.c2comp != 8)
        SIP(16, self->cfg.c2comp);
    if (self->cfg.dcomp != 8)
        SIP(13, self->cfg.dcomp);
    if (self->cfg.d2comp != 8)
        SIP(14, self->cfg.d2comp);
#if !I2J_V615
    /* 6.15.1 0x436298: these 8 pairs are no longer sent -- the line table
     * drops their rows (6.14.1 :491 .. :527, 5 lines each) while the
     * following rows move by only 1 (:531 -> :532), so the source lines
     * stayed and were disabled with one added line.  INFERRED: the form
     * (comment / #if); the 6.15.1 table goes from (11,lfefiltinuse) and the
     * optional comp pairs straight to (39,audprodinfoflag). */
    SIP(20, self->cfg.dmixmode);
    SIP(23, self->cfg.ltrtcmixlevel);
    SIP(24, self->cfg.ltrtsurmixlevel);
    SIP(25, self->cfg.lorocmixlevel);
    SIP(26, self->cfg.lorosurmixlevel);
    SIP(27, self->cfg.dsurexmode);
    SIP(28, self->cfg.dheadphonemode);
    SIP(29, self->cfg.adconvtype);
#endif
    SIP(39, self->cfg.audprodinfoflag);
    SIP(40, self->cfg.audprodinfoflag);
    SIP(31, self->cfg.mixinglevel + 80);
    SIP(32, self->cfg.mixinglevel + 80);
    SIP(33, self->cfg.copyrightbit);
    SIP(34, self->cfg.originalbs);
    SIP(35, self->cfg.bsmode);
    SIP(36, self->cfg.roomtype);
    SIP(37, self->cfg.roomtype);
    SIP(65, 4);
    SIP(66, 1);
    SIP(67, 0);
    SIP(105, (self->cfg.dec_acmod < 0) ? self->cfg.audcodmod : self->cfg.dec_acmod);
#undef SIP
    {
        int err = TwcDolbyEncoderApi_enc_setparams(self->p_enc, 0, n / 2, prms);
        if (err != 0)
            g_printerr("TwcAc3Enc_BuildSipPrms: err=%d\n", err);
    }
}

/* ===========================================================================
 * FUNCTION : TwcAc3Enc_BigFrame
 * ADDRESS  : 0x004355d8 .. 0x004355d9   (IDA ea 0x4355d8)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:629
 * SUMMARY  : empty in this build (frameset-size hook, no-op body in asm).
 * ========================================================================= */
void TwcAc3Enc_BigFrame(TwcAc3Enc *self)
{
    (void)self;
}

/* ===========================================================================
 * FUNCTION : TwcAc3Enc_SmallFrame
 * ADDRESS  : 0x004355dc .. 0x004355dd   (IDA ea 0x4355dc)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:638
 * SUMMARY  : empty in this build (frameset-size hook, no-op body in asm).
 * ========================================================================= */
void TwcAc3Enc_SmallFrame(TwcAc3Enc *self)
{
    (void)self;
}

/* ===========================================================================
 * FUNCTION : TwcAc3Enc_Encode
 * ADDRESS  : 0x004355e0 .. 0x00435a0b   (IDA ea 0x4355e0)
 * SOURCE   : ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:650
 * SUMMARY  : encode one 1536-sample frameset: install the 6 per-channel plane
 *            pointers (pcm + pcm_off[i]), run enc_process into the caller's
 *            ac3 buffer and return *nwords = noctets/2.  With trace_flags&1 the
 *            per-channel peaks (SDK-written peak[11]) are merged into
 *            peak_sec[]; every 31 frames the "Peaks: %4.1f ..." line prints the
 *            per-channel dBFS (99.0 for silent channels) and the accumulators
 *            reset.
 * NOTE     : the raw fills the plane pointers with an SSE move + scalar tail
 *            (aliasing-vs-disjoint split); both paths install exactly
 *            inbuf_chan_data[0..5] = &pcm[pcm_off[0..5]] -- normalized to the
 *            loop below [INFERRED normalization, arithmetic unchanged].
 * ========================================================================= */
int TwcAc3Enc_Encode(TwcAc3Enc *self, ptrdiff_t num_chans, const int *pcm_off,
                     int fmt, unsigned char *pcm, unsigned char *ac3, int *nwords)
{
    int result;
    int i;

    self->process_ip.nsamples = 1536;
    self->inbuf_desc.nchannel = 6;
    self->inbuf_desc.nstride = (int)num_chans;
    self->inbuf_desc.data_type = fmt;
    for (i = 0; i < 6; ++i)
        self->inbuf_chan_data[i] = &pcm[pcm_off[i]];

    self->process_op.bitstream.nchannel = 1;
    self->process_op.bitstream.nstride = 1;
    self->process_op.bitstream.data_type = 1;
    self->process_op.bitstream.ppdata = (void **)&ac3;
    result = TwcDolbyEncoderApi_enc_process(self->p_enc, &self->process_ip, &self->process_op);

    if ((self->trace_flags & 1) != 0) {
        int ch;
        double db[6];
        for (ch = 0; ch < 6; ++ch) {
            short pk = self->peak[ch];
            if (pk > self->peak_sec[ch])
                self->peak_sec[ch] = pk;
        }
        if (++self->peak_cnt > 30) {
            for (ch = 0; ch < 6; ++ch)
                db[ch] = self->peak[ch] != 0
                       ? log10((double)self->peak[ch] / 32767.0) * -20.0
                       : 99.0;
            g_printerr("Peaks: %4.1f %4.1f %4.1f %4.1f %4.1f %4.1f\n",
                       db[0], db[1], db[2], db[3], db[4], db[5]);
            self->peak_cnt = 0;
            memset(self->peak_sec, 0, sizeof(self->peak_sec));
        }
    }
    *nwords = self->process_op.noctets / 2;
    return result;
}
