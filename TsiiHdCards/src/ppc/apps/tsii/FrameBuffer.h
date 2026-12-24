/*
 * FrameBuffer.h - the card's DMA arena as seen by tsii.x: /dev/ts2pcie mmap()ed once
 * (0x13E00000 bytes from offset 0, MAP_SHARED, read/write) and carved into the three
 * buffer pools of ts2_pcie (src/ppc/modules/ts2_pcie/inc/ts2_pcie_i.h):
 *   +0x00000000  30 x 9 MB rendered frames from the host (TsiiFrame, FRAME_BUFFER_SIZE)
 *   +0x10E00000   3 x 8 MB online-decoder packet buffers (DMA_ONLINE_OFFSET)
 *   +0x12600000   3 x 8 MB offline-decoder MPEG buffers (DMA_OFFLINE_OFFSET)
 * Translation unit 0x1000c130..0x1000c320 (no iostream, no static constructor). The only
 * string is "FrameBuffer mmap failed" (thrown as const char*); file and function names
 * are INFERRED from it.
 */
#ifndef TSII_FRAMEBUFFER_H
#define TSII_FRAMEBUFFER_H

#include <stdint.h>

namespace tsii {
namespace FrameBuffer {

void map(int fd);                       /* throws "FrameBuffer mmap failed" */
void unmap();
uint8_t* frame(int index);              /* host frame slot, 9 MB each */
uint8_t* onlinePacket(int index);       /* 8 MB each; not called in tsii.x */
uint8_t* offlinePacket(int index);      /* 8 MB each */

} // namespace FrameBuffer
} // namespace tsii

#endif /* TSII_FRAMEBUFFER_H */
