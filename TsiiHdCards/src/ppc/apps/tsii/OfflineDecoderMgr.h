/*
 * OfflineDecoderMgr.h - tsii::OfflineDecoderMgr: feeds the host's offline MPEG transport
 * stream packets to DM6467 number 1 (the "offline" decoder DSP).
 *
 * Translation unit 0x10019058..0x1001e2b4 (the unit opens with the two byte-swap inlines of
 * twc_api.h, then the unreferenced root stop() at 0x100190f0, then
 * std::__verify_grouping 0x1001911c and the static init 0x10019320/ctor_004 0x10019438).
 * RTTI N4tsii17OfflineDecoderMgrE; vtable 0x10042cb0 = { D1 0x1001a61c, D0 0x1001a4d0 }
 * (virtual destructor only).
 *
 * Data flow: the host sends OFFLINE_DECODER_MPEG_SEND (0x0105) for each offline packet
 * buffer it has filled in the DMA arena (FrameBuffer::offlinePacket(boardIndex)). The
 * handler answers at once with a frame free (tsii::sendFrameFree, 0x10029594) and queues the
 * message; the thread takes it off the queue, copies the packet's MPEG bytes into the "ts"
 * FIFO of DM6467 #1 and then dispatches PPC_OFL_DECODER_PKT_FREE (0x2908, routed to the
 * host by main) to hand the buffer back.
 *
 * Object layout (size 0x108, from the constructor 0x1001a8b4 and the users of each field):
 *   +0x00  vptr
 *   +0x04  bool stop_                       run() clears it; only stop() sets it
 *   +0x08  shared_ptr<MsgDispatcher> dispatcher_
 *   +0x10  boost::mutex queueMutex_          (pthread_mutex_t, 24 bytes)
 *   +0x28  boost::condition_variable queueCond_ (pthread_cond_t, 48 bytes)
 *   +0x58  std::queue<shared_ptr<Msg>, std::list<shared_ptr<Msg> > > queue_ (8 bytes)
 *   +0x60  boost::thread thread_            (thread_data_ptr + mutex, 32 bytes)
 *   +0x80  TWCHostDM6467Settings_t decSettings_   decNum = 1
 *   +0x8c  TWCTraceSettings_t traceSettings_      port = 1234
 *   +0x9c  TWCHostDM6467_t dm6467_          ctrl +0xb0, status +0xb4, ts +0xb8, twcdata +0xbc
 *   +0xc0  int startSent_                   StartDecode written to the ctrl FIFO
 *   +0xc4  int setInputSent_                SetInput written to the ctrl FIFO
 *   +0xc8  int stopSent_                    StopDecode written (pollStatus, never called)
 *   +0xcc  int decoderError_                DecodeErr seen on the status FIFO
 *   +0xd0  int audioPid_
 *   +0xd4  int videoPid_
 *   +0xd8  int pcrPid_
 *   +0xdc  int audioOffsetInTics_           SetInput.audioOffsetInTics
 *   +0xe0  int decodeMode_                  SetInput.decodeMode (TWCDecodeMode_t bits)
 *   +0xe4  TWCModuleTrace_t* trace_         trace module "OfflineDecoderMgr"
 *   +0xe8  int pushSleep_                   ms slept before each FIFO copy ("sleep" cmd)
 *   +0xec  int unused_                      INFERRED: set to 0 by the constructor, never read
 *   +0xf0  int copys_                       ("copys" in the dump output)
 *   +0xf8  unsigned long long copyTicksLast_
 *   +0x100 unsigned long long copyTicksTot_
 */
#ifndef TSII_OFFLINEDECODERMGR_H
#define TSII_OFFLINEDECODERMGR_H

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

class OfflineDecoderMgr
{
public:
    /* 0x1001a8b4 (C1, called by main), 0x1001ac14 (C2): identical bodies.
     * audioOffsetInTics: main passes 2800, or 850 with the Nielsen card (written to
     *   SetInput.audioOffsetInTics; the DSP's A/V offset).
     * decodeMode: TWCDecodeMode_t bits for SetInput.decodeMode; main passes 23 (0x17 =
     *   Offline|Aud6Ch|OutHd|InHd) on the HD decoder, 24 (0x18 = Offline|AudTPcm) on the SD
     *   decoder, 9 (0x09 = AudTPcm|InHd, no Offline bit) on the SD decoder in standalone
     *   mode. SetInput.input is 1 exactly when the Offline bit is clear. */
    OfflineDecoderMgr(boost::shared_ptr<MsgDispatcher> dispatcher, int audioPid, int videoPid,
                      int pcrPid, int audioOffsetInTics, int decodeMode);
    virtual ~OfflineDecoderMgr();   /* D0 0x1001a4d0, D1 0x1001a61c, D2 0x1001a768 */

    void join();                    /* 0x1001a490 boost::thread::join */
    void stop();                    /* 0x100190f0 INFERRED name: stop_ = true; never called */

private:
    void run();                                             /* 0x1001b228 thread body */
    int connect();                                          /* 0x10019c44 INFERRED name */
    int startTrace();                                       /* 0x100194b0 INFERRED name */
    void pollStatus();                                      /* 0x10019734 INFERRED name; never called */
    void pushToDecoder(uint8_t* pkt);                       /* 0x10019968 INFERRED name */
    void processDecoderPkt(boost::shared_ptr<Msg> msg);     /* 0x1001b0a0 (name from its trace string) */
    void onMpegSend(boost::shared_ptr<Msg> msg);            /* 0x1001a36c INFERRED name: 0x0105 handler */
    void pushMsg(boost::shared_ptr<Msg> msg);               /* 0x1001a284 INFERRED name */
    boost::shared_ptr<Msg> popMsg();                        /* 0x1001a128 INFERRED name */

    static void sendPktFree(boost::shared_ptr<MsgDispatcher> dispatcher,
                            boost::shared_ptr<Msg> msg);    /* 0x1001af74 INFERRED name */
    static void traceSleep(void* arg, const char* args);   /* 0x10019650 trace cmd "sleep" */
    static void traceDump(void* arg, const char* args);    /* 0x100196bc trace cmd "dump" */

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
    int audioPid_;
    int videoPid_;
    int pcrPid_;
    int audioOffsetInTics_;
    int decodeMode_;
    TWCModuleTrace_t* trace_;
    int pushSleep_;
    int unused_;
    int copys_;
    unsigned long long copyTicksLast_;
    unsigned long long copyTicksTot_;
};

} // namespace tsii

#endif /* TSII_OFFLINEDECODERMGR_H */
