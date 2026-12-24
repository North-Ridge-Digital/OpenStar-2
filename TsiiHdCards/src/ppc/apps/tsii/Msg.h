/*
 * Msg.h - tsii::Msg, one framed card message (TsiiMsgHeader + payload) held in a heap buffer.
 *
 * Reconstructed from tsii.x (stripped, gcc 4.2.2 -O0). Names from RTTI/asserts:
 *   "static boost::shared_ptr<tsii::Msg> tsii::Msg::import(void*, uint16_t)",
 *   "static boost::shared_ptr<tsii::Msg> tsii::Msg::create(uint16_t, uint16_t)",
 *   "size >= sizeof(MsgHdr)", "msg->hdr().signature == MSG_MAGIC", "msg->hdr().size == size"
 *   (asserts in Msg.cpp, rodata 0x10041730..0x10041830).
 * The header layout is the shared TsiiMsgHeader of src/common/messages/tsii_msg_structures.h:
 * the 16-bit "type" the dispatcher keys on is the big-endian halfword at +6, i.e.
 * (command << 8) | opcode.
 */
#ifndef TSII_MSG_H
#define TSII_MSG_H

#include <stdint.h>
#include <boost/shared_ptr.hpp>

namespace tsii {

/* 0x13377331, compared in Msg::import (0x1000faa4) and written by MsgHdr::MsgHdr (0x1000fee0) */
#define MSG_MAGIC 0x13377331

/* INFERRED: the type value is built from the opcode/command pair of tsii_msg_structures.h;
 * the binary only contains the folded constants (e.g. 0x2808 = PPC_FRAME_FREE_CMD 40 /
 * PPC_OPCODE 8). The macro name is ours. */
#define TSII_MSG_TYPE(opcode, command) ((uint16_t)(((command) << 8) | (opcode)))

struct MsgHdr
{
    /* 0x1000fee0 tsii::MsgHdr::MsgHdr(uint16_t, uint16_t) [inline, emitted in Msg.cpp] */
    MsgHdr(uint16_t type_, uint16_t size_)
    {
        signature = MSG_MAGIC;
        size = size_;
        type = type_;
    }

    uint32_t signature;   /* +0  MSG_MAGIC */
    uint16_t size;        /* +4  whole message incl. this header */
    uint16_t type;        /* +6  (command << 8) | opcode */
    uint32_t dmaPtr;      /* +8  */
    uint32_t dmaSize;     /* +12 */
};

class Msg
{
public:
    static boost::shared_ptr<Msg> import(void* data, uint16_t size);
    static boost::shared_ptr<Msg> create(uint16_t type, uint16_t size);
    static boost::shared_ptr<Msg> create(uint16_t type);

    MsgHdr& hdr();          /* header at buf_ + 0 */
    uint8_t* payload();     /* INFERRED name: buf_ + sizeof(MsgHdr) */
    uint8_t* buff();        /* INFERRED name: raw buffer (header + payload) */

    ~Msg();

private:
    explicit Msg(uint8_t* buf);

    uint8_t* buf_;          /* +0, new[]'d, size = hdr().size */

    static void destroy(Msg* msg);  /* INFERRED name: the shared_ptr deleter */
};

/* Template, instantiated weak per payload type (header template, so not listed one by one):
 * 0x1001cee8 <TsiiFrameMsg> (emitted in the OfflineDecoderMgr unit, also used by PipelineMgr),
 * 0x10027630 <TsiiForceSwitcherParams>, 0x1002767c <TsiiSwitcherParams>,
 * 0x100276c8 <TsiiFpgaFrameMsg>, 0x10027714 <TsiiFpgaDfltsMsg>. Each is
 * shared_ptr<Msg>::operator-> then Msg::buff(), shared_ptr taken by value.
 * INFERRED: name and home. */
template <typename T>
T* msg_cast(boost::shared_ptr<Msg> msg)
{
    return reinterpret_cast<T*>(msg->buff());
}

} // namespace tsii

#endif /* TSII_MSG_H */
