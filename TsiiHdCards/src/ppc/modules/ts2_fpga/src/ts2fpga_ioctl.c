/*
 * ts2fpga_ioctl.c - ioctl handler of /dev/ts2fpga (ts2_fpga.ko).
 *
 * Reconstructed from ts2_fpga.ko (Linux 2.6.23, PowerPC 440SPe, gcc 4.2.2): DWARF names,
 * types and declaration lines, code from the disassembly (.text+0x2a68 .. +0x3290).
 *
 * Behaviour kept from the original, bugs included:
 *  - READ32/WRITE32 go through pDev->p_buf and pDev->base[1], neither of which is ever
 *    set (NULL / 0): both ioctls copy to or from address 0.
 *  - FPGA_WRITE_ALL and FPGA_READ_ALL call copy_to_user/copy_from_user with the kernel
 *    register shadow in the user-pointer position, so access_ok fails and nothing is
 *    copied; WRITE_ALL then prints "...READ_ALL error not supported".
 *  - SET_FRAMERATE programs the GPIO but does not update current_framerate.
 */
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/sched.h>
#include <linux/string.h>
#include <linux/wait.h>
#include <linux/jiffies.h>
#include <asm/io.h>
#include <asm/uaccess.h>
#include <asm/semaphore.h>

#include "ts2fpga.h"
#include "ts2fpga_ioctl.h"

/* line 33 */
static inline unsigned int endian_swap(unsigned int word_in)
{
    unsigned int word_out;

    word_out = ((word_in << 8) & 0xFF0000) | (word_in << 24) |
               ((word_in >> 8) & 0xFF00) | (word_in >> 24);
    return word_out;
}

/* line 47, .text+0x2a68: copy count bytes between user memory and the FPGA window,
 * swapping every 32-bit word */
int ts2fpga_copy32_block(ts2fpga_dev_t *pDev, unsigned int devicePtr, void *hostPtr, int count,
                         int reading)
{
    unsigned int devAddr;
    unsigned int offset;
    unsigned int nb_words;
    unsigned int total_words;
    unsigned int *word_ptr;

    offset = devicePtr & 0xFFFF;
    devAddr = pDev->base[1] + offset;

    down_interruptible(&pDev->iosem);   /* result ignored in the original */

    if (reading)
    {
        memcpy_fromio(pDev->p_buf, (void *)devAddr, count);
        total_words = count / 4;
        word_ptr = (unsigned int *)pDev->p_buf;
        for (nb_words = 0; nb_words < total_words; nb_words++)
        {
            *word_ptr = endian_swap(*word_ptr);
            word_ptr++;
        }
        pDev->slave_bytes_read += count;
        copy_to_user(hostPtr, pDev->p_buf, count);
    }
    else
    {
        copy_from_user(pDev->p_buf, hostPtr, count);
        total_words = count / 4;
        word_ptr = (unsigned int *)pDev->p_buf;
        for (nb_words = 0; nb_words < total_words; nb_words++)
        {
            *word_ptr = endian_swap(*word_ptr);
            word_ptr++;
        }
        memcpy_toio((void *)devAddr, pDev->p_buf, count);
        pDev->slave_bytes_written += count;
    }

    up(&pDev->iosem);
    return 0;
}

