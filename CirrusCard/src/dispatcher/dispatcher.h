/*
 * dispatcher.h -- twc_main, the main thread of dispatcher.arm (the Cirrus card daemon).
 *
 * twc_main owns the host link: it polls the FROM_PC ring (PcieMsgQ) every 10 ms, pulls each
 * FRAME_OPCODE frame from host memory into the next of 139 card frame buffers with
 * /dev/twc_dma, hands it to the composite thread and immediately releases the host DMA
 * buffer (DMA_RELEASE_OPCODE); forwards PCR_OPCODE messages to pwm_control; takes the
 * host's clock from TEST_OPCODE; feeds the composite thread's audio rings to ALSA
 * (AUD plughw:0,0 stereo, SAP plughw:1,0 mono, 48 kHz S16_LE); and sends one statistics
 * key/value pair (STATS_OPCODE) per second.
 *
 * Reconstructed from dispatcher.arm 6.15.0.5692. Class name and the method names in the
 * asserts ("twc_main::twc_main(volatile bool*, int)", "void twc_main::handle_frame(
 * TsiiMsgHeaderStruct*)", "void twc_main::handle_pcr(...)", "void twc_main::send_next_stat()",
 * "void twc_main::check_for_frame_releases()", "virtual void twc_main::call_in_loop()") are
 * original, as are running_ptr, num_video_bufs, response_index, next_buf and
 * protect_in_buffer_index; other names INFERRED.
 * Object size 0x318 (operator new in main); offsets checked in layout_check.cpp.
 * vtable 0x14B40: [0] setup 0xB340, [1] call_in_loop 0xD65C, [2] twc_thread::cleanup.
 */
#ifndef DISPATCHER_H
#define DISPATCHER_H

#include <stdint.h>
#include <time.h>
#include <alsa/asoundlib.h>
#include <map>
#include <string>
#include "twc_thread.h"
#include "tsii_msg_structures.h"

class PcieMsgQ;
class pwm_control;
class composite_thread;

static const unsigned num_video_bufs = 139;     /* 0x05FC0000 / sizeof(TsiiFrame) */

class twc_main : public twc_thread
{
public:
    twc_main(volatile bool *running_ptr, int priority);    /* 0xB1D0 */
    ~twc_main() {}                                          /* inlined in main(): map dtor + ~twc_thread */

    virtual int setup(void *arg);                           /* 0xB340 */
    virtual void call_in_loop();                            /* 0xD65C */

private:
    int init_audio();                                       /* 0xAA34 */
    void handle_test(TsiiMsgHeaderStruct *msg);             /* 0xB03C */
    void increment(const std::string &key);                 /* 0xB830 */
    void check_for_frame_releases();                        /* 0xB9A4 */
    int send(TsiiMsgHeaderStruct *msg);                     /* 0xBAF0 */
    void handle_pcr(TsiiMsgHeaderStruct *msg);              /* 0xBBB0 */
    void send_stat(const std::string &key, const std::string &value);  /* 0xBCA0 */
    void send_next_stat();                                  /* 0xBE24 */
    void handle_frame(TsiiMsgHeaderStruct *msg);            /* 0xC664 */
    int xrun_recovery(snd_pcm_t *handle, int err);          /* 0xCC24 */
    int write_sap();                                        /* 0xD010 */
    int write_aud();                                        /* 0xD2E8 */

    PcieMsgQ *queue;
    int dma_fd;                     /* /dev/twc_dma */
    uint8_t *dma_buffers;           /* its mapping: num_video_bufs TsiiFrames */
    volatile bool *running_ptr;     /* main()'s run flag */
    pwm_control *pwm;
    composite_thread *composite;
    snd_pcm_t *aud_handle;
    snd_pcm_t *sap_handle;
    int aud_open_err;
    int sap_open_err;
    unsigned aud_rd;                /* read index into composite->aud_buffer (samples) */
    unsigned sap_rd;
    int aud_xruns;
    int sap_xruns;
    int aud_level;                  /* queued AUD frames */
    int sap_level;
    bool aud_running;
    bool sap_running;
    int audwr_cnt;
    int level_min;
    int level_max;
    unsigned frame_index[num_video_bufs];   /* frame_index[i] == i: what is queued to the composite thread */
    unsigned in_buffer_index;               /* next card buffer to DMA into */
    unsigned protect_in_buffer_index;       /* one past the last buffer the composite thread released */
    unsigned last_release;                  /* host DMA buffer index of the previous frame */
    uint64_t last_pts;
    std::map<std::string, unsigned> stats;
    std::map<std::string, unsigned>::iterator stat_iter;
    bool stats_restart;
    time_t last_second;
    unsigned frames_in;
    bool bypassed;
};

#endif
