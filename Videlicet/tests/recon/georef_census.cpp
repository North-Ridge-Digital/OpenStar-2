#include "videlicet/scene.hpp"
#include <iostream>
#include <map>
int main(int argc,char** argv) {try {
    using namespace videlicet;if(argc!=2) return 2;
    std::map<std::string,unsigned> owners;unsigned files=0,records=0,other_scope=0;
    std::vector<std::filesystem::path> paths;
    if(std::filesystem::is_regular_file(argv[1])) paths.emplace_back(argv[1]);
    else for(const auto& e:std::filesystem::recursive_directory_iterator(argv[1]))
        if(e.path().extension()==".peak") paths.push_back(e.path());
    for(const auto& path:paths) {
        const auto file=peak::load(path);const auto tree=peak::parse_tags(file.payload);++files;
        for(std::size_t i=0;i<tree.nodes.size();++i) {
            const auto& n=tree.nodes[i];if(n.group!=0x23 || n.subtype!=0) continue;
            const auto& p=tree.nodes[n.parent];
            if(!((p.group==3 && p.subtype==1) || (p.group==7 && p.subtype==0))) {++other_scope;continue;}
            ++records;std::cout<<"GEOREF\t"<<path.generic_string()<<"\tnode="<<i;
            const auto key=std::to_string(p.group)+":"+std::to_string(p.subtype);++owners[key];
            std::cout<<" parent="<<key<<'\n';
            const auto dump=[&](auto&& self,std::size_t id,unsigned depth)->void {
                const auto& t=tree.nodes[id];
                std::cout<<std::string(depth*2,' ')<<std::hex<<unsigned(t.group)<<':'<<unsigned(t.subtype)<<std::dec<<" size="<<t.raw.size();
                if(t.raw.size()<100) {
                    std::cout<<" bytes=";for(auto b:t.raw) std::cout<<std::hex<<unsigned(b)<<',';std::cout<<std::dec;
                }
                std::cout<<'\n';for(auto c:t.children) self(self,c,depth+1);
            };
            dump(dump,i,0);
        }
    }
    std::cout<<"files="<<files<<" georefs="<<records<<" other_scope_2300="<<other_scope<<'\n';
    for(const auto& [key,n]:owners) std::cout<<"owner="<<key<<" count="<<n<<'\n';
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
