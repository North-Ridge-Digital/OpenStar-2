/*
 * BrdConfigMgr.h - tsii::BrdConfigMgr: the board's health / persistent-config agent.
 *
 *  - Persistent config: the host streams KVP messages (CONFIG opcode 10, cmd 1); each
 *    CFG_ADD_CMD pair is appended as a shell line  export KEY='VALUE'  to
 *    /mnt/data/tstorm_env.tmp; CFG_DONE (0x040a) closes the file, unlinks
 *    /mnt/data/tstorm_env and renames the .tmp over it (/twc/run sources it on boot).
 *  - Health reporting (thread run() -> reportHealth()): every 10 s while the host has
 *    sent CFGRPT_START (hostReady_), sends HEALTH KVP messages (0x010b) for
 *    PERFORMANCE / STATISTICS (every 6th pass = 60 s), /tmp/bootlog.txt (BOOTLOG,
 *    split into continuation parts when > 255 bytes) and
 *    /twc/health_status/REBOOT_REQUEST, then HEALTH_STAT_DONE (0x000b).
 *  - DSP statistics (STATS opcode 13, cmd 8 = 0x080d) from the decoder DSPs are cached
 *    per DSP (0 or 1); DSP 0's videoPid/videoPidCnt feed the STATISTICS report.
 *  - NielsenMgr writes nielsenPresent / nielsenAlive (SnmpTruthValue: 1 = true,
 *    2 = false, 0 = never set) which feed the PERFORMANCE report.
 *
 * Unit 0x10029758..0x1002dfe4 (-O0). RTTI N4tsii12BrdConfigMgrE, vtable 0x100446d8
 * (virtual destructor only: D1 0x1002ba60, D0 0x1002b914). Object size 0xF8 (operator
 * new in main). Layout from the constructor 0x1002bcf8:
 *   +0 vptr, +4 nielsenPresent, +8 nielsenAlive, +12 bool stop_,
 *   +16 shared_ptr<MsgDispatcher>, +24 boost::mutex, +48 boost::condition_variable,
 *   +96 std::list<shared_ptr<Msg> >, +104 boost::thread, +136 (8 bytes never touched),
 *   +144 int cfgFd_, +148 bool hostReady_, +152 int boardType_, +156 cfgPath_,
 *   +160 tmpCfgPath_, +164 DspStats[2] (36 bytes each), +236 uint32_t dspStatsCnt_[2].
 * Thread entry: boost::bind(&BrdConfigMgr::run, this); handlers are registered with
 * std::bind1st(std::mem_fun(&BrdConfigMgr::X), this) (RTTI 0x1004485c).
 */
#ifndef TSII_BRDCONFIGMGR_H
#define TSII_BRDCONFIGMGR_H

#include <stdint.h>
#include <list>
#include <boost/shared_ptr.hpp>
#include <boost/thread/thread.hpp>
#include <boost/thread/mutex.hpp>
#include <boost/thread/condition_variable.hpp>
#include "Msg.h"
#include "MsgDispatcher.h"

namespace tsii {

class BrdConfigMgr
{
public:
    BrdConfigMgr(boost::shared_ptr<MsgDispatcher> dispatcher, int boardType);
    virtual ~BrdConfigMgr();

    /* Waits for the health thread (boost::thread::join). */
    void join();

    /* INFERRED: the unreferenced function 0x10029758 that opens this unit sets the byte
     * at +12 (stop_) to true; nothing in tsii.x calls it. */
    void stop();

    /* Written by NielsenMgr's health thread (SnmpTruthValue 1 = true, 2 = false). */
    uint32_t nielsenPresent;    /* +4  */
    uint32_t nielsenAlive;      /* +8  */

private:
    /* One cached DSP_STATISTICS report. INFERRED: 36-byte stride; the first word is
     * never written or read (the eight words after it mirror TsiiDspStatsMsg). */
    struct DspStats
    {
        uint32_t reserved;
        uint32_t decNum;
        uint32_t videoFrameCnt;
        uint32_t audioPid;
        uint32_t audioPidCnt;
        uint32_t videoPid;
        uint32_t videoPidCnt;
        uint32_t dataPid;
        uint32_t dataPidCnt;
    };

    /* Message handlers (all void(shared_ptr<Msg>) for mem_fun/bind1st). */
    void startReporting(boost::shared_ptr<Msg> msg);    /* CFGRPT_START  0x020a */
    void stopReporting(boost::shared_ptr<Msg> msg);     /* CFGRPT_STOP   0x030a */
    void processDspStats(boost::shared_ptr<Msg> msg);   /* DSP_STATISTICS 0x080d */
    void processCfgDone(boost::shared_ptr<Msg> msg);    /* CFG_DONE      0x040a */
    void processKVP(boost::shared_ptr<Msg> msg);        /* KVP_CMD       0x010a */

    /* Senders of HEALTH (opcode 11) messages to the host. */
    void sendBoardStatistics(boost::shared_ptr<MsgDispatcher> dispatcher,
                             const void* key, uint8_t kLen, const void* value, uint8_t vLen);
    bool sendRebootRequest(boost::shared_ptr<MsgDispatcher> dispatcher,
                           const void* key, uint8_t kLen, const void* value, uint8_t vLen);
    void sendHealthStat(boost::shared_ptr<MsgDispatcher> dispatcher,
                        const void* key, uint8_t kLen, const void* value, uint8_t vLen,
                        uint8_t continuation);
    void sendHealthError(boost::shared_ptr<MsgDispatcher> dispatcher,
                         const void* key, uint8_t kLen, const void* value, uint8_t vLen);
    void sendStatDone(boost::shared_ptr<MsgDispatcher> dispatcher);

    void reportHealth();
    void run();

    /* INFERRED: queue reader left over from the common manager pattern (NielsenMgr has
     * the same function plus a writer); BrdConfigMgr never queues anything and nothing
     * calls it. */
    boost::shared_ptr<Msg> getMsg();

    bool stop_;                                     /* +12  */
    boost::shared_ptr<MsgDispatcher> dispatcher_;   /* +16  */
    boost::mutex mutex_;                            /* +24  */
    boost::condition_variable cond_;                /* +48  */
    std::list<boost::shared_ptr<Msg> > queue_;      /* +96  */
    boost::thread thread_;                          /* +104 */
    uint32_t unknown136_[2];                        /* +136 INFERRED: never touched */
    int cfgFd_;                                     /* +144 */
    bool hostReady_;                                /* +148 */
    int boardType_;                                 /* +152 */
    const char* cfgPath_;                           /* +156 */
    const char* tmpCfgPath_;                        /* +160 */
    DspStats dspStats_[2];                          /* +164 */
    uint32_t dspStatsCnt_[2];                       /* +236 */
};

} // namespace tsii

#endif /* TSII_BRDCONFIGMGR_H */
