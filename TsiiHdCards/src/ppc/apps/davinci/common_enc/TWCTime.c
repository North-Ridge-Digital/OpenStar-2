/*
 * TWCTime.c - time helpers: TWCTicks is CLOCK_MONOTONIC in ns, TWCSleep a nanosleep.
 *
 * Reconstructed from the decoder TWCDM6467Server (decoder/common/TWCTime.c,
 * .text 0x1000dc38-0x1000ddcc); names and locals from the DWARF. Encoder revision
 * (TWCEncServer 0x10009934-0x10009a18): the same code.
 */
#include <time.h>

#include "TWCTime.h"

/* dec line 16, 0x1000dc38; enc 0x10009934 (TWCDM6467Server 0x1000772c) */
void TWCTimeInit(void)
{
}

/* dec line 19, 0x1000dc54; enc 0x10009994 (TWCDM6467Server 0x1000778c) */
void TWCSleep(unsigned long long ns)
{
    struct timespec ts;                                                /* line 20 */

    ts.tv_sec = ns / 1000000000;
    ts.tv_nsec = ns % 1000000000;
    nanosleep(&ts, NULL);
}

/* dec line 27, 0x1000dcf8; enc 0x10009938 (TWCDM6467Server 0x10007730) */
unsigned long long TWCTicks(void)
{
    unsigned long long retval;                                         /* line 28 */
    struct timespec ts;                                                /* line 29 */

    clock_gettime(CLOCK_MONOTONIC, &ts);
    retval = ts.tv_sec * 1000000000LL + ts.tv_nsec;
    return retval;
}
