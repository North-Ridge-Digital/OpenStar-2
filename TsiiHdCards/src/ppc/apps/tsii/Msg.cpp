// Msg.cpp - tsii::Msg (tsii.x 0x1000f9bc..0x10010280; asserts name the file "Msg.cpp").
// The assert()s sit on the original line numbers (24, 34, 42, 43: __assert_fail args).
#include "Msg.h"
#include <assert.h>
#include <string.h>
#include <new>

namespace tsii {

/* 0x1000f9bc, 0x1000f9ec tsii::Msg::Msg(uint8_t*) [C2, C1] */
Msg::Msg(uint8_t* buf) : buf_(buf) {}

/* 0x1000fdf8 tsii::Msg::destroy(tsii::Msg*) -- deleter given to shared_ptr (sp_counted_impl_pd<Msg*, void(*)(Msg*)>) */
void Msg::destroy(Msg* msg) { delete msg; }

/* 0x1000fc38 tsii::Msg::create(uint16_t, uint16_t) */
boost::shared_ptr<Msg> Msg::create(uint16_t type, uint16_t size)
{
    // A message is at least its header; the buffer is new[]'d and the header
    // constructed in place (placement new, 0x1000a2fc), the payload is left
    // uninitialised.
    //
    //
    assert(size >= sizeof(MsgHdr));
    uint8_t* buf = new uint8_t[size];
    new (buf) MsgHdr(type, size);
    return boost::shared_ptr<Msg>(new Msg(buf), destroy);
}

/* 0x1000faa4 tsii::Msg::import(void*, uint16_t) */
boost::shared_ptr<Msg> Msg::import(void* data, uint16_t size)
{
    // Copies one message out of a read() buffer.
    assert(size >= sizeof(MsgHdr));
    uint8_t* buf = new uint8_t[size];
    memcpy(buf, data, size);
    boost::shared_ptr<Msg> msg(new Msg(buf), destroy);
    // The header must carry the magic and the size the caller derived from it
    // (MsgChannel::ingestMsgs passes hdr->size); assert() aborts tsii.x
    // otherwise - there is no recovery path in the original.
    //
    assert(msg->hdr().signature == MSG_MAGIC);
    assert(msg->hdr().size == size);
    return msg;
}

/* 0x1000fd48 tsii::Msg::create(uint16_t) -- header-only message */
boost::shared_ptr<Msg> Msg::create(uint16_t type)
{
    return create(type, sizeof(MsgHdr));
}

/* 0x1000fa1c tsii::Msg::hdr() */
MsgHdr& Msg::hdr() { return *reinterpret_cast<MsgHdr*>(buf_); }

/* 0x1000fa48 tsii::Msg::payload() */
uint8_t* Msg::payload() { return buf_ + sizeof(MsgHdr); }

/* 0x1000fa78 tsii::Msg::buff() */
uint8_t* Msg::buff() { return buf_; }

/* 0x1000fda8, 0x1000fe4c tsii::Msg::~Msg() [D2, D1] */
Msg::~Msg()
{
    if (buf_ != 0)
        delete[] buf_;
}

} // namespace tsii

/* Header instantiations emitted in this translation unit (boost 1.38 headers; not
 * reconstructed as source):
 * 0x1000fe9c [tmpl] boost::detail::sp_typeinfo::operator== (inline, sp_typeinfo.hpp)
 * 0x1000ff38 [tmpl] boost::detail::sp_counted_impl_pd<tsii::Msg*, void (*)(tsii::Msg*)>::sp_counted_impl_pd
 * 0x1000ffa4 [tmpl] boost::detail::sp_counted_impl_pd<tsii::Msg*, void (*)(tsii::Msg*)>::dispose
 * 0x1000fff0 [tmpl] boost::detail::sp_counted_impl_pd<tsii::Msg*, void (*)(tsii::Msg*)>::get_deleter
 * 0x10010064 [tmpl] boost::detail::sp_counted_impl_pd<tsii::Msg*, void (*)(tsii::Msg*)>::~sp_counted_impl_pd [D0]
 * 0x100100c8 [tmpl] boost::detail::sp_counted_impl_pd<tsii::Msg*, void (*)(tsii::Msg*)>::~sp_counted_impl_pd [D1]
 * 0x1001012c [tmpl] boost::detail::shared_count::shared_count<tsii::Msg*, void (*)(tsii::Msg*)>
 * 0x100101e0 [tmpl] boost::shared_ptr<tsii::Msg>::shared_ptr<tsii::Msg, void (*)(tsii::Msg*)>
 */
