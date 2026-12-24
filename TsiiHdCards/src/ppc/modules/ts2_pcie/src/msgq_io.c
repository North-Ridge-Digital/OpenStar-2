/*
 * msgq_io.c - TSII message queues between the host and the PPC (ts2_pcie.ko).
 *
 * Two byte rings live in vshm (BAR0 of the card as the host sees it), administered by a
 * TsiiMsgqAdmin pair at vshm+0x20000 (tsii_msg_structures.h). All four fields are BAR0
 * offsets. Queue 0 (downstream, host -> card) is 4 KB, queue 1 (upstream, card -> host) is
 * 128 KB. The fields are stored in the PPC's native (big-endian) byte order; the packed
 * structure makes gcc access them a byte at a time.
 *
 * Downstream messages that carry a dmaPtr/dmaSize (BLENDER_FRAME_SEND, OFFLINE_DECODER_
 * MPEG_SEND) make the card pull the payload from host memory with the 440SPe DMA1 engine:
 * the outbound PCIe window (POM0) is moved to the 128 MB-aligned host region, a CDB from a
 * pre-built ring is completed and its physical address pushed into the DMA1 command FIFO.
 * The message's dmaPtr is rewritten to the card buffer and boardIndex set before the
 * message is handed to user space (tsii.x) through ts2pcie_read.
 *
 * Function addresses are .text offsets in the original ts2_pcie.ko; "line N" = decl line.
 */
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/wait.h>
#include <linux/jiffies.h>
#include <asm/io.h>
#include <asm/semaphore.h>

#include "ts2_pcie_i.h"

/* line 63, .text+0x5c5c */
void msgq_init(void)
{
    u32 nextBuf;

    g_devdata.pMsgqAdmin = (PTsiiMsgqAdmin)((u8 *)g_devdata.vshm_base + TSII_MSGQ_ADMIN_OFFSET);
    g_devdata.dma_pend = 0;
    g_devdata.ds_avail = 0;
    g_devdata.ds_pend = 0;
    g_devdata.pDsBuffer = kmalloc(TSII_DS_BUFFER_SIZE, GFP_KERNEL);     /* line 71 */
    g_devdata.pUsBuffer = kmalloc(TSII_US_BUFFER_SIZE, GFP_KERNEL);     /* line 72 */
    init_waitqueue_head(&g_devdata.ds_waitq);
    init_waitqueue_head(&g_devdata.us_waitq);
    init_waitqueue_head(&g_devdata.cdb_waitq);
    init_waitqueue_head(&g_devdata.dma_pend_waitq);

    nextBuf = TSII_MSGQ_DS_START;
    g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].start = nextBuf;
    nextBuf += TSII_MSGQ_DS_END - TSII_MSGQ_DS_START;
    g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].end = nextBuf;
    g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].next_wr = g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].start;
    g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].next_rd = g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].start;

    g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].start = nextBuf;
    nextBuf += TSII_MSGQ_US_END - TSII_MSGQ_US_START;
    g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].end = nextBuf;
    g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].next_wr = g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].start;
    g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].next_rd = g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].start;
}

/* line 111, .text+0x5c48: ts2_irqhandler on INBELL_MSGQ_INTR */
void msgq_handle_interrupt(void)
{
    if (g_devdata.dma_pend == 0)
        msgq_read_downstream();
}

/* line 122, .text+0x4c90 */
uint msgq_room(TSII_MSGQ_NUM qNdx)
{
    uint rd = g_devdata.pMsgqAdmin[qNdx].next_rd;
    uint wr = g_devdata.pMsgqAdmin[qNdx].next_wr;
    uint end = g_devdata.pMsgqAdmin[qNdx].end;
    uint start = g_devdata.pMsgqAdmin[qNdx].start;
    uint room;

    if (rd > wr)
        room = rd - wr - 1;
    else
        room = (end - start) - (wr - rd) - 1;

    if (TS2Dbg_verbosity & TS2DBG_MSGQ)
        printk("msgq_room returning %d\n", room);
    return room;
}

