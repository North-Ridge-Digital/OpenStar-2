#include "videlicet/peak.hpp"
#include <iostream>
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    auto tags=videlicet::peak::parse_tags(videlicet::peak::load(argv[1]).payload);
    for(std::size_t i=0;i<tags.nodes.size();++i) {
        const auto& n=tags.nodes[i];
        if(n.group!=13 || n.subtype!=0) continue;
        std::cout<<"camera "<<i;
        for(auto p=n.parent;p;p=tags.nodes[p].parent) {
            const auto& a=tags.nodes[p];
            std::cout<<" parent="<<std::hex<<int(a.group)<<":"<<int(a.subtype)<<std::dec<<" raw=";
            for(auto byte:a.raw) std::cout<<int(byte)<<",";
        }
        std::cout<<"\n";
    }
}
