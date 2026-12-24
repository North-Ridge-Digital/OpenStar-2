/* composite_thread.cpp - reconstructed from test_composite.arm.
 *
 * dispatcher.arm carries its own copy of this translation unit (strings at
 * dispatcher.strings.txt 0x15528..0x159B8); the two versions may differ.
 *
 * Hardware (DM814x):
 *   GPIO0 0x48032000 (one 4 KB page): OE +0x134, CLEARDATAOUT +0x190, SETDATAOUT +0x194.
 *     bits 18|19 (0x000C0000) = output relay, bit 25 (0x02000000) = contact-closure output.
 *     (bypass.arm drives the same bits 18|19; INFERRED: set = card output on line, clear = bypass.)
 *   SD_VENC 0x48105000 page, register block at +0xE00 (0x48105E00, the block prcm_config_app.arm
 *     'c' programs for CVBS):  +0x80 status (bit 0 = CC overflow), +0x84 control (|= 0x20),
 *     +0x124 (= 0x8001), +0x128 closed-caption byte pair (byte1 << 8 | byte2).
 *     INFERRED: line-21 closed caption encoder; saColorBarEnable.arm writes the same registers.
 *   /dev/video3: V4L2 output (HDVPSS SD/composite display), 720x480 YUYV interlaced, 10 buffers.
 *
 * Assert line numbers are reproduced with `#line`.
 */
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#include <iostream>
#include <string>

#include "composite_thread.h"
#include "tsii_frame.h"

#define GPIO0_PHYS          0x48032000
#define GPIO_OE             (0x134 / 4)
#define GPIO_CLEARDATAOUT   (0x190 / 4)
#define GPIO_SETDATAOUT     (0x194 / 4)
#define RELAY_BITS          0x000C0000   /* GPIO0[19:18] */
#define CONTACT_BIT         0x02000000   /* GPIO0[25] */

#define VENC_PHYS           0x48105000u
#define CC_OFFSET           0xE00u
#define CC_STATUS           0x80
#define CC_CTRL             0x84
#define CC_CTRL2            0x124
#define CC_DATA             0x128

static const unsigned int num_output_buffers = 10;          /* 0xAFC4 assert, 0xB9A8 REQBUFS */
static const unsigned int expected_frame_size = 518400;     /* 0xB83C: 0x7E900 */
static const unsigned int expected_colorspace = V4L2_COLORSPACE_SMPTE170M;   /* 1 */

static std::string video_device("/dev/video3");             /* 0x168E0, built by 0x9D90 */
static bool contact_closure_state;                          /* 0x168E4 (shared by all instances) */

/* @0x9ACC */
void composite_thread::request_drop()
{
    drop_request = true;
}

/* @0x9AE0 */
unsigned int composite_thread::get_frame_count()
{
    return frames;
}

/* @0x9AF0 */
unsigned int composite_thread::get_underruns()
{
    return underruns;
}

/* @0x9B00 */
bool composite_thread::no_frames()
{
    return frames == 0;
}

/* Copies the high 16 bits of count stereo 32-bit samples into the 64K-entry ring.
 * The ring is never read in this binary (no audio output is opened). */
/* @0x9B18 */
int composite_thread::write_audio1(const int32_t *samples, int count)
{
    int over = audio1_wr + 2 * count - AUDIO1_RING;
    audio1_busy = true;
    if (over < 0) {
        for (int i = 0; i < 2 * count; i++)
            audio1[audio1_wr + i] = samples[i] >> 16;
        audio1_wr = over + AUDIO1_RING;
    } else {
        int n = 2 * count - over;
        for (int i = 0; i < n; i++)
            audio1[audio1_wr + i] = samples[i] >> 16;
        for (int i = 0; i < over; i++)
            audio1[i] = samples[n + i] >> 16;
        audio1_wr = over;
        audio1_wraps++;
    }
    audio1_busy = false;
    return 0;
}

