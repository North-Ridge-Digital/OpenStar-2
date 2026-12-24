/*
 * TestCbObject.cpp - tsii::TestCbObject.
 *
 * Reconstructed from tsii.x (stripped, gcc 4.2.2 -O0). Translation unit 0x10028124..0x1002926c:
 * __verify_grouping 0x10028124, static init 0x100283a8 / _GLOBAL__I 0x10028454, __tcf_0
 * 0x10028490, own functions 0x10028328..0x1002882c, templates (bind1st/mem_fun/boost::function
 * glue for TestCbObject) 0x10028858..0x1002926c. String "testcb " in rodata.
 */
#include <iostream>
#include <functional>
#include <boost/function.hpp>

#include "TestCbObject.h"

using namespace std;

namespace tsii {

/* 0x10028328 */
void TestCbObject::testcb(boost::shared_ptr<Msg> msg)
{
    cout << "testcb " << msg.get() << endl;
}

/* 0x100284cc / 0x10028524 / 0x1002857c */
TestCbObject::~TestCbObject()
{
}

/* 0x100285d4 / 0x10028700 */
TestCbObject::TestCbObject(boost::shared_ptr<MsgDispatcher> dispatcher)
{
    /* type 0x0000 = TSII_MSG_TYPE(TEST_OPCODE, TEST_CMD) of tsii_msg_structures.h */
    dispatcher->registerHandler(0,
                                std::bind1st(std::mem_fun(&TestCbObject::testcb), this));
}

} // namespace tsii
