/*
 * composite_thread.cpp -- reconstructed from dispatcher.arm 6.15.0.5692 (0xEA40 .. 0x10E6C).
 * See composite_thread.h. Assert lines 0x6B, 0x114, 0x1AC, 0x1B2 are reproduced.
 *
 * Hardware (DM814x physical addresses, mapped through /dev/mem):
 *   CC_REGS_PHYS 0x48105E00  INFERRED: HDVPSS SD VENC closed-caption block (mapped page
 *                            0x48105000 + 0xE00): +0x80 status (bit 0 = overflow),
 *                            +0x84 control (|= 0x20 enables CC), +0x124 = 0x8001 CC line
 *                            setup, +0x128 CC data (byte pair, first byte in bits 15..8).
 *   GPIO0 0x48032000         +0x134 GPIO_OE, +0x190 GPIO_CLEARDATAOUT, +0x194 GPIO_SETDATAOUT
 *                            bits 18+19 (0x000C0000): bypass relay (set = card output on air,
 *                            clear = hardware bypass); bit 25 (0x02000000): GPI / contact
 *                            closure output.
 * Video: /dev/video3 (ti81xxvo, SD VENC composite output), V4L2 output, 720x480 YUYV,
 * interlaced, SMPTE170M, 10 mmap buffers, frames copied in by memcpy.
 *
 * Original behaviour kept: the /dev/mem descriptors of init_cc/init_relay are never closed;
 * "ioctl FIDIOC_S_FMT" typo; the size check compares sizeimage with 518400 (720*480*1.5)
 * although the format is YUYV (691200 bytes); the drop logic hands dropped frames back to
 * the main thread without displaying them; the log stream is never opened.
 */
#include "composite_thread.h"

#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <linux/videodev2.h>
#include <iostream>
#include <string>

#define CC_REGS_PHYS        0x48105E00
#define GPIO0_PHYS          0x48032000
#define GPIO_OE             0x134
#define GPIO_CLEARDATAOUT   0x190
#define GPIO_SETDATAOUT     0x194
#define RELAY_BITS          0x000C0000
#define CONTACT_CLOSURE_BIT 0x02000000
#define TWC_DMA_BUFFER_SIZE 0x05FC0000      /* mmap size of /dev/twc_dma: 139 TsiiFrames */

extern int time_offset;                     /* dispatcher.cpp: host time - card time */

static std::string video_device("/dev/video3");
static const unsigned num_output_buffers = 10;
static bool contact_closure_state;          /* 0x1EFE0 */

/* Frames queued before playout starts, and the depth kept after a drop request. */
static const unsigned preroll_frames = 70;

/* @0xEDEC */
void copy_video(const void *src, void *dest)
{
    memcpy(dest, src, VIDEO_FRAME_SIZE);
}

/* "HH:MM:SS: " prefix in host local time. */
/* @0xF50C */
std::ostream &timestamp()
{
    char buf[32];
    time_t now = time(NULL) + time_offset;
    strftime(buf, sizeof(buf), "%H:%M:%S", localtime(&now));
    std::cout << buf << ": ";
    return std::cout;
}









/* @0x1017C */
void composite_thread::call_in_loop()
{
    if (drop_request) {
        drop_request = false;
        unsigned depth = to_thread_depth();
        if (depth > preroll_frames) {
            unsigned n = depth - preroll_frames;
            std::cout << "Dropping " << n << " frames" << std::endl;
            for (unsigned i = 0; i < n; i++) {
                void *msg = recv_to_thread(false);
                if (msg)
                    send_from_thread(msg, true);
            }
            std::cout << "Done dropping" << std::endl;
        }
    }
    if (frames_displayed != 0 || to_thread_depth() >= preroll_frames) {
        unsigned *msg = (unsigned *)recv_to_thread(false);
        if (msg != NULL) {
            ++frames_displayed;
            unsigned depth = to_thread_depth();
            if (depth > max_depth)
                max_depth = depth;
            if (depth < min_depth)
                min_depth = depth;
            if ((frames_displayed & 0x7FFF) == 0)
                timestamp() << "queue depths " << min_depth << " " << depth << " " << max_depth << std::endl;
            unsigned index = *msg;
            assert(index < (0x05FC0000 / sizeof(TsiiFrame)));
            TsiiFrame *frame = (TsiiFrame *)(dma_buffers + sizeof(TsiiFrame) * index);
            display_frame(frame->video);
            add_aud((const int32_t *)frame->audio, frame->header.user.audioSize);
            add_sap((const int32_t *)frame->sap, frame->header.user.sapSize);
            handle_cc(&frame->header.user.cc);
            handle_gpi(&frame->header.user.gpi);
            relay_on();
            send_from_thread(msg, true);                /* back to twc_main: frame released */
        } else {
            relay_off();
            std::cout << "Frame underrun" << std::endl;
            ++underruns;
            max_depth = 0;
            min_depth = 1000000;
            frames_displayed = 0;
            cc_count = 0;
            gpi_count = 0;
            display_frame(empty_frame);
        }
        return;
    }
    /* pre-roll */
    display_frame(empty_frame);
    usleep(1000);
}

