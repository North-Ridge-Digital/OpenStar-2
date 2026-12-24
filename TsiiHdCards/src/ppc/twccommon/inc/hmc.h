/*
 * hmc.h - Host Message Channel: layout shared by the host and the 440SPe (twccommon).
 * Types and line placement from the DWARF of ts2_pcie.ko (decl lines 18..51).
 *
 * The HMC lives in the vshm window (phys 0x0A800000, see ts2_pcie_i.h): THmcInfo at
 * vshm+0x2000, then per channel a 16 KB command buffer and a 16 KB response buffer
 * (channel n at vshm+0x2030+n*0x8000; see hmc_init, ts2_pcie.ko .text+0x4234).
 */
#ifndef _HMC_H_
#define _HMC_H_

#define HMC_MAX_CHANNELS        6           /* cmdFlags[6]/rspFlags[6] (DWARF) */
#define HMC_INFO_OFFSET         0x2000      /* hmc_init .text+0x4234 */
#define HMC_BUFFERS_OFFSET      0x2030      /* = HMC_INFO_OFFSET + sizeof(THmcInfo) */
#define HMC_CHANNEL_STRIDE      0x8000      /* command + response buffer */
#define HMC_BUFFER_SIZE         0x4000      /* response buffer follows the command buffer */
#define HMC_MAX_PAYLOAD         (HMC_BUFFER_SIZE - sizeof(THmcMsgHeader))  /* 0x3FF0, hmc_write_rsp */

enum __hmc_status
{
    HmcStatus_Success              = 0,
    HmcStatus_NotInitialized       = -1,
    HmcStatus_Failed               = -2,
    HmcStatus_Timeout              = -3,
    HmcStatus_CmdBufferAccessError = -4,
    HmcStatus_RspBufferLengthError = -5,
    HmcStatus_RspBufferAccessError = -6
};

enum __hmc_msg_flag
{
    HmcMsgFlag_MsgStart   = 1,
    HmcMsgFlag_Partial    = 2,
    HmcMsgFlag_AckPartial = 4,
    HmcMsgFlag_Cancel     = 8
};

typedef struct __hmc_info
{
    unsigned int cmdFlags[HMC_MAX_CHANNELS];
    unsigned int rspFlags[HMC_MAX_CHANNELS];
} THmcInfo;

typedef struct __hmc_msg_header
{
    unsigned int payloadSize;
    unsigned int payloadTotalSize;
    unsigned int flags;
    unsigned int seqNo;
} THmcMsgHeader;

#endif /* _HMC_H_ */
