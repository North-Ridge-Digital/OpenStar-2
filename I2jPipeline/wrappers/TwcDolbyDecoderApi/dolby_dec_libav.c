/* dolby_dec_libav.c -- libav AC-3 decoder behind the Dolby UDC wrapper API.
 *
 * Functional drop-in (OS2 integration, no vendor SDKs): provides the vendor
 * entry points ddpi_udc_* called by wrappers/TwcDolbyDecoderApi/TwcDolbyDecoderApi.c
 * (exported by TwcDolbyDecoderApi.dll) on top of the open Libav AC-3 decoder
 * from the gst-libav 1.0.7 snapshot (libavcodec 53.35, libav 0.8.6).  NOT
 * bit-identical to Dolby's UDC 1.1.0 decoder.
 *
 * Boundary behaviour reproduced from the stock wrapper and its only pipeline
 * caller (TwcDbyDec.c):
 *   - the instance handle is caller-provided, zeroed, 32-byte aligned memory
 *     of udc_size bytes (query_mem); the output buffer is caller-provided,
 *     32-byte aligned, outputbuffersize bytes;
 *   - output layout: 1536 samples x 6 int32 slots, AC-3 channel order
 *     [L, C, R, Ls, Rs, Lfe] (TwcDbyDec copy_out_* reads slots 0,2 for
 *     stereo and 0,2,1,5,3,4 for 5.1 GStreamer order);
 *   - addbytes consumes ES bytes and raises timeslicecomplete when a complete
 *     AC-3 frame is available; processtimeslice decodes it and publishes the
 *     PCM buffer through pt_op->pcmoutbfds->ppdata[0] (TwcDbyDec.dlb.ppdata
 *     points at priv->chan_data[0]);
 *   - setoutparam 0/1 select the output AC-3 mode (out_acmod/out_lfe); when a
 *     stereo/mono output is requested for a multichannel stream we downmix;
 *     pcm_scale is a linear percentage applied to the int32 output.
 * The Dolby UDC DRC modes (drc_mode/drc_high/drc_low) and error concealment
 * parameters are accepted but only Libav's standard drc_scale applies.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "../boundary/udc_api_dwarf.h"

#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/audioconvert.h>
#include <libavutil/dict.h>
#include <libavutil/opt.h>
#include <libavutil/mem.h>

extern AVCodec ff_ac3_decoder;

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

#define DEC_MAGIC 0x4C494244u   /* "LIBD" */
#define OUT_SLOTS 6
#define OUT_FRAME_SAMPLES 1536
#define OUT_BUFSIZE (OUT_SLOTS * OUT_FRAME_SAMPLES * 4) /* 36864 */
#define PENDING_MAX 8192
#define DEC_FRAME_SAMPLES 1536

/* AC-3 acmod -> main channel count (ff_ac3_channels_tab) */
static const int dec_ac3_channels[8] = { 2, 1, 2, 3, 3, 4, 4, 5 };

struct dec_state {
    uint32_t magic;
    void *outbuf;
    int outbuf_size;
    AVCodecContext *avctx;
    int opened;

    /* setoutparam / setprocessparam state */
    int out_acmod;       /* -1: match bitstream */
    int out_lfe;
    int drc_mode;
    int stereo_downmix;
    int drc_high, drc_low;
    int pcm_scale;       /* percent, 100 = unity */
    int ec_enable;
    int ec_max_repeats;
    int processparam0;
    int processparam7;

    /* pending ES bytes and complete frame */
    unsigned char pending[PENDING_MAX];
    int pending_len;
    int frame_ready;
    int frame_len;

    float *flt;          /* decode scratch, CAP bytes */
    int flt_cap;
};

static const char *dec_copyright =
    "libav AC-3 decoder (LGPL), functional drop-in for the Dolby UDC 1.1.0 wrapper API";

static struct dec_state *dec_get(void *p_udchdl)
{
    struct dec_state *st = (struct dec_state *)p_udchdl;
    if (!st)
        return NULL;
    if (p_udchdl && st->magic != DEC_MAGIC) {
        /* open may not have run yet only for query paths, which do not take a handle */
        return NULL;
    }
    return st;
}

/* Map the UDC output DRC controls onto Libav's drc_scale (0..1).  The
 * pipeline's broadcast decoder sets drc-mode 0 ("custom (none)"), which must
 * leave the bitstream's dynamic range untouched -> drc_scale 0. */
