#include "videlicet/texture_manager_slots.hpp"
#include <limits>
#include <stdexcept>

namespace videlicet::runtime {
void TextureManagerSlots::retire_picture(PictureTextureHandles& picture,bool system_available) {
    picture.retire(system_available,[&](Handle handle){remove(handle);});
}
const TextureManagerSlots::Entry& TextureManagerSlots::entry(Handle handle) const {
    if(!handle || handle>slots_.size()) throw std::invalid_argument("invalid texture-manager handle");
    return slots_[handle-1];
}
void TextureManagerSlots::remove(Handle handle) {
    const auto bytes=entry(handle).bytes;
    if(!bytes) throw std::runtime_error("texture byte size unresolved after interrupted definition");
    slots_[handle-1].state=State::retired;
    used_-=*bytes; // Original does not guard repeated retirement; unsigned wrap is intentional.
    pending_=true;
}
void TextureManagerSlots::delete_pending(const Delete& delete_texture) {
    if(!pending_) return;
    if(!delete_texture) throw std::invalid_argument("missing texture deletion operation");
    for(std::size_t index=0;index<slots_.size();++index) {
        auto& slot=slots_[index];
        if(slot.state!=State::retired) continue;
        // 671440: no context filter, no GL-error test, no array compaction.
        delete_texture(static_cast<Handle>(index+1));
        allocated_-=*slot.bytes;
        slot.state=State::free;
    }
    pending_=false;
}
TextureManagerSlots::Handle TextureManagerSlots::define(PictureTextureHandles& picture,std::uint32_t context,
                                                        const Define& define_texture,const Delete& delete_texture) {
    if(!define_texture) throw std::invalid_argument("missing texture definition operation");
    // 671560: drain OLD retirements before retiring this picture's handle.
    delete_pending(delete_texture);
    const auto previous=picture.get_handle(context);
    if(previous && previous<=std::uint32_t(std::numeric_limits<std::int32_t>::max())) remove(previous);
    std::size_t index=0;
    while(index<slots_.size() && slots_[index].state!=State::free) ++index;
    if(index>=std::size_t(std::numeric_limits<std::int32_t>::max()))
        throw std::runtime_error("texture-manager handle range exhausted");
    if(index==slots_.size()) slots_.emplace_back();
    slots_[index]={State::live,context,std::nullopt,false};
    const auto handle=static_cast<Handle>(index+1);
    picture.set_handle(context,handle); // Original installs the handle BEFORE GPU definition.
    const auto bytes=define_texture(handle);
    auto& slot=slots_[index];
    slot.bytes=bytes;
    if(!slot.allocation_accounted) allocated_+=bytes;
    used_+=bytes;
    slot.allocation_accounted=true;
    return handle;
}
}
