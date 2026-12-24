/*
 * PipelineMgr.cpp - tsii::PipelineMgr: host frames -> FPGA, FPGA VITC -> host, input switcher.
 *
 * Reconstructed from tsii.x (stripped, gcc 4.2.2 -O0, PPC440 big-endian). Translation unit
 * 0x10022160..0x10028124 (its __verify_grouping copy is 0x10022344, static init 0x10022584 /
 * _GLOBAL__I 0x10022684, __tcf_0 0x10022744; template instantiations 0x100268ec..0x10028124).
 * Strings: rodata 0x10043728..0x10043cd4. Every function cites its address.
 *
 * Message flow (types are (command << 8) | opcode, see Msg.h):
 *   host  BLENDER_FRAME_SEND 0x0502 -> frameSend(): queue the msg, answer BLENDER_FRAME_FREE
 *                                      0x0402 at once (FrameFree.cpp), service the queue
 *   fpga  FPGA_FRAME_REQ     0x3207 -> frameReq(): one more frame credit, service the queue
 *   queue service: while credits and queued frames: build FPGA_FRAME_SEND 0x3307 (0x68 bytes)
 *                  from the TsiiFrameHeader in the DMA frame slot and dispatch it (main routes
 *                  0x3307 to /dev/ts2fpga)
 *   fpga  0x0707 (VITC)              -> fpgaVitc(): update and dispatch the static BLENDER_VITC
 *                                      0x0702 message (main routes it to the host)
 *   host  SWITCHER_SWITCH 0x0003 / FORCE_SWITCH 0x0103, DRIVER_INIT 0x0009 / SHUTDOWN 0x0109
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>
#include <algorithm>
#include <functional>
#include <iostream>

#include <boost/function.hpp>
#include <boost/shared_ptr.hpp>

#include "PipelineMgr.h"
#include "FrameBuffer.h"
#include "FrameFree.h"

using namespace std;

namespace tsii {

/* 0x10022160: 32-bit byte swap of the little-endian fields the x86 host wrote into the frame
 * header. Emitted in this unit (different code shape from the one in FrameFree.cpp,
 * 0x100296c0), so it is a local inline here. INFERRED name. */
static inline uint32_t swapLong(uint32_t v)
{
    uint32_t r = 0;
    r |= (v & 0x000000ff) << 24;
    r |= (v & 0x0000ff00) << 8;
    r |= (v & 0x00ff0000) >> 8;
    r |= (v & 0xff000000) >> 24;
    return r;
}

/* 0x100221f0: advance a VITC by one frame (30 fps, wraps at 24h). On every minute whose
 * number is a multiple of 10 the frame count restarts at 2 (as in the binary; the
 * drop-frame rule is the opposite, frames 0/1 are skipped on the *other* minutes).
 * INFERRED name. */
static inline void incrementVitc(TSII_VITC* vitc)
{
    if (++vitc->frame > 29)
    {
        vitc->frame = 0;
        if (++vitc->second > 59)
        {
            vitc->second = 0;
            if (++vitc->minute % 10 == 0)
                vitc->frame = 2;
            if (vitc->minute > 59)
            {
                vitc->minute = 0;
                if (++vitc->hour > 23)
                    vitc->hour = 0;
            }
        }
    }
}

/* A TSII_VITC read as one big-endian word: hour<<24 | minute<<16 | second<<8 | frame.
 * The binary assembles it byte by byte (packed access) at 0x10024124 / 0x100241c0 /
 * 0x10024344. INFERRED: macro (the card's header probably had a union here). */
#define VITC_TIME(v) (((uint32_t)(v).hour << 24) | ((uint32_t)(v).minute << 16) | \
                      ((uint32_t)(v).second << 8) | (uint32_t)(v).frame)

/* 0x0C000000 = 12 hours in VITC_TIME units: a restore time this far "behind" is taken as
 * already passed across midnight. */
#define HALF_DAY 0x0C000000u

/* msg_cast<T> (0x10027630, 0x1002767c, 0x100276c8, 0x10027714; 0x1001cee8 shared): Msg.h */

/* ---- file statics (bss/data 0x1008de10..0x1008de44) ---- */

/* 0x1008de14: the one BLENDER_VITC message, re-dispatched for every FPGA VITC
 * (Msg::create(0x0702, 0x18) in the static init 0x10022584, destroyed by 0x10022548). */
