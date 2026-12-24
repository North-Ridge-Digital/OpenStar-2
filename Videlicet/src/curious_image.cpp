#include "videlicet/curious_image.hpp"
#include <cstring>
#include <optional>

namespace videlicet::runtime::curious {
namespace {
std::uint32_t dword(std::span<const std::uint8_t> bytes,std::uint64_t at) {
    if(at+4>bytes.size()) throw Error("Curious file: a field at "+std::to_string(at)+" is outside the file");
    return std::uint32_t(bytes[at])|std::uint32_t(bytes[at+1])<<8|std::uint32_t(bytes[at+2])<<16|std::uint32_t(bytes[at+3])<<24;
}
// CuriousFileHeader::getAttributionName 004E1130: a 32 bit length; 0 -> no string (the position moves 4); else the bytes, the position moves by the length
std::optional<std::span<const std::uint8_t>> attribution_bytes(std::span<const std::uint8_t> bytes,std::uint64_t& at) {
    const std::uint32_t length=dword(bytes,at);
    at+=4;
    if(length==0) return std::nullopt;
    if(at+length>bytes.size()) throw Error("Curious file: an attribution at "+std::to_string(at)+" is outside the file");
    const auto text=bytes.subspan(std::size_t(at),length);
    at+=length;
    return text;
}
// convertToUtf8 of the whole length from the 256 byte copy
std::string converted(std::span<const std::uint8_t> text) {
    if(text.size()>255) throw Error("Curious file: an attribution of "+std::to_string(text.size())+" bytes (more than 255: convertToUtf8 reads past the 256 byte buffer, not reconstructed)");
    return convert_to_utf8(text);
}
}
bool curious_name(const std::string& name) {
    const auto dot=name.rfind('.');
    if(dot==std::string::npos) return false;
    const auto tail=name.substr(dot);
    return tail==".cti" || tail==".CTI";
}
bool curious_header(std::span<const std::uint8_t> bytes) {
    if(bytes.size()<header_size) return false;
    if(std::memcmp(bytes.data(),magic,sizeof(magic)-1)!=0) return false;
    return std::uint32_t(dword(bytes,20)+dword(bytes,24))==std::uint32_t(bytes.size());
}
std::string convert_to_utf8(std::span<const std::uint8_t> bytes) {
    std::string out;
    for(std::size_t i=0;i<bytes.size();++i) {
        const std::uint8_t lead=bytes[i];
        std::uint8_t value=lead;
        if(lead>0x7F && (lead&0xE0)==0xC0) {
            if(++i>=bytes.size()) break;
            value=std::uint8_t((bytes[i]&0x3F)+((lead&0x3F)<<6));
        }
        if(value==0) break;
        out.push_back(char(value));
    }
    return out;
}
File read(std::span<const std::uint8_t> bytes) {
    if(!curious_header(bytes)) throw Error("not a Curious image file");
    File file;
    const std::uint32_t offset=dword(bytes,20),size=dword(bytes,24);
    if(std::uint64_t(offset)+size>bytes.size()) throw Error("Curious file: the image is outside the file");
    file.image=bytes.subspan(offset,size);
    // PICTURE::setAttributionMainAndResetAttributionList 005BBE30, then setAttributionMainName (through convertToUtf8 005B72B0) for a present main name
    file.attribution.main=std::int32_t(dword(bytes,28));
    std::uint64_t at=header_size;
    if(const auto name=attribution_bytes(bytes,at)) file.attribution.name=converted(*name);
    const auto count=std::int32_t(dword(bytes,32));
    for(std::int32_t i=0;i<count;++i)
        if(const auto entry=attribution_bytes(bytes,at); entry && (*entry)[0]!=0) file.attribution.entries.push_back(converted(*entry));
    return file;
}
}
