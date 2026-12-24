/*
 * dma.c - "DMA driver for TWC cirrus board" (twc_dma.ko)
 *
 * Reconstruction of lib/modules/2.6.37/twc_dma.ko from the i2Jr "Cirrus" card
 * (TI DM8148 / TI814x, Linux 2.6.37 PSP 04.01.00.07 + TWC changes).
 * The original object was built from a file named "dma.c" (STT_FILE symbol) and
 * linked as twc_dma.ko; this file keeps that name.
 *
 * The "@0x" markers are addresses in the IDA database of the original
 * (decomp_native/modules/twc_dma.*): .text starts at 0, IDA places .exit.text at 0x50C
 * and .init.text at 0x530 (in the ELF every section starts at 0).
 *
 * What it does: host->card frame transfer, card side. The host writes a 64-bit
 * PCIe bus address of its (8 MB aligned) common buffer; the driver points
 * PCIe outbound window 0 (card phys 0x20000000, 8 MB) at that host address and lets
 * one EDMA channel copy `size` bytes from the window into card DDR at
 * 0xA0440000 + offset. User space maps that DDR region through mmap().
 *
 * Defects of the original are kept and marked "DEFECT:".
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/ioport.h>
#include <linux/mm.h>
#include <linux/proc_fs.h>
#include <linux/completion.h>
#include <linux/time.h>
#include <linux/dma-mapping.h>
#include <asm/io.h>
#include <asm/uaccess.h>
#include <asm/div64.h>
#include <asm/cacheflush.h>
#include <asm/hardware/edma.h>

#include "twc_dma.h"

#define DRIVER_NAME		"twc_dma"

/* TI814x PCIe application registers (same names as arch/arm/mach-omap2/pcie-ti81xx.c) */
#define PCIE_REG_BASE		0x51000000	/* init_module+0x0F4 */
#define PCIE_REG_SIZE		0x01000000
#define CMD_STATUS		0x004		/* bit 1 = OB_XLAT_EN (outbound translation) */
#define OB_XLAT_EN_VAL		2
#define OB_SIZE			0x030		/* 3 -> 8 MB outbound windows */
#define OB_OFFSET_INDEX(n)	(0x200 + (8 * (n)))	/* bits 31..23 host addr, bit 0 enable */
#define OB_OFFSET_HI(n)		(0x204 + (8 * (n)))	/* host addr bits 63..32 */

#define PCIE_MEM_BASE		0x20000000	/* PCIe data space seen by the card */
#define PCIE_MEM_SIZE		0x10000000
#define TWC_DMA_MEM_BASE	0xA0000000	/* DDR reserved for TWC DMA buffers */
#define TWC_DMA_MEM_SIZE	0x10000000

static dev_t twc_dma_dev;			/* .bss+0x00 */
static struct cdev twc_dma_cdev;		/* .bss+0x04 */
static struct class *twc_dma_class;		/* .bss+0x40 */
static u32 reg_virt;				/* .bss+0x44 PCIe app registers */
static void __iomem *dma_virt;			/* .bss+0x48 outbound window; DEFECT: mapped, never used */
static int dma_chan;				/* .bss+0x4C */
static struct proc_dir_entry *proc_file;	/* .bss+0x50 */
static bool initialized;			/* .bss+0x54 */
static struct completion comp;			/* .bss+0x58 */
static bool dma_failure;			/* .bss+0x64 set by the callback, never read */
static u32 last_offset;				/* .bss+0x68 */
static struct timeval dma_start_time;		/* .bss+0x6C */
static u32 last_dest;				/* .bss+0x74 */
static u32 last_byte_count;			/* .bss+0x78 */
static unsigned int passes;			/* .bss+0x7C */
static u64 sum_time;				/* .bss+0x80 microseconds */
static u64 max_time;				/* .bss+0x88 */
static u64 min_time = 0xffffffff;		/* .data+0x00 = {0xFFFFFFFF, 0} */

/* @0x03A4 */
static void twc_dma_cb(unsigned lch, u16 ch_status, void *data)
{
	struct timeval now;
	u64 us;

	do_gettimeofday(&now);
	if (ch_status == DMA_COMPLETE) {
		dma_failure = 0;
	} else {
		dma_failure = 1;
		printk(KERN_ERR "twc_dma: DMA FAILURE\n");
	}
	complete(&comp);

	/* 0x404..0x484 (.text): ns difference, then do_div by the constant 1000 (inline
	 * reciprocal 0x83126E978D4FDF3B >> 9) */
	us = timeval_to_ns(&now) - timeval_to_ns(&dma_start_time);
	do_div(us, 1000);
	sum_time += us;
	passes++;
	if (us > max_time)
		max_time = us;
	if (us < min_time)
		min_time = us;
}

/* /proc/twc_dma; the dispatcher sends its first line to the host as "DMA info".
 * Values are printed as 32-bit (the u64 statistics are truncated). *eof is never set;
 * proc_file_read's "start == NULL" path still terminates. */
