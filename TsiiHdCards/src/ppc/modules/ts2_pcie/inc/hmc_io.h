/*
 * hmc_io.h - card side of the Host Message Channel (types from the DWARF of ts2_pcie.ko,
 * decl lines 13..96).
 */
#ifndef _HMC_IO_H_
#define _HMC_IO_H_

#include <linux/interrupt.h>
#include <linux/list.h>
#include <linux/spinlock.h>
#include <linux/wait.h>
#include "hmc.h"

typedef enum __hmc_istatus
{
    HmcIStatus_Success         = 0,
    HmcIStatus_InvalidArgument = -1,
    HmcIStatus_InvalidChannel  = -2,
    HmcIStatus_ChannelBusy     = -3,
    HmcIStatus_Timeout         = -4
} EHmcIStatus;

enum __msgt_signal
{
    HmcSignal_Command = 2
};

typedef enum __channel_state
{
    ChannelState_Idle     = 0,
    ChannelState_ReadCmd  = 1,
    ChannelState_WriteRsp = 2
} EChannelState;

typedef struct __hmc_msg_descriptor
{
    struct list_head entry;
    u32              channel;
    void            *pMsgBuf;
    u32              msgLen;
} THmcMsgDescriptor;

typedef struct __hmc_channel
{
    u32               channelNo;
    EChannelState     state;
    spinlock_t        lock;
    void             *pCmdBuf;
    void             *pRspBuf;
    u32               rspSeqNo;
    u32               bytesIn;
    u32               bytesOut;
    wait_queue_head_t waitQueue;
} THmcChannel;

typedef struct __hmc_thread
{
    struct tasklet_struct tasklet;
    spinlock_t            syncLock;
    u32                   signals;
    struct list_head      incomingQueue;
    THmcChannel           channels[HMC_MAX_CHANNELS];
    u32                   cmdFlags[HMC_MAX_CHANNELS];
    spinlock_t            bufLock;
    u32                   msgBuf[256];
} THmcThreadData;

typedef struct __hmc_data
{
    THmcInfo      *pHmcInfo;
    THmcThreadData td;
} THmcData;

void hmc_init(void);
void hmc_fini(void);
void hmc_handle_interrupt(void);
EHmcIStatus hmc_read_cmd(u32 channel, u32 timeoutMs, u32 *pBytesRead);
EHmcIStatus hmc_write_rsp(u32 channel, void *pUserBuf, u32 bufLen);

#endif /* _HMC_IO_H_ */
