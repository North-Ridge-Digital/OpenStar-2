/*
 * Dash31 board specific routines: the IntelliStar 2 HD cards (TSTORM2 decoder and
 * MISTRAL encoder), AMCC PPC440SPe.
 *
 * Reconstructed from the cards' kernel image (Linux 2.6.23-rc9-g4f85bb5e, arch/ppc,
 * todd@se-linuxdsp, Aug 27 2015; G:\i2cards\extracted\raw\decoder\kernel.gz, a flat
 * binary loaded at 0xC0000000). Every function cites its address in that image; the
 * names are from its kallsyms table. Static helpers that gcc 4.2 inlined have no
 * symbol of their own; their names are INFERRED from the upstream Yucca board
 * (arch/ppc/platforms/4xx/yucca.c), which this file follows line by line where the
 * binary agrees with it.
 *
 * Based on yucca.c:
 * Roland Dreier <rolandd@cisco.com> (based on luan.c by Matt Porter)
 *
 * Copyright 2004-2005 MontaVista Software Inc.
 * Copyright (c) 2005 Cisco Systems.  All rights reserved.
 *
 * This program is free software; you can redistribute  it and/or modify it
 * under  the terms of  the GNU General  Public License as published by the
 * Free Software Foundation;  either version 2 of the  License, or (at your
 * option) any later version.
 */

#include <linux/stddef.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/errno.h>
#include <linux/reboot.h>
#include <linux/pci.h>
#include <linux/kdev_t.h>
#include <linux/types.h>
#include <linux/major.h>
#include <linux/blkdev.h>
#include <linux/console.h>
#include <linux/delay.h>
#include <linux/initrd.h>
#include <linux/seq_file.h>
#include <linux/root_dev.h>
#include <linux/tty.h>
#include <linux/serial.h>
#include <linux/serial_core.h>
#include <linux/serial_8250.h>
#include <linux/platform_device.h>
#include <linux/spi/spi.h>

#include <asm/system.h>
#include <asm/pgtable.h>
#include <asm/page.h>
#include <asm/dma.h>
#include <asm/io.h>
#include <asm/machdep.h>
#include <asm/ocp.h>
#include <asm/pci-bridge.h>
#include <asm/time.h>
#include <asm/bootinfo.h>
#include <asm/ppc4xx_pic.h>
#include <asm/ppcboot.h>

#include <syslib/ibm44x_common.h>
#include <syslib/ibm440gx_common.h>
#include <syslib/ibm440sp_common.h>
#include <syslib/ppc4xx_pcie.h>

extern bd_t __res;

/* 0xc02d81a0 (.init.data): passed to ibm440gx_get_clocks / ibm440gx_l2c_setup */
static struct ibm44x_clocks clocks __initdata;

/*
 * 0xc02d81bc (.init.data, 16 bytes, all 0x01), read by ppc4xx_pic_init (0xc02c7038).
 * One entry per external IRQ set in ppc4xx_core_uic_cfg[].ext_irq_mask
 * (ppc440spe.c: UIC0 0x00402000, UIC1 0x80007c30, UIC2 0x000000fc = 16 bits).
 * 0x01 = level sensitive, active low. Yucca has no such table.
 */
unsigned char ppc4xx_uic_ext_irq_cfg[] __initdata = {
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC0 IRQ 9 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC0 IRQ 18 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC1 IRQ 32 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC1 IRQ 49 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC1 IRQ 50 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC1 IRQ 51 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC1 IRQ 52 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC1 IRQ 53 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC1 IRQ 58 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC1 IRQ 59 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC2 IRQ 88 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC2 IRQ 89 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC2 IRQ 90 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC2 IRQ 91 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC2 IRQ 92 */
	(IRQ_SENSE_LEVEL | IRQ_POLARITY_NEGATIVE),	/* UIC2 IRQ 93 */
};

/*
 * 0xc02a29a0 (.data): two AT45 DataFlash chips, one on each GPIO SPI master
 * (bus 0 = spi_thunderstorm, bus 1 = spi_nielsen), 15 MHz, chip select 0, mode 0.
 */
