/*
 * PPC440SPe I/O descriptions
 *
 * Roland Dreier <rolandd@cisco.com>
 * Copyright (c) 2005 Cisco Systems.  All rights reserved.
 *
 * Matt Porter <mporter@kernel.crashing.org>
 * Copyright 2002-2005 MontaVista Software Inc.
 *
 * Eugene Surovegin <eugene.surovegin@zultys.com> or <ebs@ebshome.net>
 * Copyright (c) 2003, 2004 Zultys Technologies
 *
 * This program is free software; you can redistribute  it and/or modify it
 * under  the terms of  the GNU General  Public License as published by the
 * Free Software Foundation;  either version 2 of the  License, or (at your
 * option) any later version.
 *
 */
#include <linux/init.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/dmaengine.h>
#include <linux/dma-mapping.h>
#include <linux/slab.h>
#include <platforms/4xx/ppc440spe.h>
#include <asm/ocp.h>
#include <asm/ppc4xx_pic.h>
#include <asm/io.h>
#include <asm/ppc440spe_adma.h>

static struct ocp_func_emac_data ppc440spe_emac0_def = {
	.rgmii_idx	= -1,		/* No RGMII */
	.rgmii_mux	= -1,		/* No RGMII */
	.zmii_idx       = -1,           /* No ZMII */
	.zmii_mux       = -1,           /* No ZMII */
	.mal_idx        = 0,            /* MAL device index */
	.mal_rx_chan    = 0,            /* MAL rx channel number */
	.mal_tx_chan    = 0,            /* MAL tx channel number */
	.wol_irq        = 61,  		/* WOL interrupt number */
	.mdio_idx       = -1,           /* No shared MDIO */
	.tah_idx	= -1,		/* No TAH */
};
OCP_SYSFS_EMAC_DATA()

static struct ocp_func_mal_data ppc440spe_mal0_def = {
	.num_tx_chans   = 1,    	/* Number of TX channels */
	.num_rx_chans   = 1,    	/* Number of RX channels */
	.txeob_irq	= 38,		/* TX End Of Buffer IRQ  */
	.rxeob_irq	= 39,		/* RX End Of Buffer IRQ  */
	.txde_irq	= 34,		/* TX Descriptor Error IRQ */
	.rxde_irq	= 35,		/* RX Descriptor Error IRQ */
	.serr_irq	= 33,		/* MAL System Error IRQ    */
	.dcr_base	= DCRN_MAL_BASE /* MAL0_CFG DCR number */
};
OCP_SYSFS_MAL_DATA()

static struct ocp_func_iic_data ppc440spe_iic0_def = {
	.fast_mode	= 0,		/* Use standad mode (100Khz) */
};

static struct ocp_func_iic_data ppc440spe_iic1_def = {
	.fast_mode	= 0,		/* Use standad mode (100Khz) */
};
OCP_SYSFS_IIC_DATA()

struct ocp_def core_ocp[] = {
	{ .vendor	= OCP_VENDOR_IBM,
	  .function	= OCP_FUNC_16550,
	  .index	= 0,
	  .paddr	= PPC440SPE_UART0_ADDR,
	  .irq		= UART0_INT,
	  .pm		= IBM_CPM_UART0,
	},
	{ .vendor	= OCP_VENDOR_IBM,
	  .function	= OCP_FUNC_16550,
	  .index	= 1,
	  .paddr	= PPC440SPE_UART1_ADDR,
	  .irq		= UART1_INT,
	  .pm		= IBM_CPM_UART1,
	},
	{ .vendor	= OCP_VENDOR_IBM,
	  .function	= OCP_FUNC_16550,
	  .index	= 2,
	  .paddr	= PPC440SPE_UART2_ADDR,
	  .irq		= UART2_INT,
	  .pm		= IBM_CPM_UART2,
	},
	{ .vendor	= OCP_VENDOR_IBM,
	  .function	= OCP_FUNC_IIC,
	  .index	= 0,
	  .paddr	= 0x00000004f0000400ULL,
	  .irq		= 2,
	  .pm		= IBM_CPM_IIC0,
	  .additions	= &ppc440spe_iic0_def,
	  .show		= &ocp_show_iic_data
	},
	{ .vendor	= OCP_VENDOR_IBM,
	  .function	= OCP_FUNC_IIC,
	  .index	= 1,
	  .paddr	= 0x00000004f0000500ULL,
	  .irq		= 3,
	  .pm		= IBM_CPM_IIC1,
	  .additions	= &ppc440spe_iic1_def,
	  .show		= &ocp_show_iic_data
	},
	{ .vendor	= OCP_VENDOR_IBM,
	  .function	= OCP_FUNC_GPIO,
	  .index	= 0,
	  .paddr	= 0x00000004f0000700ULL,
	  .irq		= OCP_IRQ_NA,
	  .pm		= IBM_CPM_GPIO0,
	},
	{ .vendor	= OCP_VENDOR_IBM,
	  .function	= OCP_FUNC_MAL,
	  .paddr	= OCP_PADDR_NA,
	  .irq		= OCP_IRQ_NA,
	  .pm		= OCP_CPM_NA,
	  .additions	= &ppc440spe_mal0_def,
	  .show		= &ocp_show_mal_data,
	},
	{ .vendor	= OCP_VENDOR_IBM,
	  .function	= OCP_FUNC_EMAC,
	  .index	= 0,
	  .paddr	= 0x00000004f0000800ULL,
	  .irq		= 60,
	  .pm		= OCP_CPM_NA,
	  .additions	= &ppc440spe_emac0_def,
	  .show		= &ocp_show_emac_data,
	},
	{ .vendor	= OCP_VENDOR_INVALID
	}
};