static boost::shared_ptr<Msg> vitcMsg =
    Msg::create(TSII_MSG_TYPE(BLENDER_OPCODE, BLENDER_VITC_CMD), sizeof(TsiiVitcMsg));
/* 0x1008de1c */
static TsiiVitcMsg* vitcBody = reinterpret_cast<TsiiVitcMsg*>(vitcMsg->buff());
/* 0x1008de20: FPGA_FRAME_REQ credits not yet used (type matches std::min<unsigned> 0x1000a8a4) */
static unsigned int frameCredits;
/* 0x1008de24: set by DRIVER_INIT, cleared by DRIVER_SHUTDOWN; VITCs are only forwarded
 * while it is set */
static bool driverInitialized;
/* 0x1008de35..0x1008de38: last VITC received from the FPGA */
static TSII_VITC lastVitc;
/* 0x1008de3d: the last FPGA VITC was a new one (not a repeat that we had to advance) */
static bool vitcFromFpga;
/* 0x1008de40: "(Simulated VITC - check TS in)" has been printed */
static int simulatedVitcReported;
/* 0x1008de44: simulated VITCs since the last report */
static int simulatedVitcTicks;

/* 0x10025264: VITC from a UTC time_t (frame 0). INFERRED name. */
static void timeToVitc(TSII_VITC* vitc, time_t t)
{
    struct tm* tm = gmtime(&t);
    vitc->hour = tm->tm_hour;
    vitc->minute = tm->tm_min;
    vitc->second = tm->tm_sec;
    vitc->frame = 0;
}

/* 0x10025434 / 0x10025e90 */
PipelineMgr::PipelineMgr(boost::shared_ptr<MsgDispatcher> dispatcher, uint8_t dfltInputSrc)
    : dispatcher_(dispatcher),
      dfltInputSrc_(dfltInputSrc),
      flushOfflineDecoder_(0),
      pixRow_(0), pixCol_(0),
      rdPixCount_(0), rdPixFreq_(0),
      wrPixCount_(0), wrPixValue_(0),
      rdPixTick_(0),
      vitcCount_(0), noVizFrameCount_(0), repeatedFrameCount_(0), simulatedVitcCount_(0)
{
    inputSrc_ = dfltInputSrc_;

    /* Seed the outgoing VITC from the PPC clock and send it once. */
    timeToVitc(&vitcBody->vitc, time(NULL));
    dispatcher_->dispatch(vitcMsg);

    dispatcher->registerHandler(TSII_MSG_TYPE(DISPATCHER_OPCODE, DISPATCHER_DRIVER_INIT_CMD),     /* 0x0009 */
                                std::bind1st(std::mem_fun(&PipelineMgr::driverInit), this));
    dispatcher->registerHandler(TSII_MSG_TYPE(DISPATCHER_OPCODE, DISPATCHER_DRIVER_SHUTDOWN_CMD), /* 0x0109 */
                                std::bind1st(std::mem_fun(&PipelineMgr::driverShutdown), this));
    /* INFERRED constant names: FPGA opcode with command 7 (the VITC command number) */
    dispatcher->registerHandler(TSII_MSG_TYPE(FPGA_OPCODE, BLENDER_VITC_CMD),                     /* 0x0707 */
                                std::bind1st(std::mem_fun(&PipelineMgr::fpgaVitc), this));
    dispatcher->registerHandler(TSII_MSG_TYPE(BLENDER_OPCODE, BLENDER_FRAME_SEND_CMD),            /* 0x0502 */
                                std::bind1st(std::mem_fun(&PipelineMgr::frameSend), this));
    dispatcher->registerHandler(TSII_MSG_TYPE(FPGA_OPCODE, FPGA_FRAME_REQ_CMD),                   /* 0x3207 */
                                std::bind1st(std::mem_fun(&PipelineMgr::frameReq), this));
    dispatcher->registerHandler(TSII_MSG_TYPE(SWITCHER_OPCODE, SWITCHER_SWITCH_CMD),              /* 0x0003 */
                                std::bind1st(std::mem_fun(&PipelineMgr::processSwitchCmd), this));
    dispatcher->registerHandler(TSII_MSG_TYPE(SWITCHER_OPCODE, SWITCHER_FORCE_SWITCH_CMD),        /* 0x0103 */
                                std::bind1st(std::mem_fun(&PipelineMgr::processForceSwitchCmd), this));

    /* Tell the FPGA the default input source. */
    boost::shared_ptr<Msg> dflts = Msg::create(TSII_MSG_TYPE(FPGA_OPCODE, FPGA_SET_DFLTS_CMD),    /* 0x3407 */
                                               sizeof(TsiiFpgaDfltsMsg));                         /* 0x19 */
    TsiiFpgaDfltsMsg* d = msg_cast<TsiiFpgaDfltsMsg>(dflts);
    d->source.inputSrc = dfltInputSrc_;
    dispatcher_->dispatch(dflts);

    initTrace();
}

