/*
 * pcidrv.c - DM646x PCI boot driver, PPC side (ts2_davinci.ko).
 *
 * Reconstructed from ts2_davinci.ko 6.14.0 (built by gcc 4.2.2 for Linux 2.6.23-rc9,
 * arch/ppc, 440SPe; source /home/todd/sv/he/branches/6.14.0/I2HD/ppc/modules/davinci/
 * pcidrv.c). Every function names its offset in the original object (.text, .init.text or
 * .exit.text); names, prototypes, locals and their lines come from the DWARF ("line N" =
 * decl line in the original file). Where the code is guessed rather than read, it says
 * INFERRED.
 *
 * This is TI's DM646x PCI boot sample driver ("DM646x PCI Boot") adapted by TWC for up to
 * six DM6467 DaVinci HD SoCs that sit on the 440SPe's PCI bus in PCI boot mode
 * (vendor 0x104C device 0xB002). It
 *   - finds the DM6467s and maps their BARs: 0 TCM RAM, 1 EMIF registers, 2 chip MMRs
 *     (EDMA3 CC at +0, PCI controller at +0x1A000, system module at +0x40000), 3 L2 RAM
 *     (recorded only), 4 DDR2-A (moved to DM6467 0x82000000), 5 DDR2-B (0x82800000);
 *   - programs every board's PCI outbound windows (PCIADDSUB[i]) with the DDR2-B BAR
 *     address of board i, so each DM6467 can master into every other board's DDR2-B;
 *   - registers char device "dm646xpci" (6 minors, dynamic major; minor = board) with
 *     ioctl and mmap only. User space (saBootApp, davUtil, TWCDM6467Server) opens
 *     /dev/dm646xpci-N, mmaps BAR regions (page offset = BAR number), loads the UBL into
 *     TCM, starts it (DM646X_PCI_RUN_TCM_IMG), loads the ARM image through DDR2 and
 *     raises the host->DM6467 interrupt.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/pci.h>
#include <linux/ioport.h>
#include <linux/interrupt.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/mm.h>
#include <asm/io.h>
#include <asm/uaccess.h>
#include <asm/byteorder.h>

#include "pcidrv.h"

#define DM646X_MAX_DEVICES      6               /* minors, info[] entries */
#define DM646X_DRV_NAME         "dm646xpci"
#define DM646X_REGION_NAME      "DV-HD"

/* DM6467 addresses BAR4/BAR5 are moved to at init (dm646x_pci_init+0x334/+0x34c) */
#define DM646X_DDR2A_WINDOW     0x82000000
#define DM646X_DDR2B_WINDOW     0x82800000

/* layout of BAR4 (DDR2-A) as mapped by dm646x_pci_read_BAR */
#define DM646X_DDR2A_MAP_LEN    0x80000         /* ddr2a_virt: first 512 KB */
#define DM646X_COMM_OFFSET      0x80000         /* comm_virt: "Comm/Script area" */
#define DM646X_COMM_LEN         0x80000
#define DM646X_LINUX_OFFSET     0x100000        /* linux_virt: rest of the BAR */

/* DM6467 PCI master window: PCIADDSUB[n] maps DM6467 0x30000000 + n * 8 MB */
#define DM646X_PCI_MASTER_BASE  0x30000000
#define DM646X_PCI_PAGE_SIZE    0x800000
#define DM646X_PCI_PAGE_MASK    0x7FFFFF

/* EDMA chunk: ACNT 0x7000 bytes per AB-synchronised transfer */
#define DM646X_EDMA_ACNT        0x7000

enum E_PCI_BAR                                                          /* line 75 */
{
    E_PCI_BAR_TCM_RAM = 0,
    E_PCI_BAR_EMIF_REGS = 1,
    E_PCI_BAR_CHIP_MMR = 2,
    E_PCI_BAR_L2_RAM = 3,
    E_PCI_BAR_DDR2_A = 4,
    E_PCI_BAR_DDR2_B = 5,
    E_PCI_BAR_MAX = 6,
};

/* dev_id of the free_irq calls in dm646x_pci_cleanup; nothing ever requests the IRQ */
Uint32 shrd_intr_var;                                                   /* line 115 */

typedef struct                                                          /* line 139 */
{
    struct pci_dev *dm646x_pci_dev;
    Uint32 tcm_base;
    Uint32 tcm_len;
    Uint32 emif_reg_base;
    Uint32 emif_reg_len;
    Uint32 reg_base;
    Uint32 reg_len;
    Uint32 l2_ram_base;
    Uint32 l2_ram_len;
    Uint32 ddr2a_base;
    Uint32 ddr2a_len;
    Uint32 ddr2b_base;
    Uint32 ddr2b_len;
    Uint32 *tcm_virt;
    Uint32 *emif_virt;
    Uint32 *reg_virt;
    Uint32 *ddr2a_virt;
    Uint32 *ddr2b_virt;
    Uint32 *comm_virt;
    Uint32 *linux_virt;
} dm646x_info;

static dm646x_info info[DM646X_MAX_DEVICES];                            /* line 141 */

