/*
 * hmc_io.c - Host Message Channel, card side (ts2_pcie.ko).
 *
 * Reconstructed from ts2_pcie.ko (6.14.0.5675, identical on TSTORM2 and MISTRAL). Each
 * function carries its .text offset in the original object; names, prototypes and locals
 * are from the DWARF; decl lines of the original are given as "line N".
 *
 * Protocol: the host writes a command (THmcMsgHeader + payload) into the channel's command
 * buffer in vshm, sets THmcInfo.cmdFlags[ch] and rings INBELL_HMC_MESSAGE. The card copies
 * the flags in the doorbell interrupt, a tasklet consumes them; a user-space reader blocked
 * in hmc_read_cmd (TS2_Linux_Hmc_Read_Cmd) wakes when the whole command has arrived, reads
 * the payload in place (mmap of vshm), and answers with hmc_write_rsp, which copies the
 * response into the channel's response buffer, sets rspFlags[ch] and rings
 * OUTBELL_HMC_MESSAGE. Long messages travel in HMC_MAX_PAYLOAD segments acknowledged with
 * HmcMsgFlag_AckPartial.
 */
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/string.h>
#include <linux/wait.h>
#include <asm/uaccess.h>

#include "ts2_pcie_i.h"

static void process_commands(void);
static void process_command(THmcChannel *pChannel);
static void read_msg_header(THmcChannel *pChannel, THmcMsgHeader *pHeader);
static void read_msg_segment(THmcChannel *pChannel, THmcMsgHeader *pHeader);
static void write_msg_header(THmcChannel *pChannel, THmcMsgHeader *pHeader);
static void write_msg_segment(THmcChannel *pChannel, void *pUserBuf, u32 bufLen);
static void message_tasklet(unsigned long data);

/* line 29, .text+0x4234 */
void hmc_init(void)
{
    int i;

    g_devdata.hmc.pHmcInfo = (THmcInfo *)((u8 *)g_devdata.vshm_base + HMC_INFO_OFFSET);

    for (i = 0; i < HMC_MAX_CHANNELS; i++)
    {
        THmcChannel *pChannel = &g_devdata.hmc.td.channels[i];

        pChannel->channelNo = i;
        pChannel->state = ChannelState_Idle;
        spin_lock_init(&pChannel->lock);
        pChannel->pCmdBuf = (u8 *)g_devdata.vshm_base + HMC_BUFFERS_OFFSET + i * HMC_CHANNEL_STRIDE;
        pChannel->pRspBuf = (u8 *)pChannel->pCmdBuf + HMC_BUFFER_SIZE;
        pChannel->bytesIn = 0;
        pChannel->bytesOut = 0;
        init_waitqueue_head(&pChannel->waitQueue);
    }

    tasklet_init(&g_devdata.hmc.td.tasklet, message_tasklet, 0);
    spin_lock_init(&g_devdata.hmc.td.syncLock);
    INIT_LIST_HEAD(&g_devdata.hmc.td.incomingQueue);                    /* line 69 */
    g_devdata.hmc.td.signals = 0;
    spin_lock_init(&g_devdata.hmc.td.bufLock);
}

/* line 80, .text+0x4090 */
void hmc_fini(void)
{
}

/* line 85, .text+0x42e0: called from ts2_irqhandler on INBELL_HMC_MESSAGE */
void hmc_handle_interrupt(void)
{
    unsigned long flags;
    int i;

    spin_lock_irqsave(&g_devdata.hmc.td.syncLock, flags);
    for (i = 0; i < HMC_MAX_CHANNELS; i++)
        g_devdata.hmc.td.cmdFlags[i] |= g_devdata.hmc.pHmcInfo->cmdFlags[i];
    g_devdata.hmc.td.signals |= HmcSignal_Command;
    spin_unlock_irqrestore(&g_devdata.hmc.td.syncLock, flags);

    tasklet_schedule(&g_devdata.hmc.td.tasklet);                        /* line 107 */
}

