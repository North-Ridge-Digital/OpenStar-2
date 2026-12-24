#include "videlicet/scene.hpp"
#include <filesystem>
#include <iostream>
#include <map>
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    try {
        std::map<std::string,unsigned> references;unsigned scenes=0,embedded=0,alphas=0,active_alphas=0,animated_alphas=0;
        for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
            if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
            const auto file=videlicet::peak::load(entry.path());
            if(file.header.kind!="Peak_Scene") continue;
            ++scenes;
            const auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
            for(const auto& node:scene.containers) {
                if(node.material_reference) ++references[*node.material_reference];
                if(node.material_state) ++embedded;
                if(node.transform.alpha) {++alphas;if(node.alpha_active) ++active_alphas;if(node.alpha_animated) ++animated_alphas;}
            }
        }
        std::cout<<"scenes="<<scenes<<" embedded="<<embedded<<" unique_shared="<<references.size()<<'\n';
        std::cout<<"alpha_objects="<<alphas<<" active="<<active_alphas<<" animated="<<animated_alphas<<'\n';
        for(const auto& [name,count]:references) std::cout<<count<<'\t'<<name<<'\n';
    }catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
