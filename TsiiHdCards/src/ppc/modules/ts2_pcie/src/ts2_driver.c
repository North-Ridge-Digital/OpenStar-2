/*
 * ts2_driver.c - ThunderStorm2 PCIE Driver (ts2_pcie.ko), card side of the IntelliStar 2 HD
 * host link. The same module runs on the TSTORM2 decoder and the MISTRAL encoder.
 *
 * Reconstructed from ts2_pcie.ko 6.14.0 (built Aug 27 2015 17:12:53 by gcc 4.2.2 for
 * Linux 2.6.23-rc9, arch/ppc, 440SPe). Every function names its .text offset in the
 * original object; names, prototypes, locals and their lines come from the DWARF
 * ("line N" = decl line in the original file). Where the code is guessed rather than
 * read, it says INFERRED.
 *
 * What the module does:
 *   - maps the 440SPe PCIe port 0 (config space, outbound window to host memory, the
 *     4 MB shared memory "vshm" the host sees as BAR0) and the I2O/DMA register block;
 *   - runs the TSII message queues (msgq_io.c) and pulls DMA payloads from the host with
 *     DMA1 CDB rings (msgq_process_cmds);
 *   - hands the messages to user space (tsii.x) through /dev/ts2pcie (major 123:
 *     read/write/poll/mmap of the 330 MB DMA buffer area);
 *   - keeps a pool of 42 buffers (30 frames, 3 online, 3 offline packet, 6 ip data) in 11
 *     queues and lets the other kernel modules move them (TS2_Linux_* exports), with the
 *     async_tx/ADMA engine copying frames to/from host memory;
 *   - the HMC (hmc_io.c) and IMC (imc_io.c) channels.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/proc_fs.h>
#include <linux/interrupt.h>
#include <linux/poll.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/jiffies.h>
#include <linux/dma-mapping.h>
#include <linux/dmaengine.h>
#include <linux/async_tx.h>
#include <asm/io.h>
#include <asm/uaccess.h>
#include <asm/semaphore.h>
#include <asm/ibm44x.h>

#include "ts2_pcie_i.h"

MODULE_LICENSE("GPL");                                                  /* line 48 */
MODULE_DESCRIPTION("ThunderStorm2 PCIE Driver");                        /* line 49 */

/* UIC0 enable register (DCR 0xC2 in ts2_linux_init) */
#define TS2_DCRN_UIC0_ER        0xC2
#define TS2_UIC0_DOORBELL_BIT   0x100           /* UIC0 input 23 */

/* SDR0 registers touched in ts2_linux_init; names INFERRED */
#define TS2_SDR0_4300           0x4300
#define TS2_SDR0_4300_SET       0x04000000
#define TS2_SDR0_03B1           0x03B1

TS2DevData g_devdata;                                                   /* line 74 */
int TS2Dbg_verbosity;                                                   /* line 75 */

static struct buffer_queue s_buffer_queue_list[QueueLast + 1];          /* line 104 */
static struct buffer s_buffer_list[TOTAL_BUFFERS];                      /* line 105 */

void *g_pcieintrbase;                                                   /* line 108 */
void *g_msgbase;                                                        /* line 109, unused */

static struct proc_dir_entry *ts2pcie_proc_debug;                       /* line 115 */
static struct proc_dir_entry *ts2pcie_proc_regs;                        /* line 116 */

ssize_t ts2pcie_read(struct file *filp, char *buf, size_t count, loff_t *f_pos);
ssize_t ts2pcie_write(struct file *filp, const char *buf, size_t count, loff_t *f_pos);
int ts2pcie_ioctl(struct inode *inode, struct file *filp, unsigned int cmd, unsigned long arg);
unsigned int ts2pcie_poll(struct file *filp, poll_table *wait);
int ts2pcie_open(struct inode *pInode, struct file *pFile);
int ts2pcie_close(struct inode *pInode, struct file *pFile);
static struct buffer *ts2_bm_get(enum queue_id queue);
static struct buffer *ts2_bm_get_ptr(enum queue_id queue);
static int ts2_bm_put(enum queue_id queue, struct buffer *pbuffer);
static void ts2_initiate_dma(void);
irqreturn_t ts2_irqhandler(int irq, void *devid);
irqreturn_t ts2_dma1_cs_fifo_irqhandler(int irq, void *devid);
irqreturn_t ts2_i2o_error_irqhandler(int irq, void *devid);
void ts2_dma_queue_tasklet(unsigned long data);
int ts2_linux_cleanup(void);

/* line 122, .text+0x3b8 */
void ts2pcie_vma_open(struct vm_area_struct *vma)
{
    printk("ts2pcie VMA open, virt %lx, phys %lx\n", vma->vm_start, vma->vm_pgoff << PAGE_SHIFT);
}

/* line 127, .text+0x390 */
void ts2pcie_vma_close(struct vm_area_struct *vma)
{
    printk("ts2pcie VMA close.\n");
}

static struct vm_operations_struct ts2pcie_remap_vm_ops =               /* line 131 */
{
    .open  = ts2pcie_vma_open,
    .close = ts2pcie_vma_close,
};

/* line 137, .text+0x4fc: maps the DMA buffer area (frames .. ip data) into tsii.x */
static int ts2pcie_mmap(struct file *filp, struct vm_area_struct *vma)
{
    unsigned long off = vma->vm_pgoff << PAGE_SHIFT;
    unsigned long physical = TS2_DMA_PHYS + off;
    unsigned long vsize = vma->vm_end - vma->vm_start;
    unsigned long psize = TS2_DMA_SIZE - off;

    printk("off=0x%lx  physical=0x%lx  vsize=0x%lx  psize=0x%lx\n", off, physical, vsize, psize);
    printk("vma=%p  vm_start=0x%lx  physical=0x%lx  vsize =0x%lx\n", vma, vma->vm_start, physical, vsize);

    if (vsize > psize)
        return -EINVAL;

    if (remap_pfn_range(vma, vma->vm_start, physical >> PAGE_SHIFT, vsize, vma->vm_page_prot))
    {
        printk("ERROR doing remap_pfn_range\n");
        return -EAGAIN;
    }
    vma->vm_ops = &ts2pcie_remap_vm_ops;
    ts2pcie_vma_open(vma);
    return 0;
}

static struct file_operations ts2pcie_remap_ops =                       /* line 164 */
{
    .owner   = THIS_MODULE,
    .read    = ts2pcie_read,
    .write   = ts2pcie_write,
    .poll    = ts2pcie_poll,
    .ioctl   = ts2pcie_ioctl,
    .mmap    = ts2pcie_mmap,
    .open    = ts2pcie_open,
    .release = ts2pcie_close,
};

/* line 176, .text+0x350 */
int ts2pcie_open(struct inode *pInode, struct file *pFile)
{
    int ch = iminor(pInode);

    if (ch != 0)
    {
        printk("No such %d device\n", ch);
        return -1;
    }
    return 0;
}

/* line 189, .text+0x310 */
int ts2pcie_close(struct inode *pInode, struct file *pFile)
{
    int ch = iminor(pInode);

    if (ch != 0)
    {
        printk("No such %d device\n", ch);
        return -1;
    }
    return 0;
}

/* line 204, .text+0x3e48: hands all collected downstream messages to tsii.x at once */
ssize_t ts2pcie_read(struct file *filp, char *buf, size_t count, loff_t *f_pos)
{
    int avail;

    while (g_devdata.ds_avail == 0)
    {
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("ts2pcie_read sleeping waiting for messages\n");
        if (wait_event_interruptible(g_devdata.ds_waitq, g_devdata.ds_avail != 0))   /* line 211 */
        {
            printk("ERROR Signal while waiting for messages in ds_waitq.\n");
            return -ERESTARTSYS;
        }
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("ts2pcie_read awakened\n");
    }

    if (down_interruptible(&g_devdata.semDsBuffer))                     /* line 220 */
        return -ERESTARTSYS;

    avail = g_devdata.ds_avail;
    if (avail > count)
    {
        up(&g_devdata.semDsBuffer);                                     /* line 227 */
        printk("ts2pcie_read request %d too small, should be %d. current count is %d bytes\n",
               count, TSII_DS_BUFFER_SIZE, avail);
        return 0;
    }

    if (TS2Dbg_verbosity & TS2DBG_MSGQ)
        printk("ts2pcie_read copying %d bytes to user\n", g_devdata.ds_avail);
    copy_to_user(buf, g_devdata.pDsBuffer, avail);                      /* line 235 */
    g_devdata.ds_avail = 0;
    up(&g_devdata.semDsBuffer);                                         /* line 240 */
    return avail;
}

/* line 247, .text+0x373c: tsii.x writes upstream messages (card -> host). Buffer-free
 * messages are turned into credits for the host and release the matching CDB slot. */
