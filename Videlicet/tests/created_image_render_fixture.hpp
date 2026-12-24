#pragma once
#include "videlicet/still_picture.hpp"
#include <cstdlib>

inline void test_created_image_render() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* why){if(!ok) throw std::runtime_error(why);};
    scene::Scene source;source.containers.resize(2);source.roots={0,1};
    for(std::size_t i=0;i<2;++i) {
        auto& c=source.containers[i];c.name="created";c.geometry_kind=3;c.geometry_active=true;
        c.texture_refs={"#42"};c.texture_active=true;c.texture_state.emplace();c.texture_state->quality=2;
        c.transform.position=scene::Vec3{i?60.f:-60.f,0,0};
    }
    runtime::Instance instance(source);
    const auto before=render::frame(instance,{},128,96);
    // No pixels exist yet: the pictures are 0x0 (Make_geom 49C1B0 gives aspect 1.0), the quads are built and the
    // incomplete texture draws untextured. No pixel contents are invented and nothing enters the asset cache.
    require(before.skipped==0 && before.drawn==2 && before.image_textures.definitions==0,
            "uninitialized created images were silently substituted");
    const auto write=[&](std::size_t index,const std::vector<std::uint8_t>& bytes,unsigned format=0x1908) {
        auto& data=instance.texture_created_picture(index)->original();
        data.set_size(2,2);data.set_format(format);data.write(bytes);
    };
    const std::vector<std::uint8_t> red{255,0,0,255,255,0,0,255,255,0,0,255,255,0,0,255};
    const std::vector<std::uint8_t> green{0,255,0,255,0,255,0,255,0,255,0,255,0,255,0,255};
    write(0,red);write(1,green);
    render::FrameResources resources;resources.decoded_assets=std::make_shared<render::FrameResources::DecodedAssets>();
    const auto first=render::frame(instance,{},128,96,0,{},resources);
    require(first.skipped==0 && first.drawn==2 && first.image_textures.definitions==2,"created image owners were not independently uploaded");
    require(resources.decoded_assets->images.empty(),"runtime image entered static asset cache");
    std::size_t reds=0,greens=0;
    for(std::size_t p=0;p<first.image.rgba.size();p+=4) {
        if(first.image.rgba[p]>200 && first.image.rgba[p+1]<20) ++reds;
        if(first.image.rgba[p+1]>200 && first.image.rgba[p]<20) ++greens;
    }
    require(reds>20 && greens>20,"equal saved IDs sampled the same pixel storage");
    write(0,green);
    const auto updated=render::frame(instance,{},128,96,0,{},resources);
    require(updated.skipped==0 && updated.image.rgba!=first.image.rgba,"runtime image update reused stale path cache");
    auto maps=source;
    for(auto& c:maps.containers) {
        c.geometry_kind=4;c.plugin_names={"GeoImage"};
        c.geometry_parameters={{"Tesselation",2},{"UseBaseMap",0},{"MapSize",100}};
    }
    runtime::Instance map_instance(maps);
    for(std::size_t i=0;i<2;++i) {
        auto& pixels=map_instance.texture_created_picture(i)->original();
        pixels.set_size(2,2);pixels.set_format(0x1908);pixels.write(i?green:red);
    }
    const auto map_frame=render::frame(map_instance,{},128,96,0,{},resources);
    require(map_frame.skipped==0 && map_frame.drawn==2 && map_frame.image_textures.definitions==2,
            "GeoImage failed to consume initialized created images");
    // Empty A05 is a created image too, not a detached texture.
    source.containers[0].texture_refs={""};source.containers.resize(1);source.roots={0};
    runtime::Instance empty_name(source);
    auto& data=empty_name.texture_created_picture(0)->original();
    data.set_size(2,2);data.set_format(0x1907);
    data.write(std::vector<std::uint8_t>{255,0,0,255,0,0,255,0,0,255,0,0});
    const auto rgb=render::frame(empty_name,{},128,96);
    require(rgb.skipped==0 && rgb.drawn==1,"empty saved reference ignored populated created image");
    require(empty_name.texture_created_picture(0)->original().contents_known(),"render destroyed persistent producer pixels");
    // Null-data created PICTURE on non-image geometry: _define_texture_STANDARDPC
    // defines nothing, the bound name stays incomplete and fixed-function
    // texturing is disabled, so the geometry draws exactly as if untextured.
    {
        scene::Scene rect;rect.containers.resize(1);rect.roots={0};
        auto& c=rect.containers[0];c.name="panel";c.geometry_kind=4;c.plugin_names={"Rectangle"};c.geometry_active=true;
        c.color=std::array<float,4>{0.25f,0.5f,0.75f,1};
        auto untextured=rect;
        c.texture_refs={"#7"};c.texture_active=true;c.texture_state.emplace();
        runtime::Instance absent(rect),plain(untextured);
        const auto a=render::frame(absent,{},128,96),b=render::frame(plain,{},128,96);
        require(a.skipped==0 && a.drawn==1 && a.image.rgba==b.image.rgba,"absent created texture did not draw as untextured");
        auto& pixels=absent.texture_created_picture(0)->original();
        pixels.set_size(2,2);pixels.set_format(0x1908);pixels.write(red);
        require(render::frame(absent,{},128,96).image.rgba!=b.image.rgba,"populated created texture was ignored");
        // CWMClient owner with an unreadable CMR: GetMapOnLoad 1000E950 only
        // redraws, so the saved empty picture draws untextured, and it is reported.
        auto map=rect;
        scene::FunctionPlugin cwm;cwm.name="CWMClient";cwm.container=0;
        cwm.parameters.push_back({"UseCmr",0,std::uint32_t{1}});
        cwm.parameters.push_back({"CMR",0,std::string{"D:\\TWC\\Data\\Maps\\i2_US_30m_Topo_EC.cmr"}});
        map.function_plugins.push_back(cwm);
        runtime::Instance cwm_absent(map);
        const auto m=render::frame(cwm_absent,{},128,96);
        const auto reported=[](const auto& r) {
            return std::any_of(r.warnings.begin(),r.warnings.end(),[](const auto& w) {
                return w.find("CWMClient basemap CMR \"D:\\TWC\\Data\\Maps\\i2_US_30m_Topo_EC.cmr\"")!=std::string::npos;
            });
        };
        require(m.skipped==0 && m.image.rgba==b.image.rgba && reported(m),"missing CWMClient CMR basemap was not drawn untextured and reported");
        auto& produced=cwm_absent.texture_created_picture(0)->original();
        produced.set_size(2,2);produced.set_format(0x1908);produced.write(red);
        require(!reported(render::frame(cwm_absent,{},128,96)),"populated CWMClient basemap still reported missing");
    }
    // Snapshot conversion preserves the ordinary five native sampling formats.
    for(unsigned format:{0x1906u,0x1909u,0x190au,0x1907u,0x1908u}) {
        runtime::PictureData sample;sample.set_size(2,2);sample.set_format(format);
        sample.write(std::vector<std::uint8_t>(4*runtime::PictureData::pixel_size(format),81));
        const auto view=render::image_from_picture_data(sample);
        require(view.source_format==format && view.texture_format()==format && view.rgba.size()==16,
                "runtime picture snapshot lost native format");
        require(view.rgba[0]==(format==0x1906?255:81) && view.rgba[3]==
                ((format==0x1906 || format==0x190a || format==0x1908)?81:255),"runtime snapshot sampling differs");
    }
}

