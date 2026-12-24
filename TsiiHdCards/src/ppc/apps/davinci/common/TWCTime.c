/*
 * TWCTime.c - time helpers: TWCTicks is CLOCK_MONOTONIC in ns, TWCSleep a nanosleep.
 *
 * Reconstructed from the decoder TWCDM6467Server (decoder/common/TWCTime.c,
 * .text 0x1000dc38-0x1000ddcc); names and locals from the DWARF.
 */
#include <time.h>

#include "TWCTime.h"

/* line 16, 0x1000dc38 */
void TWCTimeInit(void)
{
}

/* line 19, 0x1000dc54 */
void TWCSleep(unsigned long long ns)
{
    struct timespec ts;                                                /* line 20 */

    ts.tv_sec = ns / 1000000000;
    ts.tv_nsec = ns % 1000000000;
    nanosleep(&ts, NULL);
}

/* line 27, 0x1000dcf8 */
unsigned long long TWCTicks(void)
{
    unsigned long long retval;                                         /* line 28 */
    struct timespec ts;                                                /* line 29 */

    clock_gettime(CLOCK_MONOTONIC, &ts);
    retval = ts.tv_sec * 1000000000LL + ts.tv_nsec;
    return retval;
}
