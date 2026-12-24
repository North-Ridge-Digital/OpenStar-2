// OfflineDecoderMgr.cpp - tsii::OfflineDecoderMgr (translation unit 0x10019058..0x1001e2b4).
//
// File name INFERRED (the unit has no __FILE__ string); the class name is from RTTI
// (N4tsii17OfflineDecoderMgrE) and from the trace module name "OfflineDecoderMgr".
// Function names other than processDecoderPkt (named by its own trace string) are INFERRED.
//
// Unit contents in address order (C++ part, -O0):
//   0x10019058 twcSwap32 / 0x100190b0 twcLe32       (twc_api.h inlines)
//   0x100190f0 stop()                               (unreferenced root)
//   0x1001911c std::__verify_grouping, 0x10019320 static init, 0x10019438 ctor_004,
//   0x10019474 __tcf (ios_base::Init), then:
//   0x100194b0 startTrace   0x10019650 traceSleep   0x100196bc traceDump
//   0x10019734 pollStatus   0x10019968 pushToDecoder 0x10019c44 connect
//   0x1001a128 popMsg       0x1001a284 pushMsg      0x1001a36c onMpegSend
//   0x1001a490 join         0x1001a4d0/0x1001a61c/0x1001a768 D0/D1/D2
//   0x1001a8b4/0x1001ac14 constructors  0x1001af74 sendPktFree
//   0x1001b0a0 processDecoderPkt        0x1001b228 run
//   0x1001b63c.. boost/std template instantiations (list, queue, bind, function,
//   lock_guard/unique_lock, condition_variable), 0x1001b664 le32ToCpu, 0x1001cee8 msg_cast<TsiiFrameMsg>.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sched.h>
#include <iostream>
#include <string>
#include <exception>
#include <functional>
#include <boost/bind.hpp>
#include "OfflineDecoderMgr.h"
#include "FrameBuffer.h"

#include "tsii_types.h"
#include "tsii_msg_structures.h"

#if defined(__has_include)
#if __has_include("FrameFree.h")
#include "FrameFree.h"
#define TSII_HAVE_FRAMEFREE_H 1
#endif
#endif
#ifndef TSII_HAVE_FRAMEFREE_H
namespace tsii {
/* 0x10029594 (FrameFree unit): answers a frame/packet message with its frame free. */
void sendFrameFree(boost::shared_ptr<MsgDispatcher> dispatcher, boost::shared_ptr<Msg> msg);
}
#endif

