/*
 * TWCEncServer.c - encoder card (MISTRAL): run the four DM6467s of the encode pipeline and,
 * optionally, take the transport stream they produce and send it to a file or UDP.
 *
 * Reconstructed from /twc/davinci/TWCEncServer of the encoder image (gcc 4.2.2 -O2, compiled
 * as C++: _Z9_IOThreadPv & co.; symtab, no DWARF). This file is the server part,
 * 0x100017b0-0x10003bbc; TWCHostDM6467.c (../TWCHost_enc) and the common library
 * (../common_enc) are linked after it. Names of functions and statics from the symtab;
 * mainModules_s is the tag the mangled names carry; field and local names INFERRED unless
 * they come from a trace string (streamFlag, stalled, latePkts, fthCopyNs, ...).
 *
 * usage: TWCEncServer cfgFile [tsOut]          (run: ./TWCEncServer TWCMPEG2Enc.cfg ${UDP_OUT})
 *   cfgFile  lines "TWC<n><KEY>=<value>", n = 0..3, KEY = ID, GPPAPP, DSPAPP, ARG1, ARG2;
 *            '#' starts a comment. ID is the DaVinci number (-1 or absent = not used); the
 *            four strings are stored (32 bytes) but nothing uses them: the DaVinci-side
 *            programs are already running when TWCEncServer attaches (it waits for the ring
 *            magic they publish) and only receive StartApp/StartProc/SetOutput/StopApp.
 *   tsOut    "udp:<addr>:<port>" or a file name: the TS of DaVinci 0 is fetched from its
 *            TSFifo and written there, PCR-paced. Without tsOut the DaVinci is told
 *            (SetOutput.toHost = 0) not to send TS to the host.
 *
 * Start-up: /dev/mem, FPGA registers at physical 0xFE000000 (0x80 bytes: +0x10 bit 0 video
 * lock, +0x20/+0x24 low/high 16 bits of a 90 kHz counter); parse cfgFile; trace console
 * on TCP 5678 (module "main": dump, reset, trcpcr, copyopt); TWCHostDM6467Create for every
 * configured DaVinci (waits forever for each); the IO thread (SCHED_FIFO 70) for tsOut.
 *
 * Main loop (busy, no sleep), per pass:
 *   - SIGHUP (hup_handler) asks for a "dump" + stats reset;
 *   - the FPGA video-lock bit is copied (le32) into every DaVinci's shared vidLock word;
 *   - per DaVinci: StartApp once; when all configured DaVincis have sent AppReady:
 *     StartProc to each, then SetOutput (TS mux parameters from TSTORM_ENC_*) to DaVinci 0
 *     and 1 only; status messages: AppOK, AppReady, AppAllocFifo (TWCHostDM6467AllocFifo
 *     + AckAlloc), AppErr (marks the DaVinci inactive and asks every DaVinci to stop);
 *   - a stop request (SIGINT handler, AppErr) sends StopApp; DaVinci 0 first stops the IO
 *     thread. The loop ends when a pass sees no active DaVinci after a stop;
 *   - then vidLock = 0 and TWCHostDM6467Destroy for each (waits for ring->ipc == 0).
 *
 * TS path (tsOut): _FIFOThread gets 8 x 96896-byte bundles from DaVinci 0's TSFifo
 * (header 128 bytes: discontinuity, packet count, target delay; then 504 packets of
 * 4-byte ATS + 188 bytes), repacks them as 1316-byte datagrams (7 packets) into _tsbuffer
 * and hands them to _IOThread with two semaphores. _IOThread sends each group of 7 when
 * the FPGA's 27 MHz clock (90 kHz counter x 300) reaches ATS + target delay
 * (nanosleep up to 1 s; more than 0.5 s late: dropped, "latePkts"). On UDP an empty queue
 * ("Input buffer underflow") or a discontinuity flag in a bundle restarts the rate meter.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <signal.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <asm/byteorder.h>

#include "TWCTrace.h"
#include "../TWCHost_enc/TWCHostDM6467.h"

#define NUM_DAVINCI      4
#define TS_PKT_LEN       188
#define TS_PKTS_PER_UDP  7                                  /* 1316-byte datagrams */
#define TS_UDP_LEN       (TS_PKTS_PER_UDP * TS_PKT_LEN)
#define TS_BUNDLES       8                                  /* TSFifo elements */
#define TS_BUNDLE_PKTS   504
#define TS_BUNDLE_BYTES  (TS_BUNDLE_PKTS / TS_PKTS_PER_UDP * TS_UDP_LEN)   /* 94752 */

#define FPGA_PHYS        0xFE000000     /* mmap offset of /dev/mem */
#define FPGA_MAP_LEN     0x80

