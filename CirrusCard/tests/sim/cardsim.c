/*
 * cardsim.c -- LD_PRELOAD shim that lets dispatcher.arm (original or rebuilt) run under
 * qemu-arm-static on a PC, with a simulated host PC and simulated card hardware, so the two
 * binaries can be compared on identical, deterministic input.
 *
 * Simulated:
 *   /dev/mem      0xA0400000 message area (+ a "host" thread playing TSII_BUS.sys: handshake,
 *                 TEST, PCR and FRAME messages, reads DMA_RELEASE / STATS),
 *                 0x48105000 CC registers, 0x48032000 GPIO0 (plain memory pages)
 *   /dev/twc_dma  0x5FC0000 card buffer; START_XFER copies from simulated host memory
 *   /dev/video3   V4L2 output with 10 buffers; DQBUF paces at 29.97 Hz
 *   ALSA          snd_pcm_* (plughw:0,0 / plughw:1,0) accept everything
 *   sysfs         dmtimer request/id/clksrc, ti81xx_pwm duty_cyc (fopencookie: logs every
 *                 value that reaches the "file"; the simulated VCXO follows it)
 *   /proc/twc_dma fixed text
 *
 * Deterministic log ($SIM_LOG): every duty-cycle value written (D), every DMA_RELEASE (R),
 * every displayed frame id with the CC register / GPIO state at that moment (V), CRC of every
 * ALSA block (A/S), stats keys seen (K, at the end). Timing-dependent events (underruns,
 * stats values) are not logged. The simulated VCXO is closed-loop: the card timer runs at
 * 27 MHz * (1 + (duty - SIM_CENTER) * 12e-9), so the PCR servo has something to correct.
 *
 * Environment: SIM_LOG (default /tmp/cardsim.log), SIM_PCRS (default 4000).
 * Build: see tests/sim/Makefile (Sourcery 2009q1 gcc, -shared -fPIC).
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include <linux/videodev2.h>
#include "tsii_msg_structures.h"

#define MSGQ_PHYS      0xA0400000UL
#define CC_PHYS        0x48105000UL
#define GPIO0_PHYS     0x48032000UL
#define CARD_BUF_SIZE  0x05FC0000UL
#define HOST_BUS_BASE  0x80000000ULL
#define HOST_FRAMES    8
#define HOST_STRIDE    0xC0000
#define PCR_INTERVAL   1080000ULL          /* 40 ms of 27 MHz */
#define PCR_WRAP       0x25800000000ULL
#define SIM_CENTER     9000                /* duty value at which the simulated VCXO is exact */
#define NBUF           10
#define FRAME_TAG      0xF0000000u

enum { FD_NONE, FD_MEM, FD_DMA, FD_VIDEO };
static int fdtype[1024];
static FILE *logf;
static pthread_mutex_t loglock = PTHREAD_MUTEX_INITIALIZER;
static volatile TsiiMsgq *msgq;
static uint8_t *card_buf, *host_mem;
static volatile uint32_t *cc_page, *gpio_page;
static void *vbuf[NBUF];
static int vq[64], vq_head, vq_tail;
static volatile int duty = -1;
static pthread_t host_thread;
static int host_started;

static void logline(const char *fmt, ...)
{
    va_list ap;
    pthread_mutex_lock(&loglock);
    if (!logf) {
        const char *p = getenv("SIM_LOG");
        logf = fopen(p ? p : "/tmp/cardsim.log", "w");
    }
    va_start(ap, fmt);
    vfprintf(logf, fmt, ap);
    va_end(ap);
    fflush(logf);
    pthread_mutex_unlock(&loglock);
}

static uint32_t crc32(uint32_t crc, const uint8_t *p, size_t n)
{
    crc = ~crc;
    while (n--) {
        crc ^= *p++;
        for (int k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xEDB88320u & -(crc & 1));
    }
    return ~crc;
}

/* ---------------------------------------------------------------- simulated host PC */

