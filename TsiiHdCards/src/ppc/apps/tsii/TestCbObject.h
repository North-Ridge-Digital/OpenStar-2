/*
 * TestCbObject.h - tsii::TestCbObject, a dispatcher smoke test: prints every TEST message.
 *
 * Reconstructed from tsii.x (stripped, gcc 4.2.2 -O0). Name from RTTI "N4tsii12TestCbObjectE"
 * (typeinfo 0x10043de0); vtable 0x10043de8 has the virtual destructor only. Object size 4
 * (vptr only). Nothing in tsii.x constructs one (both constructor clones are unreferenced);
 * INFERRED: a leftover test object.
 */
#ifndef TSII_TESTCBOBJECT_H
#define TSII_TESTCBOBJECT_H

#include <boost/shared_ptr.hpp>
#include "Msg.h"
#include "MsgDispatcher.h"

namespace tsii {

class TestCbObject
{
public:
    /* 0x100285d4 / 0x10028700 (C1/C2 clones; label order not determined) */
    explicit TestCbObject(boost::shared_ptr<MsgDispatcher> dispatcher);
    /* 0x100284cc deleting, 0x10028524 / 0x1002857c complete/base */
    virtual ~TestCbObject();

    /* 0x10028328: handler for type 0x0000 (TEST_OPCODE / TEST_CMD) */
    void testcb(boost::shared_ptr<Msg> msg);
};

} // namespace tsii

#endif /* TSII_TESTCBOBJECT_H */
