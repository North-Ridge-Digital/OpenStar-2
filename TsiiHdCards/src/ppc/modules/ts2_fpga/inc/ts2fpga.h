/*
 * ts2fpga.h - device and driver state of ts2_fpga.ko ("TS2 FPGA Driver").
 *
 * Every type below is from the DWARF of ts2_fpga.ko (decl file
 * ppc/modules/ts2_fpga/inc/ts2fpga.h, lines 47..202). Preprocessor constants do not survive
 * in DWARF 2: their values are taken from the code (function and offset given with each),
 * their names are INFERRED unless a string in the binary spells them.
 */
#ifndef _TS2FPGA_H_
#define _TS2FPGA_H_

#include <linux/types.h>
#include <linux/wait.h>
#include <linux/spinlock.h>
#include <linux/pci.h>
#include <linux/fs.h>
#include <linux/poll.h>
#include <asm/atomic.h>
#include <asm/semaphore.h>
#include <asm/timex.h>

#include "tsii_linux_types.h"
#include "tsii_user_msg_structure.h"
#include "tsii_msg_structures.h"
#include "commondefs.h"
#include "ts2fpga_core.h"

#define TS2FPGA_NAME            "ts2fpga"
#define TS2FPGA_DEV_NAME        "/dev/ts2fpga"
#define TS2FPGA_MAJOR           126             /* ts2fpga_init, .text+0x26c0 */
#define TS2FPGA_VENDOR_ID       0x10EE          /* Xilinx (ts2fpga_pci_tbl) */
#define TS2FPGA_DEVICE_ID       0x0007
#define TS2FPGA_IRQ             91              /* ts2fpga_open: the config-space line is ignored */

#define TS2FPGA_DS_BUFFER_LEN   4096            /* downstream: tsii.x -> module (write) */
#define TS2FPGA_US_BUFFER_LEN   0x20000         /* upstream: module -> tsii.x (read) */

/* card frame buffers filled by ts2_pcie.ko (TS2_DMA_PHYS, 30 x 9 MB) */
#define TS2FPGA_FRAME_PHYS      0x0AC00000
#define TS2FPGA_FRAME_SIZE      0x00900000

#define TSII_MSG_SIGNATURE      0x13377331      /* TsiiMsgHeader.signature */

#define TS2FPGA_NUM_SIM_CMDS    40
#define TS2FPGA_SWITCH_STACK    10

typedef enum                                                            /* line 47 */
{
    SyncState_NoVideo = 0,
    SyncState_FirstFrame = 1,
    SyncState_Tracking = 2,
    SyncState_Locked = 3,
} ESyncState;

typedef enum                                                            /* line 58 */
{
    Sim_VitcAdd = 0,
    Sim_VitcSet = 1,
} ESimCmd;

typedef struct                                                          /* line 65 */
{
    ESimCmd cmd;
    u32 count;
    int arg1;
} sim_cmd_t;

struct __switch_state                                                   /* line 71 */
{
    ESwiActiveSource source;
};
typedef struct __switch_state SwitchState;                              /* line 73 */