ssize_t ts2pcie_write(struct file *filp, const char *buf, size_t count, loff_t *f_pos)
{
    int i;
    int ndx;
    int needDoorbell;
    PTsiiMsgHeader pMsgHdr;
    uint priority;

    if (down_interruptible(&g_devdata.semUsBuffer))                     /* line 255 */
        return -ERESTARTSYS;

    if (TS2Dbg_verbosity & TS2DBG_MSGQ)
        printk("ts2pcie_write copying %d bytes from user\n", count);
    copy_from_user(g_devdata.pUsBuffer, buf, count);                    /* line 259 */

    needDoorbell = 0;
    priority = 1;
    for (i = 0; i < count; i += pMsgHdr->msgSize)
    {
        pMsgHdr = (PTsiiMsgHeader)((u8 *)g_devdata.pUsBuffer + i);

        switch (pMsgHdr->opcode)
        {
        case PPC_OPCODE:
            if (pMsgHdr->command == PPC_FRAME_FREE_CMD)
            {
                /* the frame buffer is free again: give the host one frame credit */
                ndx = ((PTsiiFrameMsg)pMsgHdr)->boardIndex;
                if (TS2Dbg_verbosity & TS2DBG_DMA)
                    printk("CDB boardIndex=%d\n", ndx);
                g_devdata.i2o_cdbs_rd = &g_devdata.i2o_cdbs[ndx];
                if (TS2Dbg_verbosity & TS2DBG_DMA)
                    printk("i2o_cdbs_rd = %p\n", g_devdata.i2o_cdbs_rd);
                if (TS2Dbg_verbosity & TS2DBG_DMA)
                    printk("c%d", ndx);
                pMsgHdr->opcode = BLENDER_OPCODE;
                pMsgHdr->command = BLENDER_FRAME_CREDIT_CMD;
                ((PTsiiFrameCreditMsg)pMsgHdr)->credits = 1;
                priority = 0;
            }
            else if (pMsgHdr->command == PPC_OFL_DECODER_PKT_FREE_CMD)
            {
                ndx = ((PTsiiFrameMsg)pMsgHdr)->boardIndex;
                if (TS2Dbg_verbosity & TS2DBG_DMA)
                    printk("CDB pktBufferIndex=%d\n", ndx);
                g_devdata.i2o_ofldec_cdbs_rd = &g_devdata.i2o_ofldec_cdbs[ndx];
                if (TS2Dbg_verbosity & TS2DBG_DMA)
                    printk("i2o_ofldec_cdbs_rd[%d] = %p\n", ndx, g_devdata.i2o_ofldec_cdbs_rd);
                pMsgHdr->opcode = OFFLINE_DECODER_OPCODE;
                pMsgHdr->command = OFFLINE_DECODER_MPEG_CREDIT_CMD;
                ((PTsiiMpegCreditMsg)pMsgHdr)->credits = 1;
                priority = 0;
            }
            break;

        case BLENDER_OPCODE:
            switch (pMsgHdr->command)
            {
            case BLENDER_FRAME_FREE_CMD:
                if (TS2Dbg_verbosity & TS2DBG_MSGQ)
                    printk("Free hostIndex=%d ", ((PTsiiFrameMsg)pMsgHdr)->hostIndex);
                priority = 0;
                break;
            case BLENDER_FRAME_CREDIT_CMD:
                printk("Unexpected CRED ");
                priority = 0;
                break;
            case BLENDER_VITC_CMD:
                needDoorbell = 1;
                priority = 0;
                if (TS2Dbg_verbosity & TS2DBG_MSGQ)
                    printk("V");
                break;
            }
            break;

        case PACKET_OPCODE:
            if (pMsgHdr->command == PACKET_UPSTR_IP_PKT_CMD && (TS2Dbg_verbosity & TS2DBG_MSGQ))
                printk("ippkt[%d]", ((PTsiiTransportPktMsg)pMsgHdr)->payloadCount);
            break;

        case OFFLINE_DECODER_OPCODE:
            if (pMsgHdr->command == 4)  /* not defined in the shipped tsii_msg_structures.h */
                priority = 0;
            break;

        case HEALTH_OPCODE:
            if (pMsgHdr->command == HEALTH_STAT_DONE)
            {
                needDoorbell = 1;
                if (TS2Dbg_verbosity & TS2DBG_MSGQ)
                    printk("P");
            }
            break;
        }
    }

    msgq_write_upstream(g_devdata.pUsBuffer, count, priority);
    up(&g_devdata.semUsBuffer);                                         /* line 360 */

    if (needDoorbell)
    {
        if (g_devdata.dma_pend == 0 && g_devdata.ds_avail == 0 && g_devdata.ds_pend == 0)
            msgq_read_downstream();
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("ts2pcie_write sending MSGQ_INTR to Host.\n");
        ts2_vshm_send_signal(reason_msgq_message, 0);
    }
    return count;
}

/* line 384, .text+0x230 */
int ts2pcie_ioctl(struct inode *inode, struct file *filp, unsigned int cmd, unsigned long arg)
{
    int err = 0;
    int ret = 0;

    if (_IOC_TYPE(cmd) != TS2PCIE_IOC_MAGIC)
        return -ENOTTY;
    if (_IOC_NR(cmd) > TS2PCIE_IOC_MAXNR)
        return -ENOTTY;

    if (_IOC_DIR(cmd) & _IOC_READ)
    {
        err = !access_ok(VERIFY_WRITE, (void __user *)arg, _IOC_SIZE(cmd));
        if (err)
            return -EFAULT;
    }
    if (_IOC_DIR(cmd) & _IOC_WRITE)
    {
        err = !access_ok(VERIFY_READ, (void __user *)arg, _IOC_SIZE(cmd));
        if (err)
            return -EFAULT;
    }

    switch (cmd)
    {
    case TS2PCIE_IOC_VERSION:
        printk("TS2PCIE ioctl version: %1d.%02d\n", TS2PCIE_VERSION_MAJOR, TS2PCIE_VERSION_MINOR);
        ret = 0;
        break;
    default:
        printk(KERN_ERR "Invalid ioctl 0x%08x (# %d) requested\n", cmd, _IOC_NR(cmd));
        ret = -EINVAL;
        break;
    }
    return ret;
}

/* line 427, .text+0x0 */
unsigned int ts2pcie_poll(struct file *filp, poll_table *wait)
{
    unsigned int mask = 0;

    poll_wait(filp, &g_devdata.ds_waitq, wait);                         /* line 430 */
    if (g_devdata.ds_avail)
        mask |= POLLIN | POLLRDNORM;
    return mask;
}

/* line 450, .text+0x1750: /proc/driver/ts2pcie_debug read = current verbosity */
static int ts2pcie_read_proc_debug(char *pBuf, char **ppStart, off_t offset, int count,
                                   int *pEOF, void *pData)
{
    int length;

    sprintf(pBuf, "%d\n", TS2Dbg_verbosity);
    length = strlen(pBuf);
    *pEOF = 1;
    return length;
}

/* line 466, .text+0x3090: /proc/driver/ts2pcie_debug write = verbosity or a debug command */
static ssize_t ts2pcie_write_proc_debug(struct file *flip, const char *pBuf, unsigned long count,
                                        void *pData)
{
    int i;
    char localBuf[256];

    if (count > sizeof(localBuf))
        return -ENOSPC;
    copy_from_user(localBuf, pBuf, count);                              /* line 477, not terminated */

    i = simple_strtoul(localBuf, NULL, 10);
    switch (i)
    {
    case 666:
        printk("Forcing a CRASH\n");
        panic(" panic has been called");

    case 999:
        printk("Calling msgq_read_downstream\n");
        msgq_read_downstream();
        break;

    case 100:
        printk("NOT using DMA\n");
        g_devdata.useDMA = 0;
        break;

    case 101:
        printk("Using DMA\n");
        g_devdata.useDMA = 1;
        break;

    case 998:
    {
        TsiiFrameCreditMsg cred_msg;                                    /* line 512 */

        cred_msg.header.signature = TSII_MSG_SIGNATURE;
        cred_msg.header.msgSize = sizeof(TsiiFrameCreditMsg);
        cred_msg.header.command = BLENDER_FRAME_CREDIT_CMD;
        cred_msg.header.opcode = BLENDER_OPCODE;
        cred_msg.credits = TOTAL_FRAME_BUFFERS - 1;
        printk("WRITING %d BLENDER_FRAME_CREDIT_CMD credits\n", cred_msg.credits);
        msgq_write_upstream(&cred_msg, sizeof(TsiiFrameCreditMsg), 0);
        printk("TS2: sending MSGQ_INTR to Host...\n");
        ts2_vshm_send_signal(reason_msgq_message, 0);
        break;
    }

    case 997:
    {
        u32 val;                                                        /* line 531 */

        val = ioread32((u8 *)g_devdata.cfgstart + PECFG_ECLNKCAP);
        printk("TS2: PECFG_ECLNKCAP = 0x%08x\n", val);
        val = ioread32((u8 *)g_devdata.cfgstart + PECFG_ECLNKCTL);
        printk("TS2: PECFG_ECLNKCTL = 0x%08x\n", val);
        break;
    }

    case 996:
    {
        u32 val;                                                        /* line 541 */

        val = ioread32((u8 *)g_devdata.i2odma_start + I2O_DMA1_CFG);
        printk("TS2: I2O_DMA1_CFG = 0x%08x\n", val);
        printk("Setting I2O_DMA1_CFG to 0x0d880000\n");
        iowrite32(0x0d880000, (u8 *)g_devdata.i2odma_start + I2O_DMA1_CFG);
        break;
    }

    case 995:
    {
        u32 val;                                                        /* line 551 */

        val = ioread32((u8 *)g_devdata.i2odma_start + I2O_DMA1_CFG);
        printk("TS2: I2O_DMA1_CFG = 0x%08x\n", val);
        printk("Setting I2O_DMA1_CFG to 0x8d880000\n");
        iowrite32(0x8d880000, (u8 *)g_devdata.i2odma_start + I2O_DMA1_CFG);
        break;
    }

    case 994:
    {
        u32 val;                                                        /* line 561 */

        val = ioread32((u8 *)g_devdata.i2odma_start + I2O_DMA1_CFG);
        printk("TS2: I2O_DMA1_CFG = 0x%08x\n", val);
        printk("Setting I2O_DMA1_CFG to 0x4d880000\n");
        iowrite32(0x4d880000, (u8 *)g_devdata.i2odma_start + I2O_DMA1_CFG);
        break;
    }

    case 900:
    {
        /* dump the first 256 bytes (TsiiFrameHeader) of the first four frame buffers */
        char *pbuf;                                                     /* line 571 */
        int x;
        int n;

        printk("sizeof(TsiiUserFrameHeader)=%d\n", sizeof(TsiiUserFrameHeader));
        printk("sizeof(TsiiFrameHeader)=%d\n", sizeof(TsiiFrameHeader));
        for (n = 0; n < 4; n++)
        {
            pbuf = (char *)g_devdata.dmaframe + n * FRAME_BUFFER_SIZE;
            printk("frame %d 0x%p header dump = \n", n, pbuf);
            for (x = 0; x < 256; x++)
                printk("%02x ", (unsigned char)pbuf[x]);
            printk("\n");
        }
        break;
    }

    case 901:
    {
        /* dump the downstream ring */
        int i;                                                          /* line 594 */
        unsigned char *p;

        printk("wr=%X, rd=%X\n", g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].next_wr,
               g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].next_rd);
        for (i = 0; i < 4096; i += 32)
        {
            int j;                                                      /* line 603 */

            p = (unsigned char *)g_devdata.vshm_base + g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].start + i;
            for (j = 0; j < 8; j++)
            {
                printk("%02X%02X%02X%02X ", p[0], p[1], p[2], p[3]);
                p += 4;
            }
            printk("\n");
        }
        break;
    }

    default:
        if (i < 0)
            i = 0;
        else if (i > 99)
            i = 99;
        TS2Dbg_verbosity = i;
        printk("Verbosity set to %d\n", i);
        break;
    }
    return count;
}

