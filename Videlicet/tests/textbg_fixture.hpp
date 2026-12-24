#pragma once
#include "videlicet/textbg.hpp"
inline void test_textbg() {
    using namespace videlicet;
    const auto check=[](bool ok) {if(!ok) throw std::runtime_error("TextBG regression");};
    scene::Transform reference,background;
    reference.center=scene::Vec3{1,2,0};reference.scaling=scene::Vec3{2,3,1};reference.position=scene::Vec3{10,20,0};
    background.scaling=scene::Vec3{2,4,1};background.center=scene::Vec3{3,4,0};background.position=scene::Vec3{7,8,9};
    auto sized=runtime::textbg_size({0,0,0},{10,4,0},reference,background,false,2,1,1,6,7,2,3,true,true);
    check(sized.width==23 && sized.height==5.5f && sized.position.x==18 && sized.position.y==29 && sized.position.z==9);
    auto parent=runtime::textbg_size({0,0,0},{10,4,0},reference,background,true,2,1,1,6,7,2,3,true,true);
    check(parent.width==18 && parent.height==3.5f && parent.position.x==1 && parent.position.y==-1);
    auto x=runtime::textbg_size({0,0,0},{10,4,0},reference,background,true,0,1,1,0,0,0,0,true,true);
    check(x.position.y==8 && x.position.z==9);
    auto y=runtime::textbg_size({0,0,0},{10,4,0},reference,background,true,1,1,1,0,0,0,0,true,true);
    check(y.position.x==7);
    auto empty=runtime::textbg_size({},{},scene::Transform{},scene::Transform{},true,2,1,1,6,7,2,3,true,true);
    check(!empty.active && empty.width==0.005f && empty.height==0.005f);
    scene::Scene source;source.containers.resize(4);source.roots={0,3};
    source.containers[0].children={1,2};source.containers[1].parent=0;source.containers[2].parent=0;
    for(auto id:{1,2}) {
        auto& c=source.containers[id];c.geometry_kind=4;c.geometry_active=true;c.plugin_names={"Rectangle"};
        c.geometry_parameters={{"width",20},{"height",10}};c.color=std::array<float,4>{1,1,1,1};c.material_enabled=true;
    }
    scene::FunctionPlugin bg;bg.name="TextBG";bg.container=1;bg.stored_flag=1;
    bg.parameters={{"m_iWhichTextContainer",5,std::uint32_t(2)},{"m_iDirection",5,std::uint32_t(2)},
        {"m_iRightMargin",2,std::uint32_t(6)},{"m_iLeftMargin",2,std::uint32_t(7)},
        {"m_iBottomMargin",2,std::uint32_t(2)},{"m_iTopMargin",2,std::uint32_t(2)}};
    scene::FunctionPlugin follow;follow.name="Autofollow";follow.container=3;follow.stored_flag=1;
    follow.parameters={{"WHICH_CONTAINER",5,std::uint32_t(2)},{"REFER_CONTAINER",16,std::string("T0/1")},{"DEFAULT_DISTANCE",1,5.0f}};
    // Deliberately list Autofollow first: it must see the updated geometry.
    source.function_plugins={follow,bg};runtime::Instance instance(source);
    const auto render=[&] {return render::frame(instance,{},128,96);};
    auto first=render();check(first.warnings.empty() && first.skipped==0 && first.textbg_changes.size()==1);
    check(first.textbg_changes[0].width==46 && first.textbg_changes[0].height==18);
    check(first.layout_changes.at(0).reference_extent==46 && first.layout_changes.at(0).after.x==51);
    instance.set_geometry_parameter(2,"width",5);auto shorter=render();
    check(shorter.textbg_changes[0].width==31 && shorter.layout_changes[0].after.x==36);
    check(render().image.rgba==shorter.image.rgba);
    check(instance.geometry_parameters(1).at("width")==20); // No authored-state mutation.
    instance.set_geometry_parameter(2,"width",90);check(render().textbg_changes[0].width==116);
    source.function_plugins[1].stored_flag=0;
    check(render::frame(runtime::Instance(source),{},128,96).textbg_changes.empty());

    // SCALE mode math (UpdateScaleByPrev 10001762 / UpdateScaleByParent 1000220F), values
    // derived by hand from the decompile. Background subtree box is -50..50 in X and Y.
    const auto near=[&](float a,float b) {return std::abs(a-b)<0.001f;};
    const scene::Vec3 box_low{-50,-50,0},box_high{50,50,0};
    // Prev: reference transform applies (x: 12..32, y: 26..38); w=20+2*13=46, h=12+2*5=22.
    auto prev=runtime::textbg_scale({0,0,0},{10,4,0},reference,background,box_low,box_high,false,2,6,7,2,3,true,true);
    check(near(prev.width,46) && near(prev.height,22) && near(prev.scaling.x,0.46f) && near(prev.scaling.y,0.22f) &&
          near(prev.scaling.z,1) && near(prev.position.x,19.62f) && near(prev.position.y,32.12f) && near(prev.position.z,9));
    // Parent: raw bounds (10x4, centre 5,2); w=10+26=36, h=4+10=14.
    auto by_parent=runtime::textbg_scale({0,0,0},{10,4,0},reference,background,box_low,box_high,true,2,6,7,2,3,true,true);
    check(near(by_parent.scaling.x,0.36f) && near(by_parent.scaling.y,0.14f) &&
          near(by_parent.position.x,2.92f) && near(by_parent.position.y,2.44f));
    // Direction 0 (X only) keeps the existing Y scale and Y position; no vertical margins.
    auto only_x=runtime::textbg_scale({0,0,0},{10,4,0},reference,background,box_low,box_high,false,0,6,7,2,3,true,true);
    check(near(only_x.scaling.x,0.46f) && only_x.scaling.y==4 && near(only_x.height,12) && only_x.position.y==8);
    // Direction 1 (Y only) keeps the existing X scale and X position.
    auto only_y=runtime::textbg_scale({0,0,0},{10,4,0},reference,background,box_low,box_high,false,1,6,7,2,3,true,true);
    check(only_y.scaling.x==2 && near(only_y.scaling.y,0.22f) && only_y.position.x==7);
    // Empty reference: hidden, scale floored at 0.005 (Prev) and a zero box floors Parent.
    auto empty_scale=runtime::textbg_scale({},{},scene::Transform{},scene::Transform{},box_low,box_high,false,2,6,7,2,3,true,true);
    check(!empty_scale.active && empty_scale.scaling.x==0.005f && empty_scale.scaling.y==0.005f);
    auto zero_box=runtime::textbg_scale({0,0,0},{10,4,0},reference,background,{},{},true,2,6,7,2,3,true,true);
    check(zero_box.scaling.x==0.005f && zero_box.scaling.y==0.005f);

    // Render level: a Fade_Rectangle background (100x100 mesh) in SCALE mode follows the
    // next sibling's 20x10 rectangle plus margins (46x18): scale 0.46/0.18, position (-1,0).
    auto scale_source=source;
    scale_source.containers[1].plugin_names={"Fade_Rectangle"};
    scale_source.containers[1].geometry_parameters={{"width",100},{"height",100},{"blend",5}};
    scale_source.function_plugins={bg};scale_source.function_plugins[0].stored_flag=1;
    scale_source.function_plugins[0].parameters.push_back({"m_iSizeParam",5,std::uint32_t(1)});
    auto scaled=render::frame(runtime::Instance(scale_source),{},128,96);
    check(scaled.warnings.empty() && scaled.textbg_changes.size()==1);
    check(near(scaled.textbg_changes[0].width,46) && near(scaled.textbg_changes[0].height,18));
    check(near(scaled.textbg_changes[0].position.x,-1) && near(scaled.textbg_changes[0].position.y,0));
    // The same background in W/H mode writes its width/height parameters (Fade_Rectangle registration).
    auto wh_source=scale_source;
    wh_source.function_plugins[0].parameters.back().value=std::uint32_t(0);
    auto sized_fade=render::frame(runtime::Instance(wh_source),{},128,96);
    check(sized_fade.warnings.empty() && sized_fade.textbg_changes.size()==1);
    check(near(sized_fade.textbg_changes[0].width,46) && near(sized_fade.textbg_changes[0].height,18));
}
