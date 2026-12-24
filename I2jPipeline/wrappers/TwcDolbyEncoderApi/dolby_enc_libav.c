/* dolby_enc_libav.c -- libav AC-3 encoder behind the Dolby ddp_enc51 wrapper API.
 *
 * Functional drop-in (OS2 integration, no vendor SDKs): provides the vendor
 * entry points ddpi_enc_* called by wrappers/TwcDolbyEncoderApi/TwcDolbyEncoderApi.c
 * (the 3D Crew forwarders exported by TwcDolbyEncoderApi.dll) on top of the
 * open Libav AC-3 encoder from the gst-libav 1.0.7 snapshot (libavcodec 53.35,
 * libav 0.8.6).  NOT bit-identical to Dolby's ddp_enc51 3.4.2: same API,
 * boundary types (wrappers/boundary/enc_api_dwarf.h), channel layout and
 * AC-3 ES framing, different algorithm/bitstream.
 *
 * What the pipeline (TwcAc3Enc.c / gstdbyenc.c) and the API harness use:
 *   enc_query     fills the query op (version 3.4.2, one pool, one programme,
 *                 default mode, supported mode bitmap) like stock.
 *   enc_querymem  reports the pool size / output bound / delay.
 *   enc_open      validates static parameters and returns our instance.
 *   enc_setparams maps the "SIP" {id, value} pairs (TwcAc3Enc_BuildSipPrms)
 *                 onto the Libav AC-3 encoder options: bitrate (id 3),
 *                 audcodmod (4), lfe (5), dialnorm (18/19), dsurmode (38),
 *                 dmixmode (20), dsurexmode (27), headphone (28), adconv (29),
 *                 mixing level (31/32), copyright (33), original (34),
 *                 bsmode (35), room type (36/37).  Other Dolby-specific ids
 *                 are accepted and ignored.
 *   enc_process   converts one 1536-sample frameset from the caller's
 *                 dlb_buffer (six plane pointers, nstride in samples,
 *                 data_type 3=FLT 4=S16 5=S32/32768 6=S32/2^31 7=U32/f32
 *                 8=double, exactly the enc_process conventions) into the
 *                 interleaved SMPTE order the Libav encoder expects and
 *                 emits one AC-3 frame (syncword 0x0B77) into the caller's
 *                 bitstream buffer.  Fills p_status peaks.
 *   enc_close     tears down the Libav encoder.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "../boundary/enc_api_dwarf.h"

#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/audioconvert.h>
#include <libavutil/dict.h>
#include <libavutil/opt.h>
#include <libavutil/mem.h>

/* Libav 0.8 codec objects (static libavcodec.a); referenced directly so the
 * linker pulls only the AC-3 encoder, not the whole codec registry. */
extern AVCodec ff_ac3_encoder;

/* Libav 0.8 avcodec_open2/close keep a process-global mutex via the
 * registered lock manager; without one, two wrapper instances opened from
 * different GStreamer threads trip "insufficient thread locking". */
#include <windows.h>
static LONG g_twc_avlock_state = 0;
static int twc_av_lock_cb(void **mutex, enum AVLockOp op)
{
    switch (op) {
    case AV_LOCK_CREATE: {
        CRITICAL_SECTION *cs = (CRITICAL_SECTION *)malloc(sizeof *cs);
        if (!cs) return 1;
        InitializeCriticalSection(cs);
        *mutex = cs;
        return 0;
    }
    case AV_LOCK_OBTAIN:
        if (!*mutex) return 1;
        EnterCriticalSection((CRITICAL_SECTION *)*mutex);
        return 0;
    case AV_LOCK_RELEASE:
        if (!*mutex) return 1;
        LeaveCriticalSection((CRITICAL_SECTION *)*mutex);
        return 0;
    case AV_LOCK_DESTROY:
        if (*mutex) {
            DeleteCriticalSection((CRITICAL_SECTION *)*mutex);
            free(*mutex);
            *mutex = NULL;
        }
        return 0;
    }
    return 1;
}
static void twc_av_ensure_locks(void)
{
    if (InterlockedCompareExchange(&g_twc_avlock_state, 1, 0) == 0) {
        av_lockmgr_register(twc_av_lock_cb);
        InterlockedExchange(&g_twc_avlock_state, 2);
    } else {
        while (InterlockedCompareExchange(&g_twc_avlock_state, 2, 2) != 2)
            Sleep(0);
    }
}

