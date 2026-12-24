/*
 * board/twc/dash31/cmd_twc.c -- TWC bring-up / test commands of the
 * IntelliStar 2 HD card U-Boot (TSTORM2 decoder, MISTRAL encoder).
 *
 * RECONSTRUCTED from dec.u-boot.bin (TU with got2+0x8000 = 0xffff2da4,
 * 0xfffc2e9c..0xfffc58e0) and enc.u-boot.bin (got2+0x8000 = 0xffffd3b0).
 * File name INFERRED.  It must be a separate object linked right after
 * cmd_katmai.o: its code follows do_bootstrap and precedes libppc4xx's dcr.o,
 * and its U_BOOT_CMD entries follow "bootstrap" in .u_boot_cmd.
 *
 * Each function: [dec 0xADDR, enc 0xADDR].  INFERRED marks guesses
 * (names of statics, variable layout).  TWC quirks/bugs are kept on purpose
 * and flagged "QUIRK".
 *
 * Hardware used here:
 *  - FPGA register window (video/audio engine) mapped by tlbtabB at
 *    EA 0x90040000 (-> PLB 0xd_c000_0000, PCIe outbound space), 32-bit
 *    little-endian registers: all accesses go through twc_swab32().
 *  - board FPGA (EBC CS1, 0xfe000000): 16-bit registers at 0xfe000000+4*n.
 *  - GPIO0: LEDs on GPIO29..31, 29.97/30 Hz select on GPIO26.
 *  - I2C bus 1: clock synthesiser (rev B: 0x6c, rev C: 0x68..0x6b).
 */

#include <common.h>
#include <command.h>
#include <i2c.h>
#include <ppc4xx.h>
#include <asm/processor.h>
#include <asm/io.h>
#include <pci.h>
#ifdef CONFIG_MISTRAL
#include <spi.h>
#include <asm-ppc/gpio.h>
#endif

#include "twc_font_8x16.h"

/* cpu/ppc4xx/dcr.S (self-modifying, lives in .data) */
extern unsigned long get_dcr(unsigned short dcrn);
extern unsigned long set_dcr(unsigned short dcrn, unsigned long value);

#define FPGA_WIN	0x90040000	/* CFG_TWC_FPGA_WIN */
#define FPGA_REG16(n)	(*(volatile unsigned short *)(0xfe000000 + 4 * (n)))

#define WAV_ADDR	0x10000000	/* wplay: WAV image loaded here */
#define FB_WIDTH	1920
#define FB_HEIGHT	1080

/*-------------------------------------------------------------------------
 * data
 *-----------------------------------------------------------------------*/

/* [dec 0xfffebe04] .data -- framebuffer base used by gecho / 1080 */
static unsigned long fb_base = 0x00200000;

/*
 * [dec 0xfffebe08] .data -- FPGA register init list for "1080"
 * ({register offset, value}, terminated by -1).
 */
static const unsigned long init_1080[][2] = {
	{0x6004, 0x0}, {0x100c, 0x0}, {0x1010, 0x0}, {0x1014, 0x3c00},
	{0x1018, 0x0}, {0x1028, 0x0}, {0x102c, 0x0}, {0x1030, 0x3c00},
	{0x1034, 0x0}, {0x1038, 0x0}, {0x1400, 0xa000}, {0x1404, 0x4b00},
	{0x1408, 0x0}, {0x140c, 0x1}, {0x1410, 0x0}, {0x1414, 0xd000},
	{0x1418, 0x2580}, {0x141c, 0x0}, {0x1420, 0x1}, {0x1424, 0x0},
	{0x1428, 0x0}, {0x2400, 0x1}, {0x2404, 0x2}, {0x2408, 0x3},
	{0x2800, 0x21c}, {0x2804, 0x780}, {0x2808, 0x1}, {0x280c, 0x1},
	{0x2810, 0x8239}, {0x2814, 0x0}, {0x2818, 0x2d0}, {0x281c, 0x500},
	{0x2820, 0x1}, {0x2824, 0x1}, {0x2828, 0x0}, {0x282c, 0x0},
	{0x2c00, 0x0}, {0x2c10, 0x0}, {0x2c14, 0x4cf103}, {0x2c18, 0x3f14c},
	{0x2c1c, 0x0}, {0x3000, 0x0}, {0x3010, 0x0}, {0x3014, 0x4cf103},
	{0x3018, 0x3f14c}, {0x301c, 0x0}, {0x3400, 0x5}, {0x3404, 0x1},
	{0x3800, 0x5}, {0x3804, 0x1}, {0x3c00, 0x1}, {0x3c30, 0xfc},
	{0x3c34, 0x0}, {0x3c38, 0x24}, {0x3c3c, 0x40}, {0x3c40, 0x24},
	{0x3c44, 0x0}, {0x3c48, 0xfc}, {0x3c4c, 0x20}, {0x3c50, 0x40},
	{0x3c54, 0x20}, {0x3c58, 0x0}, {0x3c5c, 0x0}, {0x4000, 0xff},
	{0x4004, 0xff}, {0x4008, 0xff}, {0x400c, 0xff}, {0x4010, 0xff},
	{0x4014, 0xff}, {0x4018, 0xff}, {0x401c, 0xff}, {0x4020, 0xff},
	{0x4024, 0xff}, {0x4028, 0xff}, {0x402c, 0xff}, {0x4060, 0x0},
	{0x4c00, 0x1}, {0x4c08, 0x1}, {0x4c3c, 0x0}, {0x4c04, 0x1},
	{0x4c40, 0x608}, {0x4c44, 0x1e}, {0x4c48, 0x5b}, {0x4c4c, 0x640},
	{0x6000, 0x118}, {0x6004, 0x118}, {0x6008, 0x15}, {0x600c, 0xf},
	{0x6010, 0x1ff}, {0x6014, 0x463},
	{0xffffffff, 0xffffffff}
};

/*
 * [dec 0xfffec4ec] .data -- audio DMA double buffer (host RAM physical
 * address handed to FPGA register 0x1400).  1600 frames x 6 ch x 16 bit
 * = 0x4b00 bytes each: 0xa000 and 0xeb00.
 */
static unsigned long audio_buf = 0xa000;

