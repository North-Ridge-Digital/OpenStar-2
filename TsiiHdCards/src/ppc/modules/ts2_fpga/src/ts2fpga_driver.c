/*
 * ts2fpga_driver.c - "TS2 FPGA Driver": the decoder card's video/audio blender FPGA
 * (Xilinx, PCI 10EE:0007, registers at 0xFE000000) and its per-frame pipeline.
 *
 * Reconstructed from ts2_fpga.ko (Linux 2.6.23, PowerPC 440SPe, gcc 4.2.2): DWARF names,
 * types and declaration lines, code from the disassembly (.text+0x0 .. +0x2a68).
 *
 * Data flow: tsii.x writes FPGA_OPCODE messages to /dev/ts2fpga (FPGA_FRAME_SEND_CMD: a
 * rendered frame in one of the 30 9-MB frame buffers ts2_pcie.ko receives from the host;
 * FPGA_SET_DFLTS_CMD: the default input source). fpga_thread wakes on every frame
 * interrupt (IRQ 91), picks the queued frame whose renderedVitc is due for the board
 * timecode, programs the DMA/resizer/mixer/switcher registers for it and returns
 * messages to tsii.x through read(): FPGA_FRAME_REQ_CMD (one per free pipeline slot),
 * PPC_FRAME_FREE_CMD (frame buffer done) and a BLENDER_VITC_CMD per frame.
 *
 * Behaviour kept from the original, bugs included (see docs/ts2_fpga.md):
 *  - ts2fpga_remove_device unmaps the registers only when fpgaBaseVirt is NULL.
 *  - ts2fpga_write copies any count into the 4 KB downstream buffer.
 *  - ts2fpga_exit_module removes /proc/driver/ts2fpga_sim, which is never created.
 *  - request_irq gets ts2fpga_isr itself as dev_id; IRQ 91 is hard-coded.
 *  - base[] is never filled in, so the mailbox driver gets base address 0.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/interrupt.h>
#include <linux/poll.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/wait.h>
#include <linux/jiffies.h>
#include <linux/pci.h>
#include <asm/io.h>
#include <asm/uaccess.h>
#include <asm/semaphore.h>

#include "ts2fpga.h"
#include "ts2fpga_ioctl.h"
#include "ts2fpga_mbox.h"
#include "TwcVitc.h"

MODULE_AUTHOR("TWC");                                                   /* line 2698 */
MODULE_LICENSE("GPL");                                                  /* line 2699 */
MODULE_DESCRIPTION("TS2 FPGA Driver");                                  /* line 2700 */

int g_driver_inited;                                                    /* line 68 */
int current_framerate = 29;     /* line 69; never changed (setup_framerate ignores it) */

ts2fpga_driver_t g_driver;                                              /* line 71 */

static DEFINE_SPINLOCK(fpga_lock);                                      /* line 73 */

static struct proc_dir_entry *ts2fpga_proc_debug;                       /* line 75 */

static int ts2fpga_init_device(struct pci_dev *pPciDev, const struct pci_device_id *pPCIDevID);
static void ts2fpga_remove_device(struct pci_dev *pPciDev);

static struct pci_device_id ts2fpga_pci_tbl[] =                         /* line 88 */
{
    { TS2FPGA_VENDOR_ID, TS2FPGA_DEVICE_ID, PCI_ANY_ID, PCI_ANY_ID, },
    { 0, }
};

static struct pci_driver ts2fpga_driver =                               /* line 94 */
{
    .name = TS2FPGA_NAME,
    .id_table = ts2fpga_pci_tbl,
    .probe = ts2fpga_init_device,
    .remove = ts2fpga_remove_device,
};

static struct file_operations ts2fpga_remap_ops =                      /* line 102 */
{
    .owner = THIS_MODULE,
    .read = ts2fpga_read,
    .write = ts2fpga_write,
    .poll = ts2fpga_poll,
    .ioctl = ts2fpga_ioctl,
    .open = ts2fpga_open,
    .release = ts2fpga_close,
};

/* 440SPe GPIO0 (output and tri-state registers); bit 0x20 drives the frame-rate select */
#define GPIO0_PHYS              0x4F0000700ULL  /* INFERRED name */
#define GPIO_SYNC_BIT           0x20

/* line 136 */
static inline void write_gpio_syncreg(unsigned int syncvalue)
{
    unsigned int outp;
    unsigned int invalue;
    void *gpio_base;

    gpio_base = ioremap64(GPIO0_PHYS, 0x100);
    invalue = in_be32((unsigned int *)gpio_base);
    outp = (invalue & ~GPIO_SYNC_BIT) | syncvalue;
    out_be32((unsigned int *)gpio_base, outp);
    invalue = in_be32((unsigned int *)gpio_base + 1);
    out_be32((unsigned int *)gpio_base + 1, invalue | GPIO_SYNC_BIT);
    iounmap(gpio_base);
}

/* line 163, .text+0x2464: 30 = 30 fps, otherwise 29.97 */
void setup_framerate(unsigned int frame_rate)
{
    write_gpio_syncreg(frame_rate == 30 ? GPIO_SYNC_BIT : 0);
    printk("Frame Rate set to %d\n", frame_rate);
}

/* line 170, .text+0x0: 32-bit little-endian register read */
unsigned int fpga_read_reg(unsigned int *addr)
{
    volatile unsigned int *a = addr;
    unsigned int v = *a;

    return (v << 24) + (v >> 24) + ((v >> 8) & 0xFF00) + ((v << 8) & 0xFF0000);
}

/* line 177, .text+0x24: 32-bit little-endian register write */
void fpga_write_reg(unsigned int *addr, unsigned int data)
{
    volatile unsigned int *a = addr;

    *a = (data << 24) + (data >> 24) + ((data >> 8) & 0xFF00) + ((data << 8) & 0xFF0000);
}

/* line 187, .text+0x48: registers are 16 bits on a 32-bit stride.
 * noinline: out of line in the original, gcc 14 would inline it into its two callers */
static noinline void fpga_reg_block_read(ts2fpga_dev_t *pDev, u32 startReg, u16 *pStruct, u32 numBytes)
{
    u16 *pRegs = pDev->fpgaBaseVirt + startReg * 2;
    int numRegs = numBytes / 2;

    while (numRegs--)
    {
        *pStruct++ = *pRegs;
        pRegs += 2;
    }
}

/* line 208, .text+0x78 */
static void fpga_reg_block_write(ts2fpga_dev_t *pDev, u32 startReg, u16 *pStruct, u32 numBytes)
{
    u16 *pRegs = pDev->fpgaBaseVirt + startReg * 2;
    int numRegs = numBytes / 2;

    while (numRegs--)
    {
        *pRegs = *pStruct++;
        pRegs += 2;
    }
}

/* line 226 */
static inline void fpga_init_globalRegs(ts2fpga_dev_t *pDev)
{
    fpgaGlobalSysRegs_t *pRegs = &pDev->regs.globalRegs;

    printk("fpga_init_globalRegs\n");
    pRegs->sysCtrlReg = 15;
    pRegs->rev0 = 0;
    pRegs->rev1 = 0;
    pRegs->irqClear = 0;
    pRegs->irqEnable = 0;
    pRegs->audioConf0 = 0;
    pRegs->audioConf1 = 0;
    pRegs->testReg = 0;
    pRegs->audioPer = 1545;
    pRegs->audioSrc = 0;
    pRegs->nielsenPPCUart = 3;
    pRegs->audioDly = 0;
    pRegs->numMisses = 0;
    pRegs->numHits = 0;
    pRegs->onlineFpgaInt = 3;
    pRegs->offlineFpgaInt = 0;
}

