#include "videlicet/runtime.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>

// Corpus robustness check, not an original-engine numeric oracle.
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    std::size_t scenes=0,tracks=0,keys=0,closed=0,samples=0,speed_keys=0,failures=0;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
        try {
            const auto file=videlicet::peak::load(entry.path());
            if(file.header.kind!="Peak_Scene") continue;
            const auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));++scenes;
            for(const auto& node:scene.containers) for(const auto& channel:node.channels) {
                if(channel.property<1 || channel.property>4 || channel.keys.empty()) continue;
                ++tracks;keys+=channel.keys.size();
                std::vector<std::vector<float>> points;
                for(const auto& key:channel.keys) {
                    speed_keys+=key.speed_enabled!=0;
                    if(points.empty() || points.back()!=key.value) points.push_back(key.value);
                }
                closed+=points.size()>3 && points.front()==points.back();
                const videlicet::runtime::PositionTrack track(channel);
                const auto sample=[&](double t) {
                    const auto result=track.sample(t);++samples;
                    if(result && !std::all_of(result->begin(),result->end(),[](double v){return std::isfinite(v);}))
                        throw std::runtime_error("nonfinite position sample");
                    if(result && !std::all_of(result->begin(),result->end(),[](double v){return v==double(float(v));}))
                        throw std::runtime_error("position sample bypassed original float storage");
                };
                // Reverse order also checks that stateless seeks remain valid.
                for(std::size_t i=channel.keys.size();i-->0;) {
                    const double time=channel.keys[i].time;
                    for(double offset:{-0.01,0.0,0.01}) sample(time+offset);
                    if(i) for(double fraction:{0.1,0.25,0.5,0.75,0.9})
                        sample(channel.keys[i-1].time+(time-channel.keys[i-1].time)*fraction);
                }
            }
        } catch(const std::exception& e) {++failures;std::cerr<<entry.path()<<": "<<e.what()<<'\n';}
    }
    std::cout<<"scenes="<<scenes<<" tracks="<<tracks<<" keys="<<keys<<" closed="<<closed
             <<" speed_keys="<<speed_keys<<" samples="<<samples<<" failures="<<failures<<'\n';
    return failures?1:0;
}
