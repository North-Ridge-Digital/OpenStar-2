#include "videlicet/peak_writer.hpp"
#include <stdexcept>
#include <utility>
#include <algorithm>
#include <zlib.h>

namespace videlicet::peak {
std::vector<std::uint8_t> encode_file(const Header& h,std::span<const std::uint8_t> payload) {
    constexpr std::size_t block=102400;
    const auto compression=(h.flags>>8)&255;
    if(h.block_size!=block || (h.flags&255)!=1 || compression>9)
        throw std::invalid_argument("unsupported PEAK write header format/block/compression");
    if(h.kind.size()>18 || h.version.size()>6 || h.kind.find('\0')!=std::string::npos || h.version.find('\0')!=std::string::npos)
        throw std::invalid_argument("invalid PEAK header string");
    std::vector<std::uint8_t> out;
    const auto le=[&](std::uint32_t v,unsigned count) {for(unsigned i=0;i<count;++i) out.push_back(std::uint8_t(v>>(8*i)));};
    le(h.type_id,2);le(1998,2);out.insert(out.end(),h.kind.begin(),h.kind.end());out.resize(22);
    out.insert(out.end(),h.version.begin(),h.version.end());out.resize(28);le(h.block_size,4);le(h.flags,4);
    if(compression==0) {out.insert(out.end(),payload.begin(),payload.end());return out;}
    std::vector<std::uint8_t> compressed(compressBound(block));
    for(std::size_t offset=0;;) {
        const auto count=std::min(block,payload.size()-offset);
        uLongf size=compressed.size();
        const std::uint8_t empty=0;
        const auto* data=count?payload.data()+offset:&empty;
        if(compress2(compressed.data(),&size,data,uLong(count),int(compression))!=Z_OK)
            throw std::runtime_error("PEAK compression failed");
        // Original WriteFile keeps compression only at <= float(0.8) ratio.
        const bool zipped=count && double(size)/float(count)<=double(0.8f);
        const auto stored=zipped?std::uint32_t(size):std::uint32_t(count);
        le(stored,4);
        if(zipped) for(int shift=24;shift>=0;shift-=8) out.push_back(std::uint8_t(stored>>shift));
        else le(0xffffffff,4);
        if(zipped) out.insert(out.end(),compressed.begin(),compressed.begin()+size);
        else if(count) out.insert(out.end(),data,data+count);
        offset+=count;
        // _write flushes exact full blocks; close then emits an empty raw chunk.
        if(count<block) break;
    }
    return out;
}
void TagWriter::token(std::uint16_t value) {
    bytes_.push_back(0xfe);bytes_.push_back(std::uint8_t(value>>8));bytes_.push_back(std::uint8_t(value));
}
void TagWriter::begin(std::uint16_t value) {
    if(value>=0x8000) throw std::invalid_argument("invalid PEAK opening token");
    token(value);stack_.push_back(value);
}
void TagWriter::data(std::span<const std::uint8_t> bytes) {
    for(auto b:bytes) {bytes_.push_back(b);if(b==0xfe) bytes_.push_back(b);}
}
void TagWriter::end(std::uint16_t value) {
    if(stack_.empty() || stack_.back()!=value) throw std::invalid_argument("mismatched PEAK closing token");
    token(std::uint16_t(~value));stack_.pop_back();
}
void TagWriter::unchecked_end(std::uint16_t value) {
    if(value>=0x8000) throw std::invalid_argument("invalid PEAK closing token");
    token(std::uint16_t(~value));
}
void TagWriter::leaf(std::uint16_t value,std::span<const std::uint8_t> bytes) {
    if(value>=0x8000) throw std::invalid_argument("invalid PEAK leaf token");
    token(value);data(bytes);
}
std::vector<std::uint8_t> TagWriter::finish() && {
    if(!stack_.empty()) throw std::invalid_argument("unclosed PEAK writer token");
    return std::move(bytes_);
}
}