/* [dec 0xfffe109c] .rodata -- one sine period, (short)(32767*sin(2*pi*i/256)) */
static const short sine_table[256] = {
	     0,    804,   1607,   2410,   3211,   4011,   4807,   5601,
	  6392,   7179,   7961,   8739,   9511,  10278,  11038,  11792,
	 12539,  13278,  14009,  14732,  15446,  16150,  16845,  17530,
	 18204,  18867,  19519,  20159,  20787,  21402,  22004,  22594,
	 23169,  23731,  24278,  24811,  25329,  25831,  26318,  26789,
	 27244,  27683,  28105,  28510,  28897,  29268,  29621,  29955,
	 30272,  30571,  30851,  31113,  31356,  31580,  31785,  31970,
	 32137,  32284,  32412,  32520,  32609,  32678,  32727,  32757,
	 32767,  32757,  32727,  32678,  32609,  32520,  32412,  32284,
	 32137,  31970,  31785,  31580,  31356,  31113,  30851,  30571,
	 30272,  29955,  29621,  29268,  28897,  28510,  28105,  27683,
	 27244,  26789,  26318,  25831,  25329,  24811,  24278,  23731,
	 23169,  22594,  22004,  21402,  20787,  20159,  19519,  18867,
	 18204,  17530,  16845,  16150,  15446,  14732,  14009,  13278,
	 12539,  11792,  11038,  10278,   9511,   8739,   7961,   7179,
	  6392,   5601,   4807,   4011,   3211,   2410,   1607,    804,
	     0,   -804,  -1607,  -2410,  -3211,  -4011,  -4807,  -5601,
	 -6392,  -7179,  -7961,  -8739,  -9511, -10278, -11038, -11792,
	-12539, -13278, -14009, -14732, -15446, -16150, -16845, -17530,
	-18204, -18867, -19519, -20159, -20787, -21402, -22004, -22594,
	-23169, -23731, -24278, -24811, -25329, -25831, -26318, -26789,
	-27244, -27683, -28105, -28510, -28897, -29268, -29621, -29955,
	-30272, -30571, -30851, -31113, -31356, -31580, -31785, -31970,
	-32137, -32284, -32412, -32520, -32609, -32678, -32727, -32757,
	-32767, -32757, -32727, -32678, -32609, -32520, -32412, -32284,
	-32137, -31970, -31785, -31580, -31356, -31113, -30851, -30571,
	-30272, -29955, -29621, -29268, -28897, -28510, -28105, -27683,
	-27244, -26789, -26318, -25831, -25329, -24811, -24278, -23731,
	-23169, -22594, -22004, -21402, -20787, -20159, -19519, -18867,
	-18204, -17530, -16845, -16150, -15446, -14732, -14009, -13278,
	-12539, -11792, -11038, -10278,  -9511,  -8739,  -7961,  -7179,
	 -6392,  -5601,  -4807,  -4011,  -3211,  -2410,  -1607,   -804,
};

/* [dec 0xfffe1050] .rodata -- clock synthesiser programming data */
static const unsigned char pll_revb_pt2[16] = {	/* reg 0x14.. (first byte = register) */
	0x14, 0x0c, 0x6f, 0x02, 0x03, 0x03, 0xdb, 0x76,
	0x72, 0x07, 0xdb, 0x76, 0x72, 0x07, 0x00, 0x00
};
static const unsigned char pll_revb_pt3[16] = {	/* reg 0x34.. */
	0x34, 0x0c, 0x6f, 0x02, 0x09, 0x09, 0xc0, 0x04,
	0x82, 0x07, 0xc0, 0x04, 0x82, 0x07, 0x00, 0x00
};
#ifdef CONFIG_TSTORM2
static const unsigned char pll_revc_data[28] = {	/* 26 used; [0] = 0x01 */
	0x01, 0x18, 0x01, 0x0b, 0x00, 0x5b, 0xf4, 0xa2,
	0xe1, 0x00, 0x30, 0x2f, 0x52, 0x24, 0x0b, 0x0b,
	0x02, 0x02, 0x0a, 0x0a, 0x38, 0x39, 0x3a, 0x33,
	0x3c, 0x35, 0x00, 0x00
};
static const int pll_revc_addr[4] = { 0x69, 0x6a, 0x68, 0x6b };
#endif

/* .bss [dec 0xfffed600..0xfffed65c]; INFERRED names/grouping */
static unsigned long wav_data_size;		/* 0xfffed600 */
static unsigned long wav_data;			/* 0xfffed604 */
static volatile int frame_count;		/* 0xfffed60c */
static unsigned char *wav_hdr;			/* 0xfffed610 */
static int wav_channels;			/* 0xfffed614 */
static int gecho_x, gecho_y;			/* 0xfffed650/654 */
static int frame_irq_installed;			/* 0xfffed658 */

/*-------------------------------------------------------------------------
 * helpers
 *-----------------------------------------------------------------------*/

/* [dec 0xfffc2e9c, enc 0xfffc2f48] */
unsigned long twc_swab32(unsigned long v)
{
	return (v << 24) | ((v << 8) & 0x00ff0000) |
	       ((v >> 8) & 0x0000ff00) | (v >> 24);
}

/* [dec 0xfffc2ec4, enc 0xfffc2f70] write a 32-bit LE FPGA register.  INFERRED name. */
void fpga_write(unsigned long reg, unsigned long val)
{
	*(volatile unsigned long *)(FPGA_WIN + reg) = twc_swab32(val);
}

/* [dec 0xfffc2efc, enc 0xfffc2fa8] 32-bit bit reversal (IBM <-> LSB-0 bit numbering) */
static unsigned long bitrev32(unsigned long v)
{
	unsigned long r = 0;
	int i;

	for (i = 0; i < 32; i++) {
		r <<= 1;
		if (v & 1)
			r |= 1;
		v >>= 1;
	}
	return r;
}

/* [dec 0xfffc2f30, enc 0xfffc2fdc] identical second copy of fpga_write (static).
 * Used by the resize helpers.  INFERRED name. */
static void fpga_wr(unsigned long reg, unsigned long val)
{
	*(volatile unsigned long *)(FPGA_WIN + reg) = twc_swab32(val);
}

/* [dec 0xfffc2f68, enc 0xfffc3014] pack 3 bytes (RGB) into a LE word.  Not referenced
 * except by 0xfffc2f98.  INFERRED name. */
static unsigned long rgb24_le(const unsigned char *p)
{
	return twc_swab32((((p[0] << 8) | p[1]) << 8 | p[2]) << 8);
}

/* [dec 0xfffc2f98, enc 0xfffc3044] write 4 RGB entries from a palette struct to
 * consecutive FPGA registers (*reg advanced).  No caller in the image
 * (dead code).  INFERRED name and argument meaning. */
static void fpga_load_rgb4(unsigned long *reg, const unsigned char *base,
			   int col, int row)
{
	int i = 12 * row + col;

	fpga_wr(*reg, rgb24_le(base + 5264 + i)); *reg += 4;
	fpga_wr(*reg, rgb24_le(base + 5267 + i)); *reg += 4;
	fpga_wr(*reg, rgb24_le(base + 5270 + i)); *reg += 4;
	fpga_wr(*reg, rgb24_le(base + 5273 + i)); *reg += 4;
}

/* [dec 0xfffc3060, enc 0xfffc310c] resize output position.  QUIRK: x is ignored. */
static void resize_pos(int x, int y)
{
	fpga_wr(0x6000, 0x118);
	fpga_wr(0x6008, (y & 0xfffe) + 21);
}

/* [dec 0xfffc30a0, enc 0xfffc314c] resize scaler setup: w in 240..1920, h in 136..1080.
 * QUIRK: the vertical ratio is written to 0x2808 (overwriting the 1 just
 * written there) -- probably meant 0x2810. */
static void resize_set(unsigned int w, int h)
{
	int hh;

	if (w - 240 > 0x690 || (unsigned int)(h - 136) > 0x3b0)
		return;
	hh = (h & 0xfffe) / 2;
	fpga_wr(0x2800, hh);
	fpga_wr(0x2804, w);
	fpga_wr(0x2808, 1);
	fpga_wr(0x280c, 0x780000 / w);
	fpga_wr(0x2808, 0x21c000 / hh);
}

/* [dec 0xfffc3148, enc 0xfffc31f4] frame interrupt (UIC IRQ 91): ack and count */
static void frame_isr(void *arg)
{
	fpga_write(0x6420, 1);
	frame_count++;
}

/* [dec 0xfffc319c, enc 0xfffc3248] wait for the next frame interrupt */
static void wait_frame(void)
{
	int c = frame_count;

	while (frame_count == c)
		;
}

/* [dec 0xfffc31e8, enc 0xfffc3294] draw one glyph at (gecho_x, gecho_y), 2x scaled,
 * ARGB 0xff0000ff, then advance 16 pixels. */
