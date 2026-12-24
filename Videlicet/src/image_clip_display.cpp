#include "videlicet/image_clip_display.hpp"
#include <stdexcept>

namespace videlicet::runtime::image_clip {
void display_loaded_mips(const LoadedMipLayout& layout,std::span<const std::uint8_t> frame,
                         unsigned slot,bool upload_enabled,bool blending,
                         BlendState& state,const MipUpload& upload) {
    if(!upload_enabled)return; // Native early success bypasses readiness writes.
    if(slot>1 || !upload)throw std::invalid_argument("invalid imageClip mip upload target");
    if(layout.width<0 || layout.height<0 || layout.base_level_bytes<0 || layout.last_level>31)
        throw std::invalid_argument("invalid imageClip loaded mip layout");
    // Bound every source range before submitting any upload. This is a host
    // memory-safety guard, not a recovered original malformed-buffer behavior.
    std::size_t required=0,bytes=layout.base_level_bytes;
    for(int level=0;level<=layout.last_level;++level) {
        if(bytes>frame.size()-required)throw std::out_of_range("truncated imageClip mip buffer");
        required+=bytes;bytes/=4;
    }
    std::size_t offset=0;bytes=layout.base_level_bytes;
    auto width=layout.width,height=layout.height;
    for(int level=0;level<=layout.last_level;++level) {
        upload(slot,level,width,height,layout.format,frame.subspan(offset,bytes));
        offset+=bytes;bytes/=4;width/=2;height/=2;
    }
    if(blending)state.ready={true,true};
}
}
