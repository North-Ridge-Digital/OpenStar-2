/*
 * TWCSem.h - counting semaphore wrapper (POSIX sem_t, optionally named/shared).
 */
#ifndef TWCSEM_H
#define TWCSEM_H

#ifdef __cplusplus
extern "C" {
#endif

/* line 18 */
struct TWCSem_s {
    void *handle;                       /* _semProp_t * (TWCSem.c) */
};
typedef struct TWCSem_s TWCSem_t;       /* line 20 */

/* enc: TWCSemCreate replaced by TWCSemCreateNamed (0x1000d778) */
int  TWCSemCreateNamed(TWCSem_t *p, int count, const char *name);
void TWCSemPost(TWCSem_t *p);
int  TWCSemPend(TWCSem_t *p, long long waitNs);
void TWCSemDestroy(TWCSem_t *p);

#ifdef __cplusplus
}
#endif
#endif