static void ring_send(void *m)
{
    TsiiMsgHeader *msg = m;
    volatile TsiiMsgqAdmin *q = &msgq->queues[MSGQ_FROM_PC];
    uint8_t *base = (uint8_t *)msgq;
    uint32_t wr = q->next_wr;
    if (wr + msg->msgSize >= q->end - sizeof(TsiiMsgHeader)) {
        TsiiMsgHeader filler;
        memset(&filler, 0, sizeof(filler));
        filler.signature = MSG_SIGNATURE;
        filler.msgSize = q->end - wr;
        filler.opcode = ROLLOVER_OPCODE;
        memcpy(base + wr, &filler, sizeof(filler));
        wr = q->start;
    }
    memcpy(base + wr, msg, msg->msgSize);
    __sync_synchronize();
    q->next_wr = wr + msg->msgSize;
}

static int host_free[HOST_FRAMES];
static char keys_seen[64][64];
static int nkeys;

static void ring_drain(void)
{
    volatile TsiiMsgqAdmin *q = &msgq->queues[MSGQ_TO_PC];
    uint8_t *base = (uint8_t *)msgq;
    uint32_t rd = q->next_rd;
    while (rd != q->next_wr) {
        TsiiMsgHeader *msg = (TsiiMsgHeader *)(base + rd);
        if (msg->opcode == ROLLOVER_OPCODE) {
            rd = q->start;
            continue;
        }
        if (msg->opcode == DMA_RELEASE_OPCODE) {
            int i = ((TsiiFrameMsg *)msg)->hostIndex;
            logline("R %d\n", i);
            if (i < HOST_FRAMES)
                host_free[i] = 1;
        } else if (msg->opcode == STATS_OPCODE) {
            TsiiKeyValueParams *kv = (TsiiKeyValueParams *)msg;
            int j;
            for (j = 0; j < nkeys; j++)
                if (!strcmp(keys_seen[j], (char *)kv->key))
                    break;
            if (j == nkeys && nkeys < 64)
                snprintf(keys_seen[nkeys++], 64, "%s", (char *)kv->key);
        } else {
            logline("? opcode %d size %d\n", msg->opcode, msg->msgSize);
        }
        rd += msg->msgSize;
        q->next_rd = rd;
    }
}

/* wait until the card has handled everything (its recv() publishes next_rd) */
static void wait_consumed(void)
{
    volatile TsiiMsgqAdmin *q = &msgq->queues[MSGQ_FROM_PC];
    while (q->next_rd != q->next_wr) {
        ring_drain();
        usleep(1000);
    }
    ring_drain();
}

static void send_frame(unsigned k)
{
    int i;
    for (i = 0; i < HOST_FRAMES && !host_free[(k + i) % HOST_FRAMES]; i++)
        ;
    if (i == HOST_FRAMES) {
        logline("host: no free frame for %u\n", k);
        return;
    }
    i = (k + i) % HOST_FRAMES;
    host_free[i] = 0;
    TsiiFrame *f = (TsiiFrame *)(host_mem + (size_t)i * HOST_STRIDE);
    memset(&f->header, 0, sizeof(f->header));
    f->header.user.hostIndex = i;
    f->header.user.pts27 = 1000000000LL + (int64_t)k * 900900;
    f->header.user.cc.isValid = (k % 7) != 3;
    f->header.user.cc.ccData[0] = 0x80 | (k & 0x7F);
    f->header.user.cc.ccData[1] = 0x80 | ((k >> 7) & 0x7F);
    f->header.user.gpi.isValid = 1;
    f->header.user.gpi.gpiBits = (k / 10) & 1;
    unsigned n = (k % 5 == 1 || k % 5 == 3) ? 1601 : 1602;
    f->header.user.videoSize = VIDEO_FRAME_SIZE;
    f->header.user.audioSize = n;
    f->header.user.sapSize = n;
    *(uint32_t *)f->video = FRAME_TAG | k;
    int32_t *a = (int32_t *)f->audio, *s = (int32_t *)f->sap;
    for (unsigned j = 0; j < 2 * n; j++) {
        a[j] = (int32_t)((k * 4099u + j * 17u) << 16) | 0x1234;
        s[j] = (int32_t)((k * 811u + (j >> 1) * 5u + (j & 1) * 0x4000u) << 16);
    }
    TsiiFrameMsg m;
    memset(&m, 0, sizeof(m));
    m.header.signature = MSG_SIGNATURE;
    m.header.msgSize = sizeof(m);
    m.header.opcode = FRAME_OPCODE;
    m.header.dmaPtr = HOST_BUS_BASE + (uint64_t)i * HOST_STRIDE;
    m.header.dmaSize = sizeof(TsiiFrame);
    m.hostIndex = i;
    ring_send(&m);
}

