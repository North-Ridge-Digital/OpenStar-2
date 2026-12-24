#include "videlicet/scene.hpp"
#include "videlicet/runtime.hpp"
#include <iomanip>
#include <iostream>
int main(int argc,char** argv) {
    try {
        if(argc!=2) return 2;
        if(std::filesystem::is_directory(argv[1])) {
            unsigned scenes=0,plugins=0,channels=0;
            for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
                if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
                const auto file=videlicet::peak::load(entry.path());if(file.header.kind!="Peak_Scene") continue;
                const auto source=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
                videlicet::runtime::Instance instance(source);
                for(double t:{0.0,0.5,1.0,2.0}) instance.seek_stage(t);
                ++scenes;plugins+=source.function_plugins.size();
                for(const auto& plugin:source.function_plugins) channels+=plugin.parameter_channels.size();
            }
            std::cout<<"CORPUS scenes="<<scenes<<" plugins="<<plugins<<" integer_channels="<<channels<<" stage_samples_per_scene=4\n";
            return 0;
        }
        const auto file=videlicet::peak::load(argv[1]);
        const auto tags=videlicet::peak::parse_tags(file.payload);
        const auto scene=videlicet::scene::read(file,tags);
        videlicet::runtime::Instance instance(scene);
        for(double time:{0.0,0.5,1.0,1.5}) {
            instance.seek_stage(time);
            for(std::size_t i=0;i<scene.function_plugins.size();++i) if(scene.function_plugins[i].name=="Temo") {
                const auto value=instance.function_integer(i,"show_tile");
                std::cout<<"STAGE time="<<time<<" plugin="<<i<<" tile="<<(value?std::to_string(*value):"unset")<<'\n';
            }
        }
        for(const auto& p:scene.function_plugins) if(p.name=="Temo") {
            std::cout<<"Temo owner="<<(p.container?std::to_string(*p.container):"scene")
                     <<" flag="<<unsigned(p.stored_flag)<<" animation="<<p.has_animation<<'\n';
            for(const auto& v:p.parameters) {
                std::cout<<"  "<<v.name<<" type="<<v.type;
                if(const auto* value=std::get_if<std::uint32_t>(&v.value)) std::cout<<" value="<<*value;
                std::cout<<'\n';
            }
            for(const auto& lane:p.parameter_channels) {
                const videlicet::runtime::IntegerTrack track(lane.channel);
                std::cout<<"  track="<<lane.name<<" keys="<<lane.channel.keys.size()<<" loop="<<lane.channel.loop;
                for(double t:{0.0,0.25,0.5,0.75,1.0,1.25}) {
                    const auto value=track.sample(t);std::cout<<" t="<<t<<":"<<(value?std::to_string(*value):"unset");
                }
                std::cout<<'\n';
            }
        }
        for(std::size_t i=1;i<tags.nodes.size();++i) {
            const auto& n=tags.nodes[i];
            if(n.group!=2 || n.subtype!=0x1e || std::string(n.raw.begin(),n.raw.end())!="Temo") continue;
            const auto scan=[&](auto&& self,std::size_t at,unsigned depth)->void {
                const auto& node=tags.nodes[at];
                std::cout<<std::string(depth,' ')<<std::hex<<unsigned(node.group)<<':'<<unsigned(node.subtype)<<std::dec
                         <<" bytes="<<node.raw.size()<<" raw=";
                for(auto b:node.raw) std::cout<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(b);
                std::cout<<std::dec<<std::setfill(' ')<<'\n';
                for(auto child:node.children) self(self,child,depth+1);
            };
            scan(scan,n.parent,0);
            break; // one original tree suffices for grammar inspection
        }
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
