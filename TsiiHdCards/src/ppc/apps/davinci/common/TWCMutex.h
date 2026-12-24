/*
 * TWCMutex.h - mutex wrapper of the TWC common library (I2HD/decoder/common).
 * Types from the DWARF of the decoder TWCDM6467Server (decl lines given as "line N").
 */
#ifndef TWCMUTEX_H
#define TWCMUTEX_H

#ifdef __cplusplus
extern "C" {
#endif

/* line 18 */
struct TWCMutex_s {
    void *handle;                       /* pthread_mutex_t *, malloc'ed by TWCMutexCreate */
};
typedef struct TWCMutex_s TWCMutex_t;   /* line 20 */

int  TWCMutexCreate(TWCMutex_t *p);
int  TWCMutexLock(TWCMutex_t *p);
int  TWCMutexTryLock(TWCMutex_t *p);
void TWCMutexUnlock(TWCMutex_t *p);
void TWCMutexDestroy(TWCMutex_t *p);

#ifdef __cplusplus
}
#endif
#endif
