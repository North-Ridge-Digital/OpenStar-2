/*
 * TWCCond.h - condition variable wrapper of the TWC common library.
 */
#ifndef TWCCOND_H
#define TWCCOND_H

#include "TWCMutex.h"

#ifdef __cplusplus
extern "C" {
#endif

/* line 20 */
struct TWCCond_s {
    void *handle;                       /* pthread_cond_t * */
};
typedef struct TWCCond_s TWCCond_t;     /* line 22 */

/* enc: TWCCondCreate replaced by TWCCondCreateNamed (0x1000d544; the name is unused) */
int  TWCCondCreateNamed(TWCCond_t *p, const char *name);
void TWCCondSignal(TWCCond_t *p);
int  TWCCondWait(TWCCond_t *p, TWCMutex_t *m, long long waitNs);
void TWCCondDestroy(TWCCond_t *p);

#ifdef __cplusplus
}
#endif
#endif
