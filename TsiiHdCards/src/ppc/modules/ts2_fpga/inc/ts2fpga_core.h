/*
 * ts2fpga_core.h - register images of the TSII HD decoder FPGA (Xilinx, PCI 10EE:0007) as
 * kept by ts2_fpga.ko.
 *
 * Every type below is from the DWARF of ts2_fpga.ko (decl file
 * ppc/modules/ts2_fpga/inc/ts2fpga_core.h, the line of each declaration is given).
 *
 * The FPGA's registers are 16 bits wide on a 32-bit stride: register n is the halfword at
 * fpgaBaseVirt + 4 * n (fpga_reg_block_read/_write, .text+0x48/+0x78). The driver keeps a
 * shadow of each block (the fpgaXxxRegs_t structs, one u16 per register) and copies whole
 * blocks. The block start registers below are the startReg arguments used in the code;
 * the macro names are INFERRED.
 *
 * The large fpga_regs_store_t prefix (frame_store .. mailbox_module) is a register map of
 * a different (MP4050) FPGA generation; the module never touches those members except as
 * part of the whole-struct ioctls (MP4050PCIE_FPGA_READ_ALL / _WRITE_ALL).
 */
#ifndef _TS2FPGA_CORE_H_
#define _TS2FPGA_CORE_H_

#include <linux/types.h>

/* register block start numbers (16-bit registers on a 32-bit stride) */
#define FPGA_GLOBAL_REGS        0x00    /* fpgaGlobalSysRegs_t, 16 regs */
#define FPGA_IRQ_CLEAR_REG      0x03    /* globalRegs.irqClear */
#define FPGA_TEST_REG           0x07    /* globalRegs.testReg */
#define FPGA_ONLINE_INT_REG     0x0E    /* globalRegs.onlineFpgaInt */
#define FPGA_OFFLINE_INT_REG    0x0F    /* globalRegs.offlineFpgaInt */
#define FPGA_SYS_TIMING_REGS    0x30    /* fpgaSysTimingRegs_t, 15 regs */
#define FPGA_PPC_TC_REGS        0x31    /* sysTimingRegs.ppcTcFrm .. ppcTcHrs */
#define FPGA_VITC_SOURCE_REG    0x3E    /* sysTimingRegs.vitcSource */
#define FPGA_DMA_REGS           0x50    /* fpgaDmaRegs_t, 8 regs */
#define FPGA_AUDIO_MIXER_REGS   0x70    /* fpgaAudioMixerRegs_t, 25 regs */
#define FPGA_RESIZER_REGS       0xA0    /* fpgaResizerRegs_t, 20 regs */
#define FPGA_DIAG_REGS          0xD0    /* fpgaDiagRegs_t, 4 regs */

/* PCI window of the FPGA as mapped by ts2fpga_init_device (.text+0x584) */
#define FPGA_BASE_PHYS          0xFE000000
#define FPGA_BASE_LEN           0x1000

typedef struct                                                          /* line 154 */
{
    unsigned short sysCtrlReg;
    unsigned short rev0;
    unsigned short rev1;
    unsigned short irqClear;
    unsigned short irqEnable;
    unsigned short audioConf0;
    unsigned short audioConf1;
    unsigned short testReg;
    unsigned short audioPer;
    unsigned short audioSrc;
    unsigned short nielsenPPCUart;
    unsigned short audioDly;
    unsigned short numMisses;
    unsigned short numHits;
    unsigned short onlineFpgaInt;
    unsigned short offlineFpgaInt;
} fpgaGlobalSysRegs_t;

typedef struct                                                          /* line 175 */
{
    unsigned short activeSrc;   /* ESwiActiveSource */
    unsigned short ppcTcFrm;    /* timecode written by the PPC (BCD), seeded from sysTc */
    unsigned short ppcTcSec;
    unsigned short ppcTcMin;
    unsigned short ppcTcHrs;    /* bit 6 (0x40): load request (ts2fpga_isr) */
    unsigned short ppcTcOk;
    unsigned short sysTcFrm;    /* board timecode (BCD), read by read_vitc */
    unsigned short sysTcSec;
    unsigned short sysTcMin;
    unsigned short sysTcHrs;
    unsigned short onlSecFrm;
    unsigned short onlHrsMin;
    unsigned short oflSecFrm;
    unsigned short oflHrsMin;
    unsigned short vitcSource;  /* ESwiActiveSource of the timecode */
} fpgaSysTimingRegs_t;

typedef struct                                                          /* line 189 */
{
    unsigned short audioDmaAddrH;
    unsigned short audioDmaAddrL;
    unsigned short audioDmaSize;    /* in 32-bit words */
    unsigned short audioDmaCmd;
    unsigned short videoDmaAddrH;
    unsigned short videoDmaAddrL;
    unsigned short videoDmaCmd;
    unsigned short videoDmaSize;
} fpgaDmaRegs_t;

