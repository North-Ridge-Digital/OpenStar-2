#include "videlicet/image_clip_blend.hpp"
#include "videlicet/image_clip.hpp"
#include <bit>
#include <cmath>
#include <stdexcept>
namespace videlicet::runtime::image_clip {
std::int32_t select_blend_pair(BlendState& state,std::int32_t left,std::int32_t right) {
    if(state.selected>1)throw std::invalid_argument("invalid imageClip blend slot");
    int a=-1,b=-1;
    for(int i=0;i<2;++i){if(state.frames[i]==left)a=i;if(state.frames[i]==right)b=i;}
    if(a<0) {
        if(b<0){state.selected=state.selected==0;state.frames[state.selected]=left;state.frames[state.selected==0]=-1;}
        else {state.selected=b!=1;state.frames[state.selected]=left;}
    } else if(b<0){state.selected=a!=1;state.frames[state.selected]=right;}
    return state.frames[state.selected];
}
bool update_blend(BlendState& state,float position,int smoothing,BlendTarget target,const BlendPublisher& publish) {
    if(!std::isfinite(position) || !std::isfinite(state.previous_percentage))throw std::invalid_argument("nonfinite imageClip blend input");
    if(target!=BlendTarget::none && !publish)throw std::invalid_argument("missing imageClip blend publisher");
    if(!state.ready[0] || !state.ready[1])return false;
    float factor=0;bool reversed=false;
    if(state.frames[0]!=state.frames[1]) {
        const auto span=std::bit_cast<std::int32_t>(std::uint32_t(state.frames[0])-std::uint32_t(state.frames[1]));
        factor=(double(position)-double(state.frames[1]))/double(span);
        reversed=state.frames[0]>state.frames[1];
    }
    const float delta=factor-state.previous_percentage;
    if(std::abs(double(delta))<0.0001)return false;
    const auto passes=smoothing>=1 && smoothing<=3?smoothing:0;
    for(int i=0;i<passes;++i)factor=double(factor)*double(factor)*(3.0-2.0*double(factor));
    const float percentage=double(factor)*100.0;
    if(!std::isfinite(percentage))throw std::invalid_argument("imageClip blend overflow");
    state.displayed_percentage=percentage;
    if(target!=BlendTarget::none)publish({percentage,reversed});
    if(target==BlendTarget::parameter)state.previous_percentage=percentage;
    return true;
}
std::int32_t select_time_frame(const FileList& files,float percentage,bool on_time,BlendState* blend,
                              int smoothing,BlendTarget target,const BlendPublisher& publish) {
    const auto time=files.time_at(percentage);
    if(!blend) {
        const auto index=files.find(time,true,on_time);
        return index && *index<files.entries().size()?files.entries()[*index].time:-1;
    }
    const auto pair=files.bracket(time);
    if(!pair)return -1; // Native uninitialized empty-list outputs are not imitated.
    const auto selected=select_blend_pair(*blend,pair->first,pair->second);
    update_blend(*blend,float(time),smoothing,target,publish);
    return selected;
}
}
