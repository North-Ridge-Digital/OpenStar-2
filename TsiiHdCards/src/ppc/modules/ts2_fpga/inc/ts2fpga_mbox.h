/*
 * ts2fpga_mbox.h - the FPGA mailbox to the DM6467 DSPs, /dev/davinci (major 124), part of
 * ts2_fpga.ko (ts2fpga_mbox.c).
 *
 * The three types are from the DWARF (decl lines 37, 81, 95). Register offsets and ioctl
 * numbers are the constants used in the code; their names are INFERRED.
 *
 * Mailbox registers (32-bit, byte-swapped by fpga_read_reg/fpga_write_reg), relative to
 * g_mbox_driver.fpga_baseaddr; mailbox x = 0..3 (0: live/online DSP, 2: offline DSP):
 *   +0x6400 + 4x   PPC -> DSP data word x
 *   +0x6410 + 4x   DSP -> PPC data word x
 *   +0x6420        DSP -> PPC status: bit (2 << x) set = word x is waiting
 *   +0x6428..6437  four status words (read_fpga_sts)
 *   +0x7D44        PPC -> DSP status: bit (1 << x) set = word x not yet taken
 */
#ifndef _TS2FPGA_MBOX_H_
#define _TS2FPGA_MBOX_H_

#include <linux/ioctl.h>

#define MBOX_NAME               "davinci"
#define MBOX_DEV_NAME           "/dev/davinci"
#define MBOX_MAJOR              124
#define MBOX_NUM_DEVS           5       /* minors 0..3: one mailbox, 4: live + offline */
#define MBOX_BOTH               4

#define MBOX_PPC2DSP_DATA       0x6400
#define MBOX_DSP2PPC_DATA       0x6410
#define MBOX_DSP2PPC_STS        0x6420
#define MBOX_FPGA_STS           0x6428
#define MBOX_PPC2DSP_STS        0x7D44
#define MBOX_PPC2DSP_STS_BOTH   0x5     /* mailboxes 0 and 2 */

/* boot loader protocol words */
#define MBOX_CMD_BOOT           0xAAF1  /* PPC -> DSP: run the loaded image */
#define MBOX_CMD_BLOCK          0xAABD  /* PPC -> DSP: block header {0xAABD, number, words} */
#define MBOX_CMD_END            0xAAFE  /* PPC -> DSP: transfer finished */
#define MBOX_ACK_LOAD           0xAACC  /* PPC -> DSP: answer to a 0xAAxx load request */
#define MBOX_ACK_ERROR          0xAA00  /* PPC -> DSP: answer to 0xAAAA (dead code) */
#define MBOX_REQ_MASK           0xFF00
#define MBOX_REQ_LOAD           0xAA00  /* DSP -> PPC: 0xAAxx = send me the file */
#define MBOX_RSP_OK             0xAAA0  /* DSP -> PPC: block checksum good */
#define MBOX_RSP_ERROR          0xAAAA  /* DSP -> PPC: abort / bad block */

#define MBOX_BLOCK_WORDS        0x800000
#define MBOX_READ_TRIES         200000

typedef struct                                                          /* line 37 */
{
    unsigned int bufferPtr;     /* user address of the image */
    unsigned int byteCount;
} ts2fpga_buf_mbox_params;

typedef struct                                                          /* line 81 */
{
    unsigned int open_cnt;
    unsigned int read_count;
    unsigned int write_count;
    unsigned int block_number;
    unsigned int block_size;
    unsigned int block_checksum;
} ts2fpga_mbox_dev_t;

typedef struct                                                          /* line 95 */
{
    unsigned int fpga_baseaddr;
    int inited;
    int majorDevNo;
    ts2fpga_mbox_dev_t ppDevs[4];       /* 4, though minors 0..4 are accepted */
    unsigned short devCount;
    unsigned short probeCount;
    unsigned char *fileBuffer;
} ts2fpga_mbox_driver_t;

#define MP4050MBOX_IOC_MAGIC    'D'
#define MP4050MBOX_IOC_MAXNR    0x44    /* sic: the magic, not the highest number */

#define MP4050MBOX_VERSION      _IO(MP4050MBOX_IOC_MAGIC, 1)                            /* 0x20004401 */
#define MP4050MBOX_LOAD_FILE    _IOWR(MP4050MBOX_IOC_MAGIC, 5, ts2fpga_buf_mbox_params) /* 0xC0084405 */
#define MP4050MBOX_BOOT         _IO(MP4050MBOX_IOC_MAGIC, 6)                            /* 0x20004406 */

extern ts2fpga_mbox_driver_t g_mbox_driver;
extern int g_mbox_driver_inited;

int ts2fpga_mbox_init(unsigned int fpga_baseaddr);
int ts2fpga_mbox_shutdown(void);
int ts2fpga_mbox_ioctl(struct inode *inode, struct file *filp, unsigned int cmd,
                       unsigned long arg);
int get_load_cmd(unsigned long dsp_base);
void read_fpga_sts(unsigned int *p);

#endif /* _TS2FPGA_MBOX_H_ */