/* module trace mask bits: TWCTraceStd_Error/Warn; 0x10 (rate) INFERRED name */
#define MAIN_TRACE_RATE  0x10
#define MTRACE(bit, ...) \
    do { if (m.trace->mask & (bit)) TWCTracePrintf(m.trace, __VA_ARGS__); } while (0)

/* the FPGA's 90 kHz counter in 27 MHz units; low half read first (0x10002718) */
#define FPGA_PCR27(f)    (300 * ((unsigned int)(f)[16] | ((unsigned int)(f)[18] << 16)))

/* one TS packet of a TSFifo bundle (INFERRED type) */
struct TWCTsPkt_s {
    unsigned int ats_le32;              /* arrival time stamp, 27 MHz */
    unsigned char data[TS_PKT_LEN];
};
typedef struct TWCTsPkt_s TWCTsPkt_t;

/* one TSFifo element, 96896 bytes (INFERRED type; offsets from _IOThread/_FIFOThread) */
struct TWCTsBundle_s {
    unsigned int hdr0_le32;             /* 0x00 not read by the host */
    unsigned int discont_le32;          /* 0x04 != 0: "Rebuffer triggered by discontinuity" */
    unsigned int numPkts_le32;          /* 0x08 packets in the bundle (multiple of 7) */
    int tgtDelay_le32;                  /* 0x0c 27 MHz delay to add to every ATS */
    unsigned char pad[112];
    TWCTsPkt_t pkt[TS_BUNDLE_PKTS];     /* 0x80 */
};
typedef struct TWCTsBundle_s TWCTsBundle_t;

/* the whole program state, one global "m" of 0x530 bytes (field names INFERRED) */
struct mainModules_s {
    TWCHostDM6467_t dm6467[NUM_DAVINCI];            /* 0x000 */
    TWCHostDM6467Settings_t settings[NUM_DAVINCI];  /* 0x2a0 */
    TWCModuleTrace_t *trace;                        /* 0x4d0 */
    int stop[NUM_DAVINCI];                          /* 0x4d4 stop requested (handler, AppErr) */
    int active[NUM_DAVINCI];                        /* 0x4e4 connected and no AppErr */
    int streamFlag;                                 /* 0x4f4 IO thread runs while != 0 */
    volatile unsigned short *fpga;                  /* 0x4f8 */
    int trcPcr;                                     /* 0x4fc packets left to trace (trcpcr) */
    int lastPcr;                                    /* 0x500 */
    int pcrMaxChg;                                  /* 0x504 */
    int stalled;                                    /* 0x508 */
    int latePkts;                                   /* 0x50c */
    int tgtDelay;                                   /* 0x510 */
    int measDelay;                                  /* 0x514 */
    int lastUnderflowMsg;                           /* 0x518 tv_sec */
    int lastSendErr;                                /* 0x51c tv_sec */
    int fthCopyNs;                                  /* 0x520 */
    unsigned int fthTrips;                          /* 0x524 */
    int copyOpt;                                    /* 0x528 */
    unsigned int bufAddr;                           /* 0x52c */
};
typedef struct mainModules_s mainModules_t;

/* argument of _IOThread and _FIFOThread (INFERRED type, the decoder's IOSettings_t) */
struct IOSettings_s {
    const char *tsOut;
    mainModules_t *m;
};
typedef struct IOSettings_s IOSettings_t;

/* statistics (dump/reset); times in ns although the helper is called tdiff_us */
static int dump_output;                                 /* 0x10050668 */
static int reset;                                       /* 0x1005066c */
static unsigned long long send_count;                   /* 0x10050670 */
static unsigned long long time_min = 0xFFFFFFFFu;       /* 0x10050120 */
static unsigned long long time_max;                     /* 0x10050678 */
static unsigned long long time_sum;                     /* 0x10050680 */
static unsigned long long get_pass;                     /* 0x10050688 */
static unsigned long long get_time_min = 0xFFFFFFFFu;   /* 0x10050128 */
static unsigned long long get_time_max;                 /* 0x10050690 */
static unsigned long long get_time_sum;                 /* 0x10050698 */
static unsigned long long send_time_max;                /* 0x100506a0 */
static unsigned int stall_count;                        /* 0x100506a8 */

mainModules_t m;                                        /* 0x100506ac */

static int _killFifo;                                   /* 0x10050be4 */
static TWCFifoElement_t _element[TS_BUNDLES];           /* 0x10050be8 */
static unsigned char _tsbuffer[TS_BUNDLES][TS_BUNDLE_BYTES];   /* 0x10050c48 */
static sem_t _getSem;                                   /* 0x10109d48 bundles ready */
static sem_t _freeSem;                                  /* 0x10109d58 bundles sent */

/* 0x100017b0: SIGHUP - dump and reset the statistics at the next main-loop pass */
void hup_handler(int sig)
{
    reset = 1;
    dump_output = 1;
}

