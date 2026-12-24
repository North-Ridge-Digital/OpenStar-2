/* test_composite - bench test for composite_thread (original source path "test/test_composite.cpp").
 *
 * Reconstructed from G:\i2cards\extracted\cirrus\twc\test_composite.arm.  Not called by any
 * script on the card (run, run_dispatcher, factory_test, rcS); a developer tool.
 *
 * Allocates 16 TsiiFrame slots in ordinary memory, paints each with 75% colour bars, starts a
 * composite_thread over them and then feeds frame indices 0..15 round-robin through the
 * thread's to-ring, draining the from-ring, at ~30 ms per frame after the first 10.  Prints
 * "<sent> / <played>\r" every 25 frames.  Never returns.
 *
 * Defect kept: only the video area of each slot is initialised; the CC, contact-closure and
 * audio count fields are whatever operator new[] returned, so call_in_loop() acts on garbage
 * (random CC writes / contact-closure toggles, audio copies of arbitrary length).
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include <iostream>

#include "composite_thread.h"
#include "tsii_frame.h"

int time_offset;                    /* 0x168D8 INFERRED (read by timestamp(), never set here) */

/* 75% colour bars, YUYV (0xD8E4 Y, 0xD8EC Cb, 0xD8F4 Cr); identical table in saColorBarEnable.arm */
static const unsigned char bar_colors[3][8] = {
    { 0xb4, 0xa2, 0x83, 0x70, 0x54, 0x41, 0x23, 0x10 },
    { 0x80, 0x2c, 0x9c, 0x48, 0xb8, 0x64, 0xd4, 0x80 },
    { 0x80, 0x8e, 0x2c, 0x3a, 0xc6, 0xd4, 0x72, 0x80 },
};

/* 8 vertical bars, each width/8 pixels wide; rows advance by 2*width bytes (not line_len),
 * wrapping to addr once addr + line_len*height is reached.  INFERRED parameter names. */
/* @0x97D4 */
void color_bar(unsigned char *addr, int width, int line_len, int height, int offset)
{
    unsigned char *row = addr + width * offset;
    for (int i = 0; i < height; i++) {
        unsigned char *p = row;
        for (int j = 0; j < 8; j++) {
            unsigned char *q = p;
            for (int k = 0; k < (width >> 4); k++) {
                q[0] = bar_colors[0][j];
                q[1] = bar_colors[1][j];
                q[2] = bar_colors[0][j];
                q[3] = bar_colors[2][j];
                q += 4;
            }
            p += width >> 2;
        }
        row += 2 * width;
        if (row >= addr + line_len * height)
            row = addr;
    }
}

/* @0x98E4 */
int main()
{
    std::cout << "Allocating buffer space" << std::endl;
    std::cout.flush();
    sleep(1);
    char *video_bufs = new char[16 * sizeof(TsiiFrame)];
#line 72 "test/test_composite.cpp"
    assert(video_bufs != NULL);
    std::cout << "Creating composite thread" << std::endl;
    std::cout.flush();
    sleep(1);
    composite_thread *composite = new composite_thread(video_bufs, 50);
    usleep(1000);

    uint32_t indices[16];
    char *frame = video_bufs;
    unsigned char luma = 16;
    for (uint32_t i = 0; i < 16; i++) {
        /* grey fill (Y = 16 + 14*i), fully overwritten by color_bar() below */
        for (int j = 0; j < 345600; j++) {
            frame[512 + 2 * j] = luma;
            frame[513 + 2 * j] = 0x80;
        }
        indices[i] = i;
        color_bar((unsigned char *)frame + 512, 720, 1440, 480, 0);
        frame += sizeof(TsiiFrame);
        luma += 14;
    }

    unsigned int sent = 0;
    for (;;) {
        composite->send_to_thread(&indices[sent & 0xF], true);
        while (composite->recv_from_thread(false) != NULL)
            ;
        if (++sent > 10)
            usleep(30000);
        if (sent % 25 == 0) {
            std::cout << sent << " / " << composite->get_frame_count() << "\r";
            std::cout.flush();
        }
    }
}
