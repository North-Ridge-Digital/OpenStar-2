#include "videlicet/texture_memory.hpp"
#include <algorithm>
#include <bit>
#include <limits>
#include <stdexcept>

namespace videlicet::runtime {
std::uint32_t texture_level_memory(std::int32_t width,std::int32_t height,
                                   std::uint32_t format,std::uint32_t color_quality) {
    // 66EC20: minimum 64 in each axis; color quality 2 substitutes 16-bit RGB/RGBA.
    if(color_quality==2) {
        if(format==0x1907) format=0x8050;
        else if(format==0x1908) format=0x8056;
    }
    unsigned bytes=0;
    switch(format) {
        case 0x1903:case 0x1904:case 0x1905:case 0x1906:case 0x1909:bytes=1;break;
        case 0x190a:case 0x8050:case 0x8056:bytes=2;break;
        case 0x1907:bytes=3;break;
        case 0x1908:bytes=4;break;
    }
    auto raw=std::uint32_t(std::max(width,64))*std::uint32_t(std::max(height,64));
    raw*=bytes;
    // Original's (hardware<25 || hardware>17) condition is always true:
    // RGB uses three bytes and accounting always takes this quantization path.
    // Signed division truncates toward zero; arithmetic remains 32-bit wrapping.
    const auto blocks=std::bit_cast<std::int32_t>(raw)/16384+1;
    return std::uint32_t(blocks)*16384u;
}
std::uint32_t texture_memory(const TextureMemory& texture,const CompressedLevelSize& query) {
    if(!texture.width || !texture.height || texture.width>std::uint32_t(std::numeric_limits<std::int32_t>::max()) ||
       texture.height>std::uint32_t(std::numeric_limits<std::int32_t>::max()))
        throw std::invalid_argument("unsupported texture accounting dimensions");
    const bool mipmaps=texture.quality==3 || texture.quality==4;
    if(texture.compression && texture.capability10 && !texture.video && !texture.device) {
        if(!query) throw std::invalid_argument("compressed texture accounting requires level queries");
        std::int32_t value=0;query(0,value);
        auto total=std::uint32_t(value);
        if(mipmaps && (texture.width&~1u)>2) {
            unsigned level=1;
            while((texture.height>>level)>1) {
                query(level,value);total+=std::uint32_t(value);
                ++level;
                if((texture.width>>level)<2) break;
            }
        }
        return total;
    }
    auto total=texture_level_memory(texture.width,texture.height,texture.format,texture.color_quality);
    if(mipmaps) {
        auto major=std::max(texture.width,texture.height)/2;
        auto minor=std::max(1u,std::min(texture.width,texture.height)/2);
        while(major>=32) {
            total+=texture_level_memory(major,minor,texture.format,texture.color_quality);
            major/=2;if(minor>1) minor/=2;
        }
    }
    return total;
}
}
