/*
 * dispatcher.cpp -- main daemon of the i2Jr "Cirrus" card (/twc/dispatcher.arm, started by
 * /twc/run_dispatcher), reconstructed from dispatcher.arm 6.15.0.5692 (0xAA34 .. 0xE484).
 * See dispatcher.h. The original assert line numbers (0x78, 0xC0, 0xFF, 0x113, 0x13D,
 * 0x148, 0x14E, 0x15A) are reproduced by the line layout of this file.
 *
 * Original behaviour kept on purpose:
 *  - main() only stops when *running_ptr is cleared (twc_dma/PCIe queue failures, failed
 *    DMA ioctls); a failed init_audio() stops the Main thread without clearing it, so the
 *    process keeps running ("Waiting for stop") and run_dispatcher never reaches its
 *    bypass fallback;
 *  - "Unable to get period size " is also the message for a failed get_buffer_size;
 *  - "aud_buffer underrun: <level> =  page ..." prints nothing between " = " and " page ";
 *  - the software-parameter structures from snd_pcm_sw_params_malloc are never freed;
 *  - frames_in is counted and never read.
 */
#include "dispatcher.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <sstream>

#include "PcieMsgQ.h"
#include "composite_thread.h"
#include "pwm_control.h"
#include "twc_dma.h"

#define MSGQ_PHYS            0xA0400000      /* message area: host BAR2 after boot */
#define MSGQ_TO_PC_SIZE      0x10000
#define MSGQ_FROM_PC_SIZE    0x10000
#define TWC_DMA_BUFFER_SIZE  0x05FC0000
#define AUD_DEVICE           "plughw:0,0"
#define SAP_DEVICE           "plughw:1,0"
#define AUDIO_RATE           48000
#define AUDIO_BUFFER_FRAMES  0x4000
#define AUDIO_PERIOD_FRAMES  1024
#define AUDIO_START_FRAMES   0x2000
#define AUDIO_WRITE_FRAMES   4096
#define AUDIO_START_LEVEL    0x4000
#define AUDIO_STOP_LEVEL     4096
#define PTS_FRAME_MIN        855855          /* 900900 * 0.95: 27 MHz ticks per frame - 5% */
#define PTS_FRAME_TOLERANCE  90090           /* 10% of a frame */

static volatile bool running;               /* 0x1EFD4 */
int time_offset;                            /* 0x1EFD0: host Unix time - card time (TEST_OPCODE) */

/* Base and complete constructors are one function in the original. */

























































/* @0xB1D0 */
twc_main::twc_main(volatile bool *running_ptr, int priority)
    : twc_thread("Main", priority, 0, 0, 0),
      running_ptr(running_ptr),
      stats(),
      stat_iter()
{
    assert(running_ptr != NULL);
    std::cout << "twc_main constructor" << std::endl;
}

/* TEST_OPCODE from the host driver (TsiiSendDriverInitMsg): its local time. */
/* @0xB03C */
void twc_main::handle_test(TsiiMsgHeaderStruct *msg)
{
    time_offset = ((TsiiDriverInitMsg *)msg)->currentTime - time(NULL);
}

/* @0xB830 */
void twc_main::increment(const std::string &key)
{
    stats[key]++;
}

/* Runs every pass of the Main thread (at most every 10 ms when the ring is empty). */



















































/* @0xD65C */
void twc_main::call_in_loop()
{
    assert(composite != NULL);
    check_for_frame_releases();
    if (bypassed != composite->is_bypassed()) {
        std::cout << "Video/Audio " << (composite->is_bypassed() ? "is" : "not") << " bypassed" << std::endl;
        bypassed = composite->is_bypassed();
    }
    write_aud();
    write_sap();

    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    if (now.tv_sec != last_second) {
        /* once a second: refresh the gauges and send one statistic */
        last_second = now.tv_sec;
        stats["Frame count"] = composite->frames_displayed_count();
        stats["Frame underruns"] = composite->underrun_count();
        stats["Bypassed"] = composite->is_bypassed();
        stats["Frame queue depth"] = composite->to_thread_depth();
        send_next_stat();
    }

    TsiiMsgHeaderStruct *msg = queue->recv();
    if (msg == NULL) {
        usleep(10000);
        return;
    }
    increment("Inbound PCIE message count");
    switch (msg->opcode) {
    case FRAME_OPCODE:
        handle_frame(msg);
        return;
    case PCR_OPCODE:
        handle_pcr(msg);
        return;
    case TEST_OPCODE:
        handle_test(msg);
        return;
    }
    increment("Bad PCIE opcode count");
}

