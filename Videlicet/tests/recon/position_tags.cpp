#include "videlicet/peak.hpp"
#include <bit>
#include <iostream>
#include "videlicet/scene.hpp"
#include "videlicet/runtime.hpp"

// Raw tag-tree audit, independent of scene::read_channel's key selection.
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    const auto file=videlicet::peak::load(argv[1]);
    const auto tree=videlicet::peak::parse_tags(file.payload);
    unsigned positions=0,empty=0,raw_keys=0;
    for(std::size_t i=0;i<tree.nodes.size();++i) {
        const auto& n=tree.nodes[i];
        if(n.group!=4 || n.subtype!=1 || n.children.empty()) continue;
        ++positions;
        unsigned keys=0;
        std::cout << "position-node=" << i << '\n';
        const auto dump=[&](auto&& self,std::size_t at,unsigned depth)->void {
            const auto& node=tree.nodes[at];
            if(node.group==0x0c && node.subtype==0x10) ++keys;
            std::cout << std::string(depth*2,' ') << std::hex << unsigned(node.group)
                      << ':' << unsigned(node.subtype) << std::dec << " bytes=" << node.raw.size();
            if(node.raw.size()%4==0) for(std::size_t off=0;off<node.raw.size();off+=4) {
                std::uint32_t bits=0;
                for(unsigned k=0;k<4;++k) bits|=std::uint32_t(node.raw[off+k])<<(8*k);
                std::cout << ' ' << std::bit_cast<float>(bits);
            }
            std::cout << '\n';
            for(auto child:node.children) self(self,child,depth+1);
        };
        dump(dump,i,0);
        raw_keys+=keys;empty+=keys==0;
    }
    const auto scene=videlicet::scene::read(file,tree);
    videlicet::runtime::Instance instance(scene);
    for(double t:{0.4,1.0,1.5}) {
        instance.seek_stage(t);
        for(std::size_t i=0;i<scene.function_plugins.size();++i) if(scene.function_plugins[i].name=="TFxAlpha") {
            const auto value=instance.function_float(i,"progress");
            std::cout << "TFX time=" << t << " owner=" << *scene.function_plugins[i].container
                      << " progress=" << (value?std::to_string(*value):"unset") << '\n';
        }
    }
    unsigned decoded_keys=0,decoded_empty=0;
    for(const auto& container:scene.containers) for(const auto& channel:container.channels)
        if(channel.property==1) {decoded_keys+=channel.keys.size();decoded_empty+=channel.keys.empty();}
    std::cout << "AUDIT positions=" << positions << " empty=" << empty << " raw_keys=" << raw_keys
              << " decoded_empty=" << decoded_empty << " decoded_keys=" << decoded_keys << '\n';
    for(const auto& plugin:scene.function_plugins) {
        std::cout << "PLUGIN " << plugin.name << " owner="
                  << (plugin.container?std::to_string(*plugin.container):"scene") << '\n';
        for(const auto& param:plugin.parameters) if(const auto* s=std::get_if<std::string>(&param.value))
            std::cout << "  " << param.name << '=' << *s << '\n';
        if(plugin.name=="TFxAlpha") {
            for(const auto& param:plugin.parameters) {
                if(const auto* v=std::get_if<float>(&param.value)) std::cout << "  " << param.name << '=' << *v << '\n';
                if(const auto* v=std::get_if<std::uint32_t>(&param.value)) std::cout << "  " << param.name << '=' << *v << '\n';
                if(const auto* v=std::get_if<bool>(&param.value)) std::cout << "  " << param.name << '=' << *v << '\n';
            }
            std::cout << "  animated=" << plugin.has_animation << " decoded_lanes=" << plugin.parameter_channels.size() << '\n';
        }
    }
    return raw_keys==decoded_keys && empty==decoded_empty?0:1;
}
