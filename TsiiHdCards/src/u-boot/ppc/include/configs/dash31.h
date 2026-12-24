/*
 * include/configs/dash31.h -- TWC "dash31" board configuration for U-Boot 1.3.0-rc2
 *
 * RECONSTRUCTED from the shipped images (no TWC source available):
 *   decoder TSTORM2 : decoderFirmware_6.14.0.5675/files/dec.u-boot.bin
 *                     "U-Boot 1.3.0-rc2 (Aug 27 2015 - 17:15:14)"
 *   encoder MISTRAL : encoderFirmware_6.14.0.5675/files/enc.u-boot.bin
 *                     "U-Boot 1.3.0-rc2 (Aug 27 2015 - 17:16:29)"
 * Derived by TWC from AMCC Katmai (include/configs/katmai.h, U-Boot 1.3.0-rc2).
 *
 * The board/config name "dash31" is taken from the binaries (default env
 * "hostname=dash31", bsetup's "ip=%s::%s:%s:dash31::off", the debug print
 * "dash31:pcie_setup_hoses calling pci_hose_scan") and from the cards' Linux
 * kernel (CONFIG_DASH31, "PPC440SPe EVB (Dash31)").  The directory name
 * board/twc/dash31 is INFERRED.
 *
 * One header serves both cards; the image differences are selected with
 *   CONFIG_TSTORM2  (decoder card, "Board: TSTORM2 - TWC 440SPe ThunderStorm2 Board rev1")
 *   CONFIG_MISTRAL  (encoder card, "Board: MISTRAL - TWC 440SPe Encoder Board")
 * Whether TWC used one header with a switch or two headers is unknown (INFERRED).
 *
 * Provenance tags used below:
 *   [BIN]     value verified in the binary (address given where useful)
 *   [KATMAI]  carried over from katmai.h; consistent with, but not proven by, the binary
 *   INFERRED  guessed
 */

#ifndef __CONFIG_H
#define __CONFIG_H

#if !defined(CONFIG_TSTORM2) && !defined(CONFIG_MISTRAL)
#define CONFIG_TSTORM2		1	/* default: decoder card */
#endif

/*-----------------------------------------------------------------------
 * High Level Configuration Options
 *----------------------------------------------------------------------*/
#define CONFIG_DASH31		1	/* Board is a TWC dash31 (INFERRED macro name) */
#define CONFIG_4xx		1	/* ... PPC4xx family	*/
#define CONFIG_440		1	/* ... PPC440 family	*/
#define CONFIG_440SPE		1	/* [BIN] checkcpu, 440SPe PCIe/DDR2 code */
#undef	CFG_DRAM_TEST			/* [BIN] testdram not in init_sequence */

#define CONFIG_SYS_CLK_FREQ	33333333	/* [KATMAI]; bootstrap cmd assumes 33 MHz sysclk */

#define CONFIG_BOARD_EARLY_INIT_F 1	/* [BIN] init_sequence[0] = board_early_init_f */
#define CONFIG_BOARD_EARLY_INIT_R 1	/* [BIN] board_init_r calls it right after serial_initialize */
#define CONFIG_MISC_INIT_F	1	/* [BIN] init_sequence has (empty) misc_init_f */
#define CONFIG_MISC_INIT_R	1	/* [BIN] board_init_r calls misc_init_r (flash size fixup) */
#undef  CONFIG_SHOW_BOOT_PROGRESS

/*-----------------------------------------------------------------------
 * Base addresses -- Note these are effective addresses where the
 * actual resources get mapped (not physical addresses)
 *----------------------------------------------------------------------*/
#define CFG_MONITOR_LEN		(256 * 1024)	/* [BIN] 256 KiB image, TEXT_BASE 0xfffc0000 */
#define CFG_MALLOC_LEN		(512 * 1024)	/* [KATMAI] */

#define CFG_SDRAM_BASE		0x00000000	/* _must_ be 0		*/
#define CFG_FLASH_BASE		0xff000000	/* [BIN] EBC PB0CR 0xff0xx000, 16 MB */
#define CFG_MONITOR_BASE	TEXT_BASE
#define CFG_PERIPHERAL_BASE	0xa0000000	/* [BIN] GPIO0 at 0xa0000700 */
#define CFG_ISRAM_BASE		0x90000000	/* [BIN] tlbtab */

