#include "videlicet/scene.hpp"
#include <iostream>
#include <type_traits>
int main(int argc,char** argv) {
    using namespace videlicet;
    if(argc!=2 && argc!=3) return 2;
    const auto file=peak::load(argv[1]);const auto scene=scene::read(file,peak::parse_tags(file.payload));
    for(std::size_t i=0;i<scene.function_plugins.size();++i) {
        const auto& p=scene.function_plugins[i];
        for(const auto& lane:p.parameter_channels) for(const auto& key:lane.channel.keys) {
            std::cout<<"function="<<p.name<<" owner="<<p.container.value_or(999999)<<" lane="<<lane.name
                     <<" kind="<<unsigned(lane.kind)<<" key="<<key.name<<" t="<<key.time<<" value=";
            for(auto value:key.value) std::cout<<value<<',';
            std::cout<<'\n';
        }
        if(!(argc==3 && std::string(argv[2])=="--all") && p.name!=(argc==3?argv[2]:"DataKeyFrame")) continue;
        std::cout<<p.name<<" #"<<i<<" owner="<<p.container.value_or(999999)<<'\n';
        for(const auto& parameter:p.parameters) {
            std::cout<<"  "<<parameter.name<<"=";
            std::visit([](const auto& v) {if constexpr(requires {std::cout<<v;}) std::cout<<v;else std::cout<<"<blob/unset>";},parameter.value);
            std::cout<<'\n';
        }
    }
    if(argc==3) return 0;
    for(std::size_t i=0;i<scene.containers.size();++i) {
        const auto& c=scene.containers[i];
        std::cout<<"container="<<i<<" name="<<c.name<<" parent="<<c.parent.value_or(999999)<<'\n';
        std::cout<<"  geometry="<<c.geometry_kind.value_or(0)<<" plugins=";
        for(const auto& name:c.plugin_names) std::cout<<name<<',';
        std::cout<<'\n';
        for(const auto& lane:c.channels) for(const auto& key:lane.keys) {
            std::cout<<"  transform="<<unsigned(lane.property)<<" key="<<key.name<<" t="<<key.time<<" value=";
            for(auto value:key.value) std::cout<<value<<',';
            std::cout<<'\n';
        }
    }
}
