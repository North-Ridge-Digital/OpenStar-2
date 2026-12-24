#include "videlicet/icon.hpp"
#include <cstdlib>
#include <algorithm>
#include <limits>
#include <stdexcept>
namespace videlicet::runtime {
Icon Icon::from_rgb(unsigned width,unsigned height,std::span<const std::uint8_t> rgb) {
    const auto size=std::uint64_t(width)*height*3;
    if(width>65535 || height>65535 || size>std::uint64_t(std::numeric_limits<std::int32_t>::max())-4 || rgb.size()!=size)
        throw std::invalid_argument("invalid icon dimensions or RGB extent");
    Icon icon;icon.packed_={std::uint8_t(width>>8),std::uint8_t(width),std::uint8_t(height>>8),std::uint8_t(height)};
    icon.packed_.insert(icon.packed_.end(),rgb.begin(),rgb.end());return icon;
}
unsigned Icon::width() const {return (unsigned(packed_[0])<<8)|packed_[1];}
unsigned Icon::height() const {return (unsigned(packed_[2])<<8)|packed_[3];}
std::vector<std::uint8_t> Icon::save_bytes() const {
    const auto header="P6 "+std::to_string(width())+" "+std::to_string(height())+" 255 ";
    std::vector<std::uint8_t> bytes(header.begin(),header.end());
    bytes.insert(bytes.end(),rgb().begin(),rgb().end());return bytes;
}
std::optional<Icon> Icon::load_bytes(std::span<const std::uint8_t> bytes) {
    if(bytes.size()<4 || bytes[0]!='P' || bytes[1]!='6') return std::nullopt;
    // the loader reads the first 1024 bytes as the header region
    const std::string head(reinterpret_cast<const char*>(bytes.data()),std::min<std::size_t>(bytes.size(),1024));
    std::size_t at=2;
    const char line_feed=char(10);
    while(at+1<head.size() && head[at]==line_feed && head[at+1]==line_feed) at+=2;
    if(at<head.size() && head[at]==line_feed) ++at;
    if(at<head.size() && head[at]=='#') while(at<head.size() && head[at]!=line_feed) ++at;
    if(at>=head.size()) return std::nullopt;
    char* end=nullptr;
    const long width=std::strtol(head.c_str()+at,&end,10);
    const long height=std::strtol(end,&end,10);
    if(width<=0 || height<=0) return std::nullopt;
    const auto marker=head.find("255",static_cast<std::size_t>(end-head.c_str()));
    if(marker==std::string::npos) return std::nullopt;
    const std::size_t pixels=marker+4;
    const auto size=std::size_t(width)*std::size_t(height)*3;
    if(width>65535 || height>65535 || bytes.size()<pixels+size) return std::nullopt;
    return from_rgb(unsigned(width),unsigned(height),bytes.subspan(pixels,size));
}
std::string Icon::filename(std::string_view directory,std::string_view location) {
    return std::string(directory)+(location.starts_with('/')?"":"/")+std::string(location)+".icon";
}
}