/* @0xEA40 */
void composite_thread::request_drop()
{
    drop_request = true;
}

/* @0xEA54 */
unsigned composite_thread::frames_displayed_count()
{
    return frames_displayed;
}

/* @0xEA64 */
unsigned composite_thread::underrun_count()
{
    return underruns;
}

/* @0xEA74 */
bool composite_thread::is_bypassed()
{
    return frames_displayed == 0;
}

/* AUD: 32-bit stereo samples from the frame, top 16 bits kept. */
/* @0xEA8C */
int composite_thread::add_aud(const int32_t *samples, int count)
{
    int n = 2 * count;
    int wrap = aud_wr + n - AUD_RING_SAMPLES;
    aud_busy = true;
    if (wrap < 0) {
        for (int i = 0; i < n; i++)
            aud_buffer[aud_wr + i] = samples[i] >> 16;
        aud_wr = wrap + AUD_RING_SAMPLES;
    } else {
        int first = n - wrap;
        for (int i = 0; i < first; i++)
            aud_buffer[aud_wr + i] = samples[i] >> 16;
        for (int i = 0; i < wrap; i++)
            aud_buffer[i] = samples[first + i] >> 16;
        aud_wr = wrap;
        aud_page++;
    }
    aud_busy = false;
    return 0;
}

/* SAP: mono duplicated in L&R in the frame; the left channel's top 16 bits are kept. */
/* @0xEBB0 */
int composite_thread::add_sap(const int32_t *samples, int count)
{
    unsigned wr = sap_wr;
    int wrap = wr + count - SAP_RING_SAMPLES;
    sap_busy = true;
    if (wrap < 0) {
        for (int i = 0; i < count; i++)
            sap_buffer[sap_wr + i] = samples[2 * i] >> 16;
        sap_wr = wr + count;
    } else {
        int first = SAP_RING_SAMPLES - wr;
        for (int i = 0; i < first; i++)
            sap_buffer[sap_wr + i] = samples[2 * i] >> 16;
        for (int i = 0; i < wrap; i++)
            sap_buffer[i] = samples[2 * (first + i)] >> 16;
        sap_wr = wrap;
        sap_page++;
    }
    sap_busy = false;
    return 0;
}

/* @0xECEC */
void composite_thread::relay_on()
{
    gpio_regs[GPIO_SETDATAOUT / 4] = RELAY_BITS;
}

/* @0xF598 */
void composite_thread::relay_off()
{
    gpio_regs[GPIO_CLEARDATAOUT / 4] = RELAY_BITS;
    std::cout << "Relay off" << std::endl;
}

/* @0xFCB4 */
void composite_thread::contact_closure_on()
{
    gpio_regs[GPIO_SETDATAOUT / 4] = CONTACT_CLOSURE_BIT;
    if (!contact_closure_state)
        std::cout << "Contact closure on" << std::endl;
    contact_closure_state = true;
}

/* @0xFA24 */
void composite_thread::contact_closure_off()
{
    gpio_regs[GPIO_CLEARDATAOUT / 4] = CONTACT_CLOSURE_BIT;
    if (contact_closure_state)
        std::cout << "Contact closure off" << std::endl;
    contact_closure_state = false;
}

/* @0xFDC0 */
void composite_thread::handle_gpi(const TsiiUserFrameGpi *gpi)
{
    if (gpi->isValid) {
        ++gpi_count;
        if (gpi->gpiBits)
            contact_closure_on();
        else
            contact_closure_off();
    }
}