/* 0x100017c8: console "reset" */
static void _MainReset(mainModules_t *p, const char *arg)
{
    send_count = 0;
    reset = 0;
    time_min = 0xFFFFFFFFu;
    time_max = 0;
    time_sum = 0;
    get_pass = 0;
    get_time_min = 0xFFFFFFFFu;
    get_time_max = 0;
    get_time_sum = 0;
    send_time_max = 0;
    stall_count = 0;
}

/* 0x10001840: b - a in ns (despite the name) */
static long long tdiff_us(const struct timespec *a, const struct timespec *b)
{
    if (a->tv_sec == b->tv_sec)
        return a->tv_nsec - b->tv_nsec;
    return (a->tv_sec - b->tv_sec) * 1000000000LL + (a->tv_nsec - b->tv_nsec);
}

/* 0x100018c8: SIGINT - ask every DaVinci to stop */
void handler(int sig)
{
    MTRACE(TWCTraceStd_Error, "Shutdown requested\n");
    memset(m.stop, 1, sizeof(m.stop));
}

/* 0x10001920: console "dump [level]" (level 0 = nothing) */
static void _MainDump(mainModules_t *p, const char *arg)
{
    int level = 1;

    if (arg != NULL) {
        sscanf(arg, "%d", &level);
        if (level == 0)
            return;
    }
    TWCTracePrintf(p->trace, "streamFlag %d\n", p->streamFlag);
    dump_output = 0;
    TWCTracePrintf(p->trace, "Input stalls: %u\n", stall_count);
    TWCTracePrintf(p->trace, "Stalled     : %u\n", m.stalled);
    TWCTracePrintf(p->trace, "latePkts    : %d\n", m.latePkts);
    TWCTracePrintf(p->trace, "fthCopyNs   : %d\n", m.fthCopyNs);
    TWCTracePrintf(p->trace, "fthTrips    : %d\n", m.fthTrips);
    /* the first 1000 sends/gets are not timed */
    if (send_count > 1000)
        TWCTracePrintf(p->trace, "packets     : %u, min: %u, max: %u, ave: %u\n",
                       (unsigned int)send_count, (unsigned int)time_min / 1000,
                       (unsigned int)time_max / 1000,
                       (unsigned int)(time_sum / (send_count - 1000)) / 1000);
    else
        TWCTracePrintf(p->trace, "packets     : %u\n", (unsigned int)send_count);
    TWCTracePrintf(p->trace, "send_time_max: %u\n", (unsigned int)send_time_max / 1000);
    if (get_pass > 1000)
        TWCTracePrintf(p->trace, "gets        : %u, min: %u, max: %u, ave: %u\n",
                       (unsigned int)get_pass, (unsigned int)get_time_min / 1000,
                       (unsigned int)get_time_max / 1000,
                       (unsigned int)(get_time_sum / (get_pass - 1000)) / 1000);
    TWCTracePrintf(p->trace, "pcrMaxChg   : %d\n", m.pcrMaxChg);
    m.pcrMaxChg = 0;
    TWCTracePrintf(p->trace, "measDelay   : %d\n", m.measDelay);
    TWCTracePrintf(p->trace, "tgtDelay    : %d\n", m.tgtDelay);
    TWCTracePrintf(p->trace, "bufAddr     : %X\n", m.bufAddr);
    if (reset)
        _MainReset(p, arg);
}

/* 0x10001c4c: console "copyopt O": 0 = memcpy per packet, 1 = word loop, other = no copy */
static void _MainCopyOpt(mainModules_t *p, const char *arg)
{
    int opt = 1;

    if (arg != NULL)
        sscanf(arg, "%d", &opt);
    m.copyOpt = opt;
}

/* 0x10001c94: console "trcpcr N": trace the PCR of the next N datagrams (default 20) */
static void _MainTrcPcr(mainModules_t *p, const char *arg)
{
    int n = 20;

    if (arg != NULL)
        sscanf(arg, "%d", &n);
    m.trcPcr = n;
}

/* 0x10001cdc */
static int GetEnvIntOrDefault(const char *name, int def)
{
    const char *s = getenv(name);

    if (s != NULL)
        return atoi(s);
    return def;
}

/* 0x10001d28: time between successive UDP sends (statistics only) */
static void sending_packet(void)
{
    static struct timespec last_time;   /* 0x10050bdc */
    struct timespec now;
    unsigned long long d;

    clock_gettime(CLOCK_MONOTONIC, &now);
    if (++send_count > 1000) {
        d = tdiff_us(&now, &last_time);
        time_sum += d;
        if (d > time_max)
            time_max = d;
        if (d < time_min)
            time_min = d;
    }
    last_time = now;
}

/*
 * 0x10001e5c: take TS bundles from DaVinci 0's TSFifo, repack their packets (without the
 * ATS) into _tsbuffer[idx] and post _getSem; free the bundles _IOThread has finished with.
 */
