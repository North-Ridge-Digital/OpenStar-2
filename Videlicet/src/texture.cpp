#include "videlicet/texture.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace videlicet::render {
std::optional<std::array<unsigned,2>> dynamic_image_size(unsigned width_mode,unsigned height_mode,
    unsigned video_width,unsigned video_height,bool interlaced,unsigned render_method) {
    const auto dimension=[](unsigned mode,unsigned video) -> unsigned {
        if(mode>=1 && mode<=8) return 1u<<(mode+2);
        if(mode==9) return video;
        if(mode==10) return 2048;
        return 0;
    };
    const auto width=dimension(width_mode,video_width);
    auto height=dimension(height_mode,video_height);
    if(height_mode==9 && height==1080 && interlaced && render_method!=5) height=540;
    if(!width || !height) return std::nullopt;
    return std::array<unsigned,2>{width,height};
}
std::vector<std::uint8_t> texture_half(unsigned width,unsigned height,unsigned format,
    std::span<const std::uint8_t> pixels) {
    const unsigned channels=format==0x1906 || format==0x1909?1:format==0x190a?2:
                            format==0x1907?3:format==0x1908?4:0;
    if(!channels) throw std::invalid_argument("unsupported mipmap pixel format");
    if(width<2 || !height || (width&(width-1)) || (height&(height-1)))
        throw std::invalid_argument("manual mipmap dimensions require reconstruction");
    if(std::uint64_t(width)*height*channels!=pixels.size())
        throw std::invalid_argument("mipmap source size mismatch");
    const unsigned w=width/2,h=std::max(1u,height/2);
    const bool rounded=channels==1?(w>15 && h>15):channels==2?(w>7 && h>7):
                       channels==4 && w>3 && h>3;
    std::vector<std::uint8_t> result(std::size_t(w)*h*channels);
    for(unsigned y=0;y<h;++y) for(unsigned x=0;x<w;++x) for(unsigned c=0;c<channels;++c) {
        const auto top=(std::size_t(y*2)*width+x*2)*channels+c;
        const auto bottom=top+(height==1?0:std::size_t(width)*channels);
        const unsigned a=pixels[top],b=pixels[top+channels],d=pixels[bottom],e=pixels[bottom+channels];
        // MMX PAVGB vertically, then horizontally: ceil averages at both steps.
        // DownscaleLAImage 5B6C00 interleaves the two MMX input groups:
        // its packed words are pair(0,1), pair(4,5), pair(2,3), pair(6,7).
        // Preserve this observable 0,2,1,3 output ordering in the LA fast path.
        const unsigned destination_x=channels==2 && rounded?
            ((x&~3u)|((x&1u)<<1)|((x&2u)>>1)):x;
        result[(std::size_t(y)*w+destination_x)*channels+c]=rounded?
            (((a+d+1)/2+(b+e+1)/2+1)/2):((a+b+d+e)/4);
    }
    return result;
}
float font_texture_load_bias(float sharpen) {
    if(!std::isfinite(sharpen)) throw std::invalid_argument("nonfinite font sharpening");
    const float bias=sharpen*-0.02;
    if(!std::isfinite(bias)) throw std::invalid_argument("font sharpening overflow");
    return bias;
}
TextureSampling texture_sampling(unsigned width,unsigned height,int quality,int mipmap_type,
    bool capability3,float resolution,float texture_sharpen,float font_load_bias) {
    if(!width || !height) throw std::invalid_argument("empty texture dimensions");
    for(float value:{resolution,texture_sharpen,font_load_bias})
        if(!std::isfinite(value)) throw std::invalid_argument("nonfinite texture sampling");
    TextureSampling state;
    switch(quality) {
        case 1:case 6:state.min_filter=state.mag_filter=0x2600;break;
        case 2:state.min_filter=state.mag_filter=0x2601;break;
        case 3:case 4:
            state.mag_filter=0x2601;
            state.min_filter=mipmap_type?0x2702:0x2703;
            state.mipmaps=true;break;
        default:throw std::invalid_argument("unresolved texture quality");
    }
    if(capability3 && quality==3) {
        unsigned levels=0;
        for(auto dimension=std::max(width,height)>>1;dimension;dimension>>=1) ++levels;
        state.max_level=levels;
        if(resolution>0) state.min_lod=float(levels)*resolution;
        if(font_load_bias!=0)
            state.max_lod=(1.0-font_load_bias/-0.02/100.0)*double(levels);
        else if(texture_sharpen>0)
            state.max_lod=(1.0-texture_sharpen)*double(levels);
    }
    if(!std::isfinite(state.min_lod) || !std::isfinite(state.max_lod))
        throw std::invalid_argument("texture LOD overflow");
    return state;
}
}