typedef void (*twc_enc_errcb)(int iserror, const char *p_msg, const char *p_file,
                              int line, void *p_cbdata);

struct enc_instance_s {
    uint32_t magic;
    twc_enc_errcb errcb;
    void *cbdata;

    /* SIP state (TwcAc3Enc_BuildSipPrms) */
    int bitrate_kbps;
    int acmod;
    int lfe;
    int dialnorm;
    int dsur_mode;
    int dmix_mode;
    int dsurex_mode;
    int dheadphone_mode;
    int adconv_type;
    int mixing_level;
    int room_type;
    int copyright_;
    int original;
    int bsmode;
    int have_dialnorm, have_dsur, have_dmix, have_dsurex, have_dhp, have_adconv;
    int have_mixlevel, have_room, have_copyright, have_original, have_bsmode;
    int have_bitrate, have_acmod, have_lfe;

    AVCodecContext *avctx;
    int configured;
    /* cached configuration the open context was built with */
    int cfg_bitrate, cfg_acmod, cfg_lfe, cfg_dialnorm, cfg_dsur, cfg_dmix,
        cfg_dsurex, cfg_dhp, cfg_adconv, cfg_mixlevel, cfg_room, cfg_copyright,
        cfg_original, cfg_bsmode;
    float *flt;        /* interleaved SMPTE float samples, 1536 * channels */
    int flt_cap;       /* samples capacity (channels * 1536) */
};

#define ENC_MAGIC 0x4C494241u /* "LIBA" */
#define AC3_FRAME_SAMPLES 1536

static const int ac3_channels_tab[8] = { 2, 1, 2, 3, 3, 4, 4, 5 };
/* base layouts for acmod 0..7 (avpriv_ac3_channel_layout_tab) */
static const uint64_t ac3_layout_tab[8] = {
    AV_CH_LAYOUT_STEREO, AV_CH_LAYOUT_MONO, AV_CH_LAYOUT_STEREO,
    AV_CH_LAYOUT_SURROUND, AV_CH_LAYOUT_2_1, AV_CH_LAYOUT_4POINT0,
    AV_CH_LAYOUT_2_2, AV_CH_LAYOUT_5POINT0
};

static void enc_close_ctx(struct enc_instance_s *st)
{
    if (st->avctx) {
        twc_av_ensure_locks();
        avcodec_close(st->avctx);
        av_free(st->avctx);
        st->avctx = NULL;
    }
    st->configured = 0;
}

static int acmod_layout_channels(int acmod, int lfe, uint64_t *layout)
{
    if (acmod < 0 || acmod > 7)
        acmod = 2;
    *layout = ac3_layout_tab[acmod] | (lfe ? AV_CH_LOW_FREQUENCY : 0);
    return ac3_channels_tab[acmod] + (lfe ? 1 : 0);
}

/* Which encoder plane slot holds each channel in SMPTE order.  The pipeline
 * (gstdbyenc.c dby_chan_map) numbers its dlb planesc: slot0=FL, slot1=FR,
 * slot2=FC, slot3=LFE (if present), slot4=left surround/back, slot5=right
 * surround/back; missing channels leave their slot unused. */
