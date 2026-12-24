#include "videlicet/image_clip_mips.hpp"
#include <algorithm>
#include <stdexcept>

namespace videlicet::runtime::image_clip {
namespace {
PictureData resample(const PictureData& base,unsigned w,unsigned h) {
    const auto format=base.format();
    if(format!=0x1906 && format!=0x1909 && format!=0x190a && format!=0x1907 && format!=0x1908)
        throw std::invalid_argument("unreconstructed imageClip mip format");
    if(!base.width() || !base.height() || base.width()>8192 || base.height()>8192)
        throw std::invalid_argument("imageClip mip extent outside supported range");
    const auto channels=PictureData::pixel_size(format);
        const auto& source=base;const unsigned sw=source.width(),sh=source.height();
        const auto pixels=source.pixels();
        std::vector<std::uint8_t> bytes(std::size_t(w)*h*channels);
        // 10001EC0: center-aligned coordinates, stored float ratios/positions
        // and horizontal intermediates, truncation (not rounding) to bytes.
        const float rx=float(sw)/float(w),ry=float(sh)/float(h);
        for(unsigned y=0;y<h;++y) {
            const float sy=float((double(y)+0.5)*ry-0.5);
            const auto y0=unsigned(int(sy)),y1=std::min(y0+1,sh-1);const float fy=sy-float(y0);
            for(unsigned x=0;x<w;++x) {
                const float sx=float((double(x)+0.5)*rx-0.5);
                const auto x0=unsigned(int(sx)),x1=std::min(x0+1,sw-1);const float fx=sx-float(x0);
                for(unsigned c=0;c<channels;++c) {
                    const auto at=[&](unsigned px,unsigned py){return pixels[(std::size_t(py)*sw+px)*channels+c];};
                    const float top=float(double(at(x0,y0))*(1.0-fx)+double(at(x1,y0))*fx);
                    const float bottom=float(double(at(x0,y1))*(1.0-fx)+double(at(x1,y1))*fx);
                    // Enlargement extrapolates at the lower border; native
                    // FISTP then low-byte store wraps values outside 0..255.
                    bytes[(std::size_t(y)*w+x)*channels+c]=std::uint8_t(int(double(top)*(1.0-fy)+double(bottom)*fy));
                }
            }
        }
        PictureData mip;mip.set_format(format);mip.set_size(w,h);mip.write(bytes);return mip;
}
}
PictureData resize_pixels(const PictureData& source,unsigned width,unsigned height) {
    if(source.format()<0x1906 || source.format()>0x190a || !source.width() || !source.height() ||
       source.width()>8192 || source.height()>8192)throw std::invalid_argument("invalid ordinary imageClip resize source");
    if(width==source.width() && height==source.height()) {
        PictureData copy;copy.set_format(source.format());copy.set_size(width,height);copy.write(source.pixels());return copy;
    }
    if(!width || !height || width>2048 || height>2048)throw std::out_of_range("imageClip resize target outside 1..2048");
    return resample(source,width,height);
}
std::vector<PictureData> generate_mips(const PictureData& base) {
    std::vector<PictureData> result;
    result.push_back(resize_pixels(base,base.width(),base.height()));
    while(result.back().width()/2>=8 && result.back().height()/2>=8)
        result.push_back(resample(result.back(),result.back().width()/2,result.back().height()/2));
    return result;
}
}