/* 0x10022780 (deleting) / 0x10022908 / 0x10022a90: members only */
PipelineMgr::~PipelineMgr()
{
}

/* 0x100226c0 */
void PipelineMgr::driverShutdown(boost::shared_ptr<Msg> msg)
{
    TsiiDriverShutdownMsg* m = reinterpret_cast<TsiiDriverShutdownMsg*>(msg->buff());
    (void)m;
    cout << "driver shutdown" << endl;
    driverInitialized = false;
}

/* 0x10022c18: SWITCHER_FORCE_SWITCH - switch now, no schedule */
void PipelineMgr::processForceSwitchCmd(boost::shared_ptr<Msg> msg)
{
    TsiiForceSwitcherParams* p = msg_cast<TsiiForceSwitcherParams>(msg);

    if (p->source.inputSrc == TSII_DEFAULT_CONFIG_INPUT_SOURCE || p->source.inputSrc == TSII_NULL_INPUT_SOURCE)
    {
        inputSrc_ = dfltInputSrc_;
        if (trace_->mask & TWCTraceStd_Warn)
            printf("Requesting forced switch to DEFAULT input source %d\n", inputSrc_);
    }
    else if (p->source.inputSrc == TSII_OFFLINE_DECODER_FLUSH_SOURCE)
    {
        /* not a source: raise the FPGA's flushOfflineDecoder flag for the next 15 frames */
        flushOfflineDecoder_ = 15;
    }
    else
    {
        inputSrc_ = p->source.inputSrc;
        if (trace_->mask & TWCTraceStd_Warn)
            printf("Requesting forced switch to input source %d\n", inputSrc_);
    }
}

/* 0x10022d88: SWITCHER_SWITCH - queue {startTime, endTime, source} */
void PipelineMgr::processSwitchCmd(boost::shared_ptr<Msg> msg)
{
    if (trace_->mask & TWCTraceStd_Warn)
        cout << "PipelineMgr::processSwitchCmd" << endl;

    TsiiSwitcherParams* p = msg_cast<TsiiSwitcherParams>(msg);
    if (trace_->mask & TWCTraceStd_Warn)
        printf("schedule switch to %d at %d:%d:%d.%d\n", p->source.inputSrc,
               p->startTime.hour, p->startTime.minute, p->startTime.second, p->startTime.frame);
    switchQueue_.push_back(*p);
}

