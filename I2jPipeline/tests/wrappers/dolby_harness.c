/* dolby_harness.c -- pipeline-faithful API gate for the libav-backed Dolby
 * wrapper drop-ins (TwcDolbyEncoderApi.dll / TwcDolbyDecoderApi.dll).
 *
 * usage: dolby_harness <dir containing the two DLLs>
 *
 * Calls every export the way I2jPipeline does (TwcAc3Enc.c / gstdbyenc.c for
 * the encoder, TwcDbyDec.c / TwcEsDecodeBin.c for the decoder):
 *   encoder: enc_query -> enc_querymem -> enc_open -> enc_setparams (the
 *            6.15.1 SIP table from TwcAc3Enc_BuildSipPrms) -> enc_process x N
 *            -> enc_close, for 48 kHz 5.1 @ 384 kbps and stereo @ 192 kbps,
 *            with S16 and S32 pipeline PCM (dlb_buffer plane pointers built
 *            from the gstdbyenc channel map); checks every emitted frame is a
 *            valid AC-3 frame (syncword 0x0B77, fscod 48 kHz, requested
 *            bitrate/frame size, bsid 8, acmod/lfeon, dialnorm);
 *   decoder: udc_query -> udc_query_mem -> udc_open -> setprocessparam
 *            (0,7,2,3) -> setoutparam (0,1,2,3,5,6,7, drc-mode 0 as the
 *            pipeline's broadcast decoder) -> addbytes/processtimeslice per
 *            encoded frame -> close, reading the PCM from the UDC slot buffer
 *            through the pipeline copy-out channel order and publishing it
 *            via pt_op->pcmoutbfds->ppdata[0];
 *   then compares the decoded PCM to the source: per channel cross-correlation
 *   lag (must agree across channels and match udc_query.delaysamples) and RMS
 *   level ratio (~1).
 * The unused exports are called too (no crash; non-zero returns accepted).
 * Exit status 0 when all checks pass.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include "enc_api_dwarf.h"
#include "udc_api_dwarf.h"

typedef void (*twc_enc_errcb)(int iserror, const char *p_msg, const char *p_file,
                              int line, void *p_cbdata);

/* ---------------- export bindings ---------------- */
typedef int (*e_query_t)(ddpi_enc_query_op *);
typedef int (*e_querymem_t)(const ddpi_enc_static_params *, ddpi_enc_querymem_op *);
typedef int (*e_open_t)(enc_instance **, const ddpi_enc_static_params *,
                        ddpi_enc_memory_pool *, twc_enc_errcb, void *);
typedef int (*e_setparams_t)(enc_instance *, int, int, const ddpi_enc_param *);
typedef int (*e_process_t)(enc_instance *, const ddpi_enc_process_ip *,
                           ddpi_enc_process_op *);
typedef int (*e_close_t)(enc_instance *);
typedef int (*e_getparams_t)(enc_instance *, int, int, ddpi_enc_param *);
typedef int (*e_5arg_t)(enc_instance *, int, int, int, int, int);

typedef int (*d_query_t)(ddpi_udc_query_op *);
typedef int (*d_querymem_t)(const ddpi_udc_query_ip *, ddpi_udc_query_mem_op *);
typedef int (*d_open_t)(const ddpi_udc_query_ip *, void *, void *);
typedef int (*d_setproc_t)(void *, int, const void *, size_t);
typedef int (*d_setout_t)(void *, int, int, const void *, size_t);
typedef int (*d_getproc_t)(void *, int, void *, size_t *);
typedef int (*d_getout_t)(void *, int, int, void *, size_t *);
typedef int (*d_addbytes_t)(void *, const char *, size_t, int, size_t *, int *);
typedef int (*d_pt_t)(void *, ddpi_udc_pt_op *);
typedef int (*d_close_t)(void *);
typedef int (*d_closedebug_t)(void *);
typedef int (*d_lic_t)(void *, int *);
typedef int (*d_setlic_t)(void *, const void *, int, int);
typedef int (*d_getmdat_t)(void *, int, int, void *);
typedef int (*d_gettsmdat_t)(void *, int, void *);
typedef int (*d_opendebug_t)(const ddpi_udc_query_ip *, void *, void *);