/* Same for the 32K-entry ring, taking only the first channel of each 32-bit pair. */
/* @0x9C3C */
int composite_thread::write_audio2(const int32_t *samples, int count)
{
    int end = count + audio2_wr;
    int over = end - AUDIO2_RING;
    audio2_busy = true;
    if (over < 0) {
        for (int i = 0; i < count; i++)
            audio2[audio2_wr + i] = samples[2 * i] >> 16;
        audio2_wr = end;
    } else {
        int n = AUDIO2_RING - audio2_wr;
        for (int i = 0; i < n; i++)
            audio2[audio2_wr + i] = samples[2 * i] >> 16;
        for (int i = 0; i < over; i++)
            audio2[i] = samples[2 * (n + i)] >> 16;
        audio2_wr = over;
        audio2_wraps++;
    }
    audio2_busy = false;
    return 0;
}

/* @0x9D78 */
void composite_thread::relay_on()
{
    relay_regs[GPIO_SETDATAOUT] = RELAY_BITS;
}

/* @0x9DF4 */
uint32_t composite_thread::read_cc_reg(unsigned int reg)
{
#line 434 "composite_thread.cpp"
    assert(cc_regs != 0);
    return *(volatile uint32_t *)(cc_regs + reg);
}

/* @0x9E3C */
void composite_thread::write_cc_reg(unsigned int reg, uint32_t value)
{
#line 428 "composite_thread.cpp"
    assert(cc_regs != 0);
    *(volatile uint32_t *)(cc_regs + reg) = value;
}

/* INFERRED name; a plain function (no this), called only from display_frame */
/* @0x9E78 */
void copy_video_frame(const void *src, void *dst)
{
    memcpy(dst, src, TSII_VIDEO_BYTES);
}

/* @0x9E90 @0x9FD0 */
composite_thread::~composite_thread()
{
}

/* @0xA110 */
composite_thread::composite_thread(void *video_bufs, int priority)
    : twc_thread("Composite", priority, video_bufs, 140, 140)
{
    std::cout << "composite_thread constructor" << std::endl;
    std::cout.flush();
}

/* @0xA598 */
std::ostream &timestamp()
{
    char buf[32];
    time_t now = time(NULL) + time_offset;
    strftime(buf, sizeof(buf), "%H:%M:%S", localtime(&now));
    std::cout << buf << ": ";
    return std::cout;
}

/* @0xA624 */
void composite_thread::relay_off()
{
    relay_regs[GPIO_CLEARDATAOUT] = RELAY_BITS;
    std::cout << "Relay off" << std::endl;
}

/* The /dev/mem descriptor is never closed. */
/* @0xA710 */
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
    std::cout << "Mapping physical 0x" << std::hex << (VENC_PHYS + CC_OFFSET) << std::dec << std::endl;
    std::cout.flush();
    cc_regs = (uint32_t)mmap(NULL, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, VENC_PHYS);
    std::cout << "cc_regs 0x" << std::hex << cc_regs << std::dec << std::endl;
    if (cc_regs == (uint32_t)MAP_FAILED) {
        perror("mmap CC regs");
        return -1;
    }
    cc_regs += CC_OFFSET;
    write_cc_reg(CC_CTRL, read_cc_reg(CC_CTRL) | 0x20);
    write_cc_reg(CC_CTRL2, 0x8001);
    return 0;
}

/* @0xAAB0 */
void composite_thread::contact_closure_off()
{
    relay_regs[GPIO_CLEARDATAOUT] = CONTACT_BIT;
    if (contact_closure_state)
        std::cout << "Contact closure off" << std::endl;
    contact_closure_state = false;
}

/* The /dev/mem descriptor is never closed. */
/* @0xABBC */
int composite_thread::init_relay()
{
    std::cout << "Initialize relay" << std::endl;
    std::cout.flush();
    int fd = open("/dev/mem", O_RDWR);
    if (fd < 0) {
        perror("open /dev/mem");
        return -1;
    }
    relay_regs = (volatile uint32_t *)mmap(NULL, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, GPIO0_PHYS);
    if (relay_regs == (volatile uint32_t *)MAP_FAILED) {
        perror("mmap relay regs");
        return -1;
    }
    relay_off();
    contact_closure_off();
    relay_regs[GPIO_OE] &= ~(RELAY_BITS | CONTACT_BIT);    /* 0xFDF3FFFF: make them outputs */
    return 0;
}

