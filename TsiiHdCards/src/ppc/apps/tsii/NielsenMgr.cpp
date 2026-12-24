/*
 * NielsenMgr.cpp - tsii::NielsenMgr (unit 0x1002dfe4..0x10032388, -O0).
 * See NielsenMgr.h for the summary and the object layout.
 *
 * Also emitted in this unit (not reconstructed here):
 *   0x1002e010 std::__verify_grouping, 0x1002e214 static init (ios_base::Init + boost::bind
 *   placeholders), 0x1002e32c ctor_010, 0x1002e368 __tcf_0, 0x10030404..0x10032324
 *   mem_fun/bind1st/boost::function/boost::thread templates.
 *   The NielsenCommander inline members emitted here (0x100302fc, 0x1003131c..0x10031d1c)
 *   are defined, with their addresses, in NielsenCommander.h.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <iostream>
#include <functional>
#include <boost/bind.hpp>
#include "NielsenMgr.h"
#include "tsii_types.h"
#include "tsii_msg_structures.h"

namespace tsii {

/* 0x1002dfe4 tsii::NielsenMgr::stop() */
void NielsenMgr::stop()
{
    stop_ = true;
}

/* 0x1002e3a4 tsii::NielsenMgr::healthMonitor()
 * INFERRED name. Thread body; see NielsenMgr.h. */
void NielsenMgr::healthMonitor()
{
    int failCnt = 0;

    while (started_ != true)
        usleep(50000);

    const char* env = getenv("TSTORM_DEC_NIEL_HEALTH");
    if (env != 0 && strcmp(env, "0") == 0)
        return;

    while (stop_ != true)
    {
        int present = fpga_->read(0x18) & 1;    /* Nielsen daughter card present */
        if (brdConfig_ != 0)
            brdConfig_->nielsenPresent = present ? 1 : 2;

        unsigned int left = 5;
        do
            left = sleep(left);
        while (left > 0);

        if (present)
        {
            boost::shared_ptr<Msg> msg = Msg::create(TSII_MSG_TYPE(NIELSEN_OPCODE, NIELSEN_SET_CMD),  /* 0x460c */
                                                     sizeof(TsiiNielsenCmd));                       /* 0x20 */
            TsiiNielsenCmd* cmd = (TsiiNielsenCmd*)msg->buff();
            cmd->cmd = NIELSEN_GET_MODE;
            cmd->arg1 = 0;
            cmd->arg2 = 0;
            cmd->reserved = 0;
            dispatcher_->dispatch(msg);

            left = 10;
            do
                left = sleep(left);
            while (left > 0);

            if (dspMode_ != -1 && dspsInited_ == true)
                failCnt = 0;
            else if (++failCnt > 2)
                break;

            if (brdConfig_ != 0)
                brdConfig_->nielsenAlive = 1;
        }
    }

    /* Reached on the third consecutive failure -- and also when stop_ is set. */
    std::cout << "NielsenMgr detected ADSP failure!" << std::endl;
    if (brdConfig_ != 0)
        brdConfig_->nielsenAlive = 2;

    fpga_->write(0x09, 0);
    uint16_t reg9 = fpga_->read(0x09);
    while (stop_ != true)
    {
        reg9 ^= 0x10;
        fpga_->write(0x09, reg9);
        usleep(100000);
    }
}

/* 0x1002e874 tsii::NielsenMgr::processNielsenCfgCmd(boost::shared_ptr<tsii::Msg>) */
void NielsenMgr::processNielsenCfgCmd(boost::shared_ptr<Msg> msg)
{
    if (!msg)
    {
        puts("processNielsenCfgCmd Bad msg pointer");
        return;
    }
    TsiiNielsenCmd* cmd = (TsiiNielsenCmd*)msg->buff();
    if (cmd == 0)
    {
        puts("processNielsenCfgCmd Bad msg->buff pointer");
        return;
    }

    if (dspsInited_ != true)
    {
        int rc = nielsen_->InitDsps();
        printf("NielsenMgr: InitDsps returned %d\n", rc);
        dspsInited_ = (rc == 0);
    }
    if (dspsInited_ != true)
        return;

    switch (cmd->cmd)
    {
    case NIELSEN_SET_TIME:
    {
        uint32_t gmt = cmd->arg1;
        bool isDst = cmd->arg2 > 0;
        if (gmt > 0x2F05F07F)
        {
            /* Nielsen time: seconds since 1995-01-01 00:00 US Eastern (788918400 is
             * 1995-01-01 00:00 UTC; -4 h EDT / -5 h EST), bit 31 = DST. */
            uint32_t nt;
            if (isDst)
                nt = (gmt - 788932800) | 0x80000000;
            else
                nt = gmt - 788936400;
            int rc = nielsen_->SetTime(nt);
            printf("NIELSEN_SET_TIME gmt=%X isDST=%d, nt=%X, rc=%d\n", cmd->arg1, cmd->arg2, nt, rc);
        }
        else
        {
            printf("NIELSEN_SET_TIME gmt too small, gmt=%d\n", gmt);
        }
        break;
    }
    case NIELSEN_SET_SID:
    {
        nielsen_->SetSidInfo(cmd->arg2, cmd->arg1, (const char*)&cmd->reserved);
        int rc = nielsen_->SetSid();
        printf("NIELSEN_SET_SID sid=%d, type=%d, chk=%c%c, rc=%d\n", cmd->arg1, cmd->arg2,
               ((uint8_t*)&cmd->reserved)[0], ((uint8_t*)&cmd->reserved)[1], rc);
        break;
    }
    case NIELSEN_SET_MODE:
    {
        int rc = nielsen_->SetMode(cmd->arg1);
        printf("NIELSEN_SET_MODE mode=%d, rc=%d\n", cmd->arg1, rc);
        break;
    }
    case NIELSEN_GET_MODE:
        dspMode_ = nielsen_->GetMode();
        break;
    default:
        printf("unsupported NielsenCmd %d\n", cmd->cmd);
        break;
    }
}