/* Polarity and triggering settings for internal interrupt sources */
struct ppc4xx_uic_settings ppc4xx_core_uic_cfg[] __initdata = {
	/*
	 * Dash31 (cards' kernel, 0xc02d81cc .init.data): UIC0 and UIC1 have more
	 * external IRQs than in 2.6.23 (0 and 0x00007c30); their sense/polarity
	 * comes from ppc4xx_uic_ext_irq_cfg[] in dash31.c. INFERRED whether this
	 * change came with the DENX 440SPe code or from the 3D Crew.
	 */
	{ .polarity     = 0xffffffff,
	  .triggering   = 0x010f0004,
	  .ext_irq_mask = 0x00402000,   /* UIC0 IRQ 9, 18 */
	},
	{ .polarity     = 0xffffffff,
	  .triggering   = 0x001f8040,
	  .ext_irq_mask = 0x80007c30,   /* UIC1 IRQ 32, IRQ6 - IRQ7, IRQ8 - IRQ12 */
	},
	{ .polarity     = 0xffffffff,
	  .triggering   = 0x00000000,
	  .ext_irq_mask = 0x000000fc,   /* IRQ0 - IRQ5 */
	},
	{ .polarity     = 0xffffffff,
	  .triggering   = 0x00000000,
	  .ext_irq_mask = 0x00000000,
	},
};

/*
 * PPC440SPe DMA/XOR engines (RAID accelerator) as platform devices for the AMCC
 * ADMA driver (drivers/dma/ppc440spe-adma.c, CONFIG_AMCC_PPC440SPE_ADMA), and the
 * I2O/DMA/XOR hardware setup they need.
 *
 * Not in Linux 2.6.23: this is the DENX/AMCC 440SPe RAID support of the cards'
 * kernel tree, reconstructed from the binary (data at 0xc02a3068..0xc02a337c, code
 * 0xc02c81ac ppc440spe_register_raid_devices with ppc440spe_configure_raid_devices
 * inlined). The I2O "MFA fifo lists"/"FREECDB" messages and the PCIe reset check
 * have no counterpart in the AMCC code we know of; INFERRED to be the cards'
 * own additions (the card talks to the host through the I2O unit, see ts2_pcie.ko).
 * Register names are INFERRED (AMCC 440SPe manual naming), the offsets and values
 * are the binary's.
 */
static u64 ppc440spe_adma_dmamask = DMA_32BIT_MASK;

/* DMA0: register window (filled in below), CS FIFO and error interrupts */
static struct resource ppc440spe_dma_0_resources[] = {
	{
		.flags = IORESOURCE_MEM,
	},
	{
		.start = DMA0_CS_FIFO_NEED_SERVICE,
		.end = DMA0_CS_FIFO_NEED_SERVICE,
		.flags = IORESOURCE_IRQ,
	},
	{
		.start = DMA_ERROR,
		.end = DMA_ERROR,
		.flags = IORESOURCE_IRQ,
	},
};

