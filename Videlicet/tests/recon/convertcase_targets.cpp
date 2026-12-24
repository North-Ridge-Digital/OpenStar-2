#include "videlicet/scene.hpp"
#include <iostream>
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=2) return 2;
    unsigned total=0,write=0;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(entry.path().extension()!=".peak") continue;
        const auto file=peak::load(entry.path());const auto source=scene::read(file,peak::parse_tags(file.payload));
        for(const auto& plugin:source.function_plugins) if(plugin.name=="ConvertCase") {
            ++total;bool tfx=false;
            for(const auto& p:source.function_plugins) if(p.container==plugin.container && p.name=="TFxWrite") tfx=true;
            write+=tfx;
            std::cout<<entry.path().generic_string()<<"\towner="<<plugin.container.value_or(999999)
                     <<"\ttarget="<<(tfx?"TFxWrite.Text":"GEOM.TEXT")<<'\n';
            for(const auto& p:plugin.parameters) {
                std::cout<<"PARAM\t"<<p.name<<"\ttype="<<p.type;
                if(const auto v=std::get_if<std::uint32_t>(&p.value)) std::cout<<"\tvalue="<<*v;
                std::cout<<'\n';
            }
        }
    }
    std::cout<<"plugins="<<total<<" tfxwrite="<<write<<'\n';
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