static void gecho_char(int c)
{
	const unsigned char *g = &twc_font_8x16[c * 16];
	unsigned long *line = (unsigned long *)(fb_base) +
			      FB_WIDTH * gecho_y + gecho_x;
	int row, bit;

	for (row = 0; row < 16; row++) {
		unsigned char bits = *g++;
		unsigned long *p = line;

		for (bit = 0; bit < 8; bit++) {
			if (bits & 0x80) {
				p[0] = 0xff0000ff;
				p[1] = 0xff0000ff;
				p[FB_WIDTH] = 0xff0000ff;
				p[FB_WIDTH + 1] = 0xff0000ff;
			}
			bits <<= 1;
			p += 2;
		}
		line += 2 * FB_WIDTH;
	}
	gecho_x += 16;
}

/* [dec 0xfffc32ac, enc 0xfffc3358] swap the bytes of a 16-bit value */
static unsigned short swab16v(unsigned short v)
{
	return (v << 8) | (v >> 8);
}

/* [dec 0xfffc32c8, enc 0xfffc3374] convert one 1600-sample block of 16-bit WAV audio
 * (mono or stereo) into the 6-channel FPGA layout. */
static void wav_to_6ch(unsigned short *src, unsigned short *dst)
{
	int i, j = 0;

	for (i = 0; i < 1600; i++, dst += 6) {
		if (wav_channels == 1) {
			dst[0] = dst[1] = dst[2] = dst[3] = dst[4] = dst[5] = src[i];
		} else {
			dst[0] = src[j];  dst[1] = src[j + 1];
			dst[2] = src[j];  dst[3] = src[j + 1];
			dst[4] = src[j];  dst[5] = src[j + 1];
			j += 2;
		}
	}
}

/* [dec 0xfffc339c, enc 0xfffc3448] print a 4-character tag */
static void print_tag(const unsigned char *p)
{
	char buf[5];
	int i;

	for (i = 0; i < 4; i++)
		buf[i] = *p++;
	buf[4] = 0;
	printf("%s\n", buf);
}

#ifdef CONFIG_MISTRAL
/* [enc 0xfffc34b4] list set bits, IBM numbering, MSB first */
static void print_bits(unsigned long v)
{
	int i;

	for (i = 0; i < 32; i++)
		if (v & (0x80000000 >> i))
			printf("%2d ", i);
	printf("\n");
}
#else
/* [dec 0xfffc3408] list set bits, IBM numbering, scanning from LSB */
static void print_bits(unsigned long v)
{
	int i;

	for (i = 31; i >= 0; i--) {
		if (v & 1)
			printf("%2d ", i);
		v >>= 1;
	}
	printf("\n");
}
#endif

/*
 * [dec 0xfffc3478, enc 0xfffc3528]  program the rev B clock synthesiser
 * (I2C bus 1, chip 0x6c).  The encoder prints "PLL configured".
 */
int pll_config_revb(void)
{
	unsigned char v = 4;
	unsigned char pt2[16], pt3[16];
	int rc;

	memcpy(pt2, pll_revb_pt2, 16);
	memcpy(pt3, pll_revb_pt3, 16);
	if (i2c_set_bus_num(1) != 0) {
		printf("FAILED to set I2c bus number\n");
		return -1;
	}
	if ((rc = i2c_write(0x6c, 0x81, 1, &v, 1)) != 0) {
		printf("FAILED to write to PLL error %d\n", rc);
		goto fail;
	}
	if ((rc = i2c_write(0x6c, 0x14, 0, pt2, 14)) != 0) {
		printf("FAILED to write to PLL point 2 error %d\n", rc);
		goto fail;
	}
	if ((rc = i2c_write(0x6c, 0x34, 0, pt3, 14)) != 0) {
		printf("FAILED to write to PLL point 3 error %d\n", rc);
		goto fail;
	}
	i2c_set_bus_num(0);
#ifdef CONFIG_MISTRAL
	printf("PLL configured\n");
#else
	printf("REV B PLL configured\n");
#endif
	return 0;
fail:
	i2c_set_bus_num(0);
	return -1;
}

#ifdef CONFIG_TSTORM2
/*
 * [dec 0xfffc358c]  rev C clock synthesiser: probe 0x69/0x6a/0x68/0x6b,
 * read back 25 bytes from register 1, skip programming if already equal,
 * else write the 26-byte block (with alen 0: first byte is the register).
 */
int pll_config_revc(void)
{
	unsigned char data[26], rd[25];
	int i, j, chip = 0, rc = 0;

	memcpy(data, pll_revc_data, 26);
	if (i2c_set_bus_num(1) != 0) {
		printf("FAILED to set I2c bus number\n");
		return -1;
	}
	for (i = 0; ; i++) {
		chip = pll_revc_addr[i];
		rc = i2c_write(chip, 1, 0, data, 1);
		if (rc == 0) {
			rc = i2c_read(chip, 1, 0, rd, 25);
			if (rc == 0) {
				for (j = 1; j < 25; j++)
					if (rd[j] != data[j + 1])
						break;
				if (j == 25) {
					i2c_set_bus_num(0);
					printf("REV C PLL already configured at address %X\n", chip);
					return 0;
				}
				rc = i2c_write(chip, 1, 0, data, 26);
				if (rc == 0) {
					i2c_set_bus_num(0);
					printf("REV C PLL configured at address %X\n", chip);
					return 0;
				}
			}
		}
		if (i == 3)
			break;
	}
	printf("FAILED to write to PLL using any address.  Error %d\n", rc);
	i2c_set_bus_num(0);
	return -1;
}
#endif

/* [dec 0xfffc36e4, enc 0xfffc3638] */
int do_pll(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
#ifdef CONFIG_TSTORM2
	if (getenv("revb") != NULL)
		return pll_config_revb();
	return pll_config_revc();
#else
	return pll_config_revb();
#endif
}

/* [dec 0xfffc3738, enc 0xfffc365c]  QUIRK: the "exceeds 65535" message prints the
 * register number, not the value. */
int do_fpga_reg_write(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long reg, val;

	if (argc != 3) {
		printf("usage: %s reg_num new_value (in hex)\n", argv[0]);
		return -1;
	}
	reg = simple_strtoul(argv[1], NULL, 16);
	if (reg > 0xff) {
		printf("FPGA register %u exceeds %u\n", reg, 255);
		return -1;
	}
	val = simple_strtoul(argv[2], NULL, 16);
	if (val > 0xffff) {
		printf("FPGA value %u exceeds 65535\n", reg);
		return -1;
	}
	printf("Writing FPGA reg 0x%x with 0x%04x\n", reg, val);
	FPGA_REG16(reg) = val;
	return 0;
}

/* [dec 0xfffc380c, enc 0xfffc3730] */
int do_fpga_reg_read(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long reg;

	if (argc != 2) {
		printf("usage: %s reg_num (in hex)\n", argv[0]);
		return -1;
	}
	reg = simple_strtoul(argv[1], NULL, 16);
	if (reg > 0xff) {
		printf("FPGA register %u exceeds %u\n", reg, 255);
		return -1;
	}
	printf("FPGA reg 0x%x reads ", reg);
	printf("0x%04x\n", FPGA_REG16(reg));
	return 0;
}

/*
 * [dec 0xfffc38b8, enc 0xfffc37dc]  atable32 addr f1 [f2..f6]: 1600 frames x 6 x 32-bit
 * sine samples (<<13) at addr.  QUIRK: with only "addr" the frequencies
 * are uninitialised stack.
 */
