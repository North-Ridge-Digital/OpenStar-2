#include "videlicet/image_clip_selection.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <stdexcept>
namespace videlicet::runtime::image_clip {
namespace {
std::int32_t add(std::int32_t a,std::int32_t b) {return std::bit_cast<std::int32_t>(std::uint32_t(a)+std::uint32_t(b));}
std::int32_t integer(double value) {
    if(!std::isfinite(value) || value<std::numeric_limits<std::int32_t>::min() || value>std::numeric_limits<std::int32_t>::max())
        throw std::invalid_argument("imageClip frame conversion outside native signed range");
    return static_cast<std::int32_t>(value);
}
}
std::int32_t select_indexed_frame(const IndexedSelectionOptions& options,IndexedSelectionState& state,
    BlendState* blend,int smoothing,BlendTarget target,const BlendPublisher& publish) {
    if(options.mode<0 || options.mode>4 || !std::isfinite(options.speed) || !std::isfinite(options.animation) || !std::isfinite(state.fraction))
        throw std::invalid_argument("invalid imageClip indexed selection inputs");
    const auto first=std::max(options.first,options.available_first),last=std::min(options.last,options.available_last);
    const float accumulated=double(options.speed)/100.0+double(state.fraction);
    if(!std::isfinite(accumulated))throw std::invalid_argument("imageClip speed accumulator overflow");
    const auto steps=options.mode<3 && accumulated>=1?integer(accumulated):0;
    state.effective_last=last;state.fraction=accumulated;
    if(options.mode<3) {
        if(accumulated<1)return state.current;
        state.fraction=double(accumulated)-double(steps);
    }
    auto frame=state.backwards?add(state.current,std::bit_cast<std::int32_t>(0u-std::uint32_t(steps))):add(state.current,steps);
    switch(options.mode) {
        case 0:
            if(frame<first || frame>last){state.running=false;return -1;}
            return frame;
        case 1:
            if(frame>last)return first;
            if(frame<first)return last;
            return frame;
        case 2:
            if(frame>last){state.backwards=true;return add(last,-1);}
            if(frame<first){state.backwards=false;return add(first,1);}
            return frame;
        case 3:
            if(options.image<first || options.image>last)return -1;
            state.displayed_position=float(options.image);return options.image;
        case 4:
            if(double(first)>options.animation || double(add(last,1))<=options.animation)return -1;
            if(blend) {
                const auto lower=integer(options.animation);
                const auto selected=select_blend_pair(*blend,lower,add(lower,1));
                update_blend(*blend,options.animation,smoothing,target,publish);
                return selected;
            }
            state.displayed_position=options.animation;
            return integer(double(options.animation)+0.5);
    }
    return -1;
}
}
