/*
 * TwcVitc.c - conversions between packed VITC timecodes and serial frame counts.
 *
 * Reconstructed from ts2_fpga.ko (Linux 2.6.23, PowerPC 440SPe, gcc 4.2.2): DWARF names and
 * declaration lines, code from the disassembly (.text+0x40a4 .. +0x445c).
 *
 * Quirk kept from the original: vitcToSerialTc and vitcToNextValidSerialTc validate the
 * frame, second and hour fields but never the minute field.
 */
#include "TwcVitc.h"

const unsigned int NDFrameSerialRollover = 2592000;                     /* line 10 */
const unsigned int DFrameSerialRollover = 2589408;                      /* line 11 */

const unsigned int NDHalfDay = 1296000;                                 /* line 13 */
const unsigned int DHalfDay = 1294704;                                  /* line 14 */

const unsigned int NDFramesPerHour = 108000;                            /* line 16 */
const unsigned int DFramesPerHour = 107892;                             /* line 17 */

const unsigned int NDFramesPerMinute = 1800;                            /* line 19 */
const unsigned int DFramesPerMinute = 1798;                             /* line 20 */
const unsigned int DFramesPer10Minute = 17982;                          /* line 21 */

const unsigned int NDFramesPerSecond = 30;                              /* line 23 */
const unsigned int DFramesPerSecond = 28;   /* line 24: the first second of a dropped minute */

/* line 30, .text+0x40a4 */
static unsigned int vitcToSerialTcNoChecks(unsigned int vitc, int drop)
{
    unsigned int h, m, s, f;
    unsigned int stc;
    unsigned int mr;

    vitcToTime(vitc, &h, &m, &s, &f);
    if (drop)
    {
        /* every minute but each tenth drops frames 0 and 1 */
        stc = h * DFramesPerHour + (m / 10) * DFramesPer10Minute;
        mr = m % 10;
        if (mr)
            stc += mr * DFramesPerMinute + 2;
        stc += s * NDFramesPerSecond + f;
        if (mr)
            stc -= 2;
    }
    else
    {
        stc = h * NDFramesPerHour + m * NDFramesPerMinute + s * NDFramesPerSecond + f;
    }
    return stc;
}

/* line 94, .text+0x43ec: 0xFFFFFFFF for an invalid timecode (minutes not checked) */
unsigned int vitcToSerialTc(unsigned int vitc, int drop)
{
    unsigned int h, m, s, f;

    vitcToTime(vitc, &h, &m, &s, &f);
    if (f > 29 || s > 59 || h > 23)
        return 0xFFFFFFFF;
    /* frames 0 and 1 do not exist at the start of a dropped minute */
    if (drop && s == 0 && (m % 10) != 0 && f < 2)
        return 0xFFFFFFFF;
    return vitcToSerialTcNoChecks(vitc, drop);
}

/* line 112, .text+0x4164: like vitcToSerialTc, but moves invalid fields to the next valid
 * value instead of failing */
unsigned int vitcToNextValidSerialTc(unsigned int vitc, int drop)
{
    unsigned int h, m, s, f;

    vitcToTime(vitc, &h, &m, &s, &f);
    if (f > 29)
        f = 0;
    if (s > 59)
        s = 0;
    if (h > 23)
        h = 0;
    if (drop && s == 0 && (m % 10) != 0 && f < 2)
        f = 2;
    return vitcToSerialTcNoChecks(timeTovitc(h, m, s, f), drop);
}

/* line 138, .text+0x4268 */
unsigned int serialTcToVitc(unsigned int stc, int drop)
{
    unsigned int h, m, s, f;

    if (drop)
    {
        stc %= DFrameSerialRollover;
        h = stc / DFramesPerHour;
        stc %= DFramesPerHour;
        m = (stc / DFramesPer10Minute) * 10;
        stc %= DFramesPer10Minute;
        if (stc > 1)
        {
            /* the first minute of ten has 1800 frames, the others 1798 numbered from 2 */
            stc -= 2;
            m += stc / DFramesPerMinute;
            stc = stc % DFramesPerMinute + 2;
        }
    }
    else
    {
        stc %= NDFrameSerialRollover;
        h = stc / NDFramesPerHour;
        stc %= NDFramesPerHour;
        m = stc / NDFramesPerMinute;
        stc %= NDFramesPerMinute;
    }
    s = stc / NDFramesPerSecond;
    f = stc % NDFramesPerSecond;
    return timeToVitc(h, m, s, f);
}
