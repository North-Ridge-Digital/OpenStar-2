#include "videlicet/peak.hpp"
#include <iostream>
#include <bit>
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    const auto file=videlicet::peak::load(argv[1]);
    const auto tree=videlicet::peak::parse_tags(file.payload);
    for(std::size_t i=0;i<tree.nodes.size();++i) {
        const auto& n=tree.nodes[i];if(n.group!=9 || n.subtype!=0 || n.children.empty()) continue;
        const auto dump=[&](auto&& self,std::size_t at,unsigned depth)->void {
            const auto& node=tree.nodes[at];
            std::cout<<std::string(depth*2,' ')<<std::hex<<unsigned(node.group)<<':'<<unsigned(node.subtype)<<std::dec<<" bytes="<<node.raw.size();
            if(node.raw.size()==4) {std::uint32_t bits=0;for(unsigned k=0;k<4;++k) bits|=std::uint32_t(node.raw[k])<<(8*k);std::cout<<" float="<<std::bit_cast<float>(bits)<<" int="<<bits;}
            std::cout<<'\n';for(auto child:node.children) self(self,child,depth+1);
        };dump(dump,i,0);break;
    }
}