#define CFG_PCI_MEMBASE		0x80000000	/* [BIN] tlbtab */
#define CFG_PCI_BASE		0xd0000000	/* [BIN] tlbtab; PCIX0 regs 0xdec80000 */
#define CFG_PCI_TARGBASE	CFG_PCI_MEMBASE

#define CFG_PCIE_MEMBASE	0xb0000000	/* [BIN] hose[i].regions[0] = 0xb0000000 + i * 0x08000000 */
#define CFG_PCIE_MEMSIZE	0x08000000	/* [BIN] (katmai: 0x01000000) */
#define CFG_PCIE_BASE		0xe0000000	/* PCIe UTL regs */

#define CFG_PCIE0_CFGBASE	0xc0000000
#define CFG_PCIE1_CFGBASE	0xc1000000
#define CFG_PCIE2_CFGBASE	0xc2000000
#define CFG_PCIE0_XCFGBASE	0xc3000000
#define CFG_PCIE1_XCFGBASE	0xc3001000
#define CFG_PCIE2_XCFGBASE	0xc3002000

/* System RAM mapped to PCI space */
#define CONFIG_PCI_SYS_MEM_BUS	CFG_SDRAM_BASE
#define CONFIG_PCI_SYS_MEM_PHYS	CFG_SDRAM_BASE
#define CONFIG_PCI_SYS_MEM_SIZE	(1024 * 1024 * 1024)

/*
 * TWC: EBC CS1 (katmai: Xilinx SystemACE) carries the board FPGA register
 * file: 16-bit registers at 0xfe000000 + 4 * reg ([BIN] fpga_reg_read/write,
 * GS2971 enable bit in reg 0 on MISTRAL).
 */
#define CFG_FPGA_BASE		0xfe000000	/* INFERRED name */
#define CFG_ACE_BASE		CFG_FPGA_BASE	/* tlbtabB still names it CFG_ACE_BASE */

/*
 * TWC: second FPGA window (video/audio engine) reached through PCIe:
 * 256 KiB at EA 0x90040000 -> PLB 0xd_c000_0000 (PCIe outbound space; mapping INFERRED) ([BIN] tlbtabB extra entry);
 * registers are little-endian 32 bit (all accesses byte-swapped).
 */
#define CFG_TWC_FPGA_WIN	0x90040000	/* INFERRED name */

/*-----------------------------------------------------------------------
 * Initial RAM & stack pointer (placed in internal SRAM)
 *----------------------------------------------------------------------*/
#define CFG_TEMP_STACK_OCM	1
#define CFG_OCM_DATA_ADDR	CFG_ISRAM_BASE
#define CFG_INIT_RAM_ADDR	CFG_ISRAM_BASE	/* Initial RAM address	*/
#define CFG_INIT_RAM_END	0x2000		/* End of used area in RAM */
#define CFG_GBL_DATA_SIZE	128		/* num bytes initial data */

#define CFG_GBL_DATA_OFFSET	(CFG_INIT_RAM_END - CFG_GBL_DATA_SIZE)
#define CFG_POST_WORD_ADDR	(CFG_GBL_DATA_OFFSET - 0x4)
#define CFG_INIT_SP_OFFSET	CFG_POST_WORD_ADDR

/*-----------------------------------------------------------------------
 * Serial Port
 *----------------------------------------------------------------------*/
#define CONFIG_SERIAL_MULTI	1	/* [BIN] "serial0"/"serial1" devices */
#undef CONFIG_UART1_CONSOLE
#undef CFG_EXT_SERIAL_CLOCK
#define CONFIG_BAUDRATE		115200	/* [BIN] default env baudrate=115200 */

#define CFG_BAUDRATE_TABLE  \
	{300, 600, 1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200}

/*-----------------------------------------------------------------------
 * DDR SDRAM
 *----------------------------------------------------------------------*/
#if defined(CONFIG_MISTRAL)
#define CONFIG_SPD_EEPROM	1	/* [BIN] enc: 44x_spd_ddr2 (SPD, autocalibration) */
#define SPD_EEPROM_ADDRESS	{0x51, 0x52}	/* [KATMAI] */
#define CONFIG_DDR_ECC		1	/* [KATMAI] */
#else
/* TSTORM2: soldered DDR2, fixed register set in board/twc/dash31/sdram.c [BIN] */
#undef  CONFIG_SPD_EEPROM
#endif
#undef  CONFIG_STRESS