/* FRAME_OPCODE: dmaPtr = host bus address of a TsiiFrame in TSII_BUS's common buffer. */














/* @0xC664 */
void twc_main::handle_frame(TsiiMsgHeaderStruct *msg)
{
    if (msg->dmaPtr == 0 || msg->dmaSize == 0)
        return;
    if (msg->dmaSize != sizeof(TsiiFrame)) {
        std::cout << "Expected frame size " << sizeof(TsiiFrame) << ", but got " << msg->dmaSize << std::endl;
        assert(msg->dmaSize <= sizeof(TsiiFrame));
    }
    ++frames_in;
    increment("Frames in");
    unsigned next_buf = (in_buffer_index + 1) % num_video_bufs;
    struct twc_dma_xfer xfer;
    xfer.src = msg->dmaPtr;
    xfer.offset = sizeof(TsiiFrame) * in_buffer_index;
    xfer.size = msg->dmaSize;
    if (protect_in_buffer_index == next_buf) {
        /* all 139 buffers queued: drop to the pre-roll depth, wait for a release */
        std::cout << "Overrun" << std::endl;
        increment("Overruns");
        composite->request_drop();
        while (!stopped() && protect_in_buffer_index == next_buf) {
            check_for_frame_releases();
            usleep(1000);
        }
        if (stopped())
            return;
        assert(next_buf != protect_in_buffer_index);
    }

    if (ioctl(dma_fd, TWC_DMA_START_XFER, &xfer) != 0) {
        perror("ioctl TWC_DMA_START_XFER");
        std::cerr << "FAILED ioctl" << std::endl;
        *running_ptr = false;
        return;
    }
    if (ioctl(dma_fd, TWC_DMA_WAIT) != 0) {
        perror("ioctl TWC_DMA_WAIT");
        std::cerr << "FAILED ioctl" << std::endl;
        *running_ptr = false;
        return;
    }

    TsiiFrame *frame = (TsiiFrame *)(dma_buffers + xfer.offset);
    if (last_pts != 0) {
        int64_t diff = frame->header.user.pts27 - last_pts;
        if ((uint64_t)(diff - PTS_FRAME_MIN) > PTS_FRAME_TOLERANCE)
            std::cout << "===> PTS diff of " << diff << " <===" << std::endl;
    }
    unsigned release = frame->header.user.hostIndex;    /* host DMA frame 0..7 */
    bool out_of_order = last_release <= 7 && release != ((last_release + 1) & 7);
    last_pts = frame->header.user.pts27;
    if (out_of_order)
        std::cout << "LAST RELEASE " << last_release << ", NEW " << release << std::endl;
    last_release = release;
    TsiiFrameMsg rel;                                   /* hand the host DMA buffer back */
    memset(&rel, 0, sizeof(rel));
    rel.header.signature = MSG_SIGNATURE;
    rel.header.msgSize = sizeof(TsiiFrameMsg);
    rel.header.opcode = DMA_RELEASE_OPCODE;
    rel.hostIndex = release;
    send(&rel.header);
    composite->send_to_thread(&frame_index[in_buffer_index], true);
    in_buffer_index = next_buf;
}

/* @0xBBB0 */
void twc_main::handle_pcr(TsiiMsgHeaderStruct *msg)
{
    assert(pwm != NULL);
    increment("PCR message count");
    pwm->handle_pcr(msg);
}

/* The composite thread hands back the frame_index entry of every frame it has shown
 * (or dropped); the buffer after it is the first one that must not be overwritten. */

/* @0xB9A4 */
void twc_main::check_for_frame_releases()
{
    assert(composite != NULL);
    for (;;) {
        unsigned *response = (unsigned *)composite->recv_from_thread(false);
        if (response == NULL)
            break;
        unsigned response_index = *response;
        assert(response_index < num_video_bufs);
        increment("Frames displayed");
        protect_in_buffer_index = (response_index + 1) % num_video_bufs;
    }
}

/* One key/value pair per call, in map (alphabetical) order; after the last one the first
 * line of /proc/twc_dma is sent as "DMA info". */