static struct spi_board_info dash31_spi_board_info[] = {
	{
		.modalias	= "mtd_dataflash",
		.max_speed_hz	= 15000000,
		.bus_num	= 0,
		.chip_select	= 0,
	},
	{
		.modalias	= "mtd_dataflash",
		.max_speed_hz	= 15000000,
		.bus_num	= 1,
		.chip_select	= 0,
	},
};

/* 0xc02a29f8 (.data): bound by drivers/spi/spi_nielsen.c */
static struct platform_device dash31_spi_nielsen_device = {
	.name		= "spi_nielsen",
	.id		= 0,
};

/* 0xc02a2b28 (.data): bound by drivers/spi/spi_thunderstorm.c */
static struct platform_device dash31_spi_thunderstorm_device = {
	.name		= "spi_thunderstorm",
	.id		= 0,
};

/*
 * 0xc02c7b18 dash31_setup_pdevs, arch_initcall (initcall table 0xc02d94a0, after
 * ppc_init and before ppc440spe_register_raid_devices / pcibios_init).
 */
static int __init dash31_setup_pdevs(void)
{
	spi_register_board_info(dash31_spi_board_info,
				ARRAY_SIZE(dash31_spi_board_info));
	platform_device_register(&dash31_spi_nielsen_device);
	platform_device_register(&dash31_spi_thunderstorm_device);
	return 0;
}
arch_initcall(dash31_setup_pdevs);

/* 0xc02c7c04 dash31_calibrate_decr (as yucca_calibrate_decr) */
static void __init
dash31_calibrate_decr(void)
{
	unsigned int freq;

	if (mfspr(SPRN_CCR1) & CCR1_TCS)
		freq = DASH31_TMR_CLK;
	else
		freq = clocks.cpu;

	ibm44x_calibrate_decr(freq);
}

/*
 * 0xc00130d4 dash31_show_cpuinfo. Unlike yucca_show_cpuinfo it also prints the
 * 440GX-style L2 cache line (calls ibm440gx_show_cpuinfo 0xc000c678).
 */
static int
dash31_show_cpuinfo(struct seq_file *m)
{
	seq_printf(m, "vendor\t\t: AMCC\n");
	seq_printf(m, "machine\t\t: PPC440SPe EVB (Dash31)\n");
	ibm440gx_show_cpuinfo(m);

	return 0;
}

/*
 * Hose types, indexed by hose->index (0xc02df404, .bss, 4 words). The value is the
 * loop index of dash31_setup_hoses(): 0 = PCI-X, 1..3 = PCIe port 0..2. Yucca has
 * an extra HOSE_UNKNOWN = 0; the binary stores the bare loop index.
 */
static enum {
	HOSE_PCIX,
	HOSE_PCIE0,
	HOSE_PCIE1,
	HOSE_PCIE2
} hose_type[4];

/*
 * 0xc0013124 dash31_map_irq. Tables at 0xc0234995 (.rodata): PCI-X slot pins
 * A..D = 52, 51, 50, 49 (Yucca: 81, -1, -1, -1); the PCIe tables are Yucca's.
 */
static int
dash31_map_irq(struct pci_dev *dev, unsigned char idsel, unsigned char pin)
{
	struct pci_controller *hose = pci_bus_to_hose(dev->bus->number);

	if (hose_type[hose->index] == HOSE_PCIX) {
		static char pci_irq_table[][4] =
		/*
		 *	PCI IDSEL/INTPIN->INTLINE
		 *	  A   B   C   D
		 */
		{
			{ 52, 51, 50, 49 },	/* IDSEL 1 - PCIX0 Slot 0 */
		};
		const long min_idsel = 1, max_idsel = 1, irqs_per_slot = 4;
		return PCI_IRQ_TABLE_LOOKUP;
	} else if (hose_type[hose->index] == HOSE_PCIE0) {
		static char pci_irq_table[][4] =
		/*
		 *	PCI IDSEL/INTPIN->INTLINE
		 *	  A   B   C   D
		 */
		{
			{ 96, 97, 98, 99 },
		};
		const long min_idsel = 1, max_idsel = 1, irqs_per_slot = 4;
		return PCI_IRQ_TABLE_LOOKUP;
	} else if (hose_type[hose->index] == HOSE_PCIE1) {
		static char pci_irq_table[][4] =
		/*
		 *	PCI IDSEL/INTPIN->INTLINE
		 *	  A   B   C   D
		 */
		{
			{ 100, 101, 102, 103 },
		};
		const long min_idsel = 1, max_idsel = 1, irqs_per_slot = 4;
		return PCI_IRQ_TABLE_LOOKUP;
	} else if (hose_type[hose->index] == HOSE_PCIE2) {
		static char pci_irq_table[][4] =
		/*
		 *	PCI IDSEL/INTPIN->INTLINE
		 *	  A   B   C   D
		 */
		{
			{ 104, 105, 106, 107 },
		};
		const long min_idsel = 1, max_idsel = 1, irqs_per_slot = 4;
		return PCI_IRQ_TABLE_LOOKUP;
	}
	return -1;
}