/* @0xAD40 */
void composite_thread::contact_closure_on()
{
    relay_regs[GPIO_SETDATAOUT] = CONTACT_BIT;
    if (!contact_closure_state)
        std::cout << "Contact closure on" << std::endl;
    contact_closure_state = true;
}

/* @0xAE4C */
void composite_thread::handle_contact(const uint8_t *contact)
{
    if (contact[0]) {
        contact_events++;
        if (contact[1])
            contact_closure_on();
        else
            contact_closure_off();
    }
}

/* @0xAE80 */
void composite_thread::handle_cc(const uint8_t *cc)
{
    if (cc[0]) {
        if (read_cc_reg(CC_STATUS) & 1) {
            cc_overflows++;
            std::cout << "CC overflow" << std::endl;
        } else {
            cc_count++;
            write_cc_reg(CC_DATA, cc[3] | (cc[2] << 8));
        }
    }
}

/* @0xAFC4 */
void composite_thread::display_frame(const void *frame)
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
#line 276 "composite_thread.cpp"
    assert(buf.index < num_output_buffers);
    copy_video_frame(frame, output_bufs[buf.index]);
    if (ioctl(video_fd, VIDIOC_QBUF, &buf) < 0) {
        perror("ioctl VIDIOC_QBUF");
        std::cerr << "FAILED to queue video buffer" << std::endl;
    }
}

/* Thread body: once 70 frames are queued (or play-out has started) take one TsiiFrame index
 * from the to-ring, show its picture, copy its audio, apply CC and contact closure, switch the
 * relay on and hand the index back.  An empty ring after start is an underrun: relay off,
 * grey frame, counters reset. */
/* @0xB208 */
void composite_thread::call_in_loop()
{
    if (drop_request) {
        unsigned int dropped = 0;
        drop_request = false;
        unsigned int depth = to_thread_depth();
        if (depth > 70) {
            unsigned int n = depth - 70;
            std::cout << "Dropping " << n << " frames" << std::endl;
            for (; dropped < n; dropped++) {
                void *msg = recv_to_thread(false);
                if (msg)
                    send_from_thread(msg, true);
            }
            std::cout << "Done dropping" << std::endl;
        }
    }
    if (frames != 0 || to_thread_depth() > 69) {
        uint32_t *msg = (uint32_t *)recv_to_thread(false);
        if (msg) {
            frames++;
            unsigned int depth = to_thread_depth();
            if (depth > max_depth)
                max_depth = depth;
            if (depth < min_depth)
                min_depth = depth;
            if ((frames & 0x7FFF) == 0)
                timestamp() << "queue depths " << min_depth << " " << depth << " " << max_depth << std::endl;
            uint32_t index = *msg;
#line 107 "composite_thread.cpp"
            assert(index < (0x05FC0000 / sizeof(TsiiFrame)));
            TsiiFrame *frame = (TsiiFrame *)(frame_base + sizeof(TsiiFrame) * index);
            display_frame(frame->video);
            write_audio1(frame->audio1, frame->audio1_count);
            write_audio2(frame->audio2, frame->audio2_count);
            handle_cc(frame->cc);
            handle_contact(frame->contact);
            relay_on();
            send_from_thread(msg, true);
            return;
        }
        relay_off();
        std::cout << "Frame underrun" << std::endl;
        underruns++;
        max_depth = 0;
        min_depth = 1000000;
        frames = 0;
        cc_count = 0;
        contact_events = 0;
        display_frame(empty_frame);
    } else {
        display_frame(empty_frame);
        usleep(1000);
    }
}

