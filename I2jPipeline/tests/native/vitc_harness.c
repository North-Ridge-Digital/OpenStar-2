/* vitc_harness.c -- compare the original TwcVitc conversions (called inside
 * the mapped I2JPipeline.exe) with the reconstructed src/TwcVitc.c.
 *
 * usage: vitc_harness <I2JPipeline.exe> <vitcToSerialTc> <vitcToNextValidSerialTc> <serialTcToVitc>
 *        (addresses in hex, from the DWARF low_pc; tests/native/run_native_tests.py)
 * Domain: every packed VITC with hh 0..25, mm/ss 0..61, ff 0..31 (both drop
 * modes), 2M pseudo-random 32-bit words, and every serial TC 0..2,600,000
 * plus 1M random 32-bit values (both drop modes).
 */
#include <stdio.h>
#include <stdlib.h>
#include "pe_map.h"

unsigned int vitcToSerialTc(unsigned int vitc, int drop);
unsigned int vitcToNextValidSerialTc(unsigned int vitc, int drop);
unsigned int serialTcToVitc(unsigned int stc, int drop);

typedef unsigned int (__cdecl *conv_fn)(unsigned int, int);

static unsigned int rng = 0x12345678u;
static unsigned int next_rand(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }

static long checked, bad[3];

static void check(int which, conv_fn orig, conv_fn mine, unsigned int x, int drop)
{
    unsigned int a = orig(x, drop), b = mine(x, drop);
    checked++;
    if (a != b && bad[which]++ < 5)
        printf("  MISMATCH fn%d x=0x%08X drop=%d orig=0x%08X rebuilt=0x%08X\n", which, x, drop, a, b);
}

int main(int argc, char **argv)
{
    conv_fn o[3], m[3] = { vitcToSerialTc, vitcToNextValidSerialTc, serialTcToVitc };
    const char *names[3] = { "vitcToSerialTc", "vitcToNextValidSerialTc", "serialTcToVitc" };
    unsigned int hh, mm, ss, ff, i;
    int drop, k;
    long delta;

    if (argc != 5) { fprintf(stderr, "usage: %s exe a1 a2 a3\n", argv[0]); return 2; }
    if (!pe_map_image(argv[1], &delta)) return 2;
    for (k = 0; k < 3; k++) o[k] = (conv_fn)(ULONG_PTR)(strtoul(argv[2 + k], NULL, 16) + delta);

    for (drop = 0; drop <= 1; drop++) {
        for (hh = 0; hh < 26; hh++) for (mm = 0; mm < 62; mm++) for (ss = 0; ss < 62; ss++)
            for (ff = 0; ff < 32; ff++) {
                unsigned int v = hh << 24 | mm << 16 | ss << 8 | ff;
                check(0, o[0], m[0], v, drop);
                check(1, o[1], m[1], v, drop);
            }
        for (i = 0; i < 2000000; i++) {
            unsigned int v = next_rand();
            check(0, o[0], m[0], v, drop);
            check(1, o[1], m[1], v, drop);
        }
        for (i = 0; i <= 2600000; i++) check(2, o[2], m[2], i, drop);
        for (i = 0; i < 1000000; i++) check(2, o[2], m[2], next_rand(), drop);
    }
    for (k = 0; k < 3; k++)
        printf("%-24s mismatches %ld\n", names[k], bad[k]);
    printf("calls compared: %ld\n", checked);
    return (bad[0] || bad[1] || bad[2]) ? 1 : 0;
}
