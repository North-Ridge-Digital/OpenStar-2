/*
 * ts_test.c - FPGA TS input test: push generated 188-byte transport stream packets into
 * the FPGA's TS FIFO, or hammer an FPGA register with read/write-back cycles.
 *
 *   ts_test [-v] [-np n] [-p pattern] [-pri p] [-rand max_us] [-rt n]
 *     -np n       number of packets / loops (default 100000)
 *     -p pattern  payload: 0 untouched (zeros), 1 bytes 0..179, 2 every byte = packet
 *                 number, 3 bytes 72..251 (default 0)
 *     -pri p      0 = do not change the scheduling; any other value: SCHED_FIFO
 *                 priority 70 (sic: the value itself is not used; default 70)
 *     -rand max   after each packet/loop sleep rand() % max us when that exceeds 1000
 *     -rt n       register test instead of packets: n read/write-back cycles of FPGA
 *                 register 0x0B per loop
 *     -v          sets a flag that nothing reads
 * Option values are taken from the next argument without checking that it exists. An
 * unknown option prints the usage and exits 1; otherwise exit 0 when done. SIGHUP
 * prints the progress ("pktno=%d" or "loops=%d, us=%d").
 *
 * Packets: PID 0x1FEE (47 1F EE), adaptation_field_control 01 with a running continuity
 * counter, bytes 4..7 the packet number (big-endian), then the 180-byte pattern. Each
 * packet goes to FPGA register 0x13 (TS FIFO, as ts_rec) as 94 16-bit writes, without
 * looking at the FIFO level.
 *
 * Reconstructed from /twc/utils/ts_test (decoder and encoder copies byte-identical;
 * 7476 bytes, sha256 756f254b5214...). Stripped original: names INFERRED; each function
 * carries its address. The register window code is fpga_mem.h. Not called by any script.
 */
#define _LARGEFILE64_SOURCE     /* mmap64 in fpga_mem.h */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sched.h>
#include <unistd.h>

#include "fpga_mem.h"

#define TS_PACKET_SIZE      188
#define TS_PAYLOAD_OFFSET   8
#define TS_PAYLOAD_SIZE     (TS_PACKET_SIZE - TS_PAYLOAD_OFFSET)
#define TEST_PID_HI         0x1F
#define TEST_PID_LO         0xEE
#define TS_TEST_PRIORITY    70
#define RAND_SEED           999

#define FPGA_REG_TEST       0x0B
#define FPGA_REG_TS_FIFO    0x13

static volatile uint16_t *g_reg_ts_fifo;        /* .sbss */
static volatile uint16_t *g_reg_test;
static unsigned char g_verbose;

static volatile unsigned char g_print;          /* .bss */
static unsigned char g_pkt[TS_PACKET_SIZE];

/* ts_test 0x10000888: SIGHUP handler (inside call_frame_dummy's range in the IDA list) */
void sighup_print(int sig)
{
    (void)sig;
    g_print = 1;
}

/* ts_test 0x10000898 */
int rand_delay(int max_us)
{
    int us = rand() % max_us;

    if (us > 1000)
        usleep(us);
    return us;
}

/* ts_test 0x100008e4: main */
int main(int argc, char **argv)
{
    int i;
    int npkts = 100000;
    int prio = TS_TEST_PRIORITY;
    int regtest = 0;
    int pattern = 0;
    int rand_max = 0;
    int n, k, us;
    unsigned int cc;
    volatile void *fpga;
    struct sched_param sp;

    signal(SIGHUP, sighup_print);
    for (i = 1; i < argc; i++)
    {
        const char *arg = argv[i];

        if (strcmp(arg, "-v") == 0)
            g_verbose = 1;
        else if (strcmp(arg, "-np") == 0)
            npkts = strtol(argv[++i], NULL, 10);
        else if (strcmp(arg, "-p") == 0)
            pattern = strtol(argv[++i], NULL, 10);
        else if (strcmp(arg, "-pri") == 0)
            prio = strtol(argv[++i], NULL, 10);
        else if (strcmp(arg, "-rand") == 0)
            rand_max = strtol(argv[++i], NULL, 10);
        else if (strcmp(arg, "-rt") == 0)
            regtest = strtol(argv[++i], NULL, 10);
        else
        {
            printf("%s [-v] [-np <n pkts>] [-p <pattern>] [-pri <priority>] [-rt <reg test>]\n",
                   argv[0]);
            exit(1);
        }
    }

    srand(RAND_SEED);
    fpga = FpagRegIo_Map();      /* sic: not checked for failure */
    g_reg_test = &FPGA_REG(fpga, FPGA_REG_TEST);
    g_reg_ts_fifo = &FPGA_REG(fpga, FPGA_REG_TS_FIFO);

    if (prio != 0)
    {
        if (sched_get_priority_min(SCHED_FIFO) > TS_TEST_PRIORITY
            || sched_get_priority_max(SCHED_FIFO) < TS_TEST_PRIORITY)
        {
            printf("Invalid priority %d\n", TS_TEST_PRIORITY);
            goto prio_failed;
        }
        sp.sched_priority = TS_TEST_PRIORITY;
        if (sched_setscheduler(0, SCHED_FIFO, &sp) != 0)
        {
            perror("sched_setscheduler");
prio_failed:
            printf("%s failed to set priority\n", argv[0]);
        }
    }

    if (regtest != 0)
    {
        for (n = 0; n < npkts; n++)
        {
            for (k = 0; k < regtest; k++)
                *g_reg_test = *g_reg_test;
            us = rand_delay(rand_max);  /* sic: also with rand_max 0 (rand() % 0) */
            if (g_print)
            {
                g_print = 0;
                printf("loops=%d, us=%d\n", n, us);
            }
        }
        return 0;
    }

    cc = 0;
    for (n = 0; n < npkts; n++)
    {
        g_pkt[0] = 0x47;
        g_pkt[1] = TEST_PID_HI;
        g_pkt[2] = TEST_PID_LO;
        g_pkt[3] = 0x10 + cc;
        cc = (cc + 1) & 0xF;
        *(uint32_t *)&g_pkt[4] = n;
        if (pattern == 2)
        {
            for (k = 0; k < TS_PAYLOAD_SIZE; k++)
                g_pkt[TS_PAYLOAD_OFFSET + k] = n;
        }
        else if (pattern == 3)
        {
            for (k = 0; k < TS_PAYLOAD_SIZE; k++)
                g_pkt[TS_PAYLOAD_OFFSET + k] = k + 72;
        }
        else if (pattern == 1)
        {
            for (k = 0; k < TS_PAYLOAD_SIZE; k++)
                g_pkt[TS_PAYLOAD_OFFSET + k] = k;
        }
        for (k = 0; k < TS_PACKET_SIZE / 2; k++)
            *g_reg_ts_fifo = ((uint16_t *)g_pkt)[k];
        if (rand_max != 0)
            rand_delay(rand_max);
        if (g_print)
        {
            g_print = 0;
            printf("pktno=%d\n", n);
        }
    }
    return 0;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* ts_test 0x1000078c */
__do_global_dtors_aux()
/* ts_test 0x10000808 */
call___do_global_dtors_aux()
/* ts_test 0x10000824 */
frame_dummy()
/* ts_test 0x1000086c */
call_frame_dummy()
/* ts_test 0x100010a0 */
__libc_csu_fini()
/* ts_test 0x100010b0 */
__libc_csu_init()
/* ts_test 0x10001348 */
__do_global_ctors_aux()
/* ts_test 0x10001398 */
call___do_global_ctors_aux()
#endif
