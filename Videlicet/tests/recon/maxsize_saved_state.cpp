#include "videlicet/maxsize.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/render.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/scene.hpp"
#include <cmath>
#include <filesystem>
#include <iostream>
// Ground-truth check for Maxsize: viz.exe saved each scene after the plugin ran,
// so a container's authored scaling is the plugin's own output for the authored
// text. Recompute from the saved parameters and the measured local bounds and
// report every container whose result differs from the saved scaling.
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=3) throw std::runtime_error("maxsize_saved_state <scene-directory> <pool-directory>");
        std::size_t plugins=0,matched=0,differed=0,no_bounds=0,shrinking=0,failures=0,y_state=0;
        const auto close=[](float a,float b){return std::abs(a-b)<=1e-4f*std::max(1.0f,std::abs(b));};
        for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
            if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
            const auto file=peak::load(entry.path());
            if(file.header.kind!="Peak_Scene") continue;
            const auto source=scene::read(file,peak::parse_tags(file.payload));
            std::vector<std::size_t> owners;
            for(const auto& plugin:source.function_plugins)
                if(plugin.name=="Maxsize" && plugin.stored_flag && plugin.container) owners.push_back(*plugin.container);
            if(owners.empty()) continue;
            runtime::Instance instance(source);
            render::FrameSelection selection;selection.measure_only=true;selection.measure=owners;
            render::Result result;
            try {result=render::frame(instance,argv[2],128,96,0,selection);}
            catch(const std::exception& error) {++failures;std::cout<<"FAIL "<<entry.path().filename().string()<<": "<<error.what()<<'\n';continue;}
            for(std::size_t p=0;p<source.function_plugins.size();++p) {
                const auto& plugin=source.function_plugins[p];
                if(plugin.name!="Maxsize" || !plugin.stored_flag || !plugin.container) continue;
                ++plugins;
                const auto owner=*plugin.container;
                runtime::MaxsizeParameters parameters;
                parameters.default_scale_x=instance.function_float(p,"DEFAULT_SCALE_X").value_or(1.0f);
                parameters.default_scale_y=instance.function_float(p,"DEFAULT_SCALE_Y").value_or(1.0f);
                parameters.max_width=instance.function_float(p,"WIDTH_X").value_or(1000.0f);
                parameters.scale_y=instance.function_bool(p,"SCALEY").value_or(false);
                const auto saved=source.containers[owner].transform.scaling.value_or(scene::Vec3{1,1,1});
                std::optional<std::array<float,2>> range;
                std::string bounds_text="none";
                if(const auto found=result.measured.find(owner);found!=result.measured.end()) {
                    range=std::array<float,2>{found->second[0],found->second[3]};
                    bounds_text=std::to_string(found->second[3]-found->second[0]);
                } else ++no_bounds;
                // The SCALEY-off shrink restores the y read that field (the previous
                // Maxsize output), so authored y must already equal DEFAULT_SCALE_Y
                // for the per-frame model to be exact across data changes.
                if(!parameters.scale_y && !close(saved.y,parameters.default_scale_y)) {
                    ++y_state;
                    std::cout<<"Y-STATE "<<entry.path().filename().string()<<" container "<<owner<<" saved_y="<<saved.y
                             <<" default_y="<<parameters.default_scale_y<<'\n';
                }
                const auto got=runtime::maxsize_scaling(parameters,saved,range);
                if(range && double((*range)[1])-(*range)[0]>double(parameters.max_width)) ++shrinking;
                if(close(got.x,saved.x) && close(got.y,saved.y) && close(got.z,saved.z)) {++matched;continue;}
                ++differed;
                std::cout<<"DIFFER "<<entry.path().filename().string()<<" container "<<owner<<" ("<<source.containers[owner].name<<") width="<<bounds_text
                         <<" max="<<parameters.max_width<<" scale_y="<<parameters.scale_y<<" default=("<<parameters.default_scale_x<<','<<parameters.default_scale_y
                         <<") saved=("<<saved.x<<','<<saved.y<<','<<saved.z<<") got=("<<got.x<<','<<got.y<<','<<got.z<<")\n";
            }
        }
        std::cout<<"maxsize_plugins="<<plugins<<" matched_saved_scaling="<<matched<<" differed="<<differed<<" no_bounds="<<no_bounds
                 <<" shrinking_by_bounds="<<shrinking<<" scaley_off_with_saved_y_not_default="<<y_state<<" scene_failures="<<failures<<'\n';
        return differed==0 && failures==0?0:1;
    } catch(const std::exception& error) {
        std::cerr<<"maxsize_saved_state: "<<error.what()<<'\n';return 2;
    }
}
