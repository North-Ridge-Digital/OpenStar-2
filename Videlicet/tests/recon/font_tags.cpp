#include "videlicet/peak.hpp"
#include <iostream>
int main(int argc,char** argv) {
    if(argc<2 || argc>3) return 2;
    const unsigned group=argc==3?std::stoul(argv[2],nullptr,16):7;
    const auto file=videlicet::peak::load(argv[1]);
    const auto tree=videlicet::peak::parse_tags(file.payload);
    std::cout<<file.header.kind<<"\n";
    unsigned count=0;
    for(const auto& node:tree.nodes) if(node.group==group && count++<65) {
        std::cout<<std::hex<<unsigned(node.group)<<":"<<unsigned(node.subtype)<<std::dec<<" parent="<<node.parent<<" size="<<node.raw.size()<<" bytes=";
        for(std::size_t i=0;i<node.raw.size() && i<16;++i) std::cout<<unsigned(node.raw[i])<<",";
        std::cout<<"\n";
    }
}
