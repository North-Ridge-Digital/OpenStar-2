/*
 * FrameFree.cpp - sendFrameFree() and byteSwap32().
 *
 * Reconstructed from tsii.x (stripped, gcc 4.2.2 -O0). Translation unit 0x1002926c..0x10029758:
 * __verify_grouping 0x1002926c, static init 0x10029470 / _GLOBAL__I 0x1002951c (iostream
 * only), __tcf_0 0x10029558, then 0x10029594 sendFrameFree, 0x100296c0 swap32 (inline from
 * ByteSwap.h), 0x10029718 byteSwap32. (0x10029758 belongs to the BrdConfigMgr unit.)
 */
#include <iostream>

#include "FrameFree.h"

namespace tsii {

/* 0x10029594 */
void sendFrameFree(boost::shared_ptr<MsgDispatcher> dispatcher, boost::shared_ptr<Msg> msg)
{
    /* 0x0402 = TSII_MSG_TYPE(BLENDER_OPCODE, BLENDER_FRAME_FREE_CMD), 0x14 = sizeof(TsiiFrameMsg) */
    boost::shared_ptr<Msg> freeMsg = Msg::create(0x0402, 0x14);
    uint8_t* frame = msg->buff();
    freeMsg->buff()[16] = frame[16];        /* TsiiFrameMsg::hostIndex */
    dispatcher->dispatch(freeMsg);
}

/* 0x10029718 */
uint32_t byteSwap32(uint32_t v)
{
    return swap32(v);
}

} // namespace tsii
