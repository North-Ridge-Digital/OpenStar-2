#include "videlicet/image_clip_field.hpp"
#include <bit>
#include <stdexcept>
#include <limits>
namespace videlicet::runtime::image_clip {
std::int32_t lookup_loaded_frame(std::span<const std::int32_t> keys,std::int32_t relative_frame) {
    if(keys.size()>std::size_t(std::numeric_limits<std::int32_t>::max()))
        throw std::length_error("imageClip key table exceeds native signed count");
    for(std::size_t i=0;i<keys.size();++i)
        if(keys[i]==relative_frame)return static_cast<std::int32_t>(i);
    return -1;
}
void advance_loaded_field(LoadedFieldState& state,std::uint32_t retrace,bool time_mode,
                         int playback_mode,bool blending,const LoadedFieldCallbacks& callbacks) {
    if(!callbacks.redraw || !callbacks.select || !callbacks.lookup || !callbacks.display ||
       (state.reload_enabled && !callbacks.reload))throw std::invalid_argument("incomplete imageClip loaded-field callbacks");
    if(retrace-state.previous_retrace>50 && state.reload_enabled && state.reload_state==1) {
        state.reload_state=2;callbacks.reload();state.reload_state=0;
    }
    state.previous_retrace=retrace;
    if((!time_mode && playback_mode==0 && !state.selection.running) || !state.ready || !state.count)return;
    callbacks.redraw();
    if(state.hold>0) {
        --state.hold;
        for(unsigned i=0;i<(blending?2u:1u);++i)if(state.blend.ready[i]) {
            state.display_slot=i;callbacks.display(state.blend.frames[i]);
        }
        return;
    }
    const auto frame=callbacks.select();
    if(frame==-1 || frame==state.selection.current)return;
    state.selection.current=frame;
    const auto relative=std::bit_cast<std::int32_t>(std::uint32_t(frame)-std::uint32_t(state.first));
    const auto index=callbacks.lookup(relative);
    if(index>=0 && index<state.count) {
        state.display_slot=state.blend.selected;callbacks.display(index);
    }
}
}