// A persistent context keeps a created picture's texture between frames while
// its PictureData is unchanged, and must replace it the moment it is rewritten
// (including back to bytes seen before, and to a different size).
inline void test_created_image_texture_reuse() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* why){if(!ok) throw std::runtime_error(why);};
    scene::Scene source;source.containers.resize(1);source.roots={0};
    auto& c=source.containers[0];c.name="created";c.geometry_kind=3;c.geometry_active=true;
    c.texture_refs={"#7"};c.texture_active=true;c.texture_state.emplace();c.texture_state->quality=2;
    runtime::Instance instance(source);
    const auto solid=[](unsigned side,std::uint8_t r,std::uint8_t g,std::uint8_t b) {
        std::vector<std::uint8_t> bytes;
        for(unsigned i=0;i<side*side;++i) {bytes.push_back(r);bytes.push_back(g);bytes.push_back(b);bytes.push_back(255);}
        return bytes;
    };
    const auto write=[&](unsigned side,const std::vector<std::uint8_t>& bytes) {
        auto& data=instance.texture_created_picture(0)->original();
        data.set_size(side,side);data.set_format(0x1908);data.write(bytes);
    };
    const auto dominant=[](const render::Result& r) {
        std::size_t reds=0,greens=0,blues=0;
        for(std::size_t p=0;p<r.image.rgba.size();p+=4) {
            if(r.image.rgba[p]>200 && r.image.rgba[p+1]<40 && r.image.rgba[p+2]<40) ++reds;
            if(r.image.rgba[p+1]>200 && r.image.rgba[p]<40 && r.image.rgba[p+2]<40) ++greens;
            if(r.image.rgba[p+2]>200 && r.image.rgba[p]<40 && r.image.rgba[p+1]<40) ++blues;
        }
        return reds>greens && reds>blues?'r':greens>blues?'g':blues>0?'b':'-';
    };
    render::RenderSession session;
    write(2,solid(2,255,0,0));
    const auto red1=session.render(instance,{},128,96);
    const auto red2=session.render(instance,{},128,96); // Unchanged: reused texture.
    require(dominant(red1)=='r' && red1.image.rgba==red2.image.rgba,"unchanged created picture drew differently on reuse");
    write(2,solid(2,0,255,0));
    require(dominant(session.render(instance,{},128,96))=='g',"rewritten created picture reused its stale texture");
    write(2,solid(2,255,0,0));
    require(dominant(session.render(instance,{},128,96))=='r',"picture rewritten to earlier bytes reused a wrong texture");
    write(4,solid(4,0,0,255));
    require(dominant(session.render(instance,{},128,96))=='b',"resized created picture reused its old texture");
    // Same frame with the caches off is the byte-identity reference.
    write(2,solid(2,255,0,0));
    const auto expected=session.render(instance,{},128,96);
    _putenv_s("VIDELICET_DISABLE_FRAME_CACHES","1");
    render::RenderSession reference;
    const auto uncached=reference.render(instance,{},128,96);
    _putenv_s("VIDELICET_DISABLE_FRAME_CACHES","");
    require(expected.image.rgba==uncached.image.rgba,"texture reuse changed the created-picture output");
}
