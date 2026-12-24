#include "videlicet/scene.hpp"
#include <filesystem>
#include <iostream>
#include <map>
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    std::map<std::pair<int,unsigned>,unsigned> modes;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
        const auto file=videlicet::peak::load(entry.path());if(file.header.kind!="Peak_Scene") continue;
        const auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
        std::vector<const videlicet::scene::Container*> textures(scene.containers.size());
        for(std::size_t i=0;i<scene.containers.size();++i) {
            const auto& c=scene.containers[i];
            textures[i]=c.texture_active?&c:c.parent?textures[*c.parent]:nullptr;
            const auto* texture=textures[i];
            if(!c.text_state || !texture || texture->texture_refs.empty()) continue;
            const auto mapping=texture->texture_state.value_or(videlicet::scene::Container::TextureState{});
            ++modes[{c.text_state->font_style,mapping.type}];
            std::cout<<entry.path()<<' '<<c.name<<" style="<<c.text_state->font_style<<" mapping="<<mapping.type
                     <<" shadow="<<c.text_state->drop_shadow<<" soft="<<c.text_state->use_soft_shadow<<'\n';
        }
    }
    for(auto [key,n]:modes) std::cout<<"style="<<key.first<<" mapping="<<key.second<<" objects="<<n<<'\n';
}
