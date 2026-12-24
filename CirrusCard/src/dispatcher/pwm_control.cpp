/*
 * pwm_control.cpp -- reconstructed from dispatcher.arm 6.15.0.5692 (0x12E50 .. 0x14AB0).
 * See pwm_control.h for the principle. The assert of set_pwm() is on its original line 0x14F.
 *
 * Original behaviour kept on purpose:
 *  - `log` (an std::ofstream member) is default-constructed and never opened, so every
 *    diagnostic written to it ("PCRs synced at", "median=", "npwm=", "High offset count",
 *    "PWM timer using", ...) is discarded; only the lines written to std::cout appear;
 *  - set_pwm() writes the duty cycle with fprintf into a fully buffered FILE and never
 *    flushes; the fseek() of the *next* set_pwm() flushes it, so the PWM output lags one
 *    update behind npwm;
 *  - reset() (called when the PCRs are first synced) zeroes the stream/local sums that the
 *    sync step has just set to the PCR value;
 *  - last_timer is not initialised by the constructor (the first PCR normally takes the
 *    "delta_ats too large" path, which initialises it);
 *  - init_timer() writes '0' to /sys/kernel/dmtimer/request.
 */
#include "pwm_control.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <iostream>
#include <iterator>

#define PWM_DUTY_FILE "/sys/devices/platform/ti81xx_pwm.0/duty_cyc"

#define PCR_WRAP            0x25800000000ULL    /* 2^33 * 300: 27 MHz PCR modulus */
#define MAX_DELTA_ATS       135000000           /* 5 s of 27 MHz: resync */
#define HIGH_DELTA_ATS      2700000             /* 0.1 s: logged */
#define MAX_INITIAL_OFFSET  27000               /* 1 ms, during the first 4 PCRs */
#define MAX_MEDIAN_DISTANCE 140000              /* outlier threshold */
#define MAX_OUTLIERS        29
#define MAX_OFFSET          450000              /* 16.7 ms: resync */
#define WINDOW              64                  /* PCRs per median window */

/* @0x12E50 */
void pwm_control::clamp_incr(int &incr)
{
    if (incr <= 0)
        incr = 1;
    else if (incr > 256)
        incr = 256;
}

/* @0x12E74 */
std::ostream &pwm_control::get_log()
{
    return log;
}

/* C1 and C2 constructors. */
/* @0x12E7C @0x12E98 */
pwm_filter::pwm_filter(unsigned value)
    : range(0), target(0), value(value), sum(0), last_sum(0)
{
}

/* @0x12EB4 */
void pwm_filter::reset_sum()
{
    sum = 0;
}

/* @0x12EC0 */
bool pwm_filter::valid()
{
    return range != 0 && target != 0;
}

/* Called once per window (count = pcr_count / 64); every 2048 windows compares the duty
 * cycle sums of the last two periods and sets target (their average) and range. */
/* @0x131F8 */
void pwm_filter::update(unsigned count)
{
    sum += value;
    if ((count & 0x7FF) != 0)
        return;
    unsigned diff = abs((int)(sum - last_sum));
    std::cout.precision(3);
    std::cout << "last_sum=" << std::fixed << last_sum / 2048.0
              << ", sum=" << std::fixed << sum / 2048.0
              << ", diff=" << std::fixed << diff / 2048.0 << std::endl;
    if (last_sum == 0) {
        last_sum = sum;
        sum = 0;
        return;
    }
    unsigned avg = (last_sum + sum) >> 1;
    target = (avg + 1024) >> 11;
    range = diff >> 11;
    if (range <= 2)
        range = 3;
    else if (range > 50)
        range = 50;
    if (range >= target)
        range = target;
    sum = avg;
    std::cout << "Filter target=" << target << ", range=" << range << std::endl;
    last_sum = sum;
    sum = 0;
}

/* @0x12FAC */
void pwm_control::reset()
{
    samples.clear();
    memset(recent, 0, sizeof(recent));
    stream_sum = 0;
    local_sum = 0;
    outlier_count = 0;
    incr = 1;
    filter.reset_sum();
    pcr_count = 0;
    last_set_count = 0;
    confirm = 0;
    same_sign_count = 0;
    median = 0;
}