/*-----------------------------------------------------------------------
 * I2C
 *----------------------------------------------------------------------*/
#define CONFIG_HARD_I2C		1	/* [BIN] cpu/ppc4xx/i2c.c */
#undef	CONFIG_SOFT_I2C
#define CFG_I2C_SPEED		100000
#define CFG_I2C_SLAVE		0x7F

#define CONFIG_I2C_MULTI_BUS		/* [BIN] i2c_set_bus_num(0/1) */
#define CONFIG_I2C_CMD_TREE		/* [BIN] "i2c" command present */
#define CFG_SPD_BUS_NUM		0

#define IIC0_BOOTPROM_ADDR	0x50	/* [BIN] bootstrap prom0 */
#define IIC0_ALT_BOOTPROM_ADDR	0x54	/* [BIN] bootstrap prom1 */

/* I2C clock synthesizer on bus 1 (TWC, [BIN] pll command / board_early_init_r) */
#define CFG_TWC_PLL_BUS		1
#define CFG_TWC_PLL_REVB_ADDR	0x6c
#define CFG_TWC_PLL_REVC_ADDRS	{0x69, 0x6a, 0x68, 0x6b}

/* RTC configuration */
#define CONFIG_RTC_M41T11	1	/* [BIN] "m41t11 RTC ..." strings, date cmd */
#define CFG_RTC_BUS_NUM		1
#define CFG_I2C_RTC_ADDR	0x68
#define CFG_M41T11_BASE_YEAR	1900

/*-----------------------------------------------------------------------
 * Environment
 *----------------------------------------------------------------------*/
#define	CFG_ENV_IS_IN_FLASH	1	/* [BIN] env_flash.c with redundancy */

#undef	CONFIG_PREBOOT			/* [BIN] no preboot in default env */
#undef	CONFIG_BOOTARGS

/*
 * [BIN] default_environment @ dec 0xfffec13c / enc 0xffff6db8, verbatim:
 *   bootcmd=run flash_self, bootdelay=5, baudrate=115200, loads_echo=1,
 *   netdev=eth0, hostname=dash31, pciconfighost=1, pcie_mode=EP:RP:RP
 * Note: "flash_self" itself is NOT defined in the default environment; it
 * comes from the environment sector written in production (not in corpus).
 */
#define	CONFIG_EXTRA_ENV_SETTINGS					\
	"netdev=eth0\0"							\
	"hostname=dash31\0"						\
	"pciconfighost=1\0"						\
	"pcie_mode=EP:RP:RP\0"						\
	""

#define CONFIG_BOOTCOMMAND	"run flash_self"	/* [BIN] */
#define CONFIG_BOOTDELAY	5	/* [BIN] */
#define CONFIG_AUTOBOOT_KEYED	1	/* [BIN] main.c abortboot keyed variant */
#define CONFIG_AUTOBOOT_PROMPT	"Enter \"stop\" to stop boot\n"	/* [BIN] */
#define CONFIG_AUTOBOOT_STOP_STR "stop"	/* [BIN] */

#define CONFIG_LOADS_ECHO	1	/* [BIN] loads_echo=1 in default env */
#undef	CFG_LOADS_BAUD_CHANGE

#define CONFIG_BOOTP_BOOTFILESIZE
#define CONFIG_BOOTP_BOOTPATH
#define CONFIG_BOOTP_GATEWAY
#define CONFIG_BOOTP_HOSTNAME

/*
 * Command line configuration.  [BIN] = command table of each image.
 */
#include <config_cmd_default.h>

#undef  CONFIG_CMD_FPGA
#undef  CONFIG_CMD_LOADB
#undef  CONFIG_CMD_LOADS
#undef  CONFIG_CMD_XIMG
#define CONFIG_CMD_ASKENV
#define CONFIG_CMD_DATE
#define CONFIG_CMD_I2C
#define CONFIG_CMD_IRQ
#define CONFIG_CMD_MII
#define CONFIG_CMD_PCI
#define CONFIG_CMD_SDRAM		/* isdram */

#if defined(CONFIG_MISTRAL)
#define CONFIG_CMD_DHCP
#define CONFIG_CMD_PING
#define CONFIG_CMD_SNTP
#define CONFIG_CMD_SPI			/* sspi: GS2971 SDI deserializer config */
#else
#undef  CONFIG_CMD_NET			/* TSTORM2: no networking in u-boot */
#undef  CONFIG_CMD_NFS
#endif

