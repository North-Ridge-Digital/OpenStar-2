#include "videlicet/picture_icon.hpp"
#include <algorithm>
#include <array>
#include <stdexcept>
namespace videlicet::render {
runtime::Icon add_globe_icon(const runtime::Icon& icon,int x,int y) {
    const int width=int(icon.width()),height=int(icon.height());
    if(!width || !height)throw std::invalid_argument("empty globe icon");
    std::vector<std::uint8_t> data(icon.rgb().begin(),icon.rgb().end());
    const float radius=float(width)*0.125,r2=radius*radius;
    float cx=float(x),cy=float(y);
    if(cx+radius>float(width-1))cx=float(width)-radius-1.0;
    if(cy+radius>float(height-1))cy=float(height)-radius-1.0;
    const auto valid=[&](int px,int py){
        if(px>=width || py>=width)return false; // Original ICON Y gate uses width.
        if(px<0 || py<0 || py>=height)throw std::runtime_error("native globe pixel outside storage");
        return true;
    };
    const auto get=[&](int px,int py){
        std::array<int,3> color{};
        if(valid(px,py))for(int c=0;c<3;++c)color[c]=data[(std::size_t(py)*width+px)*3+c];
        return color;
    };
    const auto put=[&](int px,int py,const std::array<int,3>& color){
        if(valid(px,py))for(int c=0;c<3;++c)data[(std::size_t(py)*width+px)*3+c]=std::uint8_t(std::min(255,color[c]));
    };
    const float halo=radius+3.0,halo2=halo*halo;
    for(int py=int(cy-halo-1.0);float(py)<halo+cy+1.0;++py) {
        if(py>width)continue;
        const float dy=float(py)-cy;
        for(int px=int(cx-halo-1.0);float(px)<halo+cx+1.0;++px) {
            if(px>width)continue;
            const auto previous=get(px,py);const float dx=float(px)-cx,d2=dy*dy+dx*dx;
            if(d2<double(halo2)*double(0.8f))put(px,py,{209,209,209});
            else if(d2<double(halo2)*double(1.2f)) {
                const float blend=(double(halo2)*double(1.2f)-d2)/(double(halo2)*double(0.4f));
                std::array<int,3> color;
                for(int c=0;c<3;++c)color[c]=int(float(previous[c])*(1.0-blend)+double(blend)*209.0);
                put(px,py,color);
            }
        }
    }
    for(int py=int(cy-radius-1.0);float(py)<cy+radius+1.0;++py) {
        const float dy=float(py)-cy;
        for(int px=int(cx-radius-1.0);float(px)<cx+radius+1.0;++px) {
            const auto previous=get(px,py);const float dx=float(px)-cx;
            const float d2=double(dx*dx)+double(dy*dy);
            const bool water=(dx>=0 || dy<=0 || d2<=double(r2)*double(0.3f)) && (dx<=0 || double(dx)*0.5<=dy);
            std::array<int,3> color=water?std::array<int,3>{16,96,144}:std::array<int,3>{64,112,16};
            if(dx>0) {
                float light=(radius-dx)/radius*double(0.6f)+double(0.4f);light=std::clamp(light,0.0f,1.0f);
                for(auto& channel:color)channel=int(float(channel)*light);
            }
            if(d2>=double(r2)*double(0.8f)) {
                if(d2>=double(r2)*double(1.2f))continue;
                const float blend=(double(r2)*double(1.2f)-d2)/(double(r2)*double(0.4f));
                for(int c=0;c<3;++c)color[c]=int(float(color[c])*blend+float(previous[c])*(1.0-blend));
            }
            put(px,py,color);
        }
    }
    return runtime::Icon::from_rgb(width,height,data);
}
}