int do_atable32(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long freq[6], inc[6], phase[6], smp[6];
	unsigned long *p, *end;
	int i;

	if (argc < 2) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 0;
	}
	p = (unsigned long *)simple_strtoul(argv[1], NULL, 16);
	if (argc == 3) {
		freq[0] = simple_strtoul(argv[2], NULL, 10);
		printf("Using %d hz for all 6 channels\n", freq[0]);
		freq[1] = freq[2] = freq[3] = freq[4] = freq[5] = freq[0];
	} else if (argc > 3) {
		for (i = 0; i < argc - 2; i++) {
			freq[i] = simple_strtoul(argv[i + 2], NULL, 10);
			printf("Using %d hz for channel %d\n", freq[i], i + 1);
		}
	}
	for (i = 0; i < 6; i++) {
		phase[i] = 0;
		inc[i] = (freq[i] << 16) / 48000;
	}
	end = p + 6 * 1600;
	do {
		for (i = 0; i < 6; i++) {
			smp[i] = sine_table[(phase[i] >> 8) & 0xff];
			phase[i] += inc[i];
			if (phase[i] > 0x10000)
				phase[i] -= 0x10000;
		}
		for (i = 0; i < 6; i++)
			p[i] = smp[i] << 13;
		p += 6;
	} while (p != end);
	return 0;
}

/*
 * [dec 0xfffc3aa0, enc 0xfffc39c4]  atable f1 [f2..f6]: 6400 frames x 6 x 16-bit
 * byte-swapped sine samples at physical 0xa000 (the audio buffers).
 */
int do_atable(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long freq[6], inc[6], phase[6];
	unsigned long s[6];
	unsigned long *p;
	int i, v;

	if (argc < 2) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 0;
	}
	freq[0] = simple_strtoul(argv[1], NULL, 10);
	if (argc == 2) {
		printf("Using %d hz for all 6 channels\n", freq[0]);
		freq[1] = freq[2] = freq[3] = freq[4] = freq[5] = freq[0];
	} else {
		if (argc < 7) {
			printf("You must specify all 6 frequencies\n");
			return 0;
		}
		for (i = 0; i < 5; i++)
			freq[i + 1] = simple_strtoul(argv[i + 2], NULL, 10);
	}
	for (i = 0; i < 6; i++) {
		phase[i] = 0;
		inc[i] = (freq[i] << 16) / 48000;
	}
	for (p = (unsigned long *)0xa000; ; p += 3) {
		for (i = 0; i < 6; i++) {
			v = sine_table[(phase[i] >> 8) & 0xff];
			phase[i] += inc[i];
			s[i] = ((v << 8) & 0xff00) | ((v >> 8) & 0xff);
			if (phase[i] > 0x10000)
				phase[i] -= 0x10000;
		}
		p[0] = (s[0] << 16) + s[1];
		p[1] = (s[2] << 16) + s[3];
		p[2] = (s[4] << 16) + s[5];
		if (p == (unsigned long *)0x1cbf4)
			break;
	}
	return 0;
}

/*
 * [dec 0xfffc3c8c, enc 0xfffc3bb0]  gecho X Y args...: render text into the framebuffer.
 * Each argument is preceded by a blank glyph.  (The help text promises
 * "\c suppresses newline", which is not implemented.)
 */
int do_gecho(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	int i, c;
	char *s;

	if (argc < 3) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 0;
	}
	gecho_x = simple_strtoul(argv[1], NULL, 10);
	gecho_y = simple_strtoul(argv[2], NULL, 10);
	for (i = 3; i != argc; i++) {
		s = argv[i];
		c = ' ';
		do {
			gecho_char(c);
			c = (unsigned char)*s++;
		} while (c);
	}
	return 0;
}

/* [dec 0xfffc3d4c, enc 0xfffc3c70]  sswitch 0|1: video source HD-SDI / DaVinci ("Davinchi") */
int do_sswitch(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	if (argc < 2) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 0;
	}
	if (simple_strtoul(argv[1], NULL, 10)) {
		fpga_write(0x4c3c, 1);
		printf("Source set to Davinchi\n");
	} else {
		fpga_write(0x4c3c, 0);
		printf("Source set to HD-SDI input\n");
	}
	return 0;
}

/* [dec 0xfffc3de0, enc 0xfffc3d04]  QUIRK: argc > 3 is accepted but argv[4] is used */
int do_resize(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long w, h, x, y;

	if (argc < 4) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 0;
	}
	w = simple_strtoul(argv[1], NULL, 10);
	h = simple_strtoul(argv[2], NULL, 10);
	x = simple_strtoul(argv[3], NULL, 10);
	y = simple_strtoul(argv[4], NULL, 10);
	resize_set(w, h);
	resize_pos(x, y >> 1);
	return 0;
}

/* [dec 0xfffc3ea0, enc 0xfffc3dc4]  fw addr val -- addr hex, val DECIMAL.  QUIRK: argc 2
 * reads argv[2] == NULL. */
int do_fw(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long addr, val;

	if (argc < 2) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 0;
	}
	addr = simple_strtoul(argv[1], NULL, 16);
	val = simple_strtoul(argv[2], NULL, 10);
	fpga_write(addr, val);
	return 0;
}

/* [dec 0xfffc3f28, enc 0xfffc3e4c]  fr addr [count] */
int do_fr(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long addr, count = 1, v;

	if (argc == 1) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 0;
	}
	addr = simple_strtoul(argv[1], NULL, 16);
	if (argc > 2)
		count = simple_strtoul(argv[2], NULL, 16);
	for (; count-- != 0; addr += 4) {
		v = twc_swab32(*(volatile unsigned long *)(FPGA_WIN + addr));
		printf("FPGA Register %08X = %08X (%d)\n", addr, v, v);
	}
	return 0;
}

/*
 * [dec 0xfffc3ff4, enc 0xfffc3f18]  gradient [type [addr [flip]]] -- 1920x1080 ARGB test
 * patterns.  flip=1 (default): A in the MS byte (0xAARRGGBB); flip=0:
 * 0xRRGGBBAA.  Types: 0 two-axis ramp, 1 R/G/B horizontal ramps in three
 * bands, 2 vertical ramp in three colour columns, 3 eight colour bars with
 * horizontal ramp, 4 the same with 64 bands, 8 alpha ramp over existing
 * picture.  Types 0 and 2 also apply the type 8 check afterwards (no-op).
 */