static void dec_apply_drc(struct dec_state *st)
{
    double scale;
    if (!st || !st->avctx || !st->avctx->priv_data)
        return;
    if (st->drc_mode == 0)
        scale = 0.0;
    else
        scale = 1.0 * (double)st->drc_high / 100.0;
    av_opt_set_double(st->avctx->priv_data, "drc_scale", scale, 0);
}

/* Parse AC-3 frame byte length from the first 5 bytes. Returns 0 if not sync/invalid. */
static int ac3_frame_len(const unsigned char *p, int avail)
{
    int fscod, frmsizecod;
    static const int words_tab[3][19] = {
        {64,80,96,112,128,160,192,224,256,320,384,448,512,640,768,896,1024,1152,1280},
        {69,87,104,121,139,174,208,243,278,348,417,487,557,696,835,975,1114,1253,1393},
        {96,120,144,168,192,240,288,336,384,480,576,672,768,960,1152,1344,1536,1728,1920}
    };
    if (avail < 5 || p[0] != 0x0B || p[1] != 0x77)
        return 0;
    fscod = (p[4] >> 6) & 3;
    frmsizecod = p[4] & 0x3F;
    if (fscod >= 3)
        return 0;
    if ((frmsizecod >> 1) >= 19)
        return 0;
    return 2 * words_tab[fscod][frmsizecod >> 1];
}

/* Map a decoded Libav SMPTE channel (by AV_CH bit) to the UDC output slot. */
static int udc_slot_for_bit(uint64_t bit)
{
    switch (bit) {
    case AV_CH_FRONT_LEFT:    return 0;
    case AV_CH_FRONT_CENTER:  return 1;
    case AV_CH_FRONT_RIGHT:   return 2;
    case AV_CH_SIDE_LEFT:     return 3;
    case AV_CH_BACK_LEFT:     return 3;
    case AV_CH_BACK_CENTER:   return 3;
    case AV_CH_SIDE_RIGHT:    return 4;
    case AV_CH_BACK_RIGHT:    return 4;
    case AV_CH_LOW_FREQUENCY: return 5;
    default:                  return -1;
    }
}

static int dec_open_codec(struct dec_state *st)
{
    int ret;
    twc_av_ensure_locks();
    st->avctx = avcodec_alloc_context3(&ff_ac3_decoder);
    if (!st->avctx)
        return -1;
    st->avctx->request_sample_fmt = AV_SAMPLE_FMT_FLT;
    st->avctx->get_buffer = avcodec_default_get_buffer;
    st->avctx->release_buffer = avcodec_default_release_buffer;
    ret = avcodec_open2(st->avctx, &ff_ac3_decoder, NULL);
    if (ret < 0) {
        fprintf(stderr, "TwcDolbyDecoderApi(libav): avcodec_open2 failed %d\n", ret);
        av_free(st->avctx);
        st->avctx = NULL;
        return -1;
    }
    st->flt_cap = 1536 * 8 * (int)sizeof(float);
    st->flt = (float *)av_malloc(st->flt_cap);
    if (!st->flt) {
        avcodec_close(st->avctx);
        av_free(st->avctx);
        st->avctx = NULL;
        return -1;
    }
    st->opened = 1;
    return 0;
}

int ddpi_udc_query(ddpi_udc_query_op *p_out)
{
    if (!p_out)
        return 25;
    memset(p_out, 0, sizeof *p_out);
    p_out->version_major = 1;
    p_out->version_minor = 1;
    p_out->version_update = 0;
    p_out->p_copyright = dec_copyright;
    p_out->delaysamples = 256; /* libav AC-3 decoder filter delay (measured) */
    p_out->debug_build = 0;
    p_out->license_required = 0;
    strncpy(p_out->backend_name, "libav ac3", sizeof(p_out->backend_name) - 1);
    strncpy(p_out->di_version, "0.8.6", sizeof(p_out->di_version) - 1);
    strncpy(p_out->compiler_ver, "GCC i686-w64-mingw32", sizeof(p_out->compiler_ver) - 1);
    strncpy(p_out->defines, "_MT", sizeof(p_out->defines) - 1);
    return 0;
}

