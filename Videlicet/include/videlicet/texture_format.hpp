#pragma once
#include <cstdint>
namespace videlicet::runtime {
// 66EEB0 / 66EEE0: DXT3 is compressed but has saved-image ID zero.
inline bool is_compressed_image(std::uint32_t format) {
    return format==0x83f1 || format==0x83f2 || format==0x83f3;
}
inline std::uint32_t compressed_image_id(std::uint32_t format) {
    return format==0x83f1?1:format==0x83f3?3:0;
}
// 670160 initial STANDARDPC internal-format selection. Chromakey, video
// conversion and target-specific branches are later separate operations.
inline std::uint32_t texture_internal_format(std::uint32_t source,int compression,
    int color_quality,bool capability10,bool video=false,bool device=false) {
    auto result=source;
    if(capability10 && !video && !device) {
        if(compression==1) result=0x83f1;
        else if(compression==2) result=0x83f2;
        else if(compression==3) result=0x83f3;
    }
    // This override occurs AFTER compression selection and tests source format.
    if(color_quality==2) {
        if(source==0x1908) result=0x8056;
        else if(source==0x1907) result=0x8050;
    }
    return result;
}
}