/* @0x0320 */
static int twc_proc_read(char *page, char **start, off_t off, int count,
			 int *eof, void *data)
{
	u64 ave;

	if (passes) {
		ave = sum_time;
		do_div(ave, passes);
		return snprintf(page, count, "passes=%u, min=%u, ave=%u, max=%u us\n",
				passes, (u32)min_time, (u32)ave, (u32)max_time);
	}
	return snprintf(page, count, "No DMA activity\n");
}

/* @0x0000 */
static int twc_dma_mmap(struct file *file, struct vm_area_struct *vma)
{
	printk(KERN_INFO "twc_dma: mmap\n");

	/* DEFECT: the requested length is not checked against TWC_DMA_BUF_SIZE, and the
	 * mapping keeps the default (cacheable) page protection; TWC_DMA_WAIT invalidates
	 * the cache over the transferred range instead. */
	vma->vm_flags |= VM_RESERVED;
	vma->vm_pgoff = TWC_DMA_BUF_PHYS >> PAGE_SHIFT;		/* 0xA0440 */
	if (remap_pfn_range(vma, vma->vm_start, vma->vm_pgoff,
			    vma->vm_end - vma->vm_start, vma->vm_page_prot)) {
		printk(KERN_ERR "twc_dma: remap_pfn_range failed\n");
		return -EAGAIN;
	}
	return 0;
}

/* @0x0078 */
static long twc_dma_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct twc_dma_xfer xfer;
	struct edmacc_param param;
	u32 src_lo, src_hi, src_offset;
	void __iomem *va;

	if (!initialized)
		return -1;

	switch (cmd) {
	case TWC_DMA_START_XFER:
		if (copy_from_user(&xfer, (void __user *)arg, sizeof(xfer)))
			return -EFAULT;

		src_lo = (u32)xfer.src;
		src_hi = (u32)(xfer.src >> 32);
		src_offset = src_lo & (TWC_DMA_WINDOW_SIZE - 1);
		if (src_lo & 0xf) {
			printk(KERN_ERR "twc_dma: src addr 0x%x not 16 byte aligned\n",
			       src_lo);
			return -1;
		}
		if (src_offset + xfer.size > TWC_DMA_WINDOW_SIZE) {
			printk(KERN_ERR "twc_dma: offset 0x%x + size 0x%x too big\n",
			       xfer.offset, xfer.size);
			return -1;
		}
		if (xfer.offset + xfer.size > TWC_DMA_BUF_SIZE) {
			printk(KERN_ERR "twc_dma: offset 0x%x + size 0x%x too big\n",
			       xfer.offset, xfer.size);
			return -1;
		}
		if (xfer.size % TWC_DMA_ACNT) {
			printk(KERN_ERR "twc_dma: size %u not %u aligned\n",
			       xfer.size, TWC_DMA_ACNT);
			return -1;
		}

		/* Outbound window 0 -> host address (8 MB granule), enable bit 0. */
		__raw_writel((src_lo >> 23 << 23) | 1, reg_virt + OB_OFFSET_INDEX(0));
		__raw_writel(src_hi, reg_virt + OB_OFFSET_HI(0));

		init_completion(&comp);
		dma_failure = 0;
		last_offset = xfer.offset;

		/* A-B synchronized: ACNT 16 KB, BCNT size/16 KB, CCNT 1, BIDX 16 KB both sides. */
		edma_set_src(dma_chan, PCIE_MEM_BASE + src_offset, INCR, W32BIT);
		edma_set_dest(dma_chan, TWC_DMA_BUF_PHYS + xfer.offset, INCR, W32BIT);
		edma_set_src_index(dma_chan, TWC_DMA_ACNT, 0);
		edma_set_dest_index(dma_chan, TWC_DMA_ACNT, 0);
		edma_set_transfer_params(dma_chan, TWC_DMA_ACNT, xfer.size / TWC_DMA_ACNT, 1,
					 xfer.size / TWC_DMA_ACNT, ABSYNC);
		edma_read_slot(dma_chan, &param);
		param.opt |= TCINTEN | EDMA_TCC(EDMA_CHAN_SLOT(dma_chan));
		edma_write_slot(dma_chan, &param);

		do_gettimeofday(&dma_start_time);
		last_offset = xfer.offset;
		last_dest = TWC_DMA_BUF_PHYS + xfer.offset;
		last_byte_count = xfer.size;
		if (edma_start(dma_chan)) {
			printk(KERN_ERR "twc_dma: DMA start failed\n");
			return -1;
		}
		return 0;

	case TWC_DMA_WAIT:
		/* DEFECT: the return value (-ERESTARTSYS on a signal) and dma_failure are
		 * ignored; the call always reports success once the ioremap works. */
		wait_for_completion_interruptible(&comp);
		va = ioremap(last_dest, last_byte_count);
		if (!va) {
			printk(KERN_ERR "twc_dma: failed to ioremap\n");
			return -1;
		}
		/* cpu_cache.dma_unmap_area (slot +0x20): invalidate the D-cache over the
		 * destination so the cacheable user mapping sees the DMA'd data */
		dmac_unmap_area(va, last_byte_count, DMA_FROM_DEVICE);
		iounmap(va);
		return 0;

	default:
		printk(KERN_ERR "twc_dma: invalid ioctl\n");
		return -1;
	}
}