int ddpi_udc_query_mem(const ddpi_udc_query_ip *p_in, ddpi_udc_query_mem_op *p_out)
{
    int i;
    if (!p_in || !p_out)
        return 1004;
    if (p_in->num_outputs < 0 || p_in->num_outputs > 8)
        return 1004;
    if (p_in->num_main_outputs < 0 || p_in->num_main_outputs > p_in->num_outputs)
        return 1004;
    if (p_in->num_outputs == 0)
        return 1004;
    for (i = 0; i < p_in->num_outputs; i++) {
        if (p_in->outputs[i].maxnumchannels <= 0 || p_in->outputs[i].maxnumchannels > 8)
            return 1004;
    }
    if (p_in->output_datatype != 5)
        return 1004;
    memset(p_out, 0, sizeof *p_out);
    p_out->udc_size = (unsigned)((sizeof(struct dec_state) + 63) & ~(size_t)63);
    p_out->outputbuffersize = OUT_BUFSIZE;
    return 0;
}

int ddpi_udc_open(const ddpi_udc_query_ip *p_in, void *p_outputbuffer, void *p_udchdl)
{
    struct dec_state *st = (struct dec_state *)p_udchdl;
    if (!p_in || !p_outputbuffer || !p_udchdl)
        return 1004;
    if (((uintptr_t)p_outputbuffer & 31) || ((uintptr_t)p_udchdl & 31))
        return 1026;
    memset(st, 0, sizeof *st);
    st->magic = DEC_MAGIC;
    st->outbuf = p_outputbuffer;
    st->outbuf_size = OUT_BUFSIZE;
    st->out_acmod = -1;
    st->out_lfe = 0;
    st->drc_mode = 2;
    st->stereo_downmix = 0;
    st->drc_high = 100;
    st->drc_low = 100;
    st->pcm_scale = 100;
    st->ec_enable = 1;
    st->ec_max_repeats = 60;
    if (dec_open_codec(st) < 0) {
        st->magic = 0;
        return 1001;
    }
    return 0;
}

int ddpi_udc_setprocessparam(void *p_udchdl, int paramid, const void *p_value, size_t size)
{
    struct dec_state *st = dec_get(p_udchdl);
    int v;
    if (!st)
        return 1004;
    if (size != 4 || !p_value)
        return 1005;
    v = *(const int *)p_value;
    switch (paramid) {
    case 0: st->processparam0 = v; break;
    case 2: if (v < 0 || v > 1) return 1004; st->ec_enable = v; break;
    case 3: st->ec_max_repeats = (unsigned)v; break;
    case 4: break;
    case 6: break;
    case 7: st->processparam7 = v; break;
    default: return 1003;
    }
    return 0;
}

int ddpi_udc_setoutparam(void *p_udchdl, int outidx, int paramid,
                         const void *p_value, size_t size)
{
    struct dec_state *st = dec_get(p_udchdl);
    int v;
    if (!st)
        return 1004;
    if (size != 4 || !p_value)
        return 1005;
    if (outidx != 0)
        return 1003;
    v = *(const int *)p_value;
    switch (paramid) {
    case 0: if (v < -1 || v > 22) return 1004; st->out_acmod = v; break;
    case 1: if (v < 0 || v > 2) return 1004; st->out_lfe = v; break;
    case 2: if (v < 0 || v > 7) return 1004; st->drc_mode = v; dec_apply_drc(st); break;
    case 3: if (v < 0 || v > 2) return 1004; st->stereo_downmix = v; break;
    case 4: if (v < 0 || v > 3) return 1004; break;
    case 5: if (v < 0 || v > 100) return 1004; st->drc_high = v; dec_apply_drc(st); break;
    case 6: if (v < 0 || v > 100) return 1004; st->drc_low = v; break;
    case 7: if (v < 0 || v > 100) return 1004; st->pcm_scale = v; break;
    case 8: if (v < 0 || v > 1) return 1004; break;
    case 9: if (v < 0 || v > 1) return 1004; break;
    default: return 1003;
    }
    return 0;
}

