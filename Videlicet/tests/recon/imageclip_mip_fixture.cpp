#include "videlicet/image_clip_mips.hpp"
#include <fstream>
#include <iostream>
#include <array>
int main(int argc,char** argv) {try {
    if(argc!=2)throw std::runtime_error("imageclip_mip_fixture <output>");
    std::ofstream out(argv[1],std::ios::binary);unsigned cases=0;
    auto integer=[&](std::uint32_t n){for(unsigned i=0;i<4;++i)out.put(char(n>>(i*8)));};
    for(unsigned format:{0x1909u,0x190au,0x1907u,0x1908u})
    for(const auto size:{std::array{16u,16u},std::array{17u,19u},std::array{31u,33u},std::array{64u,32u},std::array{127u,65u}})
    for(unsigned pattern=0;pattern<4;++pattern) {
        videlicet::runtime::PictureData base;base.set_format(format);base.set_size(size[0],size[1]);
        const unsigned channels=base.pixel_size(format);std::vector<std::uint8_t> bytes(size[0]*size[1]*channels);
        std::uint32_t seed=0xabcdef01;
        for(unsigned i=0;i<bytes.size();++i) {
            seed=1664525u*seed+1013904223u;
            bytes[i]=pattern==0?std::uint8_t(seed>>24):pattern==1?std::uint8_t(i):pattern==2?std::uint8_t(i%2?255:0):57;
        }
        base.write(bytes);const auto chain=videlicet::runtime::image_clip::generate_mips(base);
        for(const auto target:{std::array{size[0]+7,size[1]+5},std::array{size[0]*2,size[1]*2},std::array{7u,9u}}) {
            const auto resized=videlicet::runtime::image_clip::resize_pixels(base,target[0],target[1]);
            integer(channels);integer(base.width());integer(base.height());integer(target[0]);integer(target[1]);
            out.write(reinterpret_cast<const char*>(base.pixels().data()),base.pixels().size());
            out.write(reinterpret_cast<const char*>(resized.pixels().data()),resized.pixels().size());++cases;
        }
        for(unsigned level=1;level<chain.size();++level) {
            const auto& src=chain[level-1];const auto& dst=chain[level];
            integer(channels);integer(src.width());integer(src.height());integer(dst.width());integer(dst.height());
            out.write(reinterpret_cast<const char*>(src.pixels().data()),src.pixels().size());
            out.write(reinterpret_cast<const char*>(dst.pixels().data()),dst.pixels().size());++cases;
        }
    }
    if(!out)throw std::runtime_error("fixture write failed");std::cout<<"cases="<<cases<<'\n';
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