static int dm646x_pci_major;                                            /* line 143 */
static struct cdev dm646x_pci_cdev;                                     /* line 144 */
static struct class *dm646x_pci_class;                                  /* line 146 */
static dev_t dm646x_dev_id;                                             /* line 147 */

ssize_t dm646x_pci_ioctl(struct inode *inode, struct file *filp, unsigned int cmd,
                         unsigned long arg);
int dm646x_pci_mmap(struct file *filp, struct vm_area_struct *vma);
void dm646x_pci_cleanup(void);

static struct file_operations dm646x_pci_fops =                         /* line 153 */
{
    .owner = THIS_MODULE,
    .ioctl = (void *)dm646x_pci_ioctl,  /* declared ssize_t in the original */
    .mmap  = dm646x_pci_mmap,
};

#define PCI_REGS(minor) \
    ((volatile DM6467PCI_pciRegs *)((Uint8 *)info[minor].reg_virt + DM646X_PCI_REGS_OFFSET))
#define EDMA_REGS(minor) \
    ((volatile DM6467PCI_edmaRegs *)((Uint8 *)info[minor].reg_virt + DM646X_EDMA_CC_OFFSET))
#define DEV_REGS(minor) \
    ((volatile DM6467PCI_devRegs *)((Uint8 *)info[minor].reg_virt + DM646X_SYS_REGS_OFFSET))

/* line 172, inlined into dm646x_pci_ioctl (.text+0x5f0). The writes are not swapped,
 * so "|= 1" sets LE bit 24 of PCIBINTSET/PCISTATSET/PCIBINTCLR (as in the binary). */
inline static void dm646x_pci_generate_interrupt(int minor)
{
    volatile DM6467PCI_pciRegs *pci_regs = PCI_REGS(minor);           /* line 173 */

    printk(KERN_ALERT "Set the interrupt\n");
    pci_regs->PCIBINTSET |= 1;
    pci_regs->PCISTATSET |= 1;
    pci_regs->PCIBINTCLR |= 1;
    printk(KERN_ALERT "Host to DM646x interrupt triggered\n");
}

/* line 238, inlined into dm646x_pci_cleanup (.exit.text+0x130) */
inline static void dm646x_pci_disable_interrupt(int minor)
{
    volatile DM6467PCI_pciRegs *pci_regs = PCI_REGS(minor);           /* line 239 */

    pci_regs->PCIHINTCLR |= 1;
}

/* line 290, inlined into dm646x_pci_init (.init.text+0xf4). pci_get_device(from) drops
 * the reference of "from", so the devices kept in info[] are not referenced any more when
 * dm646x_pci_cleanup puts them (original behaviour). */
inline static int dm646x_pci_find_devices(void)
{
    struct pci_dev *new_dev = NULL;                                     /* line 291 */
    int i;                                                              /* line 292 */

    for (i = 0; i < DM646X_MAX_DEVICES; i++)
    {
        new_dev = pci_get_device(DM646X_PCI_VENDOR_ID, DM646X_PCI_DEVICE_ID, new_dev);
        info[i].dm646x_pci_dev = new_dev;
        if (new_dev == NULL)
        {
            printk(KERN_ERR "646X PCI dev %i not found\n", i);
            if (i < 2)
                return -1;
            break;
        }
    }
    return 0;
}

/* line 316, .text+0x0: point BAR <bar_number> of board <minor> at DM6467 address
 * <new_window> (PCIBARnTRL). noinline: out of line in the original (called from
 * dm646x_pci_init twice and dm646x_pci_ioctl), gcc 14 would inline it. */
static noinline int dm646x_pci_remap_BAR(int minor, Uint32 bar_number, Uint32 new_window)
{
    volatile DM6467PCI_pciRegs *pci_regs = PCI_REGS(minor);           /* line 317 */

    switch (bar_number)
    {
    case 0:
        pci_regs->PCIBAR0TRL = cpu_to_le32(new_window);                 /* line 328 */
        break;
    case 1:
        pci_regs->PCIBAR1TRL = cpu_to_le32(new_window);                 /* line 337 */
        break;
    case 2:
        pci_regs->PCIBAR2TRL = cpu_to_le32(new_window);                 /* line 346 */
        break;
    case 3:
        pci_regs->PCIBAR3TRL = cpu_to_le32(new_window);                 /* line 355 */
        break;
    case 4:
        pci_regs->PCIBAR4TRL = cpu_to_le32(new_window);                 /* line 364 */
        break;
    case 5:
        pci_regs->PCIBAR5TRL = cpu_to_le32(new_window);                 /* line 373 */
        break;
    default:
        printk(KERN_ALERT "Invalid BAR number\n");
        return -1;
    }
    return 0;
}

/* line 389, inlined into dm646x_pci_init (.init.text+0x524): outbound window <index> of
 * board <minor> -> PCI address <pci_addr> */
inline static int dm646x_pci_set_outbound(unsigned int minor, unsigned int index, Uint32 pci_addr)
{
    volatile DM6467PCI_pciRegs *pci_regs;                               /* line 390 */

    if (info[minor].reg_virt == NULL)
        return -1;
    printk(KERN_NOTICE "Settings board %u index %u outbound to 0x%x\n", minor, index, pci_addr);
    pci_regs = PCI_REGS(minor);
    pci_regs->PCIADDSUB[index] = cpu_to_le32(pci_addr);
    return 0;
}

