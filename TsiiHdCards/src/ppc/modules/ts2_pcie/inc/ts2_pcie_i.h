/*
 * ts2_pcie_i.h - internal definitions of the ts2_pcie module.
 *
 * Every type below is from the DWARF of ts2_pcie.ko (this header's decl lines 68..675).
 * Preprocessor constants do not survive in DWARF 2: their values are taken from the code
 * (the function and address are given with each); their names are INFERRED unless a
 * string in the binary spells them (TOTAL_FRAME_BUFFERS, MSGQ_INTR, POM0LAL, ...).
 */
#ifndef _TS2_PCIE_I_H_
#define _TS2_PCIE_I_H_

#include <linux/types.h>
#include <linux/list.h>
#include <linux/spinlock.h>
#include <linux/wait.h>
#include <linux/interrupt.h>
#include <linux/dmaengine.h>
#include <asm/semaphore.h>
#include <asm/timex.h>

#include "tsii_linux_types.h"
#include "tsii_msg_structures.h"
#include "fpga_defs.h"
#include "hmc_io.h"
#include "imc.h"
#include "ts2_pcie.h"

/* ---- 440SPe physical map used by the module (ioremap64 calls in ts2_linux_init,
 *      .text+0xbfc) -------------------------------------------------------------- */
#define TS2_PCIE_WINDOW_PHYS    0xDB0000000ULL  /* PCIe outbound window to host memory */
#define TS2_PCIE_WINDOW_SIZE    0x08000000      /* "128M pcie_window_base" */
#define TS2_PCIE_WINDOW_BUS     0xB0000000      /* the same window as a 32-bit DMA address */
#define TS2_VSHM_PHYS           0x0A800000ULL   /* shared memory the host sees through BAR0 */
#define TS2_VSHM_SIZE           0x00400000
#define TS2_PCIE_CFG_PHYS       0xD00000000ULL  /* PCIe port 0 local config space */
#define TS2_PCIE_CFG_SIZE       0x1000
#define TS2_I2O_PHYS            0x400100000ULL  /* I2O0 + DMA0/DMA1 register block */
#define TS2_I2O_SIZE            0x100
#define TS2_PCIE_INTR_PHYS      0x400300000ULL  /* PCIe interrupt handler (PEIH) registers */
#define TS2_PCIE_INTR_SIZE      0x100
#define TS2_DMA_PHYS            0x0AC00000      /* DMA buffer area (frames, packets, ip data) */
#define TS2_DMA_SIZE            0x14A00000

/* DMA buffer area layout (ts2_linux_init / ts2_linux_alloc) */
#define FRAME_BUFFER_SIZE       0x900000        /* 512-byte TsiiFrameHeader + video/audio/data */
#define TOTAL_FRAME_BUFFERS     30              /* name from TS2_Linux_Alloc_Frames' message */
#define ONLINE_PACKET_SIZE      0x800000
#define TOTAL_ONLINE_PACKETS    3
#define OFFLINE_PACKET_SIZE     0x800000
#define TOTAL_OFFLINE_PACKETS   3
#define IP_DATA_SIZE            0x200000
#define TOTAL_IP_DATA           6
#define DMA_FRAME_OFFSET        0
#define DMA_ONLINE_OFFSET       (TOTAL_FRAME_BUFFERS * FRAME_BUFFER_SIZE)                       /* 0x10E00000 */
#define DMA_OFFLINE_OFFSET      (DMA_ONLINE_OFFSET + TOTAL_ONLINE_PACKETS * ONLINE_PACKET_SIZE)  /* 0x12600000 */
#define DMA_IPDATA_OFFSET       (DMA_OFFLINE_OFFSET + TOTAL_OFFLINE_PACKETS * OFFLINE_PACKET_SIZE) /* 0x13E00000 */
#define TOTAL_BUFFERS           (TOTAL_FRAME_BUFFERS + TOTAL_ONLINE_PACKETS + TOTAL_OFFLINE_PACKETS + TOTAL_IP_DATA)

#define DMA_QUEUE_SIZE          6
#define FRAME_PARAMS_LIST_SIZE  36

/* ---- vshm map (offsets from vshm_base) -------------------------------------------- */
#define TSII_MSGQ_ADMIN_OFFSET  0x20000         /* msgq_init: TsiiMsgqAdmin[2] (TSII_MSGQ_START) */
#define TSII_MSGQ_DS_START      0x20100         /* downstream (host -> card) ring, 4 KB */
#define TSII_MSGQ_DS_END        0x21100
#define TSII_MSGQ_US_START      0x21100         /* upstream (card -> host) ring, 128 KB */
#define TSII_MSGQ_US_END        0x41100
#define TSII_DS_BUFFER_SIZE     0x1000          /* kmalloc in msgq_init (4 KB slab) */
#define TSII_US_BUFFER_SIZE     0x20000         /* kmalloc in msgq_init (128 KB slab) */
#define MSGQ_PRIORITY_RESERVE   0x1000          /* msgq_write_upstream: room kept for priority writes */
#define TSII_MSG_SIGNATURE      0x13377331      /* TsiiMsgHeader.signature */