/* line 112, .text+0x43c8 */
static void message_tasklet(unsigned long data)
{
    unsigned long flags;
    u32 signals;
    THmcMsgDescriptor *pMsgDesc;

    spin_lock_irqsave(&g_devdata.hmc.td.syncLock, flags);
    signals = g_devdata.hmc.td.signals;
    g_devdata.hmc.td.signals = 0;
    spin_unlock_irqrestore(&g_devdata.hmc.td.syncLock, flags);

    if (signals & HmcSignal_Command)
        process_commands();                                             /* line 138 */

    /* The incoming-message queue is drained but nothing is ever queued on it in this
     * build (no list_add on incomingQueue anywhere in the module). */
    {
        struct list_head *pEntry;

        while (1)
        {
            spin_lock_irqsave(&g_devdata.hmc.td.syncLock, flags);
            if (list_empty(&g_devdata.hmc.td.incomingQueue))            /* line 149 */
                break;
            pEntry = g_devdata.hmc.td.incomingQueue.next;
            list_del(pEntry);                                           /* line 157 */
            spin_unlock_irqrestore(&g_devdata.hmc.td.syncLock, flags);
            pMsgDesc = list_entry(pEntry, THmcMsgDescriptor, entry);
            (void)pMsgDesc;
        }
        spin_unlock_irqrestore(&g_devdata.hmc.td.syncLock, flags);
    }
}

/* line 168: inlined into message_tasklet */
static void process_commands(void)
{
    u32 cmdFlags[HMC_MAX_CHANNELS];
    u32 channel;
    unsigned long flags;

    spin_lock_irqsave(&g_devdata.hmc.td.syncLock, flags);
    memcpy(cmdFlags, g_devdata.hmc.td.cmdFlags, sizeof(cmdFlags));
    memset(g_devdata.hmc.td.cmdFlags, 0, sizeof(g_devdata.hmc.td.cmdFlags));
    spin_unlock_irqrestore(&g_devdata.hmc.td.syncLock, flags);

    for (channel = 0; channel < HMC_MAX_CHANNELS; channel++)
    {
        if (cmdFlags[channel] != 0 &&
            g_devdata.hmc.td.channels[channel].state != ChannelState_WriteRsp)
            process_command(&g_devdata.hmc.td.channels[channel]);
    }
}

/* line 196: inlined */
static void process_command(THmcChannel *pChannel)
{
    THmcMsgHeader header;

    if (pChannel->state == ChannelState_Idle)
    {
        pChannel->bytesOut = 0;
        pChannel->bytesIn = 0;
    }

    read_msg_header(pChannel, &header);
    read_msg_segment(pChannel, &header);

    if (pChannel->state == ChannelState_WriteRsp)
        wake_up(&pChannel->waitQueue);
}

/* line 270: inlined */
static void read_msg_header(THmcChannel *pChannel, THmcMsgHeader *pHeader)
{
    THmcMsgHeader *pCmd = (THmcMsgHeader *)pChannel->pCmdBuf;

    pHeader->payloadSize      = pCmd->payloadSize;
    pHeader->payloadTotalSize = pCmd->payloadTotalSize;
    pHeader->flags            = pCmd->flags;
    pHeader->seqNo            = pCmd->seqNo;
}

/* line 286: inlined. The payload stays in the command buffer; user space reads it
 * through the vshm mapping. */
static void read_msg_segment(THmcChannel *pChannel, THmcMsgHeader *pHeader)
{
    u32 clearCmdFlag;

    if (pHeader->flags & HmcMsgFlag_Cancel)
        printk("read_msg_segment(channel %d): Host canceled!\n", pChannel->channelNo);

    clearCmdFlag = 0;
    g_devdata.hmc.pHmcInfo->cmdFlags[pChannel->channelNo] = clearCmdFlag;
    pChannel->rspSeqNo = pHeader->seqNo;
    pChannel->bytesIn += pHeader->payloadSize;

    if (pHeader->flags & HmcMsgFlag_Partial)
    {
        /* more segments follow: acknowledge this one */
        THmcMsgHeader ackHeader;                                        /* line 326 */
        u32 setRspFlag;

        ackHeader.payloadSize = 0;
        ackHeader.payloadTotalSize = 0;
        ackHeader.flags = HmcMsgFlag_AckPartial;
        /* ackHeader.seqNo is not set in the original (stack garbage is copied) */
        write_msg_header(pChannel, &ackHeader);
        setRspFlag = 1;
        g_devdata.hmc.pHmcInfo->rspFlags[pChannel->channelNo] = setRspFlag;
        ts2_vshm_send_signal(reason_hmc_message, 0);
    }
    else
    {
        pChannel->state = ChannelState_WriteRsp;
    }
}

