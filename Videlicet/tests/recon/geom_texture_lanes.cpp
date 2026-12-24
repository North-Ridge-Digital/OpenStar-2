// Dumps the keyed texture lanes of a Peak_Geom group geometry (icon animations).
#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include <iostream>
int main(int argc,char** argv) {
    if(argc<2) return 2;
    const auto file=videlicet::peak::load(argv[1]);
    const auto scene=videlicet::scene::read_group_geometry(file,videlicet::peak::parse_tags(file.payload));
    for(std::size_t i=0;i<scene.containers.size();++i) {
        const auto& c=scene.containers[i];
        for(const auto& lane:c.texture_channels) {
            std::cout<<"container "<<i<<" '"<<c.name<<"' lane prop="<<int(lane.property)<<" keys="<<lane.keys.size()
                     <<" loop="<<lane.loop<<" swing="<<lane.swing<<" count="<<lane.loop_count<<"\n";
            for(std::size_t k=0;k<lane.keys.size() && k<40;++k) {
                const auto& key=lane.keys[k];
                std::cout<<"   t="<<key.time<<" v="<<(key.value.empty()?0.f:key.value[0])
                         <<" lm="<<key.shape.left_mode<<" rm="<<key.shape.right_mode<<" la="<<key.shape.left_angle<<" ra="<<key.shape.right_angle
                         <<" lw="<<key.shape.left_weight<<" rw="<<key.shape.right_weight<<" ease="<<key.has_easing<<"\n";
            }
        }
    }
}