/* 0x10022ef0: build and dispatch FPGA_FRAME_SEND for one host frame. INFERRED name. */
void PipelineMgr::sendFrameToFpga(TsiiFrameMsg* frameMsg)
{
    boost::shared_ptr<Msg> msg = Msg::create(TSII_MSG_TYPE(FPGA_OPCODE, FPGA_FRAME_SEND_CMD),   /* 0x3307 */
                                             sizeof(TsiiFpgaFrameMsg));                         /* 0x68 */
    TsiiFpgaFrameMsg* fpga = msg_cast<TsiiFpgaFrameMsg>(msg);
    TsiiFrameHeader* hdr = reinterpret_cast<TsiiFrameHeader*>(FrameBuffer::frame(frameMsg->boardIndex));

    /* "rdpix n freq": every freq+1 frames print n pixels at (pixRow_, pixCol_) */
    if (rdPixCount_ != 0 && rdPixFreq_ > 0 && ++rdPixTick_ > rdPixFreq_)
    {
        rdPixTick_ = 0;
        int col = pixCol_;
        int row = pixRow_;
        uint8_t* pix = reinterpret_cast<uint8_t*>(hdr);
        pix += sizeof(TsiiFrameHeader);                  /* video[] at +512 */
        pix += row * VIDEO_FRAME_W * VIDEO_FRAME_D;
        pix += col * VIDEO_FRAME_D;
        for (int i = 0; i < rdPixCount_; ++i)
        {
            printf("%02X%02X%02X%02X ", pix[0], pix[1], pix[2], pix[3]);
            pix += 4;
        }
        putchar('\n');
    }
    /* "wrpix rgba n": overwrite n pixels at (pixRow_, pixCol_) in every frame */
    if (wrPixCount_ != 0)
    {
        int col = pixCol_;
        int row = pixRow_;
        uint8_t* p = reinterpret_cast<uint8_t*>(hdr);
        p += sizeof(TsiiFrameHeader);
        p += row * VIDEO_FRAME_W * VIDEO_FRAME_D;
        p += col * VIDEO_FRAME_D;
        uint32_t* pix = reinterpret_cast<uint32_t*>(p);
        for (int j = 0; j < wrPixCount_; ++j)
            *pix++ = wrPixValue_;
    }

    fpga->ppcIndex = frameMsg->boardIndex;   /* validPpcIndex (+16) is left 0 */

    fpga->regs.validResizer = 1;
    fpga->regs.resizerWidth = swapLong(hdr->user.bkgWidth);
    fpga->regs.resizerHeight = swapLong(hdr->user.bkgHeight);

    fpga->regs.validAudio = 1;
    fpga->regs.audioOffset = swapLong(hdr->audioOffset);
    fpga->regs.dataOffset = swapLong(hdr->dataOffset);
    fpga->regs.audSize = swapLong(hdr->user.audioSize);
    fpga->regs.datSize = swapLong(hdr->user.dataSize);
    fpga->regs.audioBlendChan[0] = swapLong(hdr->user.audioBlendChan0);
    fpga->regs.audioBlendChan[1] = swapLong(hdr->user.audioBlendChan1);
    fpga->regs.audioBlendChan[2] = swapLong(hdr->user.audioBlendChan2);
    fpga->regs.audioBlendChan[3] = swapLong(hdr->user.audioBlendChan3);
    fpga->regs.audioBlendChan[4] = swapLong(hdr->user.audioBlendChan4);
    fpga->regs.audioBlendChan[5] = swapLong(hdr->user.audioBlendChan5);

    fpga->regs.validBlender = 1;
    fpga->regs.vidSize = swapLong(hdr->user.videoSize);
    fpga->regs.videoOffset = swapLong(hdr->videoOffset);
    fpga->regs.bkgHorizOffset = swapLong(hdr->user.bkgHorizOffset);
    fpga->regs.bkgVertOffset = swapLong(hdr->user.bkgVertOffset);
    fpga->regs.blenderWidth = swapLong(hdr->user.bkgWidth);
    fpga->regs.blenderHeight = swapLong(hdr->user.bkgHeight);
    /* validData (+24) is left 0 */

    fpga->regs.renderedVitc = hdr->user.vitc;

    if (hdr->user.vitc.hour <= 23 && hdr->user.vitc.minute <= 59 &&
        hdr->user.vitc.second <= 59 && hdr->user.vitc.frame <= 29)
    {
        uint32_t now = VITC_TIME(hdr->user.vitc);
        TsiiSwitcherParams p;

        /* an active switch whose endTime has come: go back to the saved source */
        if (!restoreQueue_.empty())
        {
            p = restoreQueue_.front();
            uint32_t endTime = VITC_TIME(p.endTime);
            if (endTime == now ||
                (endTime < now && endTime + HALF_DAY > now) ||
                (now < endTime && now + HALF_DAY < endTime))
            {
                inputSrc_ = p.source.inputSrc;
                if (trace_->mask & TWCTraceStd_Warn)
                    printf("Switching BACK to input source %d for time 0x%08x now= 0x%x\n",
                           inputSrc_, endTime, now);
                restoreQueue_.pop_front();
            }
            else if (hdr->user.vitc.frame == 0 && (trace_->mask & TWCTraceStd_Warn))
            {
                printf("Waiting for restore time 0x%08x now= 0x%x\n", endTime, now);
            }
        }

        /* a scheduled switch whose startTime has come: switch, remember the old source */
        if (!switchQueue_.empty())
        {
            p = switchQueue_.front();
            uint32_t startTime = VITC_TIME(p.startTime);
            if (startTime > now)
            {
                if (hdr->user.vitc.frame == 0 && (trace_->mask & TWCTraceStd_Warn))
                    printf("Waiting for switcher time 0x%08x now= 0x%x\n", startTime, now);
            }
            else
            {
                uint8_t newSrc = p.source.inputSrc;
                p.source.inputSrc = inputSrc_;
                restoreQueue_.push_back(p);
                inputSrc_ = newSrc;
                if (trace_->mask & TWCTraceStd_Warn)
                    printf("Switching to input source %d for time 0x%08x now= 0x%x\n",
                           inputSrc_, startTime, now);
                switchQueue_.pop_front();
            }
        }

        fpga->regs.validSwitcher = 1;
        fpga->regs.inputSrc = inputSrc_;
    }
    else
    {
        printf("NOT resetting vitc %d:%d:%d.%d to 0:0:0.0\n",
               hdr->user.vitc.hour, hdr->user.vitc.minute, hdr->user.vitc.second, hdr->user.vitc.frame);
    }

    fpga->regs.flushOfflineDecoder = flushOfflineDecoder_;
    if (flushOfflineDecoder_ != 0)
        --flushOfflineDecoder_;

    dispatcher_->dispatch(msg);
}