/* ---- I2O / DMA register offsets from i2odma_start (names as printed by
 *      ts2pcie_read_proc_regs, .text+0x246c) ----------------------------------------- */
#define I2O0_ISTS               0x00
#define I2O0_ISEAT              0x04
#define I2O0_ISEAD              0x08
#define I2O0_IDBEL              0x20            /* inbound doorbell (host -> card) */
#define I2O0_IHIS               0x30
#define I2O0_IHIM               0x34
#define I2O0_IOPIS              0x50
#define I2O0_IOPIM              0x54
#define I2O0_IOFLHT             0x68
#define I2O0_IDBELC             0x70            /* INFERRED name: inbound doorbell clear (ts2_irqhandler) */
#define I2O0_ICTL               0x74
#define I2O0_IIMCFG             0x80            /* INFERRED name (written 0x000FF100 in ts2_linux_init) */
#define I2O0_FREECDB_HEAD_TAIL  0x90
#define I2O0_IIFMC              0x98
#define I2O0_IODB               0x9C            /* outbound doorbell (card -> host interrupt) */
#define I2O0_IFBAL              0xA4
#define I2O0_IFBAH              0xA8
#define I2O0_IFSIZ              0xAC
#define I2O_DMA0_CFG            0x114
#define I2O_DMA1_CPFPL          0x200           /* INFERRED name: DMA1 command-pointer FIFO */
#define I2O_DMA1_CSFPL          0x208           /* INFERRED name: DMA1 completion-status FIFO (low) */
#define I2O_DMA1_CSFPH          0x20C           /* INFERRED name: (high) */
#define I2O_DMA1_CFG            0x214

/* PCIe interrupt handler block (from g_pcieintrbase) */
#define PEIH_MSIMAP             0x28            /* name from ts2_linux_init's message */

/* PCIe port config space (from cfgstart) */
#define PECFG_ID                0x00
#define PECFG_CMDSTATUS         0x04
#define PECFG_IOBASE            0x1C
#define PECFG_BAR0L             0x10
#define PECFG_BAR0H             0x14
#define PECFG_BAR2L             0x20
#define PECFG_BAR2H             0x24
#define PECFG_INTLNPN           0x3C
#define PECFG_OMCAP             0x48
#define PECFG_ECCAPID           0x58
#define PECFG_ECLNKCAP          0x64
#define PECFG_ECLNKCTL          0x68
#define PECFG_POM0LAL           0x380           /* outbound map 0: host base (POM0LAL) */
#define PECFG_POM0LAH           0x384

/* doorbell bits, card -> host (ts2_vshm_send_signal, .text+0x13c) */
#define OUTBELL_HMC_MESSAGE     0x00000100
#define OUTBELL_FRAME_DMA_OVER  0x00000200
#define OUTBELL_ONLINE_DMA_OVER 0x00000400
#define OUTBELL_OFFLINE_DMA_OVER 0x00000800
#define OUTBELL_IPDATA_DMA_OVER 0x00001000
#define OUTBELL_IMC_MESSAGE     0x00002000
#define OUTBELL_MSGQ_INTR       (1 << 30)       /* = tsii_hardware_registers.h OUTBELL_MSGQ_INTR */
#define OUTBELL_TEST_INTR       0x00000002      /* ts2_irqhandler, TEST INTR reply */

/* doorbell bits, host -> card (ts2_irqhandler, .text+0x3588) */
#define INBELL_PPC_RESET        0x00000001
#define INBELL_TEST_INTR        0x00000002
#define INBELL_HMC_MESSAGE      0x00000100      /* name from ts2_irqhandler's message */
#define INBELL_MSGQ_INTR        (1 << 30)

/* UIC interrupt numbers (request_irq in ts2_linux_init) */
#define TS2_DMA1_CS_FIFO_IRQ    22
#define TS2_DOORBELL_IRQ        23
#define TS2_I2O_ERROR_IRQ       55

/* TS2Dbg_verbosity bits */
#define TS2DBG_MSGQ             0x1
#define TS2DBG_DMA              0x2

#define TS2PCIE_MAJOR           123
#define TS2PCIE_IOC_MAGIC       'K'
#define TS2PCIE_IOC_MAXNR       0x1F
#define TS2PCIE_IOC_VERSION     _IO(TS2PCIE_IOC_MAGIC, 1)
#define TS2PCIE_VERSION_MAJOR   1
#define TS2PCIE_VERSION_MINOR   0

/* ---- types (DWARF) --------------------------------------------------------------- */

typedef struct _dma_cdb
{
    u8  pad0[2];
    u8  attr;
    u8  opc;
    u32 sg1u;
    u32 sg1l;
    u32 cnt;
    u32 sg2u;
    u32 sg2l;
    u32 sg3u;
    u32 sg3l;
} dma_cdb_t;

