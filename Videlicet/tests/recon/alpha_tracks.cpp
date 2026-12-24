#include "videlicet/runtime.hpp"
#include <filesystem>
#include <iostream>
#include <cmath>
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    unsigned scenes=0,tracks=0,keys=0,failures=0;std::size_t samples=0;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
        try {
            const auto file=videlicet::peak::load(entry.path());if(file.header.kind!="Peak_Scene") continue;
            auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));++scenes;
            for(const auto& node:scene.containers) for(const auto& channel:node.channels) if(channel.property==5) {
                ++tracks;keys+=channel.keys.size();videlicet::runtime::FloatTrack track(channel);
                for(const auto& key:channel.keys) for(double offset:{-0.01,0.0,0.01}) {
                    const auto value=track.sample(key.time+offset);++samples;
                    if(value && !std::isfinite(*value)) throw std::runtime_error("nonfinite scalar sample");
                }
            }
            videlicet::runtime::Instance instance(std::move(scene));
            for(double time:{0.0,0.1,1.0,5.0}) instance.seek(time);
        } catch(const std::exception& e) {++failures;std::cerr<<entry.path()<<": "<<e.what()<<'\n';}
    }
    std::cout<<"scenes="<<scenes<<" tracks="<<tracks<<" keys="<<keys<<" samples="<<samples<<" failures="<<failures<<'\n';
    return failures?1:0;
}
