/*
 * OnlineDecoderMgr.h - tsii::OnlineDecoderMgr: drives DM6467 number 0 (the "online"
 * decoder DSP, live ASI or UDP input): sends it SetInput/StartDecode, forwards its decoder
 * statistics to the host as DSP_STATISTICS and its data packets as PACKET_UPSTR_IP_PKT.
 *
 * Translation unit 0x1001e2b4..0x10022160 (opens with the twc_api.h byte-swap inlines
 * 0x1001e2b4/0x1001e30c, then the unreferenced root stop() 0x1001e34c,
 * std::__verify_grouping 0x1001e378, static init 0x1001e57c). The next unit (PipelineMgr)
 * starts at 0x10022160 with its own header inlines (le32 swap 0x10022160, VITC increment
 * 0x100221f0) ahead of its __verify_grouping 0x10022344.
 * RTTI N4tsii16OnlineDecoderMgrE; vtable 0x10043548 = { D1 0x1001f20c, D0 0x1001f0c0 }.
 *
 * Object layout (size 0xf0, constructor 0x1001f4a4); +0x00..+0xcf as in OfflineDecoderMgr:
 *   +0x00  vptr
 *   +0x04  bool stop_
 *   +0x08  shared_ptr<MsgDispatcher> dispatcher_
 *   +0x10  boost::mutex queueMutex_
 *   +0x28  boost::condition_variable queueCond_
 *   +0x58  std::queue<shared_ptr<Msg>, std::list<shared_ptr<Msg> > > queue_
 *          (filled by the 0x0105 handler, never emptied: popMsg is not called)
 *   +0x60  boost::thread thread_
 *   +0x80  TWCHostDM6467Settings_t decSettings_   decNum = 0
 *   +0x8c  TWCTraceSettings_t traceSettings_      port = 1234
 *   +0x9c  TWCHostDM6467_t dm6467_          ctrl +0xb0, status +0xb4, ts +0xb8, twcdata +0xbc
 *   +0xc0  int startSent_
 *   +0xc4  int setInputSent_
 *   +0xc8  int stopSent_
 *   +0xcc  int decoderError_
 *   +0xd0  int input_                       SetInput.input
 *   +0xd4  int audioPid_
 *   +0xd8  int videoPid_
 *   +0xdc  int pcrPid_
 *   +0xe0  int dataPid_
 *   +0xe4  int dpiPid_
 *   +0xe8  int audioOffsetInTics_
 *   +0xec  int decodeMode_
 * File static: bool sendIpPkts (0x1008de0e, .bss): IP init/shutdown from the host.
 */
#ifndef TSII_ONLINEDECODERMGR_H
#define TSII_ONLINEDECODERMGR_H

#include <stddef.h>
#include <queue>
#include <list>
#include <boost/shared_ptr.hpp>
#include <boost/thread/thread.hpp>
#include <boost/thread/mutex.hpp>
#include <boost/thread/condition_variable.hpp>
#include "Msg.h"
#include "MsgDispatcher.h"
#include "twc_api.h"

namespace tsii {

class OnlineDecoderMgr
{
public:
    /* 0x1001f4a4 (C1, called by main), 0x1001f998 (C2).
     * input: SetInput.input; main passes 1 (ASI), or 2 when TSTORM UDP_IN is set.
     * audioOffsetInTics: 2800, or 850 with the Nielsen card.
     * decodeMode: TWCDecodeMode_t bits; 7 (InHd|OutHd|Aud6Ch) on the HD decoder,
     *   15 (InHd|OutHd|Aud6Ch|AudTPcm) on the SD decoder. */
    OnlineDecoderMgr(boost::shared_ptr<MsgDispatcher> dispatcher, int input, int audioPid,
                     int videoPid, int pcrPid, int dataPid, int dpiPid, int audioOffsetInTics,
                     int decodeMode);
    virtual ~OnlineDecoderMgr();    /* D0 0x1001f0c0, D1 0x1001f20c, D2 0x1001f358 */

    void join();                    /* 0x1001f080 boost::thread::join */
    void stop();                    /* 0x1001e34c INFERRED name: stop_ = true; never called */

private:
    void run();                                             /* 0x10020958 thread body */
    int connect();                                          /* 0x1001e814 INFERRED name */
    void pollStatus();                                      /* 0x100203c0 INFERRED name */
    void drainTwcData();                                    /* 0x10020848 INFERRED name */
    void onIpShutdown(boost::shared_ptr<Msg> msg);          /* 0x1001e70c INFERRED name: 0x0104 */
    void onIpInit(boost::shared_ptr<Msg> msg);              /* 0x1001e790 INFERRED name: 0x0004 */
    void onMpegSend(boost::shared_ptr<Msg> msg);            /* 0x1001eff4 INFERRED name: 0x0105 */
    void pushMsg(boost::shared_ptr<Msg> msg);               /* 0x1001ef24 INFERRED name */
    boost::shared_ptr<Msg> popMsg();                        /* 0x1001ede0 INFERRED name; never called */

    static void forewardDspStatsMsg(boost::shared_ptr<MsgDispatcher> dispatcher,
                                    TWCDM6467DecStatsMsg_t* stats);     /* 0x1001fe8c (name from its message) */
    static void forwardIpPkt(boost::shared_ptr<MsgDispatcher> dispatcher,
                             const void* data, int len);                /* 0x1002065c INFERRED name */

    bool stop_;
    boost::shared_ptr<MsgDispatcher> dispatcher_;
    boost::mutex queueMutex_;
    boost::condition_variable queueCond_;
    std::queue<boost::shared_ptr<Msg>, std::list<boost::shared_ptr<Msg> > > queue_;
    boost::thread thread_;
    TWCHostDM6467Settings_t decSettings_;
    TWCTraceSettings_t traceSettings_;
    TWCHostDM6467_t dm6467_;
    int startSent_;
    int setInputSent_;
    int stopSent_;
    int decoderError_;
    int input_;
    int audioPid_;
    int videoPid_;
    int pcrPid_;
    int dataPid_;
    int dpiPid_;
    int audioOffsetInTics_;
    int decodeMode_;
};

} // namespace tsii

#endif /* TSII_ONLINEDECODERMGR_H */