/* line 653, .text+0x246c: /proc/driver/ts2_regs */
static int ts2pcie_read_proc_regs(char *pBuf, char **ppStart, off_t offset, int count,
                                  int *pEOF, void *pData)
{
    dma_cdb_t *pcdb;
    char *pB;
    u32 i, j;

#define CFG(off)    ioread32((u8 *)g_devdata.cfgstart + (off))
#define I2O(off)    ioread32((u8 *)g_devdata.i2odma_start + (off))
#define I2O_LINE(name, off) \
    sprintf(pB, "%-16s 0x%02x - 0x%08x\n", #name, off, I2O(off)); pB += strlen(pB)

    pB = pBuf;
    i = CFG(PECFG_ID);                                                  /* line 658 */
    sprintf(pB, "Device ID: %04X:%04X\n", i & 0xFFFF, i >> 16);
    pB += strlen(pB);
    sprintf(pB, "Command Status 0x%08X\n", CFG(PECFG_CMDSTATUS));       /* line 662 */
    pB += strlen(pB);
    sprintf(pB, "IOBASE 0x%08X\n", CFG(PECFG_IOBASE));                  /* line 666 */
    pB += strlen(pB);
    i = CFG(PECFG_BAR0L);                                               /* line 670 */
    j = CFG(PECFG_BAR0H);                                               /* line 671 */
    sprintf(pB, "BAR0: %08X:%08X\n", j, i);
    pB += strlen(pB);
    i = CFG(PECFG_BAR2L);                                               /* line 675 */
    j = CFG(PECFG_BAR2H);                                               /* line 676 */
    sprintf(pB, "BAR2: %08X:%08X\n", j, i);
    pB += strlen(pB);

    sprintf(pB, "I2O / DMA ----------\n");
    pB += strlen(pB);
    I2O_LINE(I2O0_ISTS, I2O0_ISTS);                                     /* lines 683..700 */
    I2O_LINE(I2O0_ISEAT, I2O0_ISEAT);
    I2O_LINE(I2O0_ISEAD, I2O0_ISEAD);
    I2O_LINE(I2O0_IDBEL, I2O0_IDBEL);
    I2O_LINE(I2O0_IHIS, I2O0_IHIS);
    I2O_LINE(I2O0_IHIM, I2O0_IHIM);
    I2O_LINE(I2O0_IOPIS, I2O0_IOPIS);
    I2O_LINE(I2O0_IOPIM, I2O0_IOPIM);
    sprintf(pB, "%-16s 0x%02x - 0x%08x\n", "I2O0_IOFLH,T", I2O0_IOFLHT, I2O(I2O0_IOFLHT));
    pB += strlen(pB);
    I2O_LINE(I2O0_ICTL, I2O0_ICTL);
    I2O_LINE(I2O0_IIFMC, I2O0_IIFMC);
    I2O_LINE(I2O0_IODB, I2O0_IODB);
    I2O_LINE(I2O0_IFBAL, I2O0_IFBAL);
    I2O_LINE(I2O0_IFBAH, I2O0_IFBAH);
    I2O_LINE(I2O0_IFSIZ, I2O0_IFSIZ);
    I2O_LINE(I2O0_FREECDB_HEAD_TAIL, I2O0_FREECDB_HEAD_TAIL);

    for (i = 0; i < TOTAL_FRAME_BUFFERS; i++)
    {
        pcdb = &g_devdata.i2o_cdbs[i];
        sprintf(pB, "i2o_cdbs_phys[%d]= 0x%08x   ", i, g_devdata.i2o_cdbs_phys[i]);
        pB += strlen(pB);
        sprintf(pB, "i2o_cdbs[%d].sg1l= 0x%08x sg1u=0x%08x\n", i,              /* line 707 */
                le32_to_cpu(pcdb->sg1l), le32_to_cpu(pcdb->sg1u));
        pB += strlen(pB);
    }
    for (i = 0; i < TOTAL_OFFLINE_PACKETS; i++)
    {
        pcdb = &g_devdata.i2o_ofldec_cdbs[i];
        sprintf(pB, "i2o_ofldec_cdbs_phys[%d]= 0x%08x   ", i, g_devdata.i2o_ofldec_cdbs_phys[i]);
        pB += strlen(pB);
        sprintf(pB, "i2o_ofldec_cdbs[%d].sg1l= 0x%08x sg1u=0x%08x\n", i,       /* line 716 */
                le32_to_cpu(pcdb->sg1l), le32_to_cpu(pcdb->sg1u));
        pB += strlen(pB);
    }

    I2O_LINE(I2O_DMA0_CFG, I2O_DMA0_CFG);                               /* line 720 */
    I2O_LINE(I2O_DMA1_CFG, I2O_DMA1_CFG);                               /* line 721 */

    sprintf(pB, "MSGQ downstream queue  start=0x%08x  end=0x%08x  next_rd=0x%08x  next_wr=0x%08x\n",
            g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].start, g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].end,
            g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].next_rd, g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].next_wr);
    pB += strlen(pB);
    sprintf(pB, "MSGQ upstream queue  start=0x%08x  end=0x%08x  next_rd=0x%08x  next_wr=0x%08x\n",
            g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].start, g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].end,
            g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].next_rd, g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].next_wr);
    pB += strlen(pB);
    sprintf(pB, "dma_pend = %d\n", g_devdata.dma_pend);
    pB += strlen(pB);

    *pEOF = 1;
    return pB - pBuf;
#undef I2O_LINE
#undef I2O
#undef CFG
}

/* ---- buffer manager --------------------------------------------------------------- */

/* line 811, .text+0x7c4: remove and return the first buffer of a queue */
static struct buffer *ts2_bm_get(enum queue_id queue)
{
    struct buffer_queue *bq = &s_buffer_queue_list[queue];
    struct list_head *entry;
    struct buffer *pBuffer;
    unsigned long flags;

    spin_lock_irqsave(&bq->lock, flags);                                /* line 817 */
    if (list_empty(&bq->queue))
    {
        spin_unlock_irqrestore(&bq->lock, flags);                       /* line 821 */
        return NULL;
    }
    entry = bq->queue.next;
    list_del(entry);                                                    /* line 828 */
    pBuffer = list_entry(entry, struct buffer, queue);                  /* line 830 */
    bq->count--;
    spin_unlock_irqrestore(&bq->lock, flags);                           /* line 833 */
    return pBuffer;
}

/* line 848, .text+0x714: peek at the first buffer of a queue */
static struct buffer *ts2_bm_get_ptr(enum queue_id queue)
{
    struct buffer_queue *bq = &s_buffer_queue_list[queue];
    struct list_head *entry;
    struct buffer *pbuffer;
    unsigned long flags;

    spin_lock_irqsave(&bq->lock, flags);                                /* line 854 */
    if (list_empty(&bq->queue))
    {
        spin_unlock_irqrestore(&bq->lock, flags);                       /* line 857 */
        return NULL;
    }
    entry = bq->queue.next;
    pbuffer = list_entry(entry, struct buffer, queue);                  /* line 861 */
    spin_unlock_irqrestore(&bq->lock, flags);                           /* line 862 */
    return pbuffer;
}

/* line 875, .text+0x67c */
static int ts2_bm_put(enum queue_id queue, struct buffer *pbuffer)
{
    struct buffer_queue *bq = &s_buffer_queue_list[queue];
    unsigned long flags;

    spin_lock_irqsave(&bq->lock, flags);                                /* line 879 */
    list_add_tail(&pbuffer->queue, &bq->queue);                         /* line 881 */
    bq->count++;
    spin_unlock_irqrestore(&bq->lock, flags);                           /* line 884 */
    return 0;
}

/* line 899: inlined into TS2_Linux_Query_Queue */
static int ts2_bm_query_queue(enum queue_id queue, int *data)
{
    struct buffer_queue *bq;
    unsigned long flags;

    if (data == NULL || queue > QueuePending)
        return 1;
    bq = &s_buffer_queue_list[queue];
    spin_lock_irqsave(&bq->lock, flags);
    *data = bq->count;
    spin_unlock_irqrestore(&bq->lock, flags);
    return 0;
}

