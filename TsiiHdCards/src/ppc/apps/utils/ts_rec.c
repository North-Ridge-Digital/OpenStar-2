/*
 * ts_rec.c - receive an MPEG transport stream over UDP (unicast or multicast, optionally
 * source-specific) and push its 188-byte packets into the FPGA's TS input FIFO.
 *
 *   ts_rec [-v] [-p pid]... [-gap n] [-gap27 n] [-max_idle secs] [-pri prio]
 *          port [multicast_ip [source_ip]]
 *     -v          print a '.' every 1024 datagrams
 *     -p pid      pass only these PIDs (< 0x2000, at most 16; default: all packets) and
 *                 count continuity-counter errors per PID
 *     -gap n      after each packet, n dummy writes to FPGA register 0x01 (pacing;
 *                 default 0)
 *     -gap27 n    value for FPGA register 0x22 ("gap reg"; default 464, 0 -> 16)
 *     -max_idle s after s seconds without data run the recovery (default 60, 0 = never)
 *     -pri p      SCHED_RR priority (default 70)
 * The first argument that is not an option is the port (decimal, < 65536); the next two
 * arguments, when present, are the multicast group and the IGMPv3 source address.
 * Usage: "%s [-v] [-p pid1] [-p pid2] port [multicast_ip]"; -1 (255) on argument errors.
 * Once started, ts_rec never returns.
 *
 * Reconstructed from /twc/utils/ts_rec (decoder and encoder copies byte-identical;
 * 13020 bytes, sha256 68b201117390...). Stripped original: names INFERRED; each function
 * carries its address. The register window code is fpga_mem.h.
 *
 * FPGA registers used (16-bit, /dev/mem window of fpga_mem.h):
 *   0x01 (+0x04)  written 0..gap-1 after each packet (dummy writes for pacing)
 *   0x13 (+0x4C)  TS data FIFO: the 94 big-endian 16-bit words of each packet
 *   0x22 (+0x88)  "gap reg", set once at start from -gap27
 *   0x24 (+0x90)  FIFO fill level (bits 0..14): above 3899 the writer waits 500 us, at
 *                 most 5 times per packet ("fifo_sleeps")
 *
 * Signals: SIGALRM every second counts idle seconds and, after max_idle seconds without a
 * datagram, closes the socket and flags a recovery: the main loop then runs
 * /twc/ts_rec_recovery.sh (Ethernet PHY renegotiation, ethUtil -rn), writes
 * "N Recovery Attempts=%d" to /tmp/ts_rec_msg.txt and reconnects. SIGHUP prints the
 * state and the statistics (packets sent/dropped, datagram interval min/max/average,
 * FIFO statistics, per-PID errors and packets) and resets the per-print counters.
 *
 * Caller: /twc/run (decoder) when UDP_IN is configured: "fpga_poke 14 1" then
 * "ts_rec -p VID -p AUD -p DAT -p DPI port addr src &" (PIDs default 208, 210, 1561, 220).
 */
#define _LARGEFILE64_SOURCE     /* mmap64 in fpga_mem.h */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <signal.h>
#include <sched.h>
#include <time.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <net/if.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "fpga_mem.h"

#define TS_PACKET_SIZE      188
#define TS_RX_BYTES         1318        /* read size: 7 packets (+2) */
#define TS_MAX_PIDS         16
#define FIFO_HIGH_WATER     3899        /* cmpwi 0xf3b */
#define FIFO_WAIT_US        500
#define FIFO_MAX_WAITS      5
#define BURST_GAP_NS        100000      /* a read taking longer than this ends a burst */
#define STATS_SKIP_READS    10          /* the first intervals are not counted */
#define RECONNECT_DELAY_S   10

#define FPGA_REG_GAP_WRITE  0x01
#define FPGA_REG_TS_FIFO    0x13
#define FPGA_REG_GAP        0x22
#define FPGA_REG_FIFO_LEVEL 0x24

enum rec_state
{
    STATE_INITIAL,
    STATE_SOCKET_OPENING,
    STATE_MC_JOINING,
    STATE_RX_WAIT,
    STATE_RX_ERROR,
    STATE_FPGA_WAIT,
    STATE_RECOVERY
};

