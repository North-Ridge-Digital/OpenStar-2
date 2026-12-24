// Dumps stage SOUND objects (AN_SOUND_CHANNEL, token 0x1720) and their
// director ancestry from a .peak scene, for audio reconstruction evidence.
#include "videlicet/peak.hpp"
#include <bit>
#include <iostream>
#include <string>
namespace {
void leaf(const videlicet::peak::TagNode& node) {
    std::cout<<std::hex<<unsigned(node.group)<<':'<<unsigned(node.subtype)<<std::dec<<" bytes="<<node.raw.size();
    if(node.raw.size()==4) {
        std::uint32_t bits=0;for(unsigned k=0;k<4;++k) bits|=std::uint32_t(node.raw[k])<<(8*k);
        std::cout<<" float="<<std::bit_cast<float>(bits)<<" int="<<bits;
    } else if(!node.raw.empty() && node.raw.size()<200) {
        std::cout<<" text=\"";for(auto c:node.raw) std::cout<<(c>=32&&c<127?char(c):'.');std::cout<<'"';
    }
}
}
int main(int argc,char** argv) {
    if(argc<2) return 2;
    bool summary=false,ancestry=false;
    for(int a=1;a<argc;++a) {
        const std::string arg=argv[a];
        if(arg=="--summary") {summary=true;continue;}
        if(arg=="--ancestry") {ancestry=true;continue;}
        const auto file=videlicet::peak::load(argv[a]);
        const auto tree=videlicet::peak::parse_tags(file.payload);
        std::size_t count=0;
        for(std::size_t i=0;i<tree.nodes.size();++i) {
            const auto& n=tree.nodes[i];
            if(n.group!=0x17 || n.subtype!=0x20) continue;
            ++count;
            if(summary) continue;
            std::cout<<"== SOUND node "<<i<<'\n';
            if(ancestry) for(auto p=n.parent;p;p=tree.nodes[p].parent) {
                std::cout<<"  ancestor "<<p<<' ';leaf(tree.nodes[p]);std::cout<<'\n';
                for(auto c:tree.nodes[p].children) {
                    const auto& k=tree.nodes[c];
                    if(k.children.empty() && c!=i) {std::cout<<"      ";leaf(k);std::cout<<'\n';}
                }
            }
            const auto dump=[&](auto&& self,std::size_t at,unsigned depth)->void {
                std::cout<<std::string(depth*2,' ');leaf(tree.nodes[at]);std::cout<<'\n';
                for(auto child:tree.nodes[at].children) self(self,child,depth+1);
            };
            dump(dump,i,1);
        }
        if(summary) std::cout<<count<<'\t'<<argv[a]<<'\n';
    }
}