/*-----------------------------------------------------------------------
 * Soft SPI (MISTRAL only) -- GPIO bit-banged, common/soft_spi.c
 * [BIN] spi_xfer @ enc 0xfffde9f0; pins from the helper functions in
 * board/twc/dash31/cmd_twc.c.  Chip selects: spi_chipsel[] = GPIO10, 14, 15.
 *----------------------------------------------------------------------*/
#if defined(CONFIG_MISTRAL)
#define CONFIG_SOFT_SPI
#ifndef __ASSEMBLY__
extern int  dash31_spi_read(void);
extern void dash31_spi_sda(int bit);
extern void dash31_spi_scl(int bit);
#endif
#define SPI_READ	dash31_spi_read()	/* GPIO12 input  */
#define SPI_SDA(bit)	dash31_spi_sda(bit)	/* GPIO13 output */
#define SPI_SCL(bit)	dash31_spi_scl(bit)	/* GPIO11 output */
#define SPI_DELAY	udelay(2)		/* [BIN] udelay(2) twice per bit */
#endif

/*-----------------------------------------------------------------------
 * Ethernet
 *----------------------------------------------------------------------*/
#define	CONFIG_IBM_EMAC4_V4	1	/* 440SPe has this EMAC version	*/
#define CONFIG_MII		1	/* [BIN] mii command + miiphy in both */
#define CONFIG_PHY_ADDR		1	/* [KATMAI] */
#if defined(CONFIG_MISTRAL)
#define CONFIG_HAS_ETH0			/* [BIN] enc: 4xx_enet.c, "Net:   " */
#define CONFIG_PHY_RESET        1
#define CONFIG_PHY_RESET_DELAY	1000
#define CONFIG_CIS8201_PHY	1	/* [KATMAI] */
#define CONFIG_PHY_GIGE		1
#define CFG_RX_ETH_BUFFER	32
#define CONFIG_NET_MULTI
#endif
#undef CONFIG_NETCONSOLE
#undef CONFIG_WATCHDOG

/*-----------------------------------------------------------------------
 * Miscellaneous configurable options
 *----------------------------------------------------------------------*/
#define CFG_LONGHELP				/* [BIN] long help texts present */
#define CFG_PROMPT		"=> "		/* [BIN] */
#define CFG_CBSIZE		256
#define CFG_PBSIZE		(CFG_CBSIZE+sizeof(CFG_PROMPT)+16)
#define CFG_MAXARGS		16		/* [BIN] maxargs of md/printenv etc. */
#define CFG_BARGSIZE		CFG_CBSIZE

#define CFG_MEMTEST_START	0x0400000
#define CFG_MEMTEST_END		0x0C00000

#define CFG_LOAD_ADDR		0x100000
#define CFG_EXTBDINFO		1
#define CFG_HZ			1000

#define CONFIG_CMDLINE_EDITING	1
#define CONFIG_LOOPW            1	/* [BIN] loopw */
#define CONFIG_MX_CYCLIC        1	/* [BIN] mdc/mwc */
#define CONFIG_ZERO_BOOTDELAY_CHECK
#define CONFIG_VERSION_VARIABLE 1	/* [BIN] "ver" env variable */

#define CFG_4xx_RESET_TYPE	0x2	/* [KATMAI] chip reset */

/*-----------------------------------------------------------------------
 * FLASH related
 *----------------------------------------------------------------------*/
#define CFG_FLASH_CFI			/* [BIN] "CFI conformant FLASH" */
#define CFG_FLASH_CFI_DRIVER
#define CFG_FLASH_EMPTY_INFO
#define CFG_FLASH_USE_BUFFER_WRITE 1

#define CFG_FLASH_BANKS_LIST    {CFG_FLASH_BASE}
#define CFG_MAX_FLASH_BANKS     1
#define CFG_MAX_FLASH_SECT	1024
#undef	CFG_FLASH_CHECKSUM
#define CFG_FLASH_ERASE_TOUT	120000
#define CFG_FLASH_WRITE_TOUT	500

/*
 * [BIN] env_flash.c data words fffa0000 fff80000 fffbffff fff9ffff
 * (dec 0xfffec1bc): primary env sector 0xfffa0000, redundant 0xfff80000,
 * 128 KiB sectors; li r5,0x3ffb (ENV_SIZE with flag byte) -> 16 KiB env.
 * (These are the words an earlier analysis read as a 0xfff80000 link base.)
 */
