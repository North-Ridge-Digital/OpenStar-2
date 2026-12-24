#include "videlicet/scene.hpp"
#include <iostream>
#include <map>
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=2) return 2;
    std::map<std::string,unsigned> counts;
    const auto string=[](const scene::FunctionPlugin& p,std::string_view name) {
        for(const auto& v:p.parameters) if(v.name==name) if(const auto s=std::get_if<std::string>(&v.value)) return *s;
        return std::string{};
    };
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) if(entry.path().extension()==".peak") {
        const auto file=peak::load(entry.path());const auto source=scene::read(file,peak::parse_tags(file.payload));
        for(const auto& p:source.function_plugins) if(p.name=="DateTimeFormatter")
            ++counts["FORMAT "+string(p,"InputStringFormat")+" -> "+string(p,"OutputFormatStr")];
        for(const auto& p:source.function_plugins) if(p.name=="DataParameter") {
            const auto target=string(p,"functionName"),param=string(p,"paramName");
            std::cout<<"SCENE\t"<<entry.path().generic_string()<<"\t"<<target<<'/'<<param<<'\n';
            unsigned matches=0;std::string types;
            for(const auto& f:source.function_plugins) if(f.container==p.container && f.name==target) {
                ++matches;for(const auto& v:f.parameters) if(v.name==param) types+=std::to_string(v.type)+",";
            }
            ++counts[target+"/"+param+" matches="+std::to_string(matches)+" types="+types];
        }
    }
    for(const auto& [target,n]:counts) std::cout<<n<<'\t'<<target<<'\n';
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