int ddpi_udc_addbytes(void *p_udchdl, const char *p_buf, size_t nbytes, int inputidx,
                      size_t *p_bytesconsumed, int *p_timeslicecomplete)
{
    struct dec_state *st = dec_get(p_udchdl);
    const unsigned char *p = (const unsigned char *)p_buf;
    size_t used = 0;
    int flen;

    if (!st)
        return 1004;
    if (!p_bytesconsumed || !p_timeslicecomplete)
        return 1004;
    *p_bytesconsumed = 0;
    *p_timeslicecomplete = 0;
    if (inputidx != 0)
        return 1003;
    if (!p_buf || nbytes == 0)
        return 0;

    /* We only ever leave an incomplete frame prefix in pending. */
    if (st->pending_len > 0) {
        int need, take;
        /* ensure header is present */
        while (st->pending_len < 5 && used < nbytes)
            st->pending[st->pending_len++] = p[used++];
        if (st->pending_len < 5) {
            *p_bytesconsumed = used;
            return 0;
        }
        flen = ac3_frame_len(st->pending, st->pending_len);
        if (flen <= 0 || flen > PENDING_MAX) {
            /* resync: drop the bogus prefix and reprocess remaining new bytes */
            st->pending_len = 0;
            /* fall through to fresh scan; bytes used so far are consumed */
            *p_bytesconsumed = used;
            return 0;
        }
        need = flen - st->pending_len;
        take = (size_t)need < (nbytes - used) ? need : (int)(nbytes - used);
        memcpy(st->pending + st->pending_len, p + used, take);
        st->pending_len += take;
        used += take;
        if (st->pending_len == flen) {
            st->frame_ready = 1;
            st->frame_len = flen;
            *p_timeslicecomplete = 1;
        }
        *p_bytesconsumed = used;
        return 0;
    }

    /* No pending data: scan for syncword in the new buffer. */
    {
        size_t s = 0;
        while (s + 1 < nbytes && !(p[s] == 0x0B && p[s + 1] == 0x77))
            s++;
        if (s + 1 >= nbytes) {
            if (nbytes > 0 && p[nbytes - 1] == 0x0B) {
                st->pending[0] = 0x0B;
                st->pending_len = 1;
            }
            *p_bytesconsumed = nbytes;
            return 0;
        }
        used = s;
        if (nbytes - used < 5) {
            int n = (int)(nbytes - used);
            memcpy(st->pending, p + used, n);
            st->pending_len = n;
            *p_bytesconsumed = nbytes;
            return 0;
        }
        flen = ac3_frame_len(p + used, (int)(nbytes - used));
        if (flen <= 0 || flen > PENDING_MAX) {
            /* drop one byte and report; caller resubmits the rest */
            *p_bytesconsumed = used + 1;
            return 0;
        }
        if (nbytes - used >= (size_t)flen) {
            memcpy(st->pending, p + used, flen);
            st->pending_len = flen;
            st->frame_ready = 1;
            st->frame_len = flen;
            *p_bytesconsumed = used + flen;
            *p_timeslicecomplete = 1;
             return 0;
        }
        memcpy(st->pending, p + used, (size_t)(nbytes - used));
        st->pending_len = (int)(nbytes - used);
        *p_bytesconsumed = nbytes;
        return 0;
    }
}

