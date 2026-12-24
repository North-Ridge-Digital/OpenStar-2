/*
 * pcr_test - offline exercise of the PCR -> VCXO clock-recovery loop.
 * Reconstruction of /twc/pcr_test.arm (Cirrus i2Jr card, DM8148).
 *
 * usage: pcr_test [iterations]     (no argument: runs forever)
 *
 * The card's 27 MHz video clock is a VCXO steered by a PWM duty cycle
 * (/sys/devices/platform/ti81xx_pwm.0/duty_cyc, 0..0x4000). The host sends PCR messages
 * (TsiiBusDriver PCR_OPCODE 0x11: UINT32 timer_val @24 = the host's sample of the card's
 * VCXO-clocked timer counter 0x4804203C, UINT64 pcr @32 = 27 MHz stream clock). The loop
 * (pcr_update, 0x8B48) compares the advance of the PCR with the advance of timer_val and moves
 * the duty cycle so that both run at the same rate.
 * This test fabricates the messages: every 33 ms it advances a fake PCR by 27.001 MHz worth of
 * ticks of the 20 MHz timer at 0x48044000 (i.e. a stream 37 ppm fast) and sets timer_val to the
 * VCXO-clocked counter at 0x48042000 plus up to 50000 ticks of random jitter.
 * INFERRED: dispatcher.arm's twc_main::handle_pcr uses the same pcr_* code; this file keeps the
 * C-style "interface struct of function pointers" shape of the original.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>

#define PWM_DUTY_FILE   "/sys/devices/platform/ti81xx_pwm.0/duty_cyc"
#define PCR_WRAP        0x25800000000ULL    /* 2^33 * 300: 27 MHz PCR wraps at 33-bit base * 300 */
#define DRIFT_SLOTS     64

/* Message as seen by the loop: TsiiMsgHeader (24 bytes) + PCR_OPCODE payload (malloc(0x28)). */
struct pcr_msg {
    uint8_t  header[24];
    uint32_t timer_val;         /* +0x18 VCXO-clocked counter sampled when the PCR was taken */
    uint32_t pad;
    uint64_t pcr;               /* +0x20 */
};

/* Loop state, malloc(0x258). Offsets from pcr_update/pcr_create. Names INFERRED. */
struct pcr_state {
    uint64_t prev_pcr;          /* +0x000 */
    uint64_t local_clock;       /* +0x008 sum of timer_val deltas since sync */
    uint64_t stream_clock;      /* +0x010 sum of PCR deltas since sync */
    uint32_t prev_timer_val;    /* +0x018 */
    uint32_t prev_counter;      /* +0x01C sysfs counter at the previous message (written only) */
    uint32_t last_adjust;       /* +0x020 sysfs counter at the last duty change */
    uint32_t adjust_interval;   /* +0x024 counter ticks between duty changes */
    uint32_t max_duty;          /* +0x028 0x4000 (set, never read) */
    uint32_t duty;              /* +0x02C current PWM duty */
    int32_t  last_step;         /* +0x030 */
    uint32_t pad34;
    int64_t  prev_avg;          /* +0x038 averaged drift at the last adjustment */
    int64_t  drift[DRIFT_SLOTS];/* +0x040 stream_clock - local_clock history */
    int32_t  window;            /* +0x240 history length used (4..64) */
    int32_t  divisor;           /* +0x244 = window */
    int32_t  synced;            /* +0x248 */
    int32_t  resets;            /* +0x24C */
    uint32_t count;             /* +0x250 messages since sync */
    int32_t  owns_handle;       /* +0x254 */
};

struct pcr_iface {
    void (*update)(struct pcr_iface *self, struct pcr_msg *msg);   /* +0 */
    uint64_t (*get)(struct pcr_iface *self);                       /* +4 */
    struct pcr_state *priv;                                        /* +8 */
};

static int timer_id;                        /* 0x11A94 */
static void *timer_map;                     /* 0x11A98 */
static volatile uint32_t *vcxo_tcrr;        /* 0x11A9C "Timer3" 0x4804203C */
static volatile uint32_t *ref_tcrr;         /* 0x11AA0 "Timer4" 0x4804403C */

