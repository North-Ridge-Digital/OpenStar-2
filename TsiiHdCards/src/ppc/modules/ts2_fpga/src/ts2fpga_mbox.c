/*
 * ts2fpga_mbox.c - /dev/davinci (major 124): the FPGA mailbox used to boot-load the two
 * DM6467 DSPs of the decoder card (minor 0: live/online DSP, 2: offline DSP, 4: both).
 *
 * Reconstructed from ts2_fpga.ko (Linux 2.6.23, PowerPC 440SPe, gcc 4.2.2): DWARF names,
 * types and declaration lines, code from the disassembly (.text+0x3290 .. +0x40a4).
 *
 * Behaviour kept from the original, bugs included:
 *  - fpga_baseaddr is ts2fpga_dev_t.base[1], which nothing sets: every mailbox access
 *    goes to address 0 + offset.
 *  - open/close accept minor 4 although ppDevs[] has 4 entries; send_block reads
 *    ppDevs[4].block_number for the "both" transfer.
 *  - mbox_write_both writes two uninitialised words to mailboxes 1 and 3.
 *  - send_block dereferences the user buffer address directly.
 *  - send_iload_file advances the source address by the word count, not the byte count,
 *    between 8M-word blocks; a block that succeeds only on its third try still aborts.
 *  - get_load_cmd treats the DSP's 0xAAAA error code as a load request (0xAAxx).
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/string.h>
#include <asm/uaccess.h>

#include "ts2fpga.h"
#include "ts2fpga_mbox.h"

ts2fpga_mbox_driver_t g_mbox_driver;                                    /* line 36 */
int g_mbox_driver_inited;                                               /* line 37 */

static int ts2fpga_mbox_open(struct inode *pInode, struct file *pFile);
static int ts2fpga_mbox_close(struct inode *pInode, struct file *pFile);

static struct file_operations ts2fpga_mbox_remap_ops =                 /* line 44 */
{
    .owner = THIS_MODULE,
    .ioctl = ts2fpga_mbox_ioctl,
    .open = ts2fpga_mbox_open,
    .release = ts2fpga_mbox_close,
};

/* line 53, .text+0x35fc (gnu89 inline: inlined and also emitted) */
inline void FPGA_WRITE_PPC2DSP_REG(unsigned int x, unsigned int val)
{
    unsigned int ofs = g_mbox_driver.fpga_baseaddr + MBOX_PPC2DSP_DATA + x * 4;

    fpga_write_reg((unsigned int *)ofs, val);
}

/* line 60, .text+0x4070 */
inline unsigned int FPGA_READ_DSP2PPC_REG(unsigned int x)
{
    unsigned int ofs = g_mbox_driver.fpga_baseaddr + MBOX_DSP2PPC_DATA + x * 4;

    return fpga_read_reg((unsigned int *)ofs);
}

/* line 69, .text+0x402c */
inline unsigned int FPGA_READ_DSP2PPC_STS_REG(unsigned int x)
{
    unsigned int ofs;
    unsigned int result;
    unsigned int andval;

    ofs = g_mbox_driver.fpga_baseaddr + MBOX_DSP2PPC_STS;
    result = fpga_read_reg((unsigned int *)ofs);
    andval = 2 << x;
    return result & andval;
}

/* line 83, .text+0x3fe8 */
inline unsigned int FPGA_READ_PPC2DSP_STS_REG(int x)
{
    unsigned int ofs;
    unsigned int result;

    ofs = g_mbox_driver.fpga_baseaddr + MBOX_PPC2DSP_STS;
    result = fpga_read_reg((unsigned int *)ofs);
    return result & (1 << x);
}

/* line 95, .text+0x3fb8 */
inline unsigned int FPGA_READ_PPC2DSP_STS_REG_BOTH(void)
{
    unsigned int ofs;
    unsigned int result;

    ofs = g_mbox_driver.fpga_baseaddr + MBOX_PPC2DSP_STS;
    result = fpga_read_reg((unsigned int *)ofs);
    return result & MBOX_PPC2DSP_STS_BOTH;
}

/* line 108, .text+0x38b4: the waiting word, or -1 if there is none */
static int mbox_read_nonblock(int dsp_base)
{
    int result;

    if (FPGA_READ_DSP2PPC_STS_REG(dsp_base))
        result = FPGA_READ_DSP2PPC_REG(dsp_base);
    else
        result = -1;
    return result;
}

/* line 122, .text+0x3794: wait (forever) until the DSP took the last word, then write */
static int mbox_write(int dsp_base, unsigned int value)
{
    int result = 0;

    while (FPGA_READ_PPC2DSP_STS_REG(dsp_base))
        ;
    FPGA_WRITE_PPC2DSP_REG(dsp_base, value);
    return result;
}