static int g_max_idle_secs = 60;        /* .data */
static int g_sock = -1;                 /* .sdata */
static volatile uint16_t *g_reg_gap_write;     /* .sbss */
static volatile uint16_t *g_reg_ts_fifo;
static volatile uint16_t *g_reg_gap;
static volatile uint16_t *g_reg_fifo_level;
static unsigned char g_verbose;

static volatile int g_state;            /* .bss */
static volatile int g_rx_n;             /* datagrams received */
static volatile int g_rx_idle_secs;
static volatile int g_n_recoveries;
static volatile unsigned char g_print_stats;
static int g_last_rx_n;
static volatile int g_recover;
static signed char g_pid_cc[TS_MAX_PIDS];       /* last continuity counter, -1 = none */
static unsigned int g_pid_errors[TS_MAX_PIDS];
static unsigned int g_pid_pkts[TS_MAX_PIDS];

/* ts_rec 0x10000bcc: SIGHUP handler */
void sighup_print_state(int sig)
{
#define PRINT_STATE(name) \
    printf("\nState:          %s\nrx_n:           %d\nrx_idle_secs    %d\nn_recoverys     %d\n", \
           name, g_rx_n, g_rx_idle_secs, g_n_recoveries)

    (void)sig;
    switch (g_state)
    {
    case STATE_INITIAL:         PRINT_STATE("Initial"); break;
    case STATE_SOCKET_OPENING:  PRINT_STATE("SocketOpening"); break;
    case STATE_MC_JOINING:      PRINT_STATE("McJoining"); break;
    case STATE_RX_WAIT:         PRINT_STATE("RxWait"); break;
    case STATE_RX_ERROR:        PRINT_STATE("RxError"); break;
    case STATE_FPGA_WAIT:       PRINT_STATE("FpgaWait"); break;
    case STATE_RECOVERY:        PRINT_STATE("Recovery"); break;
    default:                    PRINT_STATE("?"); break;
    }
#undef PRINT_STATE
    g_print_stats = 1;      /* the main loop prints the statistics */
}

/* ts_rec 0x10000e08: CLOCK_MONOTONIC in ns */
long long now_ns(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return 1000000000LL * ts.tv_sec + ts.tv_nsec;
}

/* ts_rec 0x10000e58: SIGALRM handler, once a second */
void sigalrm_idle_check(int sig)
{
    int sock;

    (void)sig;
    if (g_rx_n == g_last_rx_n)
    {
        g_rx_idle_secs++;
        if (g_max_idle_secs != 0 && g_rx_idle_secs == g_max_idle_secs)
        {
            g_n_recoveries++;
            printf("ts_rec: No rx for %d secs.  Attempting recovery n=%d\n",
                   g_rx_idle_secs, g_n_recoveries);
            sock = g_sock;
            g_recover = 1;
            if (sock != 0)      /* sic: != 0, not >= 0 */
            {
                g_sock = -1;
                close(sock);    /* makes the blocked read() return */
            }
        }
    }
    else
    {
        g_last_rx_n = g_rx_n;
        g_rx_idle_secs = 0;
    }
    alarm(1);
}

/* ts_rec 0x10000f14: open and bind the UDP socket if needed, then join the multicast
 * group (and the IGMPv3 source) on eth0's address; retries every 10 s until it works.
 * Returns without joining when mcast is NULL or not a multicast address. */