/* line 919, .text+0x13c: ring the host's doorbell */
int ts2_vshm_send_signal(enum send_signal_reason res, int sig)
{
    u32 uvar32;

    switch (res)
    {
    case reason_frame_buff_dma_over:    uvar32 = OUTBELL_FRAME_DMA_OVER;   break;
    case reason_online_pkt_dma_over:    uvar32 = OUTBELL_ONLINE_DMA_OVER;  break;
    case reason_offline_pkt_dma_over:   uvar32 = OUTBELL_OFFLINE_DMA_OVER; break;
    case reason_ipdata_pkt_dma_over:    uvar32 = OUTBELL_IPDATA_DMA_OVER;  break;
    case reason_hmc_message:            uvar32 = OUTBELL_HMC_MESSAGE;      break;
    case reason_imc_message:            uvar32 = OUTBELL_IMC_MESSAGE;      break;
    case reason_async_signal:           uvar32 = 1 << sig;                 break;
    case reason_msgq_message:           uvar32 = OUTBELL_MSGQ_INTR;        break;
    default:
        return 1;
    }

    if (TS2Dbg_verbosity & TS2DBG_MSGQ)
        printk("Generating outbound doorbell signal 0x%08x\n", uvar32);
    iowrite32(uvar32, (u8 *)g_devdata.i2odma_start + I2O0_IODB);       /* line 971 */
    return 0;
}

/* line 981, .text+0x8c: dmaengine client callback */
enum dma_state_client dmaback(struct dma_client *client, struct dma_chan *chan, enum dma_state state)
{
    switch (state)
    {
    case DMA_RESOURCE_AVAILABLE:
        if (g_devdata.dmachan == NULL)
        {
            g_devdata.dmachan = chan;
            g_devdata.dmadev = chan->device;
            if (TS2Dbg_verbosity & TS2DBG_DMA)
                printk("TS2: we got dma channel \n");
        }
        break;
    case DMA_RESOURCE_REMOVED:
        if (g_devdata.dmachan == chan)
        {
            g_devdata.dmadev = NULL;
            g_devdata.dmachan = NULL;
            if (TS2Dbg_verbosity & TS2DBG_DMA)
                printk("TS2: we lost the dma channel  \n");
        }
        break;
    default:
        break;
    }
    return DMA_ACK;
}

/* line 1045, .text+0x3bc8: an async_tx copy finished */
static void ts2_dma_async_callback(void *dma_async_param)
{
    unsigned long flags;
    enum send_signal_reason sig_reason;
    struct buffer *pBuffer;
    enum queue_id put_queue;
    int initiateDma;

    pBuffer = ts2_bm_get(QueuePending);
    if (pBuffer == NULL)
    {
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("TS2: %s: No buffer in Pending queue on DMA completion!!!\n", __func__);
        return;
    }

    switch (pBuffer->buffertype)
    {
    case BufferTypeFrame:
        sig_reason = reason_frame_buff_dma_over;
        put_queue = QueueCompleteFrame;
        break;
    case BufferTypeOnlinePacket:
        sig_reason = reason_online_pkt_dma_over;
        put_queue = QueueCompleteOnlineDecoder;
        break;
    case BufferTypeOfflinePacket:
        sig_reason = reason_offline_pkt_dma_over;
        put_queue = QueueCompleteOfflineDecoder;
        break;
    case BufferTypeIpData:
        /* ip data goes card -> host; the buffer is free again once copied */
        sig_reason = reason_ipdata_pkt_dma_over;
        put_queue = QueueFreeIpData;
        break;
    default:
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("TS2: %s: unknown buffer type!\n", __func__);
        return;
    }

    ts2_bm_put(put_queue, pBuffer);
    ts2_vshm_send_signal(sig_reason, 0);

    spin_lock_irqsave(&g_devdata.dmalock, flags);                       /* line 1173 */
    initiateDma = g_devdata.dmaop = (ts2_bm_get_ptr(QueuePending) != NULL);
    spin_unlock_irqrestore(&g_devdata.dmalock, flags);                  /* line 1178 */

    if (initiateDma)
        ts2_initiate_dma();

    tasklet_hi_schedule(&g_devdata.dmaQueue.dmaTasklet);                /* line 1202 */
}

/* line 1207, .text+0x1a34: start an async_tx memcpy for the head of the Pending queue */
static void ts2_initiate_dma(void)
{
    unsigned long flags;
    struct buffer *pBuffer;
    u32 hostBaseAddr;
    unsigned int offset;
    static int clash;                                                   /* line 1212 */
    struct dma_chan *pChan;
    struct dma_device *pDevice;

    pChan = async_tx_find_channel(NULL, DMA_MEMCPY);
    pDevice = pChan ? pChan->device : NULL;

    if (++clash != 1)
        printk("************************ DMA INITIATION CLASH!\n");

    /* NOTE: the early returns below leave "clash" incremented (as in the original) */
    if (pDevice == NULL)
    {
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("TS2: %s: No device!!\n", __func__);
        return;
    }

    pBuffer = ts2_bm_get_ptr(QueuePending);
    if (pBuffer == NULL)
    {
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("TS2: %s: Pending queue is empty!!\n", __func__);
        return;
    }

    spin_lock_irqsave(&g_devdata.dmalock, flags);                       /* line 1250 */
    g_devdata.dmaop = -1;
    spin_unlock_irqrestore(&g_devdata.dmalock, flags);                  /* line 1252 */

    /* point the 128 MB outbound window at the host buffer */
    hostBaseAddr = pBuffer->host_buffer & ~(TS2_PCIE_WINDOW_SIZE - 1);
    iowrite32(0, (u8 *)g_devdata.cfgstart + PECFG_POM0LAH);                     /* line 1315 */
    iowrite32(hostBaseAddr, (u8 *)g_devdata.cfgstart + PECFG_POM0LAL);          /* line 1316 */
    g_devdata.hostBaseAddr = hostBaseAddr;

    if (TS2Dbg_verbosity & TS2DBG_DMA)
        printk("initiating dma, size = 0x%08x\n", pBuffer->dma_trns_size);

    g_devdata.tx = pDevice->device_prep_dma_memcpy(pChan, pBuffer->dma_trns_size, 1);
    if (g_devdata.tx == NULL)
    {
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("TS2: %s: could not get a tx descriptor for DMA!\n", __func__);
        return;
    }

    offset = pBuffer->host_buffer - hostBaseAddr;
    if (pBuffer->buffertype == BufferTypeIpData)
    {
        /* card -> host */
        g_devdata.tx->tx_set_dest(offset + TS2_PCIE_WINDOW_BUS, g_devdata.tx, 0);
        g_devdata.tx->tx_set_src(pBuffer->dma_buffer, g_devdata.tx, 0);
    }
    else
    {
        /* host -> card */
        g_devdata.tx->tx_set_dest(pBuffer->dma_buffer, g_devdata.tx, 0);
        g_devdata.tx->tx_set_src(offset + TS2_PCIE_WINDOW_BUS, g_devdata.tx, 0);
    }

    async_tx_submit(pChan, g_devdata.tx, ASYNC_TX_ACK, NULL, ts2_dma_async_callback, pBuffer->buffer);
    if (g_devdata.tx->cookie < 0)
    {
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("TS2: %s: dma submit error\n", __func__);
    }
    async_tx_issue_pending_all();
    clash--;
}

/* line 1397, .text+0x2050: moves one queued DMA request (TS2_Linux_Queue_Dma) onto a free
 * buffer and into the Pending queue */
void ts2_dma_queue_tasklet(unsigned long data)
{
    unsigned long flags;
    enum queue_id qid = QueueNone;
    u32 hostAddr = 0;
    u32 dmaSize = 0;
    struct buffer *pBuffer = NULL;
    FrameParams *pFrameParams = NULL;
    int initiateDma;

    spin_lock_irqsave(&g_devdata.dmaQueue.lock, flags);                 /* line 1408 */
    if (g_devdata.dmaQueue.count)
    {
        DmaEntry *pEntry = &g_devdata.dmaQueue.queue[g_devdata.dmaQueue.tail];   /* line 1412 */

        pBuffer = ts2_bm_get(pEntry->qid);
        if (pBuffer)
        {
            qid = pEntry->qid;
            pFrameParams = pEntry->pFrameParams;
            hostAddr = pEntry->hostAddr;
            dmaSize = pEntry->dmaSize;
            g_devdata.dmaQueue.tail = (g_devdata.dmaQueue.tail + 1) % DMA_QUEUE_SIZE;
            g_devdata.dmaQueue.count--;
        }
    }
    spin_unlock_irqrestore(&g_devdata.dmaQueue.lock, flags);            /* line 1431 */

    if (dmaSize)
    {
        pBuffer->pFrameParams = pFrameParams;
        pBuffer->host_buffer = hostAddr;
        pBuffer->dma_trns_size = dmaSize;
        ts2_bm_put(QueuePending, pBuffer);

        spin_lock_irqsave(&g_devdata.dmalock, flags);                   /* line 1459 */
        initiateDma = (g_devdata.dmaop == 0);
        spin_unlock_irqrestore(&g_devdata.dmalock, flags);              /* line 1464 */
        if (initiateDma)
            ts2_initiate_dma();
    }
}

/* line 1488, .text+0x17a0: return the oldest completed buffer of gq to its free queue.
 * NOTE: bah->pa is only checked for NULL; the buffer moved is the head of gq. */
static int ts2_put_to_free(struct buffer_addr_handle *bah, enum queue_id gq)
{
    struct buffer *pb2;
    enum queue_id pq;

    if (bah == NULL || bah->pa == NULL || gq > QueuePending)
        return 1;

    switch (gq)
    {
    case QueueCompleteFrame:            pq = QueueFreeFrame;            break;
    case QueueCompleteOnlineDecoder:    pq = QueueFreeOnlineDecoder;    break;
    case QueueCompleteOfflineDecoder:   pq = QueueFreeOfflineDecoder;   break;
    case QueueFullIpData:               pq = QueueFreeIpData;           break;
    default:
        return 1;
    }

    pb2 = ts2_bm_get(gq);
    if (pb2 == NULL)
        return 1;
    ts2_bm_put(pq, pb2);
    wake_up(&s_buffer_queue_list[pq].wq);
    return 0;
}

/* line 1532: inlined into TS2_Fpga_Put_Frame */
static int ts2_put(struct buffer *pBuffer, enum queue_id to_q)
{
    if (pBuffer == NULL)
        return 1;
    ts2_bm_put(to_q, pBuffer);
    wake_up(&s_buffer_queue_list[to_q].wq);
    return 0;
}