/* request_mem_region or request_region, depending on the BAR type */
#define DM646X_REQUEST(start, len, flags) \
    do { \
        if ((flags) & IORESOURCE_MEM) \
            request_mem_region((start), (len), DM646X_REGION_NAME); \
        else \
            request_region((start), (len), DM646X_REGION_NAME); \
    } while (0)

/* line 417, inlined into dm646x_pci_init (.init.text+0x17c..0x4bc) */
inline static int dm646x_pci_read_BAR(void)
{
    int dev_num;                                                        /* line 418 */

    for (dev_num = 0; dev_num < DM646X_MAX_DEVICES; dev_num++)
    {
        Uint32 bar_start[E_PCI_BAR_MAX];                                /* line 421 */
        Uint32 bar_len[E_PCI_BAR_MAX];                                  /* line 422 */
        Uint32 bar_flags[E_PCI_BAR_MAX];                                /* line 423 */
        int bar_num;                                                    /* line 424 */

        if (info[dev_num].dm646x_pci_dev == NULL)
            break;

        printk(KERN_ALERT "PCIDRV %i - BAR Configuration - \n"
               "\t   Start\t|\tLength\t|\tFlags\n", dev_num);
        for (bar_num = 0; bar_num < E_PCI_BAR_DDR2_A; bar_num++)
        {
            bar_start[bar_num] = pci_resource_start(info[dev_num].dm646x_pci_dev, bar_num);
            bar_len[bar_num] = pci_resource_len(info[dev_num].dm646x_pci_dev, bar_num);
            bar_flags[bar_num] = pci_resource_flags(info[dev_num].dm646x_pci_dev, bar_num);
            printk(KERN_ALERT "\t0x%08x\t|\t%d\t|\t0x%08x\n",
                   bar_start[bar_num], bar_len[bar_num], bar_flags[bar_num]);
        }

        /* BAR3: L2 RAM, recorded only */
        info[dev_num].l2_ram_base = bar_start[E_PCI_BAR_L2_RAM];
        info[dev_num].l2_ram_len = bar_len[E_PCI_BAR_L2_RAM];

        /* BAR0: TCM RAM */
        info[dev_num].tcm_base = bar_start[E_PCI_BAR_TCM_RAM];
        DM646X_REQUEST(info[dev_num].tcm_base, bar_len[E_PCI_BAR_TCM_RAM],
                       bar_flags[E_PCI_BAR_TCM_RAM]);
        if (info[dev_num].tcm_base != 0)
        {
            info[dev_num].tcm_virt = ioremap(bar_start[E_PCI_BAR_TCM_RAM],
                                             bar_len[E_PCI_BAR_TCM_RAM]);
            if (info[dev_num].tcm_virt == NULL)
            {
                printk(KERN_ALERT "Error: TCM RAM could not be remapped\n");
                dm646x_pci_cleanup();
                return -1;
            }
        }
        info[dev_num].tcm_len = bar_len[E_PCI_BAR_TCM_RAM];

        /* BAR1: EMIF registers */
        info[dev_num].emif_reg_base = bar_start[E_PCI_BAR_EMIF_REGS];
        DM646X_REQUEST(info[dev_num].emif_reg_base, bar_len[E_PCI_BAR_EMIF_REGS],
                       bar_flags[E_PCI_BAR_EMIF_REGS]);
        if (info[dev_num].emif_reg_base != 0)
        {
            info[dev_num].emif_virt = ioremap(bar_start[E_PCI_BAR_EMIF_REGS],
                                              bar_len[E_PCI_BAR_EMIF_REGS]);
            if (info[dev_num].emif_virt == NULL)
            {
                printk(KERN_ALERT "Error: DDR2 Memory could not be remapped\n");
                dm646x_pci_cleanup();
                return -1;
            }
        }
        info[dev_num].emif_reg_len = bar_len[E_PCI_BAR_EMIF_REGS];

        /* BAR2: chip MMRs (EDMA, PCI, system module) */
        info[dev_num].reg_base = bar_start[E_PCI_BAR_CHIP_MMR];
        DM646X_REQUEST(info[dev_num].reg_base, bar_len[E_PCI_BAR_CHIP_MMR],
                       bar_flags[E_PCI_BAR_CHIP_MMR]);
        if (info[dev_num].reg_base != 0)
        {
            info[dev_num].reg_virt = ioremap(bar_start[E_PCI_BAR_CHIP_MMR],
                                             bar_len[E_PCI_BAR_CHIP_MMR]);
            if (info[dev_num].reg_virt == NULL)
            {
                printk(KERN_ALERT "Error: MMR registers not remapped\n");
                dm646x_pci_cleanup();
                return -1;
            }
        }
        info[dev_num].reg_len = bar_len[E_PCI_BAR_CHIP_MMR];

        /* move BAR4/BAR5 onto the DM6467's DDR2 before reading their resources */
        if (dm646x_pci_remap_BAR(dev_num, E_PCI_BAR_DDR2_A, DM646X_DDR2A_WINDOW) != 0)
        {
            printk("Error: Remapping of BAR4 for DDR2-A failed\n");
            dm646x_pci_cleanup();
            return -1;
        }
        /* the message says BAR4 for the BAR5 remap (original string) */
        if (dm646x_pci_remap_BAR(dev_num, E_PCI_BAR_DDR2_B, DM646X_DDR2B_WINDOW) != 0)
        {
            printk("Error: Remapping of BAR4 for DDR2-B failed\n");
            dm646x_pci_cleanup();
            return -1;
        }

        for (bar_num = E_PCI_BAR_DDR2_A; bar_num < E_PCI_BAR_MAX; bar_num++)
        {
            bar_start[bar_num] = pci_resource_start(info[dev_num].dm646x_pci_dev, bar_num);
            bar_len[bar_num] = pci_resource_len(info[dev_num].dm646x_pci_dev, bar_num);
            bar_flags[bar_num] = pci_resource_flags(info[dev_num].dm646x_pci_dev, bar_num);
            printk(KERN_ALERT "\t0x%08x\t|\t%d\t|\t0x%08x\n",
                   bar_start[bar_num], bar_len[bar_num], bar_flags[bar_num]);
        }

        /* BAR4: DDR2-A = 512 KB at ddr2a_virt, 512 KB comm/script area, rest "Linux" */
        info[dev_num].ddr2a_base = bar_start[E_PCI_BAR_DDR2_A];
        DM646X_REQUEST(info[dev_num].ddr2a_base, bar_len[E_PCI_BAR_DDR2_A],
                       bar_flags[E_PCI_BAR_DDR2_A]);
        if (info[dev_num].ddr2a_base != 0)
        {
            info[dev_num].ddr2a_virt = ioremap(bar_start[E_PCI_BAR_DDR2_A], DM646X_DDR2A_MAP_LEN);
            if (info[dev_num].ddr2a_virt == NULL)
            {
                printk(KERN_ALERT "Error: DDR2 memory could not be remapped\n");
                dm646x_pci_cleanup();
                return -1;
            }
        }
        info[dev_num].comm_virt = ioremap(bar_start[E_PCI_BAR_DDR2_A] + DM646X_COMM_OFFSET,
                                          DM646X_COMM_LEN);
        if (info[dev_num].comm_virt == NULL)
        {
            printk(KERN_ALERT "Error: Comm/Script area failed to remap\n");
            dm646x_pci_cleanup();
            return -1;
        }
        info[dev_num].linux_virt = ioremap(bar_start[E_PCI_BAR_DDR2_A] + DM646X_LINUX_OFFSET,
                                           bar_len[E_PCI_BAR_DDR2_A] - DM646X_LINUX_OFFSET);
        if (info[dev_num].linux_virt == NULL)
        {
            printk(KERN_ALERT "Error: Linux memory could not be remapped\n");
            dm646x_pci_cleanup();
            return -1;
        }
        info[dev_num].ddr2a_len = bar_len[E_PCI_BAR_DDR2_A];

        /* BAR5: DDR2-B, the last 512 KB are not mapped */
        info[dev_num].ddr2b_base = bar_start[E_PCI_BAR_DDR2_B];
        DM646X_REQUEST(info[dev_num].ddr2b_base, bar_len[E_PCI_BAR_DDR2_B],
                       bar_flags[E_PCI_BAR_DDR2_B]);
        if (info[dev_num].ddr2b_base != 0)
        {
            info[dev_num].ddr2b_virt = ioremap(bar_start[E_PCI_BAR_DDR2_B],
                                               bar_len[E_PCI_BAR_DDR2_B] - 0x80000);
            if (info[dev_num].ddr2b_virt == NULL)
            {
                printk(KERN_ALERT "Error: DDR2 memory could not be remapped\n");
                dm646x_pci_cleanup();
                return -1;
            }
        }
        info[dev_num].ddr2b_len = bar_len[E_PCI_BAR_DDR2_B];
    }
    return 0;
}

