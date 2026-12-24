/* TWCCache.h - prototypes from the DSP DWARF (TWCCache.c). */
#ifndef TWCCACHE_H
#define TWCCACHE_H
void TWCCacheWbInv(void *ptr, unsigned int bcnt, unsigned int block);
void TWCCacheInv(void *ptr, unsigned int bcnt, unsigned int block);
void TWCCacheWbInvAll(void);
#endif
