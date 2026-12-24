// MsgChannel.cpp - tsii::MsgChannel (tsii.x translation unit 0x10010280..0x1001911c).
// No file name survives for this unit; named after the class (INFERRED).
#include <unistd.h>
#include <iostream>
#include <string>
#include <boost/bind.hpp>
#include <boost/thread/thread.hpp>
#include <boost/thread/xtime.hpp>
#include "MsgChannel.h"

namespace tsii {

/* 0x10010254 tsii::MsgChannel::stop() */
void MsgChannel::stop()
{
    stop_ = true;
}

/* 0x10010edc, 0x10011000 tsii::MsgChannel::MsgChannel(int, boost::shared_ptr<tsii::MsgDispatcher>) [C2, C1] */
MsgChannel::MsgChannel(int fd, boost::shared_ptr<MsgDispatcher> dispatcher)
    : stop_(false),
      fd_(fd),
      dispatcher_(dispatcher),
      thread_(boost::bind(&MsgChannel::run, this))
{
}

/* 0x10010ca8, 0x10010d64, 0x10010e20 tsii::MsgChannel::~MsgChannel() [D0, D1, D2] */
MsgChannel::~MsgChannel()
{
}

/* 0x10010614 tsii::MsgChannel::ingestMsgs() */
bool MsgChannel::ingestMsgs()
{
    // One read() returns any number of whole messages (ts2_pcie / ts2_fpga hand
    // out complete records); each starts with a TsiiMsgHeader whose size field
    // gives the distance to the next one.
    int bytesRead = ::read(fd_, buf_, BUF_SIZE);
    if (bytesRead == 0)
    {
        std::cout << "ingestMsgs read zero bytes." << std::endl;
        return false;
    }
    if (bytesRead < 0)
        throw "ingestMsgs read failed";

    MsgHdr* hdr = reinterpret_cast<MsgHdr*>(buf_);
    while ((uint8_t*)hdr < buf_ + bytesRead)
    {
        if ((uint8_t*)hdr + hdr->size > buf_ + bytesRead)
        {
            std::cerr << "ingestMsgs msg hdr->size exceeded bytes read" << std::endl;
            return true;
        }
        boost::shared_ptr<Msg> msg = Msg::import(hdr, hdr->size);
        dispatcher_->dispatch(msg);
        hdr = reinterpret_cast<MsgHdr*>((uint8_t*)hdr + hdr->size);
    }
    return true;
}

/* 0x10010868 tsii::MsgChannel::run() */
void MsgChannel::run()
{
    // Give the creator time to register its handlers before the first read
    // (outside the try block: LSDA call-site 0x10010890..0x100108cc has no landing pad).
    boost::xtime xt;
    boost::xtime_get(&xt, boost::TIME_UTC);
    xt.sec += 2;
    boost::thread::sleep(xt);

    stop_ = false;
    try
    {
        std::cout << "MsgChannel(fd = " << fd_ << ") start" << std::endl;
        while (stop_ != true && ingestMsgs() == true)
            ;
    }
    catch (std::string& e)
    {
        std::cout << "error: " << e.c_str() << std::endl;
    }
    catch (std::exception& e)
    {
        std::cout << "error: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cout << "unhandled exception in MsgChannel thread" << std::endl;
    }
    std::cout << "MsgChannel(fd = " << fd_ << ") end" << std::endl;
}

/* 0x10010b4c tsii::MsgChannel::write(boost::shared_ptr<tsii::Msg>) */
void MsgChannel::write(boost::shared_ptr<Msg> msg)
{
    if (::write(fd_, msg->buff(), msg->hdr().size) != msg->hdr().size)
        throw "MsgChannel::write failed";
}

/* 0x10010c64 tsii::MsgChannel::join() */
void MsgChannel::join()
{
    thread_.join();
}

} // namespace tsii