/* @0xBE24 */
void twc_main::send_next_stat()
{
    assert(queue != NULL);
    if (stats_restart) {
        if (stats.size() == 0)
            return;
        stat_iter = stats.begin();
        stats_restart = false;
    }
    if (stat_iter == stats.end()) {
        stat_iter = stats.begin();
        std::ifstream proc("/proc/twc_dma");
        std::string line;
        std::getline(proc, line);
        send_stat("DMA info", line);
    }
    std::ostringstream value;
    value << stat_iter->second;
    send_stat(stat_iter->first, value.str());
    ++stat_iter;
}

/* STATS_OPCODE: TsiiKeyValueParams, 544 bytes; TSII_BUS ProcessHealthMsg adds it to the
 * board's health XML. */
/* @0xBCA0 */
void twc_main::send_stat(const std::string &key, const std::string &value)
{
    TsiiKeyValueParams kv;
    memset(&kv, 0, sizeof(kv));
    kv.header.signature = MSG_SIGNATURE;
    kv.header.msgSize = sizeof(kv);
    kv.header.opcode = STATS_OPCODE;
    strncpy((char *)kv.key, key.c_str(), sizeof(kv.key));
    kv.key[sizeof(kv.key) - 1] = 0;
    kv.kLen = strlen((char *)kv.key);
    strncpy((char *)kv.value, value.c_str(), sizeof(kv.value));
    kv.value[sizeof(kv.value) - 1] = 0;
    kv.vLen = strlen((char *)kv.value);
    if (send(&kv.header) != 0)
        std::cerr << "FAILED to send stats key value message" << std::endl;
}

/* @0xBAF0 */
int twc_main::send(TsiiMsgHeaderStruct *msg)
{
    increment("Outbound PCIE message count");
    return queue->send(msg);
}

/* Runs in the Main thread (twc_thread::run) one second after construction. */
/* @0xB340 */
int twc_main::setup(void *arg)
{
    std::cout << "twc_main::setup pid " << getpid() << std::endl;
    std::cout << "num_video_bufs " << num_video_bufs << std::endl;
    usleep(10000);
    protect_in_buffer_index = num_video_bufs - 1;
    last_release = 0xFFFFFFFF;
    last_second = 0;
    bypassed = true;
    queue = 0;
    pwm = 0;
    composite = 0;
    in_buffer_index = 0;
    stats_restart = true;
    last_pts = 0;
    stats["Overruns"] = 0;

    std::cout << "Initializing DMA" << std::endl;
    dma_fd = open("/dev/twc_dma", O_RDWR);
    if (dma_fd < 0) {
        perror("open /dev/twc_dma");
        std::cerr << "FAILED to open /dev/twc_dma" << std::endl;
        *running_ptr = false;
        return -1;
    }
    std::cout << "Mmaping DMA buffers" << std::endl;
    dma_buffers = (uint8_t *)mmap(NULL, TWC_DMA_BUFFER_SIZE, PROT_READ, MAP_SHARED, dma_fd, 0);
    if (dma_buffers == MAP_FAILED) {
        perror("mmap");
        std::cerr << "FAILED to mmap /dev/twc_dma" << std::endl;
        *running_ptr = false;
        return -1;
    }

    std::cout << "Creating PWM control" << std::endl;
    pwm = new pwm_control();
    for (unsigned i = 0; i < num_video_bufs; i++)
        frame_index[i] = i;

    std::cout << "Starting composite thread" << std::endl;
    std::cout.flush();
    composite = new composite_thread(dma_buffers, 50);

    if (init_audio() != 0) {
        std::cerr << "FAILED to init audio" << std::endl;
        return -1;
    }
    std::cout << "Audio init done" << std::endl;
    std::cout.flush();

    std::cout << "Creating message queue" << std::endl;
    std::cout.flush();
    queue = new PcieMsgQ(MSGQ_PHYS, MSGQ_TO_PC_SIZE, MSGQ_FROM_PC_SIZE);
    std::cout << "Initializing message queue" << std::endl;
    std::cout.flush();
    if (queue->init() != 0) {
        std::cerr << "FAILED to initialize PCIE queue" << std::endl;
        *running_ptr = false;
        return -1;
    }
    std::cout << "Message queue init done" << std::endl;
    std::cout.flush();
    usleep(10000);
    return 0;
}

/* Two ALSA playback streams, 48 kHz S16_LE interleaved: AUD stereo on plughw:0,0 and SAP
 * mono on plughw:1,0 (tlv320aic3x codecs), buffer 0x4000 frames, period 1024, start at
 * 0x2000 queued frames. */
