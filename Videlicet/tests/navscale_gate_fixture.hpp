#pragma once
#include "videlicet/unprojected.hpp"
#include "videlicet/navigator.hpp"
// NavScale runs from OnExecPerField (10001590), which the engine reaches only through
// CONTAINER::calculate_local_data 0058E8E0: a container is visited when
// `function != nullptr || (active && scaling > 0)` holds for it and every ancestor. A label-design
// template under an inactive "Designs" folder is not visited, so its scaling is whatever the scene
// saved until a design INIT sends 'RFSH' (the containers being measured here stand in for that).
// docs/NAVSCALE_EVIDENCE.md.
inline void test_navscale_gate_render() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* why){if(!ok) throw std::runtime_error(why);};
    const auto image_with=[](georef::Unprojected window,std::array<std::uint8_t,4> colour) {
        render::Image image;image.width=image.height=2;
        for(int i=0;i<4;++i) image.rgba.insert(image.rgba.end(),colour.begin(),colour.end());
        image.georeference=georef::unprojected_record(window);
        return image;
    };
    render::FrameResources resources;resources.decoded_assets=std::make_shared<render::FrameResources::DecodedAssets>();
    const auto prefix=std::filesystem::absolute(".").lexically_normal().generic_string()+"/";
    georef::Unprojected world;world.west=-100;world.east=-80;world.south=30;world.north=40;
    georef::Unprojected live;live.west=-92;live.east=-88;live.south=34;live.north=36;
    resources.decoded_assets->images[prefix+"IMAGE*ng-base"]=image_with(world,{128,128,128,255});
    resources.decoded_assets->images[prefix+"IMAGE*ng-live"]=image_with(live,{0,255,0,255});
    const auto uint_param=[](const char* name,std::uint32_t value) {
        scene::PluginParameter p;p.name=name;p.type=2;p.value=value;return p;
    };
    const auto float_param=[](const char* name,float value) {
        scene::PluginParameter p;p.name=name;p.type=1;p.value=value;return p;
    };
    scene::Scene source;
    // 0 base map, 1 live map window with FocusOnMap (navigator distance), then the NavScale cases.
    // 2 "Designs": inactive, no function; its children 3 and 4 are templates (authored scaling 0.5).
    // 5 "Live" (active) with child 6. 7 "Folder": inactive but it carries NavScale (a function), child 8.
    source.containers.resize(9);source.roots={0,2,5,7};
    source.containers[0].children={1};source.containers[1].parent=0;
    source.containers[2].children={3,4};source.containers[3].parent=2;source.containers[4].parent=2;
    source.containers[5].children={6};source.containers[6].parent=5;
    source.containers[7].children={8};source.containers[8].parent=7;
    source.containers[2].name="Designs";source.containers[2].visible=false;
    source.containers[7].name="Folder";source.containers[7].visible=false;
    auto& base=source.containers[0];auto& child=source.containers[1];
    base.geometry_kind=4;base.plugin_names={"GeoImage"};base.geometry_active=false;
    base.geometry_parameters={{"Tesselation",2},{"UseBaseMap",0},{"MapSize",200}};
    base.texture_refs={"IMAGE*ng-base"};base.texture_active=false;
    child.geometry_kind=4;child.geometry_active=true;child.plugin_names={"GeoImage"};
    child.geometry_parameters={{"Tesselation",2},{"UseBaseMap",1},{"MapSize",100},{"cropMode",0},{"Z",0}};
    child.geometry_strings["BaseContainer"]="";
    child.texture_refs={"IMAGE*ng-live"};child.texture_active=true;
    child.material_enabled=true;child.color=std::array<float,4>{1,1,1,1};
    child.texture_state.emplace();child.texture_state->type=1;
    for(const std::size_t index:{3,4,6,8}) {
        auto& c=source.containers[index];
        c.geometry_kind=4;c.geometry_active=true;c.plugin_names={"Rectangle"};
        c.material_enabled=true;c.color=std::array<float,4>{0,0,1,1};
    }
    for(const std::size_t index:{3,4,6,8}) source.containers[index].transform.scaling=scene::Vec3{0.5f,0.5f,0.5f};
    source.cameras.resize(2);source.cameras[1].fovy=45;
    scene::FunctionPlugin focus;focus.name="FocusOnMap";focus.container=1;focus.stored_flag=1;
    focus.parameters={uint_param("PositionSource",0),uint_param("DistCalcMode",3),float_param("fExtraZoom",3),
                      float_param("Pan",0),float_param("FlatTilt",0),float_param("fDeltaLong",0),float_param("fDeltaLat",0),
                      uint_param("Camera",2)};
    source.function_plugins={focus};
    for(const std::size_t owner:{3,4,6,7,8}) {
        scene::FunctionPlugin nav;nav.name="NavScale";nav.container=owner;nav.stored_flag=1;
        nav.parameters={float_param("scale",100)};
        source.function_plugins.push_back(nav);
    }
    const auto render=[&](std::vector<std::size_t> measure) {
        render::FrameSelection selection;selection.camera=1;selection.measure=std::move(measure);
        return render::frame(runtime::Instance(source),{},128,96,0,selection,resources);
    };
    const auto extent=[&](const render::Result& frame,std::size_t container) {
        const auto found=frame.measured.find(container);
        require(found!=frame.measured.end(),"measured box missing");
        return found->second[3]-found->second[0];
    };
    const auto change_for=[&](const render::Result& frame,std::size_t container)->const render::Result::NavScaleChange& {
        for(const auto& change:frame.navscale_changes) if(change.container==container) return change;
        throw std::runtime_error("NavScale change missing for a container");
    };
    const auto plain=render({2,5,7});
    require(plain.navscale_changes.size()==5,"every NavScale plugin should report its computed scale");
    const float computed=plain.navscale_changes.front().scale;
    require(computed>0 && computed<0.5f,"computed NavScale scale is not a small positive value");
    for(const auto& change:plain.navscale_changes) require(change.scale==computed,"the plugins share one navigator distance and scale");
    // Visited by calculate_local_data: the active Live subtree, and the inactive Folder because it carries a function.
    require(change_for(plain,6).per_field && change_for(plain,7).per_field && change_for(plain,8).per_field,
            "containers calculate_local_data visits must run NavScale per field");
    // Not visited: the templates under the inactive Designs folder, which has no function.
    require(!change_for(plain,3).per_field && !change_for(plain,4).per_field,"templates under an inactive folder were visited");
    const float live_extent=extent(plain,5),folder_extent=extent(plain,7),designs_extent=extent(plain,2);
    require(live_extent>0 && std::fabs(live_extent-folder_extent)<1e-6f,"visited containers must be scaled by the computed NavScale value");
    // The templates keep the authored 0.5 until a design refreshes them: Designs' box is 0.5/computed times the visited box.
    require(std::fabs(designs_extent/live_extent-0.5f/computed)<1e-3f*(0.5f/computed),
            "an unvisited NavScale container was scaled per field (the saved scaling is what the engine keeps)");
    // 'RFSH' from the design INIT (the measured designs) applies the computed value.
    const auto refreshed=render({2,3,4});
    require(change_for(refreshed,3).per_field==false,"RFSH does not make the container visited");
    require(std::fabs(extent(refreshed,2)-live_extent)<1e-6f,"a refreshed design did not take the computed NavScale value");
    // Refreshing one of the two templates leaves the other at the saved scaling (the box is the union).
    const auto one=render({2,3});
    require(std::fabs(extent(one,2)-designs_extent)<1e-6f,"the union box follows the larger, unrefreshed template");
}