static void *_FIFOThread(void *arg)
{
    IOSettings_t *s = (IOSettings_t *)arg;
    TWCFifo_t *ts = s->m->dm6467[0].ts;
    int getIdx = 0, freeIdx = 0;
    struct timespec t0, t1;

    while (!_killFifo) {
        while (ts->Get(ts, &_element[getIdx]) == 0) {
            TWCTsBundle_t *b = (TWCTsBundle_t *)_element[getIdx].user;
            int numPkts = __le32_to_cpu(b->numPkts_le32);
            unsigned char *dst = _tsbuffer[getIdx];
            int k, j;

            clock_gettime(CLOCK_MONOTONIC, &t0);
            m.bufAddr = (unsigned int)_tsbuffer;
            if (m.copyOpt == 0) {
                for (k = 0; k < numPkts; k += TS_PKTS_PER_UDP, dst += TS_UDP_LEN)
                    for (j = 0; j < TS_PKTS_PER_UDP; j++)
                        memcpy(dst + j * TS_PKT_LEN, b->pkt[k + j].data, TS_PKT_LEN);
            } else if (m.copyOpt == 1) {
                unsigned int *d = (unsigned int *)dst;

                for (k = 0; k < numPkts; k++, d += TS_PKT_LEN / 4) {
                    const unsigned int *w = (const unsigned int *)b->pkt[k].data;

                    for (j = 0; j < TS_PKT_LEN / 4; j++)
                        d[j] = w[j];
                }
            }
            clock_gettime(CLOCK_MONOTONIC, &t1);
            m.fthCopyNs = t1.tv_nsec - t0.tv_nsec;
            sem_post(&_getSem);
            if (++getIdx == TS_BUNDLES)
                getIdx = 0;
        }
        while (sem_trywait(&_freeSem) == 0) {
            ts->Free(ts, &_element[freeIdx]);
            if (++freeIdx == TS_BUNDLES)
                freeIdx = 0;
        }
        m.fthTrips++;
    }
    return NULL;
}

/*
 * 0x100021c0: open tsOut (UDP socket or file), start _FIFOThread and send the repacked TS,
 * paced on the FPGA clock, until main clears m.streamFlag.
 */