/* XOR core: register window (filled in below) and interrupt */
static struct resource ppc440spe_xor_resources[] = {
	{
		.flags = IORESOURCE_MEM,
	},
	{
		.start = XOR_INTERRUPT,
		.end = XOR_INTERRUPT,
		.flags = IORESOURCE_IRQ,
	},
};

static struct ppc440spe_adma_platform_data ppc440spe_dma_0_data = {
	.hw_id = PPC440SPE_DMA0_ID,
	.pool_size = PAGE_SIZE << 2,
};

static struct ppc440spe_adma_platform_data ppc440spe_xor_data = {
	.hw_id = PPC440SPE_XOR_ID,
	.pool_size = PAGE_SIZE << 1,
};

static struct platform_device ppc440spe_dma_0_channel = {
	.name = "PPC440SP(E)-ADMA",
	.id = PPC440SPE_DMA0_ID,
	.num_resources = ARRAY_SIZE(ppc440spe_dma_0_resources),
	.resource = ppc440spe_dma_0_resources,
	.dev = {
		.dma_mask = &ppc440spe_adma_dmamask,
		.coherent_dma_mask = DMA_64BIT_MASK,
		.platform_data = (void *) &ppc440spe_dma_0_data,
	},
};

static struct platform_device ppc440spe_xor_channel = {
	.name = "PPC440SP(E)-ADMA",
	.id = PPC440SPE_XOR_ID,
	.num_resources = ARRAY_SIZE(ppc440spe_xor_resources),
	.resource = ppc440spe_xor_resources,
	.dev = {
		.dma_mask = &ppc440spe_adma_dmamask,
		.coherent_dma_mask = DMA_64BIT_MASK,
		.platform_data = (void *) &ppc440spe_xor_data,
	},
};

/*
 * 0xc02d81fc (.init.data): DMA0 and XOR only. DMA1 is configured below but not
 * registered.
 */
static struct platform_device *ppc440spe_devs[] __initdata = {
	&ppc440spe_dma_0_channel,
	&ppc440spe_xor_channel,
};

