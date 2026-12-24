#include "videlicet/scene.hpp"
#include <filesystem>
#include <iostream>
#include <map>

int main(int argc,char** argv) {
    if(argc!=2) return 2;
    unsigned count=0,failures=0,depth_disabled=0,culling_disabled=0,group_scenes=0,groups=0;
    std::map<std::uint32_t,unsigned> modes;
    std::map<std::uint32_t,unsigned> mask_inversions;
    std::map<std::uint32_t,unsigned> shadow_modes;
    std::map<int,unsigned> text_bounds;
    unsigned text_bounds_absent=0;
    std::map<std::uint32_t,unsigned> cache_sources,cache_targets;
    unsigned missing_sources=0,missing_targets=0,inherited_sources=0,inherited_targets=0;
    std::map<float,unsigned> tolerances;
    std::map<std::vector<std::uint32_t>,unsigned> priorities;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
        try {
            const auto file=videlicet::peak::load(entry.path());if(file.header.kind!="Peak_Scene") continue;
            const auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
            ++count;++modes[scene.zsort];++tolerances[scene.zsort_order_tolerance];++priorities[scene.sort_priority];
            ++mask_inversions[scene.mask_invert];
            ++shadow_modes[scene.enable_shadows];
            depth_disabled+=!scene.depth_buffer_enabled;
            culling_disabled+=!scene.culling;
            std::vector<unsigned> source_bits(scene.containers.size()),target_bits(scene.containers.size());
            for(std::size_t i=0;i<scene.containers.size();++i) {
                const auto& c=scene.containers[i];
                if(c.parent) {source_bits[i]=source_bits[*c.parent];target_bits[i]=target_bits[*c.parent];}
                inherited_sources+=source_bits[i]!=0;inherited_targets+=target_bits[i]!=0;
                if(c.cache_source_active) {
                    if(c.cache_source_layer) {++cache_sources[*c.cache_source_layer];source_bits[i]|=*c.cache_source_layer&255;}
                    else ++missing_sources;
                }
                if(c.cache_target_active) {
                    if(c.cache_target_layer) {++cache_targets[*c.cache_target_layer];target_bits[i]|=*c.cache_target_layer&255;}
                    else ++missing_targets;
                }
            }
            for(const auto& container:scene.containers) if(container.text_state) {
                if(container.text_state->bounds_method) ++text_bounds[*container.text_state->bounds_method];
                else ++text_bounds_absent;
            }
            unsigned local_groups=0;for(const auto& container:scene.containers) local_groups+=container.priority_active;
            groups+=local_groups;group_scenes+=local_groups!=0;
        } catch(const std::exception& e) {++failures;std::cerr<<entry.path()<<": "<<e.what()<<'\n';}
    }
    std::cout<<"scenes="<<count<<" failures="<<failures<<" depth_disabled="<<depth_disabled<<'\n';
    std::cout<<"culling_disabled="<<culling_disabled<<'\n';
    for(auto [bits,n]:mask_inversions) std::cout<<"mask_invert="<<bits<<" scenes="<<n<<'\n';
    for(auto [mode,n]:shadow_modes) std::cout<<"enable_shadows="<<mode<<" scenes="<<n<<'\n';
    std::cout<<"missing_cache_sources="<<missing_sources<<" missing_cache_targets="<<missing_targets
        <<" inherited_sources="<<inherited_sources<<" inherited_targets="<<inherited_targets<<'\n';
    for(auto [bits,n]:cache_sources) std::cout<<"cache_source_layer="<<bits<<" objects="<<n<<'\n';
    for(auto [bits,n]:cache_targets) std::cout<<"cache_target_layer="<<bits<<" objects="<<n<<'\n';
    std::cout<<"text_bounds_absent="<<text_bounds_absent<<'\n';
    for(auto [mode,n]:text_bounds) std::cout<<"text_bounds_method="<<mode<<" objects="<<n<<'\n';
    std::cout<<"priority_groups="<<groups<<" scenes_with_groups="<<group_scenes<<'\n';
    for(auto [mode,n]:modes) std::cout<<"mode="<<mode<<" scenes="<<n<<'\n';
    for(auto [t,n]:tolerances) std::cout<<"tolerance="<<t<<" scenes="<<n<<'\n';
    for(const auto& [p,n]:priorities) {std::cout<<"priority=";for(auto v:p) std::cout<<v<<',';std::cout<<" scenes="<<n<<'\n';}
    return failures?1:0;
}
