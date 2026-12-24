#include "videlicet/scene.hpp"
#include <iostream>
// Authored scaling evidence only: no claim about undecoded rotation channels.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=2) throw std::runtime_error("scale_inventory <scene.peak>");
        const auto file=peak::load(argv[1]);const auto source=scene::read(file,peak::parse_tags(file.payload));
        std::size_t channels=0,keys=0;
        for(std::size_t i=0;i<source.containers.size();++i)
            for(const auto& channel:source.containers[i].channels) if(channel.property==3 && !channel.keys.empty()) {
                ++channels;keys+=channel.keys.size();
                std::cout<<"container="<<i<<" name="<<source.containers[i].name<<" ancestry=";
                auto parent=source.containers[i].parent;
                for(std::size_t n=0;parent && n<source.containers.size();++n) {
                    std::cout<<source.containers.at(*parent).name<<'/';parent=source.containers[*parent].parent;
                }
                std::cout<<'\n';
                for(const auto& key:channel.keys) {
                    std::cout<<"  seconds="<<key.time<<" scale=";
                    for(float v:key.value) std::cout<<v<<',';
                    std::cout<<'\n';
                }
            }
        std::cout<<"keyed_scale_channels="<<channels<<" keys="<<keys<<'\n';
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
