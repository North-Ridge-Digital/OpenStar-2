/*
 * TWCCond.c - TWCCond_t: a malloc'ed pthread condition variable; TWCCondWait takes a
 * relative timeout in ns (-1 = wait forever), converted to an absolute CLOCK_REALTIME time.
 *
 * Encoder revision: TWCEncServer 0x1000d3e0-0x1000d5a8; copied from the decoder
 * reconstruction (decoder/common/TWCCond.c, DWARF names/locals), "enc:" marks changes.
 */
#include <pthread.h>
#include <stdlib.h>
#include <time.h>

#include "TWCCond.h"

/* dec line 12, 0x1000d164; enc 0x1000d544 (TWCDM6467Server 0x1000b33c); enc: renamed TWCCondCreateNamed, the name is not used */
int TWCCondCreateNamed(TWCCond_t *p, const char *name)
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

/* dec line 38, 0x1000d1ec; enc 0x1000d520 (TWCDM6467Server 0x1000b318) */
void TWCCondSignal(TWCCond_t *p)
{
    pthread_cond_t *cond = p->handle;                                  /* line 40 */

    pthread_cond_signal(cond);
}

/* dec line 51, 0x1000d230; enc 0x1000d418 (TWCDM6467Server 0x1000b210) */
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

/* dec line 104, 0x1000d394; enc 0x1000d3e0 (TWCDM6467Server 0x1000b1d8) */
void TWCCondDestroy(TWCCond_t *p)
{
    pthread_cond_t *cond = p->handle;                                  /* line 106 */

    pthread_cond_destroy(cond);
    free(p->handle);
}