/* line 257 */
static inline void fpga_init_sysTimingRegs(ts2fpga_dev_t *pDev)
{
    fpgaSysTimingRegs_t *pRegs = &pDev->regs.sysTimingRegs;

    memset(pRegs, 0, sizeof(fpgaSysTimingRegs_t));
    pRegs->activeSrc = 2;       /* online decoder */
    pRegs->vitcSource = 2;
    pRegs = &pDev->defaultRegs.sysTimingRegs;
    memset(pRegs, 0, sizeof(fpgaSysTimingRegs_t));
    pRegs->activeSrc = 2;
    pRegs->vitcSource = 2;
}

/* line 278 */
static inline void fpga_init_dmaRegs(ts2fpga_dev_t *pDev)
{
    fpgaDmaRegs_t *pRegs = &pDev->regs.dmaRegs;

    pRegs->audioDmaAddrH = 0;
    pRegs->audioDmaAddrL = 0;
    pRegs->audioDmaSize = 0;
    pRegs->audioDmaCmd = 0;
    pRegs->videoDmaAddrH = 0;
    pRegs->videoDmaAddrL = 0;
    pRegs->videoDmaCmd = 0;
    pRegs->videoDmaSize = 0;
}

/* line 289 */
static inline void fpga_init_audioMixerRegs(ts2fpga_dev_t *pDev)
{
    int i;
    fpgaAudioMixerRegs_t *pRegs = &pDev->regs.audioMixerRegs;

    memset(pRegs, 0, sizeof(fpgaAudioMixerRegs_t));
    for (i = 0; i < 6; i++)
        pRegs->liveDecCoeff[i] = 255;
    pRegs->mixOn = 0;
}

/* line 303 */
static inline void fpga_init_resizerRegs(ts2fpga_dev_t *pDev)
{
    fpgaResizerRegs_t *pRegs = &pDev->regs.resizerRegs;

    memset(pRegs, 0, sizeof(fpgaResizerRegs_t));
    pRegs->vHeight = 540;               /* one 1080i field */
    pRegs->hWidth = 1920;
    pRegs->vPeriod = 4096;              /* 1.0 in 4.12 fixed point */
    pRegs->hPeriod = 4096;
    pRegs->vConstant = 8503;
    pRegs->translatePixelStart = 274;
    pRegs->translateBlendStart = 266;
    pRegs->translateLineStart = 21;
    pRegs->blendCmd = 21;
    pRegs->blendLanes = 57;
    pRegs->pad0 = 0;
    pRegs->pad1 = 0;
    pRegs->pad2 = 0;
    pRegs->pad3 = 0;
    pRegs->defaultYCb = 64;             /* black */
    pRegs->defaultCb = 512;
    pRegs->defaultYCr = 64;
    pRegs->defaultCr = 512;
}

/* line 333 */
static inline void fpga_init_diagRegs(ts2fpga_dev_t *pDev)
{
    fpgaDiagRegs_t *pRegs = &pDev->regs.diagRegs;

    pRegs->ddrTestCmd = 0;
    pRegs->pad = 0;
    pRegs->ddrEcountHi = 0;
    pRegs->ddrEcountLo = 0;
}

/* line 342 */
static inline void fpga_init_all_regs(ts2fpga_dev_t *pDev)
{
    fpga_init_globalRegs(pDev);
    fpga_init_sysTimingRegs(pDev);
    fpga_init_dmaRegs(pDev);
    fpga_init_audioMixerRegs(pDev);
    fpga_init_resizerRegs(pDev);
    fpga_init_diagRegs(pDev);
}

/* line 353 */
static inline void fpga_write_all_regs(ts2fpga_dev_t *pDev)
{
    printk("FPGA: writing SOME of the global sys regs\n");
    fpga_reg_block_write(pDev, FPGA_GLOBAL_REGS, &pDev->regs.globalRegs.sysCtrlReg, 0x10);
    fpga_reg_block_write(pDev, FPGA_ONLINE_INT_REG, &pDev->regs.globalRegs.onlineFpgaInt, 4);
    printk("FPGA: writing sys timing regs\n");
    fpga_reg_block_write(pDev, FPGA_SYS_TIMING_REGS, &pDev->regs.sysTimingRegs.activeSrc,
                         sizeof(fpgaSysTimingRegs_t));
    printk("FPGA: writing dma regs\n");
    fpga_reg_block_write(pDev, FPGA_DMA_REGS, &pDev->regs.dmaRegs.audioDmaAddrH,
                         sizeof(fpgaDmaRegs_t));
    printk("FPGA: writing audio mixer regs\n");
    fpga_reg_block_write(pDev, FPGA_AUDIO_MIXER_REGS, pDev->regs.audioMixerRegs.hostCoeff,
                         sizeof(fpgaAudioMixerRegs_t));
    printk("FPGA: writing resizer regs\n");
    fpga_reg_block_write(pDev, FPGA_RESIZER_REGS, &pDev->regs.resizerRegs.vHeight,
                         sizeof(fpgaResizerRegs_t));
    printk("FPGA: writing diag regs\n");
    fpga_reg_block_write(pDev, FPGA_DIAG_REGS, &pDev->regs.diagRegs.ddrTestCmd,
                         sizeof(fpgaDiagRegs_t));
}

/* line 385, .text+0x25c: the frame interrupt (IRQ 91) */
static irqreturn_t ts2fpga_isr(int irq, void *pDevID, struct pt_regs *pRegs)
{
    ts2fpga_dev_t *pDev = g_driver.ppDevs[0];

    if (pDev == NULL || pDev->open_cnt == 0)
    {
        printk("FPGA: unexpected Interrupt\n");
        return IRQ_HANDLED;
    }

    fpga_reg_block_read(pDev, FPGA_GLOBAL_REGS, &pDev->regs.globalRegs.sysCtrlReg,
                        sizeof(fpgaGlobalSysRegs_t));
    if (pDev->regs.globalRegs.irqClear & ~pDev->regs.globalRegs.irqEnable)
    {
        printk("FPGA IRQ not ours? irqClear=0x%x irqEnable=0x%x ",
               pDev->regs.globalRegs.irqClear, pDev->regs.globalRegs.irqEnable);
        return IRQ_NONE;
    }

    fpga_reg_block_read(pDev, FPGA_SYS_TIMING_REGS, &pDev->regs.sysTimingRegs.activeSrc,
                        sizeof(fpgaSysTimingRegs_t));
    /* acknowledge: write the pending bits back, then clear */
    fpga_reg_block_write(pDev, FPGA_IRQ_CLEAR_REG, &pDev->regs.globalRegs.irqClear, 2);
    pDev->regs.globalRegs.irqClear = 0;
    fpga_reg_block_write(pDev, FPGA_IRQ_CLEAR_REG, &pDev->regs.globalRegs.irqClear, 2);

    /* after open: seed the PPC timecode from the board timecode (load bit 0x40), then
     * drop the load bit on the next interrupt */
    if (pDev->seedFpgaVitcState == 1)
    {
        if (pDev->regs.sysTimingRegs.sysTcHrs != 0)
        {
            pDev->regs.sysTimingRegs.ppcTcFrm = pDev->regs.sysTimingRegs.sysTcFrm;
            pDev->regs.sysTimingRegs.ppcTcSec = pDev->regs.sysTimingRegs.sysTcSec;
            pDev->regs.sysTimingRegs.ppcTcMin = pDev->regs.sysTimingRegs.sysTcMin;
            pDev->regs.sysTimingRegs.ppcTcHrs = pDev->regs.sysTimingRegs.sysTcHrs | 0x40;
            fpga_reg_block_write(pDev, FPGA_PPC_TC_REGS, &pDev->regs.sysTimingRegs.ppcTcFrm, 8);
            pDev->seedFpgaVitcState = 2;
        }
    }
    else if (pDev->seedFpgaVitcState == 2)
    {
        pDev->regs.sysTimingRegs.ppcTcFrm = pDev->regs.sysTimingRegs.sysTcFrm;
        pDev->regs.sysTimingRegs.ppcTcSec = pDev->regs.sysTimingRegs.sysTcSec;
        pDev->regs.sysTimingRegs.ppcTcMin = pDev->regs.sysTimingRegs.sysTcMin;
        pDev->regs.sysTimingRegs.ppcTcHrs = pDev->regs.sysTimingRegs.sysTcHrs & 0x1F;
        fpga_reg_block_write(pDev, FPGA_PPC_TC_REGS, &pDev->regs.sysTimingRegs.ppcTcFrm, 8);
        pDev->seedFpgaVitcState = 0;
    }

    pDev->ints_received++;
    pDev->fpga_irq_cond = 1;
    pDev->cond = 1;
    wake_up_interruptible_all(&pDev->intQ);
    return IRQ_HANDLED;
}

