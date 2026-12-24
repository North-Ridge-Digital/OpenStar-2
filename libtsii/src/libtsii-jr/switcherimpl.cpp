// switcherimpl.cpp -- original: i2jr\pc\src\i2jr_libtsii\libtsii-jr\switcherimpl.cpp.
// Addresses: libtsii-jr.dll. Evidence: decomp_native/libtsii-jr/by_module/SwitcherImpl.c.

#include "stdafx.h"
#include "switcherimpl.h"
#include "boardimpl.h"

namespace tsii {

// 0x1001CE50
SwitcherImpl::SwitcherImpl(Mode mode, BoardImpl* b)
{
    (void)mode;
    board = b;
}

// 0x1001CF30
SwitcherImpl::~SwitcherImpl()
{
}

// 0x1001CF90. Only the offline-decoder input is meaningful on JR: it becomes a PlayFile
// request with the Play flag for the file previously loaded by FilePlayer::loadFile.
// Video and audio pids are ignored.
void SwitcherImpl::switchInput(VideoTimeCode start, VideoTimeCode end, InputSource input,
                               unsigned int videoPid, unsigned int audioPid,
                               SwitchInputFlags flags, unsigned int id)
{
    (void)videoPid; (void)audioPid;
    if (input == OfflineDecoderInputSrc)
    {
        TwcShmRpcRq rq;
        board->RpcWaitConnect();
        rq.base.fc = TwcShmRpcFc_PlayFile;
        rq.base.rqType = TwcShmRpcMsgType_Rqst;
        rq.playFile.flags = (TwcShmRpcFilePlayerFlags)(flags | TwcShmRpcFilePlayerFlags_Play);
        rq.playFile.id = id;
        rq.playFile.vitcStart = start.ToInt();
        rq.playFile.vitcEnd = end.ToInt();
        board->RpcSendRq(&rq, sizeof(TwcShmRpcPlayFileRqInfo), true);
    }
    else
    {
        printf("Switcher: input option %d not supported\n", input);
    }
}

// 0x1001D0D0
void SwitcherImpl::forceSwitch(InputSource input, unsigned int videoPid, unsigned int audioPid)
{
    (void)input; (void)videoPid; (void)audioPid;
}

// 0x1001D110. Synchronous: waits up to 10 s for the pipeline's answer and returns its
// TwcShmRpcSwitchProgramRc (2 = Timeout when no reply came).
int SwitcherImpl::switchProgram(SwitchProgramFlags flags, VideoTimeCode switchTime, int nielId, int bcstId)
{
    TwcShmRpcRq rq;
    TwcShmRpcRqLe_s* rply;
    board->RpcWaitConnect();
    rq.base.fc = TwcShmRpcFc_SwitchProgram;
    rq.base.rqType = TwcShmRpcMsgType_Rqst;
    rq.switchProgram.flags = (TwcShmRpcSwitchProgramFlags)flags;
    rq.switchProgram.switchTime = switchTime.ToInt();
    rq.switchProgram.nielId = nielId;
    rq.switchProgram.bcstId = bcstId;
    board->RpcSendReceiveRq(&rq, sizeof(TwcShmRpcSwitchProgramRqInfo), 10000, &rply);
    if (rply == NULL)
        return TwcShmRpcSwitchProgramRc_Timeout;
    int rc = rply->rq.switchProgram.rc;
    TwcLocalMutex_Lock(&board->lock);
    TwcShmRqPool_Free(&board->rqPool, rply);
    TwcLocalMutex_Unlock(&board->lock);
    return rc;
}

} // namespace tsii