/* @0x8848 */
static uint64_t pcr_get(struct pcr_iface *self)
{
    return self->priv->prev_pcr;
}

/* @0x8854 */
void pcr_timer_release(void)
{
    FILE *fp;

    fp = fopen("/sys/kernel/dmtimer/id", "w");
    if (fp != NULL) {
        fprintf(fp, "%d", timer_id);
        fclose(fp);
    }
    fp = fopen("/sys/kernel/dmtimer/release", "w");
    if (fp != NULL) {
        fprintf(fp, "%d", 0);
        fclose(fp);
    }
}

/* @0x88C4 */
static uint32_t pcr_read_counter(void)
{
    char path[50];
    FILE *fp;
    uint32_t value;             /* defect: returned uninitialised when the file cannot be opened */

    sprintf(path, "/sys/kernel/dmtimer.%d/counter%d", timer_id, timer_id);
    fp = fopen(path, "r");
    if (fp != NULL) {
        fscanf(fp, "%u", &value);
        fclose(fp);
    }
    return value;
}

/* @0x892C */
int pcr_timer_setup(void)
{
    FILE *fp;
    char path[50];
    int hz;

    fp = fopen("/sys/kernel/dmtimer/request", "w");
    if (fp == NULL)
        return -1;
    fprintf(fp, "%d", 0);
    fclose(fp);
    fp = fopen("/sys/kernel/dmtimer/id", "r");
    if (fp == NULL)
        return -1;
    fscanf(fp, "%d", &timer_id);
    fclose(fp);
    sprintf(path, "/sys/kernel/dmtimer.%d/clksrc%d", timer_id, timer_id);
    fp = fopen(path, "w");
    if (fp == NULL)
        return -1;
    fprintf(fp, "%d", 0);
    fclose(fp);
    fp = fopen(path, "r");
    if (fp == NULL)
        return -1;
    fscanf(fp, "%d", &hz);
    printf("Set the clock to %uHz\n", hz);
    fclose(fp);
    return 0;
}