/* line 133, .text+0x3740 */
void read_fpga_sts(unsigned int *p)
{
    int i;
    unsigned int *ofs = (unsigned int *)(g_mbox_driver.fpga_baseaddr + MBOX_FPGA_STS);

    for (i = 0; i < 4; i++)
        p[i] = fpga_read_reg(ofs++);
}

/* line 142, .text+0x35a8: write all four PPC -> DSP words */
inline void write_fpga_mbox(unsigned int *p)
{
    int i;
    unsigned int *ofs = (unsigned int *)(g_mbox_driver.fpga_baseaddr + MBOX_PPC2DSP_DATA);

    for (i = 0; i < 4; i++)
        fpga_write_reg(ofs++, p[i]);
}

/* line 151, .text+0x36c4: the same word to mailboxes 0 and 2 */
static int mbox_write_both(unsigned int value)
{
    int result = 0;
    unsigned int vals[4];

    while (FPGA_READ_PPC2DSP_STS_REG_BOTH())
        ;
    vals[0] = value;
    vals[2] = value;    /* vals[1] and vals[3] are left uninitialised (sic) */
    write_fpga_mbox(vals);
    return result;
}

/* line 165, .text+0x3630: poll up to 200000 times for a word from the DSP */
static int mbox_read(int dsp_base)
{
    int result;
    int t;
    int tries = 0;
    int tries2;

    do
    {
        tries++;
        t = FPGA_READ_DSP2PPC_STS_REG(dsp_base);
    } while (t == 0 && tries < MBOX_READ_TRIES);
    if (tries >= MBOX_READ_TRIES)
        return -1;

    result = FPGA_READ_DSP2PPC_REG(dsp_base);
    return result;
}

/* line 194, .text+0x3914: one block of the boot image: header {0xAABD, block number,
 * length in words}, the words, then the sum of everything after the 0xAABD; the DSP
 * answers 0xAAA0 (good) or 0xAAAA (bad). dsp_base 4 sends to mailboxes 0 and 2. */
static int send_block(unsigned long dsp_base, unsigned int addr, unsigned int len)
{
    unsigned int *p;
    int i;
    unsigned int check;
    int ch;
    int ch2;
    unsigned int blockdata[12];
    unsigned short blocklen;
    int blkcount;

    blockdata[0] = MBOX_CMD_BLOCK;
    blockdata[1] = g_mbox_driver.ppDevs[dsp_base].block_number;
    blockdata[2] = len;
    check = 0;
    for (i = 0; i < 3; i++)
    {
        if (i != 0)
            check += blockdata[i];
        if (dsp_base == MBOX_BOTH)
        {
            mbox_write_both(blockdata[i]);
            if (mbox_read_nonblock(0) == MBOX_RSP_ERROR || mbox_read_nonblock(2) == MBOX_RSP_ERROR)
                return -1;
        }
        else
        {
            mbox_write(dsp_base, blockdata[i]);
            if (mbox_read_nonblock(dsp_base) == MBOX_RSP_ERROR)
                return -1;
        }
    }

    printk("Start send block\n");
    p = (unsigned int *)addr;
    blkcount = 0;
    for (i = 0; i < len; i++)
    {
        if (dsp_base == MBOX_BOTH)
        {
            if (mbox_read_nonblock(0) == MBOX_RSP_ERROR || mbox_read_nonblock(2) == MBOX_RSP_ERROR)
                return -1;
            mbox_write_both(p[i]);
        }
        else
        {
            mbox_write(dsp_base, p[i]);
        }
        check += p[i];
        if (blkcount++ > 0x8000)
        {
            printk(KERN_ALERT "... at %d bytes\n", i * 4);
            blkcount = 0;
        }
    }

    if (dsp_base != MBOX_BOTH)
    {
        mbox_write(dsp_base, check);
        do
        {
            ch = mbox_read(dsp_base);
            printk("Read %04X after block\n", ch);
        } while (ch != MBOX_RSP_OK && ch != MBOX_RSP_ERROR);
        return ch;
    }

    mbox_write_both(check);
    do
    {
        ch = mbox_read(0);
        printk("Read %04X after block\n", ch);
    } while (ch != MBOX_RSP_OK && ch != MBOX_RSP_ERROR);
    do
    {
        ch2 = mbox_read(2);
        printk("Read %04X after block\n", ch);     /* sic: prints ch, not ch2 */
    } while (ch2 != MBOX_RSP_OK && ch2 != MBOX_RSP_ERROR);
    if (ch == MBOX_RSP_OK && ch2 == MBOX_RSP_OK)
        return ch;
    return MBOX_RSP_ERROR;
}

/* line 294 */
static inline int send_boot(unsigned long dsp_base)
{
    printk(KERN_ALERT "Sending boot command\n");
    mbox_write(dsp_base, MBOX_CMD_BOOT);
    return 0;
}