/* Inlined into 0xc02c81ac ppc440spe_register_raid_devices (name from its printk) */
static int __init ppc440spe_configure_raid_devices(void)
{
	void *fifo_buf;
	volatile void __iomem *i2o_reg, *dma_reg0, *dma_reg1, *xor_reg;

	/* host PCIe port (port 0) still in reset: leave the I2O unit alone */
	if (SDR_READ(PESDR0_RCSSET) & PESDRx_RCSSET_RSTGU) {
		printk(KERN_WARNING "PCIE in reset not initializing\n");
		return 0;
	}

	/*
	 * Map registers
	 */
	i2o_reg = ioremap(I2O_MMAP_BASE, I2O_MMAP_SIZE);
	if (!i2o_reg) {
		printk(KERN_ERR "I2O registers mapping failed.\n");
		return -ENOMEM;
	}

	dma_reg0 = ioremap(DMA0_MMAP_BASE, DMA_MMAP_SIZE);
	if (!dma_reg0) {
		printk(KERN_ERR "DMA0 registers mapping failed.\n");
		goto err1;
	}

	dma_reg1 = ioremap(DMA1_MMAP_BASE, DMA_MMAP_SIZE);
	if (!dma_reg1) {
		printk(KERN_ERR "DMA1 registers mapping failed.\n");
		goto err2;
	}

	xor_reg = ioremap(XOR_MMAP_BASE, XOR_MMAP_SIZE);
	if (!xor_reg) {
		printk(KERN_ERR "XOR registers mapping failed.\n");
		goto err3;
	}

	printk(KERN_WARNING "I2O MFA fifo lists enabled.\n");
	printk(KERN_WARNING "I2O FREECDB Pointer List enabled.\n");

	/*
	 * Memory for the DMA engines' command/status FIFOs and the I2O FIFOs.
	 * The binary takes the 32 KB general cache (malloc_sizes entry at
	 * 0xc02a72b4, cs_size 0x8000); INFERRED: the exact size requested.
	 */
	fifo_buf = kmalloc(DMA_FIFO_BUF_SIZE, GFP_KERNEL);
	printk(KERN_WARNING "I2O allocating for FREECDB and I2OFIFOs also.\n");
	if (!fifo_buf) {
		printk(KERN_ERR "DMA FIFO buffer allocating failed.\n");
		goto err4;
	}

	/* Reset XOR (plain stores in the binary, not out_be32) */
	*(volatile u32 *)(xor_reg + XOR_CRSR) = XOR_CRSR_XASR_BIT;
	*(volatile u32 *)(xor_reg + XOR_CRRR) = XOR_CRSR_64BA_BIT;

	/* Provide memory regions for the FIFOs */
	out_le32(i2o_reg + I2O_IFBAH, 0);
	out_le32(i2o_reg + I2O_IFBAL, (u32)__pa(fifo_buf));
	out_le32(i2o_reg + I2O_IFSIZ, I2O_IFSIZ_VALUE);

	/* Configure DMA engines */
	out_le32(dma_reg0 + DMA_CFG, DMA_CFG_VALUE);
	out_le32(dma_reg1 + DMA_CFG, DMA_CFG_VALUE);

	/* Set FIFO sizes / thresholds (INFERRED meaning) */
	out_le32(dma_reg0 + DMA_FSIZ, DMA_FSIZ_VALUE);
	out_le32(dma_reg1 + DMA_FSIZ, DMA_FSIZ_VALUE);

	/* Clear Status */
	out_le32(dma_reg0 + DMA_DSTS, ~0);
	out_le32(dma_reg1 + DMA_DSTS, ~0);

	/* I2O unit base (DCR 0x50 = 0x8, DCR 0x4f = 0x10a68000; meaning INFERRED) */
	mtdcr(DCRN_I2O0_IBAH, I2O0_IBAH_VALUE);
	mtdcr(DCRN_I2O0_IBAL, I2O0_IBAL_VALUE);

	/* Unmask 'CS FIFO Attention' interrupts */
	out_le32(i2o_reg + I2O_IOPIM,
		 in_le32(i2o_reg + I2O_IOPIM) & ~I2O_IOPIM_UNMASK);

	/* Enable XOR interrupts (plain store) */
	*(volatile u32 *)(xor_reg + XOR_IER) = XOR_IER_VALUE;

	iounmap(i2o_reg);

	/* The register windows are handed to the ADMA driver as virtual addresses */
	ppc440spe_dma_0_channel.resource[0].start = (resource_size_t)(u32)dma_reg0;
	ppc440spe_dma_0_channel.resource[0].end =
		ppc440spe_dma_0_channel.resource[0].start + DMA_MMAP_SIZE;
	dma_cap_set(DMA_MEMCPY, ppc440spe_dma_0_data.cap_mask);
	dma_cap_set(DMA_INTERRUPT, ppc440spe_dma_0_data.cap_mask);
	dma_cap_set(DMA_MEMSET, ppc440spe_dma_0_data.cap_mask);
	dma_cap_set(DMA_PQ_XOR, ppc440spe_dma_0_data.cap_mask);
	dma_cap_set(DMA_PQ_ZERO_SUM, ppc440spe_dma_0_data.cap_mask);

	ppc440spe_xor_channel.resource[0].start = (resource_size_t)(u32)xor_reg;
	ppc440spe_xor_channel.resource[0].end =
		ppc440spe_xor_channel.resource[0].start + XOR_MMAP_SIZE;
	dma_cap_set(DMA_XOR, ppc440spe_xor_data.cap_mask);
	dma_cap_set(DMA_PQ_XOR, ppc440spe_xor_data.cap_mask);
	dma_cap_set(DMA_INTERRUPT, ppc440spe_xor_data.cap_mask);

	printk(KERN_WARNING "440 config raid devs done\n");
	return 0;

err4:
	iounmap(xor_reg);
err3:
	iounmap(dma_reg1);
err2:
	iounmap(dma_reg0);
err1:
	iounmap(i2o_reg);
	return -ENOMEM;
}

/*
 * 0xc02c81ac ppc440spe_register_raid_devices, arch_initcall (initcall table
 * 0xc02d94a4, after dash31_setup_pdevs). The result of the configuration step is
 * ignored: the two devices are registered on every path.
 */
static int __init ppc440spe_register_raid_devices(void)
{
	printk(KERN_WARNING "Calling ppc440spe_configure_raid_devices\n");
	ppc440spe_configure_raid_devices();
	printk(KERN_WARNING "Calling platform_add_devices\n");
	platform_add_devices(ppc440spe_devs, ARRAY_SIZE(ppc440spe_devs));
	printk(KERN_WARNING "ppc440spe_register_raid_devices done\n");
	return 0;
}
arch_initcall(ppc440spe_register_raid_devices);