namespace tsii {

/* 0x1001b664 INFERRED name. The MPEG frame header is written by the (x86) host, so its
 * fields are little-endian. Same body (and an own copy) in the PipelineMgr unit at
 * 0x10022160: a static inline of a shared header. */
static inline UINT32 le32ToCpu(UINT32 x)
{
    UINT32 r = 0;
    r |= (x & 0xff) << 24;
    r |= (x & 0xff00) << 8;
    r |= (x & 0xff0000) >> 8;
    r |= (x & 0xff000000) >> 24;
    return r;
}

/* msg_cast<TsiiFrameMsg> (weak instance 0x1001cee8, shared with PipelineMgr): Msg.h */

/* 0x100190f0 */
void OfflineDecoderMgr::stop()
{
    stop_ = true;
}

/* 0x100194b0: creates the trace server (once per process: TWCTraceCreate(NULL) returns NULL
 * when it already exists) and attaches the "OfflineDecoderMgr" module with two commands. */
int OfflineDecoderMgr::startTrace()
{
    TWCTrace_t* trace = TWCTraceCreate(NULL);
    if (trace != NULL)
    {
        TWCTraceSetDefaults(&traceSettings_);
        traceSettings_.port = 1234;
        if (abs(TWCTraceStart(trace, &traceSettings_)) > 0)
        {
            std::cout << "Could not start trace" << std::endl;
            return -1;
        }
    }

    TWCTraceCallback_t callbacks[2] = {
        { traceDump,  "dump",  "dump [level]       - Dumps information" },
        { traceSleep, "sleep", "sleep <n>          - Set push sleep" },
    };
    TWCModuleInterface_t module;
    module.numcallbacks = 2;
    module.arg = this;
    module.name = "OfflineDecoderMgr";
    module.alias = NULL;
    module.callbacks = callbacks;
    trace_ = TWCTraceAttachModule(&module);
    if (trace_ == NULL)
        std::cout << "Error creating trace" << std::endl;
    else
        trace_->mask = TWCTraceStd_Error;
    // As in the original (0x10019630): the success path falls off the end without a return
    // value; connect() ignores the result.
}

/* 0x10019650 trace command "sleep <n>": delay (ms) before each copy into the ts FIFO. */
void OfflineDecoderMgr::traceSleep(void* arg, const char* args)
{
    OfflineDecoderMgr* self = (OfflineDecoderMgr*)arg;
    int n = 1;
    if (args != NULL)
        sscanf(args, "%d", &n);
    self->pushSleep_ = n;
}

/* 0x100196bc trace command "dump": copy statistics (the level argument is not used). */
void OfflineDecoderMgr::traceDump(void* arg, const char* args)
{
    OfflineDecoderMgr* self = (OfflineDecoderMgr*)arg;
    TWCTracePrintf(self->trace_, "\ncopys:            %d\ncopy_ticks_last:  %lld\ncopy_ticks_tot:   %lld\n",
                   self->copys_, self->copyTicksLast_, self->copyTicksTot_);
}

/* 0x10019734: drains the DSP status FIFO; on a DecodeErr sends StopDecode. Nothing in tsii.x
 * calls it (OnlineDecoderMgr has the live copy, 0x100203c0). */
void OfflineDecoderMgr::pollStatus()
{
    TWCFifoElement_t elem;
    for (;;)
    {
        if (dm6467_.status->Get(dm6467_.status, &elem) != 0)
            break;
        TWCDM6467StatusMsg_t* status = (TWCDM6467StatusMsg_t*)elem.user;
        int type = twcLe32(status->type);
        if (type == DecodeOK)
            TWCTracePrintf(trace_, "%d DecoderOK\n", decSettings_.decNum);
        else if (type == DecodeErr)
        {
            decoderError_ = 1;
            TWCTracePrintf(trace_, "%d DecoderErr\n", decSettings_.decNum);
        }
        else
            TWCTracePrintf(trace_, "%d Undefined status=%d\n", decSettings_.decNum, twcLe32(status->type));
        dm6467_.status->Free(dm6467_.status, &elem);
    }
    if (decoderError_ == 1)
    {
        if (dm6467_.ctrl->Alloc(dm6467_.ctrl, &elem, sizeof(TWCDM6467CtrlMsg_t)) == 0)
        {
            TWCDM6467CtrlMsg_t* ctrl = (TWCDM6467CtrlMsg_t*)elem.user;
            ctrl->type = (TWCDM6467CtrlMsgTypes_t)twcLe32(StopDecode);
            dm6467_.ctrl->Put(dm6467_.ctrl, &elem, sizeof(TWCDM6467CtrlMsg_t));
            stopSent_ = 1;
        }
    }
}

/* 0x10019968: copies the MPEG bytes of one offline packet buffer (MpegFrame: 512-byte
 * TsiiFrameHeader, then the transport stream) into the ts FIFO of the DM6467, in pieces of
 * at most one FIFO element. */
void OfflineDecoderMgr::pushToDecoder(uint8_t* pkt)
{
    MpegFrame* frame = (MpegFrame*)pkt;
    char* src = (char*)frame->mpeg;
    UINT32 remaining = le32ToCpu(frame->header.user.mpegSize);
    if (trace_->mask & TWCTraceStd_Warn)
        printf("hostIndex=%d mpegSize=0x%x\n", frame->header.user.hostIndex, remaining);

    while (remaining != 0)
    {
        TWCFifoElement_t elem;
        // 673792 = 0xa4800 = 3584 transport packets of 188 bytes
        while (abs(dm6467_.ts->Alloc(dm6467_.ts, &elem, 673792)) > 0)
            usleep(33000);
        if (trace_->mask & TWCTraceStd_Error)
            std::cout << "allocated " << elem.sz << " bytes for transport stream" << std::endl;

        size_t len = (UINT32)elem.sz < remaining ? (UINT32)elem.sz : remaining;   /* unsigned compare */
        if (pushSleep_ != 0)
            usleep(pushSleep_ * 1000);
        unsigned long long t0 = TWCTicks();
        memcpy(elem.user, src, len);
        unsigned long long dt = TWCTicks() - t0;
        copys_++;
        copyTicksLast_ = dt;
        copyTicksTot_ += dt;
        dm6467_.ts->Put(dm6467_.ts, &elem, len);
        remaining -= len;
        src += len;
    }
}

/* 0x10019c44: opens the connection to DM6467 #1 and sends SetInput, then StartDecode. */
int OfflineDecoderMgr::connect()
{
    int decNum = 1;
    std::cout << "Setup FIFO to decoder here" << std::endl;
    startTrace();
    TWCHostDM6467SetDefaults(&decSettings_);
    decSettings_.decNum = decNum;
    if (abs(TWCHostDM6467Create(&dm6467_, &decSettings_, -1LL)) > 0)
    {
        std::cout << "Error creating connection to DM6467 " << decNum << std::endl;
        return -1;
    }
    std::cout << "Created TS connection to DM6467 " << decNum << std::endl;

    TWCFifoElement_t elem;
    if (setInputSent_ == 0 && dm6467_.ctrl->Alloc(dm6467_.ctrl, &elem, sizeof(TWCDM6467CtrlMsg_t)) == 0)
    {
        TWCDM6467InpMsg_t* in = (TWCDM6467InpMsg_t*)elem.user;
        in->id = (TWCDM6467CtrlMsgTypes_t)twcLe32(SetInput);
        // As in the original: input (and dataPID) are stored without twcLe32.
        in->input = (decodeMode_ & TWCDecodeMode_Offline) == 0;
        in->audioPID = twcLe32(audioPid_);
        in->videoPID = twcLe32(videoPid_);
        in->pcrPID = twcLe32(pcrPid_);
        in->dataPID = 0;
        in->audioOffsetInTics = twcLe32(audioOffsetInTics_);
        in->dpiPID = twcLe32(0xffffffff);
        in->decodeMode = (TWCDecodeMode_t)twcLe32(decodeMode_);
        std::cout << "Sending SetInput cmd to DM6467 " << decNum << std::endl;
        printf("type=0x%x input=0x%x audioPID=0x%x videoPID=0x%x pcrPID=0x%x dataPID=0x%x dpiPID=0x%x decodeMode=0x%x\n",
               in->id, in->input, in->audioPID, in->videoPID, in->pcrPID, in->dataPID, in->dpiPID,
               in->decodeMode);
        dm6467_.ctrl->Put(dm6467_.ctrl, &elem, sizeof(TWCDM6467CtrlMsg_t));
        setInputSent_ = 1;
    }
    if (startSent_ == 0)
    {
        std::cout << "allocating start msg for DM6467 " << decNum << std::endl;
        if (dm6467_.ctrl->Alloc(dm6467_.ctrl, &elem, sizeof(TWCDM6467CtrlMsg_t)) == 0)
        {
            TWCDM6467CtrlMsg_t* ctrl = (TWCDM6467CtrlMsg_t*)elem.user;
            ctrl->type = (TWCDM6467CtrlMsgTypes_t)twcLe32(StartDecode);
            std::cout << "Sending StartDecode cmd to DM6467 " << decNum << std::endl;
            dm6467_.ctrl->Put(dm6467_.ctrl, &elem, sizeof(TWCDM6467CtrlMsg_t));
            startSent_ = 1;
        }
    }
    std::cout << "msg to DM6467 " << decNum << " DONE" << std::endl;
    return 0;
}

/* 0x1001a128: blocks until the handler has queued a packet message. */
boost::shared_ptr<Msg> OfflineDecoderMgr::popMsg()
{
    boost::unique_lock<boost::mutex> lock(queueMutex_);
    while (queue_.empty())
        queueCond_.wait(lock);
    boost::shared_ptr<Msg> msg = queue_.front();
    queue_.pop();
    if (trace_->mask & TWCTraceStd_Warn)
        std::cout << "q" << std::flush;
    return msg;
}

/* 0x1001a284 */
void OfflineDecoderMgr::pushMsg(boost::shared_ptr<Msg> msg)
{
    boost::lock_guard<boost::mutex> lock(queueMutex_);
    if (trace_->mask & TWCTraceStd_Warn)
        std::cout << "Q" << std::flush;
    queue_.push(msg);
    queueCond_.notify_one();
}

/* 0x1001a36c: handler of OFFLINE_DECODER_MPEG_SEND (0x0105). The frame free goes out
 * before the packet has been copied; the buffer itself is released by
 * PPC_OFL_DECODER_PKT_FREE (sendPktFree) after the copy. */
void OfflineDecoderMgr::onMpegSend(boost::shared_ptr<Msg> msg)
{
    sendFrameFree(dispatcher_, msg);
    pushMsg(msg);
}

/* 0x1001a490 */
void OfflineDecoderMgr::join()
{
    thread_.join();
}

/* 0x1001a4d0 (D0), 0x1001a61c (D1), 0x1001a768 (D2): members only; the thread is detached
 * by ~thread, not stopped. */
OfflineDecoderMgr::~OfflineDecoderMgr()
{
}

/* 0x1001a8b4 (C1), 0x1001ac14 (C2). As in the original the thread starts before the body
 * stores the parameters and clears the counters. */
OfflineDecoderMgr::OfflineDecoderMgr(boost::shared_ptr<MsgDispatcher> dispatcher, int audioPid,
                                     int videoPid, int pcrPid, int audioOffsetInTics, int decodeMode)
    : stop_(false),
      dispatcher_(dispatcher),
      queueMutex_(),
      queueCond_(),
      queue_(),
      thread_(boost::bind(&OfflineDecoderMgr::run, this))
{
    audioPid_ = audioPid;
    videoPid_ = videoPid;
    pcrPid_ = pcrPid;
    audioOffsetInTics_ = audioOffsetInTics;
    decodeMode_ = decodeMode;
    dispatcher_->registerHandler(TSII_MSG_TYPE(OFFLINE_DECODER_OPCODE, OFFLINE_DECODER_MPEG_SEND_CMD),  /* 0x0105 */
                                 std::bind1st(std::mem_fun(&OfflineDecoderMgr::onMpegSend), this));
    startSent_ = 0;
    setInputSent_ = 0;
    pushSleep_ = 100;
    unused_ = 0;
    copys_ = 0;
    copyTicksLast_ = 0;
    copyTicksTot_ = 0;
}

/* 0x1001af74: PPC_OFL_DECODER_PKT_FREE (0x2908, TsiiFrameMsg, 20 bytes) with the
 * boardIndex of the packet message; main routes it to the host. */
void OfflineDecoderMgr::sendPktFree(boost::shared_ptr<MsgDispatcher> dispatcher, boost::shared_ptr<Msg> msg)
{
    boost::shared_ptr<Msg> freeMsg =
        Msg::create(TSII_MSG_TYPE(PPC_OPCODE, PPC_OFL_DECODER_PKT_FREE_CMD), sizeof(TsiiFrameMsg));
    TsiiFrameMsg* src = (TsiiFrameMsg*)msg->buff();
    ((TsiiFrameMsg*)freeMsg->buff())->boardIndex = src->boardIndex;
    dispatcher->dispatch(freeMsg);
}

/* 0x1001b0a0 */
void OfflineDecoderMgr::processDecoderPkt(boost::shared_ptr<Msg> msg)
{
    TsiiFrameMsg* frameMsg = msg_cast<TsiiFrameMsg>(msg);
    uint8_t* oflBuff = FrameBuffer::offlinePacket(frameMsg->boardIndex);
    if (trace_->mask & TWCTraceStd_Warn)
        printf("processDecoderPkt frameMsg->boardIndex = %d oflBuff=0x%x\n", frameMsg->boardIndex,
               (unsigned int)oflBuff);
    pushToDecoder(oflBuff);
    sendPktFree(dispatcher_, msg);
}

/* 0x1001b228 thread body (try ranges from the LSDA: 0x1001b26c..0x1001b480). */
void OfflineDecoderMgr::run()
{
    stop_ = false;
    try
    {
        std::cout << "OfflineDecoderMgr start" << std::endl;
        struct sched_param sp;
        memset(&sp, 0, sizeof(sp));
        sp.sched_priority = 69;
        if (abs(sched_setscheduler(0, SCHED_RR, &sp)) > 0)
            std::cout << "Unable to set priority of OfflineDecoderMgr" << std::endl;

        int rc = connect();
        if (rc == 0)
        {
            while (stop_ != true)
            {
                std::cout << "Waiting for decoder pkt data" << std::endl;
                boost::shared_ptr<Msg> msg = popMsg();
                if (trace_->mask & TWCTraceStd_Warn)
                    std::cout << "Calling processDecoderPkt" << std::endl;
                processDecoderPkt(msg);
            }
        }
        else
        {
            std::cout << "OfflineDecoderMgr FAILED to connect! error=" << rc << std::endl;
        }
    }
    catch (std::string& e)
    {
        std::cout << "OfflineDecoderMgr error: " << e.c_str() << std::endl;
    }
    catch (std::exception& e)
    {
        std::cout << "OfflineDecoderMgr error: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cout << "OfflineDecoderMgr unhandled exception" << std::endl;
    }
    std::cout << "OfflineDecoderMgr end" << std::endl;
}

} // namespace tsii