/* line 1555: inlined into TS2_Linux_Get_Frame. timeout < 0: fail, 0: wait forever,
 * > 0: wait that many ms. */
static int ts2_get(struct buffer_addr_handle *bah, int timeout, enum queue_id qid)
{
    struct buffer *pb;

    if (bah == NULL)
        return 1;

    pb = ts2_bm_get(qid);
    if (pb == NULL)
    {
        if (timeout < 0)
        {
            if (TS2Dbg_verbosity & TS2DBG_MSGQ)
                printk("TS2: %s: timeout cannot be negative.\n", __func__);
            return 1;
        }
        if (timeout == 0)
        {
            /* NOTE: a signal leaves pb NULL and the original dereferences it below */
            wait_event_interruptible(s_buffer_queue_list[qid].wq,               /* line 1588 */
                                     (pb = ts2_bm_get(qid)) != NULL);
        }
        else
        {
            long waitret;                                                       /* line 1591 */

            waitret = wait_event_interruptible_timeout(s_buffer_queue_list[qid].wq, /* line 1593 */
                                                       (pb = ts2_bm_get(qid)) != NULL,
                                                       msecs_to_jiffies(timeout));
            if (waitret == 0)
                return 1;
        }
    }
    bah->pa = (void *)pb->dma_buffer;
    return 0;
}

/* line 1620, .text+0x3d4c */
int TS2_Linux_Put_Frame(struct buffer_addr_handle *bah)
{
    int retval = ts2_put_to_free(bah, QueueCompleteFrame);

    tasklet_hi_schedule(&g_devdata.dmaQueue.dmaTasklet);                /* line 1625 */
    return retval != 0;
}
EXPORT_SYMBOL(TS2_Linux_Put_Frame);                                     /* line 1629 */

/* line 1639, .text+0x18b8 */
int TS2_Linux_Put_Online_Packet(struct buffer_addr_handle *bah)
{
    return ts2_put_to_free(bah, QueueCompleteOnlineDecoder) != 0;
}
EXPORT_SYMBOL(TS2_Linux_Put_Online_Packet);                             /* line 1642 */

/* line 1652, .text+0x1888 */
int TS2_Linux_Put_Offline_Packet(struct buffer_addr_handle *bah)
{
    return ts2_put_to_free(bah, QueueCompleteOfflineDecoder) != 0;
}
EXPORT_SYMBOL(TS2_Linux_Put_Offline_Packet);                            /* line 1655 */

/* line 1667, .text+0x1cd8 */
int TS2_Linux_Get_Frame(struct buffer_addr_handle *bah, int timeout)
{
    return ts2_get(bah, timeout, QueueFreeFrame);
}
EXPORT_SYMBOL(TS2_Linux_Get_Frame);                                     /* line 1670 */

/* line 1674, .text+0xb88: the FPGA module takes (remove) or peeks at a completed frame */
int TS2_Fpga_Get_Frame(struct buffer **ppBuffer, int remove)
{
    *ppBuffer = remove ? ts2_bm_get(QueueCompleteFrame) : ts2_bm_get_ptr(QueueCompleteFrame);
    return *ppBuffer == NULL;
}
EXPORT_SYMBOL(TS2_Fpga_Get_Frame);                                      /* line 1678 */

/* line 1682, .text+0x3db4 */
int TS2_Fpga_Put_Frame(struct buffer *pBuffer)
{
    int retval = ts2_put(pBuffer, QueueFreeFrame);

    tasklet_hi_schedule(&g_devdata.dmaQueue.dmaTasklet);                /* line 1685 */
    return retval;
}
EXPORT_SYMBOL(TS2_Fpga_Put_Frame);                                      /* line 1689 */

/* line 1774, .text+0x930: give count buffers of the DMA area to queue qid */
static int ts2_linux_alloc(enum queue_id qid, int size, int count)
{
    struct buffer *pb;
    int lc;
    void *start;
    void *dma_start;
    enum buffer_type bt;

    switch (qid)
    {
    case QueueFreeFrame:
        start = g_devdata.dmaframe;
        dma_start = (void *)(TS2_DMA_PHYS + DMA_FRAME_OFFSET);
        bt = BufferTypeFrame;
        break;
    case QueueFreeOnlineDecoder:
        start = g_devdata.dmaonline;
        dma_start = (void *)(TS2_DMA_PHYS + DMA_ONLINE_OFFSET);
        bt = BufferTypeOnlinePacket;
        break;
    case QueueFreeOfflineDecoder:
        start = g_devdata.dmaoffline;
        dma_start = (void *)(TS2_DMA_PHYS + DMA_OFFLINE_OFFSET);
        bt = BufferTypeOfflinePacket;
        break;
    case QueueFreeIpData:
        start = g_devdata.dmaipdata;
        dma_start = (void *)(TS2_DMA_PHYS + DMA_IPDATA_OFFSET);
        bt = BufferTypeIpData;
        break;
    default:
        return -1;
    }

    for (lc = 0; lc < count; lc++)
    {
        pb = ts2_bm_get(QueueNone);
        if (pb == NULL)
            break;
        pb->buffer = (u8 *)start + lc * size;
        pb->dma_buffer = (dma_addr_t)((u8 *)dma_start + lc * size);
        pb->host_buffer = 0;
        pb->size = size;
        pb->buffertype = bt;
        ts2_bm_put(qid, pb);
    }
    return lc;
}

/* line 1839, .text+0x8a8 */
static int ts2_linux_free(enum queue_id qid)
{
    struct buffer *pb;

    while ((pb = ts2_bm_get(qid)) != NULL)
    {
        pb->buffertype = BufferTypeNone;
        pb->buffer = NULL;
        pb->dma_buffer = 0;
        pb->size = 0;
        ts2_bm_put(QueueNone, pb);
    }
    return 0;
}

/* line 1865, .text+0x5e4 */
int TS2_Linux_Query_Queue(enum queue_id queue, int *data)
{
    return ts2_bm_query_queue(queue, data);
}
EXPORT_SYMBOL(TS2_Linux_Query_Queue);                                   /* line 1870 */

/* line 1881, .text+0xb2c */
int TS2_Linux_Alloc_Frames(void)
{
    int ret = ts2_linux_alloc(QueueFreeFrame, FRAME_BUFFER_SIZE, TOTAL_FRAME_BUFFERS);

    if (ret != TOTAL_FRAME_BUFFERS)
        printk("TS2_Linux_Alloc_Frames(): returned %d, less than TOTAL_FRAME_BUFFERS\n", ret);
    return ret == TOTAL_FRAME_BUFFERS;
}
EXPORT_SYMBOL(TS2_Linux_Alloc_Frames);                                  /* line 1889 */

/* line 1899, .text+0x928 */
int TS2_Linux_Free_Frames(void)
{
    return ts2_linux_free(QueueFreeFrame);
}
EXPORT_SYMBOL(TS2_Linux_Free_Frames);                                   /* line 1902 */

/* line 1913, .text+0xae4. The Alloc_* functions for packets return the queue id on
 * success and 0 otherwise (value from the code; the expression form is INFERRED). */
int TS2_Linux_Alloc_IP_Data(void)
{
    return (ts2_linux_alloc(QueueFreeIpData, IP_DATA_SIZE, TOTAL_IP_DATA) == TOTAL_IP_DATA)
           ? QueueFreeIpData : 0;
}
EXPORT_SYMBOL(TS2_Linux_Alloc_IP_Data);                                 /* line 1919 */

/* line 1929, .text+0x920 */
int TS2_Linux_Free_IP_Data(void)
{
    return ts2_linux_free(QueueFreeIpData);
}
EXPORT_SYMBOL(TS2_Linux_Free_IP_Data);                                  /* line 1932 */

/* line 1943, .text+0xa9c */
int TS2_Linux_Alloc_Online_Packets(void)
{
    int ret = ts2_linux_alloc(QueueFreeOnlineDecoder, ONLINE_PACKET_SIZE, TOTAL_ONLINE_PACKETS);

    return (ret == TOTAL_ONLINE_PACKETS) ? QueueFreeOnlineDecoder : 0;
}
EXPORT_SYMBOL(TS2_Linux_Alloc_Online_Packets);                          /* line 1948 */

/* line 1958, .text+0x918 */
int TS2_Linux_Free_Online_Packets(void)
{
    return ts2_linux_free(QueueFreeOnlineDecoder);
}
EXPORT_SYMBOL(TS2_Linux_Free_Online_Packets);                           /* line 1961 */

/* line 1972, .text+0xa54 */
int TS2_Linux_Alloc_Offline_Packets(void)
{
    int ret = ts2_linux_alloc(QueueFreeOfflineDecoder, OFFLINE_PACKET_SIZE, TOTAL_OFFLINE_PACKETS);

    return (ret == TOTAL_OFFLINE_PACKETS) ? QueueFreeOfflineDecoder : 0;
}
EXPORT_SYMBOL(TS2_Linux_Alloc_Offline_Packets);                         /* line 1977 */

/* line 1987, .text+0x910 */
int TS2_Linux_Free_Offline_Packets(void)
{
    return ts2_linux_free(QueueFreeOfflineDecoder);
}
EXPORT_SYMBOL(TS2_Linux_Free_Offline_Packets);                          /* line 1990 */