/* line 470, .text+0x2204 */
int ts2fpga_open(struct inode *pInode, struct file *pFile)
{
    int ch;
    int irq;
    unsigned char configByte;
    ts2fpga_dev_t *pDev;

    ch = MINOR(pInode->i_rdev);
    if (ch != 0)
    {
        printk(KERN_ERR "ts2fpga_open: No such device\n");
        return -1;
    }
    pDev = g_driver.ppDevs[0];
    printk("fpga-open: open_cnt %d\n", pDev->open_cnt);
    if (pDev->open_cnt)
    {
        printk(KERN_ERR "ts2fpga_open: Device already open\n");
        return -1;
    }

    pDev->slave_bytes_read = 0;
    pDev->ints_received = 0;
    pDev->ints_seen = 0;
    pDev->ints_tmo = 0;
    pDev->slave_bytes_written = 0;
    pDev->open_cnt++;
    pDev->seedFpgaVitcState = 1;
    pDev->prevVitc = 0xFFFFFFFF;

    pci_read_config_byte(pDev->p_pci_dev, PCI_INTERRUPT_LINE, &configByte);
    printk(KERN_INFO "%s: irq %i\n", TS2FPGA_NAME, configByte);
    irq = TS2FPGA_IRQ;
    printk(KERN_ALERT "%s: PCI_INTERRUPT_LINE irq = %i: using %d\n", TS2FPGA_NAME, configByte,
           irq);
    if (request_irq(irq, ts2fpga_isr, IRQF_SHARED | IRQF_DISABLED, TS2FPGA_NAME, ts2fpga_isr))
    {
        printk(KERN_INFO "%s: can't get assigned irq %i\n", TS2FPGA_NAME, irq);
    }
    else
    {
        printk("request_irq worked\n");
        pDev->IRQLine = irq;
        pDev->fpga_interrupt_min = 0xFFFFFFFF;
        pDev->fpga_interrupt_max = 0;
        pDev->regs.globalRegs.irqEnable = 1;
        printk("calling fpga_reg_block_write\n");
        fpga_write_all_regs(pDev);
        printk(KERN_ALERT "%s: activated ISR routine\n", __func__);
    }
    return 0;
}

/* line 560, .text+0x2174 */
int ts2fpga_close(struct inode *pInode, struct file *pFile)
{
    int ch;
    int irq;
    ts2fpga_dev_t *pDev;

    ch = MINOR(pInode->i_rdev);
    if (ch != 0)
    {
        printk("No such %d device\n", ch);
        return -1;
    }
    pDev = g_driver.ppDevs[0];
    printk("fpga-close: open_cnt %d\n", pDev->open_cnt);
    irq = pDev->IRQLine;
    if (irq > 0)
        free_irq(irq, ts2fpga_isr);
    pDev->open_cnt--;
    pDev->IRQLine = -1;
    return 0;
}

/* line 595, .text+0x2500: hand all queued upstream messages to tsii.x in one read */
ssize_t ts2fpga_read(struct file *filp, char *buf, size_t count, loff_t *f_pos)
{
    int avail;
    ts2fpga_dev_t *pDev = g_driver.ppDevs[0];

    if (wait_event_interruptible(pDev->usWaitq, pDev->availUsBuffer != 0))
        return -ERESTARTSYS;

    if ((size_t)pDev->availUsBuffer > count)
    {
        printk("ts2fpga_read request %d too small, should be %d. current count is %d bytes\n",
               count, TS2FPGA_US_BUFFER_LEN, pDev->availUsBuffer);
        return 0;
    }

    if (down_interruptible(&pDev->availUsBufferSem))
        return -ERESTARTSYS;
    avail = pDev->availUsBuffer;
    copy_to_user(buf, pDev->pUsBuffer, avail);
    pDev->availUsBuffer = 0;
    up(&pDev->availUsBufferSem);
    return avail;
}

/* line 625, .text+0x940: parse the messages tsii.x wrote */
void process_msgq_cmds(ts2fpga_dev_t *pDev, void *tmpbuf, uint count)
{
    PTsiiMsgHeader pMsgHdr;
    uint curr = 0;

    while (curr < count)
    {
        pMsgHdr = (PTsiiMsgHeader)((u8 *)tmpbuf + curr);
        if (pMsgHdr->signature != TSII_MSG_SIGNATURE)
        {
            printk("ERROR signature = 0x%x\n", pMsgHdr->signature);
            curr++;     /* resynchronise byte by byte */
            continue;
        }
        if (pMsgHdr->opcode == FPGA_OPCODE)
        {
            switch (pMsgHdr->command)
            {
            case FPGA_FRAME_SEND_CMD:
                if (((PTsiiFpgaFrameMsg)pMsgHdr)->ppcIndex == 0xFFFFFFFF)
                    printk("Z");
                memcpy(&pDev->dmaPipelineBuf[pDev->dmaPipelineTail], pMsgHdr,
                       sizeof(TsiiFpgaFrameMsg));
                if (++pDev->dmaPipelineTail == MAX_BUF_PIPELINE_SIZE)
                    pDev->dmaPipelineTail = 0;
                if (pDev->dmaPipelineTail == pDev->dmaPipelineHead)
                    printk("dmaPipelineBuf OVERFLOW!\n");
                break;

            case FPGA_SET_DFLTS_CMD:
                pDev->defaultRegs.sysTimingRegs.activeSrc =
                    ((PTsiiFpgaDfltsMsg)pMsgHdr)->source.inputSrc;
                if (pDev->defaultRegs.sysTimingRegs.activeSrc == TSII_HDSDI_INPUT_SOURCE)
                    pDev->defaultRegs.sysTimingRegs.vitcSource = TSII_HDSDI_INPUT_SOURCE;
                if (pDev->defaultRegs.sysTimingRegs.activeSrc == TSII_ONLINE_DECODER_INPUT_SOURCE)
                    pDev->defaultRegs.sysTimingRegs.vitcSource = TSII_ONLINE_DECODER_INPUT_SOURCE;
                break;
            }
        }
        curr += pMsgHdr->msgSize;       /* a msgSize of 0 loops forever */
    }
}

/* line 682, .text+0x29c0 */
ssize_t ts2fpga_write(struct file *filp, const char *buf, size_t count, loff_t *f_pos)
{
    ts2fpga_dev_t *pDev = g_driver.ppDevs[0];

    copy_from_user(pDev->pDsBuffer, buf, count);  /* no check against lenDsBuffer (4096) */
    pDev->availDsBuffer += count;
    if (pDev->availDsBuffer)
    {
        process_msgq_cmds(pDev, pDev->pDsBuffer, pDev->availDsBuffer);
        pDev->availDsBuffer = 0;
    }
    return count;
}

/* line 709, .text+0xa8 */
unsigned int ts2fpga_poll(struct file *filp, poll_table *wait)
{
    unsigned int mask = 0;
    ts2fpga_dev_t *pDev = g_driver.ppDevs[0];

    poll_wait(filp, &pDev->usWaitq, wait);
    if (pDev->availUsBuffer)
        mask |= POLLIN | POLLRDNORM;
    return mask;
}