typedef struct                                                          /* line 200 */
{
    unsigned short hostCoeff[6];        /* rendered (Viz) audio, per channel, 0..255 */
    unsigned short hdSdiCoeff[6];
    unsigned short liveDecCoeff[6];
    unsigned short offlDecCoeff[6];
    unsigned short mixOn;
} fpgaAudioMixerRegs_t;

typedef struct                                                          /* line 226 */
{
    unsigned short vHeight;
    unsigned short hWidth;
    unsigned short vPeriod;
    unsigned short hPeriod;
    unsigned short vConstant;
    unsigned short translatePixelStart;
    unsigned short translateBlendStart;
    unsigned short translateLineStart;
    unsigned short translateWidth;
    unsigned short translateHeight;
    unsigned short blendCmd;
    unsigned short blendLanes;
    unsigned short pad0;
    unsigned short pad1;
    unsigned short pad2;
    unsigned short pad3;
    unsigned short defaultYCb;
    unsigned short defaultCb;
    unsigned short defaultYCr;
    unsigned short defaultCr;
} fpgaResizerRegs_t;

typedef struct                                                          /* line 236 */
{
    unsigned short ddrTestCmd;
    unsigned short pad;
    unsigned short ddrEcountHi;
    unsigned short ddrEcountLo;
} fpgaDiagRegs_t;

struct __fpga_status_t                                                  /* line 241 */
{
    unsigned int last_vitc;
};
typedef struct __fpga_status_t fpga_status_t;                           /* line 243 */

/* ---- MP4050-generation register map (only used as a whole) ---- */

typedef struct                                                          /* line 255 */
{
    unsigned int x_offset;
    unsigned int y_offset_pix_per_line;
    unsigned int y_offset;
    unsigned int line1_end_pos;
    unsigned int line2_start_pos;
    unsigned int line2_end_pos;
} fpga_frame_store_t;

typedef struct                                                          /* line 270 */
{
    unsigned int start;
    unsigned int size;
    unsigned int timeout;
    unsigned int ctrl;
    unsigned int status;
} fpga_dma_t;

typedef struct                                                          /* line 281 */
{
    unsigned int start;
    unsigned int size;
    unsigned int timeout;
    unsigned int ctrl;
    unsigned int status;
    unsigned int stride;
    unsigned int orientation;
} fpga_gfx_dma_t;

typedef struct                                                          /* line 291 */
{
    unsigned int status;
    unsigned int buf1_addr;
    unsigned int buf2_addr;
    unsigned int buf3_addr;
} fpga_hd_sdi_manager_t;

typedef struct                                                          /* line 304 */
{
    unsigned int first;
    unsigned int second;
    unsigned int third;
    unsigned int fourth;
    unsigned int fifth;
    unsigned int sixth;
    unsigned int seventh;
    unsigned int eighth;
} fpga_hd_sdi_disembedder_t;

typedef struct                                                          /* line 351 */
{
    unsigned int height;
    unsigned int width;
    unsigned int height_table_period;
    unsigned int width_table_period;
    unsigned int horiz_init_offset;
    unsigned int vert_init_offset;
} fpga_resizer1_t;

typedef struct                                                          /* line 362 */
{
    unsigned int c0;
    unsigned int c1;
    unsigned int c2;
    unsigned int c3;
} fpga_resizer_coeff_type;

typedef struct                                                          /* line 367 */
{
    fpga_resizer_coeff_type coeffs[61];
} fpga_resizer2_t;

typedef struct                                                          /* line 372 */
{
    unsigned int step_table[61];
} fpga_step_table_t;

typedef struct                                                          /* line 408 */
{
    unsigned int csc_coeff_c11;
    unsigned int csc_coeff_c12;
    unsigned int csc_coeff_c13;
    unsigned int csc_coeff_c21;
    unsigned int csc_coeff_c22;
    unsigned int csc_coeff_c23;
    unsigned int csc_coeff_c31;
    unsigned int csc_coeff_c32;
    unsigned int csc_coeff_c33;
    unsigned int csc_offset_a;
    unsigned int csc_offset_b;
    unsigned int csc_offset_c;
    unsigned int ycoeff_0;
    unsigned int ycoeff_1;
    unsigned int ycoeff_2;
    unsigned int ycoeff_3;
    unsigned int ycoeff_4;
    unsigned int ycoeff_5;
    unsigned int ycoeff_6;
    unsigned int cbcrcoeff_0;
    unsigned int cbcrcoeff_1;
    unsigned int cbcrcoeff_2;
    unsigned int v_blend_on;
    unsigned int rgba_lane_select;
} fpga_video_blending_t;

