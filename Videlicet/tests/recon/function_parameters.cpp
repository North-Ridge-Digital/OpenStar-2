#include "videlicet/scene.hpp"
#include <iostream>
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    const auto file=videlicet::peak::load(argv[1]);
    auto s=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
    for(const auto& p:s.function_plugins) {
        std::cout<<p.name<<" owner="<<(p.container?std::to_string(*p.container):"scene")<<" flag="<<int(p.stored_flag)<<" animated="<<p.has_animation<<'\n';
        for(const auto& v:p.parameters) {
            std::cout<<"  "<<v.name<<" type="<<v.type<<" value=";
            std::visit([](const auto& x){if constexpr(requires {std::cout<<x;}) std::cout<<x;else std::cout<<"<opaque>";},v.value);
            std::cout<<'\n';
        }
        for(const auto& lane:p.parameter_channels) {
            std::cout<<"  channel "<<lane.name<<" kind="<<int(lane.kind)<<" loop="<<lane.channel.loop<<" swing="<<lane.channel.swing<<'\n';
            for(const auto& key:lane.channel.keys) {
                std::cout<<"    time="<<key.time<<" values=";
                for(auto value:key.value) std::cout<<value<<',';
                std::cout<<" easing="<<key.has_easing<<" speed="<<int(key.speed_enabled)
                         <<" left="<<key.shape.left_angle<<','<<key.shape.left_weight<<','<<key.shape.left_mode
                         <<" right="<<key.shape.right_angle<<','<<key.shape.right_weight<<','<<key.shape.right_mode;
                std::cout<<'\n';
            }
        }
    }
}
