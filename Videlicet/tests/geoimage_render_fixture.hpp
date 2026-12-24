#pragma once
#include "videlicet/unprojected.hpp"
#include "videlicet/still_picture.hpp"
inline void test_geoimage_render() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* why){if(!ok) throw std::runtime_error(why);};
    scene::Georeference reference;reference.type=3;reference.serialized.nodes.resize(3);
    auto& nodes=reference.serialized.nodes;
    nodes[0].children={1};nodes[1]={0x23,0,0,{2},{}};nodes[2]={0x25,0,1,{},{}};
    const auto field=[&]<class T>(unsigned tag,const std::vector<T>& values) {
        std::vector<std::uint8_t> raw;
        for(auto v:values) {const auto bytes=std::bit_cast<std::array<std::uint8_t,sizeof(T)>>(v);raw.insert(raw.end(),bytes.begin(),bytes.end());}
        nodes[2].children.push_back(nodes.size());nodes.push_back({0x25,std::uint8_t(tag),2,{},raw});
    };
    field(3,std::vector<std::int32_t>{3});field(5,std::vector<std::int32_t>{6});
    field(6,std::vector<float>{1,1,0});field(8,std::vector<double>{0,0,0,0,2,0});
    field(9,std::vector<std::int32_t>{1});field(0xa,std::vector<std::int16_t>{2});
    render::Image image;image.width=image.height=2;
    image.rgba={255,0,0,255,0,255,0,255,0,0,255,255,255,255,255,255};image.georeference=reference;
    render::FrameResources resources;resources.decoded_assets=std::make_shared<render::FrameResources::DecodedAssets>();
    const auto prefix=std::filesystem::absolute(".").lexically_normal().generic_string()+"/";
    resources.decoded_assets->images[prefix+"IMAGE*geoimage-fixture"]=image;
    scene::Scene source;source.containers.resize(2);source.roots={0};
    auto& base=source.containers[0];auto& child=source.containers[1];
    base.children={1};child.parent=0;
    base.geometry_kind=4;base.plugin_names={"GeoImage"};base.geometry_active=false;
    base.geometry_parameters={{"Tesselation",2},{"UseBaseMap",0},{"MapSize",200}};
    base.texture_refs={"IMAGE*geoimage-fixture"};base.texture_active=false;
    child.geometry_kind=4;child.geometry_active=true;child.plugin_names={"GeoImage"};
    child.geometry_parameters={{"Tesselation",2},{"UseBaseMap",1},{"MapSize",500},{"cropMode",2},{"Z",0}};
    child.geometry_strings["BaseContainer"]="";
    child.texture_refs={"IMAGE*geoimage-fixture"};child.texture_active=true;
    child.material_enabled=true;child.color=std::array<float,4>{1,1,1,1};
    child.texture_state.emplace();child.texture_state->type=1;
    const auto render=[&](const scene::Scene& s,render::FrameSelection selection=render::FrameSelection{}) {
        return render::frame(runtime::Instance(s),{},128,96,0,selection,resources);
    };
    const auto first=render(source);
    require(first.drawn==1 && first.skipped==0 && first.warnings.empty(),"projected GeoImage render failed");
    auto flat=source;flat.containers[1].geometry_parameters["UseBaseMap"]=0;flat.containers[1].geometry_parameters["MapSize"]=200;
    const auto unprojected=render(flat);
    require(first.image.rgba==unprojected.image.rgba,"identity GeoImage reprojection changed output");
    {   // STATISTICS GET (CONTAINER::_get_statistics 00589560): the two containers and the strips of the active child (Tesselation 2: two strips of 6 vertices)
        render::FrameSelection counted;counted.measure_only=true;counted.statistics={0};
        const auto result=render(flat,counted);
        require(result.statistics.contains(0) && result.statistics.at(0)==std::array<int,3>{2,12,2},
                "GeoImage statistics are not C 2 V 12, two strips");
    }
    // The VGR type-7 path must also participate in renderer projection dispatch.
    auto type7=source;
    const auto vgr=georef::read_clip_vgr("GEOREF_TYPE 7\nWEST 0\nEAST 2\nSOUTH 0\nNORTH 2\n");
    type7.containers[0].georeference=georef::unprojected_record(*vgr.value);
    type7.containers[0].georeference_active=true;
    const auto type7_frame=render(type7);
    require(type7_frame.skipped==0 && type7_frame.drawn==1 && type7_frame.image.rgba==first.image.rgba,
            "VGR/unprojected base did not match equivalent geographic TIFF");
    auto created_base=source;created_base.containers[0].texture_refs={""};
    runtime::Instance owned(created_base);
    auto& picture=*owned.texture_created_picture(0);
    picture.original().set_format(0x1908);picture.original().set_size(2,2);picture.original().write(image.rgba);
    picture.georeference()=georef::unprojected_record(*vgr.value);
    const auto owned_frame=render::frame(owned,{},128,96,0,{},resources);
    require(owned_frame.skipped==0 && owned_frame.image.rgba==first.image.rgba,"created image lost owned georeference");
    auto shifted=*vgr.value;shifted.west=1;shifted.east=3;
    picture.georeference()=georef::unprojected_record(shifted);
    require(render::frame(owned,{},128,96,0,{},resources).image.rgba!=owned_frame.image.rgba,
            "created image georeference update reused stale projection");
    child.texture_state->type=2;
    require(render(source).image.rgba==first.image.rgba,"GeoImage local texture was not forced to UV mapping");
    child.window_mask_active=true;child.window_mask.emplace();child.window_mask->width=50;child.window_mask->height=100;
    const auto masked=render(source);
    require(masked.skipped==0 && masked.image.rgba!=first.image.rgba,"GeoImage ignored window clipping");
    child.window_mask->tracking=true;child.window_mask->track_container="T0/1/1";
    render::FrameSelection tracing;tracing.trace_mask_submissions=true;
    const auto tracked=render(source,tracing);
    require(tracked.skipped==0 && !tracked.mask_submissions.empty() && tracked.mask_submissions[0].scissor_enabled,"GeoImage tracked bounds unavailable");
    child.window_mask_active=false;child.expert.emplace();child.expert->wireframe=true;
    require(render(source).skipped==0 && render(source).image.rgba!=first.image.rgba,"GeoImage wire path missing");
    child.expert->wireframe=false;child.expert->outline=true;
    require(render(source).skipped==0 && render(source).image.rgba!=first.image.rgba,"GeoImage outline path missing");
    child.expert.reset();
    // Live explicit selection must be honored and a cycle must fail visibly.
    runtime::Instance instance(source);instance.set_geometry_string(1,"BaseContainer","T0/1/1");
    const auto cycle=render::frame(instance,{},128,96,0,{},resources);
    require(cycle.skipped==1 && std::any_of(cycle.warnings.begin(),cycle.warnings.end(),[](const auto& text){return text.find("cyclic GeoImage")!=std::string::npos;}),"GeoImage cycle silently approximated");
    instance.set_geometry_string(1,"BaseContainer","T0/1");
    require(render::frame(instance,{},128,96,0,{},resources).image.rgba==first.image.rgba,"live GeoImage base reference did not recover");
    // Changing the base geometry must rebuild the child mesh/bounds next frame.
    instance.set_geometry_parameter(0,"MapSize",100);
    require(render::frame(instance,{},128,96,0,{},resources).image.rgba!=first.image.rgba,"GeoImage ignored base size change");
    {
        // WPosition (updateMapPosition 10001C00): the container sits at the base
        // GeoImage's PROJ of (lon,lat). The base is centred on the origin, so the
        // georef centre (1,1) projects to (0,0,0).
        auto positioned=source;
        positioned.containers[1].geometry_active=false;
        positioned.containers.resize(3);
        positioned.containers[0].children={1,2};
        auto& marker=positioned.containers[2];marker.parent=0;
        marker.geometry_kind=4;marker.geometry_active=true;marker.plugin_names={"Rectangle"};
        marker.geometry_parameters={{"width",20},{"height",20}};
        marker.material_enabled=true;marker.color=std::array<float,4>{1,0,0,1};
        auto authored=positioned;authored.containers[2].transform.position=scene::Vec3{0,0,0};
        scene::FunctionPlugin wposition;wposition.name="WPosition";wposition.container=2;
        wposition.parameters={{"longitude",1,1.0f},{"latitude",1,1.0f},{"m_fAltitude",1,0.0f},
                              {"LongitudeOffset",1,0.0f},{"LatitudeOffset",1,0.0f},{"remoteContainer",8,std::string("")}};
        positioned.containers[2].transform.position=scene::Vec3{37,-11,0};
        positioned.function_plugins={wposition};
        const auto centred=render(positioned),reference=render(authored);
        require(centred.skipped==0 && centred.warnings.empty(),"WPosition frame failed");
        require(centred.image.rgba==reference.image.rgba,"WPosition at the georef centre is not at the map origin");
        auto east=positioned;east.function_plugins[0].parameters[0].value=1.5f;
        require(render(east).image.rgba!=centred.image.rgba,"WPosition ignored its longitude");
        auto offset=positioned;offset.function_plugins[0].parameters[3].value=0.5f;
        require(render(offset).image.rgba==render(east).image.rgba,"WPosition LongitudeOffset is not added to the longitude");
    }
}
