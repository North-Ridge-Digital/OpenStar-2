#pragma once
#include "videlicet/maxsize.hpp"
#include <limits>
inline void test_maxsize() {
    using namespace videlicet;
    const auto require=[](bool ok){if(!ok) throw std::runtime_error("Maxsize regression");};
    // Pure math (Maxsize.evp 1000111B): default scale, shrink to WIDTH_X, and
    // the SCALEY-off quirk that restores the pre-plugin Y rather than the default.
    {
        runtime::MaxsizeParameters p;p.default_scale_x=0.5f;p.default_scale_y=0.25f;p.max_width=100;
        const scene::Vec3 pose{9,7,3};
        auto fits=runtime::maxsize_scaling(p,pose,std::array<float,2>{-20,60}); // width 80 <= 100
        require(fits.x==0.5f && fits.y==0.25f && fits.z==3);
        auto exact=runtime::maxsize_scaling(p,pose,std::array<float,2>{0,100}); // not strictly greater
        require(exact.x==0.5f && exact.y==0.25f);
        auto shrunk=runtime::maxsize_scaling(p,pose,std::array<float,2>{-100,100}); // width 200
        require(shrunk.x==0.25f && shrunk.y==7 && shrunk.z==3);
        p.scale_y=true;
        auto both=runtime::maxsize_scaling(p,pose,std::array<float,2>{-100,100});
        require(both.x==0.25f && both.y==0.125f);
        require(runtime::maxsize_scaling(p,pose,std::nullopt).x==0.5f); // no geometry: default scale only
        p.max_width=0;
        require(runtime::maxsize_scaling(p,pose,std::array<float,2>{0,10}).x==0);
        bool threw=false;
        try {runtime::maxsize_scaling(p,pose,std::array<float,2>{0,std::numeric_limits<float>::infinity()});}
        catch(const std::exception&) {threw=true;}
        require(threw);
    }
    // Through the renderer: a Rectangle container with a Maxsize plugin.
    scene::Scene s;s.containers.resize(1);s.roots={0};
    auto& c=s.containers[0];c.geometry_kind=4;c.geometry_active=true;c.plugin_names={"Rectangle"};
    c.geometry_parameters["width"]=40;c.geometry_parameters["height"]=40;
    c.material_enabled=true;c.color=std::array<float,4>{1,0,0,1};
    const auto extent=[](const render::Result& r) {
        int x0=1<<30,x1=-1,y0=1<<30,y1=-1;
        for(unsigned y=0;y<r.image.height;++y) for(unsigned x=0;x<r.image.width;++x) {
            const auto* px=&r.image.rgba[(size_t(y)*r.image.width+x)*4];
            if(px[0]>200 && px[1]<60 && px[2]<60) {x0=std::min(x0,int(x));x1=std::max(x1,int(x));y0=std::min(y0,int(y));y1=std::max(y1,int(y));}
        }
        return std::array<int,2>{x1<x0?0:x1-x0+1,y1<y0?0:y1-y0+1};
    };
    const auto render=[&]() {return render::frame(runtime::Instance(s),{},128,96);};
    const auto near_int=[](int a,int b){return std::abs(a-b)<=2;};
    const auto base=render();const auto base_extent=extent(base);
    require(base_extent[0]>8 && base_extent[1]>8 && base.skipped==0);
    scene::FunctionPlugin p;p.name="Maxsize";p.stored_flag=1;p.container=0;
    const auto set=[&](float dx,float dy,float width,bool scale_y) {
        p.parameters={{"DEFAULT_SCALE_X",1,dx},{"DEFAULT_SCALE_Y",1,dy},{"WIDTH_X",1,width},{"SCALEY",3,scale_y}};
        s.function_plugins={p};
    };
    // Width 40 fits under 100: plugin present but the render is unchanged.
    set(1,1,100,false);require(render().image.rgba==base.image.rgba);
    // Shrink to half width: x scales by 20/40, y untouched (SCALEY off).
    set(1,1,20,false);
    {const auto e=extent(render());require(near_int(e[0],base_extent[0]/2) && near_int(e[1],base_extent[1]));}
    // SCALEY on: both axes shrink.
    set(1,1,20,true);
    {const auto e=extent(render());require(near_int(e[0],base_extent[0]/2) && near_int(e[1],base_extent[1]/2));}
    // Default scale applies when the width fits.
    set(0.5f,0.5f,100,false);
    {const auto e=extent(render());require(near_int(e[0],base_extent[0]/2) && near_int(e[1],base_extent[1]/2));}
    // The SCALEY-off shrink restores the authored Y (here 2), not DEFAULT_SCALE_Y (0.5).
    c.transform.scaling=scene::Vec3{1,2,1};
    set(1,0.5f,20,false);
    {const auto e=extent(render());require(near_int(e[0],base_extent[0]/2) && near_int(e[1],base_extent[1]*2));}
    // A width that fits uses DEFAULT_SCALE_Y instead.
    set(1,0.5f,100,false);
    {const auto e=extent(render());require(near_int(e[0],base_extent[0]) && near_int(e[1],base_extent[1]/2));}
    // Inactive plugin leaves the authored scaling alone.
    p.stored_flag=0;s.function_plugins={p};
    {const auto e=extent(render());require(near_int(e[0],base_extent[0]) && near_int(e[1],base_extent[1]*2));}
}
// Mute.evp: m_iMute 0 ("Off") clears CONTAINER::m_bDrawGeometryActive, which
// CONTAINER::draw tests next to geometry_active. Children still draw.
inline void test_mute() {
    using namespace videlicet;
    const auto require=[](bool ok){if(!ok) throw std::runtime_error("Mute regression");};
    scene::Scene s;s.containers.resize(2);s.roots={0};
    s.containers[0].children={1};s.containers[1].parent=0;
    for(std::size_t i=0;i<2;++i) {
        auto& c=s.containers[i];c.geometry_kind=4;c.geometry_active=true;c.plugin_names={"Rectangle"};
        c.geometry_parameters["width"]=40;c.geometry_parameters["height"]=40;
        c.material_enabled=true;c.color=std::array<float,4>{1,0,0,1};
    }
    s.containers[1].transform.position=scene::Vec3{60,0,0};
    scene::FunctionPlugin p;p.name="Mute";p.stored_flag=1;p.container=0;
    const auto render=[&](int mute) {
        p.parameters={{"m_iMute",5,std::uint32_t(mute)}};s.function_plugins={p};
        return render::frame(runtime::Instance(s),{},128,96);
    };
    const auto on=render(1);const auto off=render(0);
    require(on.skipped==0 && off.skipped==0);
    require(on.drawn==2 && off.drawn==1); // the muted container's own geometry is skipped, the child draws
    require(on.image.rgba!=off.image.rgba);
    p.stored_flag=0;require(render(0).drawn==2); // inactive plugin does not apply
    s.function_plugins.clear();require(render::frame(runtime::Instance(s),{},128,96).drawn==2);
}

