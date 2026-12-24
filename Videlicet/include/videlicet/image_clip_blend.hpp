#pragma once
#include <array>
#include <cstdint>
#include <functional>
namespace videlicet::runtime::image_clip {
class FileList;
struct BlendState {
    std::array<std::int32_t,2> frames{-1,-1};
    std::array<bool,2> ready{false,false};
    unsigned selected=0;
    float previous_percentage=0,displayed_percentage=0;
};
struct BlendValue {float percentage;bool reversed;};
enum class BlendTarget {none,parameter,external};
using BlendPublisher=std::function<void(BlendValue)>;
// 10006F50 pair-cache selection; readiness is owned by the outer loader.
std::int32_t select_blend_pair(BlendState& state,std::int32_t left,std::int32_t right);
// 10004950: publish only when both slots are ready and the native delta gate
// passes. Only parameter publication updates previous_percentage.
bool update_blend(BlendState& state,float position,int smoothing,BlendTarget target,const BlendPublisher& publish={});
// Time branch of 10006F50, composed with the recovered FileList helpers.
std::int32_t select_time_frame(const FileList& files,float percentage,bool on_time,BlendState* blend=nullptr,
                              int smoothing=0,BlendTarget target=BlendTarget::none,const BlendPublisher& publish={});
}
