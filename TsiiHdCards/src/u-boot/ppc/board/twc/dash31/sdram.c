/*
 * board/twc/dash31/sdram.c -- fixed DDR2 set-up of the TSTORM2 decoder card
 *
 * RECONSTRUCTED from dec.u-boot.bin, translation unit 0xfffdcd44..0xfffdd794
 * (got2+0x8000 = 0xffff3c78).  That TU is a cut-down copy of
 * cpu/ppc4xx/44x_spd_ddr2.c: it still contains the stock __ddr_wrdtr /
 * __ddr_clktr weak defaults, mfdcr_any() and sdram_memsize(), but the
 * SPD-driven initdram() is replaced by a hard-coded register sequence whose
 * every step asserts that only the expected bits change
 * ("JOSE: assertion in line %d failed" -- the line numbers refer to the
 * author's copy, not to any upstream 44x_spd_ddr2.c).
 * Where TWC kept this file (a copy in the board directory, or an edited
 * cpu/ppc4xx/44x_spd_ddr2.c) is unknown: it links directly after dash31.o
 * and before 405gp_pci.o, which fits either.  INFERRED: board directory.
 *
 * The MISTRAL encoder does NOT use this: it runs an SPD/auto-calibration
 * 44x_spd_ddr2.c of a later AMCC/DENX lineage (documented in docs/u-boot.md).
 *
 * Each function: [dec 0xADDR].
 */

#include <common.h>
#include <ppc4xx.h>
#include <asm/io.h>
#include <asm/processor.h>
#include <asm/mmu.h>

#ifdef CONFIG_TSTORM2

#define JOSE_ASSERT(cond, line)						\
	do {								\
		if (!(cond)) {						\
			printf("JOSE: assertion in line %d failed\n", line); \
			hang();						\
		}							\
	} while (0)

#define NUMMEMTESTS	8
#define NUMMEMWORDS	8
#define MAXBXCF		4

/* [dec 0xfffdcd44]  stock 44x_spd_ddr2.c weak default */
u32 __ddr_wrdtr(u32 default_val)
{
	return default_val;
}
u32 ddr_wrdtr(u32) __attribute__((weak, alias("__ddr_wrdtr")));

/* [dec 0xfffdcd50]  stock 44x_spd_ddr2.c weak default */
u32 __ddr_clktr(u32 default_val)
{
	return default_val;
}
u32 ddr_clktr(u32) __attribute__((weak, alias("__ddr_clktr")));

/* [dec 0xfffdcd60]  stock 44x_spd_ddr2.c, with an error message added
 * for unknown DCRs (string "mfDCR %d not defined in case statement!!!\n") */
static u32 mfdcr_any(u32 dcr)
{
	u32 val;

	switch (dcr) {
	case SDRAM_R0BAS + 0:
		val = mfdcr(SDRAM_R0BAS + 0);
		break;
	case SDRAM_R0BAS + 1:
		val = mfdcr(SDRAM_R0BAS + 1);
		break;
	case SDRAM_R0BAS + 2:
		val = mfdcr(SDRAM_R0BAS + 2);
		break;
	case SDRAM_R0BAS + 3:
		val = mfdcr(SDRAM_R0BAS + 3);
		break;
	default:
		printf("mfDCR %d not defined in case statement!!!\n", dcr);
		val = 0; /* just to satisfy the compiler */
	}

	return val;
}

/* [dec 0xfffdcdf8]  stock sdram_memsize(), plus the
 * "WARNING: Unsupported bank size (SDSZ=0x%lx)!" default case of later
 * versions; returns bytes. */