/*
 * Inlined into 0xc02c7c40 dash31_setup_arch (name from its printk,
 * "<4>Calling dash31_set_emacdata\n" at 0xc0268544). Same values as Yucca.
 */
static void __init dash31_set_emacdata(void)
{
	struct ocp_def *def;
	struct ocp_func_emac_data *emacdata;

	printk(KERN_WARNING "Calling dash31_set_emacdata\n");

	/* Set phy_map, phy_mode, and mac_addr for the EMAC */
	def = ocp_get_one_device(OCP_VENDOR_IBM, OCP_FUNC_EMAC, 0);
	emacdata = def->additions;
	emacdata->phy_map = 0x00000001;	/* Skip 0x00 */
	emacdata->phy_mode = PHY_MODE_GMII;
	memcpy(emacdata->mac_addr, __res.bi_enetaddr, 6);
}

#define PCIX_READW(offset) \
	(readw((void *)((u32)pcix_reg_base+offset)))

#define PCIX_WRITEW(value, offset) \
	(writew(value, (void *)((u32)pcix_reg_base+offset)))

#define PCIX_WRITEL(value, offset) \
	(writel(value, (void *)((u32)pcix_reg_base+offset)))

/*
 * Inlined into 0xc02c7c40 dash31_setup_arch (0xc02c7e14..0xc02c7f30). Programs the
 * PCI-X bridge windows like luan_setup_pcix() of the upstream Luan board, for one
 * hose: POM0 maps PLB 0xd_8000_0000 to the hose's memory window, PIM0 maps 1 GB of
 * PCI space at 0 to PLB 0. Name INFERRED.
 */
static void __init
dash31_setup_pcix(struct pci_controller *hose)
{
	void *pcix_reg_base;

	pcix_reg_base = ioremap64(DASH31_PCIX0_REG_BASE, PCIX_REG_SIZE);

	/* Disable all windows */
	PCIX_WRITEL(0, PCIX0_POM0SA);
	PCIX_WRITEL(0, PCIX0_POM1SA);
	PCIX_WRITEL(0, PCIX0_POM2SA);
	PCIX_WRITEL(0, PCIX0_PIM0SA);
	PCIX_WRITEL(0, PCIX0_PIM0SAH);
	PCIX_WRITEL(0, PCIX0_PIM1SA);
	PCIX_WRITEL(0, PCIX0_PIM2SA);
	PCIX_WRITEL(0, PCIX0_PIM2SAH);

	/* PLB->PCI outbound memory window */
	PCIX_WRITEL(DASH31_PCIX_POM0LAH, PCIX0_POM0LAH);
	PCIX_WRITEL(hose->mem_space.start, PCIX0_POM0LAL);
	PCIX_WRITEL(0x00000000, PCIX0_POM0PCIAH);
	PCIX_WRITEL(hose->mem_space.start, PCIX0_POM0PCIAL);
	PCIX_WRITEL(~(hose->mem_space.end - hose->mem_space.start) | 1,
		    PCIX0_POM0SA);

	/* PCI->PLB inbound memory window at 0 */
	PCIX_WRITEL(0x00000000, PCIX0_PIM0LAH);
	PCIX_WRITEL(0x00000000, PCIX0_PIM0LAL);
	PCIX_WRITEL(DASH31_PCIX_PIM0SA, PCIX0_PIM0SA);
	PCIX_WRITEL(DASH31_PCIX_PIM0SAH, PCIX0_PIM0SAH);

	/* Enable PCIX0 memory and busmaster cycles (no I/O, unlike Luan) */
	PCIX_WRITEW(PCIX_READW(PCIX0_COMMAND) | PCI_COMMAND_MEMORY |
		    PCI_COMMAND_MASTER, PCIX0_COMMAND);

	iounmap(pcix_reg_base);

	eieio();
}