/* @0xB5C0 */
int composite_thread::init_composite()
{
    struct v4l2_capability cap;
    struct v4l2_format fmt;
    struct v4l2_requestbuffers req;

    std::cout << "composite_thread::init_composite" << std::endl;
    std::cout.flush();
    frames = 0;
    underruns = 0;
    empty_frame = new char[TSII_VIDEO_BYTES];
    if (empty_frame == NULL) {
        std::cerr << "Failed to allocate empty frame" << std::endl;
        return -1;
    }
    memset(empty_frame, 0x80, TSII_VIDEO_BYTES);

    video_fd = open(video_device.c_str(), O_RDWR);
    if (video_fd < 0) {
        perror("open video");
        fflush(stdout);
        fflush(stderr);
        std::cerr << "Failed to open " << video_device << std::endl;
        return -1;
    }
    if (ioctl(video_fd, VIDIOC_QUERYCAP, &cap) < 0) {
        perror("ioctl VIDIOC_QUERYCAP");
        return -1;
    }
    if (!(cap.capabilities & V4L2_CAP_STREAMING)) {
        std::cerr << "Video device does not support streaming" << std::endl;
        return -1;
    }

    fmt.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    if (ioctl(video_fd, VIDIOC_G_FMT, &fmt) < 0) {
        perror("ioctl VIDIOC_G_FMT");
        return -1;
    }
    fmt.fmt.pix.width = 720;
    fmt.fmt.pix.height = 480;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    fmt.fmt.pix.field = V4L2_FIELD_INTERLACED;
    fmt.fmt.pix.colorspace = V4L2_COLORSPACE_SMPTE170M;
    if (ioctl(video_fd, VIDIOC_S_FMT, &fmt) < 0) {
        perror("ioctl FIDIOC_S_FMT");                       /* sic */
        return -1;
    }
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    if (ioctl(video_fd, VIDIOC_G_FMT, &fmt) < 0) {
        perror("ioctl VIDIOC_G_FMT");
        return -1;
    }
    /* Minimum is 720*480*1.5; a YUYV frame is 691200 bytes, so this check never fires. */
    if (fmt.fmt.pix.sizeimage < expected_frame_size) {
        std::cerr << "Expected frame size " << expected_frame_size << ", but got ";
        std::cerr << fmt.fmt.pix.sizeimage << std::endl;
        return -1;
    }
    if (fmt.fmt.pix.colorspace != expected_colorspace) {   /* only a warning */
        std::cerr << "Expected colorspace " << expected_colorspace << ", but got ";
        std::cerr << (unsigned int)fmt.fmt.pix.colorspace << std::endl;
    }
    std::cout << "Bytes per line " << fmt.fmt.pix.bytesperline << std::endl;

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
    for (unsigned int i = 0; i < num_output_buffers; i++) {
        struct v4l2_buffer buf;
        memset(&buf, 0, sizeof(buf));
        buf.index = i;
        buf.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
        buf.memory = V4L2_MEMORY_MMAP;
        if (ioctl(video_fd, VIDIOC_QUERYBUF, &buf) < 0) {
            perror("ioctl VIDIOC_QUERYBUF");
            return -1;
        }
        output_bufs[i] = mmap(NULL, buf.length, PROT_READ | PROT_WRITE, MAP_SHARED, video_fd, buf.m.offset);
        if (output_bufs[i] == MAP_FAILED) {
            std::cerr << "Failed to map video output buffer" << std::endl;
            return -1;
        }
        memset(output_bufs[i], 0x80, buf.length);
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

/* @0xBD28 */
int composite_thread::setup(void *arg)
{
    std::cout << "composite_thread::setup pid " << getpid() << std::endl;
    std::cout.flush();
    min_depth = 1000000;
    frame_base = (char *)arg;
    audio2_wraps = 0;
    drop_request = false;
    frames = 0;
    cc_count = 0;
    contact_events = 0;
    max_depth = 0;
    audio1_wr = 0;
    audio2_wr = 0;
    audio1_wraps = 0;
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

/* Library inlines emitted out of line in this TU (no source of their own): */
/* @0xBEFC */
/* std::dec( */
/* @0xBF10 */
/* std::hex( */
