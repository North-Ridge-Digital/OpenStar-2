/* composite_thread - the card thread that plays TsiiFrames out of the composite (CVBS) output.
 *
 * Reconstructed from test_composite.arm (composite_thread.cpp).  dispatcher.arm carries its
 * own copy (strings at dispatcher.strings.txt 0x15528..0x159B8); the versions may differ.
 *
 * Object size 0x301DC (operator new at 0x99E0).  vtable 0xD9F8 = { setup 0xBD28,
 * call_in_loop 0xB208, twc_thread::cleanup 0xBF24 }.  Members start at offset 82: the Itanium
 * ABI places them in the tail padding of twc_thread (dsize 81).
 */
#ifndef COMPOSITE_THREAD_H
#define COMPOSITE_THREAD_H

#include <stdint.h>
#include <fstream>
#include <ostream>

#include "twc_thread.h"

#define AUDIO1_RING   0x10000   /* 16-bit entries, stereo interleaved (write_audio1) */
#define AUDIO2_RING   0x8000    /* 16-bit entries, one channel (write_audio2) */

std::ostream &timestamp();      /* 0xA598 INFERRED name: "HH:MM:SS: " prefix on std::cout */
extern int time_offset;         /* 0x168D8 INFERRED: seconds added to time(NULL) by timestamp() */

class composite_thread : public twc_thread {
public:
    composite_thread(void *video_bufs, int priority);     /* 0xA110 */
    ~composite_thread();                                  /* 0x9E90 / 0x9FD0 */

    virtual int setup(void *arg);                         /* 0xBD28 */
    virtual void call_in_loop();                          /* 0xB208 */

    void request_drop();                 /* 0x9ACC INFERRED name */
    unsigned int get_frame_count();      /* 0x9AE0 INFERRED name */
    unsigned int get_underruns();        /* 0x9AF0 INFERRED name */
    bool no_frames();                    /* 0x9B00 INFERRED name */

private:
    int write_audio1(const int32_t *samples, int count);  /* 0x9B18 INFERRED name */
    int write_audio2(const int32_t *samples, int count);  /* 0x9C3C INFERRED name */
    void relay_on();                                      /* 0x9D78 INFERRED name */
    void relay_off();                                     /* 0xA624 */
    uint32_t read_cc_reg(unsigned int reg);               /* 0x9DF4 */
    void write_cc_reg(unsigned int reg, uint32_t value);  /* 0x9E3C */
    int init_cc();                                        /* 0xA710 INFERRED name */
    int init_relay();                                     /* 0xABBC INFERRED name */
    void contact_closure_off();                           /* 0xAAB0 INFERRED name */
    void contact_closure_on();                            /* 0xAD40 INFERRED name */
    void handle_contact(const uint8_t *contact);          /* 0xAE4C INFERRED name */
    void handle_cc(const uint8_t *cc);                    /* 0xAE80 INFERRED name */
    void display_frame(const void *frame);                /* 0xAFC4 */
    int init_composite();                                 /* 0xB5C0 */

    uint16_t audio1[AUDIO1_RING];        /* +82      (0x52) */
    uint16_t audio2[AUDIO2_RING];        /* +131154  (0x20052) */
    int audio1_wr;                       /* +196692 */
    int audio2_wr;                       /* +196696 */
    bool audio1_busy;                    /* +196700 */
    bool audio2_busy;                    /* +196701 */
    unsigned int audio1_wraps;           /* +196704 */
    unsigned int audio2_wraps;           /* +196708 */
    std::ofstream log;                   /* +196712 INFERRED: constructed/destroyed, never opened */
    char *frame_base;                    /* +196988 setup(arg) */
    bool drop_request;                   /* +196992 */
    unsigned int max_depth;              /* +196996 */
    unsigned int min_depth;              /* +197000 */
    int video_fd;                        /* +197004 */
    uint32_t unused_197008;              /* +197008 INFERRED: never referenced */
    void *output_bufs[10];               /* +197012 mmapped V4L2 buffers */
    unsigned int frames;                 /* +197052 */
    unsigned int underruns;              /* +197056 */
    char *empty_frame;                   /* +197060 */
    uint32_t cc_regs;                    /* +197064 VENC base (virtual address as integer) */
    unsigned int cc_overflows;           /* +197068 */
    unsigned int cc_count;               /* +197072 */
    volatile uint32_t *relay_regs;       /* +197076 GPIO0 */
    unsigned int contact_events;         /* +197080 */
};

#endif
