#include "videlicet/runtime.hpp"
#include <iostream>
#include <cmath>
// Runtime poses only, no DataPool/controller callbacks or visual-parity claim.
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=2) return 2;
    const auto file=peak::load(argv[1]);runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
    instance.configure_playback(1.0/30);
    for(double time:{0.0,0.5,2.5,0.0}) {
        instance.seek_stage(time);
        for(std::size_t i=0;i<instance.source().function_plugins.size();++i)
            for(const auto& lane:instance.source().function_plugins[i].parameter_channels) if(lane.kind==3) {
                const auto value=instance.function_float(i,lane.name);
                if(!value || !std::isfinite(*value)) throw std::runtime_error("missing/nonfinite scalar value");
                std::cout<<"time="<<time<<" plugin="<<i<<" parameter="<<lane.name<<" value="<<*value<<" keys=";
                for(const auto& key:lane.channel.keys) std::cout<<key.time<<',';
                std::cout<<'\n';
            }
    }
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
