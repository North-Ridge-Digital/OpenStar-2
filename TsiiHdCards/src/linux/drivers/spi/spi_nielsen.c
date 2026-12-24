/*
 * spi_nielsen: bit-banged SPI master on 440SPe GPIO0 pins, SPI bus 1 of the
 * Dash31 board (IntelliStar 2 HD cards). Carries an AT45 DataFlash
 * ("mtd_dataflash", chip select 0, arch/ppc/platforms/4xx/dash31.c).
 *
 * Reconstructed from the cards' kernel image (Linux 2.6.23-rc9-g4f85bb5e,
 * G:\i2cards\extracted\raw\decoder\kernel.gz, VA 0xC0000000 at offset 0):
 *   0xc016ea1c nielsen_spigpio_chipselect   0xc016f11c ..._txrx_mode0
 *   0xc016ea68 nielsen_spigpio_remove       0xc016ef70 ..._txrx_mode1
 *   0xc016eaac nielsen_spigpio_probe        0xc016edb4 ..._txrx_mode2
 *   0xc02d35e0 nielsen_spigpio_init         0xc016ec08 ..._txrx_mode3
 *   0xc02af8a4 platform_driver (.data), 0xc02e9884 driver instance pointer (.bss)
 * The same code as spi_thunderstorm.c on other GPIO pins and bus number 1, plus a
 * printk in the init routine. "Nielsen" names the cards' Nielsen FPGA subsystem
 * (nielsen_fpga, see docs/INVENTORY.md).
 * Derived from drivers/spi/spi_s3c24xx_gpio.c (Ben Dooks, Simtec): same function
 * set and bitbang use, with the S3C24xx GPIO calls replaced by direct accesses to
 * GPIO0_OR/GPIO0_IR. The source file name is INFERRED from CONFIG_SPI_NIELSEN.
 * The exit routine is not in the image (built in): INFERRED.
 *
 * Copyright (c) 2006 Ben Dooks
 * Copyright (c) 2006 Simtec Electronics
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/delay.h>
#include <linux/spinlock.h>
#include <linux/workqueue.h>
#include <linux/platform_device.h>

#include <linux/spi/spi.h>
#include <linux/spi/spi_bitbang.h>

#include <asm/io.h>
#include <asm/ibm44x.h>
#include <platforms/4xx/dash31.h>

/* GPIO0 registers (word index into the ioremapped block) */
#define GPIO0_OR	0	/* output */
#define GPIO0_IR	7	/* input, offset 0x1c */

/* GPIO0 pins of bus 0 (PowerPC bit numbering: GPIO n = 0x80000000 >> n) */
#define NI_SCK		0x00400000	/* GPIO9 */
#define NI_MOSI		0x00200000	/* GPIO10 */
#define NI_CS		0x00100000	/* GPIO11, active low (chipselect) */
#define NI_GPIO12	0x00080000	/* GPIO12, driven high by probe, see below */
#define NI_GPIO13	0x00040000	/* GPIO13, driven low by probe (use unknown) */
#define NI_GPIO14	0x00020000	/* GPIO14, driven low by probe (use unknown) */
#define NI_MISO		0x00010000	/* GPIO15, input */

struct nielsen_spigpio {
	struct spi_bitbang	 bitbang;	/* 0x00 */
	struct platform_device	*dev;		/* 0x40 */
	volatile u32		*regs;		/* 0x44: GPIO0 */
	/* INFERRED: spi_alloc_master() is asked for 0x78 bytes; 0x48..0x77 are never
	 * accessed by the driver */
	u32			 unused[12];
};

/* 0xc02e9884: the probed instance, used for spi_devices without controller_data */
static struct nielsen_spigpio *nielsen_sp;

static inline struct nielsen_spigpio *spidev_to_sg(struct spi_device *spi)
{
	if (spi->controller_data == NULL)
		spi->controller_data = nielsen_sp;
	return spi->controller_data;
}

static inline void setsck(struct spi_device *dev, int on)
{
	struct nielsen_spigpio *sg = spidev_to_sg(dev);

	if (on)
		sg->regs[GPIO0_OR] |= NI_SCK;
	else
		sg->regs[GPIO0_OR] &= ~NI_SCK;
}

static inline void setmosi(struct spi_device *dev, int on)
{
	struct nielsen_spigpio *sg = spidev_to_sg(dev);

	if (on)
		sg->regs[GPIO0_OR] |= NI_MOSI;
	else
		sg->regs[GPIO0_OR] &= ~NI_MOSI;
}

static inline u32 getmiso(struct spi_device *dev)
{
	struct nielsen_spigpio *sg = spidev_to_sg(dev);

	return (sg->regs[GPIO0_IR] & NI_MISO) ? 1 : 0;
}

