/*
 * TWCCache.c (DaVinci ARM) - cache maintenance hooks.  On the DSP (TWCCache.c lines 6..24 in the
 * DSP DWARF) they call BCACHE_wbInv/BCACHE_inv/BCACHE_wbInvAll; the ARM build compiles them to
 * empty functions (captest 0x146b0, 0x146b4, 0x146b8: a single "bx lr" each): CMEM buffers used
 * for GPP<->DSP exchange are mapped uncached on the ARM, so nothing to do (INFERRED rationale).
 */
#include "TWCCache.h"

void TWCCacheWbInv(void *ptr, unsigned int bcnt, unsigned int block) { }    /* 0x146b0 */
void TWCCacheInv(void *ptr, unsigned int bcnt, unsigned int block) { }      /* 0x146b4 */
void TWCCacheWbInvAll(void) { }                                             /* 0x146b8 */