/* @0x13028 */
int pwm_control::init_timer()
{
    FILE *f = fopen("/sys/kernel/dmtimer/request", "w");
    if (f == NULL) {
        perror("fopen timer request");
        return -1;
    }
    fputc('0', f);
    fclose(f);
    f = fopen("/sys/kernel/dmtimer/id", "r");
    if (f == NULL) {
        perror("fopen timer id");
        return -1;
    }
    int id;
    fscanf(f, "%d", &id);
    fclose(f);
    log << "PWM timer using " << id << std::endl;
    char path[256];
    sprintf(path, "/sys/kernel/dmtimer.%d/clksrc%d", id, id);
    f = fopen(path, "w");
    if (f == NULL) {
        perror("fopen clock source");
        return -1;
    }
    fputc('0', f);
    fclose(f);
    return 0;
}

/* One phase-error sample per PCR. Every 64 samples: median, sign analysis, step update. */
/* @0x13D10 */
void pwm_control::add_sample(int offset)
{
    ++pcr_count;
    samples.insert(offset);

    if (pcr_count <= WINDOW || (pcr_count & (WINDOW - 1)) != 0) {
        /* Between windows: once the long-term average has settled, pull the duty cycle
         * slowly back towards it if nothing else has changed it for 16000 PCRs. */
        if (filter.range != 0 && filter.target != 0 && filter.range <= 4
            && pcr_count - last_set_count > 16000) {
            unsigned duty = (npwm + 2) >> 2;
            if (duty > filter.target)
                npwm -= 4;
            else if (duty < filter.target)
                npwm += 4;
            else
                return;
            log << "npwm=" << ((npwm + 2) >> 2) << " Center" << std::endl;
            set_pwm();
        }
        return;
    }

    filter.update(pcr_count / WINDOW);

    std::multiset<int>::iterator mid = samples.begin();
    std::advance(mid, samples.size() / 2);
    int med = *mid;
    std::multiset<int>::iterator it = samples.begin();
    std::advance(it, samples.size() / 4);
    bool neg = false, pos = false;
    unsigned half = samples.size() / 2;
    for (unsigned i = 0; i < half; i++, ++it) {     /* the middle half of the window */
        if (*it < 0)
            neg = true;
        else if (*it != 0)
            pos = true;
    }
    median = med;
    samples.clear();
    int amed = abs(med);
    if (neg != pos) {
        ++same_sign_count;
    } else {
        confirm = 0;
        same_sign_count = 0;
    }

    bool initial = pcr_count < 0x4000 && amed > 8000;
    bool smallest = true;                           /* |median| below all of the last 16 */
    bool decreased = false;
    for (int i = 0; i < 16; i++) {
        if (recent[i] > amed) {
            if (!decreased) {
                incr -= initial ? 1 : 4;
                clamp_incr(incr);
                decreased = true;
            }
        } else {
            smallest = false;
        }
    }
    recent[(pcr_count / WINDOW) & 0xF] = amed;

    if (neg == pos) {
        incr = 1;
        return;
    }
    if (same_sign_count <= 2)
        return;

    if (smallest) {
        if (++confirm > 1) {
            confirm = 0;
            if (pos) {
                --npwm;
                set_pwm();
            } else if (neg) {
                ++npwm;
                set_pwm();
            }
            log << "median=" << med << ", npwm=" << npwm << "/" << ((npwm + 2) >> 2) << " PB" << std::endl;
            return;
        }
    }
    if (decreased)
        return;

    /* Move the step size one unit towards a target derived from the error size, within
     * [lo, hi] around the current step. */
    int step = amed >> 12;
    if (initial)
        step += 4;
    if ((unsigned)step >= same_sign_count)
        step = same_sign_count;
    if (step <= 0)
        step = 1;
    else if (step >= 256)
        step = 256;
    int cur = incr;
    int lo = cur <= 32 ? cur >> 1 : cur - 16;
    if (lo <= 0)
        lo = 1;
    else if (lo >= 256)
        lo = 256;
    int hi = cur <= 16 ? 2 * cur : cur + 16;
    if (initial)
        hi += 2;
    if (hi <= 0)
        hi = 1;
    else if (hi >= 256)
        hi = 256;
    if (step > hi)
        incr = hi;
    else if (cur < step)
        incr = cur + 1;
    else if (lo > step)
        incr = lo;
    else if (cur > step)
        incr = cur - 1;
    clamp_incr(incr);

    int old = npwm;
    int nv = old;
    bool fine = false;
    unsigned duty = (old + 2) >> 2;
    if (pos) {
        if (filter.valid() && duty > filter.target + filter.range) {
            fine = true;
            if (amed <= 14999)
                incr = 1;
            nv = old + incr;
        } else {
            nv = old + 4 * incr;
        }
    } else if (neg) {
        if (filter.valid() && duty < filter.target - filter.range) {
            fine = true;
            if (amed <= 14999)
                incr = 1;
            nv = old - incr;
        } else {
            nv = old - 4 * incr;
        }
    }
    if (nv < 0)
        nv = 0;
    else if (nv >= 0x10000)
        nv = 65532;
    if (nv != old) {
        log << "median=" << med << ", incr=" << incr << (fine ? "F" : "") << (initial ? "I" : "")
            << ", npwm=" << nv << "/" << ((nv + 2) >> 2) << std::endl;
        npwm = nv;
        set_pwm();
    }
}