/* line 761, .text+0x1cc4: /proc/driver/ts2fpga */
static int ts2fpga_read_proc(char *pBuf, char **ppStart, off_t offset, int count, int *pEOF,
                             void *pData)
{
    ts2fpga_dev_t *pDev;
    char header[128] = "TS2 FPGA PCIe Driver";
    int length;
    int i;

    sprintf(pBuf, "\n%s  %s - %s\n", header, __DATE__, __TIME__);
    sprintf(pBuf + strlen(pBuf), "Current Frame Rate %d\n", current_framerate);

    if (g_driver.probeCount == 0)
    {
        sprintf(pBuf + strlen(pBuf), "No FPGAs attached yet\n");
    }
    else
    {
        for (i = 0; i < g_driver.devCount; i++)
        {
            pDev = g_driver.ppDevs[i];
            sprintf(pBuf + strlen(pBuf), "\nFPGA %d:\n", i);
            {
                char *pTmp = pBuf + strlen(pBuf);

                if (pDev->IRQLine != -1)
                {
                    sprintf(pTmp, "IRQ:                                      %d\n",
                            pDev->IRQLine);
                    sprintf(pBuf + strlen(pBuf),
                            "Interrupts received/serviced/timedout     %d %d %d\n",
                            pDev->ints_received, pDev->ints_seen, pDev->ints_tmo);
                }
                else
                {
                    sprintf(pTmp, "No IRQ currently assigned\n");
                }
            }
            sprintf(pBuf + strlen(pBuf), "Slave bytes read:                  %8d\n",
                    pDev->slave_bytes_read);
            sprintf(pBuf + strlen(pBuf), "Slave bytes written                %8d\n",
                    pDev->slave_bytes_written);
        }
    }

    pDev = g_driver.ppDevs[0];
    sprintf(pBuf + strlen(pBuf), "\nFPGA Interrupt Time (Last 4):\n");
    for (i = 0; i < 4; i++)
        sprintf(pBuf + strlen(pBuf), " %dus ", pDev->fpga_time_difference[i]);
    sprintf(pBuf + strlen(pBuf), "\n");
    sprintf(pBuf + strlen(pBuf), "FPGA Total Interrupt Count:     %u\n",
            pDev->fpga_interrupt_count);
    if (pDev->fpga_interrupt_max != 0)
        sprintf(pBuf + strlen(pBuf), "FPGA Maximum Interrupt Time:    %u\n",
                pDev->fpga_interrupt_max);
    if (pDev->fpga_interrupt_min != 0xFFFFFFFF)
        sprintf(pBuf + strlen(pBuf), "FPGA Minimum Interrupt Time:    %u\n",
                pDev->fpga_interrupt_min);

    fpga_reg_block_read(pDev, FPGA_GLOBAL_REGS, &pDev->regs.globalRegs.sysCtrlReg,
                        sizeof(fpgaGlobalSysRegs_t));
    sprintf(pBuf + strlen(pBuf), "hex dump of FPGA GlobalSysRegs [ ");
    for (i = 0; i < sizeof(fpgaGlobalSysRegs_t); i++)
        sprintf(pBuf + strlen(pBuf), "%02x ", ((unsigned char *)&pDev->regs.globalRegs)[i]);
    sprintf(pBuf + strlen(pBuf), "]\n");

    length = strlen(pBuf);
    *pEOF = 1;
    return length;
}

/* line 887, .text+0x1c74: /proc/driver/ts2fpga_debug (read) */
static int ts2fpga_read_proc_debug(char *pBuf, char **ppStart, off_t offset, int count,
                                   int *pEOF, void *pData)
{
    int length;

    sprintf(pBuf, "0x%x\n", g_driver.verbosity);
    length = strlen(pBuf);
    *pEOF = 1;
    return length;
}

/* line 903, .text+0x1abc: /proc/driver/ts2fpga_debug (write): "verbosity N",
 * "hideVizBehind N", "dump" */
static ssize_t ts2fpga_write_proc_debug(struct file *flip, const char *pBuf,
                                        unsigned long count, void *pData)
{
    ts2fpga_dev_t *pDev = g_driver.ppDevs[0];
    int i;
    char localBuf[256];
    char cmd[32];
    int p1;

    if (count > sizeof(localBuf))
        return -ENOSPC;
    p1 = 0;
    copy_from_user(localBuf, pBuf, count);      /* not NUL-terminated (sic) */
    sscanf(localBuf, "%s %d", cmd, &p1);

    if (strcmp(cmd, "verbosity") == 0)
    {
        if (p1 < 0)
            p1 = 0;
        else if (p1 > 255)
            p1 = 255;
        g_driver.verbosity = p1;
        printk("Verbosity set to 0x%x\n", g_driver.verbosity);
    }
    else if (strcmp(cmd, "hideVizBehind") == 0)
    {
        pDev->hideVizBehind = p1;
    }
    else if (strcmp(cmd, "dump") == 0)
    {
        printk("hideVizBehind=%d\nRepeated frames: viz=%d, sync=%d\n", pDev->hideVizBehind,
               pDev->repeatFramesViz, pDev->repeatFramesSync);
    }
    else
    {
        printk("Syntax: cmd <p1>\ncommands: verbosity, hideVizBehind, dump\n");
    }
    return count;
}

/* line 1135: 1 = frame interrupt, 0 = none within 100 ms, -3 = signal */
static inline int wait_for_frame_interrupt(ts2fpga_dev_t *pDev)
{
    ulong flags;
    ulong waitret;

    waitret = wait_event_interruptible_timeout(pDev->intQ, pDev->fpga_irq_cond != 0,
                                               msecs_to_jiffies(100));
    if (waitret == (ulong)-ERESTARTSYS)
    {
        printk("...EINTR!\n");
        return -3;
    }
    if (waitret == 0)
        return 0;

    spin_lock_irqsave(&fpga_lock, flags);
    pDev->fpga_irq_cond = 0;
    spin_unlock_irqrestore(&fpga_lock, flags);
    return 1;
}

/* line 1166, .text+0x10c: the board timecode (BCD registers) as a vitc */
static u32 read_vitc(ts2fpga_dev_t *pDev)
{
    u32 lastVitc;
    u8 hour, minute, second, frame;
    fpgaSysTimingRegs_t *pRegs = &pDev->regs.sysTimingRegs;

    hour = (pRegs->sysTcHrs >> 4) * 10 + (pRegs->sysTcHrs & 0xF);
    minute = (pRegs->sysTcMin >> 4) * 10 + (pRegs->sysTcMin & 0xF);
    second = (pRegs->sysTcSec >> 4) * 10 + (pRegs->sysTcSec & 0xF);
    frame = (pRegs->sysTcFrm >> 4) * 10 + (pRegs->sysTcFrm & 0xF);
    lastVitc = (hour << 24) | (minute << 16) | (second << 8) | frame;
    return lastVitc;
}

/* line 1184, .text+0x19c (noinline: out of line in the original, gcc 14 inlines it) */
static noinline void set_sync_state(ts2fpga_dev_t *pDev, ESyncState newState)
{
    pDev->last_sync_state = pDev->sync_state;
    pDev->sync_state = newState;
}

