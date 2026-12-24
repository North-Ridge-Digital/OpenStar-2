#include "videlicet/picture_texture_handles.hpp"
#include <stdexcept>

namespace videlicet::runtime {
void PictureTextureHandles::retire(bool system_available,const std::function<void(std::uint32_t)>& remove_texture) {
    if(system_available && !records_.empty()) {
        if(!remove_texture)throw std::invalid_argument("missing texture retirement operation");
        const auto count=capability0_?std::size_t(1):records_.size();
        for(std::size_t i=0;i<count;++i)remove_texture(records_[i].handle);
    }
    records_.clear();
}
std::optional<std::size_t> PictureTextureHandles::selected(std::uint32_t context) const {
    if(capability0_) return records_.empty()?std::nullopt:std::optional<std::size_t>(0);
    for(std::size_t index=0;index<records_.size();++index)
        if(records_[index].context==context) return index;
    return std::nullopt;
}
std::uint32_t PictureTextureHandles::get_handle(std::uint32_t context) const {
    const auto index=selected(context);
    return index?records_[*index].handle:0;
}
void PictureTextureHandles::set_handle(std::uint32_t context,std::uint32_t handle) {
    if(const auto index=selected(context)) {
        records_[*index].handle=handle;
        records_[*index].redefine=false;
    } else {
        records_.push_back({handle,capability0_?std::nullopt:std::optional(context),false});
    }
}
void PictureTextureHandles::mark_all_for_redefinition() {
    for(auto& record:records_) record.redefine=true;
}
bool PictureTextureHandles::must_redefine(std::uint32_t context) {
    const auto index=selected(context);
    if(!index) return true;
    auto& record=records_[*index];
    const bool result=record.redefine;
    record.redefine=false;
    return result;
}
}