static unsigned long sdram_memsize(void)
{
	unsigned long mem_size;
	unsigned long mcopt2;
	unsigned long mcstat;
	unsigned long mb0cf;
	unsigned long sdsz;
	unsigned long i;

	mem_size = 0;

	mfsdram(SDRAM_MCOPT2, mcopt2);
	mfsdram(SDRAM_MCSTAT, mcstat);

	/* DDR controller must be enabled and not in self-refresh. */
	/* Otherwise memsize is zero. */
	if (((mcopt2 & SDRAM_MCOPT2_DCEN_MASK) == SDRAM_MCOPT2_DCEN_ENABLE)
	    && ((mcopt2 & SDRAM_MCOPT2_SREN_MASK) == SDRAM_MCOPT2_SREN_EXIT)
	    && ((mcstat & (SDRAM_MCSTAT_MIC_MASK | SDRAM_MCSTAT_SRMS_MASK))
		== (SDRAM_MCSTAT_MIC_COMP | SDRAM_MCSTAT_SRMS_NOT_SF))) {
		for (i = 0; i < MAXBXCF; i++) {
			mfsdram(SDRAM_MB0CF + (i << 2), mb0cf);
			/* Banks enabled */
			if ((mb0cf & SDRAM_BXCF_M_BE_MASK) == SDRAM_BXCF_M_BE_ENABLE) {
				sdsz = mfdcr_any(SDRAM_R0BAS + i) & SDRAM_RXBAS_SDSZ_MASK;

				switch(sdsz) {
				case SDRAM_RXBAS_SDSZ_8:    mem_size+=8;    break;
				case SDRAM_RXBAS_SDSZ_16:   mem_size+=16;   break;
				case SDRAM_RXBAS_SDSZ_32:   mem_size+=32;   break;
				case SDRAM_RXBAS_SDSZ_64:   mem_size+=64;   break;
				case SDRAM_RXBAS_SDSZ_128:  mem_size+=128;  break;
				case SDRAM_RXBAS_SDSZ_256:  mem_size+=256;  break;
				case SDRAM_RXBAS_SDSZ_512:  mem_size+=512;  break;
				case SDRAM_RXBAS_SDSZ_1024: mem_size+=1024; break;
				case SDRAM_RXBAS_SDSZ_2048: mem_size+=2048; break;
				case SDRAM_RXBAS_SDSZ_4096: mem_size+=4096; break;
				default:
					printf("WARNING: Unsupported bank size (SDSZ=0x%lx)!\n",
					       sdsz);
					mem_size=0;
					break;
				}
			}
		}
	}

	return mem_size << 20;
}

/*
 * [dec 0xfffdcfd0]  initdram -- TWC fixed DDR2 configuration.
 * Register values verified in the binary; the read-modify masks are the
 * ones the code applies before its assertions.
 */
