#include "videlicet/scene.hpp"
#include <filesystem>
#include <iostream>
#include <map>
#include <set>

int main(int argc,char** argv) {
    if(argc!=2) return 2;
    std::map<unsigned,unsigned> qualities,types;
    std::map<float,unsigned> resolution_values;
    std::map<unsigned,unsigned> combinations;
    unsigned secondary=0,blend=0;
    unsigned scenes=0,textures=0,resolutions=0,sharpens=0,conflicts=0;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
        const auto file=videlicet::peak::load(entry.path());
        if(file.header.kind!="Peak_Scene") continue;
        const auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
        ++scenes;
        std::map<std::string,std::set<unsigned>> image_qualities;
        for(const auto& c:scene.containers) {
            if(!c.texture_state) continue;
            const auto& s=*c.texture_state;++textures;++qualities[s.quality];++types[s.resolution_type];
            resolutions+=s.resolution!=0;sharpens+=s.sharpen!=0;
            ++resolution_values[s.resolution];
            ++combinations[s.combine];secondary+=!s.secondary_image.empty();blend+=s.blend_factor!=1;
            if(!s.secondary_image.empty()) std::cout<<"secondary "<<entry.path()<<' '<<c.name<<' '<<s.secondary_image<<'\n';
            for(const auto& ref:c.texture_refs) if(!ref.empty()) image_qualities[ref].insert(s.quality);
        }
        for(const auto& [ref,values]:image_qualities) if(values.size()>1) {
            ++conflicts;std::cout<<"conflict "<<entry.path()<<' '<<ref;
            for(auto value:values) std::cout<<' '<<value;
            std::cout<<'\n';
        }
    }
    std::cout<<"scenes="<<scenes<<" textures="<<textures<<" nonzero_resolution="<<resolutions
             <<" nonzero_sharpen="<<sharpens<<" shared_image_quality_conflicts="<<conflicts<<'\n';
    for(auto [value,count]:qualities) std::cout<<"quality="<<value<<" count="<<count<<'\n';
    for(auto [value,count]:types) std::cout<<"resolution_type="<<value<<" count="<<count<<'\n';
    for(auto [value,count]:resolution_values) std::cout<<"resolution="<<value<<" count="<<count<<'\n';
    std::cout<<"secondary_images="<<secondary<<" nondefault_blend="<<blend<<'\n';
    for(auto [value,count]:combinations) std::cout<<"combine="<<value<<" count="<<count<<'\n';
}