/*
 * Inlined into 0xc02c7c40 dash31_setup_arch (0xc02c7cd0..0xc02c7fc8). Name INFERRED
 * from yucca_setup_hoses. Differences from Yucca, all from the binary:
 *  - a PCI-X hose first, then the PCIe ports, numbered by one loop index;
 *  - PCIe port 0 (the card's link to the host PC, endpoint) is skipped; ports 1
 *    and 2 are brought up through the 4xx PCIe layer (ppc4xx_init_pcie_root_or_endport,
 *    ppc4xx_setup_pcie in arch/ppc/syslib, not the 2.6.23 ppc440spe_pcie.c API);
 *    there is no FPGA card-present/rootpoint sequence;
 *  - each hose gets 16 KB of I/O space and its own bus range, chained by
 *    first_busno/last_busno;
 *  - 10 s settle delay before each bus scan.
 */
static void __init
dash31_setup_hoses(void)
{
	struct pci_controller *hose;
	char name[20];
	int idx, port, busno = 0;

	for (idx = 0; idx <= 3; ++idx) {
		port = idx - 1;		/* -1: PCI-X */

		if (port >= 0) {
			if (port == 0)
				continue;	/* host link, endpoint */
			if (ppc4xx_init_pcie_root_or_endport(port)) {
				printk(KERN_ERR "PCIE%d: initialization failed\n", port);
				continue;
			}
		}

		hose = pcibios_alloc_controller();
		if (!hose)
			return;

		sprintf(name, "PCI%s%d host bridge", idx ? "E" : "X",
			port < 0 ? 0 : port);

		if (idx == 0) {
			hose->mem_space.start = DASH31_PCIX_LOWER_MEM;
			hose->mem_space.end   = DASH31_PCIX_UPPER_MEM;
			pci_init_resource(&hose->mem_resources[0],
					  DASH31_PCIX_LOWER_MEM,
					  DASH31_PCIX_UPPER_MEM,
					  IORESOURCE_MEM,
					  name);
			isa_io_base = (unsigned long)
				ioremap64(DASH31_PCIX0_IO_BASE, PCIX_IO_SIZE);
		} else {
			hose->mem_space.start = DASH31_PCIE_LOWER_MEM +
				port * DASH31_PCIE_MEM_SIZE;
			hose->mem_space.end   = hose->mem_space.start +
				DASH31_PCIE_MEM_SIZE - 1;
			pci_init_resource(&hose->mem_resources[0],
					  hose->mem_space.start,
					  hose->mem_space.end,
					  IORESOURCE_MEM,
					  name);
		}

		hose->io_base_virt = (void *)isa_io_base;
		hose->io_space.start = idx * DASH31_PCI_IO_SIZE;
		hose->io_space.end = hose->io_space.start + DASH31_PCI_IO_SIZE - 1;
		pci_init_resource(&hose->io_resource,
				  hose->io_space.start,
				  hose->io_space.end,
				  IORESOURCE_IO,
				  name);

		hose->first_busno = busno;
		hose->last_busno  = 0xff;
		hose_type[hose->index] = idx;

		if (idx == 0) {
			dash31_setup_pcix(hose);
			setup_indirect_pci(hose, DASH31_PCIX0_CFGA, DASH31_PCIX0_CFGD);
			hose->set_cfg_type = 1;
		} else if (ppc4xx_setup_pcie(hose, port)) {
			printk(KERN_WARNING "PCIE setup failed for hose no %d\n", port);
			continue;
		}

		mdelay(DASH31_PCI_SETTLE_MS);

		hose->last_busno = pciauto_bus_scan(hose, hose->first_busno);
		busno = hose->last_busno + 1;
	}

	ppc_md.pci_swizzle = common_swizzle;
	ppc_md.pci_map_irq = dash31_map_irq;
}

