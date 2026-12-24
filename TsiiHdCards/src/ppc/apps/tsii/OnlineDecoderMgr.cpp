// OnlineDecoderMgr.cpp - tsii::OnlineDecoderMgr (translation unit 0x1001e2b4..0x10022160).
//
// File name INFERRED; class name from RTTI (N4tsii16OnlineDecoderMgrE) and the
// "OnlineDecoderMgr start/end" strings. Function names other than forewardDspStatsMsg
// (named in its own message) are INFERRED.
//
// Unit contents in address order (-O0):
//   0x1001e2b4 twcSwap32 / 0x1001e30c twcLe32       (twc_api.h inlines)
//   0x1001e34c stop()                               (unreferenced root)
//   0x1001e378 std::__verify_grouping, 0x1001e57c static init, 0x1001e694 ctor_005, 0x1001e6d0 __tcf
//   0x1001e70c onIpShutdown  0x1001e790 onIpInit     0x1001e814 connect
//   0x1001ede0 popMsg        0x1001ef24 pushMsg      0x1001eff4 onMpegSend
//   0x1001f080 join          0x1001f0c0/0x1001f20c/0x1001f358 D0/D1/D2
//   0x1001f4a4/0x1001f998 constructors
//   0x1001fe8c forewardDspStatsMsg  0x100203c0 pollStatus  0x1002065c forwardIpPkt
//   0x10020848 drainTwcData  0x10020958 run
//   0x10020bf8..0x10022160 boost/std template instantiations.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <iostream>
#include <string>
#include <exception>
#include <functional>
#include <boost/bind.hpp>
#include "OnlineDecoderMgr.h"

#include "tsii_types.h"
#include "tsii_msg_structures.h"