/* line 1997, .text+0x21c8: queue a host<->card copy; runs in the dma tasklet */
int TS2_Linux_Queue_Dma(DmaBufferType type, FrameParams *pFrameParamsIn, u32 hostAddr, u32 dmaSize)
{
    FrameParams *pFrameParams;
    unsigned long flags;
    cycles_t timeDmaQueue;

    timeDmaQueue = get_cycles();                                        /* line 2002 */
    g_devdata.timeDmaQueue = timeDmaQueue;

    pFrameParams = &g_devdata.frameParamsList[g_devdata.frameParamsNext];
    g_devdata.frameParamsNext = (g_devdata.frameParamsNext + 1) % FRAME_PARAMS_LIST_SIZE;
    memcpy(pFrameParams, pFrameParamsIn, sizeof(FrameParams));

    spin_lock_irqsave(&g_devdata.dmaQueue.lock, flags);                 /* line 2015 */
    if (g_devdata.dmaQueue.count >= DMA_QUEUE_SIZE)
    {
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("TS2: %s: DROPPING DMA QUEUE REQUEST, QUEUE IS FULL! (count = %d)\n",
                   __func__, g_devdata.dmaQueue.count);
    }
    else
    {
        DmaEntry *pEntry = &g_devdata.dmaQueue.queue[g_devdata.dmaQueue.head];   /* line 2019 */
        enum queue_id qid;

        switch (type)
        {
        case DmaBufferType_OnlinePacket:    qid = QueueFreeOnlineDecoder;   break;
        case DmaBufferType_Frame:           qid = QueueFreeFrame;           break;
        case DmaBufferType_OfflinePacket:   qid = QueueFreeOfflineDecoder;  break;
        default:
            qid = QueueNone;
            if (TS2Dbg_verbosity & TS2DBG_DMA)
                printk("TS2: %s: UNKNOWN QUEUE TYPE (%d)!\n", __func__, type);
            break;
        }
        pEntry->qid = qid;
        pEntry->pFrameParams = pFrameParams;
        pEntry->hostAddr = hostAddr;
        pEntry->dmaSize = dmaSize;
        g_devdata.dmaQueue.head = (g_devdata.dmaQueue.head + 1) % DMA_QUEUE_SIZE;
        g_devdata.dmaQueue.count++;
    }
    spin_unlock_irqrestore(&g_devdata.dmaQueue.lock, flags);            /* line 2050 */

    tasklet_hi_schedule(&g_devdata.dmaQueue.dmaTasklet);                /* line 2055 */
    return 0;
}
EXPORT_SYMBOL(TS2_Linux_Queue_Dma);                                     /* line 2059 */

/* line 2063, .text+0x23b4: card address of the completed frame copied from hostAddr */
void *TS2_Linux_Get_Frame_Address(void *hostAddr)
{
    struct buffer_queue *bq = &s_buffer_queue_list[QueueCompleteFrame];
    unsigned long flags;
    struct buffer *pTstBuf;
    struct buffer *pBuffer = NULL;
    struct list_head *ptr;

    spin_lock_irqsave(&bq->lock, flags);                                /* line 2072 */
    list_for_each(ptr, &bq->queue)                                      /* line 2074 */
    {
        pTstBuf = list_entry(ptr, struct buffer, queue);
        if (pTstBuf->host_buffer == (dma_addr_t)hostAddr)
        {
            pBuffer = pTstBuf;
            break;
        }
    }
    spin_unlock_irqrestore(&bq->lock, flags);                           /* line 2086 */

    return pBuffer ? (void *)pBuffer->dma_buffer : NULL;
}
EXPORT_SYMBOL(TS2_Linux_Get_Frame_Address);                             /* line 2095 */

/* line 2111, .text+0x1ed8: copy between host_addr and the buffer whose card address is
 * bh->pa (qid is only range-checked) */
int TS2_Linux_Dma_Request(struct buffer_addr_handle *bh, enum queue_id qid, void *host_addr,
                          unsigned int dma_size)
{
    int i;
    struct buffer *pBuffer = NULL;
    unsigned long flags;
    int initiateDma;

    if (bh == NULL || bh->pa == NULL || qid > QueuePending || host_addr == NULL)
    {
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("TS2: %s: Sanity check failed\n", __func__);
        return 1;
    }

    for (i = 0; i < TOTAL_BUFFERS; i++)
    {
        if (s_buffer_list[i].dma_buffer == (dma_addr_t)bh->pa)
        {
            pBuffer = &s_buffer_list[i];
            break;
        }
    }
    if (pBuffer == NULL)
    {
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("TS2: %s: Buffer NOT found!; target address = 0x%p\n", __func__, bh->pa);
        return 1;
    }

    pBuffer->host_buffer = (dma_addr_t)host_addr;
    pBuffer->dma_trns_size = dma_size;
    ts2_bm_put(QueuePending, pBuffer);

    spin_lock_irqsave(&g_devdata.dmalock, flags);                       /* line 2168 */
    initiateDma = (g_devdata.dmaop == 0);
    spin_unlock_irqrestore(&g_devdata.dmalock, flags);                  /* line 2173 */
    if (initiateDma)
        ts2_initiate_dma();
    return 0;
}
EXPORT_SYMBOL(TS2_Linux_Dma_Request);                                   /* line 2185 */

/* line 2192, .text+0x1978 */
int TS2_Linux_Hmc_Read_Cmd(u32 channel, u32 timeoutMs, u32 *pBytesRead, u32 *pStatus)
{
    EHmcIStatus istatus;

    if (pBytesRead == NULL || pStatus == NULL)
        return EINVAL;  /* positive, as in the original */

    istatus = hmc_read_cmd(channel, timeoutMs, pBytesRead);
    if (istatus == HmcIStatus_Success)
        *pStatus = HmcStatus_Success;
    else if (istatus == HmcIStatus_Timeout)
        *pStatus = HmcStatus_Timeout;
    else
        *pStatus = HmcStatus_Failed;
    return 0;
}
EXPORT_SYMBOL(TS2_Linux_Hmc_Read_Cmd);                                  /* line 2209 */

/* line 2216, .text+0x18e8 */
int TS2_Linux_Hmc_Write_Rsp(u32 channel, void *pUserBuf, u32 bufLen, u32 *pStatus)
{
    EHmcIStatus istatus;

    if (pUserBuf == NULL || pStatus == NULL)
        return EINVAL;

    istatus = hmc_write_rsp(channel, pUserBuf, bufLen);
    if (istatus == HmcIStatus_Success)
        *pStatus = HmcStatus_Success;
    else
        *pStatus = HmcStatus_Failed;
    return 0;
}
EXPORT_SYMBOL(TS2_Linux_Hmc_Write_Rsp);                                 /* line 2231 */

/* line 2241, .text+0x3588: host -> card doorbell (UIC0 23) */
irqreturn_t ts2_irqhandler(int irq, void *devid)
{
    u32 idbval;
    u32 clearbits = 0;

    idbval = ioread32((u8 *)g_devdata.i2odma_start + I2O0_IDBEL);      /* line 2246 */
    if (TS2Dbg_verbosity & TS2DBG_DMA)
        printk("TS2: INTR idbval= 0x%08x\n", idbval);

    if (idbval & INBELL_MSGQ_INTR)
    {
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("TS2: Got MSGQ_INTR\n");
        msgq_handle_interrupt();
        clearbits |= INBELL_MSGQ_INTR;
    }

    if (idbval & INBELL_TEST_INTR)
    {
        printk("TS2: Got TEST INTR; sending intr back to Host...\n");
        {
            u32 val;                                                    /* line 2263 */

            val = ioread32((u8 *)g_devdata.cfgstart + PECFG_CMDSTATUS);
            printk("TS2: step1 CMDSTATUS = 0x%08x\n", val);
            val = ioread32((u8 *)g_devdata.i2odma_start + I2O0_IHIM);
            printk("TS2: I2O_IHIM = 0x%08x\n", val);
        }
        iowrite32(OUTBELL_TEST_INTR, (u8 *)g_devdata.i2odma_start + I2O0_IODB);   /* line 2270 */
        clearbits |= INBELL_TEST_INTR;
        {
            u32 val;                                                    /* line 2275 */

            val = ioread32((u8 *)g_devdata.cfgstart + PECFG_CMDSTATUS);
            printk("TS2: step2 CMDSTATUS = 0x%08x\n", val);
        }
    }

    if (idbval & INBELL_PPC_RESET)
    {
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("TS2: PPC Reset\n");
        clearbits |= INBELL_PPC_RESET;
    }

    if (idbval & INBELL_HMC_MESSAGE)
    {
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("TS2: INBELL_HMC_MESSAGE\n");
        hmc_handle_interrupt();
        clearbits |= INBELL_HMC_MESSAGE;
    }

    iowrite32(clearbits, (u8 *)g_devdata.i2odma_start + I2O0_IDBELC);  /* line 2297 */
    if (TS2Dbg_verbosity & TS2DBG_MSGQ)
        printk(KERN_ALERT "TS2: <== irqhandler\n");
    return IRQ_HANDLED;
}