/* line 301: the whole image in blocks of at most 8M words, three tries per block */
static inline int send_iload_file(unsigned long dsp_base, unsigned int addr, unsigned int len)
{
    unsigned int count;
    unsigned int blksize;
    int ch;
    int retries;
    int ok;

    printk("Sending file at addr %08X len %08X\n", addr, len);
    len >>= 2;
    g_mbox_driver.ppDevs[dsp_base].block_number = 0;
    for (count = 0; count < len; count += blksize)
    {
        blksize = MBOX_BLOCK_WORDS;
        if (len < count + MBOX_BLOCK_WORDS)
            blksize = len - count;
        ok = 0;
        retries = 0;
        while (!ok)
        {
            retries++;
            ch = send_block(dsp_base, addr + count, blksize);  /* sic: words added to bytes */
            if (ch == MBOX_RSP_OK)
                ok = 1;
            else if (retries == 3)
                return -1;
        }
        g_mbox_driver.ppDevs[dsp_base].block_number++;
        if (retries > 2)
            return -1;
    }
    mbox_write(dsp_base, MBOX_CMD_END);
    return 0;
}

/* line 343: the same image to the live and the offline DSP at once */
static inline int send_iload_file_both(unsigned int addr, unsigned int len)
{
    unsigned int count;
    unsigned int blksize;
    int ch;
    int retries;
    int ok;

    printk("Sending file at addr %08X len %08X to Live and Offline Decoders\n", addr, len);
    len >>= 2;
    g_mbox_driver.ppDevs[0].block_number = 0;
    g_mbox_driver.ppDevs[2].block_number = 0;
    for (count = 0; count < len; count += blksize)
    {
        blksize = MBOX_BLOCK_WORDS;
        if (len < count + MBOX_BLOCK_WORDS)
            blksize = len - count;
        ok = 0;
        retries = 0;
        while (!ok)
        {
            retries++;
            ch = send_block(MBOX_BOTH, addr + count, blksize);
            if (ch == MBOX_RSP_OK)
                ok = 1;
            else if (retries == 3)
                return -1;
        }
        g_mbox_driver.ppDevs[0].block_number++;
        g_mbox_driver.ppDevs[2].block_number++;
        if (retries > 2)
            return -1;
    }
    mbox_write(0, MBOX_CMD_END);
    mbox_write(2, MBOX_CMD_END);
    return 0;
}

/* line 390, .text+0x3800: 1 = the DSP asks for the image (acknowledged with 0xAACC),
 * -1 = nothing within 200000 polls, 0 = anything else */
int get_load_cmd(unsigned long dsp_base)
{
    int ch;
    unsigned short ch2;

    ch = mbox_read(dsp_base);
    if (ch == -1)
        return -1;
    ch2 = ch;
    if ((ch2 & MBOX_REQ_MASK) == MBOX_REQ_LOAD)
    {
        mbox_write(dsp_base, MBOX_ACK_LOAD);
        return 1;
    }
    if (ch == MBOX_RSP_ERROR)     /* never reached: 0xAAAA matches 0xAAxx above */
    {
        mbox_write(dsp_base, MBOX_ACK_ERROR);
        return 0;
    }
    return 0;
}

/* line 415 */
static inline int perform_file_transfer(unsigned long dsp_base, unsigned int addr,
                                        unsigned int len)
{
    int ret;

    printk(KERN_ALERT "Trying file transfer\n");
    while ((ret = get_load_cmd(dsp_base)) != -1)
    {
        if (ret == 1)
        {
            printk(KERN_ALERT "Got send request.. sending file\n");
            return send_iload_file(dsp_base, addr, len);
        }
    }
    return ret;
}

/* line 436 */
static inline int perform_file_transfer_both(unsigned int addr, unsigned int len)
{
    int ret;

    printk(KERN_ALERT "Trying file transfer on Live\n");
    while ((ret = get_load_cmd(0)) != -1)
    {
        if (ret == 1)
        {
            printk(KERN_ALERT "Trying file transfer on Offline\n");
            while ((ret = get_load_cmd(2)) != -1)
            {
                if (ret == 1)
                {
                    printk(KERN_ALERT "Got send request.. sending file\n");
                    return send_iload_file_both(addr, len);
                }
            }
            return ret;
        }
    }
    return ret;
}

