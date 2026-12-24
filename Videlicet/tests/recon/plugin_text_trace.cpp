#include "videlicet/runtime.hpp"
#include <iostream>
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=2) return 2;
    unsigned scenes=0,parameters=0;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(entry.path().extension()!=".peak") continue;
        const auto file=peak::load(entry.path());
        runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
        ++scenes;unsigned count=0;
        for(std::size_t i=0;i<instance.source().function_plugins.size();++i) {
            const auto& plugin=instance.source().function_plugins[i];
            for(const auto& p:plugin.parameters) {
                if(p.type!=11 || !std::holds_alternative<std::string>(p.value)) continue;
                const auto original=std::get<std::string>(p.value);
                const auto visible=plugin.container && instance.source().containers[*plugin.container].text_state
                    ?std::optional<std::string>(instance.text(*plugin.container)):std::nullopt;
                if(instance.function_multiline(i,p.name)!=original) throw std::runtime_error("saved multiline mismatch");
                instance.set_function_multiline(i,p.name,"MiXeD\r\nText\t");
                if(instance.function_multiline(i,p.name)!="MiXeD\r\nText\t" || instance.function_string(i,p.name))
                    throw std::runtime_error("typed multiline override failed");
                if(std::get<std::string>(p.value)!=original) throw std::runtime_error("authored text mutated");
                if(visible && instance.text(*plugin.container)!=*visible) throw std::runtime_error("raw storage changed geometry");
                instance.set_function_multiline(i,p.name,original);++count;++parameters;
            }
        }
        std::cout<<entry.path().generic_string()<<"\tparameters="<<count<<'\n';
    }
    std::cout<<"scenes="<<scenes<<" parameters="<<parameters<<'\n';
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