/* line 649, inlined into dm646x_pci_init (.init.text+0x730) */
inline static void dm646x_pci_set_master(int minor)
{
    Int32 ret_val;                                                      /* line 650 */
    Uint16 cmd_val;                                                     /* line 651 */
    struct pci_dev *dev = info[minor].dm646x_pci_dev;                   /* line 652 */

    pci_set_master(dev);
    pci_write_config_byte(dev, PCI_LATENCY_TIMER, 0x80);
    ret_val = pci_set_mwi(dev);
    pci_read_config_word(dev, PCI_COMMAND, &cmd_val);
    cmd_val |= PCI_COMMAND_IO | PCI_COMMAND_MASTER | PCI_COMMAND_SERR;  /* 0x106 */
    cmd_val &= ~0x400;                                  /* PCI_COMMAND_INTX_DISABLE */
    pci_write_config_word(dev, PCI_COMMAND, cmd_val);
}

/*
 * line 692, inlined into dm646x_pci_ioctl (.text+0x850): EDMA channel 0 copies
 * <size> bytes from DM6467 <src_addr> to the PCI bus address <dst_addr> (seen by the
 * DM6467 through its master window 0x30000000).
 * Quirks of the original, kept: SRC/DST are not advanced between the 0x7000 x BCNT chunk
 * and the remainder chunk (the remainder re-copies the start of the buffer), the first
 * delay is remainder/132 us, and for size > 8 MB that is not a multiple of 8 MB the
 * window loop never reaches 0.
 */