/* .rodata+0x00, 100 bytes: owner, unlocked_ioctl (+0x20), mmap (+0x28). No open/release. */
static const struct file_operations twc_dma_fops = {
	.owner		= THIS_MODULE,
	.unlocked_ioctl	= twc_dma_ioctl,
	.mmap		= twc_dma_mmap,
};

/* (IDA address; .init.text+0)
 * DEFECT: no error path unwinds what was set up before it, and errors are -1. */
/* @0x0530 */
/* exported as init_module() (module_init alias), the name IDA and verify_elf use */
static int __init twc_dma_init(void)
{
	printk(KERN_INFO "%s driver init\n", DRIVER_NAME);

	if (alloc_chrdev_region(&twc_dma_dev, 0, 1, DRIVER_NAME)) {
		printk(KERN_ERR "twc_dma: could not allocate char driver\n");
		return -1;
	}
	cdev_init(&twc_dma_cdev, &twc_dma_fops);
	if (cdev_add(&twc_dma_cdev, twc_dma_dev, 1) < 0) {
		printk(KERN_ERR "twc_dma: cdev_add failed\n");
		return -1;
	}
	twc_dma_class = class_create(THIS_MODULE, DRIVER_NAME);
	if (twc_dma_class == NULL) {	/* DEFECT: class_create returns ERR_PTR, not NULL */
		printk(KERN_ERR "twc_dma: failed to create class\n");
		return -1;
	}
	device_create(twc_dma_class, NULL, twc_dma_dev, NULL, DRIVER_NAME);

	if (!request_mem_region(PCIE_MEM_BASE, PCIE_MEM_SIZE, "pcie-nonprefetch")) {
		printk(KERN_ERR "twc_dma:request-mem failed for pcie prefetch\n");
		return -1;
	}
	if (!request_mem_region(TWC_DMA_MEM_BASE, TWC_DMA_MEM_SIZE, "TWC DMA")) {
		printk(KERN_ERR "twc_dma:request-mem failed for dma buffers\n");
		return -1;
	}
	reg_virt = (u32)ioremap(PCIE_REG_BASE, PCIE_REG_SIZE);
	if (!reg_virt) {
		printk(KERN_ERR "twc_dma: register ioremap failed\n");
		return -1;
	}
	dma_virt = ioremap(PCIE_MEM_BASE, TWC_DMA_WINDOW_SIZE);
	if (!dma_virt) {
		printk(KERN_ERR "twc_dma: dma area ioremap failed\n");
		return -1;
	}
	printk(KERN_INFO "twc_dma: 0x%x mapped to 0x%x\n", PCIE_MEM_BASE, (u32)dma_virt);

	dma_chan = edma_alloc_channel(EDMA_CHANNEL_ANY, twc_dma_cb, NULL, EVENTQ_DEFAULT);
	if (dma_chan < 0) {
		printk(KERN_ERR "twc_dma: EDMA channel allocation failed\n");
		return -1;
	}
	printk(KERN_INFO "twc_dma: dma channel %d alloc\n", dma_chan);

	/* 8 MB outbound windows, outbound address translation on (init_module+0x174..0x194) */
	__raw_writel(3, reg_virt + OB_SIZE);
	__raw_writel(__raw_readl(reg_virt + CMD_STATUS) | OB_XLAT_EN_VAL,
		     reg_virt + CMD_STATUS);

	proc_file = create_proc_entry(DRIVER_NAME, 0444, NULL);
	if (proc_file == NULL) {
		printk(KERN_ERR "twc_dma: Could not init /proc/%s\n", DRIVER_NAME);
		return -1;
	}
	proc_file->read_proc = twc_proc_read;
	proc_file->uid = 0;
	proc_file->gid = 0;

	initialized = 1;
	printk(KERN_INFO "%s driver ready\n", DRIVER_NAME);
	return 0;
}

/* DEFECT: releases nothing (cdev, class/device, regions, mappings, EDMA channel and the
 * /proc entry all leak); after rmmod the /proc entry and the device node point at freed
 * module text. */
/* @0x050C */
/* exported as cleanup_module() (module_exit alias), the name IDA and verify_elf use */
static void __exit twc_dma_exit(void)
{
	printk(KERN_INFO "%s driver exit\n", DRIVER_NAME);
}

module_init(twc_dma_init);
module_exit(twc_dma_exit);

/* original lines 320..322: __mod_alias320, __mod_license321, __mod_description322 */
MODULE_ALIAS("twc_dma");
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("DMA driver for TWC cirrus board");