/* @0xFDF4 */
void composite_thread::handle_cc(const TsiiUserFrameCc *cc)
{
    if (cc->isValid) {
        if (read_cc_reg(0x80) & 1) {
            ++cc_overflows;
            std::cout << "CC overflow" << std::endl;
        } else {
            ++cc_count;
            write_cc_reg(0x128, cc->ccData[1] | (cc->ccData[0] << 8));
        }
    }
}


/* @0xFF38 */
void composite_thread::display_frame(const void *video)
{
    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    buf.memory = V4L2_MEMORY_MMAP;
    if (ioctl(video_fd, VIDIOC_DQBUF, &buf) < 0) {
        perror("ioctl VIDIOC_DQBUF");
        std::cerr << "FAILED to dequeue video buffer" << std::endl;
        return;
    }
    assert(buf.index < num_output_buffers);
    copy_video(video, video_buffers[buf.index]);
    if (ioctl(video_fd, VIDIOC_QBUF, &buf) < 0) {
        perror("ioctl VIDIOC_QBUF");
        std::cerr << "FAILED to queue video buffer" << std::endl;
    }
}

/* @0x10534 */
int composite_thread::init_composite()
{
    std::cout << "composite_thread::init_composite" << std::endl;
    std::cout.flush();
    frames_displayed = 0;
    underruns = 0;
    empty_frame = new uint8_t[VIDEO_FRAME_SIZE];
    if (empty_frame == NULL) {
        std::cerr << "Failed to allocate empty frame" << std::endl;
        return -1;
    }
    memset(empty_frame, 128, VIDEO_FRAME_SIZE);

    video_fd = open(video_device.c_str(), O_RDWR);
    if (video_fd < 0) {
        perror("open video");
        fflush(stdout);
        fflush(stderr);
        std::cerr << "Failed to open " << video_device << std::endl;
        return -1;
    }

    struct v4l2_capability cap;
    if (ioctl(video_fd, VIDIOC_QUERYCAP, &cap) < 0) {
        perror("ioctl VIDIOC_QUERYCAP");
        return -1;
    }
    if (!(cap.capabilities & V4L2_CAP_STREAMING)) {
        std::cerr << "Video device does not support streaming" << std::endl;
        return -1;
    }

    struct v4l2_format fmt;
    fmt.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    if (ioctl(video_fd, VIDIOC_G_FMT, &fmt) < 0) {
        perror("ioctl VIDIOC_G_FMT");
        return -1;
    }
    fmt.fmt.pix.width = VIDEO_FRAME_W;
    fmt.fmt.pix.height = VIDEO_FRAME_H;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    fmt.fmt.pix.field = V4L2_FIELD_INTERLACED;
    fmt.fmt.pix.colorspace = V4L2_COLORSPACE_SMPTE170M;
    if (ioctl(video_fd, VIDIOC_S_FMT, &fmt) < 0) {
        perror("ioctl FIDIOC_S_FMT");
        return -1;
    }
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    if (ioctl(video_fd, VIDIOC_G_FMT, &fmt) < 0) {
        perror("ioctl VIDIOC_G_FMT");
        return -1;
    }
    if (fmt.fmt.pix.sizeimage < 518400u) {
        std::cerr << "Expected frame size " << 518400u << ", but got ";
        std::cerr << fmt.fmt.pix.sizeimage << std::endl;
        return -1;
    }
    if (fmt.fmt.pix.colorspace != V4L2_COLORSPACE_SMPTE170M)
        std::cerr << "Expected colorspace " << (unsigned)V4L2_COLORSPACE_SMPTE170M << ", but got "
                  << (unsigned)fmt.fmt.pix.colorspace << std::endl;
    std::cout << "Bytes per line " << fmt.fmt.pix.bytesperline << std::endl;

    struct v4l2_requestbuffers req;
    req.count = num_output_buffers;
    req.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    req.memory = V4L2_MEMORY_MMAP;
    if (ioctl(video_fd, VIDIOC_REQBUFS, &req) < 0) {
        perror("ioctl VIDIOC_REQBUFS");
        return -1;
    }
    if (req.count != num_output_buffers) {
        std::cerr << "Requested " << num_output_buffers << ", but got ";
        std::cerr << req.count << std::endl;
        return -1;
    }
    for (unsigned i = 0; i < num_output_buffers; i++) {
        struct v4l2_buffer buf;
        memset(&buf, 0, sizeof(buf));
        buf.index = i;
        buf.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
        buf.memory = V4L2_MEMORY_MMAP;
        if (ioctl(video_fd, VIDIOC_QUERYBUF, &buf) < 0) {
            perror("ioctl VIDIOC_QUERYBUF");
            return -1;
        }
        video_buffers[i] = mmap(NULL, buf.length, PROT_READ | PROT_WRITE, MAP_SHARED, video_fd, buf.m.offset);
        if (video_buffers[i] == MAP_FAILED) {
            std::cerr << "Failed to map video output buffer" << std::endl;
            return -1;
        }
        memset(video_buffers[i], 128, buf.length);
        if (ioctl(video_fd, VIDIOC_QBUF, &buf) < 0) {
            perror("ioctl VIDIOC_QBUF");
            return -1;
        }
    }
    int type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    if (ioctl(video_fd, VIDIOC_STREAMON, &type) < 0) {
        perror("ioctl VIDIOC_STREAMON");
        return -1;
    }
    return 0;
}

