#pragma once

inline void test_multisample_rendering() {
    using namespace videlicet;
    const auto require=[](bool value,const char* message) {if(!value) throw std::runtime_error(message);};
    bool driver=false;
    {render::detail::Context context(8,8);driver=bool(context.driver);}
    if(!driver) {
        bool rejected=false;
        try {render::detail::Context unsupported(8,8,4);}catch(const std::runtime_error&) {rejected=true;}
        require(rejected,"software backend silently downgraded requested MSAA");return;
    }
    {
        render::detail::Context context(16,16,4);
        GLint samples=0,stencil=0;glGetIntegerv(0x80A9,&samples);glGetIntegerv(GL_STENCIL_BITS,&stencil);
        require(samples>=4 && stencil>=8,"multisample target lacks requested samples or stencil");
        glClearColor(1,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
        context.driver->prepare_readback();
        std::array<unsigned char,4> pixel{};glReadPixels(8,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel.data());
        require(pixel[0]==255 && pixel[1]==0 && glGetError()==GL_NO_ERROR,"multisample color resolve failed");
        context.driver->prepare_drawing();
        glGetIntegerv(0x80A9,&samples);glGetIntegerv(GL_STENCIL_BITS,&stencil);
        require(samples>=4 && stencil>=8,"drawing preparation retained the color-only resolve target");
        glClearColor(0,1,0,1);glClear(GL_COLOR_BUFFER_BIT);
        context.driver->prepare_readback();
        glReadPixels(8,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel.data());
        require(pixel[0]==0 && pixel[1]==255,"second resolve returned stale frame contents");
    }
    scene::Scene source;source.containers.resize(1);source.roots={0};
    auto& node=source.containers[0];node.geometry_kind=4;node.geometry_active=true;
    node.plugin_names={"Rectangle"};node.material_enabled=true;node.color=std::array<float,4>{1,1,1,1};
    node.transform.rotation=scene::Vec3{0,0,17};
    render::FrameSelection msaa;msaa.samples=4;
    const auto smoothed=render::frame(runtime::Instance(source),{},64,64,0,msaa);
    require(smoothed.drawn==1 && !smoothed.skipped,"MSAA scene geometry skipped");
    {
        render::detail::Context retained(64,64,4);
        const auto first=render::detail::frame_in_context(runtime::Instance(source),{},retained,0,msaa,{});
        auto changed=source;changed.containers[0].color=std::array<float,4>{1,0,0,1};
        for(auto& light:changed.lights) light.active=false;
        const auto next=render::detail::frame_in_context(runtime::Instance(changed),{},retained,0,msaa,{});
        for(unsigned slot=0;slot<8;++slot)
            require(!glIsEnabled(GL_LIGHT0+slot),"frame retained an inactive light slot");
        const auto fresh=render::frame(runtime::Instance(changed),{},64,64,0,msaa);
        require(first.image.rgba==smoothed.image.rgba && next.image.rgba==fresh.image.rgba &&
                next.image.rgba!=first.image.rgba,"consecutive MSAA passes failed fresh-frame comparison");
    }
    msaa.line_antialias=false;
    require(render::frame(runtime::Instance(source),{},64,64,0,msaa).image.rgba==smoothed.image.rgba,
            "MSAA did not suppress global contour AA");
    render::FrameSelection single;single.line_antialias=false;
    const auto aliased=render::frame(runtime::Instance(source),{},64,64,0,single);
    require(aliased.image.rgba!=smoothed.image.rgba,"multisample scene resolve did not change diagonal edge coverage");
    unsigned partial=0;for(std::size_t i=0;i<smoothed.image.rgba.size();i+=4)
        partial+=smoothed.image.rgba[i]>20 && smoothed.image.rgba[i]<235;
    require(partial>0,"resolved MSAA edge has no intermediate coverage");
    node.transform.rotation=scene::Vec3{};node.color=std::array<float,4>{1,0,0,1};
    auto back=node;back.color=std::array<float,4>{0,0,1,1};
    node.transform.position=scene::Vec3{0,0,20};source.containers.push_back(back);source.roots={0,1};
    source.depth_buffer_enabled=false;msaa.line_antialias=true;
    const auto ordered=render::frame(runtime::Instance(source),{},64,64,0,msaa);
    const auto center=(32*64+32)*4;
    require(ordered.image.rgba[center+2]>240 && ordered.image.rgba[center]<10,
            "MSAA retained global-AA transparent classification");
    source.depth_buffer_enabled=true;
    auto& target=source.containers[0];target.cache_target_active=true;target.cache_target_layer=1;
    auto& mask=source.containers[1];mask.cache_source_active=true;mask.cache_source_layer=1;
    mask.transform.scaling=scene::Vec3{0.5f,0.5f,1};
    const auto masked=render::frame(runtime::Instance(source),{},64,64,0,msaa);
    require(masked.drawn==2 && !masked.skipped && masked.image.rgba[center]<20 && masked.image.rgba[center+2]<20,
            "multisample stencil source did not mask target");
    {
        scene::Scene coverage;coverage.containers.resize(2);coverage.roots={0,1};
        for(auto& n:coverage.containers) {
            n.geometry_kind=4;n.geometry_active=true;n.plugin_names={"Rectangle"};n.material_enabled=true;
        }
        coverage.containers[0].color=std::array<float,4>{0,0,1,1};
        auto& front=coverage.containers[1];front.color=std::array<float,4>{1,0,0,0.5f};
        front.transform.position=scene::Vec3{0,0,20};front.expert.emplace();front.expert->render_mode=0;
        const auto sample=[&](const scene::Scene& scene,const render::FrameSelection& selection) {
            auto r=render::frame(runtime::Instance(scene),{},64,64,0,selection);
            require(!r.skipped,"transparency mask fixture skipped geometry");return r.image.rgba;
        };
        const auto added=sample(coverage,msaa);
        require(added[center]>100 && added[center+2]>240,"ordinary transparent additive baseline differs");
        front.expert->transparency_mode=1;
        const auto covered=sample(coverage,msaa);
        require(covered[center]>20 && covered[center]<235 && covered[center+2]>20 && covered[center+2]<235 &&
                std::abs(int(covered[center])+int(covered[center+2])-255)<5,
                "mask mode did not use opaque per-sample coverage/depth instead of additive blending");
        // Without MSAA, selecting mask must not override transparent ordering.
        const auto single_mask=sample(coverage,single);front.expert->transparency_mode=0;
        require(single_mask==sample(coverage,single),"single-sample mask incorrectly forced opaque classification");
        front.expert->transparency_mode=2;
        for(bool cap2:{false,true}) for(bool cap18:{false,true}) {
            auto configured=msaa;configured.transparency_capabilities={cap2,cap18};
            require(sample(coverage,configured)==(cap2 && !cap18?covered:added),
                    "automatic transparency mode ignored legacy capability conjunction");
        }
        front.expert->transparency_mode=1;
        auto inherited=coverage;scene::Container parent;parent.expert=front.expert;parent.children={1};
        inherited.containers[1].expert.reset();inherited.containers[1].parent=2;
        inherited.containers.push_back(parent);inherited.roots={0,2};
        require(sample(inherited,msaa)==covered,"inherited mask transparency ignored");
        inherited.containers[1].expert.emplace();inherited.containers[1].expert->render_mode=0;
        require(sample(inherited,msaa)==added,"local expert did not replace inherited mask mode");
        for(bool absent:{false,true}) {
            auto next=coverage.containers[1];next.color=std::array<float,4>{0,1,0,0.5f};
            next.transform.position=scene::Vec3{0,0,40};next.expert.emplace();if(absent) next.expert.reset();
            auto sequence=coverage;sequence.containers.push_back(next);sequence.roots={0,1,2};
            const auto reset=sample(sequence,msaa);
            require(reset[center+1]>120 && reset[center+1]<140,
                    "sample alpha-to-coverage leaked into following default/no-expert transparent draw");
        }
    }
    bool rejected=false;msaa.samples=0;
    try {(void)render::frame(runtime::Instance(source),{},64,64,0,msaa);}catch(const std::invalid_argument&) {rejected=true;}
    require(rejected,"zero sample count accepted");
}