int do_gradient(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long type = 0, addr = 0x200000, flip = 1;
	unsigned long *p, *q, v, px;
	unsigned int row, x, k, g, m;

	if (argc > 1) {
		type = simple_strtoul(argv[1], NULL, 10);
		if (argc > 2) {
			addr = simple_strtoul(argv[2], NULL, 16);
			if (argc != 3)
				flip = simple_strtoul(argv[3], NULL, 10);
		}
	}
	printf("flip_bytes = %d\n", flip);
	p = (unsigned long *)addr;

	if (type == 0) {
		q = p;
		for (k = 0; k != 108000; k += 100) {
			g = k / 422;
			for (x = 0; x < 1920; x++) {
				unsigned int r = 256 - x * 10 / 75;
				unsigned int b = (x * 10 / 75) << 16;

				if (r == 256)
					r = 255;
				if (g > 255)
					g = 255;
				if (flip)
					q[x] = (g << 8) | b | 0xff000000;
				else
					q[x] = (g << 8) | 0xff | b | (r << 24);
			}
			q += 1920;
		}
		p = (unsigned long *)(addr + 1920 * 1080 * 4);
	} else if (type == 1) {
		for (row = 0; row < 1080; row++) {
			for (x = 0, k = 0; x < 1920; x++, k += 10) {
				v = k / 75;
				switch (row / 360) {
				case 0: *p++ = flip ? (v << 16) | 0xff000000 : (v << 24) | 0xff; break;
				case 1: *p++ = flip ? (v << 8) | 0xff000000 : (v << 16) | 0xff; break;
				case 2: *p++ = flip ? v | 0xff000000 : (v << 8) | 0xff; break;
				}
			}
		}
	} else if (type == 2) {
		for (k = 0; k != 108000; k += 100) {
			g = k / 422;
			for (x = 0; x < 1920; x++) {
				if (g > 255)
					g = 255;
				switch (x / 640) {
				case 0: px = flip ? (g << 16) | 0xff000000 : (g << 24) | 0xff; break;
				case 1: px = flip ? (g << 8) | 0xff000000 : (g << 16) | 0xff; break;
				case 2: px = flip ? g | 0xff000000 : (g << 8) | 0xff; break;
				default: px = 0xff; break;
				}
				p[x] = px;
			}
			p += 1920;
		}
		p = (unsigned long *)(addr + 1920 * 1080 * 4);
	} else if (type == 3) {
		for (row = 0; row < 1080; row++) {
			m = row / 135;
			for (x = 0, k = 0; x < 1920; x++, k += 10) {
				v = k / 75;
				if (flip) {
					px = (m & 1) ? (v << 16) | 0xff000000 : 0xff000000;
					if (m & 2) px |= v << 8;
					if (m & 4) px |= v;
				} else {
					px = (m & 1) ? (v << 24) | 0xff : 0xff;
					if (m & 2) px |= v << 16;
					if (m & 4) px |= v << 8;
				}
				p[x] = px;
			}
			p += 1920;
		}
		return 0;
	}

	if (type == 4) {
		for (k = 0; k != 1080000; k += 1000) {
			m = k / 16875;
			for (x = 0, row = 0; x < 1920; x++, row += 10) {
				v = row / 75;
				if (flip) {
					px = (m & 1) ? (v << 16) | 0xff000000 : 0xff000000;
					if (m & 2) px |= v << 8;
					if (m & 4) px |= v;
				} else {
					px = (m & 1) ? (v << 24) | 0xff : 0xff;
					if (m & 2) px |= v << 16;
					if (m & 4) px |= v << 8;
				}
				p[x] = px;
			}
			p += 1920;
		}
	} else if (type == 8) {
		for (row = 0; row < 1080; row++) {
			for (x = 0, k = 0; x < 1920; x++, k += 10) {
				v = k / 75;
				if (flip)
					p[x] = (v << 24) | (p[x] & 0x00ffffff);
				else
					p[x] = v | (p[x] & 0xffffff00);
			}
			p += 1920;
		}
	}
	return 0;
}

/* [dec 0xfffc44fc, enc 0xfffc4420]  write/read-back stress loop on one board-FPGA register */
int do_fpga_reg_loop(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long reg, fails = 0, total = 0;
	unsigned short v = 0;
	volatile unsigned short *r;
	int i, bad = 0;

	if (argc != 2) {
		printf("usage: %s reg_num (in hex)\n", argv[0]);
		return -1;
	}
	reg = simple_strtoul(argv[1], NULL, 16);
	if (reg > 0xff) {
		printf("FPGA register %u exceeds %u\n", reg, 255);
		return -1;
	}
	printf("Reading/writing FPGA reg 0x%x\n", reg);
	printf("Hit control-C to stop\n");
	r = &FPGA_REG16(reg);
	while (!ctrlc()) {
		*r = v; *r = v; *r = v; *r = v; *r = v;
		for (i = 0; i < 4; i++) {
			if (*r != v) {
				fails++;
				bad = 1;
			}
		}
		total += 4;
		v++;
		if ((v & 0xff) == 0) {
			puts(bad ? "F" : ".");
			bad = 0;
			if ((v & 0x3fff) == 0)
				puts("\n");
		}
	}
	puts("\n");
	printf("Total failures %u out of %u\n", fails, total);
	return 0;
}

/*
 * [dec 0xfffc4660, enc 0xfffc45b0]  boot progress LEDs (GPIO29..31):
 * code bit0 -> GPIO0_OR 0x2, bit1 -> 0x4, bit2 -> 0x1.
 * Called with 1 (board_early_init_f), 2 (board_early_init_r) and
 * 3 (end of board_init_r, before main_loop -- lib_ppc/board.c delta).
 */
void boot_led(unsigned int code)
{
	unsigned long or;

	if (code > 7)
		return;
	or = in32(GPIO0_OR);
	out32(GPIO0_OR, (or & ~7) | ((code & 1) << 1) | ((code & 4) ? 1 : 0) |
			((code & 2) << 1));
}

/* [dec 0xfffc46c8, enc 0xfffc4618] */
int do_boot_led(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long v;

	if (argc != 2) {
		printf("usage: %s value (0-7)\n", argv[0]);
		return -1;
	}
	v = simple_strtoul(argv[1], NULL, 16);
	if (v > 7) {
		printf("Invalid value %s\n", argv[1]);
		return -1;
	}
	boot_led(v);
	return 0;
}

/* [dec 0xfffc474c, enc 0xfffc469c]  syncreg 29|30 -- 29.97 / 30 Hz timing in the FPGA and
 * the GPIO26 output */
int do_syncreg(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long rate, bit;

	if (argc < 2) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 0;
	}
	rate = simple_strtoul(argv[1], NULL, 10);
	if (rate != 29 && rate != 30) {
		printf("Specify 29 or 30, read %d\n", rate);
		printf("Usage:\n%s\n", cmdtp->usage);
		return 0;
	}
	if (rate == 29) {
		fpga_write(0x4c40, 0x608);
		bit = 0;
		fpga_write(0x4c44, 0x1e);
		fpga_write(0x4c48, 0x5b);
	} else {
		fpga_write(0x4c40, 0x609);
		bit = 0x20;
		fpga_write(0x4c44, 7);
		fpga_write(0x4c48, 8);
	}
	out32(GPIO0_OR, (in32(GPIO0_OR) & ~0x20) | bit);
	out32(GPIO0_TCR, in32(GPIO0_TCR) | 0x20);
	return 0;
}

/* [dec 0xfffc486c, enc 0xfffc47bc] */
static int wav_tag_cmp(const unsigned char *p, const char *tag)
{
	char buf[5];
	int i;

	for (i = 0; i < 4; i++)
		buf[i] = *p++;
	buf[4] = 0;
	return strcmp(tag, buf);
}

/*
 * [dec 0xfffc48c4, enc 0xfffc4814]  parse the WAV image at 0x10000000; accept only 16-bit
 * 48 kHz.  QUIRK: sample data is taken from offset 48, not 44.
 */