static void *host_main(void *arg)
{
    (void)arg;
    const char *e = getenv("SIM_PCRS");
    unsigned npcr = e ? atoi(e) : 4000;
    for (int i = 0; i < HOST_FRAMES; i++)
        host_free[i] = 1;
    /* handshake (TsiiBusDriver D0 entry) */
    while (!(msgq->queues[MSGQ_FROM_PC].end != 0 && msgq->embedded_sync == 1))
        usleep(1000);
    msgq->pc_sync = 1;
    logline("H handshake from=[%#x,%#x) to=[%#x,%#x)\n", msgq->queues[0].start, msgq->queues[0].end,
            msgq->queues[1].start, msgq->queues[1].end);
    TsiiDriverInitMsg t;
    memset(&t, 0, sizeof(t));
    t.header.signature = MSG_SIGNATURE;
    t.header.msgSize = sizeof(t);
    t.header.opcode = TEST_OPCODE;
    t.currentTime = 1452020461;
    ring_send(&t);

    uint64_t stream = 0x1000000000ULL;       /* PCR */
    uint64_t local_num = 0;                  /* card timer * 1e9 */
    uint32_t seed = 12345;
    unsigned k = 0;
    for (unsigned n = 0; n < npcr; n++) {
        wait_consumed();
        int d = duty < 0 ? SIM_CENTER : duty;
        int64_t ppb = (int64_t)(d - SIM_CENTER) * 12;
        uint64_t step = PCR_INTERVAL;
        if (n == 3000)
            step = 30 * 27000000ULL;          /* 30 s gap: "delta_ats too large" path */
        local_num += step * (uint64_t)(1000000000LL + ppb);
        stream += step;
        seed = seed * 1103515245u + 12345u;
        int64_t jitter = (int64_t)((seed >> 16) % 1001) - 500;
        int64_t spike = (n >= 1500 && n < 1503) ? 200000 : 0;   /* outliers */
        int64_t jump = n >= 2500 ? 600000 : 0;                    /* offset too large */
        TsiiPcrMsg p;
        memset(&p, 0, sizeof(p));
        p.header.signature = MSG_SIGNATURE;
        p.header.msgSize = sizeof(p);
        p.header.opcode = PCR_OPCODE;
        p.timer_val = (uint32_t)(local_num / 1000000000ULL);
        p.pcr = (uint64_t)((int64_t)stream + jitter + spike + jump) % PCR_WRAP;
        ring_send(&p);
        if (n % 4 == 0)
            send_frame(k++);
    }
    wait_consumed();
    sleep(3);
    ring_drain();
    for (int j = 0; j < nkeys; j++)
        logline("K %s\n", keys_seen[j]);
    logline("H done pcrs=%u frames=%u\n", npcr, k);
    _exit(0);
    return 0;
}

/* ---------------------------------------------------------------- libc interposition */

static int (*real_open)(const char *, int, ...);
static void *(*real_mmap)(void *, size_t, int, int, int, off_t);
static int (*real_ioctl)(int, unsigned long, ...);
static FILE *(*real_fopen)(const char *, const char *);

static void resolve(void)
{
    if (!real_open) {
        real_open = dlsym(RTLD_NEXT, "open");
        real_mmap = dlsym(RTLD_NEXT, "mmap");
        real_ioctl = dlsym(RTLD_NEXT, "ioctl");
        real_fopen = dlsym(RTLD_NEXT, "fopen");
    }
}

int open(const char *path, int flags, ...)
{
    resolve();
    int type = !strcmp(path, "/dev/mem") ? FD_MEM : !strcmp(path, "/dev/twc_dma") ? FD_DMA
             : !strcmp(path, "/dev/video3") ? FD_VIDEO : FD_NONE;
    if (type != FD_NONE) {
        int fd = real_open("/dev/null", O_RDWR);
        if (fd >= 0 && fd < 1024)
            fdtype[fd] = type;
        return fd;
    }
    va_list ap;
    va_start(ap, flags);
    int mode = va_arg(ap, int);
    va_end(ap);
    return real_open(path, flags, mode);
}

