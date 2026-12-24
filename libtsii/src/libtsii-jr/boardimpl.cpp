// boardimpl.cpp -- original: i2jr\pc\src\i2jr_libtsii\libtsii-jr\boardimpl.cpp.
// tsii::Board for the JR/XD platform, talking to I2JPipeline. Addresses: libtsii-jr.dll 6.11.0.1.
// Evidence: decomp_native/libtsii-jr/by_module/BoardImpl.c. The server side of this RPC is
// I2jRpcSvr in I2JPipeline.exe (see G:\I2jPipeline\src).
//
// Errors are thrown as tsii::Exception* (allocated with new), not by value as in libtsii-hd.

#include "stdafx.h"
#include "boardimpl.h"
#include "exception.h"
#include "twcshm/twcvitc.h"

namespace tsii {

// 0x1001A980. Starts the pipe client thread; the connection is made asynchronously.
// The TwcVizGst client is attached as an Observer (maps the 128-byte control block only).
BoardImpl::BoardImpl(Mode mode)
{
    (void)mode;
    TwcShmPipeClient_Init(&spClient, "TwcLibTsiiPipeline", (unsigned char*)this,
                          RpcConnect, RpcDisconnect, RpcRx);
    TwcLocalMutex_Init(&lock);
    TwcShmRqPool_Init(&rqPool);
    TwcShmRpcActiveRqMgr_Init(&rqActv);
    TwcVizGstClient_Init(&vizGstClient, TwcVizGstClientRole_Observer);
    TwcShmPipeClient_Start(&spClient);
}

// 0x1001AAF0. Waits up to ~10 s for both the pipe and the pipeline's ready flag.
// Returns 0 when connected, 1 on timeout; callers ignore the result.
int BoardImpl::RpcWaitConnect()
{
    for (int i = 0; i < 10; ++i)
    {
        if (spClient.hPipe != INVALID_HANDLE_VALUE && vizGstClient.shm->ready[0] != 0)
            return 0;
        if (i % 10 == 2)
            printf("Waiting for Pipe to connect\n");
        Sleep(1000);
    }
    return 1;
}

// 0x1001ABD0
void BoardImpl::RpcConnect(unsigned char* client_data, TwcShmPipeClient_s* client)
{
    (void)client_data; (void)client;
    printf("RPC: Connected\n");
}

// 0x1001AC40. Drops every outstanding request. Waiters are not woken (the walk over the
// dropped chain has an empty body in the original).
void BoardImpl::RpcDisconnect(unsigned char* client_data, TwcShmPipeClient_s* client)
{
    (void)client;
    BoardImpl* self = (BoardImpl*)client_data;
    printf("RPC: Disconnected\n");
    TwcLocalMutex_Lock(&self->lock);
    TwcShmRpcRqLe_s* rqs = TwcShmRpcActiveRqMgr_FindMatchingRqs(&self->rqActv, client_data, RpcAllMatchFn);
    TwcLocalMutex_Unlock(&self->lock);
    if (rqs != NULL)
    {
        for (TwcShmRpcRqLe_s* rq = rqs; rq != NULL; rq = (TwcShmRpcRqLe_s*)rq->links.next)
            ;
        TwcLocalMutex_Lock(&self->lock);
        TwcShmRqPool_FreeSList(&self->rqPool, rqs);
        TwcLocalMutex_Unlock(&self->lock);
    }
}

// 0x1001AD60. Runs as an APC on the pipe client thread.
//   Timer completion: set the caller's event and free the request.
//   SwitchProgram reply: copy it into a pool block and wake the waiting RpcSendReceiveRq.
void BoardImpl::RpcRx(unsigned char* client_data, TwcShmPipeClient_s* client, unsigned char* data, int dataLen)
{
    (void)client;
    BoardImpl* self = (BoardImpl*)client_data;
    TwcShmRpcRq* msg = (TwcShmRpcRq*)data;
    if (msg->base.fc == TwcShmRpcFc_Timer)
    {
        TwcLocalMutex_Lock(&self->lock);
        TwcShmRpcRqLe_s* rq = TwcShmRpcActiveRqMgr_FindRq(&self->rqActv, msg->base.rqId, NULL, 1);
        TwcLocalMutex_Unlock(&self->lock);
        if (rq != NULL)
        {
            SetEvent((HANDLE)rq->rq.timer.handle);
            TwcLocalMutex_Lock(&self->lock);
            TwcShmRqPool_Free(&self->rqPool, rq);
            TwcLocalMutex_Unlock(&self->lock);
        }
        else
        {
            printf("RPC: Time comp. w/o matching rq\n");
        }
    }
    else if (msg->base.fc == TwcShmRpcFc_SwitchProgram)
    {
        TwcLocalMutex_Lock(&self->lock);
        TwcShmRpcRqLe_s* rq = TwcShmRpcActiveRqMgr_FindRq(&self->rqActv, msg->base.rqId, NULL, 1);
        TwcLocalMutex_Unlock(&self->lock);
        if (rq != NULL)
        {
            TwcLocalMutex_Lock(&self->lock);
            TwcShmRpcRqLe_s* rply = TwcShmRqPool_Alloc(&self->rqPool);
            TwcLocalMutex_Unlock(&self->lock);
            memcpy(&rply->rq, data, dataLen);
            ReplyInfo* replyInfo = (ReplyInfo*)rq->rq.base.clientId;
            replyInfo->rply = rply;
            replyInfo->rplyLen = dataLen;
            TwcShmEvent_Wake(replyInfo->evt);
        }
        else
        {
            printf("RPC: Synchronous completion w/o rq\n");
        }
    }
}

// 0x1001AFE0
int BoardImpl::RpcAllMatchFn(unsigned char* userData, TwcShmRpcRqLe_s* rq)
{
    (void)userData; (void)rq;
    return 1;
}

// 0x1001B020. Copies the full 300-byte request into a pool block (keeping the pool's rqId),
// sends rqLen bytes of it, and either keeps it active until the reply (timers) or frees it.
void BoardImpl::RpcSendRq(TwcShmRpcRq* rqUser, int rqLen, bool oneWay)
{
    if (spClient.hPipe == INVALID_HANDLE_VALUE)
        throw new Exception("RPC: Not connected to pipeline\n");
    TwcLocalMutex_Lock(&lock);
    TwcShmRpcRqLe_s* rq = TwcShmRqPool_Alloc(&rqPool);
    TwcLocalMutex_Unlock(&lock);
    if (rq == NULL)
        throw new Exception("RPC: Can't allocate request from pool\n");
    int rqId = rq->rq.base.rqId;
    memcpy(&rq->rq, rqUser, sizeof(rq->rq));
    rq->rq.base.rqId = rqId;
    if (!oneWay)
    {
        TwcLocalMutex_Lock(&lock);
        TwcShmRpcActiveRqMgr_ActivateRq(&rqActv, rq);
        TwcLocalMutex_Unlock(&lock);
    }
    if (TwcShmPipeClient_TxAsynch(&spClient, (unsigned char*)&rq->rq, rqLen) != 0)
        throw new Exception("RPC: Can't send to pipe\n");
    if (oneWay)
    {
        TwcLocalMutex_Lock(&lock);
        TwcShmRqPool_Free(&rqPool, rq);
        TwcLocalMutex_Unlock(&lock);
    }
}

// 0x1001B420. Sends and waits up to maxMs for the reply. Returns the reply length and the
// reply block in *rply (NULL on timeout); the caller frees the block to rqPool.
int BoardImpl::RpcSendReceiveRq(TwcShmRpcRq* rqUser, int rqLen, int maxMs, TwcShmRpcRqLe_s** rply)
{
    ReplyInfo replyInfo;
    TwcShmEvent evt;
    if (spClient.hPipe == INVALID_HANDLE_VALUE)
        throw new Exception("RPC: Not connected to pipeline\n");
    TwcLocalMutex_Lock(&lock);
    TwcShmRpcRqLe_s* rq = TwcShmRqPool_Alloc(&rqPool);
    TwcLocalMutex_Unlock(&lock);
    if (rq == NULL)
        throw new Exception("RPC: Can't allocate request from pool\n");
    int rqId = rq->rq.base.rqId;
    memcpy(&rq->rq, rqUser, sizeof(rq->rq));
    rq->rq.base.rqId = rqId;
    replyInfo.rply = NULL;
    replyInfo.rplyLen = 0;
    replyInfo.evt = &evt;
    rq->rq.base.clientId = (unsigned char*)&replyInfo;
    TwcLocalMutex_Lock(&lock);
    TwcShmRpcActiveRqMgr_ActivateRq(&rqActv, rq);
    TwcLocalMutex_Unlock(&lock);
    TwcShmEvent_InitLocal(&evt);
    if (TwcShmPipeClient_TxAsynch(&spClient, (unsigned char*)&rq->rq, rqLen) != 0)
        throw new Exception("RPC: Can't send to pipe\n");
    TwcShmEvent_Wait(&evt, maxMs);
    TwcLocalMutex_Lock(&lock);
    TwcShmRpcActiveRqMgr_FindRq(&rqActv, rq->rq.base.rqId, NULL, 1);
    TwcShmRqPool_Free(&rqPool, rq);
    TwcLocalMutex_Unlock(&lock);
    TwcShmEvent_Destroy(&evt);
    *rply = replyInfo.rply;
    return replyInfo.rplyLen;
}

// 0x1001B8F0. Nothing is released (the pipe thread keeps running).
BoardImpl::~BoardImpl()
{
}

// 0x1001B950
bool BoardImpl::status(void* statusBuffer)
{
    (void)statusBuffer;
    return false;
}

// 0x1001B990
std::string BoardImpl::getFirmwareVersion()
{
    return std::string("TWC TS2 1.0.0 (tsii Gstreamer Link)");
}

// 0x1001BA10
bool BoardImpl::uploadFirmware(unsigned char* buff, unsigned long offset, unsigned long length)
{
    (void)buff; (void)offset; (void)length;
    return true;
}

// 0x1001BA50
bool BoardImpl::downloadFirmware(unsigned char* buff, unsigned long offset, unsigned long length)
{
    (void)buff; (void)offset; (void)length;
    return false;
}

// 0x1001BA90. The request is otherwise uninitialised stack memory, as in the original
// (only the fields below are meaningful to the server).
void BoardImpl::signalAtTimeCode(VideoTimeCode vtc, void* h, TimeSource src)
{
    TwcShmRpcRq rq;
    RpcWaitConnect();
    rq.base.fc = TwcShmRpcFc_Timer;
    rq.base.rqType = TwcShmRpcMsgType_Rqst;
    rq.timer.timeSource = (unsigned char)src;
    rq.timer.timerOp = TwcShmRpcTimerOp_SignalAtTimeCode;
    rq.timer.time = vtc.ToInt();
    rq.timer.handle = (unsigned int)h;
    RpcSendRq(&rq, sizeof(TwcShmRpcTimerRqInfo), false);
}

// 0x1001BB90
void BoardImpl::signalInFrames(unsigned int frames, void* h, TimeSource src)
{
    TwcShmRpcRq rq;
    RpcWaitConnect();
    rq.base.fc = TwcShmRpcFc_Timer;
    rq.base.rqType = TwcShmRpcMsgType_Rqst;
    rq.timer.timeSource = (unsigned char)src;
    rq.timer.timerOp = TwcShmRpcTimerOp_SignalInFrames;
    rq.timer.time = frames;
    rq.timer.handle = (unsigned int)h;
    RpcSendRq(&rq, sizeof(TwcShmRpcTimerRqInfo), false);
}

// 0x1001BC90. One-way: the pending signal request stays in rqActv until the server answers.
void BoardImpl::cancelTimeCode(VideoTimeCode vtc, void* h, TimeSource src)
{
    TwcShmRpcRq rq;
    RpcWaitConnect();
    rq.base.fc = TwcShmRpcFc_Timer;
    rq.base.rqType = TwcShmRpcMsgType_Rqst;
    rq.timer.timeSource = (unsigned char)src;
    rq.timer.timerOp = TwcShmRpcTimerOp_CancelTimeCode;
    rq.timer.time = vtc.ToInt();
    rq.timer.handle = (unsigned int)h;
    RpcSendRq(&rq, sizeof(TwcShmRpcTimerRqInfo), true);
}

// 0x1001BD90. currentTime = pipeline output time; vizTime = renderer time if it is 1..2999
// frames ahead, otherwise the output time as well.
void BoardImpl::queryTimeCode(VideoTimeCode& vizTimeCode, VideoTimeCode& currentTimeCode)
{
    _TwcVizGstClient* vgc = &vizGstClient;
    VideoTimeCode vitcTc;
    RpcWaitConnect();
    int vitcInt = vgc->shm->timestamp[0].vitc;
    VideoTimeCode::FromInt(vitcInt, &vitcTc);
    currentTimeCode = vitcTc;
    int ahead = vitcSnDiff(vgc->shm->timestamp[1].vitcSn, vgc->shm->timestamp[0].vitcSn);
    if (ahead > 0 && ahead < 3000)
        vitcInt = vgc->shm->timestamp[1].vitc;
    VideoTimeCode::FromInt(vitcInt, &vitcTc);
    vizTimeCode = vitcTc;
}

// 0x1001BF30. Only the time codes are real.
void BoardImpl::queryPerformance(PerformanceStats& ps)
{
    ps.roundTripRenderTime = 0;
    ps.idleTime = 0;
    ps.timerTickResolution = 0;
    ps.renderedFrameCount = 0;
    ps.freeFrameCount = 0;
    queryTimeCode(ps.renderTime, ps.videoTime);
}

// 0x1001BFE0, 0x1001C0D0, 0x1001C1C0, 0x1001C2B0: accepted and ignored.
bool BoardImpl::persistentConfigAdd(std::string key, std::string value)
{
    (void)key; (void)value;
    return true;
}

bool BoardImpl::persistentConfigRemove(std::string key, std::string value)
{
    (void)key; (void)value;
    return true;
}

bool BoardImpl::persistentConfigUpdate(std::string key, std::string value)
{
    (void)key; (void)value;
    return true;
}

bool BoardImpl::persistentConfigInit(std::string key, std::string value)
{
    (void)key; (void)value;
    return true;
}

// 0x1001C3A0
void BoardImpl::persistentConfigComplete()
{
}

// 0x1001C3E0. The event is never signalled.
void BoardImpl::listenForHealthEvents(void* h)
{
    (void)h;
    RpcWaitConnect();
}

// 0x1001C440
void BoardImpl::updateTime(unsigned int time, bool isDst)
{
    (void)time; (void)isDst;
}

// 0x1001C480. A fixed placeholder document (note the mismatched </errors>).
std::string BoardImpl::getHealth()
{
    return std::string("<health><error time=\"03-10-2010 21:33:14\"><key name=\"boardHealth\">BAD: V-E-R-N!!!</key></errors></health>");
}

// ---- BoardInfoImpl ----

// 0x1001C500
BoardInfoImpl::BoardInfoImpl()
{
    BoardImpl* b = (BoardImpl*)Board::open(Control);
    b->RpcWaitConnect();
}

// 0x1001C580
void BoardInfoImpl::getFrameDimensions(int& width, int& height)
{
    BoardImpl* b = (BoardImpl*)Board::open(Control);
    width = b->vizGstClient.shm->vidWidth;
    height = b->vizGstClient.shm->vidHeight;
}

// 0x1001C600
int BoardInfoImpl::getNumAudioChannels()
{
    BoardImpl* b = (BoardImpl*)Board::open(Control);
    return b->vizGstClient.shm->audChans;
}

// 0x1001C660
bool BoardInfoImpl::isHD()
{
    int width, height;
    getFrameDimensions(width, height);
    return width > 720;
}

// 0x1001C730
bool BoardInfoImpl::isSD()
{
    return !isHD();
}

// 0x1001C7A0
bool BoardInfoImpl::useFilePlayer()
{
    return true;
}

} // namespace tsii
