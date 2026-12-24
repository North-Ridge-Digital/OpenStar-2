// Corpus census of EXPERT (10:0) records: how many store their fields as a nested
// chain (10:1 > 10:8 > ...) and which non-default field values the old
// direct-children-only reader missed. Evidence tool for the expert chain fix.
//
// usage: expert_chain_census <scene-directory>
#include "videlicet/peak.hpp"
#include <filesystem>
#include <iostream>
#include <map>
#include <string>
#include <vector>
namespace {
using videlicet::peak::TagTree;
struct Field {std::uint8_t subtype;std::vector<std::uint8_t> raw;};
void walk(const TagTree& tree,std::size_t node,bool chain_only,std::vector<Field>& out) {
    for(const auto ci:tree.nodes[node].children) {
        const auto& c=tree.nodes[ci];
        if(c.group!=0x10 || (c.raw.empty() && !c.children.empty())) continue;
        out.push_back({c.subtype,c.raw});
        if(chain_only) walk(tree,ci,true,out);
    }
}
std::uint32_t le32(const std::vector<std::uint8_t>& r) {
    std::uint32_t v=0;for(std::size_t k=0;k<r.size()&&k<4;++k) v|=std::uint32_t(r[k])<<(8*k);return v;
}
void find_experts(const TagTree& tree,std::size_t node,std::vector<std::size_t>& out) {
    for(const auto c:tree.nodes[node].children) {
        if(tree.nodes[c].group==0x10 && tree.nodes[c].subtype==0) out.push_back(c);
        find_experts(tree,c,out);
    }
}
}
int main(int argc,char** argv) {
    if(argc<2) {std::cerr<<"expert_chain_census <scene-directory>\n";return 2;}
    std::size_t scenes=0,experts=0,chained=0,scenes_hit=0;
    std::map<std::string,std::size_t> missed_nondefault;
    std::map<std::string,std::size_t> scene_with;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(entry.path().extension()!=".peak") continue;
        videlicet::peak::File file;TagTree tree;
        try {file=videlicet::peak::load(entry.path());if(file.header.kind!="Peak_Scene") continue;tree=videlicet::peak::parse_tags(file.payload);}
        catch(const std::exception&) {continue;}
        ++scenes;bool hit=false;
        std::vector<std::size_t> nodes;find_experts(tree,0,nodes);
        std::map<std::string,bool> seen;
        for(const auto n:nodes) {
            ++experts;
            std::vector<Field> direct,all;walk(tree,n,false,direct);walk(tree,n,true,all);
            if(all.size()>direct.size()) {++chained;hit=true;}
            for(std::size_t k=direct.size();k<all.size();++k) {
                const auto& f=all[k];std::string what;
                switch(f.subtype) {
                    case 0x0c: if(f.raw.size()==1 && f.raw[0]==0) what="zbuffer_draw=0"; break;
                    case 0x02: if(f.raw.size()==1 && f.raw[0]!=0) what="backside=1"; break;
                    case 0x0b: if(f.raw.size()==1 && f.raw[0]!=0) what="outline=1"; break;
                    case 0x07: if(f.raw.size()==1 && f.raw[0]!=0) what="twosided_lighting=1"; break;
                    case 0x0f: if(f.raw.size()==1 && f.raw[0]==0) what="line_antialias=0"; break;
                    case 0x11: if(f.raw.size()==1 && f.raw[0]!=0) what="separate_specular=1"; break;
                    case 0x10: if(f.raw.size()==4 && le32(f.raw)!=1) what="render_mode="+std::to_string(le32(f.raw)); break;
                    case 0x12: if(f.raw.size()==4 && le32(f.raw)!=0) what="transparency_mode="+std::to_string(le32(f.raw)); break;
                    case 0x0a: if(f.raw.size()==4 && le32(f.raw)!=0) what="mirror!=0"; break;
                    case 0x13: if(f.raw.size()==4 && le32(f.raw)!=0x1d01) what="shade_model!=SMOOTH"; break;
                    default: break;
                }
                if(what.empty()) continue;
                ++missed_nondefault[what];
                if(!seen[what]) {seen[what]=true;scene_with[what]+=1;}
            }
        }
        if(hit) ++scenes_hit;
    }
    std::cout<<"scenes="<<scenes<<" experts="<<experts<<" chained_experts="<<chained<<" scenes_with_chained="<<scenes_hit<<"\n";
    std::cout<<"non-default values previously missed (records / scenes):\n";
    for(const auto& [what,count]:missed_nondefault) std::cout<<"  "<<what<<": "<<count<<" / "<<scene_with[what]<<"\n";
    return 0;
}
