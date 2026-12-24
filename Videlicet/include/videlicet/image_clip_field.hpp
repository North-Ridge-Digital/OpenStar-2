#pragma once
#include "image_clip_selection.hpp"
#include <functional>
#include <span>
namespace videlicet::runtime::image_clip {
// 100054E0 searches all allocated key slots and returns the first exact match.
// Caller retains the original loader's keys; no filename-based inference.
std::int32_t lookup_loaded_frame(std::span<const std::int32_t> keys,std::int32_t relative_frame);
struct LoadedFieldState {
    IndexedSelectionState selection;
    BlendState blend;
    std::uint32_t previous_retrace=0;
    std::int32_t hold=0,first=0,count=0,reload_state=0,display_slot=0;
    bool ready=false,reload_enabled=false;
};
struct LoadedFieldCallbacks {
    std::function<void()> redraw,reload;
    std::function<std::int32_t()> select;
    std::function<std::int32_t(std::int32_t)> lookup;
    std::function<void(std::int32_t)> display;
};
// 1000AC80's already-loaded branch, excluding streaming load mode 2 and its
// pending requests. Caller supplies native lookup/display and selector wiring.
void advance_loaded_field(LoadedFieldState& state,std::uint32_t retrace,bool time_mode,
                         int playback_mode,bool blending,const LoadedFieldCallbacks& callbacks);
}
