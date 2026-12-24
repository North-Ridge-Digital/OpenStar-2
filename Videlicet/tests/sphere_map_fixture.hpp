#pragma once

// Type-3 texture mapping generates coordinates with GL_SPHERE_MAP (TEXTURE::draw
// 0x668B20, texgen mode 9218). The engine's own ScenePreview output shows a flat
// quad facing the camera as a near-constant reflection lookup, i.e. the
// generated coordinates see camera-space positions, not directions from the
// scene origin. A vertical-gradient texture on an off-axis quad exposes the
// difference: scene-space positions sweep it, camera-space positions barely move it.
inline void test_sphere_map_eye_space() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* why){if(!ok) throw std::runtime_error(why);};
    // The GDI Generic OpenGL 1.1 diagnostic backend has no working GL_SPHERE_MAP
    // texgen (both eye spaces then give the same coordinates), so this only runs
    // on a hardware driver context.
    bool driver=false;
    {render::detail::Context probe(8,8);driver=bool(probe.driver);}
    if(!driver) return;
    const auto red_range=[&require](bool camera_space) {
        _putenv(camera_space?"VIDELICET_DISABLE_CAMSPACE_SPHERE=":"VIDELICET_DISABLE_CAMSPACE_SPHERE=1");
        scene::Scene rect;rect.containers.resize(1);rect.roots={0};
        auto& c=rect.containers[0];c.name="panel";c.geometry_kind=4;c.plugin_names={"Rectangle"};c.geometry_active=true;
        c.color=std::array<float,4>{1,1,1,1};
        c.transform.position=scene::Vec3{-250,0,0};
        c.texture_refs={"#7"};c.texture_active=true;c.texture_state.emplace();c.texture_state->type=3;
        runtime::Instance instance(rect);
        auto& pixels=instance.texture_created_picture(0)->original();
        const unsigned rows=64;
        pixels.set_size(2,rows);pixels.set_format(0x1908);
        std::vector<std::uint8_t> data;
        for(unsigned row=0;row<rows;++row) for(unsigned col=0;col<2;++col) {
            data.push_back(static_cast<std::uint8_t>(row*4));data.push_back(255);data.push_back(0);data.push_back(255);
        }
        pixels.write(data);
        const auto result=render::frame(instance,{},256,192);
        _putenv("VIDELICET_DISABLE_CAMSPACE_SPHERE");
        require(result.skipped==0 && result.drawn==1,"sphere-mapped quad was not drawn");
        int lo=255,hi=0,covered=0;
        for(unsigned y=0;y<result.image.height;++y) for(unsigned x=0;x<result.image.width;++x) {
            const std::size_t p=(std::size_t(y)*result.image.width+x)*4;
            if(result.image.rgba[p+1]<200) continue; // only quad pixels carry green 255
            ++covered;lo=std::min<int>(lo,result.image.rgba[p]);hi=std::max<int>(hi,result.image.rgba[p]);
        }
        require(covered>200,"sphere-mapped quad covers too few pixels to measure");
        return hi-lo;
    };
    const int camera_space=red_range(true),scene_space=red_range(false);
    require(scene_space>camera_space*2,"camera-space sphere map does not flatten an off-axis quad's reflection lookup");
    require(camera_space<40,"camera-space sphere map still sweeps the texture across a flat quad");
}