/* Writes npwm (16-bit scale) as a 14-bit duty value to ti81xx_pwm's duty_cyc. */














/* @0x12F10 */
void pwm_control::set_pwm()
{
    last_set_count = pcr_count;
    if (npwm < 0)
        npwm = 0;
    else if (npwm >= 0x10000)
        npwm = 0xFFFC;
    filter.value = (npwm + 2) >> 2;
    assert(pwm_file != NULL);
    fseek(pwm_file, 0, SEEK_SET);
    fprintf(pwm_file, "%u", filter.value);
}

/* Base and complete constructors (C2/C1) are identical. */
/* @0x13540 @0x13928 */
pwm_control::pwm_control()
    : filter(0x2000)
{
    std::cout << "Initializing pwm_control" << std::endl;
    synced = false;
    pwm_file = fopen(PWM_DUTY_FILE, "w");
    if (pwm_file == NULL) {
        perror("fopen pwm");
        std::cerr << "FAILED to initialize PWM" << std::endl;
        return;
    }
    npwm = 0x8000;
    set_pwm();
    if (init_timer() != 0) {
        std::cerr << "FAILED to initialize timer" << std::endl;
        return;
    }
    filter.reset_sum();
    reset();
}

/* @0x143BC */
int pwm_control::handle_pcr(TsiiPcrMsg *msg)
{
    uint32_t timer = msg->timer_val;
    uint32_t delta_ats = timer - last_timer;
    uint64_t pcr = msg->pcr;

    if (delta_ats > MAX_DELTA_ATS) {
        log << "delta_ats too large " << std::endl;
        std::cout << "msg PCR=" << msg->pcr << ", timer=" << msg->timer_val << std::endl;
        last_timer = timer;
        synced = false;
        return -1;
    }
    if (delta_ats > HIGH_DELTA_ATS)
        log << "High inter-PCR time " << delta_ats / 27000000.0 << " sec or "
            << delta_ats / 900900.0 << " frames" << std::endl;
    last_timer = timer;

    if (!synced) {
        synced = true;
        prev_pcr = pcr;
        local_sum = pcr;
        stream_sum = pcr;
        log << "PCRs synced at " << pcr << std::endl;
        reset();
        return -1;
    }

    uint64_t delta_pcr;
    if (pcr <= prev_pcr)
        delta_pcr = pcr + PCR_WRAP - prev_pcr;
    else
        delta_pcr = pcr - prev_pcr;
    local_sum += delta_ats;
    stream_sum += delta_pcr;
    int offset = (int)(stream_sum - local_sum);

    if (pcr_count <= 4 && (offset > MAX_INITIAL_OFFSET || offset < -MAX_INITIAL_OFFSET)) {
        log << "Initial offset too high " << offset << std::endl;
        prev_pcr = pcr;
        synced = false;
        return -1;
    }

    if (abs(offset - median) <= MAX_MEDIAN_DISTANCE) {
        if (outlier_count != 0)
            --outlier_count;
    } else {
        if (outlier_count == 0) {
            prev_pcr = pcr;
            outlier_count = 1;
            return -1;
        }
        log << "High offset count " << outlier_count << " from median " << abs(offset - median) << std::endl;
        if (outlier_count <= MAX_OUTLIERS) {
            prev_pcr = pcr;
            outlier_count++;
            return -1;
        }
        log << "Keeping sample" << std::endl;
    }

    if (offset > MAX_OFFSET || offset < -MAX_OFFSET) {
        log << "PCR offset too large " << offset << ", stream=" << stream_sum << ", local=" << local_sum << std::endl;
        std::cout << "delta=" << delta_pcr << ", cur=" << pcr << ", prev=" << prev_pcr << std::endl;
        std::cout << "msg PCR=" << msg->pcr << ", timer=" << msg->timer_val << std::endl;
        prev_pcr = pcr;
        synced = false;
        return -1;
    }
    prev_pcr = pcr;
    add_sample(offset);
    return 0;
}

/* @0x14A68 */
int pwm_control::handle_pcr(TsiiMsgHeaderStruct *msg)
{
    return handle_pcr((TsiiPcrMsg *)msg);
}