#define DMA_CDB_OPC_MV_SG1_SG2  0x01            /* INFERRED name; value from ts2_linux_init */
#define DMA_CDB_SG_PCIE         0x0D000000      /* sg1u for PCIe source (msgq_process_cmds) */
#define DMA_CDB_SG_PCIE_WINDOW  0xB0000000      /* sg1l high bits for the host window */

enum send_signal_reason
{
    reason_frame_buff_dma_over,
    reason_online_pkt_dma_over,
    reason_offline_pkt_dma_over,
    reason_ipdata_pkt_dma_over,
    reason_hmc_message,
    reason_imc_message,
    reason_async_signal,
    reason_msgq_message
};

struct buffer_queue
{
    struct list_head  queue;
    spinlock_t        lock;
    enum queue_id     id;
    int               count;
    wait_queue_head_t wq;
};

struct buffer
{
    struct list_head queue;
    void            *buffer;
    dma_addr_t       dma_buffer;
    dma_addr_t       host_buffer;
    unsigned int     size;
    unsigned int     dma_trns_size;
    enum buffer_type buffertype;
    FrameParams     *pFrameParams;
    u32              frameSerial;
};

typedef struct _dma_entry
{
    enum queue_id qid;
    FrameParams  *pFrameParams;
    u32           hostAddr;
    u32           dmaSize;
} DmaEntry;

typedef struct _dma_queue
{
    struct tasklet_struct dmaTasklet;
    spinlock_t            lock;
    DmaEntry              queue[DMA_QUEUE_SIZE];
    int                   head;
    int                   tail;
    int                   count;
} DmaQueue;

typedef struct __imc_data
{
    spinlock_t lock;
    u32        nextSerial;
    IMCInfo   *pIMC;
} IMCData;

typedef struct __switch_events
{
    struct list_head queue;
    spinlock_t       lock;
} SwitchEvents;

typedef struct _ts2_devdata
{
    void                     *vshm_base;
    void                     *cfgstart;
    int                       irq;
    void                     *dmastart;
    void                     *dmaframe;
    void                     *dmaonline;
    void                     *dmaoffline;
    void                     *dmaipdata;
    void                     *i2odma_start;
    spinlock_t                dmalock;
    int                       dmaop;
    struct dma_chan          *dmachan;
    DmaQueue                  dmaQueue;
    FrameParams               frameParamsList[FRAME_PARAMS_LIST_SIZE];
    int                       frameParamsNext;
    struct dma_client         dmaclient;
    dma_cookie_t              cookie;
    struct dma_async_tx_descriptor *tx;
    struct dma_device        *dmadev;
    SwitchEvents              switchData;
    THmcData                  hmc;
    IMCData                   imc;
    cycles_t                  timeDmaInit;
    cycles_t                  timeDmaQueue;
    unsigned long             jiffTime;
    dma_addr_t               *i2o_cdbs_phys;
    dma_cdb_t                *i2o_cdbs;
    dma_cdb_t                *i2o_cdbs_rd;
    dma_cdb_t                *i2o_cdbs_wr;
    dma_cdb_t                *i2o_cdbs_end;
    dma_addr_t               *i2o_ofldec_cdbs_phys;
    dma_cdb_t                *i2o_ofldec_cdbs;
    dma_cdb_t                *i2o_ofldec_cdbs_rd;
    dma_cdb_t                *i2o_ofldec_cdbs_wr;
    dma_cdb_t                *i2o_ofldec_cdbs_end;
    PTsiiMsgqAdmin            pMsgqAdmin;
    void                     *pDsBuffer;
    void                     *pUsBuffer;
    int                       ds_avail;
    int                       ds_pend;
    wait_queue_head_t         ds_waitq;
    wait_queue_head_t         us_waitq;
    wait_queue_head_t         cdb_waitq;
    int                       dma_pend;
    wait_queue_head_t         dma_pend_waitq;
    int                       majorDevNo;
    u32                       hostBaseAddr;
    void                     *pcie_window_base;
    int                       useDMA;
    int                       needCreditInit;
    struct semaphore          semUsBuffer;
    struct semaphore          semDsBuffer;
} TS2DevData;

extern TS2DevData g_devdata;
extern int TS2Dbg_verbosity;

/* ts2_driver.c */
int ts2_vshm_send_signal(enum send_signal_reason res, int sig);

/* msgq_io.c */
void msgq_init(void);
void msgq_handle_interrupt(void);
uint msgq_room(TSII_MSGQ_NUM qNdx);
void msgq_write_upstream(void *buf, uint size, uint priority);
uint msgq_contig_write_size(TSII_MSGQ_NUM qNdx);
void msgq_read_downstream(void);
uint read_reliabily(uint *p_);
uint msgq_contig_read_size(TSII_MSGQ_NUM qNdx);
uint msgq_read(TSII_MSGQ_NUM qNdx, uint count, void *buf);
void msgq_process_cmds(void *tmpbuf, uint count);

/* imc_io.c */
void ts2_init_imc(void);

#endif /* _TS2_PCIE_I_H_ */
