/*
 * Mapping for the board flash of the Dash31 board (IntelliStar 2 HD cards):
 * 16 MB CFI NOR (AMD/Fujitsu command set) at 0xff000000, "TSII Flash".
 *
 * Reconstructed from the cards' kernel image (Linux 2.6.23-rc9-g4f85bb5e,
 * G:\i2cards\extracted\raw\decoder\kernel.gz, VA 0xC0000000 at offset 0):
 *   0xc02d335c init_dash31 (module_init, initcall table 0xc02d95f0)
 *   0xc02af404 map_info "TSII Flash" (.data), 0xc02af444 partition table
 *   0xc02e9878 the probed mtd_info pointer (.bss)
 * The exit routine is not in the image (built in, .exit.text discarded): INFERRED.
 * File name INFERRED from CONFIG_MTD_DASH31 and the upstream 4xx map drivers
 * (drivers/mtd/maps/ebony.c, ocotea.c, walnut.c).
 *
 * This program is free software; you can redistribute  it and/or modify it
 * under  the terms of  the GNU General  Public License as published by the
 * Free Software Foundation;  either version 2 of the  License, or (at your
 * option) any later version.
 */

#include <linux/module.h>
#include <linux/types.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/mtd/mtd.h>
#include <linux/mtd/map.h>
#include <linux/mtd/partitions.h>

#include <asm/io.h>
#include <asm/ibm44x.h>
#include <platforms/4xx/dash31.h>

static struct mtd_info *flash;

static struct map_info dash31_map = {
	.name =		"TSII Flash",
	.size =		DASH31_FLASH_SIZE,
	.bankwidth =	1,
};

/*
 * 0xc02af444. "Persistent Settings" overlaps the end of "Kernel and Root FS"
 * (0xa00000..0xc00000): that is how the table is in the binary.
 */
static struct mtd_partition dash31_partitions[] = {
	{
		.name =   "Kernel and Root FS",
		.offset = 0x00000000,
		.size =   0x00c00000,
	},
	{
		.name =   "Persistent Settings",
		.offset = 0x00a00000,
		.size =   0x00380000,
	},
	{
		.name =   "u-boot env",
		.offset = 0x00f80000,
		.size =   0x00040000,
	},
	{
		.name =   "u-boot",
		.offset = 0x00fc0000,
		.size =   0x00040000,
#ifndef CONFIG_MTD_DASH31_UBOOT_WRITEABLE
		/* INFERRED: the cards' kernel has the option set (mask_flags 0) */
		.mask_flags = MTD_WRITEABLE,
#endif
	}
};

/* 0xc02d335c init_dash31 (global symbol in the image) */
int __init init_dash31(void)
{
	dash31_map.phys = DASH31_FLASH_BASE;
	dash31_map.virt = ioremap(dash31_map.phys, dash31_map.size);

	if (!dash31_map.virt) {
		printk("Failed to ioremap flash\n");
		return -EIO;
	}

	simple_map_init(&dash31_map);

	/* TSTORM2 has the flash on an 8-bit bus, MISTRAL on a 16-bit bus
	 * (U-Boot PB0CR, docs/u-boot.md section 3.2) */
	flash = do_map_probe("cfi_probe", &dash31_map);
	if (!flash) {
		printk("map probe for 8bit flash failed. Trying 16 bit.\n");
		dash31_map.bankwidth = 2;
		simple_map_init(&dash31_map);
		flash = do_map_probe("cfi_probe", &dash31_map);
		if (!flash) {
			printk("map probe for flash failed.\n");
			iounmap(dash31_map.virt);
			return -ENXIO;
		}
	}

	flash->owner = THIS_MODULE;
	add_mtd_partitions(flash, dash31_partitions,
			   ARRAY_SIZE(dash31_partitions));
	return 0;
}

/* INFERRED: not in the image (built in) */
static void __exit cleanup_dash31(void)
{
	if (flash) {
		del_mtd_partitions(flash);
		map_destroy(flash);
	}

	if (dash31_map.virt) {
		iounmap(dash31_map.virt);
		dash31_map.virt = NULL;
	}
}

module_init(init_dash31);
module_exit(cleanup_dash31);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MTD map and partitions for the Dash31 (IntelliStar 2 HD) board flash");
