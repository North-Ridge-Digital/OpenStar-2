/*
 * pwm_control.h -- locks the card's 27 MHz VCXO to the PCR of the host's transport stream.
 *
 * The host (TSII_BUS.sys BoardPcrUpdate) sends PCR_OPCODE messages carrying a stream PCR
 * (27 MHz, 42-bit wrap 2^33*300) and timer_val, the card's free-running DMTIMER counter
 * (L4 0x4804203C, read through BAR1 at the moment the PCR was sent). The timer is clocked
 * from the VCXO, so (sum of stream PCR deltas) - (sum of timer deltas) is the accumulated
 * phase error of the card clock. Its running median over windows of 64 PCRs steers the
 * VCXO's control voltage, a PWM duty cycle written to ti81xx_pwm (pwm.ko) sysfs.
 *
 * Reconstructed from dispatcher.arm 6.15.0.5692. Names from the assert
 * ("pwm_control.cpp", "void pwm_control::set_pwm()", "pwm_file != __null"); the rest
 * INFERRED from the log strings ("npwm=", "median=", "incr=", "Filter target=", "range=",
 * "last_sum=", "PCRs synced at", ...).
 * Object size 0x1C8 (operator new in twc_main::setup); offsets checked in layout_check.cpp.
 */
#ifndef PWM_CONTROL_H
#define PWM_CONTROL_H

#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <fstream>
#include <set>
#include "tsii_msg_structures.h"

/* Long-term average of the duty cycle (fields at pwm_control+0xA0). */
class pwm_filter
{
public:
    pwm_filter(unsigned value);                 /* 0x12E7C / 0x12E98 */
    void update(unsigned count);                /* 0x131F8 */
    void reset_sum();                           /* 0x12EB4 */
    bool valid();                               /* 0x12EC0 */

    unsigned range;                             /* allowed |duty - target| before re-centering */
    unsigned target;                            /* averaged duty cycle (14-bit) */
    unsigned value;                             /* last duty cycle written (14-bit) */
    unsigned sum;                               /* sum of value since last evaluation */
    unsigned last_sum;
};

class pwm_control
{
public:
    pwm_control();                              /* 0x13540 / 0x13928 */
    int handle_pcr(TsiiMsgHeaderStruct *msg);   /* 0x14A68 */
    int handle_pcr(TsiiPcrMsg *msg);            /* 0x143BC */
    std::ostream &get_log();                    /* 0x12E74 */

private:
    void set_pwm();                             /* 0x12F10 */
    void reset();                               /* 0x12FAC */
    int init_timer();                           /* 0x13028 */
    void add_sample(int offset);                /* 0x13D10 */
    static void clamp_incr(int &incr);          /* 0x12E50 */

    FILE *pwm_file;                             /* /sys/devices/platform/ti81xx_pwm.0/duty_cyc */
    uint64_t local_sum;                         /* PCR at sync + sum of timer deltas */
    uint64_t stream_sum;                        /* PCR at sync + sum of PCR deltas */
    uint64_t prev_pcr;
    uint32_t last_timer;
    bool synced;
    int incr;                                   /* step size, 1..256 */
    int npwm;                                   /* duty cycle << 2 (0..0xFFFC) */
    int median;                                 /* median offset of the last window */
    unsigned outlier_count;
    unsigned same_sign_count;                   /* windows in a row with a one-sided offset */
    std::multiset<int> samples;                 /* offsets of the current window (64) */
    int recent[16];                             /* |median| of the last 16 windows */
    unsigned pcr_count;
    unsigned last_set_count;                    /* pcr_count at the last set_pwm() */
    unsigned confirm;
    pwm_filter filter;
    std::ofstream log;                          /* INFERRED: never opened, see pwm_control.cpp */
};

#endif
