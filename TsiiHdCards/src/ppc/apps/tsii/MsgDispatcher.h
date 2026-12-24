/*
 * MsgDispatcher.h - tsii::MsgDispatcher: routes every Msg by its 16-bit type to the
 * handlers registered for it (several handlers per type are allowed: the container is a
 * multimap - its insert is insert_equal, the image imports _Rb_tree_insert_and_rebalance
 * but no _Rb_tree_decrement, which map::insert_unique would need).
 *
 * RTTI: N4tsii13MsgDispatcherE (typeinfo 0x100414d0, vtable 0x100414d8: two slots, the
 * virtual destructor). Object size 0x34 (operator new(0x34) in main): vptr, recursive_mutex
 * (24-byte pthread_mutex_t) at +4, multimap at +28.
 */
#ifndef TSII_MSGDISPATCHER_H
#define TSII_MSGDISPATCHER_H

#include <map>
#include <stdint.h>
#include <boost/function.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/thread/recursive_mutex.hpp>
#include "Msg.h"

namespace tsii {

class MsgDispatcher
{
public:
    /* RTTI: FvN5boost10shared_ptrIN4tsii3MsgEEEE (the function type of the handlers) */
    typedef boost::function<void (boost::shared_ptr<Msg>)> Handler;   /* INFERRED typedef name */

    MsgDispatcher();
    virtual ~MsgDispatcher();

    /* INFERRED name. Adds a handler for one message type (TSII_MSG_TYPE(opcode, cmd)). */
    void registerHandler(uint16_t msgType, Handler handler);

    /* Calls every handler registered for msg->hdr().type, in registration order. */
    void dispatch(boost::shared_ptr<Msg> msg);

private:
    boost::recursive_mutex mutex_;                     /* +4  */
    std::multimap<uint16_t, Handler> handlers_;        /* +28 */
};

} // namespace tsii

#endif /* TSII_MSGDISPATCHER_H */