inline static void dm646x_pci_read_EDMA(int minor, Uint32 src_addr, Uint32 dst_addr, Uint32 size)
{
    volatile DM6467PCI_edmaRegs *edma_regs = EDMA_REGS(minor);        /* line 693 */
    volatile DM6467PCI_pciRegs *pci_regs = PCI_REGS(minor);           /* line 695 */
    Uint32 index;                                                       /* line 697 */
    Uint32 page_base;                                                   /* line 698 */
    Uint32 num_usec;                                                    /* line 699 */
    Uint32 tmp;                                                         /* line 700 */

    if (size <= DM646X_PCI_PAGE_SIZE)
    {
        pci_regs->PCIADDSUB[0] = cpu_to_le32(dst_addr & ~DM646X_PCI_PAGE_MASK);
    }
    else
    {
        tmp = size;
        page_base = dst_addr;
        index = 0;
        while (tmp > 0)
        {
            pci_regs->PCIADDSUB[index] = cpu_to_le32(page_base & ~DM646X_PCI_PAGE_MASK);
            index++;
            page_base += DM646X_PCI_PAGE_SIZE;
            tmp -= DM646X_PCI_PAGE_SIZE;
        }
    }
    dst_addr = DM646X_PCI_MASTER_BASE + (dst_addr & DM646X_PCI_PAGE_MASK);

    do
    {
        edma_regs->IESR |= 0x01000000;                  /* LE bit 0: channel 0 */
        edma_regs->ICR |= 0x01000000;
        edma_regs->PARAMENTRY[0].OPTION = 0x04001000;   /* LE 0x00100004: TCINTEN, AB-sync */
        edma_regs->PARAMENTRY[0].SRC = cpu_to_le32(src_addr);
        edma_regs->PARAMENTRY[0].DST = cpu_to_le32(dst_addr);
        if (size > DM646X_EDMA_ACNT)
        {
            tmp = size / DM646X_EDMA_ACNT;
            size -= tmp * DM646X_EDMA_ACNT;
            tmp = (tmp << 16) | DM646X_EDMA_ACNT;
        }
        else
        {
            tmp = (1 << 16) | size;
            size = 0;
        }
        num_usec = size / 132;
        edma_regs->PARAMENTRY[0].A_B_CNT = cpu_to_le32(tmp);
        edma_regs->PARAMENTRY[0].LINK_BCNTRLD = 0xFFFF0000;     /* LE 0xFFFF: no link */
        edma_regs->PARAMENTRY[0].SRC_DST_CIDX = 0;
        edma_regs->PARAMENTRY[0].CCNT = 0x01000000;             /* LE 1 */
        edma_regs->PARAMENTRY[0].SRC_DST_BIDX = 0x00700070;     /* LE 0x70007000 */
        edma_regs->EESR |= 0x01000000;
        edma_regs->ESR |= 0x01000000;                           /* trigger channel 0 */
        udelay(num_usec);
        while (!(le32_to_cpu(edma_regs->IPR) & 1))
            udelay(10);
    } while (size);
    edma_regs->ICR |= 0x01000000;
}

/*
 * line 791, inlined into dm646x_pci_ioctl (.text+0x428): EDMA channel 0 copies <size>
 * bytes from the PCI bus address <src_addr> to DM6467 <dst_addr>. Same quirks as
 * dm646x_pci_read_EDMA; the PaRAM stores differ only in the BIDX/CCNT order.
 */
inline static void dm646x_pci_write_EDMA(int minor, Uint32 src_addr, Uint32 dst_addr, Uint32 size)
{
    Uint32 index;                                                       /* line 792 */
    Uint32 page_base;                                                   /* line 793 */
    Uint32 num_usec;                                                    /* line 794 */
    Uint32 tmp;                                                         /* line 795 */
    volatile DM6467PCI_edmaRegs *edma_regs = EDMA_REGS(minor);        /* line 797 */
    volatile DM6467PCI_pciRegs *pci_regs = PCI_REGS(minor);           /* line 801 */

    if (size <= DM646X_PCI_PAGE_SIZE)
    {
        pci_regs->PCIADDSUB[0] = cpu_to_le32(src_addr & ~DM646X_PCI_PAGE_MASK);
    }
    else
    {
        tmp = size;
        page_base = src_addr;
        index = 0;
        while (tmp > 0)
        {
            pci_regs->PCIADDSUB[index] = cpu_to_le32(page_base & ~DM646X_PCI_PAGE_MASK);
            index++;
            page_base += DM646X_PCI_PAGE_SIZE;
            tmp -= DM646X_PCI_PAGE_SIZE;
        }
    }
    src_addr = DM646X_PCI_MASTER_BASE + (src_addr & DM646X_PCI_PAGE_MASK);

    do
    {
        edma_regs->IESR |= 0x01000000;
        edma_regs->ICR |= 0x01000000;
        edma_regs->PARAMENTRY[0].OPTION = 0x04001000;
        edma_regs->PARAMENTRY[0].SRC = cpu_to_le32(src_addr);
        edma_regs->PARAMENTRY[0].DST = cpu_to_le32(dst_addr);
        if (size > DM646X_EDMA_ACNT)
        {
            tmp = size / DM646X_EDMA_ACNT;
            size -= tmp * DM646X_EDMA_ACNT;
            tmp = (tmp << 16) | DM646X_EDMA_ACNT;
        }
        else
        {
            tmp = (1 << 16) | size;
            size = 0;
        }
        num_usec = size / 132;
        edma_regs->PARAMENTRY[0].A_B_CNT = cpu_to_le32(tmp);
        edma_regs->PARAMENTRY[0].LINK_BCNTRLD = 0xFFFF0000;
        edma_regs->PARAMENTRY[0].SRC_DST_CIDX = 0;
        edma_regs->PARAMENTRY[0].SRC_DST_BIDX = 0x00700070;
        edma_regs->PARAMENTRY[0].CCNT = 0x01000000;
        edma_regs->EESR |= 0x01000000;
        edma_regs->ESR |= 0x01000000;
        udelay(num_usec);
        while (!(le32_to_cpu(edma_regs->IPR) & 1))
            udelay(10);
    } while (size);
    edma_regs->ICR |= 0x01000000;
}