static int encoder_slot_for_bit(uint64_t bit, int acmod)
{
    if (acmod == 1) return 0;                 /* mono: slot0 carries FC */
    switch (bit) {
    case AV_CH_FRONT_LEFT:      return 0;
    case AV_CH_FRONT_RIGHT:     return 1;
    case AV_CH_FRONT_CENTER:    return 2;
    case AV_CH_LOW_FREQUENCY:   return 3;
    case AV_CH_BACK_CENTER:     return 4;
    case AV_CH_SIDE_LEFT:       return 4;
    case AV_CH_BACK_LEFT:       return 4;
    case AV_CH_SIDE_RIGHT:      return 5;
    case AV_CH_BACK_RIGHT:      return 5;
    default:                    return -1;
    }
}

static int build_encoder_opts(struct enc_instance_s *st, AVDictionary **opts)
{
    char buf[32];
    uint64_t layout;
    int channels, acmod, lfe;

    /* snapshot current config */
    st->cfg_bitrate = st->have_bitrate ? st->bitrate_kbps : 448;
    st->cfg_acmod   = st->have_acmod ? (st->acmod & 7) : 7;
    st->cfg_lfe     = st->have_lfe ? (st->lfe ? 1 : 0) : 1;
    st->cfg_dialnorm= st->have_dialnorm ? st->dialnorm : 24;
    st->cfg_dsur    = st->have_dsur ? st->dsur_mode : 0;
    st->cfg_dmix    = st->have_dmix ? st->dmix_mode : -1;
    st->cfg_dsurex  = st->have_dsurex ? st->dsurex_mode : -1;
    st->cfg_dhp     = st->have_dhp ? st->dheadphone_mode : -1;
    st->cfg_adconv  = st->have_adconv ? st->adconv_type : -1;
    st->cfg_mixlevel= st->have_mixlevel ? st->mixing_level : -1;
    st->cfg_room    = st->have_room ? st->room_type : -1;
    st->cfg_copyright = st->have_copyright ? st->copyright_ : -1;
    st->cfg_original = st->have_original ? st->original : -1;
    st->cfg_bsmode  = st->have_bsmode ? st->bsmode : -1;

    acmod = st->cfg_acmod;
    lfe = st->cfg_lfe;
    channels = acmod_layout_channels(acmod, lfe, &layout);

    st->avctx = avcodec_alloc_context3(&ff_ac3_encoder);
    if (!st->avctx)
        return -1;
    st->avctx->bit_rate = st->cfg_bitrate * 1000;
    st->avctx->sample_rate = 48000;
    st->avctx->channels = channels;
    st->avctx->channel_layout = layout;
    st->avctx->sample_fmt = AV_SAMPLE_FMT_FLT;
    st->avctx->time_base.num = 1;
    st->avctx->time_base.den = 48000;
    st->avctx->thread_count = 1;
    if (st->cfg_bsmode >= 0 && st->cfg_bsmode <= 7)
        st->avctx->audio_service_type = st->cfg_bsmode;

    if (st->cfg_dialnorm > 0) {
        int dn = st->cfg_dialnorm;
        if (dn > 31) dn = 31;
        snprintf(buf, sizeof buf, "-%d", dn);
    } else {
        snprintf(buf, sizeof buf, "-31");
    }
    av_dict_set(opts, "dialnorm", buf, 0);
    if (st->cfg_dsur >= 0 && st->cfg_dsur <= 2) {
        snprintf(buf, sizeof buf, "%d", st->cfg_dsur);
        av_dict_set(opts, "dsur_mode", buf, 0);
    }
    if (st->cfg_dmix >= 0 && st->cfg_dmix <= 2) {
        snprintf(buf, sizeof buf, "%d", st->cfg_dmix);
        av_dict_set(opts, "dmix_mode", buf, 0);
    }
    if (st->cfg_dsurex >= 0 && st->cfg_dsurex <= 2) {
        snprintf(buf, sizeof buf, "%d", st->cfg_dsurex);
        av_dict_set(opts, "dsurex_mode", buf, 0);
    }
    if (st->cfg_dhp >= 0 && st->cfg_dhp <= 2) {
        snprintf(buf, sizeof buf, "%d", st->cfg_dhp);
        av_dict_set(opts, "dheadphone_mode", buf, 0);
    }
    if (st->cfg_adconv >= 0 && st->cfg_adconv <= 1) {
        snprintf(buf, sizeof buf, "%d", st->cfg_adconv);
        av_dict_set(opts, "ad_conv_type", buf, 0);
    }
    if (st->cfg_mixlevel >= 80 && st->cfg_mixlevel <= 111) {
        snprintf(buf, sizeof buf, "%d", st->cfg_mixlevel);
        av_dict_set(opts, "mixing_level", buf, 0);
    }
    if (st->cfg_room >= 0 && st->cfg_room <= 2) {
        snprintf(buf, sizeof buf, "%d", st->cfg_room);
        av_dict_set(opts, "room_type", buf, 0);
        /* room_type requires mixing_level in Libav; default it if absent */
        if (!(st->cfg_mixlevel >= 80 && st->cfg_mixlevel <= 111))
            av_dict_set(opts, "mixing_level", "105", 0);
    }
    if (st->cfg_copyright >= 0 && st->cfg_copyright <= 1) {
        snprintf(buf, sizeof buf, "%d", st->cfg_copyright);
        av_dict_set(opts, "copyright", buf, 0);
    }
    if (st->cfg_original >= 0 && st->cfg_original <= 1) {
        snprintf(buf, sizeof buf, "%d", st->cfg_original);
        av_dict_set(opts, "original", buf, 0);
    }
    return 0;
}

