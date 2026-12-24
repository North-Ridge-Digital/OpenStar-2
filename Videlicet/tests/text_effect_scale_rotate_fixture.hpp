#pragma once
#include "videlicet/text_effect.hpp"
#include <cmath>
#include <stdexcept>

// TextFxScale.evp 10001B20 / TextFxRotate.evp 10001930 share TextFxAlpha's
// amount computation; only the per-character write differs.
inline void test_text_effect_scale_rotate() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* message){if(!ok) throw std::runtime_error(message);};
    const auto near=[](float actual,double expected){return std::isfinite(actual) && std::abs(actual-expected)<2e-5;};
    using Parameters=std::vector<scene::PluginParameter>;
    const auto run=[](std::string text,const std::vector<std::pair<std::string,Parameters>>& plugins) {
        scene::Scene source;source.containers.resize(1);source.containers[0].text_state.emplace();
        source.containers[0].text_state->text=std::move(text);
        for(const auto& [name,parameters]:plugins) {
            scene::FunctionPlugin plugin;plugin.name=name;plugin.container=0;plugin.parameters=parameters;
            source.function_plugins.push_back(plugin);
        }
        return render::text_effect_properties(runtime::Instance(source),0);
    };
    const auto flt=[](const char* n,float v){return scene::PluginParameter{n,1,v};};
    const auto num=[](const char* n,unsigned v){return scene::PluginParameter{n,5,std::uint32_t(v)};};
    const auto flag=[](const char* n,bool v){return scene::PluginParameter{n,3,v};};
    // Static direction: every character receives the same amount (progress 50 -> 0.5).
    {
        const auto out=run("ABCD",{{"TFxScale",{num("direction",3),flt("progress",50)}}});
        require(out.size()==5,"TFxScale changed the character count");
        for(unsigned i=0;i<4;++i) {
            require(out[i].use_scaling==1 && near(out[i].scaling.x,1) && near(out[i].scaling.y,0.5) && near(out[i].scaling.z,1),
                    "TFxScale default axis is Y with begin 0 / end 1");
            // Default anchors: horizontal Center (1), vertical Base (2) -> table[3*2+1]=7.
            require(out[i].use_center==7 && out[i].center.x==0 && out[i].center.y==0 && out[i].center.z==0 && !out[i].center_updates_position,
                    "TFxScale anchor code differs");
        }
        // The trailing line feed is filtered by ignore_newline, and excluded
        // characters receive amount 1 (end value), exactly like TFxAlpha.
        require(out[4].use_scaling==1 && near(out[4].scaling.y,1),"TFxScale excluded-character amount differs");
    }
    // Axis selection and unlocked per-axis ranges.
    {
        const auto locked=run("A",{{"TFxScale",{num("direction",3),flt("progress",50),num("use_axis",6),flag("lock_axis",true),
                                              flt("begin",2),flt("end",6)}}});
        require(near(locked[0].scaling.x,4) && near(locked[0].scaling.y,4) && near(locked[0].scaling.z,4),"TFxScale XYZ locked range");
        const auto xz=run("A",{{"TFxScale",{num("direction",3),flt("progress",50),num("use_axis",4),flag("lock_axis",true),
                                          flt("begin",2),flt("end",6)}}});
        require(near(xz[0].scaling.x,4) && near(xz[0].scaling.y,1) && near(xz[0].scaling.z,4),"TFxScale XZ selection");
        const auto unlocked=run("A",{{"TFxScale",{num("direction",3),flt("progress",50),num("use_axis",6),flag("lock_axis",false),
                                                flt("begin",100),flt("end",200),flt("begin_x",1),flt("end_x",3),
                                                flt("begin_y",2),flt("end_y",4),flt("begin_z",10),flt("end_z",20)}}});
        require(near(unlocked[0].scaling.x,2) && near(unlocked[0].scaling.y,3) && near(unlocked[0].scaling.z,15),
                "TFxScale unlocked per-axis ranges (begin/end are ignored)");
    }
    // Anchor table 3,4,5 / 9,10,11 / 6,7,8 / 12,13,14 indexed [3*anchor_v+anchor_h].
    {
        const int expected[4][3]{{3,4,5},{9,10,11},{6,7,8},{12,13,14}};
        for(unsigned v=0;v<4;++v) for(unsigned h=0;h<3;++h) {
            const auto out=run("A",{{"TFxScale",{num("direction",3),num("anchor_h",h),num("anchor_v",v)}},
                                    {"TFxRotate",{num("direction",3),num("anchor_h",h),num("anchor_v",v)}}});
            require(out[0].use_center==unsigned(expected[v][h]),"TextFx anchor table differs");
        }
        bool rejected=false;
        try {(void)run("A",{{"TFxScale",{num("direction",3),num("anchor_v",4)}}});}
        catch(const std::runtime_error&){rejected=true;}
        require(rejected,"TextFx accepted an out-of-range anchor");
    }
    // TFxRotate: begin -90 / end 0 defaults, Y axis default, other axes zero.
    {
        const auto out=run("AB",{{"TFxRotate",{num("direction",3),flt("progress",50)}}});
        require(out[0].use_rotation==1 && near(out[0].rotation.x,0) && near(out[0].rotation.y,-45) && near(out[0].rotation.z,0),
                "TFxRotate default Y rotation");
        const auto z=run("A",{{"TFxRotate",{num("direction",3),flt("progress",25),num("use_axis",2),flt("begin",10),flt("end",50)}}});
        require(near(z[0].rotation.x,0) && near(z[0].rotation.y,0) && near(z[0].rotation.z,20),"TFxRotate Z rotation");
        const auto x=run("A",{{"TFxRotate",{num("direction",3),flt("progress",100),num("use_axis",0),flt("begin",10),flt("end",50)}}});
        require(near(x[0].rotation.x,50) && near(x[0].rotation.y,0),"TFxRotate X rotation");
    }
    // Same amount as TFxAlpha for every direction: alpha 0..100 vs scale.y / rotation.x 0..1.
    for(unsigned direction=0;direction<7;++direction) for(unsigned smooth=0;smooth<2;++smooth) {
        const Parameters common{num("direction",direction),flt("progress",37),num("interpolate",smooth),flt("effect_range",2)};
        auto alpha_parameters=common;alpha_parameters.push_back(flt("alpha_begin",0));alpha_parameters.push_back(flt("alpha_end",100));
        auto scale_parameters=common;scale_parameters.push_back(flt("begin",0));scale_parameters.push_back(flt("end",1));
        auto rotate_parameters=common;rotate_parameters.push_back(flt("begin",0));rotate_parameters.push_back(flt("end",1));
        rotate_parameters.push_back(num("use_axis",0));
        const auto a=run("ABCDE",{{"TFxAlpha",alpha_parameters}});
        const auto s=run("ABCDE",{{"TFxScale",scale_parameters}});
        const auto r=run("ABCDE",{{"TFxRotate",rotate_parameters}});
        for(unsigned i=0;i<5;++i)
            require(near(s[i].scaling.y,a[i].alpha) && near(r[i].rotation.x,a[i].alpha),"TFxScale/TFxRotate amount differs from TFxAlpha");
    }
    // Plugins compose: each only replaces its own masked fields.
    {
        const auto out=run("A",{{"TFxAlpha",{num("direction",3),flt("progress",50),flt("alpha_begin",0),flt("alpha_end",100)}},
                                {"TFxScale",{num("direction",3),flt("progress",50),num("use_axis",0)}},
                                {"TFxRotate",{num("direction",3),flt("progress",50),num("use_axis",2),flt("begin",0),flt("end",90)}}});
        require(out[0].use_alpha==2 && near(out[0].alpha,0.5) && out[0].use_scaling==1 && near(out[0].scaling.x,0.5) &&
                out[0].use_rotation==1 && near(out[0].rotation.z,45),"TFx plugins on one container did not compose");
    }
}
