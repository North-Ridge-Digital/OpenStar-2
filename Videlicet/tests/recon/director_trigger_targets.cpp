#include "videlicet/scene.hpp"
#include "videlicet/event_section.hpp"
#include <iostream>
#include <sstream>
// Census of authored DirectorTrigger destinations, not a callback implementation.
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=2) return 2;
    unsigned plugins=0,mappings=0,unresolved=0,nonforward=0;
    const auto string=[](const scene::FunctionPlugin& p,std::string_view name) {
        for(const auto& v:p.parameters) if(v.name==name)
            if(const auto s=std::get_if<std::string>(&v.value)) return *s;
        return std::string{};
    };
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(entry.path().extension()!=".peak") continue;
        const auto file=peak::load(entry.path());
        const auto source=scene::read(file,peak::parse_tags(file.payload));
        for(const auto& p:source.function_plugins) if(p.name=="DirectorTrigger") {
            ++plugins;
            const auto name=string(p,"DirectorName");
            std::cout<<"SCENE\t"<<entry.path().generic_string()<<"\tdirector="<<name<<'\n';
            std::istringstream lines(string(p,"DirectorPoints"));std::string line;
            while(std::getline(lines,line)) {
                // Diagnostic line splitting only: native readline still needs recovery.
                if(!line.empty() && line.back()=='\r') line.pop_back();
                const auto first=line.find(' ');
                if(first==line.npos) continue;
                const auto second=line.find(' ',first+1);
                if(second==line.npos) continue;
                const auto from=line.substr(first+1,second-first-1),to=line.substr(second+1);
                ++mappings;unsigned matches=0;
                std::optional<runtime::EventSection> section;
                for(const auto& d:source.timelines) if(d.name==name) {
                    ++matches;section=runtime::named_event_section(d.events,from,to);
                }
                std::cout<<"MAP\t"<<line.substr(0,first)<<'\t'<<from<<'\t'<<to;
                if(matches!=1 || !section) {++unresolved;std::cout<<"\tUNRESOLVED";}
                else {
                    std::cout<<'\t'<<section->from<<'\t'<<section->to;
                    if(section->from>=section->to) {++nonforward;std::cout<<"\tNONFORWARD";}
                }
                std::cout<<'\n';
            }
        }
    }
    std::cout<<"SUMMARY\tplugins="<<plugins<<"\tmappings="<<mappings
             <<"\tunresolved="<<unresolved<<"\tnonforward="<<nonforward<<'\n';
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}