static e_query_t p_e_query; static e_querymem_t p_e_querymem; static e_open_t p_e_open;
static e_setparams_t p_e_setparams; static e_process_t p_e_process; static e_close_t p_e_close;
static e_getparams_t p_e_getparams; static e_5arg_t p_e_getdata; static e_5arg_t p_e_setdata;
static d_query_t p_d_query; static d_querymem_t p_d_querymem; static d_open_t p_d_open;
static d_setproc_t p_d_setprocessparam; static d_setout_t p_d_setoutparam;
static d_getproc_t p_d_getprocessparam; static d_getout_t p_d_getoutparam;
static d_addbytes_t p_d_addbytes; static d_pt_t p_d_processtimeslice; static d_close_t p_d_close;
static d_closedebug_t p_d_closedebug; static d_lic_t p_d_get_licensetype;
static d_setlic_t p_d_set_license; static d_getmdat_t p_d_getframe_mdat;
static d_gettsmdat_t p_d_gettimeslice_mdat; static d_opendebug_t p_d_opendebug;

static int g_fail = 0;
static void check(int cond, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    if (!cond) { printf("FAIL: "); g_fail++; } else { printf("ok:   "); }
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
}

static void *loadfn(HMODULE h, const char *name)
{
    void *p = (void *)GetProcAddress(h, name);
    if (!p) { printf("missing export %s\n", name); exit(2); }
    return p;
}

/* ---------------- AC-3 header parser ---------------- */
typedef struct { const unsigned char *p; int bit; } BR;
static int br_get(BR *b, int n)
{
    int v = 0;
    while (n--) {
        int byte = b->p[b->bit >> 3];
        int bit = (byte >> (7 - (b->bit & 7))) & 1;
        b->bit++;
        v = (v << 1) | bit;
    }
    return v;
}

struct ac3hdr {
    int fscod, frmsizecod, bsid, bsmod, acmod, lfeon, dialnorm;
    int frame_bytes, bitrate_bps, channels;
};

static const int bitrate_tab[19] = {32000,40000,48000,56000,64000,80000,96000,112000,128000,
                                    160000,192000,224000,256000,320000,384000,448000,512000,576000,640000};
static const int words_tab[3][19] = {
    {64,80,96,112,128,160,192,224,256,320,384,448,512,640,768,896,1024,1152,1280},
    {69,87,104,121,139,174,208,243,278,348,417,487,557,696,835,975,1114,1253,1393},
    {96,120,144,168,192,240,288,336,384,480,576,672,768,960,1152,1344,1536,1728,1920}
};
static const int chans_tab[8] = {2,1,2,3,3,4,4,5};

static int parse_ac3(const unsigned char *p, int len, struct ac3hdr *h)
{
    BR b;
    memset(h, 0, sizeof *h);
    if (len < 8 || p[0] != 0x0B || p[1] != 0x77)
        return -1;
    b.p = p; b.bit = 16;
    (void)br_get(&b, 16); /* crc1 */
    h->fscod = br_get(&b, 2);
    h->frmsizecod = br_get(&b, 6);
    h->bsid = br_get(&b, 5);
    h->bsmod = br_get(&b, 3);
    h->acmod = br_get(&b, 3);
    if (h->acmod == 2) {
        (void)br_get(&b, 2); /* dsurmod */
    } else {
        if ((h->acmod & 1) && h->acmod != 1)
            (void)br_get(&b, 2); /* cmixlev */
        if (h->acmod & 4)
            (void)br_get(&b, 2); /* surmixlev */
    }
    h->lfeon = br_get(&b, 1);
    h->dialnorm = br_get(&b, 5);
    if (h->fscod >= 3 || (h->frmsizecod >> 1) >= 19)
        return -1;
    h->bitrate_bps = bitrate_tab[h->frmsizecod >> 1];
    h->frame_bytes = 2 * words_tab[h->fscod][h->frmsizecod >> 1];
    h->channels = chans_tab[h->acmod] + h->lfeon;
    return 0;
}

/* ---------------- signal generation ---------------- */
#define NFRAMES 20
#define FRAME_SAMPLES 1536
static double g_in[6][NFRAMES * FRAME_SAMPLES]; /* normalized -1..1 per channel */

