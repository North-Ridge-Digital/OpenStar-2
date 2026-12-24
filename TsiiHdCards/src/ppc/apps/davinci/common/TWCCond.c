/*
 * TWCCond.c - TWCCond_t: a malloc'ed pthread condition variable; TWCCondWait takes a
 * relative timeout in ns (-1 = wait forever), converted to an absolute CLOCK_REALTIME time.
 *
 * Reconstructed from the decoder TWCDM6467Server (decoder/common/TWCCond.c,
 * .text 0x1000d164-0x1000d3e8); names and locals from the DWARF.
 */
#include <pthread.h>
#include <stdlib.h>
#include <time.h>

#include "TWCCond.h"

/* line 12, 0x1000d164 */
int TWCCondCreate(TWCCond_t *p)
{
    pthread_cond_t *cond = malloc(sizeof(pthread_cond_t));             /* line 14 */

    if (pthread_cond_init(cond, NULL) != 0)
    {
        free(cond);
        return -1;
    }
    p->handle = cond;
    return 0;
}

/* line 38, 0x1000d1ec */
void TWCCondSignal(TWCCond_t *p)
{
    pthread_cond_t *cond = p->handle;                                  /* line 40 */

    pthread_cond_signal(cond);
}

/* line 51, 0x1000d230 */
int TWCCondWait(TWCCond_t *p, TWCMutex_t *m, long long waitNs)
{
    pthread_cond_t *cond = p->handle;                                  /* line 53 */
    pthread_mutex_t *mutex = m->handle;                                /* line 54 */

    if (waitNs == -1)
        return pthread_cond_wait(cond, mutex);
    else
    {
        struct timespec ts;                                            /* line 64 */
        unsigned long long curns;                                      /* line 65 */

        clock_gettime(CLOCK_REALTIME, &ts);
        curns = ts.tv_nsec + waitNs;
        ts.tv_sec += curns / 1000000000;
        ts.tv_nsec = curns % 1000000000;
        return pthread_cond_timedwait(cond, mutex, &ts);
    }
}

/* line 104, 0x1000d394 */
void TWCCondDestroy(TWCCond_t *p)
{
    pthread_cond_t *cond = p->handle;                                  /* line 106 */

    pthread_cond_destroy(cond);
    free(p->handle);
}