typedef struct                                                          /* line 438 */
{
    unsigned int host_coeff_0;
    unsigned int host_coeff_1;
    unsigned int host_coeff_2;
    unsigned int host_coeff_3;
    unsigned int host_coeff_4;
    unsigned int host_coeff_5;
    unsigned int hd_sdi_coeff_0;
    unsigned int hd_sdi_coeff_1;
    unsigned int hd_sdi_coeff_2;
    unsigned int hd_sdi_coeff_3;
    unsigned int hd_sdi_coeff_4;
    unsigned int hd_sdi_coeff_5;
    unsigned int live_dec_coeff_0;
    unsigned int live_dec_coeff_1;
    unsigned int live_dec_coeff_2;
    unsigned int live_dec_coeff_3;
    unsigned int live_dec_coeff_4;
    unsigned int live_dec_coeff_5;
    unsigned int offl_dec_coeff_0;
    unsigned int offl_dec_coeff_1;
    unsigned int offl_dec_coeff_2;
    unsigned int offl_dec_coeff_3;
    unsigned int offl_dec_coeff_4;
    unsigned int offl_dec_coeff_5;
    unsigned int mixer_enable;
} fpga_audio_mixing_t;

typedef struct                                                          /* line 446 */
{
    unsigned int hsync_cnt;
    unsigned int vsync_cnt;
} fpga_vpfe_formatter_t;

typedef struct                                                          /* line 467 */
{
    unsigned int video_fmt_reg;
    unsigned int session_on;
    unsigned int use_case;
} fpga_system_timing_t;

typedef struct                                                          /* line 482 */
{
    unsigned int active_src;
    unsigned int audio_clock_divider;
    unsigned int audio_clock_numerator;
    unsigned int audio_clock_denominator;
    unsigned int audio_sample_count;
} fpga_system_timing2_t;

typedef struct                                                          /* line 498 */
{
    unsigned int vpfe_pid_0;
    unsigned int vpfe_pid_1;
    unsigned int vpfe_pid_2;
    unsigned int vpfe_pid_3;
    unsigned int vpfe_pid_4;
    unsigned int vpfe_pid_5;
    unsigned int vpfe_pid_6;
    unsigned int vpfe_pid_7;
    unsigned int ipdma_pid;
    unsigned int src_se;
} fpga_hd_sdi_packetizer_t;

typedef struct                                                          /* line 512 */
{
    unsigned int ppc2dsp1;
    unsigned int ppc2dsp2;
    unsigned int ppc2dsp3;
    unsigned int ppc2dsp4;
    unsigned int dsp12ppc;
    unsigned int dsp22ppc;
    unsigned int dsp32ppc;
    unsigned int dsp42ppc;
    unsigned int interrupt_status;
} fpga_mailbox_module_t;

typedef struct                                                          /* line 548 */
{
    fpga_frame_store_t frame_store;
    fpga_dma_t ip_dma_write;
    fpga_dma_t live_dma_read;
    fpga_dma_t offline_dma_read;
    fpga_gfx_dma_t graphics_dma_read;
    fpga_dma_t audio_dma_read;
    fpga_dma_t anc_dma_read;
    fpga_hd_sdi_manager_t hd_sdi_input_manager;
    fpga_hd_sdi_manager_t hd_sdi_output_manager;
    fpga_hd_sdi_disembedder_t hd_sdi_disembedder;
    fpga_resizer1_t resizer1;
    fpga_resizer2_t resizer_horiz;
    fpga_resizer2_t resizer_vert;
    fpga_step_table_t resizer_horiz_step;
    fpga_step_table_t resizer_vert_step;
    fpga_video_blending_t video_blending;
    fpga_audio_mixing_t audio_mixing;
    fpga_vpfe_formatter_t live_vpfe_formatter;
    fpga_vpfe_formatter_t offline_vpfe_formatter;
    fpga_system_timing_t system_timing;
    fpga_system_timing2_t system_timing2;
    fpga_hd_sdi_packetizer_t live_pid_filter;
    fpga_hd_sdi_packetizer_t offline_pid_filter;
    fpga_mailbox_module_t mailbox_module;
    /* the shadows the module actually uses */
    fpgaGlobalSysRegs_t globalRegs;
    fpgaSysTimingRegs_t sysTimingRegs;
    fpgaDmaRegs_t dmaRegs;
    fpgaAudioMixerRegs_t audioMixerRegs;
    fpgaResizerRegs_t resizerRegs;
    fpgaDiagRegs_t diagRegs;
} fpga_regs_store_t;

#endif /* _TS2FPGA_CORE_H_ */