void *mmap(void *addr, size_t len, int prot, int flags, int fd, off_t off)
{
    resolve();
    int type = (fd >= 0 && fd < 1024) ? fdtype[fd] : FD_NONE;
    if (type == FD_NONE)
        return real_mmap(addr, len, prot, flags, fd, off);
    void *p = real_mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED)
        return p;
    if (type == FD_MEM) {
        unsigned long phys = (unsigned long)off;
        if (phys == MSGQ_PHYS) {
            msgq = p;
            if (!host_started) {
                host_started = 1;
                host_mem = calloc(HOST_FRAMES, HOST_STRIDE);
                pthread_create(&host_thread, NULL, host_main, NULL);
            }
        } else if (phys == CC_PHYS) {
            cc_page = p;
        } else if (phys == GPIO0_PHYS) {
            gpio_page = p;
        } else {
            logline("? mmap /dev/mem %#lx\n", phys);
        }
    } else if (type == FD_DMA) {
        card_buf = p;
    } else if (type == FD_VIDEO) {
        vbuf[off / 0xA9000] = p;
    }
    return p;
}

static void log_display(int index)
{
    uint32_t tag = *(uint32_t *)vbuf[index];
    if ((tag & 0xFFF00000u) != FRAME_TAG)
        return;
    logline("V %u cc=%04x set=%08x clr=%08x\n", tag & 0xFFFFF, cc_page ? cc_page[(0xE00 + 0x128) / 4] : 0,
            gpio_page ? gpio_page[0x194 / 4] : 0, gpio_page ? gpio_page[0x190 / 4] : 0);
}

int ioctl(int fd, unsigned long req, ...)
{
    resolve();
    va_list ap;
    va_start(ap, req);
    void *arg = va_arg(ap, void *);
    va_end(ap);
    int type = (fd >= 0 && fd < 1024) ? fdtype[fd] : FD_NONE;
    if (type == FD_DMA) {
        if (req == 0x40105401) {
            struct { uint64_t src; uint32_t offset, size; } *x = arg;
            if (!card_buf || x->src < HOST_BUS_BASE || x->offset + x->size > CARD_BUF_SIZE) {
                errno = EINVAL;
                return -1;
            }
            memcpy(card_buf + x->offset, host_mem + (x->src - HOST_BUS_BASE), x->size);
            return 0;
        }
        if (req == 0x5402)
            return 0;
        errno = ENOTTY;
        return -1;
    }
    if (type == FD_VIDEO) {
        switch (req) {
        case VIDIOC_QUERYCAP: {
            struct v4l2_capability *c = arg;
            memset(c, 0, sizeof(*c));
            strcpy((char *)c->driver, "cardsim");
            c->capabilities = V4L2_CAP_VIDEO_OUTPUT | V4L2_CAP_STREAMING;
            return 0;
        }
        case VIDIOC_G_FMT: case VIDIOC_S_FMT: {
            struct v4l2_format *f = arg;
            f->fmt.pix.width = 720;
            f->fmt.pix.height = 480;
            f->fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
            f->fmt.pix.field = V4L2_FIELD_INTERLACED;
            f->fmt.pix.bytesperline = 1440;
            f->fmt.pix.sizeimage = 691200;
            f->fmt.pix.colorspace = V4L2_COLORSPACE_SMPTE170M;
            return 0;
        }
        case VIDIOC_REQBUFS:
            return 0;
        case VIDIOC_QUERYBUF: {
            struct v4l2_buffer *b = arg;
            b->length = 0xA9000;
            b->m.offset = b->index * 0xA9000;
            return 0;
        }
        case VIDIOC_QBUF: {
            struct v4l2_buffer *b = arg;
            if (vbuf[b->index])
                log_display(b->index);
            vq[vq_tail++ & 63] = b->index;
            return 0;
        }
        case VIDIOC_DQBUF: {
            struct v4l2_buffer *b = arg;
            usleep(33367);
            b->index = vq[vq_head++ & 63];
            return 0;
        }
        case VIDIOC_STREAMON:
            return 0;
        }
        errno = EINVAL;
        return -1;
    }
    return real_ioctl(fd, req, arg);
}

/* duty_cyc: every buffered value that reaches the "file" is logged and drives the VCXO */
static ssize_t duty_write(void *c, const char *buf, size_t n)
{
    (void)c;
    char tmp[32];
    size_t m = n < sizeof(tmp) - 1 ? n : sizeof(tmp) - 1;
    memcpy(tmp, buf, m);
    tmp[m] = 0;
    duty = atoi(tmp);
    logline("D %s\n", tmp);
    return n;
}
static int duty_seek(void *c, off64_t *pos, int whence)
{
    (void)c; (void)whence;
    *pos = 0;
    return 0;
}

