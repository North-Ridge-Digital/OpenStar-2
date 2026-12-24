#include "videlicet/image_clip_crop.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>
namespace videlicet::runtime::image_clip {
CropRect crop_rect(unsigned width,unsigned height,CropOptions o) {
    if(!width || !height || width>8192 || height>8192)throw std::invalid_argument("invalid imageClip crop dimensions");
    for(float value:{o.left,o.right,o.bottom,o.top})
        if(!std::isfinite(value) || value<0 || value>100)throw std::invalid_argument("imageClip crop outside supported percentage range");
    if(o.left==0 && o.bottom==0 && o.right==100 && o.top==100)return {0,0,width,height};
    CropRect r{unsigned(double(o.left)/100*width),unsigned(double(o.bottom)/100*height),
               unsigned(double(o.right)/100*width),unsigned(double(o.top)/100*height)};
    if(r.left>=r.right || r.bottom>=r.top)throw std::invalid_argument("empty imageClip crop");
    r.right-=(r.right-r.left)%4;r.top-=(r.top-r.bottom)%4;
    if(r.left==r.right || r.bottom==r.top)throw std::invalid_argument("imageClip crop collapsed after four-pixel alignment");
    return r;
}
PictureData crop_pixels(const PictureData& source,CropRect r) {
    if(r.left>=r.right || r.bottom>=r.top || r.right>source.width() || r.top>source.height())
        throw std::invalid_argument("imageClip crop outside source");
    const auto format=source.format();
    if(format<0x1906 || format>0x190a)throw std::invalid_argument("unreconstructed imageClip crop format");
    const auto input=source.pixels();const auto channels=PictureData::pixel_size(format);
    const auto width=r.right-r.left,height=r.top-r.bottom;
    std::vector<std::uint8_t> output(std::size_t(width)*height*channels);
    for(unsigned y=0;y<height;++y) {
        const auto offset=(std::size_t(y+r.bottom)*source.width()+r.left)*channels;
        std::copy_n(input.begin()+offset,std::size_t(width)*channels,output.begin()+std::size_t(y)*width*channels);
    }
    PictureData result;result.set_format(format);result.set_size(width,height);result.write(output);return result;
}
}