int ddpi_udc_processtimeslice(void *p_udchdl, ddpi_udc_pt_op *p_ptop)
{
    struct dec_state *st = dec_get(p_udchdl);
    AVPacket pkt;
    int out_bytes, ret, channels, i, c, nsamp;
    int32_t *dst;
    int slots[8];
    int nb = 0;
    uint64_t bits;
    uint64_t layout;

    if (!st)
        return 1004;
    if (!p_ptop)
        return 1004;
    if (!st->opened || !st->avctx)
        return 1003;

    dst = (int32_t *)st->outbuf;
    memset(dst, 0, OUT_BUFSIZE);
    if (!st->frame_ready || st->frame_len <= 0) {
        /* no complete frame: publish silence */
        if (p_ptop->pcmoutbfds && p_ptop->pcmoutbfds->ppdata)
            *p_ptop->pcmoutbfds->ppdata = dst;
        return 1003;
    }

    av_init_packet(&pkt);
    pkt.data = st->pending;
    pkt.size = st->frame_len;
    out_bytes = st->flt_cap;
    dec_apply_drc(st);
    ret = avcodec_decode_audio3(st->avctx, (int16_t *)st->flt, &out_bytes, &pkt);
    st->pending_len = 0;
    st->frame_ready = 0;
    if (ret < 0 || out_bytes <= 0) {
        /* decode failure: silence, concealment */
        if (p_ptop->pcmoutbfds && p_ptop->pcmoutbfds->ppdata)
            *p_ptop->pcmoutbfds->ppdata = dst;
        p_ptop->pcmdatavalid[0] = 0;
        p_ptop->dec_status[0] = DDPI_UDC_DEC_STATUS_IND_FULLERR_DEP_NOERROR;
        return 0;
    }

    channels = st->avctx->channels;
    if (channels < 1) channels = 1;
    if (channels > 8) channels = 8;
    nsamp = out_bytes / (channels * 4);
    if (nsamp > OUT_FRAME_SAMPLES) nsamp = OUT_FRAME_SAMPLES;

    layout = st->avctx->channel_layout;
    /* map decoder output channels to UDC slots */
    if (layout) {
        for (bits = 1; bits && nb < channels; bits <<= 1) {
            int sl;
            if (!(layout & bits))
                continue;
            sl = udc_slot_for_bit(bits);
            if (sl < 0)
                continue;
            slots[nb++] = sl;
        }
    }
    if (nb != channels) {
        /* fallback by channel count: Libav SMPTE order */
        nb = 0;
        if (channels == 1) slots[nb++] = 1;
        else if (channels == 2) { slots[nb++] = 0; slots[nb++] = 2; }
        else if (channels == 3) { slots[nb++] = 0; slots[nb++] = 2; slots[nb++] = 1; }
        else if (channels == 4) { slots[nb++] = 0; slots[nb++] = 2; slots[nb++] = 3; slots[nb++] = 4; }
        else if (channels == 5) { slots[nb++] = 0; slots[nb++] = 2; slots[nb++] = 1; slots[nb++] = 3; slots[nb++] = 4; }
        else if (channels == 6) { int tmp[6] = {0,2,1,5,3,4}; for (c=0;c<6;c++) slots[nb++]=tmp[c]; }
        else { for (c = 0; c < channels && c < 6; c++) slots[nb++] = c; }
    }

    {
        double scale = 2147483647.0 * (double)st->pcm_scale / 100.0;
        for (i = 0; i < nsamp; i++) {
            for (c = 0; c < nb; c++) {
                double v = (double)st->flt[i * channels + c] * scale;
                int32_t iv;
                if (v > 2147483647.0) v = 2147483647.0;
                if (v < -2147483648.0) v = -2147483648.0;
                iv = (int32_t)(v >= 0 ? v + 0.5 : v - 0.5);
                dst[i * OUT_SLOTS + slots[c]] = iv;
            }
        }
    }

    /* Requested output mode from TwcDbyDec (setoutparam 0/1).  If a
     * stereo/mono downmix is requested for a multichannel stream, produce it. */
    {
        int want = -1;
        if (st->out_acmod >= 1 && st->out_acmod <= 7) {
            int main_ch = dec_ac3_channels[st->out_acmod];
            want = main_ch + (st->out_lfe ? 1 : 0);
        }
        if (want > 0 && want != channels && want <= 2) {
            double cmix = 0.70710678, smix = 0.70710678;
            double norm = 1.0 + cmix + smix;
            for (i = 0; i < nsamp; i++) {
                int32_t *s = &dst[i * OUT_SLOTS];
                double L = s[0] / 2147483647.0;
                double C = s[1] / 2147483647.0;
                double R = s[2] / 2147483647.0;
                double Ls = s[3] / 2147483647.0;
                double Rs = s[4] / 2147483647.0;
                double l = (L + cmix * C + smix * Ls) / norm;
                double r = (R + cmix * C + smix * Rs) / norm;
                int32_t lv, rv;
                if (st->stereo_downmix == 1) /* Lt/Rt: invert surround on right */
                    r = (R + cmix * C - smix * Rs) / norm;
                l *= 2147483647.0; r *= 2147483647.0;
                lv = (int32_t)(l >= 0 ? l + 0.5 : l - 0.5);
                rv = (int32_t)(r >= 0 ? r + 0.5 : r - 0.5);
                s[0] = s[1] = s[2] = s[3] = s[4] = s[5] = 0;
                if (want == 1) {
                    s[1] = (int32_t)(((double)lv + (double)rv) * 0.5);
                } else {
                    s[0] = lv;
                    s[2] = rv;
                }
            }
        } else if (want >= 5 && channels == 2) {
            /* stereo source upmixed to 5.1 request: pass L/R, silence rest */
            for (i = 0; i < nsamp; i++) {
                int32_t *s = &dst[i * OUT_SLOTS];
                s[1] = s[3] = s[4] = s[5] = 0;
                /* full-source mapping already placed L in 0 and R in 2 */
            }
        }
    }

    if (p_ptop->pcmoutbfds && p_ptop->pcmoutbfds->ppdata)
        *p_ptop->pcmoutbfds->ppdata = dst;
    p_ptop->pcmdatavalid[0] = 1;
    p_ptop->pcmsamplerate = st->avctx->sample_rate;
    p_ptop->numofoutputs = 1;
    p_ptop->sourcechcfg[0] = channels;
    p_ptop->decodechcfg[0] = channels;
    p_ptop->cnv_status = DDPI_UDC_CNV_STATUS_FRMSET_OK;
    p_ptop->cnv_syncstatus = DDPI_UDC_CNV_SYNC_STATUS_NOCHANGE_INSYNC;
    p_ptop->dec_status[0] = DDPI_UDC_DEC_STATUS_NOERR;
    return 0;
}

