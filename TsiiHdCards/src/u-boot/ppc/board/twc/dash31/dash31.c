/*
 * board/twc/dash31/dash31.c -- TWC IntelliStar 2 HD card host (AMCC 440SPe)
 *
 * RECONSTRUCTED from dec.u-boot.bin / enc.u-boot.bin (U-Boot 1.3.0-rc2, built
 * Aug 27 2015).  TWC derived this file from board/amcc/katmai/katmai.c
 * (Stefan Roese, DENX, GPL v2); the unchanged katmai parts are kept as in the
 * upstream file, the TWC changes are marked "TWC:".
 *
 * Every function carries its address in both images:
 *     [dec 0xADDR, enc 0xADDR]  (dec = TSTORM2 decoder, enc = MISTRAL encoder)
 * Anything not provable from the binary is marked INFERRED.
 *
 * Function order follows the binary (which differs from katmai.c: TWC
 * rearranged the file).
 */

#include <common.h>
#include <ppc4xx.h>
#include <asm/processor.h>
#include <i2c.h>
#include <asm-ppc/io.h>
#include <asm-ppc/gpio.h>
#include <pci.h>
#ifdef CONFIG_MISTRAL
#include <spi.h>
#endif

#include "../cpu/ppc4xx/440spe_pcie.h"

DECLARE_GLOBAL_DATA_PTR;

extern flash_info_t flash_info[];	/* drivers/cfi_flash.c */

int ppc440spe_init_pcie_rootport(int port);
int ppc440spe_init_pcie_endport(int port);
void ppc440spe_setup_pcie_rootpoint(struct pci_controller *hose, int port);
int ppc440spe_setup_pcie_endpoint(struct pci_controller *hose, int port);

/* board/twc/dash31/cmd_twc.c */
extern void boot_led(unsigned int code);
#ifdef CONFIG_TSTORM2
extern int pll_config_revb(void);
extern int pll_config_revc(void);
#endif

/* GPIO0_IR bit driven by the video FPGA's DONE pin (GPIO 8).  INFERRED name. */
#define FPGA_DONE_BIT		0x00800000

/*
 * [dec 0xfffdc404, enc 0xfffe2c78]  "return 0", not referenced from code or
 * data in either image.  katmai.c has testdram() under CFG_DRAM_TEST and
 * post_hotkeys_pressed() under CONFIG_POST at this level; neither is
 * configured, so the identity is INFERRED.  A stub that the linker kept.
 */
int board_unused_ret0(void)
{
	return 0;
}

/*
 * [dec 0xfffdc414, enc 0xfffe2c88]  is_pci_host -- unchanged from katmai.
 * Called by pci_440_init (cpu/ppc4xx/405gp_pci.c) [dec 0xfffdd960].
 */
int is_pci_host(struct pci_controller *hose)
{
	/* The katmai board is always configured as host. */
	return 1;
}

/*
 * [dec 0xfffdc424, enc 0xfffe2c98]  misc_init_f
 * TWC: emptied.  katmai's version set SDR0_PExDLPSET for root-point mode on
 * all three PCIe ports; dash31 decides root/endpoint per port at run time
 * (pcie_mode, see is_endpoint()).  Note it does not even return a value
 * (no "li r3,0" before blr) -- the body was removed and "return 0" with it;
 * declared int here because init_sequence[] requires it.
 */
int misc_init_f(void)
{
	/* TWC: body removed */
}

#ifdef CONFIG_MISTRAL
extern spi_chipsel_type spi_chipsel[];	/* cmd_twc.c */

/*
 * [enc 0xfffe2ca8]  TWC: configure the Gennum GS2971 SDI receiver through
 * the bit-banged SPI (spi_chipsel[0] = GPIO10, see cmd_twc.c), then set the
 * enable bit 1 in board-FPGA register 0.
 * Name INFERRED from the message.
 */
static int gs2971_config(void)
{
	uchar dout[4], din[4];
	int i;

	memset(dout, 0, sizeof(dout));
	dout[1] = 0x24;
	if (spi_xfer(spi_chipsel[0], 32, dout, din) != 0) {
		printf("Error with the SPI transaction.\n");
		return 1;
	}
	for (i = 0; i < 4; i++)
		printf("%02X", din[i]);
	printf("\nGS2971 configuration done.\n");
	*(volatile unsigned short *)CFG_FPGA_BASE |= 2;
	return 0;
}
#endif