/* line 2322, .text+0x2d04: DMA1 completion-status FIFO (UIC0 22), one per finished CDB */
irqreturn_t ts2_dma1_cs_fifo_irqhandler(int irq, void *devid)
{
    int i;
    u32 csl;
    u32 csh;
    dma_cdb_t *pcdb;
    unsigned long jiffTime;

    csl = ioread32((u8 *)g_devdata.i2odma_start + I2O_DMA1_CSFPL);     /* line 2330 */
    if (TS2Dbg_verbosity & TS2DBG_DMA)
        printk("TS2: csl=0x%08x\n", csl);
    if (csl & 4)
    {
        csh = ioread32((u8 *)g_devdata.i2odma_start + I2O_DMA1_CSFPH); /* line 2337 */
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("TS2: csh=0x%08x\n", csh);
    }

    /* NOTE: i2o_cdbs_phys[TOTAL_FRAME_BUFFERS] is one past the kzalloc'ed array */
    if (csl >= g_devdata.i2o_cdbs_phys[0] && csl < g_devdata.i2o_cdbs_phys[TOTAL_FRAME_BUFFERS])
    {
        i = (csl - g_devdata.i2o_cdbs_phys[0]) / sizeof(dma_cdb_t);
        pcdb = &g_devdata.i2o_cdbs[i];
        jiffTime = jiffies;
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("cdb and associated boardIndex=%d, pcdb=%p  -  S2 DMA delta time = %ld usec\n",
                   i, pcdb, 1000 * (jiffies - g_devdata.jiffTime));
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("brdIndex=%d, S2 DMA = %ld usec\n", i, 1000 * (jiffTime - g_devdata.jiffTime));
        g_devdata.jiffTime = jiffTime;
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("i2o_cdbs[%d].sg2u= 0x%08x\n", i, le32_to_cpu(pcdb->sg2u));             /* line 2354 */
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("i2o_cdbs[%d].sg2l= 0x%08x\n", i, le32_to_cpu(pcdb->sg2l));             /* line 2355 */
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("i2o_cdbs[%d].sg1u= 0x%08x\n", i, le32_to_cpu(pcdb->sg1u));             /* line 2356 */
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("i2o_cdbs[%d].sg1l= 0x%08x\n", i, le32_to_cpu(pcdb->sg1l));             /* line 2357 */
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("Message at 0x%08x cnt=0x%08x\n",                                         /* line 2358 */
                   le32_to_cpu(pcdb->sg2l), le32_to_cpu(pcdb->cnt));
    }
    if (TS2Dbg_verbosity & TS2DBG_DMA)
        printk("TS2: ts2_dma1_cs_fifo_irqhandler\n");

    if (--g_devdata.dma_pend == 0)
    {
        /* the last DMA of the batch: msgq_process_cmds may hand the messages on */
        jiffTime = jiffies;
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("S3 DMA = %ld usec\n", 1000 * (jiffies - g_devdata.jiffTime));
        g_devdata.jiffTime = jiffTime;
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("waking up dma_pend_waitq\n");
        wake_up_interruptible(&g_devdata.dma_pend_waitq);
    }
    return IRQ_HANDLED;
}

/* line 2382, .text+0x2ffc: I2O error (UIC 55) */
irqreturn_t ts2_i2o_error_irqhandler(int irq, void *devid)
{
    u32 v1, v2, v3;

    printk("TS2: ts2_i2o_error_irqhandler ERROR\n");
    v1 = ioread32((u8 *)g_devdata.i2odma_start + I2O0_ISTS);           /* line 2386 */
    v2 = ioread32((u8 *)g_devdata.i2odma_start + I2O0_ISEAT);          /* line 2387 */
    v3 = ioread32((u8 *)g_devdata.i2odma_start + I2O0_ISEAD);          /* line 2388 */
    printk("TS2: I2O_ERROR stat=0x%x  attr=0x%x  addr=0x%x\n", v1, v2, v3);
    iowrite32(v1, (u8 *)g_devdata.i2odma_start + I2O0_ISTS);           /* line 2391, write-1-to-clear */
    return IRQ_HANDLED;
}