/*
 * line 904, .text+0x330. minor = board; never range-checked. REMAP_BAR and EDMA_XFER
 * dereference the user pointer <arg> directly (no copy_from_user), as the original does.
 */
ssize_t dm646x_pci_ioctl(struct inode *inode, struct file *filp, unsigned int cmd,
                         unsigned long arg)
{
    int ret_val = 0;                                                    /* line 905 */
    const int minor = iminor(inode);                                    /* line 906 */
    volatile DM6467PCI_devRegs *dev_regs = DEV_REGS(minor);           /* line 907 */

    switch (cmd)
    {
    case DM646X_PCI_RUN_TCM_IMG:
    {
        /* the UBL is in TCM: clear BOOTSTAT.BC and wait (41 x 10 ms) for the UBL to
         * finish DDR2 initialisation */
        unsigned int loop_count;                                        /* line 919 */

        printk(KERN_ALERT "debug 0x%x\n", le32_to_cpu(info[minor].tcm_virt[0x7C80 / 4])); /* line 923 */
        info[minor].tcm_virt[0x7E80 / 4] = 0x20000000;  /* INFERRED: UBL boot flag (LE 0x20) */
        dev_regs->BOOTSTAT |= 0x01000000;               /* LE bit 0: clear BC */
        for (loop_count = 0; le32_to_cpu(dev_regs->BOOTSTAT) & 1; loop_count++) /* line 931 */
        {
            if (loop_count > 40)
                return -1;
            udelay(10000);                                              /* line 937 */
        }
        printk(KERN_ALERT "BOOTSTAT now 0x%x\n", dev_regs->BOOTSTAT);
        printk(KERN_ALERT "debug 0x%x\n", le32_to_cpu(info[minor].tcm_virt[0x7C80 / 4])); /* line 940 */
        printk(KERN_ALERT "UBL completed its job; BC is cleared; DDR2 is initialized\n");
        break;
    }

    case DM646X_PCI_REMAP_BAR:
    {
        DM646x_Remap_Bar_Args *args = (DM646x_Remap_Bar_Args *)arg;     /* line 957 */

        if (dm646x_pci_remap_BAR(minor, args->bar_number, args->new_window) != 0)
        {
            printk("Error: Remapping of BAR%d to 0x%08x failed\n",
                   args->bar_number, args->new_window);
            return -1;
        }
        break;
    }

    case DM646X_PCI_SET_BOOT_ADDR:
        /* last word of TCM = ARM boot address, then clear BOOTSTAT.BC */
        info[minor].tcm_virt[0x7FFC / 4] = cpu_to_le32(arg);            /* line 974 */
        dev_regs->BOOTSTAT |= 0x01000000;
        break;

    case DM646X_PCI_GEN_INTR:
        dm646x_pci_generate_interrupt(minor);                           /* line 987 */
        break;

    case DM646X_PCI_EDMA_XFER:
    {
        DM646x_EDMA_Xfer_Args *edma_xfer_args = (DM646x_EDMA_Xfer_Args *)arg; /* line 996 */
        unsigned char *kern_buf;                                        /* line 998 */

        kern_buf = kmalloc(edma_xfer_args->cmd_args.length, GFP_DMA);   /* line 999 */
        if (edma_xfer_args->write_dma)
        {
            ret_val = copy_from_user(kern_buf, edma_xfer_args->cmd_args.buf_ptr,
                                     edma_xfer_args->cmd_args.length);  /* line 1004 */
            if (ret_val != 0)
            {
                /* kern_buf leaks here (original) */
                printk(KERN_ERR "Copy_from_user error, copied only %d of %d bytes\n",
                       ret_val, edma_xfer_args->cmd_args.length);
                return -1;
            }
            dm646x_pci_write_EDMA(minor, virt_to_bus(kern_buf), edma_xfer_args->ddr2_addr,
                                  edma_xfer_args->cmd_args.length);     /* line 1016 */
        }
        else
        {
            dm646x_pci_read_EDMA(minor, edma_xfer_args->ddr2_addr, virt_to_bus(kern_buf),
                                 edma_xfer_args->cmd_args.length);      /* line 1024 */
            ret_val = copy_to_user(edma_xfer_args->cmd_args.buf_ptr, kern_buf,
                                   edma_xfer_args->cmd_args.length);    /* line 1029 */
            if (ret_val != 0)
            {
                printk(KERN_ERR "copy_to_user error, copied only %d of %d bytes\n",
                       ret_val, edma_xfer_args->cmd_args.length);
                return -1;
            }
        }
        kfree(kern_buf);
        break;
    }

    case DM646X_PCI_GET_DDR2B:
    {
        /* PCI (440SPe bus) addresses of the six DDR2-B BARs */
        unsigned long addrs[DM646X_MAX_DEVICES];                        /* line 1046 */
        int i;                                                          /* line 1047 */

        for (i = 0; i < DM646X_MAX_DEVICES; i++)
            addrs[i] = info[i].ddr2b_base;
        if (copy_to_user((void *)arg, addrs, sizeof(addrs)))            /* line 1051 */
            return -EFAULT;
        break;
    }

    default:
        return -1;
    }
    return 0;
}