void ts_socket_connect(const char *prog, int port, const char *mcast, const char *source)
{
    struct sockaddr_in sa;
    struct in_addr group, src;
    struct ip_mreq mreq;
    struct ip_mreq_source mreqs;
    struct ifreq ifr;
    struct in_addr ifaddr;

    if (g_sock < 0)
        goto open_socket;
    for (;;)
    {
        if (mcast == NULL)
            return;
        g_state = STATE_MC_JOINING;
        if (inet_aton(mcast, &group) == 0)
        {
            printf("Invalid IP address \"%s\"\n", mcast);
        }
        else if ((group.s_addr & 0xF0000000) != 0xE0000000)
        {
            printf("IP address \"%s\" is not multicast\n", mcast);
            return;
        }
        else
        {
            memset(&ifr, 0, sizeof(ifr));
            strcpy(ifr.ifr_name, "eth0");
            if (ioctl(g_sock, SIOCGIFADDR, &ifr) < 0)
            {
                perror("ioctl SIOCGIFADDR");
                puts("Failed to get address for eth0");
            }
            else
            {
                ifaddr = ((struct sockaddr_in *)&ifr.ifr_addr)->sin_addr;
                printf("Connecting adapter %s to %s\n", inet_ntoa(ifaddr), mcast);
                mreq.imr_multiaddr = group;
                mreq.imr_interface = ((struct sockaddr_in *)&ifr.ifr_addr)->sin_addr;
                if (setsockopt(g_sock, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) != 0)
                {
                    perror("IP_ADD_MEMBERSHIP");
                }
                else
                {
                    if (source == NULL)
                        return;
                    mreqs.imr_sourceaddr.s_addr = 0;
                    mreqs.imr_multiaddr = group;
                    mreqs.imr_interface = ((struct sockaddr_in *)&ifr.ifr_addr)->sin_addr;
                    if (inet_aton(source, &src) == 0)
                    {
                        printf("Invalid IP address \"%s\"\n", source);
                    }
                    else
                    {
                        printf("Adding IGMPv3 filter for %s\n", source);
                        mreqs.imr_sourceaddr = src;
                        if (setsockopt(g_sock, IPPROTO_IP, IP_ADD_SOURCE_MEMBERSHIP, &mreqs,
                                       sizeof(mreqs)) == 0)
                            return;
                        perror("IP_ADD_SOURCE_MEMBERSHIP");
                    }
                }
            }
        }
        printf("%s multicast failure\n", prog);

        for (;;)
        {
            sleep(RECONNECT_DELAY_S);
            if (g_sock >= 0)
                break;
open_socket:
            g_state = STATE_SOCKET_OPENING;
            g_sock = socket(AF_INET, SOCK_DGRAM, 0);
            if (g_sock < 0)
            {
                perror("socket");
                continue;
            }
            memset(&sa, 0, sizeof(sa));
            sa.sin_family = AF_INET;
            sa.sin_port = htons(port);     /* the original stores the port as is (big-endian host) */
            if (bind(g_sock, (struct sockaddr *)&sa, sizeof(sa)) == 0)
                break;
            perror("bind");
            printf("%s failed to bind to port %d\n", prog, port);
            close(g_sock);
            g_sock = -1;
        }
    }
}