static void gen_signal(int nch, int fiveone)
{
    /* Multi-tone below the AC-3 passband so the codec preserves level and a
     * sharp cross-correlation peak gives the sample delay. */
    static const double fr5[6][6] = {
        {397, 733, 1187, 1601, 2113, 2671},
        {419, 769, 1231, 1657, 2179, 2741},
        {443, 811, 1277, 1721, 2243, 2803},
        {53,  71,  89,   101,  0,    0},
        {461, 853, 1321, 1783, 2309, 2857},
        {487, 887, 1367, 1847, 2381, 2903}
    };
    static const double fr2[2][6] = {
        {397, 733, 1187, 1601, 2113, 2671},
        {419, 769, 1231, 1657, 2179, 2741}
    };
    int ch, i, k;
    for (ch = 0; ch < nch; ch++) {
        double total = 8192.0 / 32767.0; /* peak amplitude budget */
        int ntone = 0;
        const double *fr;
        for (k = 0; k < 6; k++) {
            double f = fiveone ? fr5[ch][k] : fr2[ch][k];
            if (f > 0.0) ntone++;
        }
        fr = fiveone ? fr5[ch] : fr2[ch];
        for (i = 0; i < NFRAMES * FRAME_SAMPLES; i++) {
            double t = (double)i / 48000.0;
            double s = 0.0;
            int n = 0;
            for (k = 0; k < 6; k++) {
                double f = fr[k];
                double phase;
                if (f <= 0.0) continue;
                phase = 0.37 * (double)(ch * 7 + k * 3 + 1) + 0.11 * ch;
                s += sin(2.0 * 3.14159265358979323846 * f * t + phase);
                n++;
            }
            if (n > 0) s *= (total / (double)n) * 1.6;
            g_in[ch][i] = s;
        }
        (void)ntone;
    }
}

/* ---------------- encoder test ---------------- */
struct cfg_vals {
    int audcodmod, lfe, bitrate_kbps, dialnorm, dsurmode, usephase90, drcopt, suratton;
    int dcfilt, lfefilt, comp, copyright, original, bsmode, roomtype, mixinglevel,
        audprodinfo, dec_acmod;
};

static int build_sip(const struct cfg_vals *c, ddpi_enc_param *pr)
{
    ddpi_enc_param tmp[64]; int n = 0;
#define SIP(a, b) do { tmp[n].id = (a); tmp[n].val = (b); n++; } while (0)
    int audcodmod = c->audcodmod;
    int dsurmode = c->dsurmode;
    if (audcodmod != 2 && dsurmode == -1) dsurmode = 0;
    SIP(1, 7);
    SIP(69, 0);
    SIP(3, c->bitrate_kbps);
    SIP(4, audcodmod);
    SIP(18, c->dialnorm);
    SIP(19, c->dialnorm);
    SIP(38, dsurmode);
    SIP(5, c->lfe);
    SIP(7, c->usephase90);
    if (c->drcopt != 8) SIP(17, c->drcopt);
    SIP(8, c->suratton);
    SIP(10, c->dcfilt);
    SIP(11, c->lfefilt);
    if (c->comp != 8) { SIP(15, c->comp); SIP(16, c->comp); SIP(13, c->comp); SIP(14, c->comp); }
    SIP(39, c->audprodinfo);
    SIP(40, c->audprodinfo);
    SIP(31, c->mixinglevel + 80);
    SIP(32, c->mixinglevel + 80);
    SIP(33, c->copyright);
    SIP(34, c->original);
    SIP(35, c->bsmode);
    SIP(36, c->roomtype);
    SIP(37, c->roomtype);
    SIP(65, 4); SIP(66, 1); SIP(67, 0);
    SIP(105, c->dec_acmod < 0 ? audcodmod : c->dec_acmod);
#undef SIP
    memcpy(pr, tmp, sizeof(ddpi_enc_param) * n);
    return n;
}