/* @0xAA34 */
int twc_main::init_audio()
{
    int err;
    unsigned int rate = AUDIO_RATE;
    snd_pcm_uframes_t buffer_size = AUDIO_BUFFER_FRAMES;
    snd_pcm_uframes_t period_size = AUDIO_PERIOD_FRAMES;
    int dir = 0;
    snd_pcm_hw_params_t *hw_params;
    snd_pcm_sw_params_t *sw_params;

    level_min = 0x10000;
    aud_xruns = 0;
    sap_xruns = 0;
    audwr_cnt = 0;
    level_max = 0;
    aud_running = false;
    sap_running = false;

    std::cout << "init_audio opening ALSA " << AUD_DEVICE << std::endl;
    std::cout.flush();
    aud_open_err = snd_pcm_open(&aud_handle, AUD_DEVICE, SND_PCM_STREAM_PLAYBACK, 0);
    if (aud_open_err < 0) {
        perror("open");
        std::cerr << "FAILED to open " << AUD_DEVICE << std::endl;
        return aud_open_err;
    }
    if ((err = snd_pcm_hw_params_malloc(&hw_params)) < 0 || (err = snd_pcm_hw_params_any(aud_handle, hw_params)) < 0) {
        std::cerr << "cannot allocate hardware parameter structure" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_set_access(aud_handle, hw_params, SND_PCM_ACCESS_RW_INTERLEAVED)) < 0) {
        std::cerr << "cannot set access type" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_set_format(aud_handle, hw_params, SND_PCM_FORMAT_S16_LE)) < 0) {
        std::cerr << "cannot set sample format" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_set_channels(aud_handle, hw_params, 2)) < 0) {
        std::cerr << "error setting channels" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_set_rate_near(aud_handle, hw_params, &rate, 0)) < 0) {
        std::cerr << "error setting speed" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_set_buffer_size_near(aud_handle, hw_params, &buffer_size)) < 0) {
        std::cerr << "Unable to set buffer size " << buffer_size << ": " << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_get_buffer_size(hw_params, &buffer_size)) < 0) {
        std::cerr << "Unable to get period size " << buffer_size << ": " << snd_strerror(err) << std::endl;
        return err;
    }
    std::cout << "Set Aud buffer_size=" << buffer_size << std::endl;
    if ((err = snd_pcm_hw_params_set_period_size_near(aud_handle, hw_params, &period_size, &dir)) < 0) {
        std::cerr << "Unable to set period size " << period_size << ": " << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_get_period_size(hw_params, &period_size, &dir)) < 0) {
        std::cerr << "Unable to get period size " << period_size << ": " << snd_strerror(err) << std::endl;
        return err;
    }
    std::cout << "Set Aud period_size=" << period_size << ", dir=" << dir << std::endl;
    if ((err = snd_pcm_hw_params(aud_handle, hw_params)) < 0) {
        std::cerr << "cannot set parameters" << snd_strerror(err) << std::endl;
        return err;
    }
    snd_pcm_hw_params_free(hw_params);
    if ((err = snd_pcm_sw_params_malloc(&sw_params)) < 0) {
        std::cerr << "cannot allocate software parameters structure" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_sw_params_current(aud_handle, sw_params)) < 0) {
        std::cerr << "cannot initialize software parameters structure" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_sw_params_set_start_threshold(aud_handle, sw_params, AUDIO_START_FRAMES)) < 0) {
        std::cerr << "cannot set start mode" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_sw_params(aud_handle, sw_params)) < 0) {
        std::cerr << "cannot set software parameters" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_prepare(aud_handle)) < 0) {
        std::cerr << "cannot prepare audio interface for use" << snd_strerror(err) << std::endl;
        return err;
    }

    std::cout << "init_audio opening ALSA " << SAP_DEVICE << std::endl;
    std::cout.flush();
    sap_open_err = snd_pcm_open(&sap_handle, SAP_DEVICE, SND_PCM_STREAM_PLAYBACK, 0);
    if (sap_open_err < 0) {
        perror("open");
        std::cerr << "FAILED to open " << SAP_DEVICE << std::endl;
        return sap_open_err;
    }
    if ((err = snd_pcm_hw_params_malloc(&hw_params)) < 0 || (err = snd_pcm_hw_params_any(sap_handle, hw_params)) < 0) {
        std::cerr << "cannot allocate hardware parameter structure" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_set_access(sap_handle, hw_params, SND_PCM_ACCESS_RW_INTERLEAVED)) < 0) {
        std::cerr << "cannot set access type" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_set_format(sap_handle, hw_params, SND_PCM_FORMAT_S16_LE)) < 0) {
        std::cerr << "cannot set sample format" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_set_channels(sap_handle, hw_params, 1)) < 0) {
        std::cerr << "error setting channels" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_set_rate_near(sap_handle, hw_params, &rate, 0)) < 0) {
        std::cerr << "error setting speed" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_set_buffer_size_near(sap_handle, hw_params, &buffer_size)) < 0) {
        std::cerr << "Unable to set buffer size " << buffer_size << ": " << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_get_buffer_size(hw_params, &buffer_size)) < 0) {
        /* original: prints the period size here */
        std::cerr << "Unable to get period size " << period_size << ": " << snd_strerror(err) << std::endl;
        return err;
    }
    std::cout << "Set SAP buffer_size=" << buffer_size << std::endl;
    if ((err = snd_pcm_hw_params_set_period_size_near(sap_handle, hw_params, &period_size, &dir)) < 0) {
        std::cerr << "Unable to set period size " << period_size << ": " << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_hw_params_get_period_size(hw_params, &period_size, &dir)) < 0) {
        std::cerr << "Unable to get period size " << period_size << ": " << snd_strerror(err) << std::endl;
        return err;
    }
    std::cout << "Set SAP period_size=" << period_size << ", dir=" << dir << std::endl;
    if ((err = snd_pcm_hw_params(sap_handle, hw_params)) < 0) {
        std::cerr << "cannot set parameters" << snd_strerror(err) << std::endl;
        return err;
    }
    snd_pcm_hw_params_free(hw_params);
    if ((err = snd_pcm_sw_params_malloc(&sw_params)) < 0) {
        std::cerr << "cannot allocate software parameters structure" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_sw_params_current(sap_handle, sw_params)) < 0) {
        std::cerr << "cannot initialize software parameters structure" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_sw_params_set_start_threshold(sap_handle, sw_params, AUDIO_START_FRAMES)) < 0) {
        std::cerr << "cannot set start mode" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_sw_params(sap_handle, sw_params)) < 0) {
        std::cerr << "cannot set software parameters" << snd_strerror(err) << std::endl;
        return err;
    }
    if ((err = snd_pcm_prepare(sap_handle)) < 0) {
        std::cerr << "cannot prepare audio interface for use" << snd_strerror(err) << std::endl;
        return err;
    }
    return 0;
}