static void *_IOThread(void *arg_)
{
    IOSettings_t *s = (IOSettings_t *)arg_;
    pthread_t fifoThread;
    int tsfile, udpflag, arg;
    struct timespec t0, t1, now;
    struct sockaddr_in addr;
    unsigned long long tic = 0, nowNs, dt;
    int pkts = 0, rateOn = 0, idx = 0;
    unsigned int bundleCnt = 0;

    if (sem_init(&_getSem, 0, 0) != 0 || sem_init(&_freeSem, 0, 0) != 0) {
        fprintf(stderr, "Could not initialize semaphores\n");
        return NULL;
    }
    if (pthread_create(&fifoThread, NULL, _FIFOThread, arg_) != 0) {
        fprintf(stderr, "Could not start transport stream IO thread\n");
        return NULL;
    }

    if (strncasecmp(s->tsOut, "udp:", 4) == 0) {
        char local[257];
        char *address, *port;

        memset(local, 0, sizeof(local));
        strncpy(local, s->tsOut + 4, 256);
        address = strtok(local, ":");
        port = strtok(NULL, ":");
        if (address == NULL || port == NULL || inet_aton(address, &addr.sin_addr) == 0) {
            MTRACE(TWCTraceStd_Error, "Illegal UDP input specified: %s\n", s->tsOut);
            return NULL;
        }
        addr.sin_family = AF_INET;
        addr.sin_port = htons(atoi(port));
        tsfile = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (tsfile < 0) {
            perror("socket creation failed");
            return NULL;
        }
        arg = 0x40000;
        if (setsockopt(tsfile, SOL_SOCKET, SO_SNDBUF, &arg, sizeof(arg)) != 0) {
            perror("socket length configure failed");
            close(tsfile);
            return NULL;
        }
        arg = GetEnvIntOrDefault("TSTORM_ENC_TTL", 10);
        if (setsockopt(tsfile, IPPROTO_IP, IP_MULTICAST_TTL, &arg, sizeof(arg)) == -1) {
            perror(NULL);
            return NULL;
        }
        udpflag = 1;
    } else {
        tsfile = open(s->tsOut, O_WRONLY | O_CREAT | O_LARGEFILE, 0777);
        if (tsfile == -1) {
            MTRACE(TWCTraceStd_Error, "Could not open %s, no transport data will be processed\n",
                   s->tsOut);
            return NULL;
        }
        udpflag = 0;
    }

    while (m.streamFlag) {
        TWCTsBundle_t *b;
        unsigned int numPkts, n;
        int tgtDelay, grp, ok;

        clock_gettime(CLOCK_MONOTONIC, &t0);
        ok = sem_trywait(&_getSem);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        dt = tdiff_us(&t1, &t0);
        if (++get_pass > 1000) {
            get_time_sum += dt;
            if (dt > get_time_max)
                get_time_max = dt;
            if (dt < get_time_min)
                get_time_min = dt;
        }
        clock_gettime(CLOCK_MONOTONIC, &now);
        nowNs = now.tv_sec * 1000000000LL + now.tv_nsec;

        if (ok != 0) {
            /* nothing ready: a file just spins; UDP counts a stall and restarts the meter */
            if (!udpflag)
                continue;
            if (!m.stalled) {
                m.stalled = 1;
                stall_count++;
                clock_gettime(CLOCK_MONOTONIC, &now);
                if (now.tv_sec - m.lastUnderflowMsg > 10) {
                    m.lastUnderflowMsg = now.tv_sec;
                    MTRACE(TWCTraceStd_Error,
                           "Input buffer underflow -- forcing rebuffer, bundleCnt=%u\n", bundleCnt);
                }
            }
            usleep(10000);
            rateOn = 0;
        } else {
            m.stalled = 0;
            b = (TWCTsBundle_t *)_element[idx].user;
            numPkts = __le32_to_cpu(b->numPkts_le32);
            tgtDelay = __le32_to_cpu(b->tgtDelay_le32);
            pkts += numPkts;
            bundleCnt++;
            m.tgtDelay = tgtDelay;
            if (udpflag && b->discont_le32 != 0) {
                MTRACE(TWCTraceStd_Error, "Rebuffer triggered by discontinuity\n");
                sem_post(&_freeSem);
                if (++idx == TS_BUNDLES)
                    idx = 0;
                rateOn = 0;
                continue;
            }
            if (!rateOn) {
                tic = now.tv_sec * 1000000000LL + now.tv_nsec;
                rateOn = 1;
            }

            for (n = 0, grp = 0; n < numPkts; n += TS_PKTS_PER_UDP, grp++) {
                unsigned char *buf = _tsbuffer[idx] + grp * TS_UDP_LEN;
                int ats = __le32_to_cpu(b->pkt[n].ats_le32);
                int delay27 = tgtDelay - FPGA_PCR27(m.fpga) + ats;

                if (delay27 < -13500000) {      /* more than 0.5 s late: drop */
                    m.latePkts++;
                    continue;
                }
                if (delay27 > 0) {
                    struct timespec ts;

                    if (delay27 > 26999999) {
                        delay27 = 26999999;
                        ts.tv_nsec = 999999000;
                    } else if (delay27 > 2700) {
                        ts.tv_nsec = (delay27 / 27) * 1000;
                    } else {
                        goto send;              /* under 100 us: send now */
                    }
                    ts.tv_sec = 0;
                    nanosleep(&ts, NULL);
                }
            send:
                if (!udpflag) {
                    int w = write(tsfile, buf, TS_UDP_LEN);

                    if (w != TS_UDP_LEN)
                        TWCTracePrintf(m.trace, "tsfile write returned %d", w);
                } else {
                    int pcr, chg, sent;

                    sending_packet();
                    pcr = FPGA_PCR27(m.fpga);
                    chg = abs(pcr - m.lastPcr);
                    m.measDelay = pcr - ats;
                    if (chg > m.pcrMaxChg)
                        m.pcrMaxChg = chg;
                    m.lastPcr = pcr;
                    if (m.trcPcr) {
                        m.trcPcr--;
                        TWCTracePrintf(m.trace, "PCR=%x, pktATS=%x, age=%d, delay27=%d\n",
                                       pcr, ats, pcr - ats, delay27);
                    }
                    clock_gettime(CLOCK_MONOTONIC, &t0);
                    sent = sendto(tsfile, buf, TS_UDP_LEN, 0, (struct sockaddr *)&addr, sizeof(addr));
                    clock_gettime(CLOCK_MONOTONIC, &t1);
                    dt = tdiff_us(&t1, &t0);
                    if (dt > send_time_max)
                        send_time_max = dt;
                    if (sent != TS_UDP_LEN) {
                        clock_gettime(CLOCK_MONOTONIC, &now);
                        if (now.tv_sec - m.lastSendErr > 10) {
                            m.lastSendErr = now.tv_sec;
                            perror(NULL);
                        }
                    }
                }
            }
            sem_post(&_freeSem);
            if (++idx == TS_BUNDLES)
                idx = 0;
            if (!udpflag)
                continue;
        }

        /* UDP: output rate once a second ("MB/s" is really Mbit/s) */
        if (nowNs - tic > 1000000000u) {
            if (m.trace->mask & MAIN_TRACE_RATE)
                TWCTracePrintf(m.trace, "Rate = %2.8f MB/s\n",
                               (double)(pkts * TS_PKT_LEN) * 8.0 * 1000.0 / (double)(nowNs - tic));
            pkts = 0;
            tic = nowNs;
        }
    }

    _killFifo = 1;
    pthread_join(fifoThread, NULL);
    close(tsfile);
    return NULL;
}