/*
 * Inlined into 0xc02c7c40 dash31_setup_arch (0xc02c7fe8..0xc02c80d4). Same as
 * yucca_early_serial_map.
 */
static void __init
dash31_early_serial_map(void)
{
	struct uart_port port;

	/* Setup ioremapped serial port access */
	memset(&port, 0, sizeof(port));
	port.membase = ioremap64(PPC440SPE_UART0_ADDR, 8);
	port.irq = UART0_INT;
	port.uartclk = clocks.uart0;
	port.regshift = 0;
	port.iotype = UPIO_MEM;
	port.flags = UPF_BOOT_AUTOCONF | UPF_SKIP_TEST;
	port.line = 0;

	if (early_serial_setup(&port) != 0) {
		printk("Early serial init of port 0 failed\n");
	}

	port.membase = ioremap64(PPC440SPE_UART1_ADDR, 8);
	port.irq = UART1_INT;
	port.uartclk = clocks.uart1;
	port.line = 1;

	if (early_serial_setup(&port) != 0) {
		printk("Early serial init of port 1 failed\n");
	}

	port.membase = ioremap64(PPC440SPE_UART2_ADDR, 8);
	port.irq = UART2_INT;
	port.uartclk = BASE_BAUD;
	port.line = 2;

	if (early_serial_setup(&port) != 0) {
		printk("Early serial init of port 2 failed\n");
	}
}

/* 0xc02c7c40 dash31_setup_arch */
static void __init
dash31_setup_arch(void)
{
	dash31_set_emacdata();

#if !defined(CONFIG_BDI_SWITCH)
	/*
	 * The Abatron BDI JTAG debugger does not tolerate others
	 * mucking with the debug registers.
	 * (The cards' kernel has CONFIG_BDI_SWITCH=y: no DBCR0 write in the binary.)
	 */
	mtspr(SPRN_DBCR0, (DBCR0_TDE | DBCR0_IDM));
#endif

	/* 440GX and 440SPe clocking is the same - rd */
	ibm440gx_get_clocks(&clocks, DASH31_SYSCLK, DASH31_SER_CLK);
	ocp_sys_info.opb_bus_freq = clocks.opb;

	/* init to some ~sane value until calibrate_delay() runs */
	loops_per_jiffy = 50000000/HZ;

	/* Setup PCI-X and PCIe host bridges */
	dash31_setup_hoses();

#ifdef CONFIG_BLK_DEV_INITRD
	if (initrd_start)
		ROOT_DEV = Root_RAM0;
	else
#endif
#ifdef CONFIG_ROOT_NFS
		ROOT_DEV = Root_NFS;
#else
		ROOT_DEV = Root_HDA1;
#endif

	dash31_early_serial_map();

	/* Identify the system */
	printk("AMCC PowerPC 440SPe Dash31 Platform\n");
}

/*
 * 0xc00130c4 dash31_restart: interrupts off, then DBCR0[RST] = system reset.
 * (Yucca uses the generic ibm44x_restart.)
 */
static void
dash31_restart(char *cmd)
{
	local_irq_disable();
	mtspr(SPRN_DBCR0, DBCR0_RST_SYSTEM);
}

/* 0xc02c7bdc dash31_init (ppc_md.init): enable the L2 cache, like ocotea/luan */
static void __init
dash31_init(void)
{
	ibm440gx_l2c_setup(&clocks);
}

/* 0xc02c7b64 platform_init */
void __init platform_init(unsigned long r3, unsigned long r4,
		unsigned long r5, unsigned long r6, unsigned long r7)
{
	ibm44x_platform_init(r3, r4, r5, r6, r7);

	ppc_md.setup_arch = dash31_setup_arch;
	ppc_md.init = dash31_init;
	ppc_md.show_cpuinfo = dash31_show_cpuinfo;
	ppc_md.find_end_of_memory = ibm440sp_find_end_of_memory;
	ppc_md.get_irq = NULL;		/* Set in ppc4xx_pic_init() */

	ppc_md.calibrate_decr = dash31_calibrate_decr;
	ppc_md.restart = dash31_restart;
#ifdef CONFIG_KGDB
	ppc_md.early_serial_map = dash31_early_serial_map;
#endif
}