static int enc_configure(struct enc_instance_s *st)
{
    AVDictionary *opts = NULL;
    int ret;

    if (st->configured)
        return 0;
    twc_av_ensure_locks();
    if (build_encoder_opts(st, &opts) < 0)
        return -1;
    ret = avcodec_open2(st->avctx, &ff_ac3_encoder, &opts);
    av_dict_free(&opts);
    if (ret < 0) {
        fprintf(stderr, "TwcDolbyEncoderApi(libav): avcodec_open2 failed %d "
                "(bitrate=%d acmod=%d lfe=%d)\n", ret, st->cfg_bitrate,
                st->cfg_acmod, st->cfg_lfe);
        if (st->errcb) {
            char msg[128];
            snprintf(msg, sizeof msg, "libav AC-3 encoder open failed (%d)", ret);
            st->errcb(1, msg, "dolby_enc_libav.c", __LINE__, st->cbdata);
        }
        enc_close_ctx(st);
        return -1;
    }
    st->configured = 1;
    return 0;
}

static const char *enc_copyright =
    "libav AC-3 encoder (LGPL), functional drop-in for the Dolby ddp_enc51 3.4.2 wrapper API";

int ddpi_enc_query(ddpi_enc_query_op *op)
{
    static const int p_modes_stock[10] = { 1, 1, 0, 1, 1, 0, 0, 1, 0, 0 };
    if (!op)
        return 25;
    memset(op, 0, sizeof *op);
    op->num_pools = 1;
    op->max_pgms = 1;
    op->version_major = 3;
    op->version_minor = 4;
    op->version_update = 2;
    op->p_copyright = enc_copyright;
    op->configflags = 0x7A;
    op->defaultmode = 0;
    memcpy(op->p_modes, p_modes_stock, sizeof p_modes_stock);
    return 0;
}

int ddpi_enc_querymem(const ddpi_enc_static_params *sp, ddpi_enc_querymem_op *op)
{
    if (!sp || !op)
        return 25;
    if (sp->max_pgms != 1)
        return 26;
    if (!sp->p_pgm_cfgs)
        return 27;
    if (sp->p_pgm_cfgs->max_chans <= 0 || sp->p_pgm_cfgs->max_chans > 11)
        return 27;
    if (!op->p_pool_reqs)
        return 25;
    /* The pool is not used by this implementation (the pipeline allocates it
     * and frees it); report a small positive size so the allocation succeeds. */
    op->p_pool_reqs->size = 4096;
    op->maxoutbufsize = 2560;
    op->delay.latencysamps = 0;
    op->delay.flushsamps = 0;
    return 0;
}