/* 0x10002ba8 */
int main(int argc, char **argv)
{
    int memfd, i, ioStarted, pending, stopping, allStopped;
    int started[NUM_DAVINCI], procState[NUM_DAVINCI];
    unsigned int toHost, vidLock;
    FILE *cfg;
    char line[256];
    pthread_t ioThread;
    pthread_attr_t attr;
    struct sched_param sp;
    IOSettings_t ios;
    TWCTrace_t *trace;
    TWCTraceSettings_t tracesettings;
    TWCModuleInterface_t iface;
    TWCFifoElement_t e, ack;
    TWCTraceCallback_t callbacks[] = {                  /* main::C.22 at 0x1000dbf0 */
        { (TWCTraceCallback_f)_MainDump,    "dump",    "dump [level] - Dumps main stats" },
        { (TWCTraceCallback_f)_MainReset,   "reset",   "reset - Resets stats" },
        { (TWCTraceCallback_f)_MainTrcPcr,  "trcpcr",  "trcpcr N - Trace PCR" },
        { (TWCTraceCallback_f)_MainCopyOpt, "copyopt", "copyopt O - Bundle copy option" },
    };

    memset(&m, 0, sizeof(m));
    m.streamFlag = 1;

    memfd = open("/dev/mem", O_RDWR);
    if (memfd < 0) {
        printf("FAILED to open /dev/mem\n");
        return -1;
    }
    m.fpga = (volatile unsigned short *)mmap(NULL, FPGA_MAP_LEN, PROT_READ | PROT_WRITE,
                                             MAP_SHARED, memfd, FPGA_PHYS);
    if (m.fpga == MAP_FAILED) {
        perror("mmap");
        printf("FAILED to map FPGA address space\n");
        return -1;
    }
    signal(SIGINT, handler);
    signal(SIGHUP, hup_handler);
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "usage: %s cfgFile [tsOut]\n", argv[0]);
        return -1;
    }

    cfg = fopen(argv[1], "rb");
    if (cfg == NULL) {
        fprintf(stderr, "Could not open %s\n", argv[1]);
        return -1;
    }
    for (i = 0; i < NUM_DAVINCI; i++)
        TWCHostDM6467SetDefaults(&m.settings[i]);

    /* "TWC<n><KEY>=<value>  # comment" */
    while (fgets(line, sizeof(line), cfg) != NULL) {
        unsigned int n;
        int blank = 1;
        char *key, *value, *end;

        for (i = 0; i < (int)sizeof(line); i++) {
            int c = line[i];

            if (c == '\0' || c == '#') {
                line[i] = '\0';
                break;
            }
            if (c != ' ' && c != '\n' && c != '\r')
                blank = 0;
        }
        if (blank)
            continue;
        n = line[3] - '0';
        if (n >= NUM_DAVINCI) {
            printf("WARNING: Could not parse %s\n", line);
            continue;
        }
        key = strtok(line + 4, "=");
        value = key ? strtok(NULL, "=") : NULL;
        if (value == NULL) {
            printf("WARNING: Tokens missing in %s\n", line);
            continue;
        }
        for (end = value + strlen(value); end[-1] == ' ' || end[-1] == '\n' || end[-1] == '\r'; )
            *--end = '\0';
        while (*value == ' ')
            value++;
        if (strlen(value) + 1 > 31)
            printf("WARNING: %s is too long and will be truncated\n", value);
        if (strncmp(key, "ID", 2) == 0)
            m.settings[n].decNum = atoi(value);
        else if (strncmp(key, "GPPAPP", 6) == 0)
            strncpy(m.settings[n].gppApp, value, 32);
        else if (strncmp(key, "DSPAPP", 6) == 0)
            strncpy(m.settings[n].dspApp, value, 32);
        else if (strncmp(key, "ARG1", 4) == 0)
            strncpy(m.settings[n].arg1, value, 32);
        else if (strncmp(key, "ARG2", 4) == 0)
            strncpy(m.settings[n].arg2, value, 32);
        else
            printf("WARNING: %s is not a supported parameter\n", key);
    }

    trace = TWCTraceCreate(NULL);
    if (trace == NULL) {
        fprintf(stderr, "Could not create trace\n");
        return -1;
    }
    TWCTraceSetDefaults(&tracesettings);
    tracesettings.port = 5678;
    if (TWCTraceStart(trace, &tracesettings) != 0) {
        fprintf(stderr, "Could not start trace\n");
        return -1;
    }
    iface.arg = &m;
    iface.name = "main";
    iface.alias = "main";
    iface.callbacks = callbacks;
    iface.numcallbacks = 4;
    m.trace = TWCTraceAttachModule(&iface);
    if (m.trace == NULL) {
        /* as in the original: tests the mask through the NULL handle */
        MTRACE(TWCTraceStd_Error, "Could not create trace\n");
        return -1;
    }

    ioStarted = 0;
    pending = 0;                        /* DaVincis that have not sent AppReady yet */
    for (i = 0; i < NUM_DAVINCI; i++) {
        if (m.settings[i].decNum != -1) {
            if (TWCHostDM6467Create(&m.dm6467[i], &m.settings[i], -1) != 0) {
                fprintf(stderr, "Could not establish connection to davinci %d\n", i);
                return -1;
            }
            m.active[i] = 1;
            pending |= 1 << i;
            if (argc == 3 && i == 0) {
                ios.tsOut = argv[2];
                ios.m = &m;
                pthread_attr_init(&attr);
                if (pthread_attr_setschedpolicy(&attr, SCHED_FIFO) != 0)
                    fprintf(stderr, "Could not set pthread sched policy\n");
                sp.sched_priority = 70;
                if (pthread_attr_setschedparam(&attr, &sp) != 0)
                    fprintf(stderr, "Could not set pthread sched param\n");
                if (pthread_create(&ioThread, &attr, _IOThread, &ios) != 0)
                    fprintf(stderr, "Could not start transport stream IO thread\n");
                ioStarted = 1;
            }
        }
        procState[i] = 0;
        started[i] = 0;
    }

    toHost = __cpu_to_le32(argc == 3);
    stopping = 0;                       /* 1: a stop was sent; 2: checking for the end */
    do {
        if (dump_output)
            _MainDump(&m, "1");

        vidLock = __cpu_to_le32(1);
        if (m.fpga != NULL)
            vidLock = __cpu_to_le32(m.fpga[8] & 1);
        for (i = 0; i < NUM_DAVINCI; i++)
            if (m.settings[i].decNum != -1)
                *m.dm6467[i].vidLock = vidLock;

        if (stopping)
            stopping = 2;
        allStopped = 0;
        for (i = 0; i < NUM_DAVINCI; i++) {
            TWCHostDM6467_t *dv = &m.dm6467[i];

            if (m.settings[i].decNum == -1)
                goto next;

            if (!started[i] && dv->ctrl->Alloc(dv->ctrl, &e, sizeof(TWCDM6467CtrlMsg_t)) == 0) {
                MTRACE(TWCTraceStd_Warn, "Starting DaVinci %d app\n", i);
                ((TWCDM6467CtrlMsg_t *)e.user)->type = (TWCDM6467CtrlMsgTypes_t)__cpu_to_le32(StartApp);
                dv->ctrl->Put(dv->ctrl, &e, sizeof(TWCDM6467CtrlMsg_t));
                started[i] = 1;
            }

            /* all AppReady: StartProc to each, then SetOutput to DaVinci 0 and 1 */
            if (pending == 0 && !(procState[i] & 2)) {
                if (procState[i] == 0) {
                    if (dv->ctrl->Alloc(dv->ctrl, &e, sizeof(TWCDM6467CtrlMsg_t)) == 0) {
                        MTRACE(TWCTraceStd_Warn, "Start process on DaVinci %d\n", i);
                        ((TWCDM6467CtrlMsg_t *)e.user)->type =
                            (TWCDM6467CtrlMsgTypes_t)__cpu_to_le32(StartProc);
                        dv->ctrl->Put(dv->ctrl, &e, sizeof(TWCDM6467CtrlMsg_t));
                        procState[i] = 2 - (i < 2);
                    }
                } else if (dv->ctrl->Alloc(dv->ctrl, &e, sizeof(TWCDM6467CtrlMsg_t)) == 0) {
                    TWCDM6467OutputMsg_t *o = &((TWCDM6467CtrlMsg_t *)e.user)->out;
                    const char *lang;

                    MTRACE(TWCTraceStd_Warn, "Set output on DaVinci %d\n", i);
                    o->enable = __cpu_to_le32(1);
                    o->type = (TWCDM6467CtrlMsgTypes_t)__cpu_to_le32(SetOutput);
                    o->toHost = toHost;
                    o->pmtPid = __cpu_to_le32(GetEnvIntOrDefault("TSTORM_ENC_PMT_PID", 31));
                    o->vidPid = __cpu_to_le32(GetEnvIntOrDefault("TSTORM_ENC_VID_PID", 32));
                    o->audPid = __cpu_to_le32(GetEnvIntOrDefault("TSTORM_ENC_AUD_PID", 33));
                    o->tsRate = __cpu_to_le32(GetEnvIntOrDefault("TSTORM_ENC_TSRATE", 20000000));
                    o->audDelay = __cpu_to_le32(GetEnvIntOrDefault("TSTORM_ENC_AUD_DELAY", -3920));
                    o->dpiPid = __cpu_to_le32(GetEnvIntOrDefault("TSTORM_ENC_DPI_PID", 220));
                    o->emaudio = __cpu_to_le32(GetEnvIntOrDefault("emaudio", 3));
                    o->emaudPid = __cpu_to_le32(GetEnvIntOrDefault("TSTORM_ENC_EMAUD_PID",
                                                    GetEnvIntOrDefault("TSTORM_ENC_AUD_PID", 33) + 1));
                    lang = getenv("TSTORM_ENC_EMAUD_LANG") != NULL ? getenv("TSTORM_ENC_EMAUD_LANG")
                                                                   : "spa";
                    o->emaudLang[0] = lang[0];
                    o->emaudLang[2] = lang[2];
                    o->emaudLang[1] = lang[1];
                    o->emaudBsmod = __cpu_to_le32(GetEnvIntOrDefault("TSTORM_ENC_EMAUD_BSMOD", 0));
                    o->emaudSilence = __cpu_to_le32(GetEnvIntOrDefault("TSTORM_ENC_EMAUD_SILENCE", 15));
                    dv->ctrl->Put(dv->ctrl, &e, sizeof(TWCDM6467CtrlMsg_t));
                    procState[i] = 2;
                }
            }

            while (dv->status->Get(dv->status, &e) == 0) {
                TWCDM6467StatusMsg_t *msg = (TWCDM6467StatusMsg_t *)e.user;
                unsigned int type = __le32_to_cpu(msg->type);

                switch (type) {
                case AppOK:
                    MTRACE(TWCTraceStd_Warn, "%d AppOK\n", m.settings[i].decNum);
                    break;
                case AppErr:
                    m.active[i] = 0;
                    if (stopping == 0)
                        memset(m.stop, 1, sizeof(m.stop));
                    MTRACE(TWCTraceStd_Error, "%d AppErr\n", m.settings[i].decNum);
                    break;
                case AppAllocFifo:
                    MTRACE(TWCTraceStd_Warn, "%d Allocating new FIFO with ID %d on Davinci\n",
                           m.settings[i].decNum, __le32_to_cpu(msg->alloc.id));
                    if (TWCHostDM6467AllocFifo(dv, msg) == 0) {
                        if (dv->ctrl->Alloc(dv->ctrl, &ack, sizeof(TWCDM6467CtrlMsg_t)) != 0) {
                            MTRACE(TWCTraceStd_Error, "Could not allocate control message -- "
                                   "continuing without FifoAlloc ack\n");
                        } else {
                            ((TWCDM6467CtrlMsg_t *)ack.user)->type =
                                (TWCDM6467CtrlMsgTypes_t)__cpu_to_le32(AckAlloc);
                            dv->ctrl->Put(dv->ctrl, &ack, sizeof(TWCDM6467CtrlMsg_t));
                        }
                    }
                    break;
                case AppReady:
                    pending &= ~(1 << i);
                    MTRACE(TWCTraceStd_Warn, "%d AppReady\n", m.settings[i].decNum);
                    break;
                default:
                    MTRACE(TWCTraceStd_Error, "%d Undefined status=%d\n", m.settings[i].decNum, type);
                    break;
                }
                dv->status->Free(dv->status, &e);
            }

            if (m.active[i])
                stopping = (stopping != 0);
            if (m.stop[i]) {
                if (i == 0 && m.streamFlag && ioStarted) {
                    m.streamFlag = 0;
                    pthread_join(ioThread, NULL);
                }
                if (dv->ctrl->Alloc(dv->ctrl, &e, sizeof(TWCDM6467CtrlMsg_t)) == 0) {
                    MTRACE(TWCTraceStd_Error, "Stopping Davinci %d\n", i);
                    ((TWCDM6467CtrlMsg_t *)e.user)->type = (TWCDM6467CtrlMsgTypes_t)__cpu_to_le32(StopApp);
                    dv->ctrl->Put(dv->ctrl, &e, sizeof(TWCDM6467CtrlMsg_t));
                    m.stop[i] = 0;
                }
                stopping = 1;
                continue;
            }
        next:
            /* still 2 here: no active DaVinci seen so far in this pass (as in the original,
             * an inactive DaVinci 0 ends the loop even if a later one is still active) */
            if (stopping == 2)
                allStopped = 1;
        }
    } while (!allStopped);

    MTRACE(TWCTraceStd_Error, "Waiting for all Davincis to exit\n");
    for (i = 0; i < NUM_DAVINCI; i++) {
        if (m.settings[i].decNum != -1) {
            *m.dm6467[i].vidLock = 0;
            TWCHostDM6467Destroy(&m.dm6467[i]);
        }
    }
    TWCTraceDetachModule(m.trace);
    TWCTraceDestroy(trace);
    munmap((void *)m.fpga, FPGA_MAP_LEN);
    close(memfd);
    return 0;
}
