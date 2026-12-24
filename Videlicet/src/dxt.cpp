#include "videlicet/dxt.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>
#include <stdexcept>
namespace videlicet::runtime {
std::vector<std::uint8_t> compress_picture_dxt(std::span<const std::uint8_t> rgba,unsigned width,unsigned height,unsigned mode) {
    const auto area=std::uint64_t(width)*height;
    if((mode!=1 && mode!=3) || !width || !height || width%4 || height%4 ||
       area>std::uint64_t(std::numeric_limits<std::int32_t>::max())/4 || rgba.size()!=area*4)
        throw std::invalid_argument("invalid native DXT input dimensions/format/mode");
    std::vector<std::uint8_t> out;out.reserve(std::size_t(area)/(mode==1?2:1));
    const auto emit=[&](std::uint64_t value,unsigned bytes) {for(unsigned i=0;i<bytes;++i) out.push_back(std::uint8_t(value>>(8*i)));};
    for(unsigned y=0;y<height;y+=4) for(unsigned x=0;x<width;x+=4) {
        std::array<std::array<int,4>,16> pixels;
        std::array<int,4> lo{255,255,255,255},hi{};
        for(unsigned j=0;j<4;++j) for(unsigned i=0;i<4;++i) for(unsigned c=0;c<4;++c) {
            const auto value=rgba[(std::size_t(y+j)*width+x+i)*4+c];
            pixels[j*4+i][c]=value;lo[c]=std::min(lo[c],int(value));hi[c]=std::max(hi[c],int(value));
        }
        for(unsigned c=0;c<4;++c) {const auto inset=(hi[c]-lo[c])>>4;lo[c]+=inset;hi[c]-=inset;}
        if(mode==3) {
            emit(hi[3],1);emit(lo[3],1);
            std::uint64_t indices=0;const int bias=(hi[3]-lo[3])/14;
            for(unsigned i=0;i<16;++i) {
                unsigned count=(lo[3]+bias>=pixels[i][3])+1;
                for(int k=1;k<=6;++k) count+=(bias+((7-k)*hi[3]+k*lo[3])/7>=pixels[i][3]);
                const unsigned v=count&7,index=v^(v<2);
                indices|=std::uint64_t(index)<<(3*i);
            }
            emit(indices,6);
        }
        const auto rgb565=[](const auto& color) {return (color[0]>>3)<<11 | (color[1]>>2)<<5 | (color[2]>>3);};
        emit(rgb565(hi),2);emit(rgb565(lo),2);
        std::array<std::array<int,3>,4> colors{};
        for(unsigned c=0;c<3;++c) {
            const int mask=c==1?0xfc:0xf8,shift=c==1?6:5;
            colors[0][c]=(hi[c]&mask)|(hi[c]>>shift);
            colors[1][c]=(lo[c]&mask)|(lo[c]>>shift);
            colors[2][c]=(2*colors[0][c]+colors[1][c])/3;
            colors[3][c]=(colors[0][c]+2*colors[1][c])/3;
        }
        std::uint32_t indices=0;
        for(unsigned i=0;i<16;++i) {
            std::array<int,4> d{};
            for(unsigned k=0;k<4;++k) for(unsigned c=0;c<3;++c) d[k]+=std::abs(colors[k][c]-pixels[i][c]);
            // Native comparison network, including ties; not generic argmin.
            const unsigned index=(d[0]>d[3] && d[2]>d[3]) |
                (2u*((d[0]>d[3] && d[1]>d[3]) || (d[0]>d[2] && d[1]>d[2])));
            indices|=index<<(2*i);
        }
        emit(indices,4);
    }
    return out;
}
}