/* line 1191, .text+0xadc: ask tsii.x for one more frame */
static void send_reqframe_msg(ts2fpga_dev_t *pDev)
{
    TsiiFrameMsg frameMsg;

    frameMsg.header.signature = TSII_MSG_SIGNATURE;
    frameMsg.header.msgSize = sizeof(TsiiFrameMsg);
    frameMsg.header.command = FPGA_FRAME_REQ_CMD;
    frameMsg.header.opcode = FPGA_OPCODE;
    frameMsg.header.dmaPtr = 0;
    frameMsg.boardIndex = 0;

    if (down_interruptible(&pDev->availUsBufferSem))
        return;
    if (pDev->availUsBuffer + sizeof(TsiiFrameMsg) < pDev->lenUsBuffer)
    {
        *(TsiiFrameMsg *)((u8 *)pDev->pUsBuffer + pDev->availUsBuffer) = frameMsg;
        pDev->availUsBuffer += sizeof(TsiiFrameMsg);
    }
    else
    {
        printk("send_reqframe_msg ERROR upstream buffer full\n");
    }
    up(&pDev->availUsBufferSem);
}

/* line 1223: give a frame buffer back to tsii.x */
static inline void send_freeframe_msg(ts2fpga_dev_t *pDev, PTsiiFpgaFrameMsg pFpgaFrame)
{
    TsiiFrameMsg frameMsg;

    if (pFpgaFrame->ppcIndex == 0xFFFFFFFF)
    {
        printk("P");
        return;
    }
    frameMsg.header.signature = TSII_MSG_SIGNATURE;
    frameMsg.header.msgSize = sizeof(TsiiFrameMsg);
    frameMsg.header.command = PPC_FRAME_FREE_CMD;
    frameMsg.header.opcode = PPC_OPCODE;
    frameMsg.header.dmaPtr = pFpgaFrame->header.dmaPtr;
    frameMsg.boardIndex = pFpgaFrame->ppcIndex;

    if (down_interruptible(&pDev->availUsBufferSem))
        return;
    if (pDev->availUsBuffer + sizeof(TsiiFrameMsg) < pDev->lenUsBuffer)
    {
        *(TsiiFrameMsg *)((u8 *)pDev->pUsBuffer + pDev->availUsBuffer) = frameMsg;
        pDev->availUsBuffer += sizeof(TsiiFrameMsg);
    }
    else
    {
        printk("send_freeframe_msg ERROR upstream buffer full\n");
    }
    up(&pDev->availUsBufferSem);
}

/* line 1265: the board timecode of this frame; vizFrame 0 none, 1 new, 2 repeated */
static inline void send_vitc_msg(ts2fpga_dev_t *pDev, unsigned int vitc, int simulated,
                                 int vizFrame)
{
    static int sendVitcErrCount;
    TsiiVitcMsg vitcMsg;

    vitcMsg.header.signature = TSII_MSG_SIGNATURE;
    vitcMsg.header.msgSize = sizeof(TsiiVitcMsg);
    vitcMsg.header.command = BLENDER_VITC_CMD;
    vitcMsg.header.opcode = FPGA_OPCODE;
    vitcMsg.header.dmaPtr = 0;
    vitcMsg.header.dmaSize = 0;
    {
        unsigned int h;
        unsigned int m;
        unsigned int s;
        unsigned int f;

        vitcToTime(vitc, &h, &m, &s, &f);
        vitcMsg.vitc.hour = h;
        vitcMsg.vitc.minute = m;
        vitcMsg.vitc.second = s;
        vitcMsg.vitc.frame = f;
    }
    vitcMsg.simulated = simulated;
    vitcMsg.vizFrame = vizFrame;

    if (down_interruptible(&pDev->availUsBufferSem))
        return;
    if (pDev->availUsBuffer + sizeof(TsiiVitcMsg) < pDev->lenUsBuffer)
    {
        *(TsiiVitcMsg *)((u8 *)pDev->pUsBuffer + pDev->availUsBuffer) = vitcMsg;
        pDev->availUsBuffer += sizeof(TsiiVitcMsg);
        if (sendVitcErrCount)
        {
            printk("send_vitc_msg OK\n");
            sendVitcErrCount = 0;
        }
    }
    else if (sendVitcErrCount < 10)
    {
        sendVitcErrCount++;
        printk("send_vitc_msg ERROR upstream buffer full\n");
    }
    else if (sendVitcErrCount < 15)
    {
        sendVitcErrCount++;
        printk("Suppressing send_vitc_msg ERROR upstream buffer full\n");
    }
    up(&pDev->availUsBufferSem);
    wake_up_interruptible(&pDev->usWaitq);
}

/* line 1358, .text+0x1f0: debug helper, unused */
void hexdump(unsigned char *p)
{
    int i;

    for (i = 0; i < 30; i++)
        printk("%02X ", p[i]);
    printk("\n");
}

/* line 1370: position and scale the rendered (Viz) frame over the background */
static inline void setup_resizer_frame_parameters(ts2fpga_dev_t *pDev,
                                                  PTsiiFpgaFrameMsg pNextFrame)
{
    fpgaResizerRegs_t *pRegs = &pDev->regs.resizerRegs;
    unsigned int resizerWidth, resizerHeight;

    pRegs->translatePixelStart = (pNextFrame->regs.bkgHorizOffset + 274) & 0xFFFE;
    pRegs->translateBlendStart = 266;
    pRegs->translateLineStart = (pNextFrame->regs.bkgVertOffset >> 1) + 21;
    resizerWidth = pNextFrame->regs.resizerWidth & 0xFFFE;
    resizerHeight = pNextFrame->regs.resizerHeight >> 1;        /* lines per field */
    if ((pNextFrame->regs.bkgHorizOffset & 0xFFFE) + resizerWidth <= 1920)
        pRegs->hWidth = resizerWidth;
    else
        pRegs->hWidth = 1920 - (pNextFrame->regs.bkgHorizOffset & 0xFFFE);
    if ((pNextFrame->regs.bkgVertOffset >> 1) + resizerHeight <= 540)
        pRegs->vHeight = resizerHeight;
    else
        pRegs->vHeight = 540 - (pNextFrame->regs.bkgVertOffset >> 1);
    /* 4.12 fixed-point step; a width or height of 0 divides by zero */
    pRegs->vPeriod = (540 * 4096) / resizerHeight;
    pRegs->hPeriod = (1920 * 4096) / resizerWidth;
}

/* line 1420: DMA the frame's video and audio out of frame buffer ppcIndex */
static inline void setup_dma_frame_parameters(ts2fpga_dev_t *pDev,
                                              PTsiiFpgaFrameMsg pNextFrame)
{
    fpgaDmaRegs_t *pRegs = &pDev->regs.dmaRegs;
    int i;
    unsigned int pVideoData;
    unsigned int pAudioData;
    unsigned short audioSizeInLongs;

    i = pNextFrame->ppcIndex;
    if (i >= 0 && i < MAX_BUF_PIPELINE_SIZE)
    {
        pVideoData = TS2FPGA_FRAME_PHYS + i * TS2FPGA_FRAME_SIZE + pNextFrame->regs.videoOffset;
        pAudioData = TS2FPGA_FRAME_PHYS + i * TS2FPGA_FRAME_SIZE + pNextFrame->regs.audioOffset;
        audioSizeInLongs = pNextFrame->regs.audSize >> 2;
        *(unsigned int *)&pRegs->videoDmaAddrH = pVideoData;
        pRegs->videoDmaSize = 16200;    /* 1920 x 1080 x 2 bytes in 256-byte units */
        *(unsigned int *)&pRegs->audioDmaAddrH = pAudioData;
        pRegs->audioDmaSize = audioSizeInLongs;
        pRegs->videoDmaCmd = 1;
        pRegs->audioDmaCmd = 1;
    }
}

