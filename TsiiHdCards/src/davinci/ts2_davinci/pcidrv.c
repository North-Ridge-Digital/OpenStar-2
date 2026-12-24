/*
 * pcidrv.c - ts2_davinci.ko, DM6467 (ARM side) PCI window mapper for the TSTORM2/MISTRAL cards.
 *
 * Reconstructed from G:/i2cards/.../dsp.ramdisk.uImage:/twc/ts2_davinci.ko (5308 B, identical on the
 * decoder and encoder ramdisks; sha256 0ccbfb78ce984e1a...).  The object carries a .symtab
 * (file symbol "pcidrv.c", all function/data names below are original) but no DWARF.
 * Built with MontaVista GCC 3.4.3 (25.0.104.0600975) against
 * 2.6.10_mvl401-davinci_evm-PSP_01_30_00_082 (vermagic), license GPL.
 *
 * The file name and the "PCIDRV - ..." messages come from TI's DM646x PSP PCI-boot sample
 * driver; the mmap/ioctl entry points carry the twc_ prefix and are TWC's (INFERRED split).
 *
 * What it does: the DM6467 PCI master (outbound) window is the 32 MiB at 0x30000000, split into
 * four 8 MiB pages whose PCI base addresses are programmed by the host (the PPC tsii.x /
 * ts2_davinci host driver).  Index N of /dev/twc_pci (mmap offset N pages, N = 0..3) maps page N
 * uncached into user space, giving TWCDecode / the TWC GPP framework (TWCPci.c) direct access
 * to host memory.  The single ioctl drives a DM646x GPIO pin.
 *
 * Section layout of the original: .text = twc_pci_ioctl @0x000, twc_pci_mmap @0x098;
 * .init.text = dm646x_pci_init @0x000; .exit.text = dm646x_pci_cleanup @0x000.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/mm.h>
#include <asm/io.h>
#include <asm/uaccess.h>
#include <asm/arch/gpio.h>

MODULE_LICENSE("GPL");                          /* __mod_license230: decl line 230 of the original */

#define DM646X_PCI_WIN_BASE     0x30000000      /* DM646x PCI master window (SPRUEP8 "PCI master window") */
#define DM646X_PCI_WIN_SIZE     0x00800000      /* 8 MiB per window page */
#define DM646X_PCI_WIN_COUNT    4               /* 4 pages = 32 MiB */

/* ioctl 0x40085002 = _IOW('P', 2, 8 bytes): set a GPIO output.  Name INFERRED. */
struct twc_gpio_req {
	unsigned gpio;
	int value;
};
#define TWC_PCI_IOC_SET_GPIO    _IOW('P', 2, struct twc_gpio_req)

static dev_t dm646x_dev_id;                     /* .bss+0x60 */
static struct cdev dm646x_pci_cdev;             /* .bss+0x14 (76 bytes) */
static int dm646x_pci_major;                    /* .bss+0x10 */
void *virt_addrs[DM646X_PCI_WIN_COUNT];         /* .bss+0x00, global */

int twc_pci_ioctl(struct inode *inode, struct file *filp, unsigned int cmd, unsigned long arg);
int twc_pci_mmap(struct file *filp, struct vm_area_struct *vma);

static struct file_operations dm646x_pci_fops = {   /* .data+0x00 (108 bytes) */
	.owner = THIS_MODULE,
	.ioctl = twc_pci_ioctl,                 /* +0x20 */
	.mmap  = twc_pci_mmap,                  /* +0x2c */
};

/* .text 0x000..0x098 */
int twc_pci_ioctl(struct inode *inode, struct file *filp, unsigned int cmd, unsigned long arg)
{
	struct twc_gpio_req req;

	if (cmd != TWC_PCI_IOC_SET_GPIO)
		return -1;
	if (copy_from_user(&req, (void __user *)arg, sizeof(req)))
		return -EFAULT;
	gpio_direction_output(req.gpio, req.value);
	return 0;   /* the original returns copy_from_user()'s 0, not gpio_direction_output()'s result */
}

/* .text 0x098..0x164 */
int twc_pci_mmap(struct file *filp, struct vm_area_struct *vma)
{
	unsigned int index = vma->vm_pgoff;    /* the mmap offset in pages selects the window */
	unsigned long phys = DM646X_PCI_WIN_BASE + (index << 23);
	int ret;

	if (index > DM646X_PCI_WIN_COUNT - 1) {
		printk(KERN_ERR "Invalid memory index %u\n", index);
		return -EFAULT;
	}
	printk(KERN_NOTICE "Mapping PCI index %u\n", index);

	vma->vm_flags |= VM_IO | VM_RESERVED;
	vma->vm_page_prot = pgprot_noncached(vma->vm_page_prot);
	ret = remap_pfn_range(vma, vma->vm_start, phys >> PAGE_SHIFT,
			      vma->vm_end - vma->vm_start, vma->vm_page_prot);
	if (ret) {
		printk(KERN_ERR "io_remap_page_range FAILED\n");
		return -EAGAIN;
	}
	printk(KERN_NOTICE "At kernel level first u32 reads 0x%x\n", *(u32 *)virt_addrs[index]);
	return ret;
}

/* .init.text 0x000..0x128 */
int __init dm646x_pci_init(void)
{
	int i, ret;

	memset(virt_addrs, 0, sizeof(virt_addrs));
	for (i = 0; i < DM646X_PCI_WIN_COUNT; i++)
		virt_addrs[i] = ioremap_nocache(DM646X_PCI_WIN_BASE + i * DM646X_PCI_WIN_SIZE,
						DM646X_PCI_WIN_SIZE);   /* __ioremap(.., 0, 1) */

	ret = alloc_chrdev_region(&dm646x_dev_id, 0, DM646X_PCI_WIN_COUNT, "twc_pci");
	if (ret) {
		printk(KERN_ALERT "PCIDRV - Could not allocate the character driver\n");
		return -1;
	}
	dm646x_pci_major = MAJOR(dm646x_dev_id);
	cdev_init(&dm646x_pci_cdev, &dm646x_pci_fops);
	dm646x_pci_cdev.owner = THIS_MODULE;
	dm646x_pci_cdev.ops = &dm646x_pci_fops;
	ret = cdev_add(&dm646x_pci_cdev, dm646x_dev_id, DM646X_PCI_WIN_COUNT);
	if (ret) {
		printk(KERN_ALERT "PCIDRV - Failed creation of node for PCI boot\n");
		unregister_chrdev_region(dm646x_dev_id, DM646X_PCI_WIN_COUNT);
		return -1;
	}
	printk(KERN_ALERT "%s: Major number %d assigned\n", "PCI Mapping", dm646x_pci_major);
	return 0;
}

/* .exit.text 0x000..0x054 */
void __exit dm646x_pci_cleanup(void)
{
	int i;

	cdev_del(&dm646x_pci_cdev);
	unregister_chrdev_region(dm646x_dev_id, DM646X_PCI_WIN_COUNT);
	for (i = 0; i < DM646X_PCI_WIN_COUNT; i++)
		iounmap(virt_addrs[i]);
}

module_init(dm646x_pci_init);
module_exit(dm646x_pci_cleanup);