/* 0x10024570 */
void PipelineMgr::sendFpgaFrame()
{
#line 675
    assert(frameQueue_.size() > 0);
    boost::shared_ptr<Msg> msg = frameQueue_.front();
    frameQueue_.pop_front();
    sendFrameToFpga(msg_cast<TsiiFrameMsg>(msg));
}

/* 0x100246a4: send as many queued frames as the FPGA has asked for. INFERRED name. */
void PipelineMgr::serviceFrameQueue()
{
    for (unsigned int n = std::min(frameCredits, frameQueue_.size()); n != 0; --n)
    {
        sendFpgaFrame();
        --frameCredits;
    }
}

/* 0x10024744: FPGA_FRAME_REQ (0x3207) - one frame credit */
void PipelineMgr::frameReq(boost::shared_ptr<Msg> msg)
{
    ++frameCredits;
    serviceFrameQueue();
}

/* 0x10024794: VITC from the FPGA (0x0707, TsiiVitcMsg layout) -> BLENDER_VITC (0x0702) to host */
void PipelineMgr::fpgaVitc(boost::shared_ptr<Msg> msg)
{
    if (driverInitialized == true)
    {
        TsiiVitcMsg* v = reinterpret_cast<TsiiVitcMsg*>(msg->buff());

        if (lastVitc.hour == v->vitc.hour && lastVitc.minute == v->vitc.minute &&
            lastVitc.second == v->vitc.second && lastVitc.frame == v->vitc.frame)
        {
            /* the FPGA repeated its VITC: advance ours by one frame */
            if (trace_->mask & TWCTraceStd_Warn)
                cout << "v" << flush;
            vitcFromFpga = false;
            incrementVitc(&vitcBody->vitc);
        }
        else
        {
            vitcBody->vitc.hour = lastVitc.hour = v->vitc.hour;
            vitcBody->vitc.minute = lastVitc.minute = v->vitc.minute;
            vitcBody->vitc.second = lastVitc.second = v->vitc.second;
            vitcBody->vitc.frame = lastVitc.frame = v->vitc.frame;
            if (lastVitc.second == 0 && lastVitc.frame <= 2 && (trace_->mask & TWCTraceStd_Warn))
                printf("V%d:%d:%d.%d\n", lastVitc.hour, lastVitc.minute, lastVitc.second, lastVitc.frame);
            vitcFromFpga = true;
        }

        ++vitcCount_;
        if (v->simulated != 0)
        {
            ++simulatedVitcCount_;
            if (++simulatedVitcTicks > 150)
            {
                if (trace_->mask & TWCTraceStd_Error)
                {
                    cout << "(Simulated VITC - check TS in)" << flush;
                    simulatedVitcReported = 1;
                }
                simulatedVitcTicks = 0;
            }
        }
        else
        {
            if (simulatedVitcReported != 0 && (trace_->mask & TWCTraceStd_Error))
                cout << "(Normal VITC - TS in is prob. OK)" << flush;
            simulatedVitcReported = 0;
        }

        switch (v->vizFrame)
        {
        case 1:                 /* normal */
            break;
        case 2:                 /* repeated */
            ++repeatedFrameCount_;
            if (trace_->mask & TWCTraceStd_Warn)
                cout << "r" << flush;
            break;
        case 0:                 /* none */
            ++noVizFrameCount_;
            break;
        }

        dispatcher_->dispatch(vitcMsg);
    }
}