/*
 * line 1070, .text+0x164: the page offset selects the BAR (enum E_PCI_BAR); the whole
 * vma is mapped uncached from the start of that BAR. The BAR address is passed through
 * vm_pgoff and shifted back afterwards.
 */
int dm646x_pci_mmap(struct file *filp, struct vm_area_struct *vma)
{
    const int minor = iminor(filp->f_dentry->d_inode);                  /* line 1071 */

    switch (vma->vm_pgoff)
    {
    case E_PCI_BAR_TCM_RAM:
        vma->vm_pgoff = info[minor].tcm_base;
        break;
    case E_PCI_BAR_EMIF_REGS:
        vma->vm_pgoff = info[minor].emif_reg_base;
        break;
    case E_PCI_BAR_CHIP_MMR:
        vma->vm_pgoff = info[minor].reg_base;
        break;
    case E_PCI_BAR_L2_RAM:
        vma->vm_pgoff = info[minor].l2_ram_base;
        break;
    case E_PCI_BAR_DDR2_A:
        vma->vm_pgoff = info[minor].ddr2a_base;
        break;
    case E_PCI_BAR_DDR2_B:
        vma->vm_pgoff = info[minor].ddr2b_base;
        break;
    default:
        return -EAGAIN;
    }

    vma->vm_flags |= VM_IO | VM_RESERVED;
    vma->vm_page_prot = pgprot_noncached(vma->vm_page_prot);
    if (io_remap_pfn_range(vma, vma->vm_start, vma->vm_pgoff >> PAGE_SHIFT,
                           vma->vm_end - vma->vm_start, vma->vm_page_prot))  /* line 1110 */
        return -EAGAIN;
    vma->vm_pgoff = vma->vm_pgoff >> PAGE_SHIFT;
    return 0;
}

/*
 * line 1138, .init.text+0x0 (module_init). Error handling of the original, kept: a
 * mapping failure runs dm646x_pci_cleanup (full teardown) and then tears the char device
 * down a second time; a pci_enable_device failure returns the error without any cleanup.
 */