/* line 1458: register images for the next frame */
static inline void fpga_setup_all_regs(ts2fpga_dev_t *pDev, PTsiiFpgaFrameMsg pNextFrame)
{
    static int flushing;
    int i;

    if (pNextFrame->regs.validResizer)
        setup_resizer_frame_parameters(pDev, pNextFrame);

    if (pNextFrame->regs.validBlender)
    {
        setup_dma_frame_parameters(pDev, pNextFrame);
    }
    else
    {
        pDev->regs.dmaRegs.audioDmaCmd = 0;
        pDev->regs.dmaRegs.videoDmaSize = 0;
        pDev->regs.dmaRegs.videoDmaCmd = 0;
        pDev->regs.dmaRegs.audioDmaSize = 0;
    }

    if (pNextFrame->regs.validAudio)
    {
        pDev->regs.audioMixerRegs.mixOn = 1;
        for (i = 0; i < 6; i++)
            pDev->regs.audioMixerRegs.hostCoeff[i] = (u8)pNextFrame->regs.audioBlendChan[i];
    }
    else
    {
        pDev->regs.audioMixerRegs.mixOn = 0;
        for (i = 0; i < 6; i++)
            pDev->regs.audioMixerRegs.hostCoeff[i] = 0;
        pDev->regs.dmaRegs.audioDmaSize = 0;
        pDev->regs.dmaRegs.audioDmaCmd = 0;
    }

    if (pNextFrame->regs.validSwitcher)
    {
        /* the selected input's audio gets 255 - the Viz coefficient, the others 0 */
        pDev->regs.sysTimingRegs.activeSrc = pNextFrame->regs.inputSrc;
        if (pDev->regs.sysTimingRegs.activeSrc == TSII_HDSDI_INPUT_SOURCE)
        {
            pDev->regs.sysTimingRegs.vitcSource = TSII_HDSDI_INPUT_SOURCE;
            for (i = 0; i < 6; i++)
                pDev->regs.audioMixerRegs.hdSdiCoeff[i] =
                    255 - pDev->regs.audioMixerRegs.hostCoeff[i];
        }
        else
        {
            for (i = 0; i < 6; i++)
                pDev->regs.audioMixerRegs.hdSdiCoeff[i] = 0;
        }
        if (pDev->regs.sysTimingRegs.activeSrc == TSII_ONLINE_DECODER_INPUT_SOURCE)
        {
            pDev->regs.sysTimingRegs.vitcSource = TSII_ONLINE_DECODER_INPUT_SOURCE;
            for (i = 0; i < 6; i++)
                pDev->regs.audioMixerRegs.liveDecCoeff[i] =
                    255 - pDev->regs.audioMixerRegs.hostCoeff[i];
        }
        else
        {
            for (i = 0; i < 6; i++)
                pDev->regs.audioMixerRegs.liveDecCoeff[i] = 0;
        }
        if (pDev->regs.sysTimingRegs.activeSrc == 3)    /* offline decoder */
        {
            pDev->regs.globalRegs.offlineFpgaInt = 3;
            pDev->regs.globalRegs.onlineFpgaInt = 0;
            for (i = 0; i < 6; i++)
                pDev->regs.audioMixerRegs.offlDecCoeff[i] =
                    255 - pDev->regs.audioMixerRegs.hostCoeff[i];
        }
        else
        {
            pDev->regs.globalRegs.onlineFpgaInt = 3;
            pDev->regs.globalRegs.offlineFpgaInt = 0;
            for (i = 0; i < 6; i++)
                pDev->regs.audioMixerRegs.offlDecCoeff[i] = 0;
        }
    }
    else
    {
        printk("S");
    }

    if (pNextFrame->regs.flushOfflineDecoder)
    {
        pDev->regs.globalRegs.offlineFpgaInt = 3;
        if (!flushing)
        {
            flushing = 1;
            printk("Flush start\n");
        }
    }
    else if (flushing)
    {
        flushing = 0;
        pDev->regs.globalRegs.offlineFpgaInt = 0;
        printk("Flush stop\n");
    }

    if ((g_driver.verbosity & TS2FPGA_VERB_VIDEO) && pDev->pNextFrame->regs.renderedVitc.frame == 0)
    {
        pDev->regs.dmaRegs.videoDmaSize = 0;
        printk("z");
    }
}

/* line 1826: the board timecode, smoothed: a raw timecode is only trusted after 90
 * consecutive +1 steps, otherwise the last trusted one is advanced by one frame.
 * Returns the raw step (0 = timecode frozen). */
static inline int get_cooked_brd_vitc(ts2fpga_dev_t *pDev, unsigned int *vitc,
                                      unsigned int *vitcSn)
{
    static unsigned int lastRawVitcSn;
    static unsigned int lastVitc;
    static unsigned int lastVitcSn;
    static int numGood;
    unsigned int rawVitc;
    unsigned int rawVitcSn;
    int rawDiff;

    rawVitc = read_vitc(pDev);
    rawVitcSn = vitcToSerialTc(rawVitc, 1);
    rawDiff = vitcSnDiff(rawVitcSn, lastRawVitcSn);
    if (rawDiff == 1 && ++numGood > 90)
    {
        lastVitc = rawVitc;
        lastVitcSn = rawVitcSn;
    }
    else
    {
        if (rawDiff != 1)
            numGood = 0;
        lastVitcSn = (lastVitcSn + 1 < 2589408) ? lastVitcSn + 1 : 0;
        lastVitc = serialTcToVitc(lastVitcSn, 1);
    }
    lastRawVitcSn = rawVitcSn;
    *vitc = lastVitc;
    *vitcSn = lastVitcSn;
    return rawDiff;
}

/* line 1864, .text+0x1ac (noinline: out of line in the original, gcc 14 inlines it) */
static noinline void consume_viz_frame(ts2fpga_dev_t *pDev)
{
    pDev->dmaPipelineNext = (pDev->dmaPipelineNext == MAX_BUF_PIPELINE_SIZE - 1) ?
                            0 : pDev->dmaPipelineNext + 1;
}

/* line 1870, .text+0x1c8 (noinline: out of line in the original, gcc 14 inlines it) */
static noinline int is_last_viz_frame(ts2fpga_dev_t *pDev)
{
    int ix = (pDev->dmaPipelineNext == MAX_BUF_PIPELINE_SIZE - 1) ?
             0 : pDev->dmaPipelineNext + 1;

    return ix == pDev->dmaPipelineTail;
}

/* line 1881: frames before dmaPipelineNext have been shown: return them to tsii.x and
 * ask for as many new ones */
static inline void release_viz_frames(ts2fpga_dev_t *pDev)
{
    PTsiiFpgaFrameMsg frame;
    int nFreed = 0;

    while (pDev->dmaPipelineHead != pDev->dmaPipelineTail &&
           pDev->dmaPipelineHead != pDev->dmaPipelineNext)
    {
        frame = &pDev->dmaPipelineBuf[pDev->dmaPipelineHead];
        send_freeframe_msg(pDev, frame);
        send_reqframe_msg(pDev);
        if (++pDev->dmaPipelineHead == MAX_BUF_PIPELINE_SIZE)
            pDev->dmaPipelineHead = 0;
        nFreed++;
    }
    if (nFreed > 0)
        wake_up_interruptible(&pDev->usWaitq);
}

/* line 1911: skip queued frames that are late; pNextFrame = the frame due within the next
 * 120 frames (or up to 120 frames late if it is the last one queued). Returns its
 * time-to-go in frames, 0 if there is none. */
static inline int find_next_viz_frame(ts2fpga_dev_t *pDev, unsigned int brdVitcSn)
{
    static int underRun;

    while (pDev->dmaPipelineNext != pDev->dmaPipelineTail)
    {
        unsigned int vizVitc;
        unsigned int vizVitcSn;
        int ttg;

        pDev->pNextFrame = &pDev->dmaPipelineBuf[pDev->dmaPipelineNext];
        vizVitc = *(unsigned int *)&pDev->pNextFrame->regs.renderedVitc;
        vizVitcSn = vitcToSerialTc(vizVitc, 1);
        ttg = vitcSnDiff(vizVitcSn, brdVitcSn);
        if ((ttg >= 0 && ttg < 120) ||
            (is_last_viz_frame(pDev) && ttg >= -120 && ttg < 0))
        {
            underRun = 0;
            return ttg;
        }
        consume_viz_frame(pDev);
    }
    pDev->pNextFrame = NULL;
    if (pDev->open_cnt && !underRun)
    {
        underRun = 1;
        printk("U");
    }
    return 0;
}

