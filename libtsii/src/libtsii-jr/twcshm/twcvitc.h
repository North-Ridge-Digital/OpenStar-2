/* twcvitc.h -- original: i2jr\pc\src\i2jr_libtsii\twcshm\twcvitc.h.
 * "vitc" here is the packed int hour<<24 | minute<<16 | second<<8 | frame (= VideoTimeCode::ToInt).
 * A serial time code is the frame number since midnight at 29.97 fps, either non-drop
 * (2592000 frames/day) or drop-frame (2589408 frames/day: frames 0 and 1 are skipped at the
 * start of every minute except minutes 0, 10, 20, ...).
 */
#ifndef TWCVITC_H
#define TWCVITC_H

#ifdef __cplusplus
extern "C" {
#endif

#define TWC_VITC_FRAMES_PER_DAY_DF 2589408
#define TWC_VITC_FRAMES_PER_DAY_ND 2592000
#define TWC_VITC_INVALID ((unsigned int)-1)

unsigned int vitcToSerialTc(unsigned int vitc, int drop);
unsigned int vitcToNextValidSerialTc(unsigned int vitc, int drop);
unsigned int serialTcToVitc(unsigned int stc, int drop);
unsigned int VitcFromTod(void);

/* Signed distance l - r between two drop-frame serial time codes, taken the short way round
 * the day. A static copy appears in each C++ object that uses it (BlenderImpl.obj 0x10017510,
 * BoardImpl.obj 0x1001BEC0), so it is defined static in a shared header. INFERRED: this header. */
static int vitcSnDiff(unsigned int l, unsigned int r)
{
    int diff = (int)(l - r);
    if (diff > TWC_VITC_FRAMES_PER_DAY_DF / 2)
        return diff - TWC_VITC_FRAMES_PER_DAY_DF;
    if (diff >= -(TWC_VITC_FRAMES_PER_DAY_DF / 2))
        return diff;
    return diff + TWC_VITC_FRAMES_PER_DAY_DF;
}

/* File-static in the original (no C decoration in the PDB); exposed here for the tests. */
#ifdef TWCVITC_EXPOSE_STATICS
int vitcToTime(unsigned int vitc, unsigned int* h, unsigned int* m, unsigned int* s, unsigned int* f);
unsigned int vitcToSerialTcNoChecks(unsigned int vitc, int drop);
unsigned int timeTovitc(unsigned int h, unsigned int m, unsigned int s, unsigned int f);
unsigned int timeToVitc(unsigned int h, unsigned int m, unsigned int s, unsigned int f);
#endif

#ifdef __cplusplus
}
#endif

#endif /* TWCVITC_H */