/* 0x1002ee64 tsii::NielsenMgr::getMsg() */
boost::shared_ptr<Msg> NielsenMgr::getMsg()
{
    boost::unique_lock<boost::mutex> lock(mutex_);
    while (queue_.empty())
        cond_.wait(lock);
    boost::shared_ptr<Msg> msg(queue_.front());
    queue_.pop_front();
    return msg;
}

/* 0x1002ef80 tsii::NielsenMgr::run() */
void NielsenMgr::run()
{
    int err = 0;
    while (started_ != true)
        usleep(50000);
    stop_ = false;
    try
    {
        std::cout << "NielsenMgr start" << std::endl;
        if (err == 0)
        {
            while (stop_ != true)
            {
                boost::shared_ptr<Msg> msg = getMsg();
                processNielsenCfgCmd(msg);
            }
        }
        else
        {
            std::cout << "NielsenMgr FAILED to connect! error=" << err << std::endl;
        }
    }
    catch (std::string& e)
    {
        std::cout << "NielsenMgr error: " << e.c_str() << std::endl;
    }
    catch (std::exception& e)
    {
        std::cout << "NielsenMgr error: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cout << "NielsenMgr unhandled exception" << std::endl;
    }
    std::cout << "NielsenMgr end" << std::endl;
}

/* 0x1002f2d0 tsii::NielsenMgr::putMsg(boost::shared_ptr<tsii::Msg>) */
void NielsenMgr::putMsg(boost::shared_ptr<Msg> msg)
{
    boost::lock_guard<boost::mutex> lock(mutex_);
    queue_.push_back(msg);
    cond_.notify_one();
}

/* 0x1002f378 tsii::NielsenMgr::join() */
void NielsenMgr::join()
{
    thread_.join();
}

/* 0x1002f3b8, 0x1002f5bc, 0x1002f7c0 tsii::NielsenMgr::~NielsenMgr() [D0, D1, D2] */
NielsenMgr::~NielsenMgr()
{
    delete nielsen_;
    delete fpga_;
}

/* 0x1002fe60, 0x1002f9c4 tsii::NielsenMgr::NielsenMgr(boost::shared_ptr<tsii::MsgDispatcher>, const char*, int, tsii::BrdConfigMgr*) [C2, C1]
 * (0x1002f9c4 is the one main calls.) */
NielsenMgr::NielsenMgr(boost::shared_ptr<MsgDispatcher> dispatcher, const char* defaultSid,
                       int defaultMode, BrdConfigMgr* brdConfig)
    : started_(false),
      stop_(false),
      dispatcher_(dispatcher),
      mutex_(),
      cond_(),
      queue_(),
      thread_(boost::bind(&NielsenMgr::run, this)),
      healthThread_(boost::bind(&NielsenMgr::healthMonitor, this))
{
    dspMode_ = 0;
    dspsInited_ = false;
    brdConfig_ = brdConfig;

    dispatcher_->registerHandler(TSII_MSG_TYPE(NIELSEN_OPCODE, NIELSEN_SET_CMD),  /* 0x460c */
                                 std::bind1st(std::mem_fun(&NielsenMgr::putMsg), this));

    fpga_ = new FpgaAccess;
    /* INFERRED: the original stores 0 to the first byte of the FpgaAccess (its verbose
     * flag, public in the original header); FpgaAccess.h keeps it private. */
    *reinterpret_cast<bool*>(fpga_) = false;

    nielsen_ = new NielsenCommander(fpga_);
    nielsen_->verbose = false;
    if (nielsen_->Open("/dev/ttyS1") != 0)
        puts("NielsenMgr: Open of serial port failed");
    nielsen_->SetSidInfo(defaultSid);
    nielsen_->SetDefaultMode(defaultMode);

    started_ = true;
}

} // namespace tsii
