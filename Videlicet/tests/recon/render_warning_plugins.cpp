#include "videlicet/scene.hpp"
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <algorithm>
// Attribute legacy name-only warnings only when every same-name candidate
// agrees on its geometry plugin. Do not silently guess ambiguous identities.
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=3) return 2;
    std::ifstream in(argv[2]);if(!in) throw std::runtime_error("cannot open warnings");
    std::map<std::string,scene::Scene> scenes;
    struct Count {unsigned submissions=0;std::set<std::string> scenes;};
    std::map<std::string,Count> counts;
    std::string line;unsigned unresolved=0;
    while(std::getline(in,line)) {
        if(!line.empty() && line.back()=='\r') line.pop_back();
        const auto tab=line.find('\t'),reason=line.rfind(": unsupported geometry/mask kind 4");
        if(tab==line.npos || reason==line.npos) continue;
        const auto path=line.substr(0,tab),name=line.substr(tab+1,reason-tab-1);
        if(!scenes.contains(path)) {
            const auto file=peak::load(std::filesystem::path(argv[1])/path);
            scenes.emplace(path,scene::read(file,peak::parse_tags(file.payload)));
        }
        std::set<std::string> candidates;
        for(const auto& c:scenes.at(path).containers) if(c.name==name && c.geometry_kind==4) {
            std::string key;for(const auto& p:c.plugin_names) {if(!key.empty()) key+='+';key+=p;}
            candidates.insert(key.empty()?"<unnamed>":key);
        }
        if(candidates.size()!=1) {++unresolved;std::cout<<"UNRESOLVED\t"<<line<<'\n';continue;}
        auto& count=counts[*candidates.begin()];++count.submissions;count.scenes.insert(path);
    }
    std::vector<std::pair<std::string,Count>> ranked(counts.begin(),counts.end());
    std::sort(ranked.begin(),ranked.end(),[](const auto& a,const auto& b) {
        if(a.second.scenes.size()!=b.second.scenes.size()) return a.second.scenes.size()>b.second.scenes.size();
        if(a.second.submissions!=b.second.submissions) return a.second.submissions>b.second.submissions;
        return a.first<b.first;
    });
    for(const auto& [name,c]:ranked) std::cout<<name<<"\tscenes="<<c.scenes.size()<<"\tsubmissions="<<c.submissions<<'\n';
    std::cout<<"unresolved="<<unresolved<<'\n';
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
