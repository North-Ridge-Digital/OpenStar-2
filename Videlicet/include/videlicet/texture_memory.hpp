#pragma once
#include <cstdint>
#include <functional>

namespace videlicet::runtime {
// Original accounting estimates, not measurements of modern GPU allocation.
std::uint32_t texture_level_memory(std::int32_t width,std::int32_t height,
                                   std::uint32_t format,std::uint32_t color_quality);
struct TextureMemory {
    std::uint32_t width=0,height=0,format=0,color_quality=0,quality=2,compression=0;
    bool capability10=false,video=false,device=false;
};
// glGetTexLevelParameteriv(TEXTURE_2D,level,86A0,&value), including retained
// output when a query does not write it. Caller owns the current binding.
using CompressedLevelSize=std::function<void(unsigned level,std::int32_t& value)>;
std::uint32_t texture_memory(const TextureMemory& texture,const CompressedLevelSize& query={});
}
