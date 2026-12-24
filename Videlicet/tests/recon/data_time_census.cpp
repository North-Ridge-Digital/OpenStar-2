#include "videlicet/scene.hpp"
#include <iostream>
#include <map>
#include <sstream>

int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=2) return 2;
    unsigned scenes=0,bindings=0,consumers=0;
    std::map<std::string,unsigned> modes;
    const auto value=[](const scene::FunctionPlugin& p,const std::string& key) {
        for(const auto& parameter:p.parameters) if(parameter.name==key) {
            std::ostringstream out;
            std::visit([&](const auto& v) {if constexpr(requires {out<<v;}) out<<v;else out<<"<blob>";},parameter.value);
            return out.str();
        }
        return std::string("<absent>");
    };
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(entry.path().extension()!=".peak") continue;
        const auto file=peak::load(entry.path());const auto source=scene::read(file,peak::parse_tags(file.payload));
        ++scenes;
        for(std::size_t i=0;i<source.function_plugins.size();++i) {
            const auto& p=source.function_plugins[i];
            if(p.name!="DataTime") continue;
            ++bindings;
            std::cout<<"BINDING\t"<<entry.path().generic_string()<<"\tplugin="<<i<<"\towner="<<p.container.value_or(999999)<<'\n';
            for(const auto& parameter:p.parameters)
                std::cout<<"  "<<parameter.name<<'='<<value(p,parameter.name)<<'\n';
            const auto mode="scope="+value(p,"VarScope")+" machine="+value(p,"inputIsLocalTime")+
                " update="+value(p,"UpdateMode")+" resolution="+value(p,"Res");
            ++modes[mode];
            const auto prefix=value(p,"VarPrefix")+"_";
            for(std::size_t j=0;j<source.function_plugins.size();++j) {
                const auto& consumer=source.function_plugins[j];
                const auto field=value(consumer,"FieldName");
                if(!field.starts_with(prefix)) continue;
                ++consumers;
                std::cout<<"  CONSUMER\tplugin="<<j<<"\tkind="<<consumer.name<<"\tfield="<<field
                         <<"\towner="<<consumer.container.value_or(999999)<<'\n';
            }
        }
    }
    for(const auto& [mode,count]:modes) std::cout<<"MODE\t"<<mode<<"\t"<<count<<'\n';
    std::cout<<"scenes="<<scenes<<" bindings="<<bindings<<" same_scene_prefix_consumers="<<consumers<<'\n';
    return bindings?0:1;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
