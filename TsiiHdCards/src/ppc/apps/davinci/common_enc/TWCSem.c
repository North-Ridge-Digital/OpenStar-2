/*
 * TWCSem.c - TWCSem_t: a POSIX semaphore, unnamed (sem_init, process-private) when no name
 * is given, otherwise named (sem_open). For a named semaphore count == 0 means "create"
 * (O_CREAT | O_RDWR, mode 0700, initial value 0; the creator unlinks it on destroy) and
 * count != 0 means "open the existing one" (O_RDWR).
 *
 * Encoder revision: TWCEncServer 0x1000d5a8-0x1000d8a8 (= encoder TWCDM6467Server - 0x2208).
 * Copied from the decoder reconstruction (decoder/common/TWCSem.c, DWARF names/locals);
 * changes from the encoder code are marked "enc:". The encoder's TWCSemCreateNamed has no
 * memset call (all four fields are stored; gcc removed the dead memset or it is gone).
 */
#include <errno.h>
#include <fcntl.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "TWCSem.h"

/* line 14, size 0x10 */
struct _semProp_s {
    sem_t *sem;
    int shared;                         /* named */
    char *name;
    int creator;
};
typedef struct _semProp_s _semProp_t;   /* line 20 */

/* dec line 26, 0x1000d7bc; enc 0x1000d778 (TWCDM6467Server 0x1000b570); enc: renamed TWCSemCreateNamed, name const */
int TWCSemCreateNamed(TWCSem_t *p, int count, const char *name)
{
    _semProp_t *sem = malloc(sizeof(_semProp_t));                      /* line 28 */

    memset(sem, 0, sizeof(_semProp_t));
    sem->name = (char *)name;
    sem->creator = (count == 0);
    sem->shared = (name != NULL);
    if (sem->shared)
    {
        if (count == 0)
            sem->sem = sem_open(sem->name, O_CREAT | O_RDWR, 0700, 0);
        else
            sem->sem = sem_open(name, O_RDWR);
        /* INFERRED: compares with NULL, not SEM_FAILED (as the original does) */
        if (sem->sem == NULL)
        {
            perror(NULL);
            free(sem);
            p->handle = NULL;
            return -1;
        }
    }
    else
    {
        sem->sem = malloc(sizeof(sem_t));
        if (sem_init(sem->sem, 0, count) != 0)
        {
            perror(NULL);
            free(sem->sem);
            free(sem);
            p->handle = NULL;
            return -1;
        }
    }
    p->handle = sem;
    return 0;
}

/* dec line 86, 0x1000d980; enc 0x1000d750 (TWCDM6467Server 0x1000b548) */
void TWCSemPost(TWCSem_t *p)
{
    _semProp_t *sem = p->handle;                                       /* line 88 */

    sem_post(sem->sem);
}

/* dec line 100, 0x1000d9cc; enc 0x1000d61c (TWCDM6467Server 0x1000b414): waitNs relative, -1 = forever; retries on EINTR */
int TWCSemPend(TWCSem_t *p, long long waitNs)
{
    int retval;                                                        /* line 102 */
    _semProp_t *sem = p->handle;                                       /* line 103 */

    if (waitNs == -1)
    {
        retval = 0;
        while (sem_wait(sem->sem) != 0)
        {
            if (errno != EINTR)
                return -1;
        }
        return retval;
    }
    else
    {
        struct timespec ts;                                            /* line 120 */
        unsigned long long curns;                                      /* line 121 */

        clock_gettime(CLOCK_REALTIME, &ts);
        curns = ts.tv_nsec + waitNs;
        ts.tv_sec += curns / 1000000000;
        ts.tv_nsec = curns % 1000000000;
        do
            retval = sem_timedwait(sem->sem, &ts);
        while (retval != 0 && errno == EINTR);
        return retval;
    }
}

/* dec line 176, 0x1000db90; enc 0x1000d5a8 (TWCDM6467Server 0x1000b3a0) */
void TWCSemDestroy(TWCSem_t *p)
{
    _semProp_t *sem = p->handle;                                       /* line 178 */

    if (p->handle == NULL)
        return;
    if (sem->shared)
    {
        sem_close(sem->sem);
        if (sem->creator)
            sem_unlink(sem->name);
    }
    else
    {
        sem_destroy(sem->sem);
        free(sem->sem);                 /* enc: new (the decoder leaked the sem_t) */
    }
    free(sem);
}