namespace tsii {

/* 0x1008de0e (.bss, so initially false): set by ONLINE_DECODER_IP_INIT (0x0004), cleared by
 * ONLINE_DECODER_IP_SHUTDOWN (0x0104). INFERRED: file static (no other unit uses it). */
static bool sendIpPkts;

/* 0x1001e34c */
void OnlineDecoderMgr::stop()
{
    stop_ = true;
}

/* 0x1001e70c: handler of ONLINE_DECODER_IP_SHUTDOWN (0x0104). */
void OnlineDecoderMgr::onIpShutdown(boost::shared_ptr<Msg> msg)
{
    msg->buff();    // result unused (0x1001e738)
    std::cout << "sendIpPkts=false" << std::endl;
    sendIpPkts = false;
}

/* 0x1001e790: handler of ONLINE_DECODER_IP_INIT (0x0004). */
void OnlineDecoderMgr::onIpInit(boost::shared_ptr<Msg> msg)
{
    msg->buff();    // result unused (0x1001e7bc)
    std::cout << "sendIpPkts=true" << std::endl;
    sendIpPkts = true;
}

/* 0x1001e814: starts the trace server, opens DM6467 #0, sends SetInput then StartDecode. */
int OnlineDecoderMgr::connect()
{
    int decNum = 0;
    std::cout << "Setup FIFO to decoder here" << std::endl;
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
        std::cout << "Created trace connection to DM6467 number " << decNum << std::endl;
    }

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
        in->input = twcLe32(input_);
        in->audioPID = twcLe32(audioPid_);
        in->videoPID = twcLe32(videoPid_);
        in->pcrPID = twcLe32(pcrPid_);
        in->dataPID = twcLe32(dataPid_);
        in->audioOffsetInTics = twcLe32(audioOffsetInTics_);
        in->dpiPID = twcLe32(dpiPid_);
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

/* 0x1001ede0: as OfflineDecoderMgr::popMsg, but "q" is printed unconditionally (this class
 * has no trace module). Nothing calls it. */
boost::shared_ptr<Msg> OnlineDecoderMgr::popMsg()
{
    boost::unique_lock<boost::mutex> lock(queueMutex_);
    while (queue_.empty())
        queueCond_.wait(lock);
    boost::shared_ptr<Msg> msg = queue_.front();
    queue_.pop();
    std::cout << "q" << std::flush;
    return msg;
}

/* 0x1001ef24 */
void OnlineDecoderMgr::pushMsg(boost::shared_ptr<Msg> msg)
{
    boost::lock_guard<boost::mutex> lock(queueMutex_);
    std::cout << "Q" << std::flush;
    queue_.push(msg);
    queueCond_.notify_one();
}

/* 0x1001eff4: handler of OFFLINE_DECODER_MPEG_SEND (0x0105), registered next to
 * OfflineDecoderMgr's. The queued messages are never taken off (popMsg has no caller). */
void OnlineDecoderMgr::onMpegSend(boost::shared_ptr<Msg> msg)
{
    pushMsg(msg);
}

/* 0x1001f080 */
void OnlineDecoderMgr::join()
{
    thread_.join();
}

/* 0x1001f0c0 (D0), 0x1001f20c (D1), 0x1001f358 (D2) */
OnlineDecoderMgr::~OnlineDecoderMgr()
{
}

/* 0x1001f4a4 (C1), 0x1001f998 (C2) */
OnlineDecoderMgr::OnlineDecoderMgr(boost::shared_ptr<MsgDispatcher> dispatcher, int input, int audioPid,
                                   int videoPid, int pcrPid, int dataPid, int dpiPid,
                                   int audioOffsetInTics, int decodeMode)
    : stop_(false),
      dispatcher_(dispatcher),
      queueMutex_(),
      queueCond_(),
      queue_(),
      thread_(boost::bind(&OnlineDecoderMgr::run, this))
{
    input_ = input;
    audioPid_ = audioPid;
    videoPid_ = videoPid;
    pcrPid_ = pcrPid;
    dataPid_ = dataPid;
    dpiPid_ = dpiPid;
    audioOffsetInTics_ = audioOffsetInTics;
    decodeMode_ = decodeMode;
    dispatcher_->registerHandler(TSII_MSG_TYPE(ONLINE_DECODER_OPCODE, ONLINE_DECODER_IP_INIT_CMD),      /* 0x0004 */
                                 std::bind1st(std::mem_fun(&OnlineDecoderMgr::onIpInit), this));
    dispatcher_->registerHandler(TSII_MSG_TYPE(ONLINE_DECODER_OPCODE, ONLINE_DECODER_IP_SHUTDOWN_CMD),  /* 0x0104 */
                                 std::bind1st(std::mem_fun(&OnlineDecoderMgr::onIpShutdown), this));
    dispatcher_->registerHandler(TSII_MSG_TYPE(OFFLINE_DECODER_OPCODE, OFFLINE_DECODER_MPEG_SEND_CMD), /* 0x0105 */
                                 std::bind1st(std::mem_fun(&OnlineDecoderMgr::onMpegSend), this));
    startSent_ = 0;
    setInputSent_ = 0;
}

/* 0x1001fe8c: DSP_STATISTICS (0x080d, TsiiDspStatsMsg, 48 bytes) to the host. The fields are
 * copied as the DSP wrote them (little-endian); decNum was filled in by pollStatus. */
void OnlineDecoderMgr::forewardDspStatsMsg(boost::shared_ptr<MsgDispatcher> dispatcher,
                                           TWCDM6467DecStatsMsg_t* stats)
{
    boost::shared_ptr<Msg> msg = Msg::create(TSII_MSG_TYPE(STATS_OPCODE, DSP_STATISTICS), sizeof(TsiiDspStatsMsg));
    TsiiDspStatsMsg* ptMsg = (TsiiDspStatsMsg*)msg->buff();
    if (ptMsg != NULL)
    {
        ptMsg->decNum = stats->decNum;
        ptMsg->videoFrameCnt = stats->videoFrameCnt;
        ptMsg->audioPid = stats->audioPid;
        ptMsg->audioPidCnt = stats->audioPidCnt;
        ptMsg->videoPid = stats->videoPid;
        ptMsg->videoPidCnt = stats->videoPidCnt;
        ptMsg->dataPid = stats->dataPid;
        ptMsg->dataPidCnt = stats->dataPidCnt;
        dispatcher->dispatch(msg);
    }
    else
    {
        puts("forewardDspStatsMsg ptMsg NULL");
    }
}

/* 0x100203c0: drains the status FIFO of DM6467 #0. DecodeStats go to the host; a DecodeErr
 * makes it send StopDecode once per call while the flag stays set. */
void OnlineDecoderMgr::pollStatus()
{
    TWCFifoElement_t elem;
    for (;;)
    {
        if (dm6467_.status->Get(dm6467_.status, &elem) != 0)
            break;
        TWCDM6467StatusMsg_t* status = (TWCDM6467StatusMsg_t*)elem.user;
        int type = twcLe32(status->type);
        if (type == DecodeOK)
            TWCTracePrintf(NULL, "Decoder %d OK\n", decSettings_.decNum);
        else if (type == DecodeErr)
        {
            decoderError_ = 1;
            TWCTracePrintf(NULL, "Decoder %d Err\n", decSettings_.decNum);
        }
        else if (type == DecodeStats)
        {
            status->decStats.decNum = twcLe32(decSettings_.decNum);
            forewardDspStatsMsg(dispatcher_, &status->decStats);
        }
        else
            TWCTracePrintf(NULL, "Decoder %d Undefined status=%d\n", decSettings_.decNum, twcLe32(status->type));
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

/* 0x1002065c: PACKET_UPSTR_IP_PKT (0x3c06, TsiiTransportPktMsg) carrying one twcdata FIFO
 * element, sent only while sendIpPkts is set (the message is allocated either way). */
void OnlineDecoderMgr::forwardIpPkt(boost::shared_ptr<MsgDispatcher> dispatcher, const void* data, int len)
{
    boost::shared_ptr<Msg> msg = Msg::create(TSII_MSG_TYPE(PACKET_OPCODE, PACKET_UPSTR_IP_PKT_CMD),
                                             ((len + 23) / 4) * 4);   /* header 16 + count 4 + len, rounded up to 4 */
    TsiiTransportPktMsg* pkt = (TsiiTransportPktMsg*)msg->buff();
    if (sendIpPkts == true)
    {
        pkt->payloadCount = len;
        memcpy(pkt->payload, data, len);
        dispatcher->dispatch(msg);
    }
}

/* 0x10020848 */
void OnlineDecoderMgr::drainTwcData()
{
    TWCFifoElement_t elem;
    while (dm6467_.twcdata->Get(dm6467_.twcdata, &elem) == 0)
    {
        forwardIpPkt(dispatcher_, elem.user, elem.sz);
        dm6467_.twcdata->Free(dm6467_.twcdata, &elem);
        usleep(1000);
    }
}

/* 0x10020958 thread body (try range from the LSDA: 0x10020998..0x10020a40). */
void OnlineDecoderMgr::run()
{
    stop_ = false;
    try
    {
        std::cout << "OnlineDecoderMgr start" << std::endl;
        int rc = connect();
        if (rc == 0)
        {
            while (stop_ != true)
            {
                drainTwcData();
                pollStatus();
                usleep(10000);
            }
        }
        else
        {
            std::cout << "OnlineDecoderMgr FAILED to connect! error=" << rc << std::endl;
        }
    }
    catch (std::string& e)
    {
        std::cout << "OnlineDecoderMgr error: " << e.c_str() << std::endl;
    }
    catch (std::exception& e)
    {
        std::cout << "OnlineDecoderMgr error: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cout << "OnlineDecoderMgr unhandled exception" << std::endl;
    }
    std::cout << "OnlineDecoderMgr end" << std::endl;
}

} // namespace tsii
