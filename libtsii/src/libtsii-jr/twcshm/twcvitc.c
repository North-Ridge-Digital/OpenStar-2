/* twcvitc.c -- original: i2jr\pc\src\i2jr_libtsii\twcshm\twcvitc.c (compiled as C).
 * Addresses: libtsii-jr.dll. Evidence: decomp_native/libtsii-jr/by_module/TwcVitc.c;
 * cross-reference G:\I2jPipeline\src\TwcVitc.c.
 */
#include <windows.h>
#include <stdio.h>
#include "twcvitc.h"

#ifdef TWCVITC_EXPOSE_STATICS
#define TWCVITC_STATIC
#else
#define TWCVITC_STATIC static
#endif

TWCVITC_STATIC int vitcToTime(unsigned int vitc, unsigned int* h, unsigned int* m, unsigned int* s, unsigned int* f);
TWCVITC_STATIC unsigned int vitcToSerialTcNoChecks(unsigned int vitc, int drop);
TWCVITC_STATIC unsigned int timeTovitc(unsigned int h, unsigned int m, unsigned int s, unsigned int f);
TWCVITC_STATIC unsigned int timeToVitc(unsigned int h, unsigned int m, unsigned int s, unsigned int f);

/* 0x10014EF0. Rejects frame>=30, second>=60, hour>=24 and the drop-frame holes
 * (frames 0,1 of second 0 of minutes not divisible by 10). Minutes are not range checked. */
unsigned int vitcToSerialTc(unsigned int vitc, int drop)
{
    unsigned int h, m, s, f;
    vitcToTime(vitc, &h, &m, &s, &f);
    if (f >= 30 || s >= 60 || h >= 24 || (drop && s == 0 && m % 10 != 0 && f < 2))
        return TWC_VITC_INVALID;
    return vitcToSerialTcNoChecks(vitc, drop);
}

/* 0x10015020 */
TWCVITC_STATIC int vitcToTime(unsigned int vitc, unsigned int* h, unsigned int* m, unsigned int* s, unsigned int* f)
{
    if (h == NULL || m == NULL || s == NULL || f == NULL)
        return 0;
    *h = vitc >> 24;
    *m = (vitc >> 16) & 0xFF;
    *s = (vitc >> 8) & 0xFF;
    *f = vitc & 0xFF;
    return 1;
}

/* 0x100150D0 */
TWCVITC_STATIC unsigned int vitcToSerialTcNoChecks(unsigned int vitc, int drop)
{
    unsigned int h, m, s, f, mr, stc;
    vitcToTime(vitc, &h, &m, &s, &f);
    if (!drop)
        return f + 1800 * m + 108000 * h + 30 * s;
    stc = 107892 * h + 17982 * (m / 10);
    mr = m % 10;
    if (mr != 0)
        stc += 1798 * mr + 2;
    stc += 30 * s;
    if (s != 0 && mr != 0)
        stc -= 2;
    stc += f;
    if (s == 0 && mr != 0)
        stc -= 2;
    return stc;
}

/* 0x100152A0. Invalid fields are clamped to the next valid time code first. */
unsigned int vitcToNextValidSerialTc(unsigned int vitc, int drop)
{
    unsigned int h, m, s, f;
    vitcToTime(vitc, &h, &m, &s, &f);
    if (f >= 30 || s >= 60 || h >= 24 || (drop && s == 0 && m % 10 != 0 && f < 2))
    {
        if (f >= 30)
            f = 0;
        if (s >= 60)
            s = 0;
        if (h >= 24)
            h = 0;
        if (drop && s == 0 && m % 10 != 0 && f < 2)
            f = 2;
        vitc = timeTovitc(h, m, s, f);
    }
    return vitcToSerialTcNoChecks(vitc, drop);
}

/* 0x10015450 */
TWCVITC_STATIC unsigned int timeTovitc(unsigned int h, unsigned int m, unsigned int s, unsigned int f)
{
    return f | (s << 8) | (m << 16) | (h << 24);
}

/* 0x100154A0. Wraps at one day. */
unsigned int serialTcToVitc(unsigned int stc, int drop)
{
    unsigned int v, h, m, r;
    if (drop)
        v = stc % TWC_VITC_FRAMES_PER_DAY_DF;
    else
        v = stc % TWC_VITC_FRAMES_PER_DAY_ND;
    if (!drop)
        return timeToVitc(v / 108000, v % 108000 / 1800, v % 108000 % 1800 / 30, v % 108000 % 1800 % 30);

    h = v / 107892;
    m = 10 * (v % 107892 / 17982);
    r = v % 107892 % 17982;
    if (r < 2)
        return timeToVitc(h, m, 0, r);
    r -= 2;
    m += r / 1798;
    r %= 1798;
    if (r >= 28)
        return timeToVitc(h, m, (r + 2) / 30, (r + 2) % 30);
    return timeToVitc(h, m, 0, r + 2);
}

/* 0x100156A0 */
TWCVITC_STATIC unsigned int timeToVitc(unsigned int h, unsigned int m, unsigned int s, unsigned int f)
{
    if (h <= 23 && m <= 59 && s <= 59 && f <= 29)
        return f | (s << 8) | (m << 16) | (h << 24);
    return TWC_VITC_INVALID;
}

/* 0x10015720. Drop-frame time code for the current UTC time. */
unsigned int VitcFromTod(void)
{
    SYSTEMTIME tc;
    unsigned int mins10, s, mm, ff;
    int frms;
    unsigned int vitc;
    GetSystemTime(&tc);
    mins10 = tc.wMinute - tc.wMinute % 10u;
    frms = (int)(30 * (tc.wMilliseconds + 1000 * (tc.wSecond + 60 * (tc.wMinute % 10u)))) / 1001;
    frms += 2 * ((frms - 2) / 1798);
    s = frms / 30 % 60;
    mm = mins10 + frms / 1800 % 60;
    ff = (unsigned int)(frms % 30);
    vitc = ff | (s << 8) | (mm << 16) | ((unsigned int)tc.wHour << 24);
    if (ff >= 30 || s >= 60 || tc.wHour >= 24u || (s == 0 && mm % 10u != 0 && ff < 2))
        printf("VitcFromTod: vitc bad\n");
    return vitc;
}