int __init dm646x_pci_init(void)
{
    int ret_val = 0;                                                    /* line 1139 */
    int dev_num;                                                        /* line 1140 */
    unsigned int index;                                                 /* line 1141 */

    memset(info, 0, sizeof(info));

    if (alloc_chrdev_region(&dm646x_dev_id, 0, DM646X_MAX_DEVICES, DM646X_DRV_NAME))
    {
        printk(KERN_ALERT "PCIDRV - Could not allocate the character driver");
        return -1;
    }
    dm646x_pci_major = MAJOR(dm646x_dev_id);

    cdev_init(&dm646x_pci_cdev, &dm646x_pci_fops);
    dm646x_pci_cdev.owner = THIS_MODULE;
    dm646x_pci_cdev.ops = &dm646x_pci_fops;
    if (cdev_add(&dm646x_pci_cdev, dm646x_dev_id, DM646X_MAX_DEVICES))
    {
        printk(KERN_ALERT "PCIDRV - Failed creation of node for PCI boot\n");
        unregister_chrdev_region(dm646x_dev_id, DM646X_MAX_DEVICES);
        return -1;
    }
    printk(KERN_ALERT "%s: Major number %d assigned\n", "DM646x PCI Boot", dm646x_pci_major);

    /* class_create returns ERR_PTR on failure; the NULL test is the original's */
    dm646x_pci_class = class_create(THIS_MODULE, DM646X_DRV_NAME);
    if (dm646x_pci_class == NULL)
    {
        cdev_del(&dm646x_pci_cdev);
        unregister_chrdev_region(dm646x_dev_id, DM646X_MAX_DEVICES);
        printk(KERN_ALERT "PCIDRV - Failed to add device to sys fs\n");
        return -1;
    }
    /* one class device (minor 0) only; /dev/dm646xpci-N are made by the start scripts */
    class_device_create(dm646x_pci_class, NULL, dm646x_dev_id, NULL, "%s", DM646X_DRV_NAME);
    printk(KERN_ALERT "PCIDRV - Added device to the sys file system\n");

    if (dm646x_pci_find_devices() != 0)                                 /* line 1193 */
    {
        printk(KERN_ALERT "DM646x device not found in the PCI tree\n");
        class_destroy(dm646x_pci_class);
        ret_val = -1;
        goto error_cdev;
    }
    mdelay(10);                                                         /* line 1201 */
    printk(KERN_ALERT "PCIDRV - Found PCI Devices\n");

    if (dm646x_pci_read_BAR() != 0)                                     /* line 1208 */
        goto error_bar;
    mdelay(10);                                                         /* line 1217 */

    for (dev_num = 0; dev_num < DM646X_MAX_DEVICES; dev_num++)
    {
        if (info[dev_num].dm646x_pci_dev == NULL)
            return 0;
        for (index = 0; index < DM646X_MAX_DEVICES; index++)
        {
            if (info[index].dm646x_pci_dev != NULL)
                dm646x_pci_set_outbound(dev_num, index, info[index].ddr2b_base); /* line 1225 */
        }
        ret_val = pci_enable_device(info[dev_num].dm646x_pci_dev);
        if (ret_val)
        {
            printk(KERN_ERR "PCIDRV - Failed to enable pci device %i\n", dev_num);
            return ret_val;
        }
        pci_set_drvdata(info[dev_num].dm646x_pci_dev, info[dev_num].ddr2b_virt); /* line 1242 */
        if (pci_set_dma_mask(info[dev_num].dm646x_pci_dev, 0xFFFFFFF0ULL))
            printk(KERN_ALERT "Error: pci_set_dma_mask failed\n");
        else
            dm646x_pci_set_master(dev_num);                             /* line 1248 */
    }
    return ret_val;

error_bar:
    printk(KERN_ALERT "Host device could not read the DM646x BAR registers\n");
    class_device_destroy(dm646x_pci_class, dm646x_dev_id);
    ret_val = -1;
error_cdev:
    cdev_del(&dm646x_pci_cdev);
    unregister_chrdev_region(dm646x_dev_id, DM646X_MAX_DEVICES);
    return ret_val;
}

#define DM646X_RELEASE(start, len, flags) \
    do { \
        if ((flags) & IORESOURCE_MEM) \
            release_mem_region((start), (len)); \
        else \
            release_region((start), (len)); \
    } while (0)

/*
 * line 1274, .exit.text+0x0 (module_exit; also called by dm646x_pci_read_BAR on
 * errors). Walks all six entries without checking dm646x_pci_dev (oopses with fewer
 * than six boards) and frees an IRQ that was never requested (original behaviour).
 */
void __exit dm646x_pci_cleanup(void)
{
    int dev_num;                                                        /* line 1275 */

    class_device_destroy(dm646x_pci_class, dm646x_dev_id);
    cdev_del(&dm646x_pci_cdev);
    unregister_chrdev_region(dm646x_dev_id, DM646X_MAX_DEVICES);

    for (dev_num = 0; dev_num < DM646X_MAX_DEVICES; dev_num++)
    {
        struct pci_dev *dev;

        dm646x_pci_disable_interrupt(dev_num);                          /* line 1289 */
        free_irq(info[dev_num].dm646x_pci_dev->irq, &shrd_intr_var);

        dev = info[dev_num].dm646x_pci_dev;
        iounmap(info[dev_num].tcm_virt);
        DM646X_RELEASE(info[dev_num].tcm_base, info[dev_num].tcm_len,
                       pci_resource_flags(dev, E_PCI_BAR_TCM_RAM));

        iounmap(info[dev_num].ddr2a_virt);
        iounmap(info[dev_num].comm_virt);
        iounmap(info[dev_num].linux_virt);
        DM646X_RELEASE(info[dev_num].ddr2a_base, info[dev_num].ddr2a_len,
                       pci_resource_flags(dev, E_PCI_BAR_DDR2_A));

        iounmap(info[dev_num].ddr2b_virt);
        DM646X_RELEASE(info[dev_num].ddr2b_base, info[dev_num].ddr2b_len,
                       pci_resource_flags(dev, E_PCI_BAR_DDR2_B));

        iounmap(info[dev_num].emif_virt);
        DM646X_RELEASE(info[dev_num].emif_reg_base, info[dev_num].emif_reg_len,
                       pci_resource_flags(dev, E_PCI_BAR_EMIF_REGS));

        iounmap(info[dev_num].reg_virt);
        DM646X_RELEASE(info[dev_num].reg_base, info[dev_num].reg_len,
                       pci_resource_flags(dev, E_PCI_BAR_CHIP_MMR));

        pci_dev_put(info[dev_num].dm646x_pci_dev);
    }
}

module_init(dm646x_pci_init);
module_exit(dm646x_pci_cleanup);

MODULE_LICENSE("GPL");                                                  /* line 1377 */
