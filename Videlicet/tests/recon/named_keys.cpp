#include "videlicet/scene.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/event_section.hpp"
#include <iostream>
// Read-only named-key inventory for DataKeyTime reconstruction.
int main(int argc,char** argv) {
    try {
        if(argc!=2) return 2;
        const auto file=videlicet::peak::load(argv[1]);
        const auto tags=videlicet::peak::parse_tags(file.payload);
        for(std::size_t i=0;i<tags.nodes.size();++i) {
            const auto& n=tags.nodes[i];
            if(n.group!=0x0c || n.subtype!=0x1f || n.raw.empty()) continue;
            std::cout<<"raw-name="<<std::string(n.raw.begin(),n.raw.end())<<" ancestors=";
            auto at=n.parent;
            for(unsigned depth=0;at && depth<10;++depth) {
                const auto& a=tags.nodes[at];
                std::cout<<std::hex<<unsigned(a.group)<<':'<<unsigned(a.subtype)<<' '<<std::dec;
                if(a.group==2 && a.subtype==0x1f && a.raw.size()>=4)
                    std::cout<<"parameter="<<std::string(a.raw.begin()+4,a.raw.end())<<' ';
                if(a.group==3 && a.subtype==1) {
                    for(auto child:a.children) {
                        const auto& label=tags.nodes[child];
                        if(label.group==3 && label.subtype==4 && label.raw.size()>=4)
                            std::cout<<"container="<<std::string(label.raw.begin()+4,label.raw.end())<<' ';
                    }
                }
                at=a.parent;
            }
            std::cout<<'\n';
        }
        const auto scene=videlicet::scene::read(file,tags);
        for(const auto& director:scene.timelines) {
            for(const auto& event:director.events)
                std::cout<<"event director="<<director.name<<" key="<<event.name<<" seconds="<<event.time
                    <<" type="<<event.value<<" direction="<<event.direction<<" pause="<<event.pause_length<<'\n';
            if(const auto section=videlicet::runtime::named_event_section(director.events,"Start","End"))
                std::cout<<"section director="<<director.name<<" from="<<section->from<<" to="<<section->to<<'\n';
        }
        videlicet::runtime::Instance instance(scene);
        for(double time:{0.0,0.2,0.4,2.0,4.5}) {
            instance.seek(time);
            for(std::size_t i=0;i<scene.containers.size();++i)
                for(const auto& lane:scene.containers[i].geometry_parameter_channels)
                    if(instance.geometry_parameters(i).contains(lane.name))
                        std::cout<<"sample seconds="<<time<<" owner="<<i<<" parameter="<<lane.name
                            <<" value="<<instance.geometry_parameters(i).at(lane.name)<<'\n';
        }
        for(std::size_t i=0;i<scene.containers.size();++i) {
            const auto& c=scene.containers[i];
            if(!c.geometry_parameter_channels.empty()) {
                std::cout<<"geometry-type owner="<<i<<" name="<<c.name<<" kind="<<c.geometry_kind.value_or(0)<<" plugins=";
                for(const auto& name:c.plugin_names) std::cout<<name<<',';
                std::cout<<'\n';
            }
            for(const auto& lane:c.geometry_parameter_channels) for(const auto& key:lane.channel.keys) {
                std::cout<<"geometry owner="<<i<<" container="<<c.name<<" parameter="<<lane.name
                    <<" kind="<<unsigned(lane.kind)<<" key="<<key.name<<" seconds="<<key.time<<" values=";
                for(auto value:key.value) std::cout<<value<<',';
                std::cout<<'\n';
            }
            for(const auto& channel:c.channels) for(const auto& key:channel.keys)
                if(!key.name.empty()) std::cout<<"owner="<<i<<" container="<<c.name
                    <<" property="<<unsigned(channel.property)<<" key="<<key.name<<" seconds="<<key.time<<'\n';
        }
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