int ddpi_udc_close(void *p_udchdl)
{
    struct dec_state *st = (struct dec_state *)p_udchdl;
    if (!st || st->magic != DEC_MAGIC)
        return 1004;
    if (st->avctx) {
        twc_av_ensure_locks();
        avcodec_close(st->avctx);
        av_free(st->avctx);
        st->avctx = NULL;
    }
    if (st->flt) {
        av_freep(&st->flt);
        st->flt = NULL;
    }
    st->opened = 0;
    st->magic = 0;
    return 0;
}

int ddpi_udc_closedebug(void *p_udchdl)
{
    return ddpi_udc_close(p_udchdl);
}

int ddpi_udc_get_licensetype(void *p_udchdl, int *p_licensetype)
{
    (void)p_udchdl;
    if (p_licensetype)
        *p_licensetype = 1;
    return 0;
}

int ddpi_udc_getoutparam(void *p_udchdl, int outidx, int paramid, void *p_value, size_t *p_size)
{
    struct dec_state *st = dec_get(p_udchdl);
    int v;
    if (!st || !p_value || !p_size)
        return 1004;
    if (outidx != 0)
        return 1003;
    switch (paramid) {
    case 0: v = st->out_acmod; break;
    case 1: v = st->out_lfe; break;
    case 2: v = st->drc_mode; break;
    case 3: v = st->stereo_downmix; break;
    case 4: v = 0; break;
    case 5: v = st->drc_high; break;
    case 6: v = st->drc_low; break;
    case 7: v = st->pcm_scale; break;
    default: return 1003;
    }
    if (*p_size < 4)
        return 1025;
    *(int *)p_value = v;
    *p_size = 4;
    return 0;
}

int ddpi_udc_getprocessparam(void *p_udchdl, int paramid, void *p_value, size_t *p_size)
{
    struct dec_state *st = dec_get(p_udchdl);
    if (!st || !p_value || !p_size)
        return 1004;
    if (*p_size < 4)
        return 1025;
    switch (paramid) {
    case 0: *(int *)p_value = st->processparam0; break;
    case 2: *(int *)p_value = st->ec_enable; break;
    case 3: *(int *)p_value = (int)st->ec_max_repeats; break;
    case 7: *(int *)p_value = st->processparam7; break;
    default: return 1003;
    }
    *p_size = 4;
    return 0;
}

int ddpi_udc_getframe_mdat(void *p_udchdl, int a1, int a2, void *p_mdat)
{
    (void)p_udchdl; (void)a1; (void)a2; (void)p_mdat;
    return 1003;
}
int ddpi_udc_gettimeslice_mdat(void *p_udchdl, int a1, void *p_mdat)
{
    (void)p_udchdl; (void)a1; (void)p_mdat;
    return 1003;
}
int ddpi_udc_opendebug(const ddpi_udc_query_ip *p_inparams, void *p_outputbuffer, void *p_udchdl)
{
    (void)p_inparams; (void)p_outputbuffer; (void)p_udchdl;
    return 1002;
}
int ddpi_udc_set_license(void *p_udchdl, const void *p_license, int a2, int a3)
{
    (void)p_udchdl; (void)p_license; (void)a2; (void)a3;
    return 1003;
}