/* @0xCC24 */
int twc_main::xrun_recovery(snd_pcm_t *handle, int err)
{
    if (err == -EPIPE) {
        if (handle == aud_handle) {
            ++aud_xruns;
            std::cout << "AUD Ring Buffer xrun occured " << aud_xruns << std::endl;
        } else {
            ++sap_xruns;
            std::cout << "SAP Ring Buffer xrun occured " << sap_xruns << std::endl;
        }
    } else if (err == -ESTRPIPE) {
        std::cout << "stream is suspended and waiting for an application recovery" << std::endl;
    } else if (err == -EBADFD) {
        std::cout << "PCM in bad state" << std::endl;
    } else {
        std::cout << "unknown PCM return value: " << err << std::endl;
    }
    if (snd_pcm_recover(handle, err, 0) < 0)
        std::cout << "Can't recovery from error. PCM recover failed" << std::endl;
    return 0;
}

/* AUD ring (stereo, indices in samples = 2 per frame) -> plughw:0,0, 4096 frames at a time.
 * Starts when 0x4000 frames are queued, stops below 4096 ("aud_buffer underrun"). */
/* @0xD2E8 */
int twc_main::write_aud()
{
    int avail = snd_pcm_avail_update(aud_handle);
    if (avail < 0) {
        std::cout << "AUD update error: " << avail << std::endl;
        xrun_recovery(aud_handle, avail);
        return 0;
    }
    if (avail < AUDIO_START_FRAMES)
        return 0;
    if (!composite->aud_busy) {
        unsigned rd = aud_rd;
        aud_level = (composite->aud_page << 15) - (rd >> 1) + (composite->aud_wr >> 1);
        if (aud_level >= AUDIO_START_LEVEL || (aud_level >= AUDIO_STOP_LEVEL && aud_running)) {
            unsigned frames = rd >> 1;
            aud_running = true;
            if (frames < 0x8000 - AUDIO_WRITE_FRAMES) {
                int r = snd_pcm_writei(aud_handle, &composite->aud_buffer[rd], AUDIO_WRITE_FRAMES);
                if (r < 0) {
                    std::cout << "AUD write error: " << r << std::endl;
                    xrun_recovery(aud_handle, r);
                } else {
                    aud_rd = 2 * (frames + AUDIO_WRITE_FRAMES);
                }
            } else {
                unsigned wrapped = frames - (0x8000 - AUDIO_WRITE_FRAMES);
                snd_pcm_writei(aud_handle, &composite->aud_buffer[rd], 0x8000 - frames);
                int r = snd_pcm_writei(aud_handle, composite->aud_buffer, wrapped);
                if (r < 0) {
                    std::cout << "AUD write error: " << r << std::endl;
                    xrun_recovery(aud_handle, r);
                } else {
                    aud_rd = 2 * wrapped;
                    composite->aud_page--;
                }
            }
        } else if (aud_level < AUDIO_STOP_LEVEL && aud_running) {
            aud_running = false;
            std::cout << "aud_buffer underrun: " << aud_level << " = " << " page " << composite->aud_page
                      << ": " << composite->aud_wr << " - " << aud_rd << std::endl;
        }
    }
    if (++audwr_cnt > 2000) {
        level_min = std::min(level_min, aud_level);
        level_max = std::max(level_max, aud_level);
    }
    if ((audwr_cnt & 0x3FFF) == 300) {
        std::cout << "audwr_cnt " << audwr_cnt << ", level min " << level_min << ": max " << level_max << std::endl;
        level_max = 0;
        level_min = 0x10000;
    }
    return 0;
}

