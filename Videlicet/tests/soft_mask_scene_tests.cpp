// SoftMask SHADER loading on a saved HD scene (CONTAINER::Load 578FF0 2B00 / 0356,
// SHADER_PLUGIN::Load 478A50, AN_SHADER_PLUGIN 2B03). Exits 77 when the HD unit
// copy is not mounted.
#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/runtime.hpp"
#include <algorithm>
#include <cmath>
#include <optional>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet;

static void check(bool ok,const std::string& what) {if(!ok) throw std::runtime_error(what);}

int main(int argc,char** argv) {
    try {
        if(argc<2) {std::cerr<<"usage: soft_mask_scene_tests <HD scene dir>\n";return 2;}
        const auto path=std::filesystem::path(argv[1])/"domestic"/"AzulLDL"/"Main"/"Hourly.peak";
        if(!std::filesystem::exists(path)) {std::cout<<"skipped: "<<path.string()<<" not mounted\n";return 77;}
        const auto file=peak::load(path);
        const auto scene=scene::read(file,peak::parse_tags(file.payload));
        std::size_t shaders=0,active=0,lanes=0;
        std::optional<std::size_t> animated;
        for(std::size_t i=0;i<scene.containers.size();++i) {
            const auto& c=scene.containers[i];
            if(!c.shader) {check(!c.shader_active,"active flag without shader on "+c.name);continue;}
            ++shaders;active+=c.shader_active;
            check(c.shader->plugin=="SoftMask","unexpected shader plugin "+c.shader->plugin);
            for(const auto& lane:c.shader->parameter_channels) if(lane.name=="Progress" && lane.kind==3) {
                ++lanes;
                if(!animated && lane.channel.keys.size()>=2 &&
                   std::abs(lane.channel.keys[0].value.at(0)-114.4f)<1e-3f) animated=i;
            }
        }
        std::cout<<"SoftMask shaders "<<shaders<<", active "<<active<<", Progress lanes "<<lanes<<"\n";
        check(shaders>=4 && active==shaders,"SoftMask shaders not loaded");
        check(lanes>=1 && animated,"Progress lane not loaded");
        const auto& shader=*scene.containers[*animated].shader;
        // Saved 021F values: Rotation 180, GradientWidth 36.9, CenterX/Y 50, both flags off.
        check(shader.floats.at("Rotation")==180 && std::abs(shader.floats.at("GradientWidth")-36.9f)<1e-4f &&
              shader.floats.at("CenterX")==50 && shader.floats.at("CenterY")==50,"stored float parameters");
        check(shader.bools.at("Invert")==false && shader.bools.at("MirrorGradient")==false,"stored flags");
        check(!shader.floats.contains("uCenterPoint"),"vec2 uniform stored as a float");
        const auto& keys=std::find_if(shader.parameter_channels.begin(),shader.parameter_channels.end(),
                                      [](const auto& l){return l.name=="Progress";})->channel.keys;
        check(std::abs(keys[1].value.at(0)+63.7f)<1e-3f && std::abs(keys[1].time-4.0f/3)<1e-4f,"second Progress key");
        runtime::Instance instance(scene);
        instance.seek_stage(0);
        const float start=instance.shader_floats(*animated).at("Progress");
        instance.seek_stage(30);
        const float late=instance.shader_floats(*animated).at("Progress");
        std::cout<<"Progress at 0 s "<<start<<", at 30 s "<<late<<"\n";
        check(start!=late,"Progress lane not evaluated");
        std::cout<<"soft mask scene tests passed\n";
        return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}
