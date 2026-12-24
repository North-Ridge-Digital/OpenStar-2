/*
 * twc_api.h - the TWC C library interface the decoder managers use. The library (linked
 * into tsii.x at 0x10032388..0x1003f824, see twclib_map.h) and its headers are
 * reconstructed in src/ppc/apps/davinci; this file only pulls those headers in and adds
 * the one thing they lack: the little-endian helpers of the DM6467 control/status messages.
 *
 * Library calls made by OfflineDecoderMgr / OnlineDecoderMgr:
 *   0x10032524 TWCHostDM6467SetDefaults   0x10032580 TWCHostDM6467Create
 *   0x10033728 TWCTraceCreate             0x10033c40 TWCTraceSetDefaults
 *   0x10033ca8 TWCTraceStart              0x10034100 TWCTraceAttachModule
 *   0x10034288 TWCTracePrintf             0x1003d560 TWCTicks
 *   and the FIFO element interface through the TWCFifo_t function pointers
 *   (Alloc +0x00, Put +0x04, Get +0x08, Free +0x0c).
 */
#ifndef TSII_TWC_API_H
#define TSII_TWC_API_H

#include "TWCHostDM6467.h"
#include "TWCFifo.h"
#include "TWCTrace.h"
#include "TWCTime.h"
#include "TWCDaVinciStartup.h"

/*
 * The control/status messages are little-endian (DSP side). Each decoder-manager unit has
 * its own out-of-line copy of this pair, so they are file-local inlines of a header:
 *   OfflineDecoderMgr.cpp: 0x10019058 (swap) and 0x100190b0 (wrapper)
 *   OnlineDecoderMgr.cpp:  0x1001e2b4 (swap) and 0x1001e30c (wrapper)
 * INFERRED names; bodies as in the binary (shift/mask, no rotates).
 */
static inline unsigned int twcSwap32(unsigned int x)
{
    return (x << 24) | (x >> 24) | ((x & 0xff00) << 8) | ((x & 0xff0000) >> 8);
}

static inline unsigned int twcLe32(unsigned int x)
{
    return twcSwap32(x);
}

#endif /* TSII_TWC_API_H */
