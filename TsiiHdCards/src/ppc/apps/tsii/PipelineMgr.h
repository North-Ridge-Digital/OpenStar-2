/*
 * PipelineMgr.h - tsii::PipelineMgr, the frame pipeline between the host blender and the FPGA.
 *
 * Reconstructed from tsii.x (stripped, gcc 4.2.2 -O0, PPC440 big-endian).
 * Name from RTTI "N4tsii11PipelineMgrE" (typeinfo 0x10043ca0), the assert function string
 * "void tsii::PipelineMgr::sendFpgaFrame()" and the trace strings "PipelineMgr" /
 * "PipelineMgr::processSwitchCmd" (rodata 0x10043728..0x10043cd4).
 *
 * Object size 0xA8 (operator new(0xA8) in main). Vtable 0x10043ca8: virtual destructor only.
 * No thread of its own: every entry point runs on the thread of the MsgChannel that dispatched
 * the message (host /dev/ts2pcie or /dev/ts2fpga).
 *
 * Member names are INFERRED unless an assert/trace string gives them (frameQueue_ is named by
 * the assert "frameQueue_.size() > 0", PipelineMgr.cpp line 675).
 */
#ifndef TSII_PIPELINEMGR_H
#define TSII_PIPELINEMGR_H

#include <stdint.h>
#include <list>
#include <boost/shared_ptr.hpp>

#include "Msg.h"
#include "MsgDispatcher.h"

#include "tsii_types.h"
#include <time.h>
#include "tsii_msg_structures.h"

#include "TWCTrace.h"   /* decoder/ppc TWC trace library linked into tsii.x (0x10032388..) */

namespace tsii {

class PipelineMgr
{
public:
    /* 0x10025434 / 0x10025e90 (C1/C2 clones; order of the labels not determined) */
    PipelineMgr(boost::shared_ptr<MsgDispatcher> dispatcher, uint8_t dfltInputSrc);
    /* 0x10022780 deleting, 0x10022908 / 0x10022a90 complete/base (D0/D1/D2) */
    virtual ~PipelineMgr();

    /* trace console commands (TWCTraceCallback_f), table at 0x10043c28 */
    static void traceDump(void* arg, const char* args);    /* 0x10025104 "dump"  */
    static void tracePix(void* arg, const char* args);     /* 0x1002504c "pix"   */
    static void traceRdPix(void* arg, const char* args);   /* 0x10024fc4 "rdpix" */
    static void traceWrPix(void* arg, const char* args);   /* 0x10024f38 "wrpix" */

private:
    /* message handlers (registered in the constructor) */
    void driverInit(boost::shared_ptr<Msg> msg);              /* 0x100252f4  type 0x0009 */
    void driverShutdown(boost::shared_ptr<Msg> msg);          /* 0x100226c0  type 0x0109 */
    void fpgaVitc(boost::shared_ptr<Msg> msg);                /* 0x10024794  type 0x0707 */
    void frameSend(boost::shared_ptr<Msg> msg);               /* 0x10024cc0  type 0x0502 */
    void frameReq(boost::shared_ptr<Msg> msg);                /* 0x10024744  type 0x3207 */
    void processSwitchCmd(boost::shared_ptr<Msg> msg);        /* 0x10022d88  type 0x0003 */
    void processForceSwitchCmd(boost::shared_ptr<Msg> msg);   /* 0x10022c18  type 0x0103 */

    void serviceFrameQueue();                                 /* 0x100246a4 */
    void sendFpgaFrame();                                     /* 0x10024570 (assert name) */
    void sendFrameToFpga(TsiiFrameMsg* frameMsg);             /* 0x10022ef0 */
    int initTrace();                                          /* 0x10024db0 */

    boost::shared_ptr<MsgDispatcher> dispatcher_;      /* +0x04 */
    std::list<boost::shared_ptr<Msg> > frameQueue_;    /* +0x0c BLENDER_FRAME_SEND msgs waiting for FPGA credits */
    std::list<TsiiSwitcherParams> switchQueue_;        /* +0x14 scheduled SWITCHER_SWITCH commands */
    std::list<TsiiSwitcherParams> restoreQueue_;       /* +0x1c active switches waiting for endTime */
    uint8_t inputSrc_;                                 /* +0x24 current input source sent to the FPGA */
    uint8_t dfltInputSrc_;                             /* +0x25 ctor argument */
    uint8_t flushOfflineDecoder_;                      /* +0x26 countdown, 15 after a FLUSH force-switch */
    boost::shared_ptr<Msg> unused_[8];                 /* +0x28 INFERRED: constructed/destroyed only */
    TWCTraceSettings_t traceSettings_;                 /* +0x68 */
    int pixRow_;                                       /* +0x78 "pix" */
    int pixCol_;                                       /* +0x7c "pix" */
    int rdPixCount_;                                   /* +0x80 "rdpix" n */
    int rdPixFreq_;                                    /* +0x84 "rdpix" freq */
    int wrPixCount_;                                   /* +0x88 "wrpix" n */
    uint32_t wrPixValue_;                              /* +0x8c "wrpix" rgba */
    int rdPixTick_;                                    /* +0x90 */
    int vitcCount_;                                    /* +0x94 "vitcs/frames" */
    int noVizFrameCount_;                              /* +0x98 "noVizFrame" */
    int repeatedFrameCount_;                           /* +0x9c "repeatedFrames" */
    int simulatedVitcCount_;                           /* +0xa0 "simulatedVitcs" */
    TWCModuleTrace_t* trace_;                          /* +0xa4 */
};

/* 0x10025188: never called in tsii.x. Wraps a raw TsiiFpgaFrameMsg (0x68 bytes) in a Msg and
 * dispatches it. INFERRED name and signature (first argument is used as a
 * shared_ptr<MsgDispatcher>, second as the import source). */
void injectFpgaFrame(boost::shared_ptr<MsgDispatcher> dispatcher, void* data);

} // namespace tsii

#endif /* TSII_PIPELINEMGR_H */
