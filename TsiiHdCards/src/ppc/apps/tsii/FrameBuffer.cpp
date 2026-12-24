// FrameBuffer.cpp - DMA arena mapping (tsii.x 0x1000c130..0x1000c320). Names INFERRED.
#include <sys/mman.h>
#include "FrameBuffer.h"

namespace tsii {
namespace FrameBuffer {

static int fd_;                 /* 0x1008d28c */
static uint8_t* frames_;        /* 0x1008d290: mapping base = frame 0 */
static uint8_t* online_;        /* 0x1008d294: base + 0x10E00000 */
static uint8_t* offline_;       /* 0x1008d298: base + 0x12600000 */

enum
{
    MAP_SIZE           = 0x13E00000,   /* 30*9 MB + 3*8 MB + 3*8 MB */
    FRAME_SIZE         = 0x900000,
    PACKET_SIZE        = 0x800000,
    ONLINE_OFFSET      = 0x10E00000,
    OFFLINE_OFFSET     = 0x12600000
};

/* 0x1000c130 tsii::FrameBuffer::frame(int) */
uint8_t* frame(int index)
{
    return frames_ + index * FRAME_SIZE;
}

/* 0x1000c174 tsii::FrameBuffer::onlinePacket(int) */
uint8_t* onlinePacket(int index)
{
    return online_ + index * PACKET_SIZE;
}

/* 0x1000c1b0 tsii::FrameBuffer::offlinePacket(int) */
uint8_t* offlinePacket(int index)
{
    return offline_ + index * PACKET_SIZE;
}

/* 0x1000c1ec tsii::FrameBuffer::unmap() */
void unmap()
{
    munmap(frames_, MAP_SIZE);
}

/* 0x1000c22c tsii::FrameBuffer::map(int) */
void map(int fd)
{
    fd_ = fd;
    void* p = mmap(0, MAP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (p == MAP_FAILED)
        throw "FrameBuffer mmap failed";
    frames_ = (uint8_t*)p;
    online_ = (uint8_t*)p + ONLINE_OFFSET;
    offline_ = (uint8_t*)p + OFFLINE_OFFSET;
}

} // namespace FrameBuffer
} // namespace tsii