static FILE *sim_fopen(const char *path, const char *mode)
{
    resolve();
    if (!strcmp(path, "/sys/devices/platform/ti81xx_pwm.0/duty_cyc")) {
        cookie_io_functions_t io = { NULL, duty_write, duty_seek, NULL };
        return fopencookie(NULL, mode, io);
    }
    if (!strcmp(path, "/sys/kernel/dmtimer/id"))
        return fmemopen((void *)"3\n", 2, "r");
    if (!strcmp(path, "/proc/twc_dma"))
        return fmemopen((void *)"passes=10, min=900, ave=950, max=1000 us\n", 41, "r");
    if (!strncmp(path, "/sys/kernel/dmtimer", 19))
        return real_fopen("/dev/null", mode);
    return real_fopen(path, mode);
}
FILE *fopen(const char *path, const char *mode) { return sim_fopen(path, mode); }
FILE *fopen64(const char *path, const char *mode) { return sim_fopen(path, mode); }

/* ---------------------------------------------------------------- ALSA */

struct pcm { int sap; int channels; unsigned blocks; };
int snd_pcm_open(void **pcm, const char *name, int stream, int mode)
{
    (void)stream; (void)mode;
    struct pcm *p = calloc(1, sizeof(*p));
    p->sap = !strcmp(name, "plughw:1,0");
    *pcm = p;
    return 0;
}
int snd_pcm_hw_params_malloc(void **p) { *p = calloc(1, 64); return 0; }
void snd_pcm_hw_params_free(void *p) { free(p); }
int snd_pcm_hw_params_any(void *pcm, void *p) { (void)pcm; (void)p; return 0; }
int snd_pcm_hw_params_set_access(void *pcm, void *p, int a) { (void)pcm; (void)p; (void)a; return 0; }
int snd_pcm_hw_params_set_format(void *pcm, void *p, int f) { (void)pcm; (void)p; (void)f; return 0; }
int snd_pcm_hw_params_set_channels(void *pcm, void *p, unsigned c) { (void)p; ((struct pcm *)pcm)->channels = c; return 0; }
int snd_pcm_hw_params_set_rate_near(void *pcm, void *p, unsigned *r, int *d) { (void)pcm; (void)p; (void)r; (void)d; return 0; }
int snd_pcm_hw_params_set_buffer_size_near(void *pcm, void *p, unsigned long *v) { (void)pcm; (void)p; (void)v; return 0; }
int snd_pcm_hw_params_get_buffer_size(void *p, unsigned long *v) { (void)p; *v = 0x4000; return 0; }
int snd_pcm_hw_params_set_period_size_near(void *pcm, void *p, unsigned long *v, int *d) { (void)pcm; (void)p; (void)v; (void)d; return 0; }
int snd_pcm_hw_params_get_period_size(void *p, unsigned long *v, int *d) { (void)p; *v = 1024; if (d) *d = 0; return 0; }
int snd_pcm_hw_params(void *pcm, void *p) { (void)pcm; (void)p; return 0; }
int snd_pcm_sw_params_malloc(void **p) { *p = calloc(1, 64); return 0; }
int snd_pcm_sw_params_current(void *pcm, void *p) { (void)pcm; (void)p; return 0; }
int snd_pcm_sw_params_set_start_threshold(void *pcm, void *p, unsigned long v) { (void)pcm; (void)p; (void)v; return 0; }
int snd_pcm_sw_params(void *pcm, void *p) { (void)pcm; (void)p; return 0; }
int snd_pcm_prepare(void *pcm) { (void)pcm; return 0; }
int snd_pcm_recover(void *pcm, int err, int silent) { (void)pcm; (void)err; (void)silent; return 0; }
long snd_pcm_avail_update(void *pcm) { (void)pcm; return 0x4000; }
const char *snd_strerror(int e) { (void)e; return "simulated error"; }
long snd_pcm_writei(void *pcm, const void *buf, unsigned long n)
{
    struct pcm *p = pcm;
    uint32_t c = crc32(0, buf, n * p->channels * 2);
    logline("%c %u %lu %08x\n", p->sap ? 'S' : 'A', p->blocks++, n, c);
    return n;
}
