// Optional local evidence probe, not a product dependency. Compile with:
// g++ -std=c++20 -fpermissive -Itests/recon/geometry_capture -Iinclude
//   tests/recon/rectangle_reference.cpp build/libvidelicet_render.a
//   -o build/recon/rectangle_reference.exe
// Requires the user's original installed source at the path below.
#include "G:/viz/plugin/Src/Rectangle.cc"
#include "videlicet/geometry.hpp"
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <stdexcept>

int main() {
    try {
        unsigned cases=0;std::size_t vertices=0;
        for(int steps:{1,2,3,10}) for(int corners:{0,1,4,20})
        for(float bevel:{0.0f,10.0f,50.0f}) for(unsigned lod=0;lod<6;++lod) for(int colored:{0,1})
        for(const auto dimensions:std::vector<std::array<float,2>>{{100,100},{20,60},{0,0},{73.25f,129.75f},
                {2000,108.5f},{4000,2000},{-5,60},{60,-5}}) {
            PLUGIN_DATA data{steps,bevel,dimensions[0],dimensions[1],corners,colored,0x173d719b,0x3581d913,0x674bc53b,0xfba79d57};
            PLUGIN_NEW_GEOM(&data,lod);
            const auto actual=videlicet::geometry::rectangle({{"Tesselation",float(steps)},{"corners",float(corners)},
                {"bevel",bevel},{"width",dimensions[0]},{"height",dimensions[1]},{"use_vertexcolors",float(colored)}},lod,
                {{"upperleft",data.clrUprLeft},{"lowerleft",data.clrLwrLeft},{"upperright",data.clrUprRight},{"lowerright",data.clrLwrRight}});
            if(actual.primitives.size()!=capture::batches.size() || actual.outlines!=capture::outlines)
                throw std::runtime_error("batch count or exact outline mismatch at case "+std::to_string(cases));
            for(std::size_t b=0;b<actual.primitives.size();++b) {
                const auto& got=actual.primitives[b];const auto& expected=capture::batches[b];
                if(got.mode!=expected.mode || got.vertices!=expected.vertices || got.texcoords.size()!=expected.uv.size())
                    throw std::runtime_error("exact primitive mismatch at case "+std::to_string(cases));
                for(std::size_t i=0;i<got.texcoords.size();++i) for(unsigned k=0;k<2;++k) {
                    const auto packed=static_cast<std::int16_t>(std::clamp(expected.uv[i][k],0.0f,1.0f)*32767);
                    if(got.texcoords[i][k]!=packed) throw std::runtime_error("UV mismatch at case "+std::to_string(cases));
                }
                if(got.colors.size()!=expected.colors.size()) throw std::runtime_error("color count differs");
                for(std::size_t i=0;i<got.colors.size();++i) for(unsigned k=0;k<4;++k)
                    if(got.colors[i][k]!=static_cast<std::uint8_t>(expected.colors[i]>>(8*k)))
                        throw std::runtime_error("color byte mismatch at case "+std::to_string(cases));
                vertices+=got.vertices.size();
            }
            ++cases;
        }
        std::cout<<cases<<" source-capture cases passed; "<<vertices<<" vertices matched exactly\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
