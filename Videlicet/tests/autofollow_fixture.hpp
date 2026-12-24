#pragma once
#include "videlicet/autofollow.hpp"
inline void test_autofollow() {
    using namespace videlicet;
    const auto require=[](bool ok){if(!ok) throw std::runtime_error("Autofollow regression");};
    // Nine center combinations, both directions; interpolated endpoint is
    // relative to reference POSITION, not its edge. Progress is not clamped.
    for(int previous=0;previous<3;++previous) for(int local=0;local<3;++local) {
        const float positive=10+(2-previous)*20+local*3+5;
        const float negative=10-previous*20-(2-local)*3-5;
        require(runtime::autofollow_axis(10,20,2,6,1,previous,local,false,5,100,0)==positive);
        require(runtime::autofollow_axis(10,20,2,6,1,previous,local,true,5,100,0)==negative);
        require(runtime::autofollow_axis(10,20,2,6,1,previous,local,false,5,100,50)==(positive+110)/2);
        require(runtime::autofollow_axis(10,20,2,6,1,previous,local,true,5,100,100)==-90);
    }
    require(runtime::autofollow_axis(10,20,-2,6,-1,0,0,false,5,0,0)==-25);
    require(runtime::autofollow_axis(10,20,-2,6,-1,0,0,true,5,0,0)==11);
    require(runtime::autofollow_axis(10,20,2,6,1,0,0,false,5,100,200)==165);
    scene::Scene s;s.containers.resize(5);s.roots={0};
    s.containers[0].children={1,3};s.containers[1].parent=0;s.containers[1].children={2};
    s.containers[2].parent=1;s.containers[3].parent=0;s.containers[3].children={4};s.containers[4].parent=3;
    s.containers[1].transform.position=scene::Vec3{10,0,0};
    s.containers[1].transform.scaling=scene::Vec3{2,1,1};
    for(auto i:{2,4}) {
        auto& c=s.containers[i];c.geometry_kind=4;c.geometry_active=true;c.plugin_names={"Rectangle"};
        c.geometry_parameters["width"]=20;c.geometry_parameters["height"]=20;
        c.material_enabled=true;c.color=std::array<float,4>{1,0,0,1};
    }
    s.containers[3].transform.position=scene::Vec3{-80,7,0};
    scene::FunctionPlugin p;p.name="Autofollow";p.stored_flag=1;p.container=3;
    p.parameters={{"WHICH_CONTAINER",5,std::uint32_t(2)},{"REFER_CONTAINER",16,std::string("T0/1/1")},
                  {"DEFAULT_DISTANCE",1,5.0f},{"DIRECTION",5,std::uint32_t(0)}};
    s.function_plugins={p};
    const auto render=[&](){return render::frame(runtime::Instance(s),{},128,96);};
    auto first=render();require(first.skipped==0 && first.warnings.empty() && first.layout_changes.size()==1);
    require(first.layout_changes[0].after.x==55 && first.layout_changes[0].after.y==7);
    require(first.layout_changes[0].reference_extent==20);
    require(s.containers[3].transform.position->x==-80); // source stays authored
    s.containers[2].geometry_parameters["width"]=40;
    auto wider=render();require(wider.layout_changes[0].after.x==95 && wider.image.rgba!=first.image.rgba);
    require(render().image.rgba==wider.image.rgba); // repeated renders do not drift
    s.containers[2].alpha_active=true;s.containers[2].transform.alpha=0;
    require(render().layout_changes[0].after.x==95); // alpha does not remove bounds
    s.containers[2].visible=false;require(render().layout_changes[0].after.x==15);
    s.containers[2].visible=true;
    std::get<std::string>(s.function_plugins[0].parameters[1].value)="T0/9";
    require(render().layout_changes.empty());
    s.function_plugins[0].parameters[0].value=std::uint32_t(0); // previous sibling
    require(render().layout_changes[0].after.x==95);
    s.function_plugins[0].parameters[0].value=std::uint32_t(1); // first sibling
    require(render().layout_changes[0].after.x==95);
    s.function_plugins[0].stored_flag=0;require(render().layout_changes.empty());
    s.function_plugins[0].stored_flag=1;
    // Director-sampled float parameters feed the callback, preserving Y.
    s.containers[3].director_name="Default";
    scene::FunctionPlugin::ParameterChannel lane;lane.name="DEFAULT_DISTANCE";lane.kind=3;
    lane.channel.keys.resize(2);lane.channel.keys[0].time=0;lane.channel.keys[0].value={5};
    lane.channel.keys[1].time=1;lane.channel.keys[1].value={25};
    s.function_plugins[0].parameter_channels={lane};
    runtime::Instance instance(s);instance.configure_playback(1.0/30);instance.show_director(0,1);
    auto sampled=render::frame(instance,{},128,96);require(sampled.layout_changes[0].after.x==115);
    instance.show_director(0,0);require(render::frame(instance,{},128,96).layout_changes[0].after.x==95);
    for(unsigned axis:{1,2}) {
        s.function_plugins[0].parameters[3].value=axis;
        s.function_plugins[0].parameters.push_back({axis==1?"Y_PREV_CENTER":"Z_PREV_CENTER",5,std::uint32_t(0)});
        s.function_plugins[0].parameters.push_back({axis==1?"Y_LOCAL_CENTER":"Z_LOCAL_CENTER",5,std::uint32_t(0)});
        const auto change=render().layout_changes[0];require(change.after.x==-80);
        require(axis==1?change.after.y==25:change.after.z==5);
    }
}
