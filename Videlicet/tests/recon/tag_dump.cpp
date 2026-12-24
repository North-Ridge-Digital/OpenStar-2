// Indented dump of a .peak file's recovered tag tree (group:subtype, sizes,
// small scalar/text payloads). Evidence tool for Peak_Geom vs Peak_Scene layout.
#include "videlicet/peak.hpp"
#include <bit>
#include <iostream>
#include <string>
namespace {
void dump(const videlicet::peak::TagTree& tree,std::size_t i,int depth,int max_depth) {
    const auto& n=tree.nodes[i];
    std::cout<<std::string(depth*2,' ')<<std::hex<<unsigned(n.group)<<':'<<unsigned(n.subtype)<<std::dec
             <<" #"<<i<<" bytes="<<n.raw.size();
    if(n.raw.size()==4) {
        std::uint32_t bits=0;for(unsigned k=0;k<4;++k) bits|=std::uint32_t(n.raw[k])<<(8*k);
        std::cout<<" f="<<std::bit_cast<float>(bits)<<" i="<<bits;
    } else if(n.raw.size()==1) std::cout<<" b="<<unsigned(n.raw[0]);
    else if(!n.raw.empty() && n.raw.size()<120) {
        std::cout<<" \"";for(auto c:n.raw) std::cout<<(c>=32&&c<127?char(c):'.');std::cout<<'"';
    }
    std::cout<<'\n';
    if(depth>=max_depth) return;
    for(auto c:n.children) dump(tree,c,depth+1,max_depth);
}
}
int main(int argc,char** argv) {
    if(argc<2) {std::cerr<<"tag_dump <file.peak> [max-depth]\n";return 2;}
    const int max_depth=argc>2?std::stoi(argv[2]):64;
    const auto file=videlicet::peak::load(argv[1]);
    const auto tree=videlicet::peak::parse_tags(file.payload);
    std::cout<<"kind="<<file.header.kind<<" nodes="<<tree.nodes.size()<<'\n';
    for(auto c:tree.nodes.at(0).children) dump(tree,c,0,max_depth);
    return 0;
}