/* line 2409, .text+0xbfc */
int ts2_linux_init(void)
{
    dma_addr_t dmaAddr;
    u32 hostBaseAddr;
    int i;
    u32 uvar32;
    u32 data;
    int ret;
    unsigned long jiffTime;

    g_devdata.dmaQueue.head = 0;
    g_devdata.dmaQueue.tail = 0;
    g_devdata.dmaQueue.count = 0;
    tasklet_init(&g_devdata.dmaQueue.dmaTasklet, ts2_dma_queue_tasklet, 0);
    memset(g_devdata.frameParamsList, 0, sizeof(g_devdata.frameParamsList));
    g_devdata.frameParamsNext = 0;

    g_devdata.pcie_window_base = ioremap64(TS2_PCIE_WINDOW_PHYS, TS2_PCIE_WINDOW_SIZE);
    if (g_devdata.pcie_window_base)
        printk("TS2: got shared memory for 128M pcie_window_base at virtual address: 0x%p\n",
               g_devdata.pcie_window_base);
    else
        printk("TS2: unable to get shared memory virtual address\n");

    g_devdata.vshm_base = ioremap64(TS2_VSHM_PHYS, TS2_VSHM_SIZE);
    if (g_devdata.vshm_base)
        printk("TS2: got shared memory (phys addr 0x%08x) virtual address: 0x%p\n",
               (u32)TS2_VSHM_PHYS, g_devdata.vshm_base);
    else
        printk("TS2: unable to get shared memory virtual address\n");

    g_devdata.cfgstart = ioremap64(TS2_PCIE_CFG_PHYS, TS2_PCIE_CFG_SIZE);
    if (g_devdata.cfgstart)
        printk("TS2: got virtual address for cfg space 0x%p\n", g_devdata.cfgstart);
    else
        printk("TS2: unable to get virtual address for cfg space\n");

    ts2pcie_proc_debug = create_proc_entry("driver/ts2pcie_debug", 0644, NULL);
    if (ts2pcie_proc_debug)
    {
        ts2pcie_proc_debug->owner = THIS_MODULE;
        ts2pcie_proc_debug->read_proc = ts2pcie_read_proc_debug;
        ts2pcie_proc_debug->write_proc = ts2pcie_write_proc_debug;
    }
    ts2pcie_proc_regs = create_proc_read_entry("driver/ts2_regs", 0644, NULL,   /* line 2471 */
                                               ts2pcie_read_proc_regs, NULL);

    g_devdata.i2odma_start = ioremap64(TS2_I2O_PHYS, TS2_I2O_SIZE);
    if (g_devdata.i2odma_start)
    {
        printk("TS2: i2o dma registers mapped at 0x%p\n", g_devdata.i2odma_start);
        iowrite32(0x000FF100, (u8 *)g_devdata.i2odma_start + I2O0_IIMCFG);     /* line 2492 */
        {
            u32 val;                                                            /* line 2506 */

            val = ioread32((u8 *)g_devdata.i2odma_start + I2O0_IHIM);
            printk("TS2: Initial I2O_IHIM = 0x%08x\n", val);
        }
        SDR_WRITE(TS2_SDR0_4300, SDR_READ(TS2_SDR0_4300) | TS2_SDR0_4300_SET);  /* line 2520 */
        SDR_WRITE(TS2_SDR0_03B1, SDR_READ(TS2_SDR0_03B1) & ~1);                 /* line 2524 */
    }
    else
    {
        printk("TS2: unable to remap i2o dma registers\n");
    }

    g_pcieintrbase = ioremap64(TS2_PCIE_INTR_PHYS, TS2_PCIE_INTR_SIZE);
    if (g_pcieintrbase)
    {
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("TS2: got pcie intr. handler registers virtual address: 0x%p\n", g_pcieintrbase);
        iowrite32(0, (u8 *)g_pcieintrbase + PEIH_MSIMAP);                       /* line 2546 */
        data = ioread32((u8 *)g_pcieintrbase + PEIH_MSIMAP);                    /* line 2547 */
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("TS2: PEIH_MSIMAP = 0x%08x after clear.\n", data);
        iowrite32(0x10000000, (u8 *)g_pcieintrbase + PEIH_MSIMAP);              /* line 2557 */
        data = ioread32((u8 *)g_pcieintrbase + PEIH_MSIMAP);                    /* line 2559 */
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("TS2: PEIH_MSIMAP = 0x%08x after config.\n", data);
    }
    else
    {
        printk("TS2: unable to get pcie intr. handler registers virtual address\n");
    }

    g_devdata.dmastart = ioremap64(TS2_DMA_PHYS, TS2_DMA_SIZE);
    if (g_devdata.dmastart)
    {
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("TS2: got dma buffers (phys addr 0x%08x) virtual address: 0x%p\n",
                   TS2_DMA_PHYS, g_devdata.dmastart);
        g_devdata.dmaframe = (u8 *)g_devdata.dmastart + DMA_FRAME_OFFSET;
        g_devdata.dmaonline = (u8 *)g_devdata.dmastart + DMA_ONLINE_OFFSET;
        g_devdata.dmaoffline = (u8 *)g_devdata.dmastart + DMA_OFFLINE_OFFSET;
        g_devdata.dmaipdata = (u8 *)g_devdata.dmastart + DMA_IPDATA_OFFSET;
    }
    else
    {
        printk("TS2: unable to get dma buffers virtual address\n");
    }
    memset(g_devdata.dmaframe, 0xAB, 0x80);

    for (i = 0; i <= QueueLast; i++)
    {
        INIT_LIST_HEAD(&s_buffer_queue_list[i].queue);                          /* line 2590 */
        s_buffer_queue_list[i].id = i;
        s_buffer_queue_list[i].count = 0;
        init_waitqueue_head(&s_buffer_queue_list[i].wq);
    }
    for (i = 0; i < TOTAL_BUFFERS; i++)
    {
        INIT_LIST_HEAD(&s_buffer_list[i].queue);                                /* line 2601 */
        s_buffer_list[i].pFrameParams = NULL;
        s_buffer_list[i].buffer = NULL;
        s_buffer_list[i].dma_buffer = 0;
        s_buffer_list[i].host_buffer = 0;
        s_buffer_list[i].size = 0;
        s_buffer_list[i].dma_trns_size = 0;
        s_buffer_list[i].buffertype = BufferTypeNone;
    }
    for (i = 0; i < TOTAL_BUFFERS; i++)
        ts2_bm_put(QueueNone, &s_buffer_list[i]);

    INIT_LIST_HEAD(&g_devdata.switchData.queue);                                /* line 2621 */
    hmc_init();
    ts2_init_imc();

    /* outbound window 0 -> host 0x10000000 until the first DMA moves it */
    hostBaseAddr = 0x10000000;
    iowrite32(0, (u8 *)g_devdata.cfgstart + PECFG_POM0LAH);                     /* line 2634 */
    iowrite32(hostBaseAddr, (u8 *)g_devdata.cfgstart + PECFG_POM0LAL);          /* line 2635 */
    g_devdata.hostBaseAddr = hostBaseAddr;
    iowrite32(0x12, (u8 *)g_devdata.i2odma_start + I2O0_ICTL);                  /* line 2639 */

    /* frame CDB ring: destination i = frame buffer i */
    g_devdata.i2o_cdbs_phys = kzalloc(TOTAL_FRAME_BUFFERS * sizeof(dma_addr_t), GFP_KERNEL);   /* line 2642 */
    g_devdata.i2o_cdbs = dma_alloc_coherent(NULL, TOTAL_FRAME_BUFFERS * sizeof(dma_cdb_t),     /* line 2643 */
                                            &dmaAddr, GFP_KERNEL);
    if (g_devdata.i2o_cdbs)
    {
        dma_cdb_t *pcdb = g_devdata.i2o_cdbs;                                   /* line 2646 */

        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("TS2: i2o_cdbs = 0x%p\n", g_devdata.i2o_cdbs);
        g_devdata.i2o_cdbs_rd = g_devdata.i2o_cdbs;
        g_devdata.i2o_cdbs_wr = g_devdata.i2o_cdbs;
        g_devdata.i2o_cdbs_end = &g_devdata.i2o_cdbs[TOTAL_FRAME_BUFFERS];
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("TS2: i2o_cdbs_end = 0x%p\n", g_devdata.i2o_cdbs_end);
        for (i = 0; i < TOTAL_FRAME_BUFFERS; i++)
        {
            pcdb->sg2u = 0;
            pcdb->sg2l = cpu_to_le32(TS2_DMA_PHYS + DMA_FRAME_OFFSET + i * FRAME_BUFFER_SIZE);  /* line 2657 */
            if (TS2Dbg_verbosity & TS2DBG_MSGQ)
                printk("TS2: i2o_cdbs[%d].sg2l= 0x%08x\n", i, le32_to_cpu(pcdb->sg2l));       /* line 2658 */
            pcdb->opc = DMA_CDB_OPC_MV_SG1_SG2;
            pcdb++;
            g_devdata.i2o_cdbs_phys[i] = dmaAddr;
            if (TS2Dbg_verbosity & TS2DBG_MSGQ)
                printk("TS2: dmaAddr = 0x%08x\n", dmaAddr);
            dmaAddr += sizeof(dma_cdb_t);
        }
    }
    else
    {
        printk("TS2: kzalloc for i2o_cdbs FAILED!");
    }

    /* offline decoder packet CDB ring */
    g_devdata.i2o_ofldec_cdbs_phys = kzalloc(TOTAL_OFFLINE_PACKETS * sizeof(dma_addr_t), GFP_KERNEL);  /* line 2676 */
    g_devdata.i2o_ofldec_cdbs = dma_alloc_coherent(NULL, TOTAL_OFFLINE_PACKETS * sizeof(dma_cdb_t),    /* line 2677 */
                                                   &dmaAddr, GFP_KERNEL);
    if (g_devdata.i2o_ofldec_cdbs)
    {
        dma_cdb_t *pcdb = g_devdata.i2o_ofldec_cdbs;                            /* line 2680 */

        printk("TS2: i2o_ofldec_cdbs = 0x%p\n", g_devdata.i2o_ofldec_cdbs);
        g_devdata.i2o_ofldec_cdbs_rd = g_devdata.i2o_ofldec_cdbs;
        g_devdata.i2o_ofldec_cdbs_wr = g_devdata.i2o_ofldec_cdbs;
        g_devdata.i2o_ofldec_cdbs_end = &g_devdata.i2o_ofldec_cdbs[TOTAL_OFFLINE_PACKETS];
        printk("TS2: i2o_ofldec_cdbs_end = 0x%p\n", g_devdata.i2o_ofldec_cdbs_end);
        for (i = 0; i < TOTAL_OFFLINE_PACKETS; i++)
        {
            pcdb->sg2u = 0;
            pcdb->sg2l = cpu_to_le32(TS2_DMA_PHYS + DMA_OFFLINE_OFFSET + i * OFFLINE_PACKET_SIZE); /* line 2691 */
            printk("TS2: i2o_ofldec_cdbs[%d].sg2l= 0x%08x\n", i, le32_to_cpu(pcdb->sg2l));     /* line 2692 */
            pcdb->opc = DMA_CDB_OPC_MV_SG1_SG2;
            g_devdata.i2o_ofldec_cdbs_phys[i] = dmaAddr;
            pcdb++;
            printk("TS2: dmaAddr = 0x%08x\n", dmaAddr);
            dmaAddr += sizeof(dma_cdb_t);
        }
    }
    else
    {
        printk("TS2: kzalloc for i2o_ofldec_cdbs FAILED!");
    }

    if (request_irq(TS2_DMA1_CS_FIFO_IRQ, ts2_dma1_cs_fifo_irqhandler, 0, "ts2_dma1", NULL))
        printk("TS2: DMA1_CS_FIFO_INTR handler register FAILED.\n");
    else
        printk("TS2: DMA1_CS_FIFO_INTR handler register OK.\n");

    if (request_irq(TS2_I2O_ERROR_IRQ, ts2_i2o_error_irqhandler, 0, "ts2_i2o_error", NULL))
        printk("TS2: I2O_ERROR_INTR handler register FAILED.\n");
    else
        printk("TS2: I2O_ERROR_INTR handler register OK.\n");

    ret = request_irq(TS2_DOORBELL_IRQ, ts2_irqhandler, 0, "ts2", NULL);
    if (ret)
    {
        printk("TS2: unable to register irq handler\n");
    }
    else
    {
        printk("TS2: irq handler register ok.\n");
        g_devdata.irq = TS2_DOORBELL_IRQ;
        iowrite32(0, (u8 *)g_devdata.i2odma_start + I2O0_IOPIM);                /* line 2759 */
        iowrite32(0xffffffff, (u8 *)g_devdata.i2odma_start + I2O0_IDBELC);      /* line 2765 */
        mtdcr(TS2_DCRN_UIC0_ER, mfdcr(TS2_DCRN_UIC0_ER) | TS2_UIC0_DOORBELL_BIT);   /* line 2769 */
    }

    /* register with dmaengine for the 440SPe ADMA (async_tx memcpy) */
    g_devdata.dmaclient.event_callback = dmaback;
    g_devdata.dmaop = 0;
    INIT_LIST_HEAD(&g_devdata.dmaclient.global_node);                           /* line 2779 */
    dma_async_client_register(&g_devdata.dmaclient);
    dma_async_client_chan_request(&g_devdata.dmaclient);

    {
        u32 val = ioread32((u8 *)g_devdata.cfgstart + PECFG_INTLNPN);           /* line 2788 */

        printk("TS2: INTLNPN = 0x%08x\n", val);
    }
    {
        u32 val;                                                                /* line 2794 */

        val = ioread32((u8 *)g_devdata.cfgstart + PECFG_CMDSTATUS);
        printk("TS2: CMDSTATUS = 0x%08x\n", val);
        val = ioread32((u8 *)g_devdata.i2odma_start + I2O0_IHIM);
        printk("TS2: I2O_IHIM = 0x%08x\n", val);
        val = ioread32((u8 *)g_devdata.cfgstart + PECFG_OMCAP);
        printk("TS2: OMCAP = 0x%08x\n", val);
        val = ioread32((u8 *)g_devdata.cfgstart + PECFG_ECCAPID);
        printk("TS2: ECCAPID = 0x%08x\n", val);
    }

    msgq_init();
    init_MUTEX(&g_devdata.semUsBuffer);                                         /* line 2806 */
    init_MUTEX(&g_devdata.semDsBuffer);                                         /* line 2807 */
    jiffTime = jiffies;
    g_devdata.jiffTime = jiffTime;

    printk("sizeof(TsiiFrameHeader) = 0x%x\n", sizeof(TsiiFrameHeader));
    g_devdata.majorDevNo = TS2PCIE_MAJOR;
    printk(KERN_ALERT "Installing '%s' device: %s - %s: using major=%d\n",
           "ts2pcie", __DATE__, __TIME__, g_devdata.majorDevNo);
    ret = register_chrdev(g_devdata.majorDevNo, "ts2pcie", &ts2pcie_remap_ops);
    if (ret < 0)
        printk(KERN_ERR "Failed register_chrdev ret = %d", ret);

    g_devdata.needCreditInit = 1;
    g_devdata.useDMA = 1;
    (void)uvar32;
    return 0;
}

/* line 2848, .text+0x3ec. NOTE: irqs 22 and 55, the character device and the PCIe window
 * mapping are not released (as in the original). */
int ts2_linux_cleanup(void)
{
    dma_async_client_unregister(&g_devdata.dmaclient);
    printk("TS2: cleanup: disable dma ok. \n");

    if (g_devdata.irq)
    {
        free_irq(g_devdata.irq, NULL);
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("TS2: irq handler unregistered. \n");
    }
    if (g_devdata.vshm_base)
    {
        iounmap(g_devdata.vshm_base);
        printk("TS2: cleanup: shared memory unmap ok. \n");
    }
    if (g_devdata.i2odma_start)
    {
        iounmap(g_devdata.i2odma_start);
        printk("TS2: cleanup: I2O registers unmap. \n");
    }
    if (g_devdata.dmastart)
    {
        iounmap(g_devdata.dmastart);
        printk("TS2: cleanup: dma buffers unmap ok. \n");
    }
    remove_proc_entry("driver/ts2pcie_debug", NULL);
    remove_proc_entry("driver/ts2_regs", NULL);
    if (g_devdata.cfgstart)
    {
        iounmap(g_devdata.cfgstart);
        printk("TS2: cleanup: cfg registers unmap and release. \n");
    }
    return 0;
}

/* line 2901, .text+0x1724 */
static int ts2_pcie_init(void)
{
    return ts2_linux_init() == 0 ? 0 : -1;
}

/* line 2906, .text+0x4f8 */
static void ts2_pcie_exit(void)
{
    ts2_linux_cleanup();
}

module_init(ts2_pcie_init);
module_exit(ts2_pcie_exit);
