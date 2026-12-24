/*
 * TWCMemory.h - tracked allocator of the TWC common library (TWCMemory.c).
 */
#ifndef TWCMEMORY_H
#define TWCMEMORY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void  TWCMemoryInit(void);
void  TWCMemoryDump(void);
int   TWCMemoryCheck(void);
void  TWCMemoryDestroy(void);
void *TWCMalloc(size_t nmemb, size_t size, size_t boundary, char *file, int line);
void *TWCSegMalloc(size_t nmemb, size_t size, size_t boundary, int segid, char *file, int line);
void  TWCSegFree(void *ptr, int segid, char *file, int line);
void  TWCFree(void *ptr, char *file, int line);

#ifdef __cplusplus
}
#endif
#endif