/*
 * [dec 0xfffdc434, enc 0xfffe2ddc]  misc_init_r -- TWC (katmai has none).
 * The flash part identifies through CFI as larger than the 16 MB window that
 * is wired; clamp flash_info[0] to 16 MB / 128 sectors.
 * MISTRAL additionally calls spi_init() and configures the GS2971 first.
 */
int misc_init_r(void)
{
#ifdef CONFIG_MISTRAL
	spi_init();
	gs2971_config();
#endif
	if (flash_info[0].size > 0x1000000) {
		printf("Warning: Flash size 0x%x read using CFI does not\n"
		       "match configured 16MB. Reconfiguring for 16MB\n",
		       flash_info[0].size);
		flash_info[0].sector_count = 128;
		flash_info[0].size = 0x1000000;
	}
	return 0;
}

/*
 * [dec 0xfffdc4a8, enc 0xfffe2d80]  pci_pre_init -- unchanged from katmai.
 */
#if defined(CONFIG_PCI)
int pci_pre_init(struct pci_controller * hose )
{
	unsigned long strap;

	/*-------------------------------------------------------------------+
	 *	The katmai board is always configured as the host & requires the
	 *	PCI arbiter to be enabled.
	 *-------------------------------------------------------------------*/
	mfsdr(sdr_sdstp1, strap);
	if( (strap & SDR0_SDSTP1_PAE_MASK) == 0 ) {
		printf("PCI: SDR0_STRP1[%08lX] - PCI Arbiter disabled.\n",strap);
		return 0;
	}

	return 1;
}
#endif	/* defined(CONFIG_PCI) */

/*
 * [dec 0xfffdc500, enc 0xfffe2f70]  TWC: local millisecond delay (1.3.0-rc2
 * has no common mdelay()).  static; INFERRED name.
 */
/*
 * The stock 1.3.0-rc2 440spe_pcie.h defines mdelay() as a statement macro;
 * the binary has a real function here, so TWC's (non-upstream) header did not.
 */
#undef mdelay
static void mdelay(unsigned long msec)
{
	while (msec--)
		udelay(1000);
}

#if defined(CONFIG_PCI)
/*
 * [dec 0xfffdc540, enc 0xfffe2fb0]  card-present test.
 * TWC: katmai tested a PRESENTn GPIO per slot; dash31 reads GPIO0_IR (the
 * read is still emitted) but ignores it: ports 0 and 1 are always "present",
 * port 2 never.  INFERRED name (katmai_pcie_card_present renamed).
 */
static int dash31_pcie_card_present(int port)
{
	u32 val;

	val = in32(GPIO0_IR);
	(void)val;
	return (unsigned int)port <= 1;
}

/*
 * [dec 0xfffdc58c, enc 0xfffe2e54]  TWC: decide per port whether it is
 * configured as PCIe endpoint, from the environment variable
 *     pcie_mode=<p0>:<p1>:<p2>        default "EP:RP:RP"
 * A token "ep" or "EP" selects endpoint mode; anything else root complex.
 * Port 0 is the x8 link to the IntelliStar host PC (endpoint); port 1 the
 * link to the on-card video FPGA (root complex).
 * The tokenizer is strtok() [dec 0xfffd8884] (lib_generic/string.c).
 */
static int is_endpoint(int port)
{
	char buf[20];
	char *s, *tok;

	s = getenv("pcie_mode");
	if (s == NULL)
		return 0;
	strcpy(buf, s);
	tok = strtok(buf, ":");
	switch (port) {
	case 0:
		break;
	case 2:
		if (strtok(NULL, ":") == NULL)
			return 0;
		/* fall through */
	case 1:
		tok = strtok(NULL, ":");
		break;
	default:
		return 0;
	}
	if (tok == NULL)
		return 0;
	return strcmp(tok, "ep") == 0 || strcmp(tok, "EP") == 0;
}

static struct pci_controller pcie_hose[3] = {{0},{0},{0}};

/*
 * [dec 0xfffdc6ac, enc 0xfffe2ffc]  pcie_setup_hoses -- katmai version with
 * TWC changes:
 *  - port 1 (FPGA link): wait up to 3,000,000 x 1 us for FPGA_DONE first;
 *  - extra 100 ms delay before every port init;
 *  - root/endpoint chosen per port by is_endpoint() (katmai: compile time);
 *  - endpoint ports are registered too, without a scan;
 *  - 128 MB outbound window per port (CFG_PCIE_MEMSIZE 0x08000000);
 *  - debug prints "dash31:pcie_setup_hoses ..." / "DONE".
 * Hose fields are set after a successful init (same as katmai).
 * MISTRAL [enc 0xfffe2ffc]: no FPGA_DONE wait and no 100 ms delay here
 * (the encoder waits in pci_target_init(), see below); otherwise identical.
 */