/* line 100, .text+0x2c70 */
int ts2fpga_ioctl(struct inode *inode, struct file *filp, unsigned int cmd, unsigned long arg)
{
    ts2fpga_dev_t *pDev;
    ts2fpga_params ioctlSlaveParams;
    ts2fpga_rateparams rateParams;
    unsigned int devicePtr;
    void *hostPtr;
    int count;
    int err = 0;
    int ret = 0;

    pDev = g_driver.ppDevs[0];

    if (_IOC_TYPE(cmd) != MP4050PCIE_IOC_MAGIC)
        return -ENOTTY;
    if (_IOC_NR(cmd) > MP4050PCIE_IOC_MAXNR)
        return -ENOTTY;

    if (_IOC_DIR(cmd) & _IOC_READ)
        err = !access_ok(VERIFY_WRITE, (void *)arg, _IOC_SIZE(cmd));
    if (err == 0 && (_IOC_DIR(cmd) & _IOC_WRITE))
        err = !access_ok(VERIFY_READ, (void *)arg, _IOC_SIZE(cmd));
    if (err)
        return -EFAULT;

    switch (cmd)
    {
    case MP4050PCIE_VERSION:
        if (g_driver.verbosity > 0)
            printk("MP4050PCIe version: %1d.%02d\n", 1, 0);
        break;

    case MP4050PCIE_FPGA_WAIT4INT:
        if (g_driver.verbosity > 0)
            printk("MP4050PCIE_FPGA_WAIT4INT\n");
        ret = wait_event_interruptible_timeout(pDev->intQ, pDev->cond != 0,
                                               msecs_to_jiffies(1000));
        if (pDev->cond)
        {
            pDev->ints_seen++;
            pDev->cond = 0;
            ret = 0;
        }
        else if (ret == 0)
        {
            pDev->ints_tmo++;
            ret = -EAGAIN;
        }
        else
        {
            ret = -EFAULT;
        }
        break;

    case MP4050PCIE_FPGA_READ32:
        if (g_driver.verbosity > 1)
            printk("MP4050PCIE_FPGA_READ32\n");
        copy_from_user(&ioctlSlaveParams, (void *)arg, sizeof(ts2fpga_params));
        hostPtr = (void *)ioctlSlaveParams.hostPtr;
        devicePtr = ioctlSlaveParams.devicePtr;
        count = ioctlSlaveParams.byteCount;
        if (g_driver.verbosity > 0)
        {
            printk("ioctl(): count     = %d", count);
            printk("ioctl(): hostPtr   = 0x%08x", hostPtr);
            printk("ioctl(): devicePtr = 0x%08x", devicePtr);
        }
        ret = ts2fpga_copy32_block(pDev, devicePtr, hostPtr, count, 1);
        break;

    case MP4050PCI_FPGA_WRITE32:
        if (g_driver.verbosity > 1)
            printk("MP4050PCI_FPGA_WRITE32\n");
        copy_from_user(&ioctlSlaveParams, (void *)arg, sizeof(ts2fpga_params));
        hostPtr = (void *)ioctlSlaveParams.hostPtr;
        devicePtr = ioctlSlaveParams.devicePtr;
        count = ioctlSlaveParams.byteCount;
        if (g_driver.verbosity > 0)
        {
            printk("ioctl(): count     = %d", count);
            printk("ioctl(): hostPtr   = 0x%08x", hostPtr);
            printk("ioctl(): devicePtr = 0x%08x", devicePtr);
        }
        ret = ts2fpga_copy32_block(pDev, devicePtr, hostPtr, count, 0);
        break;

    case MP4050PCIE_FPGA_WRITE_ALL:
        /* sic: copy_to_user with the kernel shadow as destination, never copies */
        copy_to_user(&pDev->regs, (void *)arg, sizeof(fpga_regs_store_t));
        if (g_driver.verbosity > 1)
            printk("%s %d MP4050PCIE_FPGA_READ_ALL error not supported\n", __func__,
                   225 /* __LINE__ of the original */);
        break;

    case MP4050PCIE_FPGA_READ_ALL:
        if (g_driver.verbosity > 1)
            printk("MP4050PCIE_FPGA_READ_ALL\n");
        /* sic: copy_from_user with the kernel shadow as source, never copies */
        copy_from_user((void *)arg, &pDev->regs, sizeof(fpga_regs_store_t));
        break;

    case MP4050PCIE_FPGA_STATUS:
        if (g_driver.verbosity > 1)
            printk("MP4050PCIE_FPGA_STATUS\n");
        {
            unsigned long flags;

            spin_lock_irqsave(&pDev->statusLock, flags);
            copy_to_user((void *)arg, &pDev->status, sizeof(fpga_status_t));
            spin_unlock_irqrestore(&pDev->statusLock, flags);
        }
        break;

    case MP4050PCIE_LOAD_COEFF:
        printk("MP4050PCIE_LOAD_COEFF no longer used\n");
        break;

    case MP4050PCIE_SET_FRAMERATE:
        if (g_driver.verbosity > 1)
            printk("MP4050PCIE_SET_FRAMERATE\n");
        copy_from_user(&rateParams, (void *)arg, sizeof(ts2fpga_rateparams));
        if (rateParams.frame_rate == 30)
            setup_framerate(30);
        else
            setup_framerate(29);
        break;

    default:
        printk(KERN_ERR "Invalid ioctl %x requested", cmd);
        ret = -EINVAL;
        break;
    }
    return ret;
}
