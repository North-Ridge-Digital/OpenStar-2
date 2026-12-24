/*
 * BrdConfigMgr.cpp - tsii::BrdConfigMgr (unit 0x10029758..0x1002dfe4, -O0).
 * See BrdConfigMgr.h for the protocol summary and the object layout.
 *
 * Compiler-generated / library code in this unit that is not reconstructed here:
 *   0x10029784 std::__verify_grouping, 0x10029a58 static init (ios_base::Init + the nine
 *   boost::bind placeholders), 0x10029b70 ctor_009, 0x10029bac __tcf_0,
 *   0x1002c9f8 shared_ptr<Msg>::operator! , 0x1002d774 stat() (glibc inline -> __xstat),
 *   0x1002cb08..0x1002df58 mem_fun/bind1st/boost::function/boost::thread templates.
 */
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <iostream>
#include <boost/bind.hpp>
#include <functional>
#include "BrdConfigMgr.h"
#include "ByteSwap.h"     /* byteSwap32 0x10029718 (FrameFree unit) */
#include "tsii_types.h"
#include "tsii_msg_structures.h"

namespace tsii {

/* 0x10029758 tsii::BrdConfigMgr::stop() */
void BrdConfigMgr::stop()
{
    stop_ = true;
}

/* 0x10029988 tsii::BrdConfigMgr::stopReporting(boost::shared_ptr<tsii::Msg>) */
void BrdConfigMgr::stopReporting(boost::shared_ptr<Msg> msg)
{
    std::cout << "hostReady=false" << std::endl;
    hostReady_ = false;
}

/* 0x100299f0 tsii::BrdConfigMgr::startReporting(boost::shared_ptr<tsii::Msg>) */
void BrdConfigMgr::startReporting(boost::shared_ptr<Msg> msg)
{
    std::cout << "hostReady=true" << std::endl;
    hostReady_ = true;
}

/* 0x10029be8 tsii::BrdConfigMgr::processDspStats(boost::shared_ptr<tsii::Msg>) */
void BrdConfigMgr::processDspStats(boost::shared_ptr<Msg> msg)
{
    if (!msg)
    {
        puts("processDspStats Bad msg pointer");
        return;
    }
    TsiiDspStatsMsg* stats = (TsiiDspStatsMsg*)msg->buff();
    if (stats == 0)
    {
        puts("processDspStats Bad msg->buff pointer");
        return;
    }

    /* The DSPs are little-endian: every field is swapped. */
    uint32_t dspNum = byteSwap32(stats->decNum);
    if (dspNum == 0 || dspNum == 1)
    {
        dspStatsCnt_[dspNum]++;
        dspStats_[dspNum].decNum        = dspNum;
        dspStats_[dspNum].videoFrameCnt = byteSwap32(stats->videoFrameCnt);
        dspStats_[dspNum].audioPid      = byteSwap32(stats->audioPid);
        dspStats_[dspNum].audioPidCnt   = byteSwap32(stats->audioPidCnt);
        dspStats_[dspNum].videoPid      = byteSwap32(stats->videoPid);
        dspStats_[dspNum].videoPidCnt   = byteSwap32(stats->videoPidCnt);
        dspStats_[dspNum].dataPid       = byteSwap32(stats->dataPid);
        dspStats_[dspNum].dataPidCnt    = byteSwap32(stats->dataPidCnt);
    }
    else
    {
        printf("ERROR in processDspStats dspNum=0x%x\n", dspNum);
    }
}

/* 0x1002a040 tsii::BrdConfigMgr::processCfgDone(boost::shared_ptr<tsii::Msg>) */
void BrdConfigMgr::processCfgDone(boost::shared_ptr<Msg> msg)
{
    if (cfgFd_ >= 0)
    {
        close(cfgFd_);
        cfgFd_ = -1;
        if (unlink(cfgPath_) != 0)
            printf("unable to unlink persistent config file [%s]\n", cfgPath_);
        if (rename(tmpCfgPath_, cfgPath_) != 0)
            puts("unable to rename persistent config file");
    }
}

/* 0x1002a118 tsii::BrdConfigMgr::processKVP(boost::shared_ptr<tsii::Msg>) */
void BrdConfigMgr::processKVP(boost::shared_ptr<Msg> msg)
{
    if (!msg)
    {
        puts("processKVP Bad msg pointer");
        return;
    }
    TsiiKeyValueParams* kvp = (TsiiKeyValueParams*)msg->buff();
    if (kvp == 0)
    {
        puts("processKVP Bad msg->buff pointer");
        return;
    }

    /* INFERRED (original): O_RDWR | O_CREAT with no mode argument and no O_TRUNC. */
    if (cfgFd_ < 0)
        cfgFd_ = open(tmpCfgPath_, O_RDWR | O_CREAT);

    if (cfgFd_ < 0)
    {
        std::cout << "Failed to open " << tmpCfgPath_ << std::endl;
    }
    else if (kvp->cmd != CFG_ADD_CMD)
    {
        printf("unsupported KVP command %d\n", kvp->cmd);
    }
    else if (kvp->continuation != CONTINUATION_NONE)
    {
        printf("KVP continuation 0x%x not currently supported\n", kvp->continuation);
    }
    else
    {
        write(cfgFd_, "export ", 7);
        write(cfgFd_, kvp->key, kvp->kLen);
        write(cfgFd_, "='", 2);
        write(cfgFd_, kvp->value, kvp->vLen);
        write(cfgFd_, "'\n", 2);
    }
}

/* 0x1002a340 tsii::BrdConfigMgr::sendBoardStatistics(boost::shared_ptr<tsii::MsgDispatcher>, const void*, unsigned char, const void*, unsigned char) */
void BrdConfigMgr::sendBoardStatistics(boost::shared_ptr<MsgDispatcher> dispatcher,
                                       const void* key, uint8_t kLen,
                                       const void* value, uint8_t vLen)
{
    boost::shared_ptr<Msg> msg = Msg::create(TSII_MSG_TYPE(HEALTH_OPCODE, KVP_CMD),  /* 0x010b */
                                             sizeof(TsiiKeyValueParams));            /* 0x214 */
    TsiiKeyValueParams* kvp = (TsiiKeyValueParams*)msg->buff();
    if (hostReady_ == true)
    {
        kvp->cmd = BOARD_STATISTICS;
        kvp->kLen = kLen;
        kvp->vLen = vLen;
        kvp->continuation = CONTINUATION_NONE;
        memcpy(kvp->key, key, kLen);
        memcpy(kvp->value, value, vLen);
        std::cout << "Sending host BOARD_STATISTICS" << std::endl;
        dispatcher->dispatch(msg);
    }
    else
    {
        std::cout << "s" << std::flush;
    }
}

/* 0x1002a530 tsii::BrdConfigMgr::sendRebootRequest(boost::shared_ptr<tsii::MsgDispatcher>, const void*, unsigned char, const void*, unsigned char) */
bool BrdConfigMgr::sendRebootRequest(boost::shared_ptr<MsgDispatcher> dispatcher,
                                     const void* key, uint8_t kLen,
                                     const void* value, uint8_t vLen)
{
    boost::shared_ptr<Msg> msg = Msg::create(TSII_MSG_TYPE(HEALTH_OPCODE, KVP_CMD),
                                             sizeof(TsiiKeyValueParams));
    TsiiKeyValueParams* kvp = (TsiiKeyValueParams*)msg->buff();
    if (hostReady_ == true)
    {
        kvp->cmd = REBOOT_REQUEST;
        kvp->kLen = kLen;
        kvp->vLen = vLen;
        kvp->continuation = CONTINUATION_NONE;
        memcpy(kvp->key, key, kLen);
        memcpy(kvp->value, value, vLen);
        std::cout << "Sending host REBOOT_REQUEST" << std::flush;
        dispatcher->dispatch(msg);
        return true;
    }
    std::cout << "r" << std::flush;
    return false;
}

/* 0x1002a73c tsii::BrdConfigMgr::sendHealthStat(boost::shared_ptr<tsii::MsgDispatcher>, const void*, unsigned char, const void*, unsigned char, unsigned char) */
void BrdConfigMgr::sendHealthStat(boost::shared_ptr<MsgDispatcher> dispatcher,
                                  const void* key, uint8_t kLen,
                                  const void* value, uint8_t vLen, uint8_t continuation)
{
    boost::shared_ptr<Msg> msg = Msg::create(TSII_MSG_TYPE(HEALTH_OPCODE, KVP_CMD),
                                             sizeof(TsiiKeyValueParams));
    TsiiKeyValueParams* kvp = (TsiiKeyValueParams*)msg->buff();
    if (hostReady_ == true)
    {
        kvp->cmd = HEALTH_STAT;
        kvp->kLen = kLen;
        kvp->vLen = vLen;
        kvp->continuation = continuation;
        memcpy(kvp->key, key, kLen);
        memcpy(kvp->value, value, vLen);
        dispatcher->dispatch(msg);
    }
}

/* 0x1002a8e0 tsii::BrdConfigMgr::sendHealthError(boost::shared_ptr<tsii::MsgDispatcher>, const void*, unsigned char, const void*, unsigned char)
 * INFERRED name; nothing in tsii.x calls it. */
void BrdConfigMgr::sendHealthError(boost::shared_ptr<MsgDispatcher> dispatcher,
                                   const void* key, uint8_t kLen,
                                   const void* value, uint8_t vLen)
{
    boost::shared_ptr<Msg> msg = Msg::create(TSII_MSG_TYPE(HEALTH_OPCODE, KVP_CMD),
                                             sizeof(TsiiKeyValueParams));
    TsiiKeyValueParams* kvp = (TsiiKeyValueParams*)msg->buff();
    if (hostReady_ == true)
    {
        kvp->cmd = HEALTH_ERROR;
        kvp->kLen = kLen;
        kvp->vLen = vLen;
        kvp->continuation = CONTINUATION_NONE;
        memcpy(kvp->key, key, kLen);
        memcpy(kvp->value, value, vLen);
        dispatcher->dispatch(msg);
    }
    else
    {
        std::cout << "e" << std::flush;
    }
}

/* 0x1002aaa8 tsii::BrdConfigMgr::sendStatDone(boost::shared_ptr<tsii::MsgDispatcher>) */
void BrdConfigMgr::sendStatDone(boost::shared_ptr<MsgDispatcher> dispatcher)
{
    boost::shared_ptr<Msg> msg = Msg::create(TSII_MSG_TYPE(HEALTH_OPCODE, HEALTH_STAT_DONE),  /* 0x000b */
                                             sizeof(TsiiMsgHeader));                         /* 0x10 */
    dispatcher->dispatch(msg);
}

/* 0x1002ab84 tsii::BrdConfigMgr::reportHealth()
 * INFERRED name. Never returns while !stop_ (the caller loops on stop_ as well). */
void BrdConfigMgr::reportHealth()
{
    int bootlogCnt = 0;     /* INFERRED: counted, never read */
    int passCnt = 0;

    while (stop_ != true)
    {
        if (hostReady_)
        {
            bool sent = false;
            uint8_t vLen;
            uint8_t kLen;
            char key[256];
            char value[256];

            if (passCnt % 6 == 0)
            {
                memset(key, 0, sizeof(key));
                kLen = sprintf(key, "Brd:%d:PERFORMANCE", boardType_);
                memset(value, 0, sizeof(value));
                vLen = sprintf(value,
                               "<nielsenPresent type=\"SnmpTruthValue\">%u</nielsenPresent>"
                               "<nielsenAlive type=\"SnmpTruthValue\">%u</nielsenAlive>",
                               nielsenPresent, nielsenAlive);
                sendBoardStatistics(dispatcher_, key, kLen, value, vLen);
                sent = true;
            }

            if (dspStatsCnt_[0] != 0)
            {
                if (passCnt % 6 == 0)
                {
                    memset(key, 0, sizeof(key));
                    kLen = sprintf(key, "Brd:%d:STATISTICS", boardType_);
                    memset(value, 0, sizeof(value));
                    vLen = sprintf(value, "<videoPid>%u</videoPid><videoPidCnt>%u</videoPidCnt>",
                                   dspStats_[0].videoPid, dspStats_[0].videoPidCnt);
                    sendBoardStatistics(dispatcher_, key, kLen, value, vLen);
                    sent = true;
                }
            }

            {
                char path[] = "/tmp/bootlog.txt";
                struct stat st;
                if (stat(path, &st) == 0 && st.st_size > 0)
                {
                    int total = 0;
                    int part = 0;
                    int fd = open(path, O_RDWR);
                    if (st.st_size > 255)
                    {
                        /* Long log: one key-only message per part (continuation KEY),
                         * then value chunks of <= 255 bytes (continuation VALUE) until the
                         * part approaches MAX_KVP_MSG_SIZE; the last chunk of a part has
                         * continuation NONE and is followed by a 2 s pause. */
                        while (st.st_size > total)
                        {
                            memset(key, 0, sizeof(key));
                            kLen = sprintf(key, "Brd:%d:BOOTLOG:part %d", boardType_, part);
                            sendHealthStat(dispatcher_, key, kLen, value, 0, CONTINUATION_KEY);
                            int partBytes = kLen + 200;
                            while (partBytes <= MAX_KVP_MSG_SIZE - 1)
                            {
                                if (st.st_size <= total)
                                    break;
                                memset(value, 0, sizeof(value));
                                vLen = read(fd, value, 255);
                                if (vLen == 0)
                                    break;
                                total += vLen;
                                partBytes += vLen;
                                if (partBytes > MAX_KVP_MSG_SIZE - 1 || st.st_size <= total)
                                {
                                    sendHealthStat(dispatcher_, key, 0, value, vLen, CONTINUATION_NONE);
                                    sleep(2);
                                }
                                else
                                {
                                    sendHealthStat(dispatcher_, key, 0, value, vLen, CONTINUATION_VALUE);
                                }
                            }
                            ++part;
                        }
                    }
                    else
                    {
                        memset(key, 0, sizeof(key));
                        kLen = sprintf(key, "Brd:%d:BOOTLOG", boardType_);
                        memset(value, 0, sizeof(value));
                        vLen = read(fd, value, 255);
                        sendHealthStat(dispatcher_, key, kLen, value, vLen, CONTINUATION_NONE);
                    }
                    sent = true;
                    close(fd);
                    unlink(path);
                    ++bootlogCnt;
                }
            }

            {
                char path[] = "/twc/health_status/REBOOT_REQUEST";
                struct stat st;
                if (stat(path, &st) == 0 && st.st_size > 0)
                {
                    memset(key, 0, sizeof(key));
                    memset(value, 0, sizeof(value));
                    kLen = sprintf(key, "Brd:%d:REBOOT_REQUEST", boardType_);
                    int fd = open(path, O_RDWR);
                    vLen = read(fd, value, 255);
                    close(fd);
                    if (vLen != 0)
                    {
                        if (sendRebootRequest(dispatcher_, key, kLen, value, vLen))
                            sent = true;
                    }
                }
            }

            if (sent)
                sendStatDone(dispatcher_);
            ++passCnt;
        }
        sleep(10);
    }
}

/* 0x1002b538 tsii::BrdConfigMgr::run() */
void BrdConfigMgr::run()
{
    int err = 0;
    stop_ = false;
    try
    {
        std::cout << "BrdConfigMgr start" << std::endl;
        if (err == 0)
        {
            while (stop_ != true)
                reportHealth();
        }
        else
        {
            std::cout << "BrdConfigMgr FAILED to connect! error=" << err << std::endl;
        }
    }
    catch (std::string& e)
    {
        std::cout << "BrdConfigMgr error: " << e.c_str() << std::endl;
    }
    catch (std::exception& e)
    {
        std::cout << "BrdConfigMgr error: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cout << "BrdConfigMgr unhandled exception" << std::endl;
    }
    std::cout << "BrdConfigMgr end" << std::endl;
}

/* 0x1002b7b8 tsii::BrdConfigMgr::getMsg() */
boost::shared_ptr<Msg> BrdConfigMgr::getMsg()
{
    boost::unique_lock<boost::mutex> lock(mutex_);
    while (queue_.empty())
        cond_.wait(lock);
    boost::shared_ptr<Msg> msg(queue_.front());
    queue_.pop_front();
    return msg;
}

/* 0x1002b8d4 tsii::BrdConfigMgr::join() */
void BrdConfigMgr::join()
{
    thread_.join();
}

/* 0x1002b914, 0x1002ba60, 0x1002bbac tsii::BrdConfigMgr::~BrdConfigMgr() [D0, D1, D2] */
BrdConfigMgr::~BrdConfigMgr()
{
}

/* 0x1002c378, 0x1002bcf8 tsii::BrdConfigMgr::BrdConfigMgr(boost::shared_ptr<tsii::MsgDispatcher>, int) [C2, C1]
 * (0x1002bcf8 is the one main calls.) */
BrdConfigMgr::BrdConfigMgr(boost::shared_ptr<MsgDispatcher> dispatcher, int boardType)
    : stop_(false),
      dispatcher_(dispatcher),
      mutex_(),
      cond_(),
      queue_(),
      thread_(boost::bind(&BrdConfigMgr::run, this))
{
    boardType_ = boardType;

    dispatcher_->registerHandler(TSII_MSG_TYPE(CONFIG_OPCODE, CFGRPT_START),       /* 0x020a */
                                 std::bind1st(std::mem_fun(&BrdConfigMgr::startReporting), this));
    dispatcher_->registerHandler(TSII_MSG_TYPE(CONFIG_OPCODE, CFGRPT_STOP),        /* 0x030a */
                                 std::bind1st(std::mem_fun(&BrdConfigMgr::stopReporting), this));
    dispatcher_->registerHandler(TSII_MSG_TYPE(CONFIG_OPCODE, KVP_CMD),            /* 0x010a */
                                 std::bind1st(std::mem_fun(&BrdConfigMgr::processKVP), this));
    dispatcher_->registerHandler(TSII_MSG_TYPE(CONFIG_OPCODE, CFG_DONE),           /* 0x040a */
                                 std::bind1st(std::mem_fun(&BrdConfigMgr::processCfgDone), this));
    dispatcher_->registerHandler(TSII_MSG_TYPE(STATS_OPCODE, DSP_STATISTICS),      /* 0x080d */
                                 std::bind1st(std::mem_fun(&BrdConfigMgr::processDspStats), this));

    tmpCfgPath_ = "/mnt/data/tstorm_env.tmp";
    cfgPath_ = "/mnt/data/tstorm_env";
    cfgFd_ = -1;
    hostReady_ = false;
    nielsenPresent = nielsenAlive = 0;
}

} // namespace tsii