/* @0x8B48 */
static void pcr_update(struct pcr_iface *self, struct pcr_msg *msg)
{
    uint32_t now = pcr_read_counter();
    uint32_t timer_val = msg->timer_val;
    uint64_t pcr = msg->pcr;
    uint32_t since_adjust = now - self->priv->last_adjust;
    uint64_t d_timer = (uint32_t)(timer_val - self->priv->prev_timer_val);
    uint64_t d_pcr;

    if (self->priv->prev_pcr > pcr)
        d_pcr = pcr + PCR_WRAP - self->priv->prev_pcr;
    else
        d_pcr = pcr - self->priv->prev_pcr;

    if (!self->priv->synced) {
        self->priv->local_clock = 0;
        self->priv->stream_clock = 0;
        self->priv->synced = 1;
        self->priv->count = 0;
        self->priv->last_step = 0;
        for (int i = 0; i < DRIFT_SLOTS; i++)
            self->priv->drift[i] = 0;
        self->priv->duty = 0x20B0;          /* 8368: start just above centre */
        FILE *fp = fopen(PWM_DUTY_FILE, "w");
        if (fp != NULL) {
            fprintf(fp, "%u", self->priv->duty);
            fclose(fp);
        }
        self->priv->last_adjust = pcr_read_counter();
        self->priv->prev_avg = 0;
        printf("PCRs synced at %llu\n", pcr);
    } else {
        uint32_t count = self->priv->count;
        if (count < 1000) {
            self->priv->divisor = 4;  self->priv->window = 4;
        } else if (count <= 2999) {
            self->priv->divisor = 8;  self->priv->window = 8;
        } else if (count < 8000) {
            self->priv->divisor = 16; self->priv->window = 16;
        } else if (count <= 13999) {
            self->priv->divisor = 32; self->priv->window = 32;
        } else {
            self->priv->divisor = 64; self->priv->window = 64;
        }
        self->priv->adjust_interval = 660000 * self->priv->window + 33000000;

        if (d_pcr > 0x3DCC50) {             /* > 150 ms of 27 MHz between messages */
            printf("PCR shifting detected: delta = %f s. Reset PCR. \n", (double)d_pcr / 27000000.0);
            printf("localPCR = %llu, prevPCR = %lld, curPCR = %lld\n",
                   self->priv->local_clock, self->priv->prev_pcr, pcr);
            d_pcr = d_timer;
        } else if (d_timer > 0x182478) {    /* 1582200 ticks */
            printf("Huge instant jitter detected. deltaATS=%u\n", (uint32_t)d_timer);
            d_timer = (uint32_t)d_pcr;
        }

        int window = self->priv->window;
        self->priv->local_clock += d_timer;
        self->priv->stream_clock += d_pcr;
        self->priv->drift[(window - 1) & self->priv->count] =
            self->priv->stream_clock - self->priv->local_clock;

        int64_t avg;
        if (window > 0) {
            int64_t sum = 0;
            for (int i = 0; i < window; i++)
                sum += self->priv->drift[i];
            avg = sum / self->priv->divisor;
            if (window == 64) {
                int64_t delta = avg - self->priv->prev_avg;
                if (delta > 10800 || delta < -10800) {
                    printf("Frequency shifting detected, drift delta=%lld Reset forced\n", delta);
                    self->priv->synced = 0;
                    self->priv->resets++;
                }
            }
        } else {
            avg = 0;
        }

        if (since_adjust > self->priv->adjust_interval) {
            int duty = self->priv->duty;
            int64_t prev = self->priv->prev_avg;
            int step;

            if (prev > 0) {
                if (avg - prev >= 0) {
                    step = avg / self->priv->window;
                    if (step == 0)
                        step = 1;
                } else {
                    step = (avg - prev / 2) * 2 / self->priv->window;
                }
            } else if (prev == 0) {
                step = avg / self->priv->window;
                if (avg >= 0) {
                    if (step == 0)
                        step = 1;
                } else {
                    if (step == 0)
                        step = -1;
                }
            } else {
                if (avg - prev <= 0) {
                    step = avg / self->priv->window;
                    if (step == 0)
                        step = -1;
                } else {
                    step = (avg - prev / 2) * 2 / self->priv->window;
                }
            }

            int new_duty = step + duty;
            if (new_duty > 0x4000) {
                if (self->priv->window == 64) {
                    puts("Stream clock is too slow! Reset forced.");
                    self->priv->synced = 0;
                    self->priv->resets++;
                }
                new_duty = 0x4000;
            } else if (new_duty < 0) {
                if (self->priv->window == 64) {
                    puts("Stream clock is too fast! Reset forced.");
                    self->priv->resets++;
                    self->priv->synced = 0;
                }
                new_duty = 0;
            }
            if ((uint32_t)new_duty != self->priv->duty) {
                FILE *fp = fopen(PWM_DUTY_FILE, "w");
                if (fp != NULL) {
                    fprintf(fp, "%u", new_duty);
                    fclose(fp);
                }
            }
            self->priv->duty = new_duty;
            self->priv->last_step = step;
            self->priv->last_adjust = pcr_read_counter();
            self->priv->prev_avg = avg;
        }
    }
    self->priv->prev_pcr = pcr;
    self->priv->prev_counter = now;
    self->priv->prev_timer_val = timer_val;
    self->priv->count++;
}

/* @0x8A5C */
struct pcr_iface *pcr_create(struct pcr_iface *iface)
{
    struct pcr_iface *self;

    if (pcr_timer_setup() != 0)
        return NULL;
    if (iface != NULL) {
        self = iface;
    } else {
        self = (struct pcr_iface *)malloc(sizeof(*self));
        if (self == NULL)
            return NULL;
    }
    self->update = NULL;
    self->get = NULL;
    self->priv = NULL;
    self->priv = (struct pcr_state *)malloc(sizeof(struct pcr_state));
    if (self->priv == NULL) {
        if (iface == NULL)
            free(self);
        return NULL;
    }
    memset(self->priv, 0, sizeof(struct pcr_state));
    self->priv->owns_handle = (iface == NULL);
    self->priv->max_duty = 0x4000;
    self->priv->duty = 8368;
    self->priv->adjust_interval = 52240000;
    self->priv->divisor = 64;
    self->priv->last_step = 0;
    self->update = pcr_update;
    self->get = pcr_get;
    self->priv->window = 64;
    return self;
}