/* Encode nframes; returns ES length in *es_len (caller frees *es_out). */
static int encode_case(const char *tag, int fiveone, int kbps, int fmt)
{
    int nch = fiveone ? 6 : 2;
    int acmod = fiveone ? 7 : 2;
    int lfe = fiveone ? 1 : 0;
    int bytesps = (fmt == 4) ? 2 : 4;
    ddpi_enc_query_op q;
    ddpi_enc_static_params sp;
    ddpi_enc_pgm_cfg pg;
    ddpi_enc_querymem_op qm;
    ddpi_enc_memory_pool pool;
    enc_instance *penc = NULL;
    ddpi_enc_param pr[64];
    struct cfg_vals cv;
    int npr, r, f, k, i;
    unsigned char *pcm = NULL, *outbuf = NULL, *es = NULL;
    int es_len = 0;
    int expected = kbps * 1000 / 250;
    short peak[11];

    printf("---- ENCODE %s (%s, %d ch, %d kbps, %s)\n", tag, fiveone ? "5.1/48k" : "stereo/48k",
           nch, kbps, fmt == 4 ? "S16" : "S32");
    memset(&q, 0, sizeof q); q.defaultmode = 1;
    r = p_e_query(&q);
    check(r == 0 && q.num_pools >= 1 && q.max_pgms == 1 && q.version_major == 3,
          "enc_query rc=%d pools=%d max_pgms=%d version=%d.%d.%d configflags=0x%X defaultmode=%d",
          r, q.num_pools, q.max_pgms, q.version_major, q.version_minor, q.version_update,
          q.configflags, q.defaultmode);

    memset(&sp, 0, sizeof sp); memset(&pg, 0, sizeof pg);
    memcpy(sp.p_modes, q.p_modes, 40);
    sp.max_pgms = q.max_pgms;
    pg.init_mode = q.defaultmode; pg.max_chans = 6; pg.max_wordsperframeset = 24624;
    sp.p_pgm_cfgs = &pg;
    memset(&qm, 0, sizeof qm); memset(&pool, 0, sizeof pool);
    qm.p_pool_reqs = &pool;
    r = p_e_querymem(&sp, &qm);
    check(r == 0 && pool.size > 0 && qm.maxoutbufsize >= (unsigned)expected,
          "enc_querymem rc=%d pool.size=%u maxoutbufsize=%u delay=%u/%u",
          r, (unsigned)pool.size, (unsigned)qm.maxoutbufsize,
          qm.delay.latencysamps, qm.delay.flushsamps);
    pool.p_mem = malloc(pool.size);
    if (!pool.p_mem) return -1;

    r = p_e_open(&penc, &sp, &pool, NULL, NULL);
    check(r == 0 && penc != NULL, "enc_open rc=%d instance=%p", r, (void *)penc);
    if (r != 0) { free(pool.p_mem); return -1; }

    memset(&cv, 0, sizeof cv);
    cv.audcodmod = acmod; cv.lfe = lfe; cv.bitrate_kbps = kbps; cv.dialnorm = 24;
    cv.dsurmode = 0; cv.usephase90 = 0; cv.drcopt = 1; cv.suratton = 0;
    cv.dcfilt = 1; cv.lfefilt = 1; cv.comp = 1; cv.copyright = 1; cv.original = 1;
    cv.bsmode = 0; cv.roomtype = 2; cv.mixinglevel = 25; cv.audprodinfo = 0;
    cv.dec_acmod = -1;
    npr = build_sip(&cv, pr);
    r = p_e_setparams(penc, 0, npr, pr);
    check(r == 0, "enc_setparams nparams=%d rc=%d", npr, r);
    if (r != 0) { p_e_close(penc); free(pool.p_mem); return -1; }

    /* Pipeline PCM: interleaved S16 or S32 in GStreamer channel order. */
    pcm = (unsigned char *)calloc((size_t)NFRAMES * FRAME_SAMPLES * nch, bytesps);
    if (fmt == 4) {
        int16_t *p16 = (int16_t *)pcm;
        for (i = 0; i < NFRAMES * FRAME_SAMPLES; i++)
            for (k = 0; k < nch; k++)
                p16[i * nch + k] = (int16_t)lrint(g_in[k][i] * 32767.0);
    } else {
        int32_t *p32 = (int32_t *)pcm;
        for (i = 0; i < NFRAMES * FRAME_SAMPLES; i++)
            for (k = 0; k < nch; k++)
                p32[i * nch + k] = (int32_t)lrint(g_in[k][i] * 2147483647.0);
    }
    outbuf = (unsigned char *)calloc(1, 4096);
    es = (unsigned char *)malloc(expected * NFRAMES);

    for (f = 0; f < NFRAMES; f++) {
        void *planes[6];
        int offbytes = f * FRAME_SAMPLES * nch * bytesps;
        dlb_buffer inb;
        ddpi_enc_process_ip ip;
        ddpi_enc_process_op op;
        ddpi_enc_pgm_status st;
        unsigned char *ac3ptr = outbuf;
        struct ac3hdr h;
        int octets = -1;
        for (k = 0; k < 6; k++) {
            if (fiveone || k < 2)
                planes[k] = pcm + offbytes + k * bytesps;
            else
                planes[k] = pcm + offbytes;     /* unused slots like the pipeline: pcm_off 0 */
        }
        memset(&inb, 0, sizeof inb);
        inb.nchannel = 6; inb.nstride = nch; inb.data_type = fmt; inb.ppdata = planes;
        memset(&ip, 0, sizeof ip);
        ip.p_pgm_pcm_buffers = &inb; ip.npgms = 1; ip.nsamples = FRAME_SAMPLES;
        memset(peak, 0, sizeof peak);
        memset(&st, 0, sizeof st); st.p_peak = peak;
        memset(outbuf, 0xEE, 4096);
        memset(&op, 0, sizeof op);
        op.bitstream.nchannel = 1; op.bitstream.nstride = 1; op.bitstream.data_type = 1;
        op.bitstream.ppdata = (void **)&ac3ptr;
        op.p_status = &st;
        r = p_e_process(penc, &ip, &op);
        octets = op.noctets;
        if (f == 0 || r != 0 || octets != expected) {
            check(r == 0 && octets == expected,
                  "frame %d enc_process rc=%d noctets=%d expected=%d", f, r, octets, expected);
        }
        if (r == 0 && octets > 0) {
            if (parse_ac3(outbuf, octets, &h) != 0) {
                check(0, "frame %d invalid AC-3 header", f);
                break;
            }
            if (h.fscod != 0 || h.bitrate_bps != kbps * 1000 || h.frame_bytes != expected ||
                h.bsid != 8 || h.acmod != acmod || h.lfeon != lfe || h.dialnorm != cv.dialnorm) {
                check(0, "frame %d header fscod=%d rate=%d frame=%d bsid=%d acmod=%d lfe=%d dialnorm=%d",
                      f, h.fscod, h.bitrate_bps, h.frame_bytes, h.bsid, h.acmod, h.lfeon, h.dialnorm);
                break;
            }
            if (f == 1) {
                check(peak[0] != 0, "process_status peak[0]=%d", peak[0]);
            }
            memcpy(es + es_len, outbuf, octets);
            es_len += octets;
        } else {
            break;
        }
    }
    if (es_len == expected * NFRAMES)
        check(1, "%d AC-3 frames, sync 0x0B77, %d bytes/frame, %d kbps, acmod=%d lfe=%d dialnorm=%d",
              NFRAMES, expected, kbps, acmod, lfe, cv.dialnorm);

    /* Exercise the unused encoder exports (pipeline never calls them). */
    {
        ddpi_enc_param dp[2];
        int r1 = p_e_getparams(penc, 0, 2, dp);
        int r2 = p_e_getdata(penc, 0, 0, 0, 0, 0);
        int r3 = p_e_setdata(penc, 0, 0, 0, 0, 0);
        printf("info: unused enc_getparams/getdata/setdata rc=%d/%d/%d\n", r1, r2, r3);
    }
    r = p_e_close(penc);
    check(r == 0, "enc_close rc=%d", r);
    free(pool.p_mem); free(pcm); free(outbuf);

    /* ---------------- decoder roundtrip ---------------- */
    {
        ddpi_udc_query_op dq;
        ddpi_udc_query_mem_op dqm;
        ddpi_udc_query_ip qip;
        unsigned char *rawmem = NULL, *rawout = NULL;
        void *dechdl, *outbuf_al;
        int zero = 0, one = 1, sixty = 60, drc_mode = 0, downmix = 0;
        int drc_high = 100, drc_low = 100, pcm_scale = 100;
        int out_acmod = acmod, out_lfe = lfe;
        int out_chans = nch;
        int32_t *decoded = (int32_t *)calloc((size_t)NFRAMES * FRAME_SAMPLES * out_chans, 4);
        int decframes = 0;
        int oacmod = out_acmod, olfe = out_lfe;
        dlb_buffer dlb;
        ddpi_udc_pt_op pt;
        int *chan0 = NULL;

        memset(&dq, 0, sizeof dq);
        r = p_d_query(&dq);
        check(r == 0 && dq.version_major >= 1 && dq.delaysamples <= 2048,
              "udc_query rc=%d version=%u.%u.%u delaysamples=%u backend=\"%.32s\"",
              r, dq.version_major, dq.version_minor, dq.version_update, dq.delaysamples,
              dq.backend_name);

        memset(&qip, 0, sizeof qip);
        qip.num_outputs = 1; qip.num_main_outputs = 1; qip.outputs[0].maxnumchannels = 6;
        qip.converter = 0; qip.output_datatype = 5; qip.extension_channels = 0;
        memset(&dqm, 0, sizeof dqm);
        r = p_d_querymem(&qip, &dqm);
        check(r == 0 && dqm.udc_size > 0 && dqm.outputbuffersize >= 36864,
              "udc_query_mem rc=%d udc_size=%u outputbuffersize=%u",
              r, dqm.udc_size, dqm.outputbuffersize);
        rawmem = (unsigned char *)calloc(1, dqm.udc_size + 31);
        rawout = (unsigned char *)calloc(1, dqm.outputbuffersize + 31);
        dechdl = (void *)(((uintptr_t)rawmem + 31) & ~(uintptr_t)31);
        outbuf_al = (void *)(((uintptr_t)rawout + 31) & ~(uintptr_t)31);
        r = p_d_open(&qip, outbuf_al, dechdl);
        check(r == 0, "udc_open rc=%d", r);
        if (r == 0) {
            check(p_d_setprocessparam(dechdl, 0, &zero, 4) == 0, "setprocessparam(0,0)");
            check(p_d_setprocessparam(dechdl, 7, &zero, 4) == 0, "setprocessparam(7,0)");
            check(p_d_setoutparam(dechdl, 0, 0, &oacmod, 4) == 0, "setoutparam(0,0,acmod=%d)", oacmod);
            check(p_d_setoutparam(dechdl, 0, 1, &olfe, 4) == 0, "setoutparam(0,1,lfe=%d)", olfe);
            check(p_d_setprocessparam(dechdl, 2, &one, 4) == 0, "setprocessparam(2,ec_enable=1)");
            check(p_d_setprocessparam(dechdl, 3, &sixty, 4) == 0, "setprocessparam(3,ec_max=60)");
            check(p_d_setoutparam(dechdl, 0, 2, &drc_mode, 4) == 0, "setoutparam(0,2,drc_mode=0)");
            check(p_d_setoutparam(dechdl, 0, 3, &downmix, 4) == 0, "setoutparam(0,3,downmix=0)");
            check(p_d_setoutparam(dechdl, 0, 5, &drc_high, 4) == 0, "setoutparam(0,5,drc_high=100)");
            check(p_d_setoutparam(dechdl, 0, 6, &drc_low, 4) == 0, "setoutparam(0,6,drc_low=100)");
            check(p_d_setoutparam(dechdl, 0, 7, &pcm_scale, 4) == 0, "setoutparam(0,7,pcm_scale=100)");

            memset(&dlb, 0, sizeof dlb);
            memset(&pt, 0, sizeof pt);
            dlb.data_type = 5;
            dlb.ppdata = (void **)&chan0;
            pt.pcmoutbfds = &dlb;

            for (f = 0; f < NFRAMES && f * expected + expected <= es_len; f++) {
                size_t consumed = 0; int ready = 0;
                r = p_d_addbytes(dechdl, (const char *)(es + f * expected), expected, 0,
                                 &consumed, &ready);
                if (r != 0 || consumed != (size_t)expected || !ready) {
                    check(0, "frame %d addbytes rc=%d consumed=%u ready=%d", f, r,
                          (unsigned)consumed, ready);
                    break;
                }
                r = p_d_processtimeslice(dechdl, &pt);
                if (r != 0 || !chan0) {
                    check(0, "frame %d processtimeslice rc=%d chan0=%p", f, r, (void*)chan0);
                    break;
                }
                {
                    int i2, c2;
                    /* UDC slots [L,C,R,Ls,Rs,Lfe] -> GStreamer output order */
                    static const int sl6[6] = {0, 2, 1, 5, 3, 4};
                    static const int sl2[2] = {0, 2};
                    int32_t *dst = decoded + (size_t)f * FRAME_SAMPLES * out_chans;
                    for (i2 = 0; i2 < FRAME_SAMPLES; i2++) {
                        for (c2 = 0; c2 < out_chans; c2++) {
                            int sl = (out_chans == 6) ? sl6[c2] : sl2[c2];
                            dst[i2 * out_chans + c2] = chan0[i2 * 6 + sl];
                        }
                    }
                }
                decframes++;
            }
            check(decframes == NFRAMES, "decoded %d/%d frames", decframes, NFRAMES);

            /* level + sync per channel */
            if (decframes == NFRAMES) {
                int n0 = 6 * FRAME_SAMPLES;      /* steady state, skip startup */
                int nlen = 4096;
                int maxlag = 768;
                int lag_ref = -1;
                int allok = 1;
                for (k = 0; k < out_chans; k++) {
                    const int32_t *d = decoded;
                    int bestlag = -1; double bestcorr = -1.0;
                    int lag, i2;
                    double rms_d = 0.0, rms_i = 0.0;
                    for (lag = 0; lag <= maxlag; lag++) {
                        double sx = 0, sy = 0, sxx = 0, syy = 0, sxy = 0;
                        int cnt = 0;
                        for (i2 = 0; i2 < nlen; i2++) {
                            int di = n0 + i2;
                            int ii = n0 + i2 - lag;
                            double xv, yv;
                            if (di >= decframes * FRAME_SAMPLES || ii < 0) continue;
                            xv = g_in[k][ii];
                            yv = (double)d[(size_t)di * out_chans + k] / 2147483647.0;
                            sx += xv; sy += yv; sxx += xv*xv; syy += yv*yv; sxy += xv*yv;
                            cnt++;
                        }
                        if (cnt > nlen / 2) {
                            double num = cnt * sxy - sx * sy;
                            double den = sqrt((cnt * sxx - sx * sx) * (cnt * syy - sy * sy));
                            double corr = den > 0 ? num / den : 0.0;
                            if (corr > bestcorr) { bestcorr = corr; bestlag = lag; }
                        }
                    }
                    /* RMS ratio at best lag */
                    {
                        double sxx = 0, syy = 0; int cnt = 0;
                        for (i2 = 0; i2 < nlen; i2++) {
                            int di = n0 + i2;
                            int ii = n0 + i2 - bestlag;
                            double xv, yv;
                            if (di >= decframes * FRAME_SAMPLES || ii < 0) continue;
                            xv = g_in[k][ii];
                            yv = (double)d[(size_t)di * out_chans + k] / 2147483647.0;
                            sxx += xv*xv; syy += yv*yv; cnt++;
                        }
                        rms_i = sqrt(sxx / (cnt ? cnt : 1));
                        rms_d = sqrt(syy / (cnt ? cnt : 1));
                    }
                    {
                        double ratio = rms_d / (rms_i > 0 ? rms_i : 1e-9);
                        int ok = bestcorr > 0.95 && ratio > 0.90 && ratio < 1.10 &&
                                 (bestlag == (int)dq.delaysamples);
                        if (!ok) allok = 0;
                        if (k == 0) lag_ref = bestlag;
                        printf("%s channel %d: lag=%d (reported %u) corr=%.4f rms_ratio=%.4f\n",
                               ok ? "ok:  " : "FAIL:", k, bestlag, dq.delaysamples, bestcorr, ratio);
                        if (!ok) g_fail++;
                    }
                    if (lag_ref != bestlag) allok = 0;
                }
                check(allok && lag_ref == (int)dq.delaysamples,
                      "decoded PCM matches source (sync lag %d == query delaysamples %u, level ~1)",
                      lag_ref, dq.delaysamples);
            }

            /* Exercise the unused decoder exports against the live handle. */
            {
                int lt = -1, v = 0; size_t sz = 4;
                int r1 = p_d_get_licensetype(dechdl, &lt);
                int r2 = p_d_getprocessparam(dechdl, 2, &v, &sz);
                sz = 4; int r3 = p_d_getoutparam(dechdl, 0, 3, &v, &sz);
                int r4 = p_d_getframe_mdat(dechdl, 0, 0, NULL);
                int r5 = p_d_gettimeslice_mdat(dechdl, 0, NULL);
                int r6 = p_d_set_license(dechdl, NULL, 0, 0);
                printf("info: unused udc get_licensetype=%d(lic=%d) getprocessparam=%d "
                       "getoutparam=%d getframe_mdat=%d gettimeslice_mdat=%d set_license=%d\n",
                       r1, lt, r2, r3, r4, r5, r6);
            }
            r = p_d_close(dechdl);
            check(r == 0, "udc_close rc=%d", r);
        }
        /* opendebug/closedebug on a fresh instance */
        {
            unsigned char *m2 = (unsigned char *)calloc(1, dqm.udc_size + 63);
            void *h2 = (void *)(((uintptr_t)m2 + 31) & ~(uintptr_t)31);
            int ro = p_d_opendebug(&qip, outbuf_al, h2);
            int rc = p_d_closedebug(h2);
            printf("info: unused udc_opendebug rc=%d closedebug rc=%d\n", ro, rc);
            free(m2);
        }
        free(decoded); free(rawmem); free(rawout);
    }
    free(es);
    return 0;
}

