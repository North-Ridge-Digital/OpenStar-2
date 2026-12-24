#pragma once
#include "videlicet/scene.hpp"
#include <cmath>
#include <stdexcept>
namespace videlicet::runtime {
struct TextBGSize {
    float width,height;
    scene::Vec3 position;
    bool active;
};
// TextBG 10001BD2/1000137D W/H callbacks. Bounds belong to the referenced
// geometry, not its subtree. Parent mode already shares that local space.
inline TextBGSize textbg_size(scene::Vec3 low,scene::Vec3 high,
    const scene::Transform& reference,const scene::Transform& background,
    bool parent,int direction,int horizontal,int vertical,
    int right,int left,int bottom,int top,bool hide_empty,bool active) {
    if(direction<0 || direction>2 || horizontal<0 || horizontal>2 || vertical<0 || vertical>2)
        throw std::invalid_argument("invalid TextBG mode");
    if(!parent) {
        const auto center=reference.center.value_or(scene::Vec3{});
        const auto scale=reference.scaling.value_or(scene::Vec3{1,1,1});
        const auto position=reference.position.value_or(scene::Vec3{});
        low.x=(low.x+center.x)*scale.x+position.x;high.x=(high.x+center.x)*scale.x+position.x;
        low.y=(low.y+center.y)*scale.y+position.y;high.y=(high.y+center.y)*scale.y+position.y;
    }
    float width=high.x-low.x,height=high.y-low.y;
    float x=(low.x+high.x)*0.5f,y=(low.y+high.y)*0.5f;
    if(hide_empty) {if(width<=0 && height<=0) active=false;else if(width>0 && height>0) active=true;}
    else active=true;
    if(width>0 && direction!=1) width+=2.0f*(double(right)+left);
    if(height>0 && direction!=0) height+=2.0f*(double(bottom)+top);
    if(width<=0) width=0.005f;
    if(height<=0) height=0.005f;
    const auto scale=background.scaling.value_or(scene::Vec3{1,1,1});
    if(scale.x>0) width/=scale.x;
    if(scale.y>0) height/=scale.y;
    const auto center=background.center.value_or(scene::Vec3{});
    x-=center.x;y-=center.y;
    if(direction!=1) x+=double(right)-left;
    if(direction!=0) y+=double(top)-bottom;
    auto position=background.position.value_or(scene::Vec3{});
    position.x=(horizontal-1)*width*0.5f+(direction==1?position.x:x);
    position.y=(vertical-1)*height*0.5f+(direction==0?position.y:y);
    for(float v:{width,height,position.x,position.y,position.z})
        if(!std::isfinite(v)) throw std::invalid_argument("nonfinite TextBG layout");
    return {width,height,position,active};
}

struct TextBGScale {
    scene::Vec3 scaling;
    scene::Vec3 position;
    float width,height; // Extents including margins (record fields 124/125).
    bool active;
};
// TextBG SCALE mode (m_iSizeParam == 1): UpdateScaleByPrev 10001762 and
// UpdateScaleByParent 1000220F, reached from OnExecPerField1 10002756 for any
// background geometry type. Instead of writing width/height parameters, the
// background container's scaling is set so its own subtree bounding box
// (background_low/high: the plugin API's container bounding box, i.e.
// calculate_bounding_box at the container's own unit scale) spans the
// referenced text plus margins. Both variants call CalcAlignOffset with
// alignment (1,1), which is a zero offset. The two variants differ exactly as
// decompiled: Prev guards margins on positive extents, floors both scales at
// 0.005 and applies the margin position offsets per axis direction; Parent adds
// margins unguarded, floors only a non-positive box extent, and always applies
// both offsets.
inline TextBGScale textbg_scale(scene::Vec3 low,scene::Vec3 high,
    const scene::Transform& reference,const scene::Transform& background,
    scene::Vec3 background_low,scene::Vec3 background_high,
    bool parent,int direction,int right,int left,int bottom,int top,bool hide_empty,bool active) {
    if(direction<0 || direction>2) throw std::invalid_argument("invalid TextBG mode");
    if(!parent) {
        const auto center=reference.center.value_or(scene::Vec3{});
        const auto scale=reference.scaling.value_or(scene::Vec3{1,1,1});
        const auto position=reference.position.value_or(scene::Vec3{});
        low.x=(low.x+center.x)*scale.x+position.x;high.x=(high.x+center.x)*scale.x+position.x;
        low.y=(low.y+center.y)*scale.y+position.y;high.y=(high.y+center.y)*scale.y+position.y;
    }
    float width=high.x-low.x,height=high.y-low.y;
    float x=(low.x+high.x)*0.5f,y=(low.y+high.y)*0.5f;
    if(hide_empty) {if(width<=0 && height<=0) active=false;else if(width>0 && height>0) active=true;}
    else active=true;
    const float box_width=background_high.x-background_low.x,box_height=background_high.y-background_low.y;
    if(parent) {
        if(direction!=1) width=float(double(2*(right+left))+width);
        if(direction!=0) height=float(double(2*(bottom+top))+height);
    } else {
        if(width>0 && direction!=1) width=float(double(2*(right+left))+width);
        if(height>0 && direction!=0) height=float(double(2*(bottom+top))+height);
    }
    float scale_x,scale_y;
    if(parent) {
        scale_x=box_width>0?width/box_width:0.005f;
        scale_y=box_height>0?height/box_height:0.005f;
    } else {
        scale_x=box_width>0?width/box_width:0.0f;
        scale_y=box_height>0?height/box_height:0.0f;
        if(scale_x<=0) scale_x=0.005f;
        if(scale_y<=0) scale_y=0.005f;
    }
    const auto current=background.scaling.value_or(scene::Vec3{1,1,1});
    scene::Vec3 scaling=current;
    if(direction==0) scaling.x=scale_x;
    else if(direction==1) scaling.y=scale_y;
    else {scaling.x=scale_x;scaling.y=scale_y;}
    const auto center=background.center.value_or(scene::Vec3{});
    x-=scale_x*center.x;y-=scale_y*center.y;
    if(parent || direction!=1) x=float(double(right-left)+x);
    if(parent || direction!=0) y=float(double(top-bottom)+y);
    // Direction 0 (X only) keeps the existing Y and direction 1 (Y only) keeps
    // the existing X; the alignment offsets are 0 here.
    auto position=background.position.value_or(scene::Vec3{});
    if(direction!=1) position.x=x;
    if(direction!=0) position.y=y;
    for(float v:{scaling.x,scaling.y,position.x,position.y,width,height})
        if(!std::isfinite(v)) throw std::invalid_argument("nonfinite TextBG scale layout");
    return {scaling,position,width,height,active};
}
}
