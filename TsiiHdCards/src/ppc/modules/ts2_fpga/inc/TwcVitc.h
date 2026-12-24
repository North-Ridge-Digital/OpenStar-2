/*
 * TwcVitc.h - VITC (SMPTE timecode) helpers of ts2_fpga.ko.
 *
 * A "vitc" is a packed timecode 0xHHMMSSFF (hour << 24 | minute << 16 | second << 8 |
 * frame), the same byte order as TSII_VITC {hour, minute, second, frame} read as a
 * big-endian word. A "serial timecode" (stc) is the frame count since 00:00:00:00, in
 * 29.97 drop-frame (drop != 0) or 30 fps non-drop counting.
 *
 * The four inline functions are from the DWARF (decl file ppc/modules/ts2_fpga/inc/TwcVitc.h,
 * lines 49, 69, 98 and 183; external, declared inline, never emitted out of line, so they
 * were gnu89 "extern inline"). Their bodies are taken from the places they were inlined
 * into (TwcVitc.c, fpga_thread). The return value of vitcToTime is never used: INFERRED.
 */
#ifndef _TWCVITC_H_
#define _TWCVITC_H_

/* TwcVitc.c (lines 10..24) */
extern const unsigned int NDFrameSerialRollover;
extern const unsigned int DFrameSerialRollover;
extern const unsigned int NDHalfDay;
extern const unsigned int DHalfDay;
extern const unsigned int NDFramesPerHour;
extern const unsigned int DFramesPerHour;
extern const unsigned int NDFramesPerMinute;
extern const unsigned int DFramesPerMinute;
extern const unsigned int DFramesPer10Minute;
extern const unsigned int NDFramesPerSecond;
extern const unsigned int DFramesPerSecond;

unsigned int vitcToSerialTc(unsigned int vitc, int drop);
unsigned int vitcToNextValidSerialTc(unsigned int vitc, int drop);
unsigned int serialTcToVitc(unsigned int stc, int drop);

/* line 49: split a vitc into its fields */
extern inline int vitcToTime(unsigned int vitc, unsigned int *h, unsigned int *m,
                             unsigned int *s, unsigned int *f)
{
    *h = vitc >> 24;
    *m = (vitc >> 16) & 0xFF;
    *s = (vitc >> 8) & 0xFF;
    *f = vitc & 0xFF;
    return 0;
}

/* line 69: pack fields into a vitc, no range check */
extern inline unsigned int timeTovitc(unsigned int h, unsigned int m, unsigned int s,
                                      unsigned int f)
{
    return (h << 24) | (m << 16) | (s << 8) | f;
}

/* line 98: pack fields into a vitc; 0xFFFFFFFF when a field is out of range */
extern inline unsigned int timeToVitc(unsigned int h, unsigned int m, unsigned int s,
                                      unsigned int f)
{
    if (h > 23 || m > 59 || s > 59 || f > 29)
        return 0xFFFFFFFF;
    return (h << 24) | (m << 16) | (s << 8) | f;
}

/* line 183: l - r in drop-frame serial timecode, wrapped into [-half day, +half day]
 * (2589408 = DFrameSerialRollover, 1294704 = DHalfDay, written as literals in the code) */
extern inline int vitcSnDiff(unsigned int l, unsigned int r)
{
    int diff = l - r;

    if (diff > 1294704)
        diff -= 2589408;
    else if (diff < -1294704)
        diff += 2589408;
    return diff;
}

#endif /* _TWCVITC_H_ */