static int wav_parse(void)
{
	unsigned char *h;

	wav_hdr = (unsigned char *)WAV_ADDR;
	printf("WAV Header information\n");
	printf("ChunkID:         ");
	print_tag(wav_hdr);
	printf("Chunksize:       %d\n", twc_swab32(*(unsigned long *)(wav_hdr + 4)));
	printf("Format:          ");
	print_tag(wav_hdr + 8);
	printf("SubChunkID:      ");
	print_tag(wav_hdr + 12);
	printf("SubChunkSize:    %d\n", twc_swab32(*(unsigned long *)(wav_hdr + 16)));
	printf("Audio Format:    %d\n", swab16v(*(unsigned short *)(wav_hdr + 20)));
	printf("Num Channels:    %d\n", swab16v(*(unsigned short *)(wav_hdr + 22)));
	printf("Sample Rate:     %d\n", twc_swab32(*(unsigned long *)(wav_hdr + 24)));
	printf("ByteRate:        %d\n", twc_swab32(*(unsigned long *)(wav_hdr + 28)));
	printf("Block Align:     %d\n", swab16v(*(unsigned short *)(wav_hdr + 32)));
	printf("Bits Per Sample: %d\n", swab16v(*(unsigned short *)(wav_hdr + 34)));
	printf("Data Chunk ID:   ");
	print_tag(wav_hdr + 36);
	printf("Data Chunk Size: %d\n", twc_swab32(*(unsigned long *)(wav_hdr + 40)));

	wav_data_size = 0;
	wav_data = 0;
	if (wav_tag_cmp(wav_hdr, "RIFF") || wav_tag_cmp(wav_hdr + 8, "WAVE") ||
	    wav_tag_cmp(wav_hdr + 36, "data")) {
		printf("Not a valid WAV file\n");
		return -1;
	}
	h = wav_hdr;
	if (swab16v(*(unsigned short *)(h + 34)) != 16 ||
	    twc_swab32(*(unsigned long *)(h + 24)) != 48000) {
		printf("Cannot use this wave, wrong sample rate or sample size\n");
		return -1;
	}
	wav_data_size = twc_swab32(*(unsigned long *)(h + 40));
	wav_data = WAV_ADDR + 48;
	wav_channels = swab16v(*(unsigned short *)(h + 22));
	return 0;
}

/* [dec 0xfffc4b00, enc 0xfffc4a50]  amixer host|sdi|live|offl v1 [v2..v6] */
int do_amixer(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	char *names[5] = { "host", "sdi", "live", "offl", NULL };
	unsigned long lvl[6];
	int i, idx = -1;

	if (argc < 3) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 0;
	}
	for (i = 0; names[i] != NULL && idx == -1; i++)
		if (strcmp(names[i], argv[1]) == 0)
			idx = i;
	if (idx == -1) {
		printf("Must specify host/sdi/live/offl\n");
		return 1;
	}
	lvl[0] = simple_strtoul(argv[2], NULL, 10);
	if (argc == 3) {
		printf("Using one mixer value for all 6 channels\n");
		lvl[1] = lvl[2] = lvl[3] = lvl[4] = lvl[5] = lvl[0];
	} else {
		if (argc < 8) {
			printf("Must specify all 6 channel audio levels\n");
			return 1;
		}
		for (i = 0; i < 5; i++)
			lvl[i + 1] = simple_strtoul(argv[i + 3], NULL, 10);
	}
	printf("Setting levels %d %d %d %d %d %d on %s\n",
	       lvl[0], lvl[1], lvl[2], lvl[3], lvl[4], lvl[5], names[idx]);
	for (i = 0; i < 6; i++)
		fpga_write(0x4000 + 24 * idx + 4 * i, lvl[i]);
	return 0;
}

/* [dec 0xfffc4ca4, enc 0xfffc4bf4] */
int do_audio(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long on;

	if (argc < 2) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 0;
	}
	if (strcmp(argv[1], "on") == 0) {
		printf("Audio On\n");
		on = 1;
	} else {
		printf("Audio off\n");
		on = 0;
	}
	fpga_write(0x4060, on);
	return 0;
}

/*
 * [dec 0xfffc4d34, enc 0xfffc4c84]  gpio read|writeout|writetcr|writeodr [val]
 * TSTORM2: val is decimal and bit-reversed before writing.
 * MISTRAL: also shows SDR0_PFC0 and the raw values; val written as is.
 */
int do_gpio(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long val = 0;
#ifdef CONFIG_MISTRAL
	unsigned long r;
#endif

	if (argc < 2) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 0;
	}
	if (argc != 2)
		val = simple_strtoul(argv[2], NULL, 10);
	if (strcmp(argv[1], "read") == 0) {
#ifdef CONFIG_MISTRAL
		mfsdr(SDR0_PFC0, r);
		printf("SDR0_PFC0 = 0x%08X\n", r);
		printf("GPIO Enabled bits set:\n");
		print_bits(r);
		r = in32(GPIO0_OR);
		printf("GPIO0_OR = 0x%08X\n", r);
		printf("GPIO Output Register bits set:\n");
		print_bits(r);
		r = in32(GPIO0_IR);
		printf("GPIO0_IR = 0x%08X\n", r);
		printf("GPIO Input Register bits set:\n");
		print_bits(r);
		r = in32(GPIO0_TCR);
		printf("GPIO0_TCR = 0x%08X\n", r);
		printf("GPIO TCR bits set:\n");
		print_bits(r);
		r = in32(GPIO0_ODR);
		printf("GPIO0_ODR = 0x%08X\n", r);
		printf("GPIO ODR bits set:\n");
		print_bits(r);
#else
		printf("GPIO Output Register bits set:\n");
		print_bits(in32(GPIO0_OR));
		printf("GPIO Input Register bits set:\n");
		print_bits(in32(GPIO0_IR));
		printf("GPIO TCR bits set:\n");
		print_bits(in32(GPIO0_TCR));
		printf("GPIO ODR bits set:\n");
		print_bits(in32(GPIO0_ODR));
#endif
	}
#ifndef CONFIG_MISTRAL
	/* bitrev32 is called separately in each branch in the binary */
#define GPIO_VAL_OUT(v)	bitrev32(v)
#else
#define GPIO_VAL_OUT(v)	(v)
#endif
	if (strcmp(argv[1], "writeout") == 0) {
		unsigned long w = GPIO_VAL_OUT(val);
		printf("Writing %08X to GPIO0_OR register\n", w);
		out32(GPIO0_OR, w);
	}
	if (strcmp(argv[1], "writetcr") == 0) {
		unsigned long w = GPIO_VAL_OUT(val);
		printf("Writing %08X to GPIO0_TCR register\n", w);
		out32(GPIO0_TCR, w);
	}
	if (strcmp(argv[1], "writeodr") == 0) {
		unsigned long w = GPIO_VAL_OUT(val);
		printf("Writing %08X to GPIO0_ODR register\n", w);
		out32(GPIO0_ODR, w);
	}
	return 0;
}

/*
 * [dec 0xfffc4ed4, enc 0xfffc4e78]  bsetup ip mask gw server nfsip tftproot nfsroot --
 * development network/env setup, saves the environment.
 * QUIRK: accepts argc == 7 but reads argv[7].
 */
int do_bsetup(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	char buf[64];	/* size INFERRED */

	if (argc < 7) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 1;
	}
	setenv("ipaddr", argv[1]);
	setenv("netmask", argv[2]);
	setenv("gatewayip", argv[3]);
	setenv("serverip", argv[4]);
	setenv("nfs_serverip", argv[5]);
	setenv("tftp_root", argv[6]);
	setenv("nfs_root", argv[7]);
	sprintf(buf, "%s/u-boot.bin", argv[6]);
	setenv("uboot_fname", buf);
	sprintf(buf, "%s/ramdisk.img", argv[6]);
	setenv("ramdisk_fname", buf);
	sprintf(buf, "%s/uImage", argv[6]);
	setenv("kernel_fname", buf);
	sprintf(buf, "ip=%s::%s:%s:dash31::off", argv[1], argv[3], argv[2]);
	setenv("ip", buf);
	setenv("mem_reserve", "168M");
	setenv("autostart", "no");
	saveenv();
	return 0;
}