/* line 139, .text+0x4ec8 */
void msgq_write_upstream(void *buf, uint size, uint priority)
{
    void *currSrcPtr = buf;
    uint chunkSz;
    uint reserved_room;

    /* non-zero priority keeps 4 KB of the ring free for priority-0 traffic */
    reserved_room = priority ? MSGQ_PRIORITY_RESERVE : 0;

    {
        uint rd = g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].next_rd;
        uint wr = g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].next_wr;
        uint start = g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].start;
        uint end = g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].end;

        if (msgq_room(MSGQ_UPSTREAM) < size + reserved_room)
        {
            printk("priority level %d msgq_write_upstream FULL!", priority);
            printk("rd=0x%08x  wr=0x%08x  start=0x%08x  end=0x%08x\n", rd, wr, start, end);
            return;
        }

        chunkSz = msgq_contig_write_size(MSGQ_UPSTREAM);
        if (size > chunkSz)
        {
            uint remainder;

            memcpy((u8 *)g_devdata.vshm_base + wr, currSrcPtr, chunkSz);
            remainder = size - chunkSz;
            if (TS2Dbg_verbosity & TS2DBG_MSGQ)
                printk("msgq_write_upstream wrote chunkSz=%d bytes\n", chunkSz);
            currSrcPtr = (u8 *)currSrcPtr + chunkSz;
            memcpy((u8 *)g_devdata.vshm_base + start, currSrcPtr, remainder);
            wr = start + remainder;
            if (TS2Dbg_verbosity & TS2DBG_MSGQ)
                printk("msgq_write_upstream wrote remainder=%d bytes\n", remainder);
            if (TS2Dbg_verbosity & TS2DBG_MSGQ)
                printk("msgq_write_upstream WRAP rd=0x%x wr=0x%x\n", rd, wr);
        }
        else
        {
            memcpy((u8 *)g_devdata.vshm_base + wr, currSrcPtr, size);
            if (TS2Dbg_verbosity & TS2DBG_MSGQ)
                printk("W%d ", size);
            wr += size;
            if (wr == end)
            {
                if (TS2Dbg_verbosity & TS2DBG_MSGQ)
                    printk("S");
                wr = start;
            }
        }

        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("Q rd=0x%x wr=0x%x  ", rd, wr);
        g_devdata.pMsgqAdmin[MSGQ_UPSTREAM].next_wr = wr;
    }
}

/* line 216, .text+0x4a38 */
uint msgq_contig_write_size(TSII_MSGQ_NUM qNdx)
{
    uint rd = g_devdata.pMsgqAdmin[qNdx].next_rd;
    uint wr = g_devdata.pMsgqAdmin[qNdx].next_wr;
    uint end = g_devdata.pMsgqAdmin[qNdx].end;
    uint start = g_devdata.pMsgqAdmin[qNdx].start;
    uint room;

    if (rd > wr)
    {
        room = rd - wr - 1;
    }
    else
    {
        room = end - wr;
        if (rd <= start)    /* reader at the start: writing up to end would make wr == rd */
            room--;
    }
    return room;
}

/* line 250, .text+0x5a50 */
void msgq_read_downstream(void)
{
    uint chunk_size;
    uint num_read;

    chunk_size = msgq_contig_read_size(MSGQ_DOWNSTREAM);
    if (TS2Dbg_verbosity & TS2DBG_MSGQ)
        printk("msgq_read_downstream chunk_size = 0x%x\n", chunk_size);

    if (down_interruptible(&g_devdata.semDsBuffer))                     /* line 258 */
        return;

    num_read = 0;
    while (chunk_size)
    {
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("msgq_read_downstream next chunk_size = %d\n", chunk_size);
        num_read += msgq_read(MSGQ_DOWNSTREAM, chunk_size,
                              (u8 *)g_devdata.pDsBuffer + g_devdata.ds_avail + num_read);
        chunk_size = msgq_contig_read_size(MSGQ_DOWNSTREAM);
    }

    if (num_read && g_devdata.dma_pend == 0)
    {
        if (num_read > 4000)
            printk("num_read=%d\n", num_read);
        msgq_process_cmds((u8 *)g_devdata.pDsBuffer + g_devdata.ds_avail, num_read);
        up(&g_devdata.semDsBuffer);                                     /* line 288 */
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("Waking up any reads. avail = %d\n", g_devdata.ds_avail);
        wake_up_interruptible(&g_devdata.ds_waitq);
    }
    else
    {
        up(&g_devdata.semDsBuffer);                                     /* line 296 */
    }
}

int read_reliabily_max;                                                 /* line 302 */

