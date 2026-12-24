/*
 * imc_io.c - Internal Message Channel (card -> host messages), ts2_pcie.ko.
 *
 * A byte ring of IMC_MSG_AREA_SIZE bytes in vshm after the IMCInfo block; every message is
 * an IMCMsgHeader followed by msgSize payload bytes, either of which may wrap. The host
 * consumes from msgHead; this side advances msgTail and rings OUTBELL_IMC_MESSAGE.
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>

#include "ts2_pcie_i.h"

/* line 5, .text+0x47bc */
void ts2_init_imc(void)
{
    u32 imcAddr;

    imcAddr = (u32)g_devdata.vshm_base + IMC_INFO_OFFSET;
    g_devdata.imc.pIMC = (IMCInfo *)imcAddr;
    spin_lock_init(&g_devdata.imc.lock);
    g_devdata.imc.nextSerial = 0;

    ((IMCInfo *)imcAddr)->magic = IMC_MAGIC;
    g_devdata.imc.pIMC->msgHead = 0;
    g_devdata.imc.pIMC->msgTail = 0;

    printk("--- ts2_init_imc(): IMC info addr 0x%08x, msg area addr 0x%08x\n",
           imcAddr, imcAddr + sizeof(IMCInfo));
}

/* line 27, .text+0x4824 */
int TS2_Imc_Send(u32 msgCode, void *pMsg, u32 msgSize)
{
    u32 head, tail, payloadTail;
    u32 totalSize;
    u32 availSize;
    IMCMsgHeader header;    /* header.magic is never set in the original */
    u32 msgAreaAddr = (u32)g_devdata.vshm_base + IMC_INFO_OFFSET + sizeof(IMCInfo);

    if (pMsg == NULL)
        return IMC_NullPtr;
    if (msgSize == 0)
        return IMC_ZeroSize;
    if (msgSize & 3)
        return IMC_InvalidSize;

    spin_lock(&g_devdata.imc.lock);

    tail = g_devdata.imc.pIMC->msgTail;
    head = g_devdata.imc.pIMC->msgHead;
    if (head > tail)
        availSize = head - tail;
    else
        availSize = IMC_MSG_AREA_SIZE - (tail - head);

    if (msgSize > IMC_MAX_MSG_SIZE)
    {
        spin_unlock(&g_devdata.imc.lock);
        return IMC_MsgTooBig;
    }

    totalSize = msgSize + sizeof(IMCMsgHeader);
    if (availSize < totalSize)
    {
        spin_unlock(&g_devdata.imc.lock);
        return IMC_NoRoom;
    }

    header.msgSize = msgSize;
    header.msgCode = msgCode;
    header.serial = g_devdata.imc.nextSerial++;

    payloadTail = (tail + sizeof(IMCMsgHeader)) % IMC_MSG_AREA_SIZE;

    if (tail + sizeof(IMCMsgHeader) > IMC_MSG_AREA_SIZE)
    {
        u32 splitSize = IMC_MSG_AREA_SIZE - tail;                       /* line 112 */

        memcpy((void *)(msgAreaAddr + tail), &header, splitSize);
        memcpy((void *)msgAreaAddr, (u8 *)&header + splitSize, sizeof(IMCMsgHeader) - splitSize);
        memcpy((void *)(msgAreaAddr + payloadTail), pMsg, msgSize);
    }
    else
    {
        *(IMCMsgHeader *)(msgAreaAddr + tail) = header;
        if (payloadTail + msgSize > IMC_MSG_AREA_SIZE)
        {
            u32 splitSize = IMC_MSG_AREA_SIZE - payloadTail;            /* line 129 */

            memcpy((void *)(msgAreaAddr + payloadTail), pMsg, splitSize);
            memcpy((void *)msgAreaAddr, (u8 *)pMsg + splitSize, msgSize - splitSize);
        }
        else
        {
            memcpy((void *)(msgAreaAddr + payloadTail), pMsg, msgSize);
        }
    }

    g_devdata.imc.pIMC->msgTail = (tail + totalSize) % IMC_MSG_AREA_SIZE;
    ts2_vshm_send_signal(reason_imc_message, 0);

    spin_unlock(&g_devdata.imc.lock);
    return IMC_Success;
}
EXPORT_SYMBOL(TS2_Imc_Send);                                            /* line 155 */