/* line 1974, .text+0xbcc: the per-frame loop */
static int fpga_thread(void *pData)
{
    struct task_struct *curtask = current;
    ts2fpga_dev_t *pDev = (ts2fpga_dev_t *)pData;
    int ret;
    int interruptTimeout;
    int i;
    int forceViz;
    int vizBehindCnt;

    printk("FPGA Thread Starting.\n");
    pDev->fpga_irq_cond = 0;
    pDev->hideVizBehind = 1;
    daemonize("fpga_thread");
    {
        struct sched_param sp;

        sp.sched_priority = 71;
        if (sched_setscheduler(curtask, SCHED_RR, &sp) != 0)
            printk("fpga_thread can't set priority\n");
    }

    /* prime the pipeline */
    for (i = 0; i < MAX_BUF_PIPELINE_SIZE - 2; i++)
        send_reqframe_msg(pDev);
    wake_up_interruptible(&pDev->usWaitq);

    forceViz = 0;
    vizBehindCnt = 0;
    while (atomic_read(&pDev->fpga_command) != 1)
    {
        ret = wait_for_frame_interrupt(pDev);
        if (ret < 0)
        {
            /* returns without setting fpga_thread_state: remove waits 120 s */
            printk("**** wait_for_frame_interrupt() failed! (%d)\n", ret);
            return ret;
        }
        if (ret == 0)
            set_sync_state(pDev, SyncState_NoVideo);
        else if (pDev->sync_state == SyncState_NoVideo)
            set_sync_state(pDev, SyncState_FirstFrame);

        release_viz_frames(pDev);

        {
            unsigned int brdVitc;
            unsigned int brdVitcSn;
            int frozenVitc;
            int ttg;
            int repeatFrame;

            frozenVitc = (get_cooked_brd_vitc(pDev, &brdVitc, &brdVitcSn) == 0);
            ttg = find_next_viz_frame(pDev, brdVitcSn);
            /* a frame that is not due yet repeats the previous one */
            repeatFrame = (ttg > 0);
            if (repeatFrame)
                pDev->repeatFramesSync++;

            /* while the timecode is frozen, and 90 frames after, mute the live decoder */
            if (frozenVitc)
                forceViz = 90;
            else if (forceViz > 0)
                forceViz--;

            /* the last queued frame: hold it back for up to 59 interrupts */
            if (pDev->pNextFrame != NULL && !repeatFrame)
            {
                if (is_last_viz_frame(pDev))
                {
                    if (++vizBehindCnt < 60 && pDev->hideVizBehind)
                    {
                        repeatFrame = 1;
                        pDev->repeatFramesViz++;
                    }
                }
                else
                {
                    vizBehindCnt = 0;
                }
            }

            if (pDev->open_cnt)
            {
                int vizFrame = 0;

                if (pDev->pNextFrame != NULL)
                    vizFrame = repeatFrame ? 2 : 1;
                send_vitc_msg(pDev, brdVitc, frozenVitc, vizFrame);
            }

            if (pDev->pNextFrame == NULL)
            {
                /* nothing to show: stop the DMA, back to the default source */
                pDev->regs.dmaRegs.videoDmaCmd = 0;
                pDev->regs.dmaRegs.videoDmaSize = 0;
                if (g_driver.verbosity & TS2FPGA_VERB_VIDEO)
                {
                    if ((u8)read_vitc(pDev) != 0)
                    {
                        pDev->regs.dmaRegs.videoDmaSize = 16200;
                    }
                    else
                    {
                        pDev->regs.dmaRegs.videoDmaSize = 0;
                        printk("Z");
                    }
                }
                pDev->regs.dmaRegs.audioDmaCmd = 0;
                pDev->regs.dmaRegs.audioDmaSize = 0;
                fpga_reg_block_write(pDev, FPGA_DMA_REGS, &pDev->regs.dmaRegs.audioDmaAddrH,
                                     sizeof(fpgaDmaRegs_t));
                fpga_reg_block_write(pDev, FPGA_SYS_TIMING_REGS,
                                     &pDev->defaultRegs.sysTimingRegs.activeSrc, 2);
                fpga_reg_block_write(pDev, FPGA_VITC_SOURCE_REG,
                                     &pDev->defaultRegs.sysTimingRegs.vitcSource, 2);
                continue;
            }

            fpga_setup_all_regs(pDev, pDev->pNextFrame);

            if (forceViz)
            {
                int i;

                for (i = 0; i < 6; i++)
                    pDev->regs.audioMixerRegs.liveDecCoeff[i] = 0;
            }
            if (repeatFrame)
            {
                int i;

                for (i = 0; i < 6; i++)
                    pDev->regs.audioMixerRegs.hostCoeff[i] = 0;
            }

            fpga_reg_block_write(pDev, FPGA_DMA_REGS, &pDev->regs.dmaRegs.audioDmaAddrH,
                                 sizeof(fpgaDmaRegs_t));
            fpga_reg_block_write(pDev, FPGA_RESIZER_REGS, &pDev->regs.resizerRegs.vHeight,
                                 sizeof(fpgaResizerRegs_t));
            fpga_reg_block_write(pDev, FPGA_AUDIO_MIXER_REGS,
                                 pDev->regs.audioMixerRegs.hostCoeff,
                                 sizeof(fpgaAudioMixerRegs_t));
            fpga_reg_block_write(pDev, FPGA_SYS_TIMING_REGS,
                                 &pDev->regs.sysTimingRegs.activeSrc, 2);
            fpga_reg_block_write(pDev, FPGA_VITC_SOURCE_REG,
                                 &pDev->regs.sysTimingRegs.vitcSource, 2);
            fpga_reg_block_write(pDev, FPGA_OFFLINE_INT_REG,
                                 &pDev->regs.globalRegs.offlineFpgaInt, 2);
            fpga_reg_block_write(pDev, FPGA_ONLINE_INT_REG,
                                 &pDev->regs.globalRegs.onlineFpgaInt, 2);

            if (!repeatFrame)
                consume_viz_frame(pDev);
            else
                pDev->pNextFrame = NULL;
        }
    }

    printk("FPGA Thread Stopping.\n");
    atomic_set(&pDev->fpga_thread_state, -1);
    wake_up_interruptible_all(&pDev->intQ);
    return 0;
}

