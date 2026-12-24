// Profile/path coverage only: no claim of full geometry or scene parity.
#include "videlicet/geometry.hpp"
#include <filesystem>
#include <iostream>
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=2) return 2;
    unsigned total=0,passed=0,unsupported=0,curved=0;
    std::map<std::string,unsigned> failures;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
        const auto file=peak::load(entry.path());const auto scene=scene::read(file,peak::parse_tags(file.payload));
        for(std::size_t i=0;i<scene.containers.size();++i) {
            const auto& c=scene.containers[i];if(!c.extrusion_active || !c.has_extrusion) continue;
            ++total;std::cout<<entry.path().generic_string()<<'\t'<<i<<'\t'<<c.name;
            std::cout<<"\tplugins=";for(const auto& name:c.plugin_names) std::cout<<name<<',';
            if(!c.extrusion) throw std::runtime_error("active extrusion without decoded data");
            const auto& e=*c.extrusion;
            curved+=!e.expert_mode && e.bevel_size>0 && e.bevel_type>=3 && e.bevel_type<=8;
            std::cout<<"\texpert="<<e.expert_mode<<"\tbevel="<<e.bevel_type<<"\tsize="<<e.bevel_size
                <<"\tcloseness="<<e.bevel_closeness;
            try {
                const auto profile=geometry::extrusion_bevel_profile(e);
                const auto path=geometry::extrusion_profile_path(geometry::extrusion_sample_path(e.simple),profile);
                ++passed;std::cout<<"\tPASS profile="<<profile.size()<<" path="<<path.size()<<'\n';
            }catch(const std::exception& error) {
                ++unsupported;++failures[error.what()];std::cout<<"\tUNSUPPORTED "<<error.what()<<'\n';
            }
        }
    }
    for(const auto& [message,count]:failures) std::cout<<"GAP\t"<<count<<'\t'<<message<<'\n';
    std::cout<<"active="<<total<<" profile_path_pass="<<passed<<" unsupported="<<unsupported<<" curved="<<curved<<'\n';
    return total?0:1;
}catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}}
