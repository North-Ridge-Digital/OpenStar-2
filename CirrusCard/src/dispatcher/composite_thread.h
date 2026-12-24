/*
 * composite_thread.h -- the "Composite" thread of dispatcher.arm: plays the frames that the
 * main thread has DMA'd into the twc_dma buffer out of the composite (CVBS) video output
 * (/dev/video3, V4L2), queues their audio into two rings that the main thread feeds to
 * ALSA, writes their closed-caption bytes to the encoder's CC registers and their GPI bit
 * to the contact-closure GPIO, and drives the video/audio bypass relay.
 *
 * Reconstructed from dispatcher.arm 6.15.0.5692. Names from the asserts
 * ("composite_thread.cpp", "void composite_thread::display_frame(const void*)",
 * "uint32_t composite_thread::read_cc_reg(unsigned int)", "cc_regs != 0",
 * "buf.index < num_output_buffers") and RTTI "16composite_thread"; other names INFERRED.
 *
 * Object size 0x301DC (operator new in twc_main::setup); offsets checked in layout_check.cpp.
 * vtable 0x155A8: [0] setup 0x10C9C, [1] call_in_loop 0x1017C, [2] twc_thread::cleanup.
 */
#ifndef COMPOSITE_THREAD_H
#define COMPOSITE_THREAD_H

#include <stdint.h>
#include <time.h>
#include <fstream>
#include "twc_thread.h"
#include "tsii_msg_structures.h"

#define AUD_RING_SAMPLES 0x10000   /* int16, stereo interleaved: 0x8000 frames */
#define SAP_RING_SAMPLES 0x8000    /* int16, mono */

class composite_thread : public twc_thread
{
public:
    composite_thread(void *dma_buffers, int priority);      /* 0xF084 */
    ~composite_thread();                                    /* 0xEE04 / 0xEF44 */

    virtual int setup(void *arg);                           /* 0x10C9C */
    virtual void call_in_loop();                            /* 0x1017C */

    void request_drop();                                    /* 0xEA40 */
    unsigned frames_displayed_count();                      /* 0xEA54 */
    unsigned underrun_count();                              /* 0xEA64 */
    bool is_bypassed();                                     /* 0xEA74 */

    int add_aud(const int32_t *samples, int count);         /* 0xEA8C */
    int add_sap(const int32_t *samples, int count);         /* 0xEBB0 */

    void relay_on();                                        /* 0xECEC */
    void relay_off();                                       /* 0xF598 */
    void contact_closure_on();                              /* 0xFCB4 */
    void contact_closure_off();                             /* 0xFA24 */

    /* Audio rings, read directly by twc_main::write_aud/write_sap. They start at +0x52:
     * g++ places the first member of a derived class in the base's tail padding. */
    int16_t aud_buffer[AUD_RING_SAMPLES];
    int16_t sap_buffer[SAP_RING_SAMPLES];
    volatile unsigned aud_wr;        /* next write index (samples) */
    volatile unsigned sap_wr;
    volatile bool aud_busy;          /* set while add_aud runs */
    volatile bool sap_busy;
    volatile int aud_page;           /* +1 per write wrap, -1 per read wrap */
    volatile int sap_page;

private:
    uint32_t read_cc_reg(unsigned int reg);                 /* 0xED68 */
    void write_cc_reg(unsigned int reg, uint32_t value);    /* 0xEDB0 */
    int init_cc();                                          /* 0xF684 */
    int init_relay();                                       /* 0xFB30 */
    void handle_gpi(const TsiiUserFrameGpi *gpi);           /* 0xFDC0 */
    void handle_cc(const TsiiUserFrameCc *cc);              /* 0xFDF4 */
    void display_frame(const void *video);                  /* 0xFF38 */
    int init_composite();                                   /* 0x10534 */

    std::ofstream log;               /* INFERRED: never opened; nothing writes to it */
    uint8_t *dma_buffers;            /* twc_dma mapping, 139 TsiiFrames */
    volatile bool drop_request;
    unsigned max_depth;
    unsigned min_depth;
    int video_fd;
    unsigned unused_197008;          /* INFERRED: never accessed */
    void *video_buffers[10];         /* mmap'd V4L2 output buffers */
    unsigned frames_displayed;       /* since the last underrun; 0 = bypassed */
    unsigned underruns;
    uint8_t *empty_frame;            /* VIDEO_FRAME_SIZE bytes of 0x80 (black/grey) */
    volatile uint8_t *cc_regs;
    unsigned cc_overflows;
    unsigned cc_count;
    volatile uint32_t *gpio_regs;
    unsigned gpi_count;
};

#endif
