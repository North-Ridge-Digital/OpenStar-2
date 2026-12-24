/*
 * ts2fpga_ioctl.h - ioctls of /dev/ts2fpga (major 126), handled by ts2fpga_ioctl
 * (ts2fpga_ioctl.c, .text+0x2c70).
 *
 * The two parameter structs are from the DWARF (decl lines 19 and 24). The command numbers
 * are the constants compared in ts2fpga_ioctl; the macro names are INFERRED from the
 * strings the handler prints (MP4050PCIE_FPGA_READ32, MP4050PCI_FPGA_WRITE32, ...): the
 * interface was inherited from TWC's earlier MP4050 PCI card.
 */
#ifndef _TS2FPGA_IOCTL_H_
#define _TS2FPGA_IOCTL_H_

#include <linux/ioctl.h>

typedef struct                                                          /* line 19 */
{
    unsigned int hostPtr;       /* user buffer */
    unsigned int devicePtr;     /* offset in the FPGA window (low 16 bits used) */
    unsigned int byteCount;
} ts2fpga_params;

typedef struct                                                          /* line 24 */
{
    unsigned int frame_rate;    /* 30: 30 fps, anything else: 29.97 */
} ts2fpga_rateparams;

#define MP4050PCIE_IOC_MAGIC        'K'
#define MP4050PCIE_IOC_MAXNR        9

#define MP4050PCIE_VERSION          _IO(MP4050PCIE_IOC_MAGIC, 1)                        /* 0x20004B01 */
#define MP4050PCIE_FPGA_READ32      _IOWR(MP4050PCIE_IOC_MAGIC, 2, ts2fpga_params)      /* 0xC00C4B02 */
#define MP4050PCI_FPGA_WRITE32      _IOWR(MP4050PCIE_IOC_MAGIC, 3, ts2fpga_params)      /* 0xC00C4B03 */
#define MP4050PCIE_FPGA_WAIT4INT    _IO(MP4050PCIE_IOC_MAGIC, 4)                        /* 0x20004B04 */
#define MP4050PCIE_FPGA_WRITE_ALL   _IOWR(MP4050PCIE_IOC_MAGIC, 5, fpga_regs_store_t)   /* 0xCC904B05 */
#define MP4050PCIE_FPGA_READ_ALL    _IOWR(MP4050PCIE_IOC_MAGIC, 6, fpga_regs_store_t)   /* 0xCC904B06 */
#define MP4050PCIE_FPGA_STATUS      _IOR(MP4050PCIE_IOC_MAGIC, 7, fpga_status_t)        /* 0x40044B07 */
#define MP4050PCIE_LOAD_COEFF       _IOWR(MP4050PCIE_IOC_MAGIC, 8, ts2fpga_params)      /* 0xC00C4B08 */
#define MP4050PCIE_SET_FRAMERATE    _IOWR(MP4050PCIE_IOC_MAGIC, 9, ts2fpga_rateparams)  /* 0xC0044B09 */

#endif /* _TS2FPGA_IOCTL_H_ */
