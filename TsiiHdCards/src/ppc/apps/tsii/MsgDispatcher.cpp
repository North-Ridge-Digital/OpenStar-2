// MsgDispatcher.cpp - tsii::MsgDispatcher (tsii.x translation unit 0x1000c320..0x1000f9bc).
// No file name survives for this unit; named after the class (INFERRED).
#include <stdio.h>
#include <iostream>     // the unit has an ios_base::Init object (static init 0x1000c524)
#include "MsgDispatcher.h"

namespace tsii {

/* 0x1000cb50, 0x1000cbb0 tsii::MsgDispatcher::MsgDispatcher() [C2, C1] */
MsgDispatcher::MsgDispatcher()
{
}

/* 0x1000c940, 0x1000c9f0, 0x1000caa0 tsii::MsgDispatcher::~MsgDispatcher() [D0, D1, D2] */
MsgDispatcher::~MsgDispatcher()
{
}

/* 0x1000c648 tsii::MsgDispatcher::registerHandler(uint16_t, boost::function<void (boost::shared_ptr<tsii::Msg>)>) */
void MsgDispatcher::registerHandler(uint16_t msgType, Handler handler)
{
    // The original locks/unlocks the recursive_mutex directly (calls to
    // recursive_mutex::lock 0x1000e174 / unlock 0x1000e9d0, no scoped_lock object).
    mutex_.lock();
    handlers_.insert(std::make_pair(msgType, handler));
    mutex_.unlock();
}

/* 0x1000c758 tsii::MsgDispatcher::dispatch(boost::shared_ptr<tsii::Msg>) */
void MsgDispatcher::dispatch(boost::shared_ptr<Msg> msg)
{
    uint16_t msgType = msg->hdr().type;

    mutex_.lock();
    // LSDA of 0x1000c758: the lookup and the handler calls are covered by a
    // catch(...) that releases the mutex and rethrows (landing pad 0x1000c8ec).
    try
    {
        std::multimap<uint16_t, Handler>::iterator it = handlers_.find(msgType);
        if (it != handlers_.end())
        {
            do
            {
                it->second(msg);
                it++;
            } while (it != handlers_.upper_bound(msgType));
        }
        else
        {
            printf("Warning unable to dispatch msgType = 0x%x\n", msgType);
        }
    }
    catch (...)
    {
        mutex_.unlock();
        throw;
    }
    mutex_.unlock();
}

} // namespace tsii

/* Header instantiations emitted in this translation unit (libstdc++ 4.2 <map>/<utility>,
 * boost 1.38 function/recursive_mutex/exception headers). Not reconstructed as source.
 * 0x1000c320 [tmpl] std::__verify_grouping(char const*, unsigned int, std::string const&) (locale_facets.tcc)
 * 0x1000c524 [tmpl] __static_initialization_and_destruction_0 (ios_base::Init, date_facet::id guard)
 * 0x1000c5d0 [tmpl] _GLOBAL__I_ (static constructor of this unit)
 * 0x1000c60c [tmpl] __tcf_0 (ios_base::Init destructor via atexit)
 * 0x1000cc10..0x1000f9bc [tmpl] std::multimap<uint16_t, boost::function<...>> / std::_Rb_tree
 *     members, std::pair ctors, boost::function1<void, shared_ptr<Msg>> members and
 *     functor managers, boost::recursive_mutex ctor/dtor/lock/unlock, boost::bad_function_call
 *     and boost::exception_detail clone/injector classes; listed one by one in
 *     tools/tsii_tmpl.txt (generated).
 */