void pcie_setup_hoses(int busno)
{
	struct pci_controller *hose;
	int i, bus;
	char *env;
	unsigned int delay;
#ifdef CONFIG_TSTORM2
	int timeout;
#endif

	/*
	 * assume we're called after the PCIX hose is initialized, which takes
	 * bus ID 0 and therefore start numbering PCIe's from 1.
	 */
	bus = busno;
	for (i = 0; i <= 2; i++) {
		if (!dash31_pcie_card_present(i))
			continue;

#ifdef CONFIG_TSTORM2
		if (i == 1) {
			/* TWC: the decoder's video FPGA sits on PCIe port 1 */
			timeout = 3000000;
			printf("Waiting for FPGA_DONE bit.");
			while (timeout-- && !(in32(GPIO0_IR) & FPGA_DONE_BIT))
				udelay(1);
			if (in32(GPIO0_IR) & FPGA_DONE_BIT)
				printf("FPGA ready after %d loops\n", 3000000 - timeout);
			else
				printf("ERROR FPGA NOT ready\n");
		}
		printf("Delaying extra 100ms after FPGA_DONE.\n");
		mdelay(100);
#endif

		if (is_endpoint(i) ? ppc440spe_init_pcie_endport(i)
				   : ppc440spe_init_pcie_rootport(i)) {
			printf("PCIE%d: initialization as %s failed\n", i,
			       is_endpoint(i) ? "endpoint" : "root-complex");
			continue;
		}

		hose = &pcie_hose[i];
		hose->first_busno = bus;
		hose->last_busno = bus;
		hose->current_busno = bus;

		/* setup mem resource */
		pci_set_region(hose->regions + 0,
			       CFG_PCIE_MEMBASE + i * CFG_PCIE_MEMSIZE,
			       CFG_PCIE_MEMBASE + i * CFG_PCIE_MEMSIZE,
			       CFG_PCIE_MEMSIZE,
			       PCI_REGION_MEM
			);
		hose->region_count = 1;
		pci_register_hose(hose);

		if (is_endpoint(i)) {
			ppc440spe_setup_pcie_endpoint(hose, i);
			/*
			 * Reson for no scanning is endpoint can not generate
			 * upstream configuration accesses.
			 */
		} else {
			ppc440spe_setup_pcie_rootpoint(hose, i);

			env = getenv ("pciscandelay");
			if (env != NULL) {
				delay = simple_strtoul (env, NULL, 10);
				if (delay > 5)
					printf ("Warning, expect noticable delay before PCIe "
						"scan due to 'pciscandelay' value!\n");	/* TWC: space added */
				mdelay (delay * 1000);
			}

			/*
			 * Config access can only go down stream
			 */
			printf("dash31:pcie_setup_hoses calling pci_hose_scan\n");
			hose->last_busno = pci_hose_scan(hose);
			bus = hose->last_busno + 1;
			printf("DONE\n");
		}
	}
}
#endif	/* defined(CONFIG_PCI) */

/*
 * [dec 0xfffdc944, enc 0xfffe31ec]  pci_target_init -- katmai version plus
 * TWC: also programs PCIX0 vendor/device ID (katmai only the subsystem IDs)
 * and prints what it did.  MISTRAL then waits (500,000 x 1 us) for FPGA_DONE
 * and 100 ms.
 */
