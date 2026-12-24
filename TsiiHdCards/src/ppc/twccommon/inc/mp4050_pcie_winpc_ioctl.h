/*
 * mp4050_pcie_winpc_ioctl.h (twccommon) - only DmaBufferType survives in the DWARF of
 * ts2_pcie.ko (decl lines 73..77); the rest of this header (the "mp4050" PCIe/Windows PC
 * ioctl interface the host driver comment in tsii_hardware_registers.h refers to) is not
 * recoverable from the card binaries.
 */
#ifndef _MP4050_PCIE_WINPC_IOCTL_H_
#define _MP4050_PCIE_WINPC_IOCTL_H_

typedef enum _dma_buffer_type
{
    DmaBufferType_Frame         = 0,
    DmaBufferType_OnlinePacket  = 1,
    DmaBufferType_OfflinePacket = 2
} DmaBufferType;

#endif /* _MP4050_PCIE_WINPC_IOCTL_H_ */
