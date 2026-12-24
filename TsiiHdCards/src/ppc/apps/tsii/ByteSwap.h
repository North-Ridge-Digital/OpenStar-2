/*
 * ByteSwap.h - 32-bit byte swap used for the little-endian words exchanged with the x86 host.
 *
 * Reconstructed from tsii.x (stripped, gcc 4.2.2 -O0). Both functions are emitted in the
 * FrameFree.cpp unit: the inline at 0x100296c0 (out of line at -O0) and the extern wrapper at
 * 0x10029718, which BrdConfigMgr calls (0x10029be8). Names INFERRED.
 * PipelineMgr.cpp has its own, differently written, local swap (0x10022160).
 */
#ifndef TSII_BYTESWAP_H
#define TSII_BYTESWAP_H

#include <stdint.h>

namespace tsii {

/* 0x100296c0 */
inline uint32_t swap32(uint32_t v)
{
    return (v << 24) | (v >> 24) | ((v & 0x0000ff00) << 8) | ((v & 0x00ff0000) >> 8);
}

/* 0x10029718: out-of-line entry for other units (defined in FrameFree.cpp) */
uint32_t byteSwap32(uint32_t v);

} // namespace tsii

#endif /* TSII_BYTESWAP_H */