#define CFG_ENV_SECT_SIZE	0x20000
#define CFG_ENV_ADDR		(CFG_MONITOR_BASE-CFG_ENV_SECT_SIZE)
#define	CFG_ENV_SIZE		0x4000
#define CFG_ENV_ADDR_REDUND	(CFG_ENV_ADDR-CFG_ENV_SECT_SIZE)
#define CFG_ENV_SIZE_REDUND	(CFG_ENV_SIZE)

/*-----------------------------------------------------------------------
 * PCI stuff
 *----------------------------------------------------------------------*/
#define CONFIG_PCI			/* include pci support		*/
#define CONFIG_PCI_PNP		1
#define CONFIG_PCI_SCAN_SHOW	1	/* [BIN] "PCI:   Bus Dev VenId DevId Class Int" */
#define CONFIG_PCI_CONFIG_HOST_BRIDGE

#define CFG_PCI_TARGET_INIT		/* [BIN] board pci_target_init */
#undef	CFG_PCI_MASTER_INIT

/*
 * [BIN] pci_target_init: PCIX0 vendor/subsystem vendor 0x1015,
 * device/subsystem 0x0001 (TSTORM2) / 0x0002 (MISTRAL); class 0x0b2000 is
 * programmed by the PCIe endpoint code (PECFG_VENDEVIDPA etc.).
 */
#define CFG_PCI_SUBSYS_VENDORID 0x1015
#if defined(CONFIG_MISTRAL)
#define CFG_PCI_SUBSYS_DEVICEID 0x0002
#else
#define CFG_PCI_SUBSYS_DEVICEID 0x0001
#endif

#undef CONFIG_EEPRO100
#undef CONFIG_SYSTEMACE			/* katmai CF slot replaced by FPGA */

/*-----------------------------------------------------------------------
 * External Bus Controller (EBC) Setup  -- [BIN] cpu_init_f
 * (raw register values; katmai used the EBC_BXAP_xxx/EBC_BXCR_xxx macros)
 *----------------------------------------------------------------------*/
/* Memory Bank 0 (Flash) */
#define CFG_EBC_PB0AP		0x06050000
#if defined(CONFIG_MISTRAL)
#define CFG_EBC_PB0CR		0xff09a000	/* 0xff000000, 16 MB, R/W, 16 bit */
#else
#define CFG_EBC_PB0CR		0xff098000	/* 0xff000000, 16 MB, R/W,  8 bit */
#endif
/* Memory Bank 1 (board FPGA register file) */
#define CFG_EBC_PB1AP		0x01855280
#define CFG_EBC_PB1CR		0xfe01a000	/* 0xfe000000,  1 MB, R/W, 16 bit */

#define CFG_EBC_CFG		0x07c00000

/*-----------------------------------------------------------------------
 * GPIO / pin function setup  -- [BIN] board_early_init_f
 *----------------------------------------------------------------------*/
#if defined(CONFIG_MISTRAL)
#define CFG_PFC0		0xffff006f
#define CFG_GPIO_OR		0x18000008
#define CFG_GPIO_TCR		0xfc370007
#else
#define CFG_PFC0		0xffffc02f
#define CFG_GPIO_OR		0x180c0020
#define CFG_GPIO_TCR		0xfc7c002f
#endif
#define CFG_GPIO_ODR		0x00000008

#define CFG_GPIO_FPGA_DONE	8	/* GPIO0_IR 0x00800000 [BIN] INFERRED name */
#define CFG_GPIO_SPI_MISO	12	/* MISTRAL [BIN] */

/*
 * For booting Linux, the board info and command line data
 * have to be in the first 8 MB of memory, since this is
 * the maximum mapped by the Linux kernel during initialization.
 */
#define CFG_BOOTMAPSZ		(8 << 20)	/* Initial Memory map for Linux */

/*
 * Internal Definitions
 */
#define CFG_DCACHE_SIZE		32768
#define CFG_CACHELINE_SIZE	32
#if defined(CONFIG_CMD_KGDB)
#define CFG_CACHELINE_SHIFT	5
#endif

#define BOOTFLAG_COLD	0x01
#define BOOTFLAG_WARM	0x02

#endif	/* __CONFIG_H */
