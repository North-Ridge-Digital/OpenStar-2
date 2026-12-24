/*
 * MsgChannel.h - tsii::MsgChannel: one reader thread per character device. It read()s
 * batches of framed messages from the device (/dev/ts2pcie: host MSGQ traffic,
 * /dev/ts2fpga: FPGA module messages), splits them into Msg objects and hands each to
 * the MsgDispatcher; write() sends one Msg back to the same device.
 *
 * RTTI: N4tsii10MsgChannelE (typeinfo 0x10041cf0, vtable 0x10041cf8: virtual destructor
 * only). Layout from the constructor (0x10010edc) and run (0x10010868):
 *   +0 vptr, +4 bool stop_, +8 int fd_, +12 uint8_t buf_[0x20000],
 *   +0x2000c shared_ptr<MsgDispatcher>, +0x20014 boost::thread.
 * Thread entry: boost::bind(&MsgChannel::run, this) (RTTI of the thread_data at
 * 0x100423a8: bind_t<void, mf0<void, tsii::MsgChannel>, list1<value<MsgChannel*>>>).
 */
#ifndef TSII_MSGCHANNEL_H
#define TSII_MSGCHANNEL_H

#include <stdint.h>
#include <boost/shared_ptr.hpp>
#include <boost/thread/thread.hpp>
#include "Msg.h"
#include "MsgDispatcher.h"

namespace tsii {

class MsgChannel
{
public:
    MsgChannel(int fd, boost::shared_ptr<MsgDispatcher> dispatcher);
    virtual ~MsgChannel();

    /* Sends one message (bound as a MsgDispatcher handler with
     * std::bind1st(std::mem_fun(&MsgChannel::write), channel), RTTI 0x100411e0). */
    void write(boost::shared_ptr<Msg> msg);

    /* INFERRED name: waits for the reader thread (boost::thread::join). */
    void join();

    /* INFERRED: the unreferenced function 0x10010254 that opens this unit sets the byte
     * at +4 (stop_) to true; nothing in tsii.x calls it. */
    void stop();

private:
    void run();             /* thread body */
    bool ingestMsgs();      /* name from its messages ("ingestMsgs read failed" ...) */

    enum { BUF_SIZE = 0x20000 };   /* read() size, 0x10010614 */

    bool stop_;                                     /* +4  set by stop(), which nothing calls */
    int fd_;                                        /* +8  */
    uint8_t buf_[BUF_SIZE];                         /* +12 */
    boost::shared_ptr<MsgDispatcher> dispatcher_;   /* +0x2000c */
    boost::thread thread_;                          /* +0x20014 */
};

} // namespace tsii

#endif /* TSII_MSGCHANNEL_H */