/* SAP ring (mono, indices in frames) -> plughw:1,0; same thresholds as AUD. */
/* @0xD010 */
int twc_main::write_sap()
{
    int avail = snd_pcm_avail_update(sap_handle);
    if (avail < 0) {
        std::cout << "SAP update error: " << avail << std::endl;
        xrun_recovery(sap_handle, avail);
        return 0;
    }
    if (avail < AUDIO_START_FRAMES)
        return 0;
    if (composite->sap_busy)
        return 0;
    unsigned rd = sap_rd;
    sap_level = composite->sap_wr - rd + (composite->sap_page << 15);
    if (sap_level >= AUDIO_START_LEVEL || (sap_level >= AUDIO_STOP_LEVEL && sap_running)) {
        int wrapped = rd - (SAP_RING_SAMPLES - AUDIO_WRITE_FRAMES);
        sap_running = true;
        if (wrapped < 0) {
            int r = snd_pcm_writei(sap_handle, &composite->sap_buffer[rd], AUDIO_WRITE_FRAMES);
            if (r < 0) {
                std::cout << "SAP write error: " << r << std::endl;
                xrun_recovery(sap_handle, r);
            } else {
                sap_rd = rd + AUDIO_WRITE_FRAMES;
            }
        } else {
            snd_pcm_writei(sap_handle, &composite->sap_buffer[rd], SAP_RING_SAMPLES - rd);
            int r = snd_pcm_writei(sap_handle, composite->sap_buffer, wrapped);
            if (r < 0) {
                std::cout << "SAP write error: " << r << std::endl;
                xrun_recovery(sap_handle, r);
            } else {
                sap_rd = wrapped;
                composite->sap_page--;
            }
        }
        return 0;
    }
    if (sap_level < AUDIO_STOP_LEVEL && sap_running) {
        sap_running = false;
        std::cout << "sap_buffer underrun: " << sap_level << " = " << " page " << composite->sap_page
                  << ": " << composite->sap_wr << " - " << sap_rd << std::endl;
    }
    return 0;
}

/* @0xE0D4 */
int main(int argc, char **argv)
{
    std::cout << "Dispatcher starting" << std::endl;
    std::cout << "Starting main thread" << std::endl;
    running = true;
    twc_main *main_thread = new twc_main(&running, 40);
    std::cout << "Waiting for stop" << std::endl;
    while (running)
        sleep(1);
    std::cout << "Stopping main" << std::endl;
    delete main_thread;
    return 0;
}
