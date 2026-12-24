#include "videlicet/render.hpp"
#include <iostream>
#include <map>
int main(int argc,char** argv) {
    if(argc!=3) return 2;
    try {
        const auto file=videlicet::peak::load(argv[1]);
        const auto source=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
        std::map<std::string,videlicet::render::Font> fonts;
        for(std::size_t i=0;i<source.containers.size();++i) {
            const auto& c=source.containers[i];if(!c.text_state) continue;
            const auto& t=*c.text_state;
            std::cout<<i<<" name="<<c.name<<" text="<<t.text<<" style="<<t.font_style<<" quality="<<t.text_quality
                <<" sharpen="<<t.sharpen<<" shadow="<<t.drop_shadow<<" soft="<<t.use_soft_shadow
                <<" shadow_level="<<t.soft_shadow_level<<" font="<<t.font_reference<<'\n';
            if(!t.font_reference.starts_with("FONT*")) continue;
            if(fonts.contains(t.font_reference)) continue;
            auto path=std::filesystem::path(argv[2])/"FONT"/t.font_reference.substr(5);path+=".peak";
            const auto asset=videlicet::peak::load(path);
            const auto tags=videlicet::peak::parse_tags(asset.payload);
            for(std::size_t j=0;j<tags.nodes.size();++j) {
                const auto& n=tags.nodes[j];
                if(n.group==11 && ((n.subtype>=0x12 && n.subtype<=0x16) || n.subtype==0x25)) {
                    std::cout<<" atlas_record="<<j<<" tag="<<std::hex<<unsigned(n.subtype)<<std::dec<<" children=";
                    for(auto child:n.children) std::cout<<child<<':'<<std::hex<<unsigned(tags.nodes[child].group)<<'.'<<unsigned(tags.nodes[child].subtype)<<std::dec<<',';
                    std::cout<<'\n';
                }
            }
            for(const auto& node:tags.nodes) if(node.group==7 && node.subtype==6) {
                std::size_t full=0,partial=0;unsigned maximum=0;
                for(auto v:node.raw) {full+=v==255;partial+=v>0 && v<255;maximum=std::max(maximum,unsigned(v));}
                auto parent=node.parent;
                while(parent && tags.nodes[parent].group!=11) parent=tags.nodes[parent].parent;
                std::cout<<" raw_atlas_tag="<<std::hex<<unsigned(tags.nodes[parent].subtype)<<std::dec
                    <<" full="<<full<<" partial="<<partial<<" max="<<maximum<<'\n';
            }
            const auto& f=fonts.emplace(t.font_reference,videlicet::render::decode_font(asset)).first->second;
            for(unsigned slot=0;slot<f.atlases.size();++slot) {
                const auto& a=f.atlases[slot];std::size_t zero=0,full=0,partial=0;
                for(auto v:a.alpha) {if(v==0) ++zero;else if(v==255) ++full;else ++partial;}
                std::cout<<" atlas="<<slot<<" dimensions="<<a.width<<'x'<<a.height<<" zero="<<zero<<" full="<<full<<" partial="<<partial<<'\n';
            }
        }
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