/* ts_rec 0x100012a0: main */
int main(int argc, char **argv)
{
    int i;
    int npids = 0;
    uint16_t pids[TS_MAX_PIDS];
    unsigned int pid;
    unsigned int port;
    int gap = 0;
    int gap27 = 464;
    int prio = 70;
    const char *mcast;
    const char *source;
    volatile void *fpga;
    struct sched_param sp;
    struct timespec ts, prev = { 0, 0 };    /* INFERRED: prev uninitialised in the original */
    unsigned char buf[1328];
    long long t0;
    long long d_ns;
    int n;
    unsigned int k, w;
    int idx;
    int fifo_max = 0;
    int fifo_sleeps = 0;
    unsigned int lvl;
    int waits;
    unsigned long long sent = 0;
    unsigned long long dropped = 0;
    unsigned long long iv_max = 0;
    unsigned long long iv_min = 0xFFFFFFFF;
    unsigned long long iv_sum = 0;
    unsigned long long us;
    unsigned int nreads = 0;
    int pkts_wo_sleep = 0;
    int max_pkts_wo_sleep = 0;
    FILE *f;

    signal(SIGHUP, sighup_print_state);

    if (argc <= 1)
        goto usage;
    for (i = 1; ; )
    {
        const char *arg = argv[i];

        if (strcmp(arg, "-v") == 0)
        {
            g_verbose = 1;
        }
        else if (strcmp(arg, "-p") == 0)
        {
            if (argc <= i + 1)
            {
                printf("%s Can't end with -p\n", argv[0]);
                return -1;
            }
            if (sscanf(argv[i + 1], "%d", (int *)&pid) != 1 || pid >= 0x2000)
            {
                printf("%s pid \"%s\" not valid\n", argv[0], argv[i + 1]);
                return -1;
            }
            if (npids >= TS_MAX_PIDS)
            {
                printf("%s too many pids\n", argv[0]);
                return -1;
            }
            pids[npids++] = pid;
            i += 2;
            if (argc <= i)
                goto usage;
            continue;
        }
        else if (strcmp(arg, "-gap") == 0)
        {
            if (argc <= ++i)
            {
                printf("%s Can't end with -gap\n", argv[0]);
                return -1;
            }
            if (sscanf(argv[i], "%d", &gap) != 1)
            {
                printf("%s gap \"%s\" not valid\n", argv[0], argv[i]);
                return -1;
            }
        }
        else if (strcmp(arg, "-gap27") == 0)
        {
            if (argc <= ++i)
            {
                printf("%s Can't end with -gap27\n", argv[0]);
                return -1;
            }
            if (sscanf(argv[i], "%d", &gap27) != 1)
            {
                printf("%s gap27 \"%s\" not valid\n", argv[0], argv[i]);
                return -1;
            }
        }
        else if (strcmp(arg, "-max_idle") == 0)
        {
            if (argc <= ++i)
            {
                printf("%s Can't end with -max_idle\n", argv[0]);
                return -1;
            }
            if (sscanf(argv[i], "%d", &g_max_idle_secs) != 1)
            {
                printf("%s max_idle \"%s\" not valid\n", argv[0], argv[i]);
                return -1;
            }
        }
        else if (strcmp(arg, "-pri") == 0)
        {
            if (argc <= ++i)
            {
                printf("%s Can't end with -pri\n", argv[0]);
                return -1;
            }
            if (sscanf(argv[i], "%d", &prio) != 1)
            {
                printf("%s pri \"%s\" not valid\n", argv[0], argv[i]);
                return -1;
            }
        }
        else
        {
            break;      /* the port */
        }
        if (argc <= ++i)
            goto usage;
    }

    mcast = argc > i + 1 ? argv[i + 1] : NULL;
    source = argc > i + 2 ? argv[i + 2] : NULL;
    if (sscanf(argv[i], "%d", (int *)&port) != 1 || port >= 0x10000)
    {
        printf("%s port \"%s\" not valid\n", argv[0], argv[i]);
        return -1;
    }

    fpga = FpagRegIo_Map();      /* sic: not checked for failure */
    g_reg_gap_write = &FPGA_REG(fpga, FPGA_REG_GAP_WRITE);
    g_reg_fifo_level = &FPGA_REG(fpga, FPGA_REG_FIFO_LEVEL);
    g_reg_ts_fifo = &FPGA_REG(fpga, FPGA_REG_TS_FIFO);
    g_reg_gap = &FPGA_REG(fpga, FPGA_REG_GAP);
    if (gap27 != 0)
        *g_reg_gap = gap27;
    else
        *g_reg_gap = 16;

    ts_socket_connect(argv[0], port, mcast, source);

    if (prio < sched_get_priority_min(SCHED_RR) || prio > sched_get_priority_max(SCHED_RR))
    {
        printf("Invalid priority %d\n", prio);
        goto prio_failed;
    }
    sp.sched_priority = prio;
    if (sched_setscheduler(0, SCHED_RR, &sp) != 0)
    {
        perror("sched_setscheduler");
prio_failed:
        printf("%s failed to set priority\n", argv[0]);
    }

    memset(g_pid_cc, -1, sizeof(g_pid_cc));
    signal(SIGALRM, sigalrm_idle_check);
    alarm(1);

    for (;;)
    {
        g_state = STATE_RX_WAIT;
        t0 = now_ns();
        n = read(g_sock, buf, TS_RX_BYTES);
        if (g_recover)
        {
            g_state = STATE_RECOVERY;
            g_recover = 0;
            sleep(1);
            system("/twc/ts_rec_recovery.sh");
            f = fopen("/tmp/ts_rec_msg.txt", "w");
            if (f != NULL)
            {
                fprintf(f, "N Recovery Attempts=%d\n", g_n_recoveries);
                fclose(f);
            }
            sleep(1);
            ts_socket_connect(argv[0], port, mcast, source);
            g_rx_idle_secs = 0;
            continue;
        }

        /* a read that blocked longer than 100 us ends a burst */
        if (now_ns() - t0 > BURST_GAP_NS)
        {
            if (pkts_wo_sleep > max_pkts_wo_sleep)
                max_pkts_wo_sleep = pkts_wo_sleep;
            pkts_wo_sleep = 0;
        }

        if (n <= 0 || n % TS_PACKET_SIZE != 0)
        {
            g_state = STATE_RX_ERROR;
            printf("Invalid IP TS byte count %d\n", n);
            usleep(1000);
            continue;
        }

        g_rx_n++;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        for (w = 0; w < (unsigned int)n / 2; w += TS_PACKET_SIZE / 2)
        {
            const unsigned char *pkt = buf + 2 * w;

            if (npids != 0)
            {
                pid = ((pkt[1] & 0x1F) << 8) | pkt[2];
                for (idx = 0; idx < npids; idx++)
                    if (pids[idx] == pid)
                        break;
                if (idx == npids)
                {
                    dropped++;
                    continue;
                }
                if (pkt[3] & 0x10)      /* payload present: continuity counter counts */
                {
                    if ((pkt[3] & 0xF) != ((g_pid_cc[idx] + 1) & 0xF) && g_pid_cc[idx] >= 0)
                        g_pid_errors[idx]++;
                    g_pid_cc[idx] = pkt[3] & 0xF;
                }
                g_pid_pkts[idx]++;
            }

            sent++;
            pkts_wo_sleep++;
            for (waits = 0; ; )
            {
                lvl = *g_reg_fifo_level & 0x7FFF;
                if (fifo_max < (int)lvl)
                    fifo_max = lvl;
                if (lvl <= FIFO_HIGH_WATER)
                    break;
                g_state = STATE_FPGA_WAIT;
                usleep(FIFO_WAIT_US);
                fifo_sleeps++;
                if (waits++ == FIFO_MAX_WAITS - 1)
                    break;
            }
            for (k = 0; k < TS_PACKET_SIZE / 2; k++)
                *g_reg_ts_fifo = ((const uint16_t *)pkt)[k];
            for (k = 0; (int)k < gap; k++)
                *g_reg_gap_write = k;
        }

        if (g_verbose && (nreads & 0x3FF) == 0)
        {
            putchar('.');
            fflush(stdout);
        }
        if (++nreads > STATS_SKIP_READS)
        {
            if (ts.tv_sec == prev.tv_sec)
                d_ns = ts.tv_nsec - prev.tv_nsec;
            else
                d_ns = (long long)(ts.tv_sec - prev.tv_sec) * 1000000000 + (ts.tv_nsec - prev.tv_nsec);
            us = (unsigned long long)d_ns / 1000;
            iv_sum += us;
            if (us > iv_max)
                iv_max = us;
            if (iv_min > us)
                iv_min = us;
        }
        prev = ts;

        if (g_print_stats)
        {
            g_print_stats = 0;
            printf("sent: %u, dropped: %u", (unsigned int)sent, (unsigned int)dropped);
            if (nreads > STATS_SKIP_READS)
                printf(", min: %u us, max: %u us, ave: %u us", (unsigned int)iv_min,
                       (unsigned int)iv_max,
                       (unsigned int)(iv_sum / ((unsigned long long)nreads - STATS_SKIP_READS)));
            putchar('\n');
            printf("max_pkts_wo_sleep:  %d\n", max_pkts_wo_sleep);
            printf("fifo_sleeps:        %d\n", fifo_sleeps);
            printf("fifo_level:         %d\n", *g_reg_fifo_level);
            printf("fifo_max:           %d\n", fifo_max);
            printf("gap reg:            %d\n", *g_reg_gap);
            for (idx = 0; idx < npids; idx++)
            {
                printf("PID %d, errors=%d, pkts=%u\n", pids[idx], g_pid_errors[idx], g_pid_pkts[idx]);
                g_pid_pkts[idx] = 0;
                g_pid_errors[idx] = 0;
            }
            fifo_max = 0;
            max_pkts_wo_sleep = 0;
            fifo_sleeps = 0;
        }
    }

usage:
    printf("%s [-v] [-p pid1] [-p pid2] port [multicast_ip]\n", argv[0]);
    return -1;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* ts_rec 0x10000ad0 */
__do_global_dtors_aux()
/* ts_rec 0x10000b4c */
call___do_global_dtors_aux()
/* ts_rec 0x10000b68 */
frame_dummy()
/* ts_rec 0x10000bb0 */
call_frame_dummy()
/* ts_rec 0x100020ec */
__libc_csu_fini()
/* ts_rec 0x100020fc */
__libc_csu_init()
/* ts_rec 0x10002394 */
__do_global_ctors_aux()
/* ts_rec 0x100023e4 */
call___do_global_ctors_aux()
#endif
