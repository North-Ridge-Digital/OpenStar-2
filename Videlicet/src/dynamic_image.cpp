#include "videlicet/dynamic_image.hpp"

namespace videlicet::runtime {
void DynamicImageResource::prepare_original_image(unsigned width,unsigned height) {
    if(!original_size_initialized_ || original_image_.width()!=width || original_image_.height()!=height) {
        original_image_.set_size(width,height);
        original_size_initialized_=true;
    }
}
void DynamicImageResource::free_pixel_data() {
    // LoadWithSave 5BB87A: GRAB disables ordinary free-after-define but not +DD.
    if(viewer_.update_mode!=4 || picture_.force_free_image_data_after_define)
        original_image_.release_data();
}
bool DynamicImageResource::command_render() {
    // 6630B0: valid command dispatch invalidates this counter before testing
    // RENDER's update-mode restriction. An ignored RENDER is not a no-op.
    last_scene_change_=-1;
    if(viewer_.update_mode!=3 && viewer_.update_mode!=4) return false;
    set_need_render(true);
    return true;
}
void DynamicImageResource::force_redraw_dynamic() {
    need_render_=true;
    last_scene_change_=-2;
}
void DynamicImageResource::set_need_render(bool value) {
    need_render_=value;
    if(value) {
        last_scene_change_=-999;
        last_update_=-999;
        visible_=true;
    }
}
bool DynamicImageResource::begin_update(std::optional<std::int32_t> scene_change) {
    const auto mode=viewer_.update_mode;
    if(mode!=2 && !visible_) return false;
    if(mode==0 || mode==3 || mode==4) {
        if(!need_render_) return false;
        need_render_=false;
    }
    if(!scene_change) return false;
    if(mode!=2) {
        if(last_scene_change_==*scene_change) return false;
        last_scene_change_=*scene_change;
    }
    return true;
}

std::optional<std::size_t> DynamicImageScheduler::request_next_auto(std::span<DynamicImageResource> images) {
    if(images.empty()) {next_=0;return std::nullopt;}
    if(next_>=images.size()) next_=0;
    for(unsigned scan=0;scan<2;++scan) {
        for(std::size_t index=scan?0:next_;index<images.size();++index) {
            auto& image=images[index];
            if(image.picture().type!=2) {
                // 63CAD9 skips straight to the null-list test, bypassing the
                // wrap branch if the last registered item is not type 2.
                if(index+1==images.size()) return std::nullopt;
                continue;
            }
            if(image.viewer().update_mode!=0 || !image.visible()) continue;
            image.set_need_render(true);
            next_=index+1;
            return index;
        }
    }
    // Original leaves its cursor unchanged if both searches find no candidate.
    return std::nullopt;
}
void DynamicImageScheduler::reset_visibility(std::span<DynamicImageResource> images) const {
    for(auto& image:images) if(image.picture().type==2) image.set_visible(false);
}
}