#if defined(CONFIG_PCI) && defined(CFG_PCI_TARGET_INIT)
void pci_target_init(struct pci_controller * hose )
{
#ifdef CONFIG_MISTRAL
	int timeout;
#endif
	/*-------------------------------------------------------------------+
	 * Disable everything
	 *-------------------------------------------------------------------*/
	out32r( PCIX0_PIM0SA, 0 ); /* disable */
	out32r( PCIX0_PIM1SA, 0 ); /* disable */
	out32r( PCIX0_PIM2SA, 0 ); /* disable */
	out32r( PCIX0_EROMBA, 0 ); /* disable expansion rom */

	/*-------------------------------------------------------------------+
	 * Map all of SDRAM to PCI address 0x0000_0000. Note that the 440
	 * strapping options to not support sizes such as 128/256 MB.
	 *-------------------------------------------------------------------*/
	out32r( PCIX0_PIM0LAL, CFG_SDRAM_BASE );
	out32r( PCIX0_PIM0LAH, 0 );
	out32r( PCIX0_PIM0SA, ~(gd->ram_size - 1) | 1 );
	out32r( PCIX0_BAR0, 0 );

	/*-------------------------------------------------------------------+
	 * Program the board's subsystem id/vendor id
	 *-------------------------------------------------------------------*/
	/* TWC: vendor/device id as well, with diagnostics */
	out16r( PCIX0_VENDID, CFG_PCI_SUBSYS_VENDORID );
	out16r( PCIX0_DEVID, CFG_PCI_SUBSYS_DEVICEID );
	out16r( PCIX0_SBSYSVID, CFG_PCI_SUBSYS_VENDORID );
	out16r( PCIX0_SBSYSID, CFG_PCI_SUBSYS_DEVICEID );
	printf("set PCIX0_VENDID(0x%x) to CFG_PCI_SUBSYS_VENDORID (0x%04x)\n",
	       PCIX0_VENDID, CFG_PCI_SUBSYS_VENDORID);
	printf("set PCIX0_DEVID(0x%x) to CFG_PCI_SUBSYS_DEVICEID (0x%04x)\n",
	       PCIX0_DEVID, CFG_PCI_SUBSYS_DEVICEID);
	printf("set PCIX0_SBSYSVID(0x%x) to CFG_PCI_SUBSYS_VENDORID (0x%04x)\n",
	       PCIX0_SBSYSVID, CFG_PCI_SUBSYS_VENDORID);
	printf("set PCIX0_SBSYSID(0x%x) to CFG_PCI_SUBSYS_DEVICEID (0x%04x)\n",
	       PCIX0_SBSYSID, CFG_PCI_SUBSYS_DEVICEID);

	out16r( PCIX0_CMD, in16r(PCIX0_CMD) | PCI_COMMAND_MEMORY );

#ifdef CONFIG_MISTRAL
	/* TWC: encoder waits for its FPGA here (shorter timeout) */
	timeout = 500000;
	printf("Waiting for FPGA_DONE bit.");
	while (timeout-- && !(in32(GPIO0_IR) & FPGA_DONE_BIT))
		udelay(1);
	if (in32(GPIO0_IR) & FPGA_DONE_BIT)
		printf("\nFPGA ready after %d loops\n", 500000 - timeout);
	else
		printf("\nERROR FPGA NOT ready\n");
	printf("Delaying extra 100ms after FPGA_DONE.\n");
	mdelay(100);
#endif
}
#endif	/* defined(CONFIG_PCI) && defined(CFG_PCI_TARGET_INIT) */

/*
 * [dec 0xfffdcac4, enc 0xfffe33e4]  checkboard -- katmai with TWC strings.
 */
int checkboard (void)
{
	char *s = getenv("serial#");

#if defined(CONFIG_MISTRAL)
	printf("Board: MISTRAL - TWC 440SPe Encoder Board");
#else
	printf("Board: TSTORM2 - TWC 440SPe ThunderStorm2 Board rev1");
#endif
	if (s != NULL) {
		puts(", serial# ");
		puts(s);
	}
	putc('\n');

	return 0;
}

/*
 * [dec 0xfffdcb30, enc 0xfffe3450]  board_early_init_f
 * katmai sequence; TWC deltas (all values verified in the binary):
 *   uic2pr 0xebebeb0f   (katmai 0xebebebff)
 *   uic1pr 0xffffdfcf   (katmai 0xffffffff)
 *   SDR0_PFC0 / GPIO0_OR / GPIO0_ODR / GPIO0_TCR = CFG_* from dash31.h
 *   + PLB arbitration: SDR0_AMP0 = 0xa0b5ff00, SDR0_AMP1 = 0x8800f000,
 *     SDR0_CP440 = 0x16aa6a02   (TWC, same in both cards)
 *   + boot_led(1)
 * The (katmai) mfsdr(sdr_mfr) read without use is still present.
 * The big katmai interrupt table comment is omitted here.
 */
