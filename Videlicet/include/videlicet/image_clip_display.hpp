#pragma once
#include "image_clip_blend.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>

namespace videlicet::runtime::image_clip {
struct LoadedMipLayout {
    std::int32_t width=0,height=0,last_level=0,base_level_bytes=0;
    std::uint32_t format=0;
};
using MipUpload=std::function<void(unsigned slot,int level,int width,int height,
                                 std::uint32_t format,std::span<const std::uint8_t> bytes)>;
// Loaded mode 0/1 upload loop at 100047C2. Buffer is the selected frame,
// not the entire clip. The loader supplies +C0 base-level size, not +D4 stride.
// Upload return values are ignored by the original display routine.
void display_loaded_mips(const LoadedMipLayout&,std::span<const std::uint8_t> frame,
                         unsigned slot,bool upload_enabled,bool blending,
                         BlendState&,const MipUpload&);
}