/* @0x8A30 */
static void pcr_destroy(struct pcr_iface *self)
{
    /* defects: frees priv only when the handle was malloc'd here but frees the handle
       unconditionally; dereferences self without a NULL check (main calls pcr_destroy(NULL)
       when pcr_create fails -> SIGSEGV) */
    if (self->priv->owns_handle)
        free(self->priv);
    free(self);
    pcr_timer_release();
}

/* @0x91A0 */
int main(int argc, char **argv)
{
    struct pcr_msg *msg;
    struct pcr_iface *pcr;
    int fd;
    size_t page;
    char *p;
    FILE *fp;
    char path[50];
    unsigned int hz;
    int id;

    msg = (struct pcr_msg *)malloc(sizeof(*msg));
    if (msg == NULL)
        return -1;
    msg->pcr = 0;
    msg->timer_val = 0;
    pcr = pcr_create(NULL);
    if (pcr == NULL) {
        puts("Could not create PCR interface");
        pcr_destroy(NULL);
        return -1;
    }
    fd = open("/dev/mem", O_RDONLY | O_SYNC);
    if (fd == -1) {
        puts("Open /dev/mem failed.");
        ref_tcrr = NULL;
        timer_map = NULL;
        vcxo_tcrr = NULL;
    } else {
        page = getpagesize();
        p = (char *)mmap(NULL, page, PROT_READ, MAP_SHARED, fd, 0x48042000);
        timer_map = p;
        if (p == (char *)MAP_FAILED) {
            puts("Map failed.");
            ref_tcrr = NULL;
            vcxo_tcrr = NULL;
        } else {
            vcxo_tcrr = (volatile uint32_t *)(p + 0x3C);
            printf("Timer3 is mapped at %p.\n", p + 0x3C);
        }
        p = (char *)mmap(NULL, page, PROT_READ, MAP_SHARED, fd, 0x48044000);
        timer_map = p;
        if (p == (char *)MAP_FAILED) {
            puts("Map failed.");
            ref_tcrr = NULL;
            vcxo_tcrr = NULL;
        } else {
            ref_tcrr = (volatile uint32_t *)(p + 0x3C);
            printf("Timer4 is mapped at %p.\n", p + 0x3C);
        }
        usleep(10000);
    }
    fp = fopen("/sys/kernel/dmtimer/id", "r");
    if (fp != NULL) {
        fscanf(fp, "%d", &id);
        printf("Timer%d is setup as the reference.\n", id);
        fclose(fp);
    }
    sprintf(path, "/sys/kernel/dmtimer.%d/clksrc%d", id, id);
    fp = fopen(path, "r");
    if (fp != NULL) {
        fscanf(fp, "%u", &hz);
        fclose(fp);
    }
    if (hz != 20000000)
        printf("Timer%d is running at %uHz.\n", id, hz);

    uint32_t prev_ref = 0;
    int iteration = 1;
    int done;
    uint64_t fake_pcr = 0;
    do {
        usleep(33000);                                  /* one NTSC frame */
        uint32_t ref = *ref_tcrr;
        uint32_t vcxo = *vcxo_tcrr;
        sprintf(path, "/sys/kernel/dmtimer.%d/counter%d", id, id);
        fp = fopen(path, "r");
        done = iteration++ - 1;
        if (fp != NULL)
            fclose(fp);                                 /* opened and closed, never read */
        fake_pcr += 27001000ULL * (uint32_t)(ref - prev_ref) / 20000000;
        prev_ref = ref;
        if (fake_pcr > PCR_WRAP)
            fake_pcr = 0;
        msg->pcr = fake_pcr;
        msg->timer_val = rand() % 50000 + vcxo;
        pcr->update(pcr, msg);
    } while (argc < 2 || strtol(argv[1], NULL, 10) > done);
    pcr_destroy(pcr);
    return 0;
}
