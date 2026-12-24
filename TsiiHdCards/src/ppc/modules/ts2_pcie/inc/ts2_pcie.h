/*
 * ts2_pcie.h - public interface of the ts2_pcie module (exported symbols).
 *
 * Types from the DWARF of ts2_pcie.ko (decl lines 35..64 of this header); prototypes from
 * the DW_TAG_subprogram entries of the exported functions (ts2_driver.c, imc_io.c).
 * None of the other shipped modules imports these symbols (ts2_fpga.ko and
 * ts2_davinci.ko have no TS2_* undefined symbols); they are the module's kernel API.
 */
#ifndef _TS2_PCIE_H_
#define _TS2_PCIE_H_

#include "fpga_defs.h"
#include "mp4050_pcie_winpc_ioctl.h"

enum queue_id
{
    QueueNone = 0,
    QueueFreeFrame,
    QueueCompleteFrame,
    QueueFreeOnlineDecoder,
    QueueCompleteOnlineDecoder,
    QueueFreeOfflineDecoder,
    QueueCompleteOfflineDecoder,
    QueueFreeIpData,
    QueueFullIpData,
    QueuePending,
    QueueLast
};

enum buffer_type
{
    BufferTypeNone = 0,
    BufferTypeFrame,
    BufferTypeOnlinePacket,
    BufferTypeOfflinePacket,
    BufferTypeIpData
};

struct buffer_addr_handle
{
    void *pa;
};

struct buffer;

int TS2_Linux_Put_Frame(struct buffer_addr_handle *bah);
int TS2_Linux_Put_Online_Packet(struct buffer_addr_handle *bah);
int TS2_Linux_Put_Offline_Packet(struct buffer_addr_handle *bah);
int TS2_Linux_Get_Frame(struct buffer_addr_handle *bah, int timeout);
int TS2_Fpga_Get_Frame(struct buffer **ppBuffer, int remove);
int TS2_Fpga_Put_Frame(struct buffer *pBuffer);
int TS2_Linux_Query_Queue(enum queue_id queue, int *data);
int TS2_Linux_Alloc_Frames(void);
int TS2_Linux_Free_Frames(void);
int TS2_Linux_Alloc_IP_Data(void);
int TS2_Linux_Free_IP_Data(void);
int TS2_Linux_Alloc_Online_Packets(void);
int TS2_Linux_Free_Online_Packets(void);
int TS2_Linux_Alloc_Offline_Packets(void);
int TS2_Linux_Free_Offline_Packets(void);
int TS2_Linux_Queue_Dma(DmaBufferType type, FrameParams *pFrameParamsIn, u32 hostAddr, u32 dmaSize);
void *TS2_Linux_Get_Frame_Address(void *hostAddr);
int TS2_Linux_Dma_Request(struct buffer_addr_handle *bh, enum queue_id qid, void *host_addr,
                          unsigned int dma_size);
int TS2_Linux_Hmc_Read_Cmd(u32 channel, u32 timeoutMs, u32 *pBytesRead, u32 *pStatus);
int TS2_Linux_Hmc_Write_Rsp(u32 channel, void *pUserBuf, u32 bufLen, u32 *pStatus);
int TS2_Imc_Send(u32 msgCode, void *pMsg, u32 msgSize);

#endif /* _TS2_PCIE_H_ */