int ddpi_enc_open(enc_instance **pp_enc, const ddpi_enc_static_params *sp,
                  ddpi_enc_memory_pool *pool, twc_enc_errcb errcb, void *cbdata)
{
    struct enc_instance_s *st;
    if (!pp_enc)
        return 25;
    *pp_enc = NULL;
    if (!sp || !pool || pool->size == 0 || !pool->p_mem)
        return 25;
    if (sp->max_pgms != 1)
        return 26;
    if (!sp->p_pgm_cfgs)
        return 27;
    if (sp->p_pgm_cfgs->max_chans <= 0 || sp->p_pgm_cfgs->max_chans > 11)
        return 27;
    st = (struct enc_instance_s *)calloc(1, sizeof *st);
    if (!st)
        return 25;
    st->magic = ENC_MAGIC;
    st->errcb = errcb;
    st->cbdata = cbdata;
    st->bitrate_kbps = 448;
    st->acmod = 7;
    st->lfe = 1;
    st->dialnorm = 24;
    *pp_enc = (enc_instance *)st;
    return 0;
}

int ddpi_enc_setparams(enc_instance *p_enc, int pgm, int nparams,
                       const ddpi_enc_param *params)
{
    struct enc_instance_s *st = (struct enc_instance_s *)p_enc;
    int i;
    if (!st || st->magic != ENC_MAGIC)
        return 25;
    if (pgm != 0)
        return 20;
    if (nparams < 0)
        return 25;
    for (i = 0; i < nparams; i++) {
        int id = params[i].id, val = params[i].val;
        switch (id) {
        case 1:  /* encoder mode selector (7 in 6.15.1, 1 older) */ break;
        case 3:  st->bitrate_kbps = val; st->have_bitrate = 1; break;
        case 4:  st->acmod = val & 7; st->have_acmod = 1; break;
        case 5:  st->lfe = val != 0; st->have_lfe = 1; break;
        case 7:  /* surround-phase-shift: not written by Libav */ break;
        case 8:  /* surround attenuation: not written by Libav */ break;
        case 10: case 11: case 15: case 16: case 13: case 14: /* filters/comp */ break;
        case 17: /* DRC profile */ break;
        case 18: case 19: st->dialnorm = val; st->have_dialnorm = 1; break;
        case 20: st->dmix_mode = val; st->have_dmix = 1; break;
        case 23: case 24: case 25: case 26: /* LtRt/LoRo mix levels (pre-6.15) */ break;
        case 27: st->dsurex_mode = val; st->have_dsurex = 1; break;
        case 28: st->dheadphone_mode = val; st->have_dhp = 1; break;
        case 29: st->adconv_type = val; st->have_adconv = 1; break;
        case 31: case 32: st->mixing_level = val; st->have_mixlevel = 1; break;
        case 33: st->copyright_ = val; st->have_copyright = 1; break;
        case 34: st->original = val; st->have_original = 1; break;
        case 35: st->bsmode = val; st->have_bsmode = 1; break;
        case 36: case 37: st->room_type = val; st->have_room = 1; break;
        case 38: st->dsur_mode = val; st->have_dsur = 1; break;
        case 69: case 65: case 66: case 67: case 105: /* codec setup ids */ break;
        default: break; /* accept unknown ids like the Dolby table would */
        }
    }
    /* If already opened and a relevant option changed, force reconfigure. */
    if (st->configured) {
        if ((st->have_bitrate && st->bitrate_kbps != st->cfg_bitrate) ||
            (st->have_acmod && (st->acmod & 7) != st->cfg_acmod) ||
            (st->have_lfe && (st->lfe != 0) != (st->cfg_lfe != 0)) ||
            (st->have_dialnorm && st->dialnorm != st->cfg_dialnorm) ||
            (st->have_dsur && st->dsur_mode != st->cfg_dsur) ||
            (st->have_dmix && st->dmix_mode != st->cfg_dmix) ||
            (st->have_dsurex && st->dsurex_mode != st->cfg_dsurex) ||
            (st->have_dhp && st->dheadphone_mode != st->cfg_dhp) ||
            (st->have_adconv && st->adconv_type != st->cfg_adconv) ||
            (st->have_mixlevel && st->mixing_level != st->cfg_mixlevel) ||
            (st->have_room && st->room_type != st->cfg_room) ||
            (st->have_copyright && st->copyright_ != st->cfg_copyright) ||
            (st->have_original && st->original != st->cfg_original) ||
            (st->have_bsmode && st->bsmode != st->cfg_bsmode))
            enc_close_ctx(st);
    }
    return 0;
}

