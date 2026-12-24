/*
 * Dash31 board definitions: the IntelliStar 2 HD cards (TSTORM2 decoder, MISTRAL
 * encoder), AMCC PPC440SPe.
 *
 * Reconstructed from the cards' kernel image (Linux 2.6.23-rc9-g4f85bb5e, arch/ppc,
 * G:\i2cards\extracted\raw\decoder\kernel.gz, flat binary loaded at 0xC0000000).
 * Addresses in comments are kernel virtual addresses of that image; names come from
 * its kallsyms table. The file name, the layout and the macro names follow the
 * upstream Yucca board (arch/ppc/platforms/4xx/yucca.h), which the Dash31 code was
 * derived from (INFERRED: the original header is not part of the evidence; only the
 * values used by the board code are known).
 */

#ifdef __KERNEL__
#ifndef __ASM_DASH31_H__
#define __ASM_DASH31_H__

#include <platforms/4xx/ppc440spe.h>

/* F/W TLB mapping used in bootloader glue to reset EMAC (as Yucca, INFERRED) */
#define PPC44x_EMAC0_MR0	0xa0000800

/*
 * External timer clock frequency.
 * 0xc02c7c04 dash31_calibrate_decr: lis/ori 0x017d7840 when CCR1[TCS] is set.
 */
#define DASH31_TMR_CLK		25000000

/*
 * System clock and UART reference passed to ibm440gx_get_clocks().
 * 0xc02c7c40 dash31_setup_arch: r4 = 0x01fca055, r5 = 0x00a8c000.
 */
#define DASH31_SYSCLK		33333333
#define DASH31_SER_CLK		(6 * 1843200)

/*
 * Serial port defines.
 * 0xc02c7c40 dash31_setup_arch: three early_serial_setup() calls (CONFIG_SERIAL_8250_NR_UARTS=3).
 */
#define RS_TABLE_SIZE	3

/* Bootloader UART mappings used before early_serial_setup. INFERRED: the cards'
 * U-Boot maps the 440SPe peripherals at EA 0xa0000000 like Katmai/Yucca
 * (docs/u-boot.md section 3.3). */
#define UART0_IO_BASE	0xa0000200
#define UART1_IO_BASE	0xa0000300
#define UART2_IO_BASE	0xa0000600

/* 0xc02c80a0 dash31_setup_arch: UART2 uartclk = 0x00a8c000 */
#define BASE_BAUD	11059200
#define STD_UART_OP(num)					\
	{ 0, BASE_BAUD, 0, UART##num##_INT,			\
		(ASYNC_BOOT_AUTOCONF | ASYNC_SKIP_TEST),	\
		iomem_base: (void*)UART##num##_IO_BASE,		\
		io_type: SERIAL_IO_MEM},

#define SERIAL_PORT_DFNS	\
	STD_UART_OP(0)		\
	STD_UART_OP(1)		\
	STD_UART_OP(2)

/*
 * PCI support (0xc02c7c40 dash31_setup_arch, inlined setup_hoses).
 *
 * Hose 0 is the PCI-X bridge, hoses 1..3 are PCIe ports 0..2. PCIe port 0 is the
 * card's own link to the host PC and is never set up as a hose (the loop skips it).
 */
/* PCI-X: 256 MB outbound window, PCI address = PLB address (POM0) */
#define DASH31_PCIX_LOWER_MEM	0x80000000
#define DASH31_PCIX_UPPER_MEM	0x8fffffff
#define DASH31_PCIX_MEM_SIZE	0x10000000
/* POM0LAH: the PCI-X outbound window sits at PLB 0x0000000d_80000000 */
#define DASH31_PCIX_POM0LAH	0x0000000d
/* PIM0SA/PIM0SAH: 1 GB inbound window at PCI 0 (sizing mask 0xc0000000 | enable/prefetch) */
#define DASH31_PCIX_PIM0SA	0xc0000007
#define DASH31_PCIX_PIM0SAH	0xffffffff
/* PCI-X configuration access (setup_indirect_pci), bridge registers, I/O space */
#define DASH31_PCIX0_CFGA	0x5ec00000UL
#define DASH31_PCIX0_CFGD	0x5ec00004UL
#define DASH31_PCIX0_REG_BASE	0x0000000c0ec80000ULL
#define DASH31_PCIX0_IO_BASE	0x0000000c08000000ULL
/* PIM0SAH / PIM2SAH: not in <asm/ibm44x.h> of 2.6.23 */
#define PCIX0_PIM0SAH		0x0f8
#define PCIX0_PIM2SAH		0x0fc

/* PCIe: 128 MB per port, port n at 0x90000000 + n * 0x08000000 */
#define DASH31_PCIE_LOWER_MEM	0x90000000
#define DASH31_PCIE_MEM_SIZE	0x08000000

/* 16 KB of PCI I/O space per hose, hose n at n * 0x4000 */
#define DASH31_PCI_IO_SIZE	0x00004000

/*
 * Delay after setting up a hose and before scanning it.
 * 0xc02c7f50..0xc02c7f7c: 10000 x udelay(1000).
 */
#define DASH31_PCI_SETTLE_MS	10000

/*
 * Board flash (drivers/mtd/maps/dash31.c, 0xc02d335c init_dash31):
 * 16 MB CFI NOR on EBC CS0 (U-Boot: PB0CR 0xff09x000, docs/u-boot.md section 3.2).
 */
#define DASH31_FLASH_BASE	0xff000000
#define DASH31_FLASH_SIZE	0x01000000

/*
 * GPIO0 (0x00000004_f0000700, 440SPe GPIO controller). The two bit-banged SPI
 * masters (drivers/spi/spi_thunderstorm.c, spi_nielsen.c) drive GPIO0_OR (offset 0)
 * and sample GPIO0_IR (offset 0x1c). Bit n of the PowerPC numbering is GPIO n.
 */
#define DASH31_GPIO0_BASE	0x00000004f0000700ULL
#define DASH31_GPIO0_SIZE	0x20

#endif				/* __ASM_DASH31_H__ */
#endif				/* __KERNEL__ */
