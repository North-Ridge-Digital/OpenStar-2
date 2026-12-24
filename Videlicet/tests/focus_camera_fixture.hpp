#pragma once
#include "videlicet/unprojected.hpp"
#include "videlicet/navigator.hpp"
// FocusOnMap keeps the camera it drives over the live map window
// (CFocusOnMap::UpdateCameraNow 100018E0 -> CNavigatorCamera::Update 100060F0 ->
// setReverseCamFlat 10005AD0), so a basemap pushed for another place is framed
// instead of rendering off screen (the "black basemap").
inline void test_focus_camera_render() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* why){if(!ok) throw std::runtime_error(why);};
    const auto image_with=[](georef::Unprojected window,std::array<std::uint8_t,4> colour) {
        render::Image image;image.width=image.height=2;
        for(int i=0;i<4;++i) image.rgba.insert(image.rgba.end(),colour.begin(),colour.end());
        image.georeference=georef::unprojected_record(window);
        return image;
    };
    const auto window=[](double west,double south) {
        georef::Unprojected w;w.west=west;w.east=west+4;w.south=south;w.north=south+2;return w;
    };
    render::FrameResources resources;resources.decoded_assets=std::make_shared<render::FrameResources::DecodedAssets>();
    const auto prefix=std::filesystem::absolute(".").lexically_normal().generic_string()+"/";
    georef::Unprojected world;world.west=-100;world.east=-80;world.south=30;world.north=40;
    resources.decoded_assets->images[prefix+"IMAGE*fc-base"]=image_with(world,{128,128,128,255});
    // Two live windows of the same size at different places.
    resources.decoded_assets->images[prefix+"IMAGE*fc-a"]=image_with(window(-92,34),{0,255,0,255});
    resources.decoded_assets->images[prefix+"IMAGE*fc-b"]=image_with(window(-86,32),{0,255,0,255});
    const auto uint_param=[](const char* name,std::uint32_t value) {
        scene::PluginParameter p;p.name=name;p.type=2;p.value=value;return p;
    };
    const auto float_param=[](const char* name,float value) {
        scene::PluginParameter p;p.name=name;p.type=1;p.value=value;return p;
    };
    scene::Scene source;source.containers.resize(2);source.roots={0};
    auto& base=source.containers[0];auto& child=source.containers[1];
    base.children={1};child.parent=0;
    base.geometry_kind=4;base.plugin_names={"GeoImage"};base.geometry_active=false;
    base.geometry_parameters={{"Tesselation",2},{"UseBaseMap",0},{"MapSize",200}};
    base.texture_refs={"IMAGE*fc-base"};base.texture_active=false;
    child.geometry_kind=4;child.geometry_active=true;child.plugin_names={"GeoImage"};
    child.geometry_parameters={{"Tesselation",2},{"UseBaseMap",1},{"MapSize",100},{"cropMode",0},{"Z",0}};
    child.geometry_strings["BaseContainer"]="";
    child.texture_refs={"IMAGE*fc-a"};child.texture_active=true;
    child.material_enabled=true;child.color=std::array<float,4>{1,1,1,1};
    child.texture_state.emplace();child.texture_state->type=1;
    source.cameras.resize(2);
    source.cameras[1].fovy=45;
    scene::FunctionPlugin focus;focus.name="FocusOnMap";focus.container=1;focus.stored_flag=1;
    focus.parameters={uint_param("PositionSource",0),uint_param("DistCalcMode",3),float_param("fExtraZoom",3),
                      float_param("Pan",0),float_param("FlatTilt",0),float_param("fDeltaLong",0),float_param("fDeltaLat",0),
                      uint_param("Camera",2)};
    source.function_plugins={focus};
    const auto render=[&](const scene::Scene& s) {
        render::FrameSelection selection;selection.camera=1;
        return render::frame(runtime::Instance(s),{},128,96,0,selection,resources);
    };
    const auto centre=[](const render::Result& frame) {
        const auto* p=&frame.image.rgba[(48*std::size_t(frame.image.width)+64)*4];
        return std::array<int,3>{p[0],p[1],p[2]};
    };
    const auto green=[&](const render::Result& frame) {
        std::size_t count=0;
        for(std::size_t i=0;i<frame.image.rgba.size();i+=4)
            if(frame.image.rgba[i]==0 && frame.image.rgba[i+1]==255 && frame.image.rgba[i+2]==0) ++count;
        return count;
    };
    // Window A: the camera already sits where the author saved it.
    const auto first=render(source);
    require(first.skipped==0 && first.focus_camera_changes.size()==1,"FocusOnMap camera follow did not run");
    const auto camera_a=first.focus_camera_changes[0];
    require(camera_a.camera_slot==1 && camera_a.distance>0 && camera_a.position.z>0,"FocusOnMap camera pose");
    require(green(first)>0 && centre(first)==std::array<int,3>{0,255,0},"live map window not framed at the screen centre");
    // Another camera being rendered (the scene's display camera) is left alone, but the pose FocusOnMap
    // gave its camera is still reported: the road label layer culls through it (map_labels.cpp).
    {
        render::FrameSelection display;display.camera=0;
        const auto other=render::frame(runtime::Instance(source),{},128,96,0,display,resources);
        require(other.focus_camera_changes.size()==1 && other.focus_camera_changes[0].camera_slot==1 &&
                other.focus_camera_changes[0].position.x==camera_a.position.x &&
                other.focus_camera_changes[0].position.z==camera_a.position.z,"FocusOnMap camera pose not reported for another rendering camera");
        require(other.image.rgba!=first.image.rgba,"the display camera was moved to the navigator camera's pose");
    }
    // Window B is 6 degrees east and 2 south: with the camera left at A's pose the map would be
    // framed off screen. The pose follows the window instead and the frame is the same picture.
    auto moved=source;moved.cameras[1].position=camera_a.position;
    moved.containers[1].texture_refs={"IMAGE*fc-b"};
    const auto second=render(moved);
    require(second.focus_camera_changes.size()==1,"FocusOnMap camera follow did not run for the moved window");
    const auto camera_b=second.focus_camera_changes[0];
    require(camera_b.position.x!=camera_a.position.x && camera_b.position.y!=camera_a.position.y,"camera did not move with the window");
    require(std::fabs(camera_b.position.z-camera_a.position.z)<1e-4f && std::fabs(camera_b.distance-camera_a.distance)<1e-4f,
            "an equally sized window changed the navigator distance");
    // (The two poses differ by float rounding only, which the software rasteriser shows at edge pixels.)
    std::size_t different=0;
    for(std::size_t i=0;i<first.image.rgba.size();++i) different+=first.image.rgba[i]!=second.image.rgba[i];
    require(different<first.image.rgba.size()/50 && centre(second)==std::array<int,3>{0,255,0} && green(second)+green(second)/20>=green(first),
            "moved window is not framed like the first");
    // The centre of the window is the camera target: the pose sits over it.
    require(std::fabs(camera_a.position.x+camera_a.position.y)>0 || std::fabs(camera_b.position.x)>0,"camera pose degenerate");
    // 3DMapSetting windowUnits 0 is " Percents" and 1 is " Pixels" (sUnits 10004080): percents are the
    // authored values and the pixel fields follow (ConvertPercentsToPixels 10001E90).
    const auto windowed=[&](std::uint32_t units,float width_percent,float width_pixels) {
        auto s=source;
        scene::FunctionPlugin setting;setting.name="3DMapSetting";setting.stored_flag=1;
        setting.parameters={uint_param("windowActive",1),uint_param("windowUnits",units),
                            float_param("windowWidthPixels",width_pixels),float_param("windowHeightPixels",96),
                            float_param("windowWidthPercents",width_percent),float_param("windowHeightPercents",100)};
        s.function_plugins.push_back(setting);
        return render(s).focus_camera_changes.at(0).distance;
    };
    const float by_percent=windowed(0,50,128);   // pixel fields ignored: 50% of the 128 px output
    const float by_pixels=windowed(1,100,64);    // percent fields ignored: 64 px
    const float neither=windowed(0,100,64);      // 100%: full width
    require(std::fabs(by_percent-by_pixels)<1e-4f,"windowUnits 0 (percents) and 1 (pixels) disagree for the same window");
    require(std::fabs(by_percent-neither)>1e-3f,"navigator window width ignored");
    const auto unwindowed=render(source).focus_camera_changes.at(0).distance;
    require(std::fabs(neither-unwindowed)<1e-4f,"a full-output window changed the distance");
}
