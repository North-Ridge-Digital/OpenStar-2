/*
 * fpga_defs.h - per-frame parameters handed from the DMA path to the FPGA module
 * (twccommon). Type from the DWARF of ts2_pcie.ko / ts2_fpga.ko (decl line 6..19).
 */
#ifndef _FPGA_DEFS_H_
#define _FPGA_DEFS_H_

typedef struct
{
    unsigned int vitc;
    unsigned int graphicsSize;
    unsigned int audioSize;
    unsigned int dataSize;
    unsigned int orientation;
    unsigned int h_offset;
    unsigned int v_offset;
    unsigned int out_width;
    unsigned int out_height;
} FrameParams;

#endif /* _FPGA_DEFS_H_ */
