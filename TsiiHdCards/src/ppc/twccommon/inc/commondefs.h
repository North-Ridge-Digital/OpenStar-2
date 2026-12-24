/*
 * commondefs.h (twccommon) - definitions shared by the card modules and tsii.x.
 * Only the switcher source enum survives in the DWARF of ts2_fpga.ko (decl lines 11..15);
 * the rest of the original header is not recoverable from the card binaries.
 *
 * ts2_fpga.ko only uses the type for its (unused) switchStack[]. The FPGA's activeSrc and
 * vitcSource registers use another numbering: 1 HD-SDI, 2 online decoder (as
 * TSII_HDSDI_INPUT_SOURCE / TSII_ONLINE_DECODER_INPUT_SOURCE in tsii_msg_structures.h),
 * 3 offline decoder.
 */
#ifndef _COMMONDEFS_H_
#define _COMMONDEFS_H_

enum __swi_active_source                                                /* line 11 */
{
    SwiActiveSource_SDI = 0,
    SwiActiveSource_ONL = 1,
    SwiActiveSource_OFL = 2,
};
typedef enum __swi_active_source ESwiActiveSource;                      /* line 15 */

#endif /* _COMMONDEFS_H_ */