/* line 305, .text+0x4b1c: read a word the host may be updating until three consecutive
 * reads agree (the PCIe write from the host is not atomic with respect to these reads) */
uint read_reliabily(uint *p_)
{
    volatile uint *p = p_;
    uint val;
    uint last;
    int i = 0;
    int n = 1;

    val = *p;
    for (;;)
    {
        last = *p;
        if (last != val)
            i = 0;
        else if (++i > 2)
            break;
        n++;
        val = *p;
    }
    if (read_reliabily_max < n)
        read_reliabily_max = n;
    return val;
}

/* line 337, .text+0x4b6c */
uint msgq_contig_read_size(TSII_MSGQ_NUM qNdx)
{
    uint rd;
    uint wr;
    uint retVal;

    rd = g_devdata.pMsgqAdmin[qNdx].next_rd;
    wr = read_reliabily((uint *)&g_devdata.pMsgqAdmin[qNdx].next_wr);
    if (rd > wr)
    {
        retVal = g_devdata.pMsgqAdmin[qNdx].end - rd;
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("msgq_contig_read_size rd=0x%08x  wr=0x%08x  WRAP  returning %d\n", rd, wr, retVal);
    }
    else
    {
        retVal = wr - rd;
    }
    if (retVal && (TS2Dbg_verbosity & TS2DBG_MSGQ))
        printk("msgq_contig_read_size rd=0x%08x  wr=0x%08x  returning %d\n", rd, wr, retVal);
    return retVal;
}

/* line 366, .text+0x4da8 */
uint msgq_read(TSII_MSGQ_NUM qNdx, uint count, void *buf)
{
    uint rd = g_devdata.pMsgqAdmin[qNdx].next_rd;

    if (TS2Dbg_verbosity & TS2DBG_MSGQ)
        printk("msgq_read count=%d\n", count);
    memcpy(buf, (u8 *)g_devdata.vshm_base + rd, count);
    rd += count;
    if (rd >= g_devdata.pMsgqAdmin[qNdx].end)
        rd = g_devdata.pMsgqAdmin[qNdx].start;
    g_devdata.pMsgqAdmin[qNdx].next_rd = rd;
    return count;
}

