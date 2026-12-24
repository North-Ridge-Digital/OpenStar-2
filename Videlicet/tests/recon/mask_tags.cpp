#include "videlicet/peak.hpp"
#include <iostream>
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    const auto file=videlicet::peak::load(argv[1]);
    const auto tags=videlicet::peak::parse_tags(file.payload);
    const auto dump=[&](auto&& self,std::size_t at,unsigned depth)->void {
        const auto& n=tags.nodes[at];
        std::cout<<std::string(depth*2,' ')<<at<<" tag="<<std::hex<<unsigned(n.group)<<':'<<unsigned(n.subtype)<<" bytes=";
        for(auto b:n.raw) std::cout<<unsigned(b)<<',';
        std::cout<<std::dec<<'\n';
        for(auto child:n.children) self(self,child,depth+1);
    };
    for(std::size_t i=0;i<tags.nodes.size();++i) {
        const auto& n=tags.nodes[i];
        if((n.group==0x26&&n.subtype==0)||(n.group==3&&(n.subtype==0x25||n.subtype==0x48||n.subtype==0x49||n.subtype==0x4d))||
           (n.group==9&&(n.subtype==2||n.subtype==3||n.subtype==0x13))) {
            std::cout<<"ancestors:";
            for(auto p=n.parent;p;p=tags.nodes[p].parent)
                std::cout<<' '<<std::hex<<unsigned(tags.nodes[p].group)<<':'<<unsigned(tags.nodes[p].subtype)<<std::dec;
            std::cout<<'\n';dump(dump,i,0);
        }
    }
}
