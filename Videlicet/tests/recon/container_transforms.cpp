// Dumps every container's static transform, text state summary and per-character properties.
#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include <iostream>
int main(int argc,char** argv) {
    if(argc<2) return 2;
    const auto file=videlicet::peak::load(argv[1]);
    const auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
    const auto v=[](const std::optional<videlicet::scene::Vec3>& x) {
        if(!x) return std::string("-");
        return std::to_string(x->x)+","+std::to_string(x->y)+","+std::to_string(x->z);
    };
    for(std::size_t i=0;i<scene.containers.size();++i) {
        const auto& c=scene.containers[i];
        std::cout<<i<<" '"<<c.name<<"' pos="<<v(c.transform.position)<<" rot="<<v(c.transform.rotation)<<" scl="<<v(c.transform.scaling);
        if(c.text_state) {
            std::cout<<" text='"<<c.text_state->text<<"' cprops="<<c.text_state->character_properties.size();
            for(std::size_t k=0;k<c.text_state->character_properties.size() && k<6;++k) {
                const auto& p=c.text_state->character_properties[k];
                std::cout<<" [a="<<p.alpha<<"("<<p.use_alpha<<") rot="<<p.rotation.x<<","<<p.rotation.y<<","<<p.rotation.z<<"("<<p.use_rotation
                         <<") scl="<<p.scaling.x<<","<<p.scaling.y<<","<<p.scaling.z<<"("<<p.use_scaling<<")]";
            }
        }
        std::cout<<"\n";
    }
}