#define spidelay(x) ndelay(x)

#define	EXPAND_BITBANG_TXRX
#include <linux/spi/spi_bitbang.h>


static u32 nielsen_spigpio_txrx_mode0(struct spi_device *spi,
					   unsigned nsecs, u32 word, u8 bits)
{
	return bitbang_txrx_be_cpha0(spi, nsecs, 0, word, bits);
}

static u32 nielsen_spigpio_txrx_mode1(struct spi_device *spi,
					   unsigned nsecs, u32 word, u8 bits)
{
	return bitbang_txrx_be_cpha1(spi, nsecs, 0, word, bits);
}

static u32 nielsen_spigpio_txrx_mode2(struct spi_device *spi,
					   unsigned nsecs, u32 word, u8 bits)
{
	return bitbang_txrx_be_cpha0(spi, nsecs, 1, word, bits);
}

static u32 nielsen_spigpio_txrx_mode3(struct spi_device *spi,
					   unsigned nsecs, u32 word, u8 bits)
{
	return bitbang_txrx_be_cpha1(spi, nsecs, 1, word, bits);
}

static void nielsen_spigpio_chipselect(struct spi_device *dev, int value)
{
	struct nielsen_spigpio *sg = spidev_to_sg(dev);

	if (value)
		sg->regs[GPIO0_OR] &= ~NI_CS;	/* BITBANG_CS_ACTIVE: low */
	else
		sg->regs[GPIO0_OR] |= NI_CS;
}

static int nielsen_spigpio_probe(struct platform_device *dev)
{
	struct spi_master	*master;
	struct nielsen_spigpio *sp;

	master = spi_alloc_master(&dev->dev, sizeof(struct nielsen_spigpio));
	if (master == NULL) {
		dev_err(&dev->dev, "failed to allocate spi master\n");
		return -ENOMEM;
	}

	master->bus_num = 1;
	master->num_chipselect = 1;

	sp = spi_master_get_devdata(master);
	nielsen_sp = sp;

	platform_set_drvdata(dev, sp);

	/* setup spi bitbang adaptor */
	sp->bitbang.master = spi_master_get(master);
	sp->bitbang.chipselect = nielsen_spigpio_chipselect;

	sp->bitbang.txrx_word[SPI_MODE_0] = nielsen_spigpio_txrx_mode0;
	sp->bitbang.txrx_word[SPI_MODE_1] = nielsen_spigpio_txrx_mode1;
	sp->bitbang.txrx_word[SPI_MODE_2] = nielsen_spigpio_txrx_mode2;
	sp->bitbang.txrx_word[SPI_MODE_3] = nielsen_spigpio_txrx_mode3;

	sp->regs = ioremap64(DASH31_GPIO0_BASE, DASH31_GPIO0_SIZE);
	sp->dev = dev;

	/* set state of spi pins: clock and data low, chip select high */
	sp->regs[GPIO0_OR] &= ~NI_SCK;
	sp->regs[GPIO0_OR] &= ~NI_MOSI;
	sp->regs[GPIO0_OR] &= ~NI_GPIO13;
	sp->regs[GPIO0_OR] &= ~NI_GPIO14;
	/* The binary deasserts GPIO12 here, one bit above the chip select that
	 * nielsen_spigpio_chipselect drives (GPIO11); spi_thunderstorm.c deasserts
	 * its own chip select at this point. Kept as in the binary. */
	sp->regs[GPIO0_OR] &= ~NI_GPIO12;
	sp->regs[GPIO0_OR] |= NI_GPIO12;

	/* the board's chips are registered by dash31.c (spi_register_board_info) */
	return spi_bitbang_start(&sp->bitbang);
}

static int nielsen_spigpio_remove(struct platform_device *dev)
{
	struct nielsen_spigpio *sp = platform_get_drvdata(dev);

	spi_bitbang_stop(&sp->bitbang);
	spi_master_put(sp->bitbang.master);

	return 0;
}

static struct platform_driver nielsen_spigpio_drv = {
	.probe		= nielsen_spigpio_probe,
	.remove		= nielsen_spigpio_remove,
	.driver		= {
		.name	= "spi_nielsen",
		.bus	= &platform_bus_type,
		.owner	= THIS_MODULE,
	},
};

static int __init nielsen_spigpio_init(void)
{
	printk(KERN_INFO "Nielsen spi init\n");
	return platform_driver_register(&nielsen_spigpio_drv);
}

static void __exit nielsen_spigpio_exit(void)
{
	platform_driver_unregister(&nielsen_spigpio_drv);
}

module_init(nielsen_spigpio_init);
module_exit(nielsen_spigpio_exit);

MODULE_DESCRIPTION("Dash31 GPIO SPI master (bus 1, Nielsen)");
MODULE_LICENSE("GPL");
