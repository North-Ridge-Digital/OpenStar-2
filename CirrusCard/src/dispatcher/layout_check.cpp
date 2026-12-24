/*
 * layout_check.cpp -- compile-time check that the reconstructed classes have the member
 * offsets and sizes of dispatcher.arm 6.15.0.5692 (as used by its code: field accesses in
 * twc_thread::*, twc_main::*, composite_thread::*, pwm_control::*, PcieMsgQ::*, and the
 * operator new sizes 0x318 / 0x301DC / 0x1C8 / 0xC). Not linked; built by `make check`.
 * Needs the original toolchain's ABI (arm-none-linux-gnueabi g++ 4.3.3, EABI).
 */
#include <stddef.h>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <alsa/asoundlib.h>
#define private public
#define protected public
#include "dispatcher.h"
#include "composite_thread.h"
#include "pwm_control.h"
#include "PcieMsgQ.h"

#define CAT2(a, b) a##b
#define CAT(a, b) CAT2(a, b)
#define CHECK(cond) typedef char CAT(layout_check_, __LINE__)[(cond) ? 1 : -1]
#define AT(cls, member, off) CHECK(offsetof(cls, member) == (off))

/* twc_thread: tail padding after `running` (+80) is reused by derived classes */
AT(twc_thread, name, 4);
AT(twc_thread, to_thread_size, 8);
AT(twc_thread, to_thread, 12);
AT(twc_thread, to_rd, 16);
AT(twc_thread, to_wr, 20);
AT(twc_thread, to_sem, 24);
AT(twc_thread, from_thread_size, 40);
AT(twc_thread, from_thread, 44);
AT(twc_thread, from_rd, 48);
AT(twc_thread, from_wr, 52);
AT(twc_thread, from_sem, 56);
AT(twc_thread, id, 72);
AT(twc_thread, setup_arg, 76);
AT(twc_thread, running, 80);

AT(twc_main, queue, 84);
AT(twc_main, dma_fd, 88);
AT(twc_main, dma_buffers, 92);
AT(twc_main, running_ptr, 96);
AT(twc_main, pwm, 100);
AT(twc_main, composite, 104);
AT(twc_main, aud_handle, 108);
AT(twc_main, sap_handle, 112);
AT(twc_main, aud_open_err, 116);
AT(twc_main, sap_open_err, 120);
AT(twc_main, aud_rd, 124);
AT(twc_main, sap_rd, 128);
AT(twc_main, aud_xruns, 132);
AT(twc_main, sap_xruns, 136);
AT(twc_main, aud_level, 140);
AT(twc_main, sap_level, 144);
AT(twc_main, aud_running, 148);
AT(twc_main, sap_running, 149);
AT(twc_main, audwr_cnt, 152);
AT(twc_main, level_min, 156);
AT(twc_main, level_max, 160);
AT(twc_main, frame_index, 164);
AT(twc_main, in_buffer_index, 720);
AT(twc_main, protect_in_buffer_index, 724);
AT(twc_main, last_release, 728);
AT(twc_main, last_pts, 736);
AT(twc_main, stats, 744);
AT(twc_main, stat_iter, 768);
AT(twc_main, stats_restart, 772);
AT(twc_main, last_second, 776);
AT(twc_main, frames_in, 780);
AT(twc_main, bypassed, 784);
CHECK(sizeof(twc_main) == 0x318);

AT(composite_thread, aud_buffer, 82);
AT(composite_thread, sap_buffer, 0x20052);
AT(composite_thread, aud_wr, 0x30054);
AT(composite_thread, sap_wr, 0x30058);
AT(composite_thread, aud_busy, 0x3005C);
AT(composite_thread, sap_busy, 0x3005D);
AT(composite_thread, aud_page, 0x30060);
AT(composite_thread, sap_page, 0x30064);
AT(composite_thread, log, 0x30068);
AT(composite_thread, dma_buffers, 196988);
AT(composite_thread, drop_request, 196992);
AT(composite_thread, max_depth, 196996);
AT(composite_thread, min_depth, 197000);
AT(composite_thread, video_fd, 197004);
AT(composite_thread, video_buffers, 197012);
AT(composite_thread, frames_displayed, 197052);
AT(composite_thread, underruns, 197056);
AT(composite_thread, empty_frame, 197060);
AT(composite_thread, cc_regs, 197064);
AT(composite_thread, cc_overflows, 197068);
AT(composite_thread, cc_count, 197072);
AT(composite_thread, gpio_regs, 197076);
AT(composite_thread, gpi_count, 197080);
CHECK(sizeof(composite_thread) == 0x301DC);

AT(pwm_control, pwm_file, 0);
AT(pwm_control, local_sum, 8);
AT(pwm_control, stream_sum, 16);
AT(pwm_control, prev_pcr, 24);
AT(pwm_control, last_timer, 32);
AT(pwm_control, synced, 36);
AT(pwm_control, incr, 40);
AT(pwm_control, npwm, 44);
AT(pwm_control, median, 48);
AT(pwm_control, outlier_count, 52);
AT(pwm_control, same_sign_count, 56);
AT(pwm_control, samples, 60);
AT(pwm_control, recent, 84);
AT(pwm_control, pcr_count, 148);
AT(pwm_control, last_set_count, 152);
AT(pwm_control, confirm, 156);
AT(pwm_control, filter, 160);
AT(pwm_control, log, 180);
CHECK(sizeof(pwm_control) == 0x1C8);
CHECK(sizeof(pwm_filter) == 20);

AT(PcieMsgQ, fd, 0);
AT(PcieMsgQ, queue, 4);
AT(PcieMsgQ, next_rd, 8);
CHECK(sizeof(PcieMsgQ) == 12);

/* the shared message layouts (tsii_msg_structures.h) as the card code uses them */
CHECK(sizeof(TsiiMsgHeader) == 24);
CHECK(sizeof(TsiiFrameMsg) == 32);
CHECK(sizeof(TsiiPcrMsg) == 40);
CHECK(sizeof(TsiiKeyValueParams) == 544);
CHECK(sizeof(TsiiFrame) == 0xB0000);
AT(TsiiFrame, video, 512);
AT(TsiiFrame, audio, 691712);
AT(TsiiFrame, sap, 705552);
