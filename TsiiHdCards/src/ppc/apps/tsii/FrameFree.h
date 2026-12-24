/*
 * FrameFree.h - BLENDER_FRAME_FREE reply to the host, and the shared byte swap (ByteSwap.h).
 *
 * Reconstructed from tsii.x (stripped, gcc 4.2.2 -O0). Unit 0x1002926c..0x10029758.
 * File and function names INFERRED (no strings in this unit).
 */
#ifndef TSII_FRAMEFREE_H
#define TSII_FRAMEFREE_H

#include <boost/shared_ptr.hpp>
#include "Msg.h"
#include "MsgDispatcher.h"
#include "ByteSwap.h"

namespace tsii {

/* 0x10029594: answer a host frame message (TsiiFrameMsg) with BLENDER_FRAME_FREE (0x0402,
 * 0x14 bytes) carrying the same hostIndex. Called by PipelineMgr::frameSend (0x10024cc0) and
 * OfflineDecoderMgr (0x1001a36c). */
void sendFrameFree(boost::shared_ptr<MsgDispatcher> dispatcher, boost::shared_ptr<Msg> msg);

} // namespace tsii

#endif /* TSII_FRAMEFREE_H */