int board_early_init_f (void)
{
	unsigned long mfr;

	mtdcr (uic3sr, 0xffffffff);	/* Clear all interrupts */
	mtdcr (uic3er, 0x00000000);	/* disable all interrupts */
	mtdcr (uic3cr, 0x00000000);	/* Set Critical / Non Critical interrupts: */
	mtdcr (uic3pr, 0xffffffff);	/* Set Interrupt Polarities*/
	mtdcr (uic3tr, 0x001fffff);	/* Set Interrupt Trigger Levels */
	mtdcr (uic3vr, 0x00000001);	/* Set Vect base=0,INT31 Highest priority */
	mtdcr (uic3sr, 0x00000000);	/* clear all  interrupts*/
	mtdcr (uic3sr, 0xffffffff);	/* clear all  interrupts*/

	mtdcr (uic2sr, 0xffffffff);	/* Clear all interrupts */
	mtdcr (uic2er, 0x00000000);	/* disable all interrupts*/
	mtdcr (uic2cr, 0x00000000);	/* Set Critical / Non Critical interrupts*/
	mtdcr (uic2pr, 0xebebeb0f);	/* TWC: Set Interrupt Polarities*/
	mtdcr (uic2tr, 0x74747400);	/* Set Interrupt Trigger Levels */
	mtdcr (uic2vr, 0x00000001);	/* Set Vect base=0,INT31 Highest priority */
	mtdcr (uic2sr, 0x00000000);	/* clear all interrupts */
	mtdcr (uic2sr, 0xffffffff);	/* clear all interrupts */

	mtdcr (uic1sr, 0xffffffff);	/* Clear all interrupts*/
	mtdcr (uic1er, 0x00000000);	/* disable all interrupts*/
	mtdcr (uic1cr, 0x00000000);	/* Set Critical / Non Critical interrupts*/
	mtdcr (uic1pr, 0xffffdfcf);	/* TWC: Set Interrupt Polarities */
	mtdcr (uic1tr, 0x001f8040);	/* Set Interrupt Trigger Levels*/
	mtdcr (uic1vr, 0x00000001);	/* Set Vect base=0,INT31 Highest priority */
	mtdcr (uic1sr, 0x00000000);	/* clear all interrupts*/
	mtdcr (uic1sr, 0xffffffff);	/* clear all interrupts*/

	mtdcr (uic0sr, 0xffffffff);	/* Clear all interrupts */
	mtdcr (uic0er, 0x00000000);	/* disable all interrupts excepted cascade    to be checked */
	mtdcr (uic0cr, 0x00104001);	/* Set Critical / Non Critical interrupts*/
	mtdcr (uic0pr, 0xffffffff);	/* Set Interrupt Polarities*/
	mtdcr (uic0tr, 0x010f0004);	/* Set Interrupt Trigger Levels */
	mtdcr (uic0vr, 0x00000001);	/* Set Vect base=0,INT31 Highest priority */
	mtdcr (uic0sr, 0x00000000);	/* clear all interrupts*/
	mtdcr (uic0sr, 0xffffffff);	/* clear all interrupts*/

/* SDR0_MFR should be part of Ethernet init */
	mfsdr (sdr_mfr, mfr);
	mfr &= ~SDR0_MFR_ECS_MASK;
/*	mtsdr(sdr_mfr, mfr); */

	mtsdr(SDR0_PFC0, CFG_PFC0);

	out32(GPIO0_OR, CFG_GPIO_OR);
	out32(GPIO0_ODR, CFG_GPIO_ODR);
	out32(GPIO0_TCR, CFG_GPIO_TCR);

	/* TWC: PLB4/PLB3 master priority and CPU PLB priority */
	mtsdr(SDR0_AMP0, 0xa0b5ff00);
	mtsdr(SDR0_AMP1, 0x8800f000);
	mtsdr(SDR0_CP440, 0x16aa6a02);

	boot_led(1);			/* TWC: boot progress LEDs */

	return 0;
}

/*
 * [dec 0xfffdccec, enc 0xfffe360c]  board_early_init_r -- TWC.
 * Called from board_init_r right after the (TWC-modified) udelay(2000).
 * TSTORM2: program the I2C clock synthesiser (rev B board: chip 0x6c, set
 * env "revb"; rev C: one of 0x69/0x6a/0x68/0x6b).  MISTRAL: LEDs only (its
 * PLL is programmed only by the "pll" command).
 */
int board_early_init_r(void)
{
#ifdef CONFIG_TSTORM2
	if (getenv("revb") != NULL)
		pll_config_revb();
	else
		pll_config_revc();
#endif
	boot_led(2);
	return 0;
}