int main(int argc, char **argv)
{
    char path[1024];
    HMODULE he, hd;
    if (argc != 2) { printf("usage: %s <dir>\n", argv[0]); return 2; }
    setvbuf(stdout, NULL, _IONBF, 0);
    SetDllDirectoryA(argv[1]);
    snprintf(path, sizeof path, "%s\\TwcDolbyEncoderApi.dll", argv[1]);
    he = LoadLibraryExA(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!he) { printf("LoadLibrary(%s) failed %lu\n", path, GetLastError()); return 2; }
    snprintf(path, sizeof path, "%s\\TwcDolbyDecoderApi.dll", argv[1]);
    hd = LoadLibraryExA(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!hd) { printf("LoadLibrary(%s) failed %lu\n", path, GetLastError()); return 2; }

    p_e_query = (e_query_t)loadfn(he, "TwcDolbyEncoderApi_enc_query");
    p_e_querymem = (e_querymem_t)loadfn(he, "TwcDolbyEncoderApi_enc_querymem");
    p_e_open = (e_open_t)loadfn(he, "TwcDolbyEncoderApi_enc_open");
    p_e_setparams = (e_setparams_t)loadfn(he, "TwcDolbyEncoderApi_enc_setparams");
    p_e_process = (e_process_t)loadfn(he, "TwcDolbyEncoderApi_enc_process");
    p_e_close = (e_close_t)loadfn(he, "TwcDolbyEncoderApi_enc_close");
    p_e_getparams = (e_getparams_t)loadfn(he, "TwcDolbyEncoderApi_enc_getparams");
    p_e_getdata = (e_5arg_t)loadfn(he, "TwcDolbyEncoderApi_enc_getdata");
    p_e_setdata = (e_5arg_t)loadfn(he, "TwcDolbyEncoderApi_enc_setdata");

    p_d_query = (d_query_t)loadfn(hd, "TwcDolbyDecoderApi_udc_query");
    p_d_querymem = (d_querymem_t)loadfn(hd, "TwcDolbyDecoderApi_udc_query_mem");
    p_d_open = (d_open_t)loadfn(hd, "TwcDolbyDecoderApi_udc_open");
    p_d_setprocessparam = (d_setproc_t)loadfn(hd, "TwcDolbyDecoderApi_udc_setprocessparam");
    p_d_setoutparam = (d_setout_t)loadfn(hd, "TwcDolbyDecoderApi_udc_setoutparam");
    p_d_getprocessparam = (d_getproc_t)loadfn(hd, "TwcDolbyDecoderApi_udc_getprocessparam");
    p_d_getoutparam = (d_getout_t)loadfn(hd, "TwcDolbyDecoderApi_udc_getoutparam");
    p_d_addbytes = (d_addbytes_t)loadfn(hd, "TwcDolbyDecoderApi_udc_addbytes");
    p_d_processtimeslice = (d_pt_t)loadfn(hd, "TwcDolbyDecoderApi_udc_processtimeslice");
    p_d_close = (d_close_t)loadfn(hd, "TwcDolbyDecoderApi_udc_close");
    p_d_closedebug = (d_closedebug_t)loadfn(hd, "TwcDolbyDecoderApi_udc_closedebug");
    p_d_get_licensetype = (d_lic_t)loadfn(hd, "TwcDolbyDecoderApi_udc_get_licensetype");
    p_d_set_license = (d_setlic_t)loadfn(hd, "TwcDolbyDecoderApi_udc_set_license");
    p_d_getframe_mdat = (d_getmdat_t)loadfn(hd, "TwcDolbyDecoderApi_udc_getframe_mdat");
    p_d_gettimeslice_mdat = (d_gettsmdat_t)loadfn(hd, "TwcDolbyDecoderApi_udc_gettimeslice_mdat");
    p_d_opendebug = (d_opendebug_t)loadfn(hd, "TwcDolbyDecoderApi_udc_opendebug");

    gen_signal(6, 1);
    encode_case("51_384_S16", 1, 384, 4);
    encode_case("51_384_S32", 1, 384, 6);
    gen_signal(2, 0);
    encode_case("st_192_S16", 0, 192, 4);
    encode_case("st_192_S32", 0, 192, 6);

    printf("==== %s (%d failures)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}