/* line 2248, .text+0x584: PCI probe of 10EE:0007 */
static int ts2fpga_init_device(struct pci_dev *pPciDev, const struct pci_device_id *pPCIDevID)
{
    ts2fpga_dev_t *pDev;
    int ret;

    printk(KERN_ALERT "%s: Probing %04x.%04x: device: %s major: %d\n", __func__,
           TS2FPGA_VENDOR_ID, TS2FPGA_DEVICE_ID, TS2FPGA_DEV_NAME, g_driver.majorDevNo);
    if (g_driver.probeCount != 0)
    {
        printk("%s: Does not support this feature\n", __func__);
        return -ENODEV;
    }
    pDev = g_driver.ppDevs[g_driver.probeCount];
    g_driver.probeCount++;

    atomic_set(&pDev->fpga_command, 0);
    fpga_init_all_regs(pDev);
    pDev->p_pci_dev = pPciDev;
    pDev->IRQLine = -1;
    init_waitqueue_head(&pDev->intQ);
    init_waitqueue_head(&pDev->usWaitq);
    init_waitqueue_head(&pDev->dsWaitq);
    pDev->availUsBuffer = 0;
    pDev->availDsBuffer = 0;
    sema_init(&pDev->availUsBufferSem, 1);
    init_MUTEX(&pDev->iosem);

    pDev->fpgaBasePhys = FPGA_BASE_PHYS;
    pDev->fpgaBaseLen = FPGA_BASE_LEN;
    printk("Calling ioremap start=0x%08x length=0x%08x\n", FPGA_BASE_PHYS, FPGA_BASE_LEN);
    pDev->fpgaBaseVirt = (u16 *)ioremap(pDev->fpgaBasePhys, pDev->fpgaBaseLen);
    if (pDev->fpgaBaseVirt == NULL)
    {
        printk(KERN_ERR "Failed ioremap start=0x%08x length=0x%08x\n", pDev->fpgaBasePhys,
               pDev->fpgaBaseLen);
        return -ENODEV;
    }

    ret = register_chrdev(g_driver.majorDevNo, TS2FPGA_DEV_NAME, &ts2fpga_remap_ops);
    if (ret < 0)
    {
        printk(KERN_ERR "Failed register_chrdev ret = %d", ret);
        return -ENODEV;
    }

    pDev->open_cnt = 0;
    pDev->status.last_vitc = 0xFFFFFFFF;
    memset(pDev->switchStack, 0, sizeof(pDev->switchStack));
    pDev->tracking_enabled = 1;
    pDev->next_vitc = 0xFFFFFFFF;
    pDev->simulateVitc = 0;
    pDev->switchStackLoc = 0;
    pDev->switchStack[0].source = SwiActiveSource_SDI;
    pDev->sync_state = SyncState_NoVideo;
    pDev->last_sync_state = SyncState_NoVideo;
    pDev->jump_test_vitc = 0xFFFFFFFF;
    pDev->jump_test_count = 0;
    pDev->last_locked_vitc = 0xFFFFFFFF;
    pDev->prevVitc = 0xFFFFFFFF;
    pDev->last_vitc = 0xFFFFFFFF;
    pDev->simCmdNext = 0;
    pDev->simCmdCount = 0;

    pDev->fpga_pid = kernel_thread(fpga_thread, pDev, CLONE_FS | CLONE_FILES | CLONE_SIGHAND);
    if (pDev->fpga_pid < 0)
    {
        printk("Error Starting FPGA Thread.\n");
        return -ENODEV;
    }

    ts2fpga_mbox_init(pDev->base[1]);   /* base[] is never set: 0 */
    return 0;
}

/* line 2474, .text+0x420 */
static void ts2fpga_remove_device(struct pci_dev *pPciDev)
{
    ts2fpga_dev_t *pDev = g_driver.ppDevs[0];

    g_driver.probeCount--;
    unregister_chrdev(g_driver.majorDevNo, TS2FPGA_NAME);

    pDev->fpga_irq_cond = 1;
    atomic_set(&pDev->fpga_command, 1);
    wake_up_interruptible_all(&pDev->intQ);
    if (wait_event_interruptible_timeout(pDev->intQ,
                                         atomic_read(&pDev->fpga_thread_state) == -1,
                                         120 * HZ) == 0)
        printk("Timeout Shutting Down FPGA Thread.\n");

    if (pDev->fpgaBaseVirt == NULL)     /* sic: inverted, the mapping is never released */
    {
        printk("unmapping fpgaBasePhys 0x%x\n", pDev->fpgaBasePhys);
        iounmap((void *)pDev->fpgaBasePhys);
    }
}

/* line 2525, .text+0x26c0 (module_init; not __init in the original) */
static int ts2fpga_init(void)
{
    int i;

    g_driver.majorDevNo = TS2FPGA_MAJOR;
    g_driver.devCount = 1;
    g_driver.probeCount = 0;
    g_driver.verbosity = 0;
    g_driver.ppDevs = NULL;
    g_driver.vitcRecoveryCount = 0;
    g_driver.inited = 0;
    printk(KERN_ALERT "Installing '%s' device: %s - %s: using major=%d\n", TS2FPGA_NAME,
           __DATE__, __TIME__, g_driver.majorDevNo);

    g_driver.ppDevs = kmalloc(g_driver.devCount * sizeof(ts2fpga_dev_t *), GFP_KERNEL);
    if (g_driver.ppDevs == NULL)
    {
        printk(KERN_ERR "driver info block kmalloc failed\n");
        goto bail;
    }
    memset(g_driver.ppDevs, 0, g_driver.devCount * sizeof(ts2fpga_dev_t *));

    for (i = 0; i < g_driver.devCount; i++)
    {
        ts2fpga_dev_t *pDev;

        pDev = kmalloc(sizeof(ts2fpga_dev_t), GFP_KERNEL);
        g_driver.ppDevs[i] = pDev;
        if (pDev == NULL)
        {
            printk(KERN_ERR "driver device block kmalloc failed\n");
            goto bail;
        }
        memset(pDev, 0, sizeof(ts2fpga_dev_t));

        pDev->pDsBuffer = kmalloc(TS2FPGA_DS_BUFFER_LEN, GFP_KERNEL);
        if (pDev->pDsBuffer == NULL)
        {
            printk(KERN_ERR "pDsBuffer buffer kmalloc failed\n");
            goto bail;
        }
        printk("ts2fpga_init(): MSGQ pDsBuffer vaddr %p\n", pDev->pDsBuffer);
        pDev->lenDsBuffer = TS2FPGA_DS_BUFFER_LEN;

        pDev->pUsBuffer = kmalloc(TS2FPGA_US_BUFFER_LEN, GFP_KERNEL);
        if (pDev->pUsBuffer == NULL)
        {
            printk(KERN_ERR "pUsBuffer buffer kmalloc failed\n");
            goto bail;
        }
        printk("ts2fpga_init(): MSGQ pUsBuffer vaddr %p\n", pDev->pUsBuffer);
        pDev->lenUsBuffer = TS2FPGA_US_BUFFER_LEN;
    }

    if (pci_register_driver(&ts2fpga_driver))
    {
        printk(KERN_ERR "Failed to initialize PCIe driver\n");
        return -ENODEV;
    }

    g_driver.vitcRecoveryCount = 4;
    create_proc_read_entry("driver/ts2fpga", 0, NULL, ts2fpga_read_proc, NULL);
    ts2fpga_proc_debug = create_proc_entry("driver/ts2fpga_debug", 0644, NULL);
    if (ts2fpga_proc_debug)
    {
        ts2fpga_proc_debug->owner = THIS_MODULE;
        ts2fpga_proc_debug->read_proc = ts2fpga_read_proc_debug;
        ts2fpga_proc_debug->write_proc = ts2fpga_write_proc_debug;
    }
    g_driver_inited = 1;
    return 0;

bail:
    /* the message buffers are not freed (sic) */
    if (g_driver.ppDevs)
    {
        for (i = 0; i < g_driver.devCount; i++)
            kfree(g_driver.ppDevs[i]);
        kfree(g_driver.ppDevs);
    }
    return -ENODEV;
}

/* line 2663, .text+0x207c (module_exit; not __exit in the original) */
void ts2fpga_exit_module(void)
{
    int i;

    if (g_driver_inited)
    {
        remove_proc_entry("driver/ts2fpga", NULL);
        remove_proc_entry("driver/ts2fpga_debug", NULL);
        remove_proc_entry("driver/ts2fpga_sim", NULL);     /* never created */
        pci_unregister_driver(&ts2fpga_driver);
        for (i = 0; i < g_driver.devCount; i++)
            kfree(g_driver.ppDevs[i]);
        kfree(g_driver.ppDevs);
    }
    printk(KERN_ALERT "Uninstalled '%s' device\n", TS2FPGA_NAME);
    ts2fpga_mbox_shutdown();
}

module_init(ts2fpga_init);
module_exit(ts2fpga_exit_module);
