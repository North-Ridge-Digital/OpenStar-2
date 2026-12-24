/*
 * TWCMutex.c - TWCMutex_t: a malloc'ed pthread mutex behind an opaque handle.
 *
 * Reconstructed from the decoder TWCDM6467Server (compile unit decoder/common/TWCMutex.c,
 * .text 0x1000cfb4-0x1000d164). Names, prototypes and locals from the DWARF; "line N" is
 * the original declaration line.
 */
#include <pthread.h>
#include <stdlib.h>

#include "TWCMutex.h"

/* line 12, 0x1000cfb4 */
int TWCMutexCreate(TWCMutex_t *p)
{
    pthread_mutex_t *mutex = malloc(sizeof(pthread_mutex_t));          /* line 14 */

    if (pthread_mutex_init(mutex, NULL) != 0)
    {
        free(mutex);
        return -1;
    }
    p->handle = mutex;
    return 0;
}

/* line 39, 0x1000d03c */
int TWCMutexLock(TWCMutex_t *p)
{
    pthread_mutex_t *mutex = p->handle;                                /* line 41 */

    return pthread_mutex_lock(mutex);
}

/* line 52, 0x1000d088 */
int TWCMutexTryLock(TWCMutex_t *p)
{
    pthread_mutex_t *mutex = p->handle;                                /* line 54 */

    return pthread_mutex_trylock(mutex);
}

/* line 65, 0x1000d0d4 */
void TWCMutexUnlock(TWCMutex_t *p)
{
    pthread_mutex_t *mutex = p->handle;                                /* line 67 */

    pthread_mutex_unlock(mutex);
}

/* line 78, 0x1000d118 */
void TWCMutexDestroy(TWCMutex_t *p)
{
    pthread_mutex_t *mutex = p->handle;                                /* line 80 */

    pthread_mutex_destroy(mutex);
    free(mutex);
}
