#include "videlicet/render.hpp"
#include <filesystem>
#include <iostream>
#include <map>
int main(int argc,char** argv) {
    if(argc!=2 && !(argc==3 && std::string(argv[2])=="new-formats")) return 2;
    std::map<unsigned,unsigned> formats,failures;unsigned count=0,errors=0;
    std::vector<std::filesystem::path> paths;
    if(std::filesystem::is_regular_file(argv[1])) paths.emplace_back(argv[1]);
    else for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1]))
        if(entry.is_regular_file() && entry.path().extension()==".peak") paths.push_back(entry.path());
    for(const auto& path:paths) {
        unsigned format=0;
        try {
            const auto file=videlicet::peak::load(path);if(file.header.kind!="Peak_Image") continue;
            const auto tree=videlicet::peak::parse_tags(file.payload);
            for(const auto& n:tree.nodes) if(n.group==7 && n.subtype==2 && n.raw.size()>=4) {
                format=unsigned(n.raw[0]) | unsigned(n.raw[1])<<8 | unsigned(n.raw[2])<<16 | unsigned(n.raw[3])<<24;break;
            }
            ++count;++formats[format];
            if(format==0) for(const auto& n:tree.nodes) if(n.group==7) {
                std::cout<<"tag=07"<<std::hex<<unsigned(n.subtype)<<" bytes=";
                for(auto b:n.raw) std::cout<<unsigned(b)<<' ';
                std::cout<<std::dec<<'\n';
            }
            if(argc==2 || format==0x1906 || format==0x190a || format==0)
                (void)videlicet::render::decode_image(file);
        } catch(const std::exception& e) {++errors;++failures[format];std::cerr<<path<<": "<<e.what()<<std::endl;}
    }
    std::cout<<"images="<<count<<" errors="<<errors<<'\n';
    for(auto [format,n]:formats) std::cout<<"format="<<std::hex<<format<<std::dec<<" images="<<n<<" failures="<<failures[format]<<'\n';
    return errors?1:0;
}
