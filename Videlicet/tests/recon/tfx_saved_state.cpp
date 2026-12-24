#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/text_effect.hpp"
#include <cmath>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
// Ground-truth check for the TextFx plugins: viz.exe saved each scene after the
// plugins ran, so the stored per-character properties are the engine's own
// output. Recompute them from the saved parameters and saved text and compare.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=2) throw std::runtime_error("tfx_saved_state <scene-directory>");
        std::size_t containers=0,characters=0,mismatches=0,threw=0,skipped_identity=0,non_identity=0;
        std::map<std::string,std::size_t> by_plugin;
        const auto close=[](float a,float b){return std::abs(a-b)<=1e-4f*std::max(1.0f,std::abs(b));};
        const auto vec_close=[&](const scene::Vec3& a,const scene::Vec3& b){return close(a.x,b.x) && close(a.y,b.y) && close(a.z,b.z);};
        for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
            if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
            const auto file=peak::load(entry.path());
            if(file.header.kind!="Peak_Scene") continue;
            const auto source=scene::read(file,peak::parse_tags(file.payload));
            std::set<std::size_t> owners;
            for(const auto& plugin:source.function_plugins)
                if(plugin.container && (plugin.name=="TFxScale" || plugin.name=="TFxRotate")) owners.insert(*plugin.container);
            for(const auto owner:owners) {
                const auto& state=source.containers[owner].text_state;
                if(!state) continue;
                std::vector<scene::Container::TextState::CharacterProperties> actual;
                try {actual=render::text_effect_properties(runtime::Instance(source),owner);}
                catch(const std::exception& error) {
                    ++threw;std::cout<<"THROW "<<entry.path().filename().string()<<" container "<<owner<<": "<<error.what()<<'\n';continue;
                }
                ++containers;
                const auto& saved=state->character_properties;
                for(const auto& plugin:source.function_plugins) if(plugin.container==owner) ++by_plugin[plugin.name];
                bool any=false;
                for(std::size_t i=0;i<actual.size();++i) {
                    ++characters;
                    const auto want=i<saved.size()?saved[i]:scene::Container::TextState::CharacterProperties{};
                    const auto& got=actual[i];
                    std::string why;
                    if(got.use_scaling!=want.use_scaling) why+=" use_scaling "+std::to_string(got.use_scaling)+"!="+std::to_string(want.use_scaling);
                    else if(got.use_scaling && !vec_close(got.scaling,want.scaling)) why+=" scaling";
                    if(got.use_rotation!=want.use_rotation) why+=" use_rotation "+std::to_string(got.use_rotation)+"!="+std::to_string(want.use_rotation);
                    else if(got.use_rotation && !vec_close(got.rotation,want.rotation)) why+=" rotation";
                    if(got.use_center!=want.use_center) why+=" use_center "+std::to_string(got.use_center)+"!="+std::to_string(want.use_center);
                    else if(got.use_center && !vec_close(got.center,want.center)) why+=" center";
                    if(why.empty()) {
                        any=true;
                        const bool identity=(!got.use_scaling || vec_close(got.scaling,{1,1,1})) && (!got.use_rotation || vec_close(got.rotation,{0,0,0}));
                        if(!identity) {
                            ++non_identity;
                            if(non_identity<=6)
                                std::cout<<"NON-IDENTITY MATCH "<<entry.path().filename().string()<<" container "<<owner<<" char "<<i
                                         <<" scale="<<got.scaling.x<<','<<got.scaling.y<<','<<got.scaling.z
                                         <<" rot="<<got.rotation.x<<','<<got.rotation.y<<','<<got.rotation.z<<" center_code="<<got.use_center<<'\n';
                        }
                        continue;
                    }
                    ++mismatches;
                    if(mismatches<=40)
                        std::cout<<"MISMATCH "<<entry.path().filename().string()<<" container "<<owner<<" char "<<i<<':'<<why
                                 <<" got(s="<<got.scaling.x<<','<<got.scaling.y<<','<<got.scaling.z<<" r="<<got.rotation.x<<','<<got.rotation.y<<','<<got.rotation.z
                                 <<") saved(s="<<want.scaling.x<<','<<want.scaling.y<<','<<want.scaling.z<<" r="<<want.rotation.x<<','<<want.rotation.y<<','<<want.rotation.z<<")\n";
                }
                if(!any && !actual.empty()) ++skipped_identity;
            }
        }
        std::cout<<"containers="<<containers<<" characters="<<characters<<" mismatches="<<mismatches<<" threw="<<threw
                 <<" containers_with_no_matching_char="<<skipped_identity<<" non_identity_matches="<<non_identity<<'\n';
        return mismatches==0 && threw==0?0:1;
    } catch(const std::exception& error) {
        std::cerr<<"tfx_saved_state: "<<error.what()<<'\n';return 2;
    }
}
