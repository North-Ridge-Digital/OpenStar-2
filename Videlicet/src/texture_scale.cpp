#include "videlicet/texture.hpp"
#include <stdexcept>
namespace videlicet::render {
std::vector<std::uint8_t> texture_scale_native(unsigned width,unsigned height,unsigned format,
    std::span<const std::uint8_t> pixels,unsigned output_width,unsigned output_height) {
    const unsigned channels=format==0x1906 || format==0x1909?1:format==0x190a?2:format==0x1907?3:format==0x1908?4:0;
    if(!channels || !width || !height || !output_width || !output_height ||
       width>8192 || height>8192 || output_width>8192 || output_height>8192 ||
       std::uint64_t(width)*height*channels!=pixels.size())throw std::invalid_argument("invalid native resample input");
    const float sx=float(width)/float(output_width),sy=float(height)/float(output_height);
    std::vector<std::uint8_t> output(std::size_t(output_width)*output_height*channels);
    for(unsigned y=0;y<output_height;++y) {
        const float sample_y=(double(float(y))+0.5)*sy-0.5;
        const int iy=int(sample_y);const float fy=sample_y-float(iy);
        const int next_y=iy>=int(height)-1?iy:iy+1;
        for(unsigned x=0;x<output_width;++x) {
            const float sample_x=(double(float(x))+0.5)*sx-0.5;
            const int ix=int(sample_x);const float fx=sample_x-float(ix);
            const int next_x=ix>=int(width)-1?ix:ix+1;
            if(ix<0 || iy<0 || next_x>=int(width) || next_y>=int(height))throw std::runtime_error("native resample source outside extent");
            const auto at=[&](int xx,int yy,unsigned c){return pixels[(std::size_t(yy)*width+xx)*channels+c];};
            for(unsigned c=0;c<channels;++c) {
                const float top=double(at(ix,iy,c))*(1.0-fx)+double(at(next_x,iy,c))*fx;
                const float bottom=double(at(ix,next_y,c))*(1.0-fx)+double(at(next_x,next_y,c))*fx;
                const float lower=bottom*fy;
                const int value=int(double(lower)+double(top)*(1.0-fy));
                output[(std::size_t(y)*output_width+x)*channels+c]=static_cast<std::uint8_t>(value);
            }
        }
    }
    return output;
}
}