long int initdram(int board_type)
{
	unsigned long val, rtr, ddr0, freq, cycles, dram_size;
	unsigned long test[NUMMEMTESTS][NUMMEMWORDS] = {
		{0x00000000, 0x00000000, 0xFFFFFFFF, 0xFFFFFFFF,
		 0x00000000, 0x00000000, 0xFFFFFFFF, 0xFFFFFFFF},
		{0xFFFFFFFF, 0xFFFFFFFF, 0x00000000, 0x00000000,
		 0xFFFFFFFF, 0xFFFFFFFF, 0x00000000, 0x00000000},
		{0xAAAAAAAA, 0xAAAAAAAA, 0x55555555, 0x55555555,
		 0xAAAAAAAA, 0xAAAAAAAA, 0x55555555, 0x55555555},
		{0x55555555, 0x55555555, 0xAAAAAAAA, 0xAAAAAAAA,
		 0x55555555, 0x55555555, 0xAAAAAAAA, 0xAAAAAAAA},
		{0xA5A5A5A5, 0xA5A5A5A5, 0x5A5A5A5A, 0x5A5A5A5A,
		 0xA5A5A5A5, 0xA5A5A5A5, 0x5A5A5A5A, 0x5A5A5A5A},
		{0x5A5A5A5A, 0x5A5A5A5A, 0xA5A5A5A5, 0xA5A5A5A5,
		 0x5A5A5A5A, 0x5A5A5A5A, 0xA5A5A5A5, 0xA5A5A5A5},
		{0xAA55AA55, 0xAA55AA55, 0x55AA55AA, 0x55AA55AA,
		 0xAA55AA55, 0xAA55AA55, 0x55AA55AA, 0x55AA55AA},
		{0x55AA55AA, 0x55AA55AA, 0xAA55AA55, 0xAA55AA55,
		 0x55AA55AA, 0x55AA55AA, 0xAA55AA55, 0xAA55AA55} };
	unsigned long *membase;
	unsigned long bxcf, i, j, k, b;
	PPC440_SYS_INFO sysinfo;

	/* reset the DDR controller */
	mtsdr(SDR0_SRST, 0x00200000);		/* SDR0_SRST_DMC */
	mtsdr(SDR0_SRST, 0x00000000);

	/* MCOPT2: controller disabled, self-refresh exit */
	mfsdram(SDRAM_MCOPT2, val);
	JOSE_ASSERT(((val & 0x0bffffff) | 0x84000000) == 0x84000000, 891);
	mtsdram(SDRAM_MCOPT2, 0x84000000);

	/* MCOPT1 (read-modify-write, no check) */
	mfsdram(SDRAM_MCOPT1, val);
	mtsdram(SDRAM_MCOPT1, (val & 0xc00f0fff) | 0x04323000);

	/* CODT: same rmw chain as program_codt() */
	mfsdram(SDRAM_CODT, val);
	val = (val & 0x7ffffffe) | 0x80000001;
	val = (val & ~0x00000008) | 0x018fff40;
	val = (val & ~0x00000010) | 0x00000020;
	val &= ~0x00000006;
	mtsdram(SDRAM_CODT, val);

	mtsdram(SDRAM_MODT0, 0x80000000);
	mtsdram(SDRAM_MODT1, 0x80000000);
	mtsdram(SDRAM_MODT2, 0x80000000);
	mtsdram(SDRAM_MODT3, 0x80000000);

	/* refresh: computed value printed for comparison, fixed value used */
	mfsdram(SDRAM_RTR, rtr);
	get_sys_info(&sysinfo);
	mfsdr(SDR0_DDR0, ddr0);
	rtr &= 0x0007ffff;
	printf("SDR0_DDR0 = 0x%08x\n", ddr0);
	/* INFERRED field: the code loads word 4 of the struct (freqPLB in the
	 * TWC tree; pllPciDiv in the stock 1.3.0-rc2 PPC440_SYS_INFO layout) */
	freq = ((ddr0 >> 29) & 3) * sysinfo.freqPLB;
	printf("DDR freq is %u\n", freq);
	cycles = (unsigned long)(((unsigned long long)freq * 7812) / 1000000000);
	printf("SDRAM_RTR(freq=%d)=%08x (%d cycles)\n", freq,
	       ((cycles << 16) & 0xfff80000) | rtr, cycles);
	printf("SDRAM_RTR(freq=%d)=%08x (%d cycles)\n", 200000000,
	       rtr | 0x06180000, 1562);
	JOSE_ASSERT((rtr | 0x06180000) == 0x06180000, 687);
	mtsdram(SDRAM_RTR, 0x06180000);

	/* mode register: CL, WR, BL */
	mfsdram(SDRAM_MMODE, val);
	JOSE_ASSERT(((val & 0xfffff18d) | 0x00000442) == 0x00000442, 651);
	mtsdram(SDRAM_MMODE, 0x00000442);

	mfsdram(SDRAM_WRDTR, val);
	JOSE_ASSERT(((val & 0xe1ffffff) | ddr_wrdtr(0x02000000) | 0x00000812)
		    == 0x82000812, 924);
	mtsdram(SDRAM_WRDTR, 0x82000812);

	mfsdram(SDRAM_CLKTR, val);
	JOSE_ASSERT(((val & 0x3fffffff) | ddr_clktr(0x40000000)) == 0x40000000, 933);
	mtsdram(SDRAM_CLKTR, 0x40000000);

	/* one rank */
	mtsdram(SDRAM_MB0CF, 0x00000701);
	mtsdram(SDRAM_MB1CF, 0x00000000);
	mtsdram(SDRAM_MB2CF, 0x00000000);
	mtsdram(SDRAM_MB3CF, 0x00000000);

	mfsdram(SDRAM_SDTR1, val);
	JOSE_ASSERT(((val & 0x7f000fff) | 0x80201000) == 0x80201000, 716);
	mtsdram(SDRAM_SDTR1, 0x80201000);

	mfsdram(SDRAM_SDTR2, val);	/* read, value unused */
	mtsdram(SDRAM_SDTR2, 0x42404242);

	mfsdram(SDRAM_SDTR3, val);
	JOSE_ASSERT(((val & 0xe0e0e0c0) | 0x10100d28) == 0x10100d28, 754);
	mtsdram(SDRAM_SDTR3, 0x10100d28);

	mfsdram(SDRAM_MEMODE, val);
	JOSE_ASSERT((val & 0xfff00088) == 0, 959);
	mtsdram(SDRAM_MEMODE, 0x00000000);

	/* DDR2 initialisation sequence (INITPLR0..14) */
	mtsdram(SDRAM_INITPLR0,  0xa8380000);
	udelay(1000);
	mtsdram(SDRAM_INITPLR1,  0x83100400);
	mtsdram(SDRAM_INITPLR2,  0x80820000);
	mtsdram(SDRAM_INITPLR3,  0x80830000);
	mtsdram(SDRAM_INITPLR4,  0x80810044);
	mtsdram(SDRAM_INITPLR5,  0x80800542);
	udelay(1000);
	mtsdram(SDRAM_INITPLR6,  0x83100400);
	mtsdram(SDRAM_INITPLR7,  0x84080000);
	mtsdram(SDRAM_INITPLR8,  0x84080000);
	mtsdram(SDRAM_INITPLR9,  0x84080000);
	mtsdram(SDRAM_INITPLR10, 0x84080000);
	mtsdram(SDRAM_INITPLR11, 0x84080000);
	mtsdram(SDRAM_INITPLR12, 0x80800442);
	mtsdram(SDRAM_INITPLR13, 0x808103c4);
	mtsdram(SDRAM_INITPLR14, 0x80810044);
	udelay(400);

	/* rank 0 at 0, 256 MB (SDSZ 0xf000 -> 256 MB) */
	mtdcr(SDRAM_R0BAS + 0, 0x0000f000);
	mtdcr(SDRAM_R0BAS + 1, 0);
	mtdcr(SDRAM_R0BAS + 2, 0);
	mtdcr(SDRAM_R0BAS + 3, 0);

	/* enable the controller and wait for init complete */
	mfsdram(SDRAM_MCOPT2, val);
	JOSE_ASSERT(((val & 0x03ffffff) | 0x28000000) == 0x28000000, 1000);
	mtsdram(SDRAM_MCOPT2, 0x28000000);
	do {
		mfsdram(SDRAM_MCSTAT, val);
	} while (!(val & 0x80000000));		/* SDRAM_MCSTAT_MIC_COMP */

	dram_size = sdram_memsize();
	program_tlb(0, 0, dram_size, 0);

	/* read data capture / read DQS delay: fixed, no calibration */
	mfsdram(SDRAM_RDCC, val);
	JOSE_ASSERT(((val & 0x3ffffffe) | 0x40000000) == 0x40000000, 797);
	mtsdram(SDRAM_RDCC, 0x40000000);
	mtsdram(SDRAM_RQDC, 0x80000038);
	mfsdram(SDRAM_RFDC, val);
	JOSE_ASSERT(((val & 0x7f80f800) | 0x000001df) == 0x000001df, 819);
	mtsdram(SDRAM_RFDC, 0x000001df);

	/* re-map uncached (TLB_WORD2_I_ENABLE) for the memory test */
	remove_tlb(0, dram_size);
	program_tlb(0, 0, dram_size, 0x400);

	/* short memory test on every enabled rank (copied from test()) */
	for (b = 0; b < MAXBXCF; b++) {
		mfsdram(SDRAM_MB0CF + (b << 2), bxcf);
		if (!(bxcf & SDRAM_BXCF_M_BE_ENABLE))
			continue;
		membase = (unsigned long *)
			((mfdcr_any(SDRAM_R0BAS + b) << 2) & 0xff800000);
		for (i = 0; i < NUMMEMTESTS; i++) {
			for (j = 0; j < NUMMEMWORDS; j++) {
				membase[j] = test[i][j];
				ppcDcbf((u32)&(membase[j]));
			}
			sync();
			for (k = 0; k < 256; k++) {	/* TWC: read back 256 x */
				for (j = 0; j < NUMMEMWORDS; j++) {
					if (membase[j] != test[i][j]) {
						ppcDcbf((u32)&(membase[j]));
						printf("membase[%d] is %x, test[%d][%d] is%x\n",
						       j, membase[j], i, j, test[i][j]);
						printf("%s: DDRAM Memory Test Failed ...\n",
						       __FUNCTION__);
						goto done;
					}
					ppcDcbf((u32)&(membase[j]));
				}
				sync();
			}
		}
	}
	printf("%s: DDRAM Memory Test Passed...\n", __FUNCTION__);
done:
	sync();
	sync();
	udelay(1000);
	return dram_size;
}

/* [dec 0xfffdd784]  "return 1"; no reference found in the image.
 * INFERRED: an unused stub left from the original 44x_spd_ddr2.c. */
static int ddr_unused_ret1(void)
{
	return 1;
}

#endif /* CONFIG_TSTORM2 */