/* @0xF684 */
int composite_thread::init_cc()
{
    std::cout << "Initialize CC" << std::endl;
    std::cout.flush();
    cc_overflows = 0;
    int fd = open("/dev/mem", O_RDWR);
    if (fd < 0) {
        perror("open /dev/mem");
        return -1;
    }
    std::cout << "Mapping physical 0x" << std::hex << (unsigned long)CC_REGS_PHYS << std::dec << std::endl;
    std::cout.flush();
    cc_regs = (volatile uint8_t *)mmap(NULL, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, CC_REGS_PHYS & ~0xFFF);
    std::cout << "cc_regs 0x" << std::hex << (unsigned long)cc_regs << std::dec << std::endl;
    if (cc_regs == MAP_FAILED) {
        perror("mmap CC regs");
        return -1;
    }
    cc_regs += CC_REGS_PHYS & 0xFFF;
    write_cc_reg(0x84, read_cc_reg(0x84) | 0x20);
    write_cc_reg(0x124, 0x8001);
    return 0;
}











/* @0xEDB0 */
void composite_thread::write_cc_reg(unsigned int reg, uint32_t value)
{
    assert(cc_regs != 0);
    *(volatile uint32_t *)(cc_regs + reg) = value;
}
/* @0xED68 */
uint32_t composite_thread::read_cc_reg(unsigned int reg)
{
    assert(cc_regs != 0);
    return *(volatile uint32_t *)(cc_regs + reg);
}

/* @0xFB30 */
int composite_thread::init_relay()
{
    std::cout << "Initialize relay" << std::endl;
    std::cout.flush();
    int fd = open("/dev/mem", O_RDWR);
    if (fd < 0) {
        perror("open /dev/mem");
        return -1;
    }
    gpio_regs = (volatile uint32_t *)mmap(NULL, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, GPIO0_PHYS);
    if (gpio_regs == MAP_FAILED) {
        perror("mmap relay regs");
        return -1;
    }
    relay_off();
    contact_closure_off();
    gpio_regs[GPIO_OE / 4] &= ~(RELAY_BITS | CONTACT_CLOSURE_BIT);
    return 0;
}

/* @0x10C9C */
int composite_thread::setup(void *arg)
{
    std::cout << "composite_thread::setup pid " << getpid() << std::endl;
    std::cout.flush();
    min_depth = 1000000;
    dma_buffers = (uint8_t *)arg;
    sap_page = 0;
    drop_request = false;
    frames_displayed = 0;
    cc_count = 0;
    gpi_count = 0;
    max_depth = 0;
    aud_wr = 0;
    sap_wr = 0;
    aud_page = 0;
    if (init_cc() != 0) {
        std::cerr << "FAILED to init CC" << std::endl;
        return -1;
    }
    if (init_relay() != 0) {
        std::cerr << "FAILED to init relay" << std::endl;
        return -1;
    }
    return init_composite();
}

/* Base and complete constructors are one function in the original (0xF084). */
/* @0xF084 */
composite_thread::composite_thread(void *dma_buffers, int priority)
    : twc_thread("Composite", priority, dma_buffers, 140, 140)
{
    std::cout << "composite_thread constructor" << std::endl;
    std::cout.flush();
}

/* D1 and D0 (deleting variant without the delete: never deleted) are identical. */
/* @0xEE04 @0xEF44 */
composite_thread::~composite_thread()
{
}