typedef struct                                                          /* line 182 */
{
    fpga_regs_store_t defaultRegs;      /* defaults set by FPGA_SET_DFLTS_CMD */
    fpga_regs_store_t regs;             /* shadow of the FPGA registers */
    unsigned int fpgaBasePhys;
    u16 *fpgaBaseVirt;
    unsigned int fpgaBaseLen;
    unsigned int base[6];               /* never set (base[1] is the mailbox base) */
    unsigned int pcibase[6];
    unsigned int pcilen[6];
    unsigned int open_cnt;
    struct pci_dev *p_pci_dev;
    void *p_buf;                        /* never allocated (ts2fpga_copy32_block uses it) */
    int IRQLine;
    unsigned int ints_received;
    unsigned int ints_seen;
    unsigned int ints_tmo;
    wait_queue_head_t intQ;
    int cond;                           /* interrupt seen, for MP4050PCIE_FPGA_WAIT4INT */
    struct semaphore iosem;
    unsigned int slave_bytes_written;
    unsigned int slave_bytes_read;
    int fpga_irq_cond;                  /* interrupt seen, for fpga_thread */
    int fpga_thread_num;
    pid_t fpga_pid;
    atomic_t fpga_thread_state;         /* -1: thread has stopped */
    atomic_t fpga_command;              /* 1: stop the thread */
    int tracking_enabled;
    ESyncState sync_state;
    ESyncState last_sync_state;
    u32 jump_test_vitc;
    u32 jump_test_count;
    u32 last_locked_vitc;
    u32 prevVitc;
    u32 last_vitc;
    u32 next_vitc;
    int seedFpgaVitcState;              /* 1: copy sysTc to ppcTc and load, 2: clear load bit */
    spinlock_t statusLock;
    fpga_status_t status;
    cycles_t timeIntr;
    u32 fpga_time_difference[4];
    u32 fpga_interrupt_count;
    u32 fpga_interrupt_min;
    u32 fpga_interrupt_max;
    SwitchState switchStack[TS2FPGA_SWITCH_STACK];
    u32 switchStackLoc;
    spinlock_t simLock;
    sim_cmd_t simCmds[TS2FPGA_NUM_SIM_CMDS];
    u32 simCmdNext;
    u32 simCmdCount;
    int simulateVitc;
    PTsiiFpgaFrameMsg pCurrFrame;
    PTsiiFpgaFrameMsg pNextFrame;       /* frame being set up for the next interrupt */
    TsiiFpgaFrameMsg dmaPipelineBuf[MAX_BUF_PIPELINE_SIZE];
    int dmaPipelineHead;                /* oldest frame not yet released to tsii.x */
    int dmaPipelineNext;                /* next frame to show */
    int dmaPipelineTail;                /* where FPGA_FRAME_SEND_CMD stores */
    void *pDsBuffer;
    void *pUsBuffer;
    int lenDsBuffer;
    int lenUsBuffer;
    int availDsBuffer;
    int availUsBuffer;                  /* bytes of upstream messages waiting for read() */
    struct semaphore availUsBufferSem;
    wait_queue_head_t dsWaitq;
    wait_queue_head_t usWaitq;
    int hideVizBehind;
    int repeatFramesViz;
    int repeatFramesSync;
} ts2fpga_dev_t;

typedef struct                                                          /* line 199 */
{
    int inited;
    int majorDevNo;
    ts2fpga_dev_t **ppDevs;
    u16 devCount;
    u16 probeCount;
    u32 vitcRecoveryCount;
    int verbosity;
} ts2fpga_driver_t;

extern ts2fpga_driver_t g_driver;                                       /* line 202 */

/* verbosity bits (g_driver.verbosity, /proc/driver/ts2fpga_debug) */
#define TS2FPGA_VERB_VIDEO      0x80    /* fpga_thread: blank video when the VITC frame is 0 */

/* ts2fpga_driver.c */
unsigned int fpga_read_reg(unsigned int *addr);
void fpga_write_reg(unsigned int *addr, unsigned int data);
void setup_framerate(unsigned int frame_rate);
void hexdump(unsigned char *p);
void process_msgq_cmds(ts2fpga_dev_t *pDev, void *tmpbuf, uint count);
int ts2fpga_open(struct inode *pInode, struct file *pFile);
int ts2fpga_close(struct inode *pInode, struct file *pFile);
ssize_t ts2fpga_read(struct file *filp, char *buf, size_t count, loff_t *f_pos);
ssize_t ts2fpga_write(struct file *filp, const char *buf, size_t count, loff_t *f_pos);
unsigned int ts2fpga_poll(struct file *filp, poll_table *wait);
void ts2fpga_exit_module(void);

/* ts2fpga_ioctl.c */
int ts2fpga_copy32_block(ts2fpga_dev_t *pDev, unsigned int devicePtr, void *hostPtr, int count,
                         int reading);
int ts2fpga_ioctl(struct inode *inode, struct file *filp, unsigned int cmd, unsigned long arg);

/* ts2fpga_mbox.c */
int ts2fpga_mbox_init(unsigned int fpga_baseaddr);
int ts2fpga_mbox_shutdown(void);

#endif /* _TS2FPGA_H_ */