/* 0x10024cc0: BLENDER_FRAME_SEND (0x0502) from the host */
void PipelineMgr::frameSend(boost::shared_ptr<Msg> msg)
{
    frameQueue_.push_back(msg);
    sendFrameFree(dispatcher_, msg);
    serviceFrameQueue();
}

/* 0x10024db0 */
int PipelineMgr::initTrace()
{
    TWCTrace_t* t = TWCTraceCreate(NULL);
    if (t != NULL)
    {
        TWCTraceSetDefaults(&traceSettings_);
        traceSettings_.port = 1234;
        if (abs(TWCTraceStart(t, &traceSettings_)) > 0)
        {
            cout << "Could not start trace" << endl;
            return -1;
        }
    }

    TWCTraceCallback_t callbacks[] = {          /* copied from 0x10043c28 */
        { traceDump,  "dump",  "dump [level]       - Dumps information" },
        { tracePix,   "pix",   "pix [r] [c]        - Set pixel coord" },
        { traceRdPix, "rdpix", "rdpix [n] [freq]   - Read pixels" },
        { traceWrPix, "wrpix", "wrpix [rgba] [n]   - Write pixels" },
    };
    TWCModuleInterface_t iface = { this, "PipelineMgr", NULL, callbacks,
                                   sizeof(callbacks) / sizeof(callbacks[0]) };
    trace_ = TWCTraceAttachModule(&iface);
    if (trace_ != NULL)
        trace_->mask = TWCTraceStd_Error | TWCTraceStd_Warn;
    else
        cout << "Error creating trace" << endl;
    /* the original falls off the end here (no return value) */
    return 0;
}

/* 0x10024f38: "wrpix [rgba] [n]" */
void PipelineMgr::traceWrPix(void* arg, const char* args)
{
    PipelineMgr* self = static_cast<PipelineMgr*>(arg);
    unsigned int rgba = 0xE0E0E0E0;
    int n = 16;
    if (args != NULL)
    {
        sscanf(args, "%X %d", &rgba, &n);
        self->wrPixValue_ = rgba;
        self->wrPixCount_ = n;
    }
}

/* 0x10024fc4: "rdpix [n] [freq]" */
void PipelineMgr::traceRdPix(void* arg, const char* args)
{
    PipelineMgr* self = static_cast<PipelineMgr*>(arg);
    int n = 4;
    int freq = 90;
    if (args != NULL)
    {
        sscanf(args, "%d %d", &n, &freq);
        self->rdPixCount_ = n;
        self->rdPixFreq_ = freq;
    }
}

/* 0x1002504c: "pix [r] [c]" */
void PipelineMgr::tracePix(void* arg, const char* args)
{
    PipelineMgr* self = static_cast<PipelineMgr*>(arg);
    int row = 540;
    int col = 960;
    if (args != NULL)
    {
        sscanf(args, "%d %d", &row, &col);
        self->pixRow_ = row;
        self->pixCol_ = col;
    }
    TWCTracePrintf(self->trace_, "row=%d, col=%d\n", self->pixRow_, self->pixCol_);
}

/* 0x10025104: "dump" */
void PipelineMgr::traceDump(void* arg, const char* args)
{
    PipelineMgr* self = static_cast<PipelineMgr*>(arg);
    TWCTracePrintf(self->trace_,
                   "\nvitcs/frames:     %d\nnoVizFrame:       %d\nrepeatedFrames:   %d\nsimulatedVitcs:   %d\n",
                   self->vitcCount_, self->noVizFrameCount_, self->repeatedFrameCount_,
                   self->simulatedVitcCount_);
}

/* 0x10025188 (unreferenced) */
void injectFpgaFrame(boost::shared_ptr<MsgDispatcher> dispatcher, void* data)
{
    boost::shared_ptr<Msg> msg = Msg::import(data, sizeof(TsiiFpgaFrameMsg));
    dispatcher->dispatch(msg);
}

/* 0x100252f4: DRIVER_INIT (0x0009) from the host */
void PipelineMgr::driverInit(boost::shared_ptr<Msg> msg)
{
    TsiiDriverInitMsg* m = reinterpret_cast<TsiiDriverInitMsg*>(msg->buff());
    cout << "driver init: sys-time = " << m->currentTime << endl;
    driverInitialized = true;
    /* without a live FPGA VITC, restart our VITC from the host's clock */
    if (vitcFromFpga != true)
        timeToVitc(&vitcBody->vitc, m->currentTime);
}

} // namespace tsii
