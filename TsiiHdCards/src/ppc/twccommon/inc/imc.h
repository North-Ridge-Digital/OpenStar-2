/*
 * imc.h - Internal Message Channel (card -> host notifications), shared layout (twccommon).
 * Types from the DWARF of ts2_pcie.ko (decl lines 17..48).
 *
 * IMCInfo sits at vshm+0x1000, the message ring (IMC_MSG_AREA_SIZE bytes) right after it
 * (ts2_init_imc, ts2_pcie.ko .text+0x47bc).
 */
#ifndef _IMC_H_
#define _IMC_H_

#define IMC_INFO_OFFSET     0x1000      /* ts2_init_imc */
#define IMC_MAGIC           0x01234567  /* ts2_init_imc writes it to IMCInfo.magic */
#define IMC_MSG_AREA_SIZE   0xFF0       /* TS2_Imc_Send: ring modulo */
#define IMC_MAX_MSG_SIZE    0x400       /* TS2_Imc_Send: IMC_MsgTooBig above this */

enum __imc_status
{
    IMC_Success        = 0,
    IMC_NotInitialized = -1,
    IMC_Failure        = -2,
    IMC_NoMessage      = -3,
    IMC_BufTooSmall    = -4,
    IMC_NullPtr        = -5,
    IMC_Timeout        = -6,
    IMC_MsgTooBig      = -7,
    IMC_NoRoom         = -8,
    IMC_ZeroSize       = -9,
    IMC_InvalidSize    = -10
};

typedef struct __imc_channel
{
    unsigned int magic;
    unsigned int magic2;
    unsigned int msgHead;
    unsigned int msgTail;
} IMCInfo;

typedef struct __imc_msg_header
{
    unsigned int magic;
    unsigned int msgSize;
    unsigned int msgCode;
    unsigned int serial;
} IMCMsgHeader;

#endif /* _IMC_H_ */