/* line 465, .text+0x3394 */
static int ts2fpga_mbox_open(struct inode *pInode, struct file *pFile)
{
    int ch = MINOR(pInode->i_rdev);

    if ((unsigned int)ch > 4)   /* sic: ppDevs[] has 4 entries */
    {
        printk("No such device\n");
        return -1;
    }
    printk("Opening device %d\n", ch);
    printk("winpc-open: open_cnt %d\n", g_mbox_driver.ppDevs[ch].open_cnt);
    if (g_mbox_driver.ppDevs[ch].open_cnt)
        printk("%s: Device already open (open count %d)\n", __func__,
               g_mbox_driver.ppDevs[ch].open_cnt);
    g_mbox_driver.ppDevs[ch].open_cnt++;
    return 0;
}

/* line 491, .text+0x3310 */
static int ts2fpga_mbox_close(struct inode *pInode, struct file *pFile)
{
    int ch = MINOR(pInode->i_rdev);

    if ((unsigned int)ch > 4)
    {
        printk("No such %d device\n", ch);
        return -1;
    }
    printk("Closing device %d\n", ch);
    g_mbox_driver.ppDevs[ch].open_cnt--;
    return 0;
}

/* line 512, .text+0x3520: /proc/mboxstatus */
static int ts2fpga_mbox_read_proc(char *pBuf, char **ppStart, off_t offset, int count,
                                  int *pEOF, void *pData)
{
    char header[128] = "MP4050 FPGA Mailbox Driver";
    int length;

    sprintf(pBuf, "\n%s  %s - %s\n", header, __DATE__, __TIME__);
    length = strlen(pBuf);
    *pEOF = 1;
    return length;
}

/* line 527, .text+0x3c08: always returns 0 once the command is accepted */
int ts2fpga_mbox_ioctl(struct inode *inode, struct file *filp, unsigned int cmd,
                       unsigned long arg)
{
    unsigned int *p;
    int err = 0;
    ts2fpga_buf_mbox_params slaveParams;
    int slave;

    if (_IOC_TYPE(cmd) != MP4050MBOX_IOC_MAGIC)
        return -ENOTTY;
    if (_IOC_NR(cmd) > MP4050MBOX_IOC_MAXNR)
        return -ENOTTY;

    if (_IOC_DIR(cmd) & _IOC_READ)
        err = !access_ok(VERIFY_WRITE, (void *)arg, _IOC_SIZE(cmd));
    if (err == 0 && (_IOC_DIR(cmd) & _IOC_WRITE))
        err = !access_ok(VERIFY_READ, (void *)arg, _IOC_SIZE(cmd));
    if (err)
        return -EFAULT;

    slave = MINOR(inode->i_rdev);
    switch (cmd)
    {
    case MP4050MBOX_LOAD_FILE:
        copy_from_user(&slaveParams, (void *)arg, sizeof(ts2fpga_buf_mbox_params));
        if (slave == MBOX_BOTH)
            perform_file_transfer_both(slaveParams.bufferPtr, slaveParams.byteCount);
        else
            perform_file_transfer(slave, slaveParams.bufferPtr, slaveParams.byteCount);
        break;

    case MP4050MBOX_BOOT:
        if ((unsigned int)slave <= 3)
            send_boot(slave);
        break;

    case MP4050MBOX_VERSION:
        printk(KERN_ALERT "MP4050MBOX version: %1d.%02d\n", 1, 0);
        break;
    }
    return 0;
}

/* line 614 */
static inline void ts2fpga_mbox_remove_device(void)
{
    g_mbox_driver.probeCount--;
    unregister_chrdev(g_mbox_driver.majorDevNo, MBOX_NAME);
    printk(KERN_ALERT "Uninstalled '%s' device\n", MBOX_NAME);
    remove_proc_entry("mboxstatus", NULL);
}

/* line 629, .text+0x3448: called by ts2fpga_init_device with pDev->base[1] (always 0) */
int ts2fpga_mbox_init(unsigned int fpga_baseaddr)
{
    int ret;

    memset(&g_mbox_driver, 0, sizeof(g_mbox_driver));
    g_mbox_driver.majorDevNo = MBOX_MAJOR;
    g_mbox_driver.devCount = MBOX_NUM_DEVS;
    g_mbox_driver.fpga_baseaddr = fpga_baseaddr;
    printk(KERN_ALERT "Installing '%s' device: %s - %s: using major=%d\n", MBOX_NAME,
           __DATE__, __TIME__, g_mbox_driver.majorDevNo);
    g_mbox_driver.fpga_baseaddr = fpga_baseaddr;
    ret = register_chrdev(g_mbox_driver.majorDevNo, MBOX_DEV_NAME, &ts2fpga_mbox_remap_ops);
    create_proc_read_entry("mboxstatus", 0, NULL, ts2fpga_mbox_read_proc, NULL);
    g_mbox_driver_inited = 1;
    return 0;
}

/* line 671, .text+0x3290 */
int ts2fpga_mbox_shutdown(void)
{
    if (g_mbox_driver_inited)
        ts2fpga_mbox_remove_device();
    return 0;
}