/* line 385, .text+0x5180 */
void msgq_process_cmds(void *tmpbuf, uint count)
{
    PTsiiMsgHeader pMsgHdr = (PTsiiMsgHeader)tmpbuf;
    u32 hostBaseAddr;
    u32 offset;
    uint curr;
    unsigned long jiffTime;

    if (TS2Dbg_verbosity & TS2DBG_MSGQ)
        printk("msgq_process_cmds pMsgHdr = %p  tmpbuf = %p  count = %d\n", pMsgHdr, tmpbuf, count);

    jiffTime = jiffies;
    /* INFERRED: "usec" printed as 1000 * jiffies (HZ = 1000 on the card) */
    if (TS2Dbg_verbosity & TS2DBG_DMA)
        printk("S1 DMA = %ld usec count = %d\n", 1000 * (jiffies - g_devdata.jiffTime), count);
    g_devdata.jiffTime = jiffTime;
    g_devdata.ds_pend += count;

    curr = 0;
    while (curr < count)
    {
        pMsgHdr = (PTsiiMsgHeader)((u8 *)tmpbuf + curr);

        if (pMsgHdr->signature != TSII_MSG_SIGNATURE)
        {
            uint rd = g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].next_rd;
            uint wr = g_devdata.pMsgqAdmin[MSGQ_DOWNSTREAM].next_wr;

            printk("msgq_process_cmds ERROR signature = 0x%08x, rd=%X, wr=%X, c=%d, avail=%d\n",
                   pMsgHdr->signature, rd, wr, count, g_devdata.ds_avail);
            curr++;     /* resynchronise one byte at a time */
            continue;
        }

        curr += pMsgHdr->msgSize;
        if (TS2Dbg_verbosity & TS2DBG_MSGQ)
            printk("msgq_process_cmd msgSize = 0x%04x  command = 0x%02x  opcode = 0x%02x  dmaPtr=0x%08x  dmaSize=0x%08x\n",
                   pMsgHdr->msgSize, pMsgHdr->command, pMsgHdr->opcode,
                   pMsgHdr->dmaPtr, pMsgHdr->dmaSize);

        if (pMsgHdr->dmaPtr != 0 && pMsgHdr->dmaSize != 0)
        {
            unsigned int i;
            dma_cdb_t *pcdb_next;
            u32 cdbPhysAddr;

            hostBaseAddr = pMsgHdr->dmaPtr & ~(TS2_PCIE_WINDOW_SIZE - 1);
            if (hostBaseAddr != g_devdata.hostBaseAddr)
            {
                /* the window may only move once no DMA uses it */
                while (g_devdata.dma_pend > 0)
                {
                    if (TS2Dbg_verbosity & TS2DBG_DMA)
                        printk("Waiting for dma_pend (%d) to drain before moving POM0LAL\n",
                               g_devdata.dma_pend);
                    if (wait_event_interruptible(g_devdata.dma_pend_waitq,     /* line 451 */
                                                 g_devdata.dma_pend == 0))
                        printk("ERROR Signal while waiting for dma_pend (%d) to drain preceeding POM0LAL change.\n",
                               g_devdata.dma_pend);
                    if (TS2Dbg_verbosity & TS2DBG_DMA)
                        printk("Awoke\n");
                }
                if (TS2Dbg_verbosity & TS2DBG_DMA)
                    printk("Moving POM0LAL to 0x%08x\n", hostBaseAddr);
                iowrite32(0, (u8 *)g_devdata.cfgstart + PECFG_POM0LAH);                 /* line 459 */
                iowrite32(hostBaseAddr, (u8 *)g_devdata.cfgstart + PECFG_POM0LAL);      /* line 460 */
                g_devdata.hostBaseAddr = hostBaseAddr;
            }
            offset = pMsgHdr->dmaPtr - hostBaseAddr;

            if (pMsgHdr->opcode == BLENDER_OPCODE && pMsgHdr->command == BLENDER_FRAME_SEND_CMD)
            {
                pcdb_next = g_devdata.i2o_cdbs_wr + 1;
                if (pcdb_next == g_devdata.i2o_cdbs_end)
                    pcdb_next = g_devdata.i2o_cdbs;
                g_devdata.i2o_cdbs_wr = pcdb_next;
                if (TS2Dbg_verbosity & TS2DBG_DMA)
                    printk("i2o_cdbs_wr = %p\n", pcdb_next);
                i = pcdb_next - g_devdata.i2o_cdbs;
                cdbPhysAddr = g_devdata.i2o_cdbs_phys[i];
                if (TS2Dbg_verbosity & TS2DBG_DMA)
                    printk("msgq_process_cmds submitting DMA request for i2o_cdbs_phys[%d]= 0x%08x\n",
                           i, cdbPhysAddr);
                pMsgHdr->dmaPtr = (u32)g_devdata.dmaframe + i * FRAME_BUFFER_SIZE;
                ((PTsiiFrameMsg)pMsgHdr)->boardIndex = i;
            }
            else if (pMsgHdr->opcode == OFFLINE_DECODER_OPCODE &&
                     pMsgHdr->command == OFFLINE_DECODER_MPEG_SEND_CMD)
            {
                pcdb_next = g_devdata.i2o_ofldec_cdbs_wr + 1;
                if (pcdb_next == g_devdata.i2o_ofldec_cdbs_end)
                    pcdb_next = g_devdata.i2o_ofldec_cdbs;
                g_devdata.i2o_ofldec_cdbs_wr = pcdb_next;
                if (TS2Dbg_verbosity & TS2DBG_DMA)
                    printk("i2o_ofldec_cdbs_wr = %p\n", pcdb_next);
                i = pcdb_next - g_devdata.i2o_ofldec_cdbs;
                cdbPhysAddr = g_devdata.i2o_ofldec_cdbs_phys[i];
                if (TS2Dbg_verbosity & TS2DBG_DMA)
                    printk("msgq_process_cmds submitting DMA request for i2o_ofldec_cdbs_phys[%d]= 0x%08x\n",
                           i, cdbPhysAddr);
                pMsgHdr->dmaPtr = (u32)g_devdata.dmaoffline + i * OFFLINE_PACKET_SIZE;
                ((PTsiiFrameMsg)pMsgHdr)->boardIndex = i;
            }
            else
            {
                printk("ERROR, unsupported DMA request\n");
                continue;
            }

            g_devdata.dma_pend++;
            if (TS2Dbg_verbosity & TS2DBG_DMA)
                printk("Submitting DMA req PCIE -> DDR2 0x%08x bytes\n", pMsgHdr->dmaSize);

            /* source: PCIe outbound window; destination (sg2) was set in ts2_linux_init */
            pcdb_next->sg1u = cpu_to_le32(0x0000000D);
            pcdb_next->sg1l = cpu_to_le32(offset | TS2_PCIE_WINDOW_BUS);                /* line 533 */
            pcdb_next->cnt = cpu_to_le32(pMsgHdr->dmaSize);                             /* line 534 */
            if (TS2Dbg_verbosity & TS2DBG_DMA)
                printk("pcdb_next sg1l= 0x%08x sg1u=0x%08x cnt=0x%08x\n",                 /* line 536 */
                       le32_to_cpu(pcdb_next->sg1l), le32_to_cpu(pcdb_next->sg1u),
                       le32_to_cpu(pcdb_next->cnt));

            iowrite32(cdbPhysAddr, (u8 *)g_devdata.i2odma_start + I2O_DMA1_CPFPL);       /* line 540 */
        }
        else if (pMsgHdr->opcode == DISPATCHER_OPCODE && pMsgHdr->command == DISPATCHER_DRIVER_INIT_CMD)
        {
            printk("msgq_process_cmds: Got DISPATCHER_DRIVER_INIT_CMD\n");
            if (g_devdata.needCreditInit)
            {
                /* first host driver start since boot/shutdown: hand out the credits */
                TsiiFrameCreditMsg cred_msg;                                            /* line 549 */

                cred_msg.header.signature = TSII_MSG_SIGNATURE;
                cred_msg.header.msgSize = sizeof(TsiiMpegCreditMsg);
                cred_msg.header.command = OFFLINE_DECODER_MPEG_CREDIT_CMD;
                cred_msg.header.opcode = OFFLINE_DECODER_OPCODE;
                cred_msg.credits = TOTAL_OFFLINE_PACKETS;
                printk("msgq_process_cmds: WRITING %d OFFLINE_DECODER_MPEG_CREDIT_CMD credits\n",
                       cred_msg.credits);
                msgq_write_upstream(&cred_msg, sizeof(TsiiMpegCreditMsg), 0);

                cred_msg.header.signature = TSII_MSG_SIGNATURE;
                cred_msg.header.msgSize = sizeof(TsiiFrameCreditMsg);
                cred_msg.header.command = BLENDER_FRAME_CREDIT_CMD;
                cred_msg.header.opcode = BLENDER_OPCODE;
                cred_msg.credits = TOTAL_FRAME_BUFFERS - 1;
                printk("msgq_process_cmds: WRITING %d BLENDER_FRAME_CREDIT_CMD credits\n",
                       cred_msg.credits);
                msgq_write_upstream(&cred_msg, sizeof(TsiiFrameCreditMsg), 0);

                printk("msgq_process_cmds: sending MSGQ_INTR to Host...\n");
                ts2_vshm_send_signal(reason_msgq_message, 0);
                g_devdata.needCreditInit = 0;
            }
        }
        else if (pMsgHdr->opcode == DISPATCHER_OPCODE && pMsgHdr->command == DISPATCHER_DRIVER_SHUTDOWN_CMD)
        {
            printk("msgq_process_cmds: Got DISPATCHER_DRIVER_SHUTDOWN_CMD\n");
            g_devdata.needCreditInit = 1;
        }
    }

    /* every DMA of this batch must finish before tsii.x may see the messages */
    while (g_devdata.dma_pend > 0)
    {
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("Waiting for dma_pend (%d) to drain\n", g_devdata.dma_pend);
        if (wait_event_interruptible(g_devdata.dma_pend_waitq, g_devdata.dma_pend == 0))   /* line 591 */
            printk("ERROR Signal while waiting for dma_pend (%d) to drain.\n", g_devdata.dma_pend);
        if (TS2Dbg_verbosity & TS2DBG_DMA)
            printk("Done\n");
    }

    jiffTime = jiffies;
    if (TS2Dbg_verbosity & TS2DBG_DMA)
        printk("S4 DMA = %ld usec\n", 1000 * (jiffies - g_devdata.jiffTime));
    g_devdata.ds_pend -= count;
    g_devdata.jiffTime = jiffTime;
    g_devdata.ds_avail += count;
}