/* .rodata [dec 0xfffec524] -- PLB arbitration / priority registers */
struct prio_reg {
	char		*name;
	unsigned long	reg;
	int		type;	/* 0 = SDR (indirect via DCR 0x0e/0x0f), 1 = DCR */
};
static struct prio_reg prio_regs[] = {
	{ "PLB0_ACR",	 0x081, 1 },
	{ "PLB1_ACR",	 0x089, 1 },
	{ "SDR0_AMP0",	 0x240, 0 },
	{ "SDR0_AMP1",	 0x241, 0 },
	{ "SDR0_CP440",	 0x180, 0 },
	{ "MQ0_CF1H",	 0x045, 1 },
	{ "MQ0_CF1L",	 0x04b, 1 },
	{ "SDR0_SLPIPE", 0x220, 0 },
	{ "SDR0_TDC2",	 0x271, 0 },
	{ NULL, 0, 0 }
};

/* [dec 0xfffc501c, enc 0xfffc4fc0] */
static void prio_regs_show(void)
{
	struct prio_reg *p;
	unsigned long v = 0;

	printf("Priority Registers (Values are automatically bit reversed):\n\n");
	for (p = prio_regs; p->name != NULL; p++) {
		if (p->type == 0)
			mfsdr(p->reg, v);
		else if (p->type == 1)
			v = get_dcr(p->reg);
		v = bitrev32(v);
		printf("%-15s = %08X\n", p->name, v);
	}
}

/* [dec 0xfffc50d0, enc 0xfffc5074]  QUIRK: returns 1 after a successful write */
int do_priregs(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long v;
	char *name;
	int i;

	if (argc < 2 || strcmp(argv[1], "read") == 0) {
		prio_regs_show();
		return 0;
	}
	if (strcmp(argv[1], "write") != 0 || argc < 4) {
		printf("Usage:\n%s\n", cmdtp->usage);
		return 1;
	}
	name = argv[2];
	v = bitrev32(simple_strtoul(argv[3], NULL, 16));
	for (i = 0; prio_regs[i].name != NULL; i++)
		if (strcmp(prio_regs[i].name, name) == 0)
			break;
	if (prio_regs[i].name == NULL || i == -1) {
		printf("cannot find register %s\n", name);
		return 1;
	}
	printf("Writing %08X to register %s (%08X)\n", v, name, prio_regs[i].reg);
	if (prio_regs[i].type == 0) {
		mtsdr(prio_regs[i].reg, v);
	} else if (prio_regs[i].type == 1) {
		set_dcr(prio_regs[i].reg, v);
		printf("set_dcr(%08X,%08X)\n", prio_regs[i].reg, v);
	}
	return 1;
}

/* [dec 0xfffc523c, enc 0xfffc51e0]  blend [reset|on|off] -- direct (pre-swapped) stores */
int do_blend(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	volatile unsigned long *f = (volatile unsigned long *)FPGA_WIN;

	if (argc == 1) {
		puts("Configuring blend\n");
		f[0x100c / 4] = 0x01000000;
		f[0x1028 / 4] = 0x01000000;
		f[0x3c58 / 4] = 0x01000000;
		udelay(100000);
		f[0x3c58 / 4] = 0;
		udelay(100000);
		f[0x3c58 / 4] = 0x01000000;
		f[0x3c5c / 4] = 0x6c000000;
	} else if (argc == 2) {
		if (strcmp(argv[1], "reset") == 0) {
			f[0x3c58 / 4] = 0;
			udelay(100000);
			f[0x3c58 / 4] = 0x01000000;
		}
		if (strcmp(argv[1], "on") == 0)
			f[0x3c58 / 4] = 0x01000000;
		if (strcmp(argv[1], "off") == 0)
			f[0x3c58 / 4] = 0;
	}
	return 0;
}

/* [dec 0xfffc536c, enc 0xfffc5310]  ftimer [ms] -- show the FPGA frame timecode */
int do_ftimer(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	volatile unsigned char *t = (volatile unsigned char *)(FPGA_WIN + 0x4c1c);
	unsigned long delay = 500000;
	char buf[64];	/* size INFERRED */

	if (argc == 2)
		delay = simple_strtoul(argv[1], NULL, 10) * 1000;
	puts("Displaying Frame Timer\n^C to abort\n");
	do {
		unsigned long w = *(volatile unsigned long *)t;

		sprintf(buf, "Frame Count: %02X:%02X:%02X.%02X\n",
			t[3] & 0x1f, t[2], (w >> 16) & 0x7f, w >> 24);
		puts(buf);
		udelay(delay);
	} while (!ctrlc());
	puts("Abort\n");
	return 0;
}

/* [dec 0xfffc5428, enc 0xfffc53cc]  install the frame interrupt once; afterwards report
 * the count */
static void frame_irq_install(void)
{
	if (frame_irq_installed) {
		printf("Frame Int Count %d\n", frame_count);
		return;
	}
	frame_irq_installed = 1;
	printf("Installing frame interrupt\n");
	irq_install_handler(91, frame_isr, NULL);
	fpga_write(0x6424, 1);
	fpga_write(0x6420, 1);
	enable_interrupts();
	fpga_write(0x6420, 1);
	fpga_write(0x6424, 1);
}

/* [dec 0xfffc54e4, enc 0xfffc5488]  wplay -- play the WAV at 0x10000000 through the FPGA,
 * one 1600-sample block per video frame */
int do_wplay(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long src;
	int i;

	if (wav_parse() != 0)
		return 1;
	frame_count = 0;
	frame_irq_install();
	for (src = wav_data; src < wav_data_size + WAV_ADDR + 48; ) {
		while (frame_count == 0) {
			if (ctrlc()) {
				puts("Abort\n");
				return 0;
			}
		}
		frame_count = 0;
		audio_buf = (audio_buf == 0xa000) ? 0xeb00 : 0xa000;
		wav_to_6ch((unsigned short *)src, (unsigned short *)audio_buf);
		fpga_write(0x1400, audio_buf);
		src += (wav_channels == 1) ? 3200 : 6400;
	}
	while (frame_count == 0)
		;
	frame_count = 0;
	audio_buf = (audio_buf == 0xa000) ? 0xeb00 : 0xa000;
	for (i = 0; i < 9600; i++)
		((unsigned short *)audio_buf)[i] = 0;
	fpga_write(0x1400, audio_buf);
	return 0;
}

/*
 * [dec 0xfffc566c, enc 0xfffc5610]  ranim [frames [step]] -- zoom the scaler in and out
 * (defaults: every 4 frames, step 2) until ^C.
 */
int do_ranim(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	int frames = 4, step = 2, size = 0, shrink = 0, n = 0;

	if (argc > 1) {
		frames = simple_strtoul(argv[1], NULL, 10);
		if (argc != 2)
			step = simple_strtoul(argv[2], NULL, 10);
	}
	frame_irq_install();
	printf("Starting resize animation. ^C to exit\n");
	resize_pos(0, 0);
	for (;;) {
		wait_frame();
		n++;
		if (ctrlc())
			break;
		if (n < frames)
			continue;
		if (!shrink) {
			size += step;
			if (size > 1000)
				shrink = 1;
		} else if (shrink == 1) {
			size -= step;
			if (size < 0) {
				size = 0;
				shrink = 0;
			}
		}
		n = 0;
		resize_set(1920 - size, 1080 - size / 2);
	}
	puts("Abort\n");
	return 0;
}

/* [dec 0xfffc5788, enc 0xfffc572c] */
int do_fint(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	frame_irq_install();
	return 0;
}

/*
 * [dec 0xfffc57b0, enc 0xfffc5754]  1080 [fbaddr] -- set up the FPGA for 1080i output of an
 * ARGB framebuffer (two fields, line stride 7680).
 * QUIRK: pci_write_config_byte(2, 0x70, 8) uses "2" as the pci_dev_t
 * (bus 0, dev 0, fn 0, register bits 2) -- as in the binary.
 */