static float read_sample(const unsigned char *base, int idx, int stride, int data_type, int ch)
{
    long off;
    switch (data_type) {
    case 3: /* 32-bit float */
        off = (long)idx * stride * 4 + ch * 0;
        return ((const float *)base)[off / 4];
    case 4: /* S16 */
        off = (long)idx * stride * 2 + ch * 0;
        return (float)((const int16_t *)base)[off / 2] / 32768.0f;
    case 5: /* S32 with 1.0 = 32768 */
        off = (long)idx * stride * 4 + ch * 0;
        return (float)((const int32_t *)base)[off / 4] / 32768.0f;
    case 6: /* S32 normalized 1.0 = 2^31 */
        off = (long)idx * stride * 4 + ch * 0;
        return (float)((const int32_t *)base)[off / 4] / 2147483648.0f;
    case 7: /* U32 raw / float bits fourth variant; treat as float32 */
        off = (long)idx * stride * 4 + ch * 0;
        return ((const float *)base)[off / 4];
    case 8: /* F64 */
        off = (long)idx * stride * 8 + ch * 0;
        return (float)((const double *)base)[off / 8];
    default:
        return 0.0f;
    }
}

int ddpi_enc_process(enc_instance *p_enc, const ddpi_enc_process_ip *ip,
                     ddpi_enc_process_op *op)
{
    struct enc_instance_s *st = (struct enc_instance_s *)p_enc;
    const dlb_buffer *inb;
    uint64_t layout;
    int channels, i, ch, slot, ret;
    int nsamples, nactive = 0;
    int smpte_slot[8];
    uint64_t bits;
    AVPacket pkt;
    AVFrame frame;
    int got = 0;
    unsigned char *outbuf;
    int expected;
    short peaks[8];

    if (!st || st->magic != ENC_MAGIC)
        return 25;
    if (!ip || !op)
        return 25;
    if (op->bitstream.nchannel != 1 || op->bitstream.nstride != 1 ||
        op->bitstream.data_type != 1)
        return 28;
    if (!op->bitstream.ppdata || !op->bitstream.ppdata[0])
        return 25;
    if (ip->npgms != 1)
        return 20;
    if (ip->nsamples != AC3_FRAME_SAMPLES)
        return 23;
    if (!ip->p_pgm_pcm_buffers)
        return 25;
    inb = &ip->p_pgm_pcm_buffers[0];
    if (!inb->ppdata || inb->nstride < 1)
        return 25;
    if (inb->data_type < 3 || inb->data_type > 8)
        return 29;

    if (enc_configure(st) < 0)
        return 1001;

    channels = acmod_layout_channels(st->cfg_acmod, st->cfg_lfe, &layout);
    nsamples = AC3_FRAME_SAMPLES;

    /* Build the list of encoder plane slots in SMPTE (ascending layout bit) order. */
    for (bits = 1, ch = 0; bits && ch < channels; bits <<= 1) {
        if (!(layout & bits))
            continue;
        slot = encoder_slot_for_bit(bits, st->cfg_acmod);
        if (slot < 0)
            return 29;
        if (slot >= inb->nchannel && inb->nchannel > 0)
            return 29;
        if (!inb->ppdata[slot])
            return 25;
        smpte_slot[ch++] = slot;
    }
    nactive = ch;
    if (nactive != channels)
        return 29;

    if (channels * nsamples > st->flt_cap) {
        float *nf = (float *)realloc(st->flt, (size_t)channels * nsamples * sizeof(float));
        if (!nf)
            return 25;
        st->flt = nf;
        st->flt_cap = channels * nsamples;
    }

    memset(peaks, 0, sizeof peaks);
    for (ch = 0; ch < channels; ch++) {
        const unsigned char *base = (const unsigned char *)inb->ppdata[smpte_slot[ch]];
        int slotidx = smpte_slot[ch];
        double peak = 0.0;
        for (i = 0; i < nsamples; i++) {
            float s = read_sample(base, i, (int)inb->nstride, inb->data_type, 0);
            st->flt[i * channels + ch] = s;
            {
                double a = s < 0 ? -(double)s : (double)s;
                if (a > peak) peak = a;
            }
        }
        if (slotidx >= 0 && slotidx < 8) {
            double pk = peak * 32767.0;
            if (pk > 32767.0) pk = 32767.0;
            peaks[slotidx] = (short)(pk + 0.5);
        }
    }

    outbuf = (unsigned char *)op->bitstream.ppdata[0];
    expected = (st->cfg_bitrate * 1000) / 250; /* 48 kHz: bps*1536/48000/8 */
    if (expected < 128) expected = 128;
    if (expected > 2560) expected = 2560;

    av_init_packet(&pkt);
    pkt.data = outbuf;
    pkt.size = expected;
    memset(&frame, 0, sizeof frame);
    frame.nb_samples = nsamples;
    frame.format = AV_SAMPLE_FMT_FLT;
    frame.data[0] = (uint8_t *)st->flt;
    frame.extended_data = frame.data;
    ret = avcodec_encode_audio2(st->avctx, &pkt, &frame, &got);
    if (ret < 0)
        return 1001;
    if (!got || pkt.size <= 0)
        return 1001;
    op->noctets = pkt.size;

    if (op->p_status) {
        ddpi_enc_pgm_status *ps = op->p_status;
        short *p_peak = ps->p_peak;
        ps->framesperframeset = 1;
        ps->outchans = (short)channels;
        ps->bsid = 8;
        ps->p_peak = p_peak;
        ps->complev = 0;
        ps->linecomp = 0;
        ps->rfcomp = 0;
        ps->smr = 0;
        if (p_peak) {
            for (i = 0; i < 6; i++)
                p_peak[i] = peaks[i];
        }
    }
    return 0;
}

int ddpi_enc_close(enc_instance *p_enc)
{
    struct enc_instance_s *st = (struct enc_instance_s *)p_enc;
    if (!st || st->magic != ENC_MAGIC)
        return 25;
    enc_close_ctx(st);
    if (st->flt)
        free(st->flt);
    st->magic = 0;
    free(st);
    return 0;
}

/* Unused by I2jPipeline (INFERRED signatures in the wrapper header). */
int ddpi_enc_getdata(enc_instance *p_enc, int a1, int a2, int a3, int a4, int a5)
{
    (void)p_enc; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 1003;
}

int ddpi_enc_getparams(enc_instance *p_enc, int pgm, int nparams,
                       ddpi_enc_param *p_params)
{
    (void)p_enc; (void)pgm; (void)nparams; (void)p_params;
    return 1003;
}

int ddpi_enc_setdata(enc_instance *p_enc, int a1, int a2, int a3, int a4, int a5)
{
    (void)p_enc; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return 1003;
}
