/*
 * NielsenMgr.h - tsii::NielsenMgr: drives the Nielsen watermark encoder DSPs on the
 * decoder card's Nielsen daughter board through NielsenCommander (/dev/ttyS1) and
 * watches them.
 *
 *  - Host NIELSEN_SET_CMD messages (0x460c, TsiiNielsenCmd) are queued by putMsg and
 *    executed on the run() thread: SET_TIME (arg1 = UTC seconds, arg2 = isDST),
 *    SET_SID (arg1 = sid, arg2 = type, reserved = two check characters), SET_MODE
 *    (arg1), GET_MODE (stores the DSPs' common mode in dspMode_). The DSPs are
 *    initialised lazily (InitDsps) before the first command.
 *  - healthMonitor() thread: every 15 s while FPGA reg 0x18 bit 0 (Nielsen card
 *    present) is set it dispatches a GET_MODE to itself; three consecutive failures
 *    (dspMode_ == -1 or DSPs not initialised) mean "ADSP failure": nielsenAlive = 2,
 *    FPGA reg 0x09 = 0, then bit 4 of reg 0x09 is toggled every 100 ms forever.
 *    TSTORM_DEC_NIEL_HEALTH=0 disables the monitor.
 *
 * Unit 0x1002dfe4..0x10032388 (-O0). RTTI N4tsii10NielsenMgrE, vtable 0x10044ec8
 * (virtual destructor only: D1 0x1002f5bc, D0 0x1002f3b8). Object size 0xC0.
 * Layout from the constructor 0x1002f9c4:
 *   +0 vptr, +4 bool started_, +5 bool stop_, +8 shared_ptr<MsgDispatcher>,
 *   +16 boost::mutex, +40 boost::condition_variable, +88 std::list<shared_ptr<Msg> >,
 *   +96 boost::thread (run), +128 boost::thread (healthMonitor), +160 (8 bytes never
 *   touched), +168 int dspMode_, +172 (byte never touched), +173 bool dspsInited_,
 *   +176 FpgaAccess*, +180 NielsenCommander*, +184 BrdConfigMgr*.
 */
#ifndef TSII_NIELSENMGR_H
#define TSII_NIELSENMGR_H

#include <stdint.h>
#include <list>
#include <boost/shared_ptr.hpp>
#include <boost/thread/thread.hpp>
#include <boost/thread/mutex.hpp>
#include <boost/thread/condition_variable.hpp>
#include "Msg.h"
#include "MsgDispatcher.h"
#include "FpgaAccess.h"
#include "NielsenCommander.h"
#include "BrdConfigMgr.h"

namespace tsii {

class NielsenMgr
{
public:
    NielsenMgr(boost::shared_ptr<MsgDispatcher> dispatcher, const char* defaultSid,
               int defaultMode, BrdConfigMgr* brdConfig);
    virtual ~NielsenMgr();

    /* Waits for the command thread (boost::thread::join on +96 only). */
    void join();

    /* INFERRED: the unreferenced function 0x1002dfe4 that opens this unit sets the byte
     * at +5 (stop_) to true; nothing in tsii.x calls it. */
    void stop();

private:
    void healthMonitor();
    void processNielsenCfgCmd(boost::shared_ptr<Msg> msg);
    boost::shared_ptr<Msg> getMsg();
    void run();
    void putMsg(boost::shared_ptr<Msg> msg);    /* NIELSEN_SET_CMD handler */

    bool started_;                                  /* +4   set last in the constructor */
    bool stop_;                                     /* +5   */
    boost::shared_ptr<MsgDispatcher> dispatcher_;   /* +8   */
    boost::mutex mutex_;                            /* +16  */
    boost::condition_variable cond_;                /* +40  */
    std::list<boost::shared_ptr<Msg> > queue_;      /* +88  */
    boost::thread thread_;                          /* +96  run() */
    boost::thread healthThread_;                    /* +128 healthMonitor() */
    uint32_t unknown160_[2];                        /* +160 INFERRED: never touched */
    int dspMode_;                                   /* +168 last GET_MODE result */
    bool unknown172_;                               /* +172 INFERRED: never touched */
    bool dspsInited_;                               /* +173 */
    FpgaAccess* fpga_;                              /* +176 */
    NielsenCommander* nielsen_;                     /* +180 */
    BrdConfigMgr* brdConfig_;                       /* +184 */
};

} // namespace tsii

#endif /* TSII_NIELSENMGR_H */