/* line 355, .text+0x4094. Out of line in the original (DWARF: no DW_AT_inline); noinline
 * keeps gcc 14 from inlining a 4-instruction body that gcc 4.2 did not. */
static noinline void write_msg_header(THmcChannel *pChannel, THmcMsgHeader *pHeader)
{
    THmcMsgHeader *pRsp = (THmcMsgHeader *)pChannel->pRspBuf;

    pRsp->payloadSize      = pHeader->payloadSize;
    pRsp->payloadTotalSize = pHeader->payloadTotalSize;
    pRsp->flags            = pHeader->flags;
    pRsp->seqNo            = pHeader->seqNo;
}

/* line 363: inlined into hmc_write_rsp */
static void write_msg_segment(THmcChannel *pChannel, void *pUserBuf, u32 bufLen)
{
    THmcMsgHeader header;
    u32 remaining;
    u32 setRspFlag;

    header.payloadTotalSize = bufLen;
    header.flags = (pChannel->bytesOut == 0) ? HmcMsgFlag_MsgStart : 0;
    remaining = bufLen - pChannel->bytesOut;
    if (remaining > HMC_MAX_PAYLOAD)
    {
        header.payloadSize = HMC_MAX_PAYLOAD;
        header.flags |= HmcMsgFlag_Partial;
    }
    else
    {
        header.payloadSize = remaining;
    }
    header.seqNo = pChannel->rspSeqNo;
    write_msg_header(pChannel, &header);

    /* NOTE: the original copies bufLen bytes from the start of the user buffer, not the
     * current segment (.text+0x41b8: r4 = pUserBuf, r5 = bufLen). */
    copy_from_user((u8 *)pChannel->pRspBuf + sizeof(THmcMsgHeader), pUserBuf, bufLen);

    setRspFlag = 1;
    g_devdata.hmc.pHmcInfo->rspFlags[pChannel->channelNo] = setRspFlag;
    ts2_vshm_send_signal(reason_hmc_message, 0);

    pChannel->bytesOut += header.payloadSize;
    if (!(header.flags & HmcMsgFlag_Partial))
        pChannel->state = ChannelState_Idle;
}

/* line 422, .text+0x4698 */
EHmcIStatus hmc_read_cmd(u32 channel, u32 timeoutMs, u32 *pBytesRead)
{
    THmcChannel *pChannel;
    ulong waitret;

    if (pBytesRead == NULL)
        return HmcIStatus_InvalidArgument;
    if (channel >= HMC_MAX_CHANNELS)
        return HmcIStatus_InvalidChannel;

    pChannel = &g_devdata.hmc.td.channels[channel];
    if (waitqueue_active(&pChannel->waitQueue))
        return HmcIStatus_ChannelBusy;

    waitret = wait_event_timeout(pChannel->waitQueue,                   /* line 441 */
                                 pChannel->state == ChannelState_WriteRsp,
                                 msecs_to_jiffies(timeoutMs));
    if (waitret == 0)
    {
        *pBytesRead = 0;
        return HmcIStatus_Timeout;
    }

    *pBytesRead = pChannel->bytesIn;
    return HmcIStatus_Success;
}

/* line 469, .text+0x40a4 */
EHmcIStatus hmc_write_rsp(u32 channel, void *pUserBuf, u32 bufLen)
{
    THmcChannel *pChannel;

    if (pUserBuf == NULL)
        return HmcIStatus_InvalidArgument;
    if (channel >= HMC_MAX_CHANNELS)
        return HmcIStatus_InvalidChannel;

    pChannel = &g_devdata.hmc.td.channels[channel];
    if (waitqueue_active(&pChannel->waitQueue) || pChannel->state != ChannelState_WriteRsp)
        return HmcIStatus_ChannelBusy;

    write_msg_segment(pChannel, pUserBuf, bufLen);                      /* line 501 */
    return HmcIStatus_Success;
}