int do_1080(cmd_tbl_t *cmdtp, int flag, int argc, char *argv[])
{
	unsigned long fb = 0x200000;
	int i;

	if (argc > 1)
		fb = simple_strtoul(argv[1], NULL, 16);
	fb_base = fb;
	pci_write_config_byte(2, 0x70, 8);
	for (i = 0; init_1080[i][0] != 0xffffffff; i++) {
		fpga_write(init_1080[i][0], init_1080[i][1]);
		udelay(1000);
	}
	fpga_write(0x1000, fb);
	fpga_write(0x101c, fb);
	fpga_write(0x103c, fb + 7680);
	fpga_write(0x1040, fb + 7680);
	fpga_write(0x100c, 1);
	fpga_write(0x1028, 1);
	fpga_write(0x3c58, 1);
	udelay(50000);
	fpga_write(0x3c58, 0);
	udelay(50000);
	fpga_write(0x3c58, 0);
	fpga_write(0x3c5c, 0x6c);
	return 0;
}

#ifdef CONFIG_MISTRAL
/*-------------------------------------------------------------------------
 * MISTRAL soft-SPI glue (common/soft_spi.c, CONFIG_SOFT_SPI) -- GS2971
 *-----------------------------------------------------------------------*/

/* [enc 0xfffc4584] MISO = GPIO12 */
int dash31_spi_read(void)
{
	return (in32(GPIO0_IR) & 0x00080000) != 0;
}

/* [enc 0xfffc5884/0xfffc58b0/0xfffc58dc] chip selects, active low */
static void spi_cs2(int on) { gpio_write_bit(15, !on); }
static void spi_cs1(int on) { gpio_write_bit(14, !on); }
static void spi_cs0(int on) { gpio_write_bit(10, !on); }

/* [enc 0xfffc5908] MOSI = GPIO13 */
void dash31_spi_sda(int bit) { gpio_write_bit(13, bit); }

/* [enc 0xfffc5930] SCK = GPIO11 */
void dash31_spi_scl(int bit) { gpio_write_bit(11, bit); }

/* [enc 0xffff7304] .data */
spi_chipsel_type spi_chipsel[] = {
	spi_cs0,	/* GS2971 */
	spi_cs1,
	spi_cs2,
};
int spi_chipsel_cnt = sizeof(spi_chipsel) / sizeof(spi_chipsel[0]);
#endif

/*-------------------------------------------------------------------------
 * command table -- order as in .u_boot_cmd (dec 0xfffece40..0xfffed098);
 * usage/help strings verbatim, including TWC's typos.
 *-----------------------------------------------------------------------*/
U_BOOT_CMD(syncreg, 2, 1, do_syncreg,
	"syncreg - Set GPIO26 for 29.97 or 30Hz\n",
	"syncreg 29 - set for 29.97hz\nsyncreg 30 - set for 30hz\n");
U_BOOT_CMD(gpio, 3, 1, do_gpio,
	"gpio    - Reads/Sets GPIO0 Register\n",
	"gpio read/writeout/writetcr/writeodr [val] - Reads all GPIO registers\n"
	"gpio writeout val - Writes val to GPIO_OR\n"
	"gpio writetcr val - Writes val to GPIO_TCR\n"
	"gpio writeodr val - Writes val to GPIO_ODR\n");
U_BOOT_CMD(ranim, 3, 1, do_ranim,
	"ranim   - Animated resize routine\n",
	"framedelay - delay value ");
U_BOOT_CMD(sswitch, 2, 1, do_sswitch,
	"sswitch - Set Signal Source from SDI or Davinchi\n",
	" ");
U_BOOT_CMD(fint, 2, 1, do_fint,
	"fint    - Install Frame IRQ\n",
	" ");
U_BOOT_CMD(fr, 3, 1, do_fr,
	"fr      - Read FPGA Register(s)\n",
	"addr [val]");
U_BOOT_CMD(fw, 3, 1, do_fw,
	"fw      - Write FPGA Register\n",
	"addr [val]");
U_BOOT_CMD(1080, 2, 1, do_1080,
	"1080    - Sets the display for 1080i\n",
	"[]");
U_BOOT_CMD(resize, 5, 1, do_resize,
	"resize  - Resize display\n",
	"Width Height Xoffset YOffset");
U_BOOT_CMD(gecho, CFG_MAXARGS, 1, do_gecho,
	"gecho   - echo args to framebuffer\n",
	"X Y [args..]\n    - echo args to framebuffer at X,Y; \\c suppresses newline\n");
U_BOOT_CMD(boot_led, 2, 2, do_boot_led,
	"boot_led value (0-7)  - set the 3 boot leds\n",
	"boot_led value (0-7)  - set the 3 boot leds\n");
U_BOOT_CMD(fpga_reg_read, 2, 2, do_fpga_reg_read,
	"fpga_reg_read reg_num (in hex)  - read a single FPGA register\n",
	"fpga_reg_read reg_num (in hex)  - read a single FPGA register\n");
U_BOOT_CMD(fpga_reg_write, 3, 3, do_fpga_reg_write,
	"fpga_reg_read reg_num value (in hex)  - write a FPGA register\n",
	"fpga_reg_read reg_num value (in hex)  - write a FPGA register\n");
U_BOOT_CMD(fpga_reg_loop, 2, 2, do_fpga_reg_loop,
	"fpga_reg_loop reg_num (in hex)  - FPGA register read/write loop\n",
	"fpga_reg_loop reg_num (in hex)  - FPGA register read/write loop\n");
U_BOOT_CMD(wplay, 1, 1, do_wplay,
	"wplay   - play wave file at 0x10000000\n",
	"wplay   - play wave file at 0x10000000\n");
U_BOOT_CMD(amixer, 9, 1, do_amixer,
	"amixer  - host/sdi/live/offl v1 [v2 v3 v4 v5 v6] Sets mixer values\n",
	"amixer  - host/sdi/live/offl v1 [v2 v3 v4 v5 v6] Sets mixer values\n");
U_BOOT_CMD(atable, 9, 1, do_atable,
	"atable  - f1 [f2 .. f6] generate audio table\n",
	"atable  - f1 [f2 .. f6] generate audio table\n");
U_BOOT_CMD(atable32, 8, 1, do_atable32,
	"atable32- hex addr f1 f2 f3 f4 f5 generate 32 bit audio table\n",
	"atable32- hex addr f1 f2 f3 f4 f5 generate 32 bit audio table\n");
U_BOOT_CMD(audio, 2, 1, do_audio,
	"audio   - [on/off] enable/disable local audio\n",
	"audio   - [on/off] enable/disable local audio\n");
U_BOOT_CMD(bsetup, 9, 1, do_bsetup,
	"bsetup  - Do board config setup\n",
	"[ipaddr] [netmask] [gateway] [serverip] [nfsip] tftproot nfsroot\n");
U_BOOT_CMD(gradient, 4, 1, do_gradient,
	"gradient- Draw a gradient\n",
	"type [addr] -  type: gradient type, address: address of screen buffer\n");
U_BOOT_CMD(priregs, 4, 1, do_priregs,
	"priregs - Read/Write priority registers\n",
	"<read> - Read all registers\n"
	"<write> <regname> <value> - Write register <regname> with <value>\n");
U_BOOT_CMD(blend, 2, 1, do_blend,
	"blend   - Blending reset\n",
	"[reset/on/off]\n");
U_BOOT_CMD(ftimer, 2, 1, do_ftimer,
	"ftimer  - Display frame timer\n",
	"\n");
U_BOOT_CMD(pll, 2, 1, do_pll,
	"pll  - Setup PLL\n",
	"\n");
