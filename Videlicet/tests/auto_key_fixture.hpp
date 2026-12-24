#pragma once

inline void test_scene_auto_key_rendering() {
    using namespace videlicet;
    using Profile=render::FrameSelection::KeyOutput;
    const auto require=[](bool ok,const char* message) {if(!ok) throw std::runtime_error(message);};
    bool supported=false;
    {render::detail::Context context(8,8);GLint bits=0;glGetIntegerv(GL_ALPHA_BITS,&bits);supported=bits>=8;}
    if(!supported) return; // Other key fixtures test alpha-less backend rejection.
    scene::Scene source;source.containers.resize(2);source.roots={0,1};source.use_auto_key=true;
    for(auto& node:source.containers) {
        node.geometry_kind=4;node.geometry_active=true;node.plugin_names={"Rectangle"};
        node.material_enabled=true;node.expert.emplace();node.expert->line_antialias=false;
    }
    source.containers[0].color=std::array<float,4>{0,0,1,1};
    auto& front=source.containers[1];front.color=std::array<float,4>{1,0,0,0.5f};
    front.transform.position=scene::Vec3{0,0,20};front.key.emplace();front.key_active=true;
    render::FrameSelection config;config.line_antialias=false;
    config.clear_color=std::array<float,4>{0,0,0,0.2f};
    config.key_output=Profile::multipass_without_separate_blend;
    const auto sample=[&] {return render::frame(runtime::Instance(source),{},64,64,0,config);};
    const auto center=(32*64+32)*4;
    const auto alpha_near=[&](const render::Result& result,float expected) {
        require(!result.skipped,"auto-key fixture skipped geometry");
        if(std::abs(int(result.image.rgba[center+3])-int(std::lround(expected*255)))>2)
            throw std::runtime_error("auto-key alpha: got "+std::to_string(result.image.rgba[center+3])+" expected "+std::to_string(expected));
    };
    // Mode 4 in Editor::draw_key is ADD for both opaque and transparent
    // lists, not the ordinary transparent separate-pass equation.
    const std::array<float,5> expected{0.7f,0.6f,0,0.3f,0.7f};
    for(unsigned mode=0;mode<5;++mode) {
        front.key->render_mode=mode;const auto result=sample();alpha_near(result,expected[mode]);
        require(result.drawn==3,"auto-key object missing or duplicated");
    }
    front.key->render_mode=1;source.auto_key_position.z=40;
    const auto clipped=sample();alpha_near(clipped,0.2f);
    require(clipped.image.rgba[center]>120 && clipped.image.rgba[center+2]>120,
            "auto-key depth plane incorrectly clipped RGB");
    source.auto_key_position.z=0;source.containers[0].transform.position=scene::Vec3{0,0,40};
    const auto depth_cleared=sample();alpha_near(depth_cleared,0.6f);
    require(depth_cleared.image.rgba[center]<10 && depth_cleared.image.rgba[center+2]>240,
            "auto-key clear altered foreground RGB occlusion");
    // The original clears before setting its own depth mask. A last RGB
    // object's disabled writes can prevent that clear, retaining the occluder.
    front.expert->zbuffer_draw=false;alpha_near(sample(),0.2f);
    front.expert->zbuffer_draw=true;source.containers[0].transform.position=scene::Vec3{};

    config.key_output=Profile::separate_blend_and_constant_alpha;
    alpha_near(sample(),0.675f); // .35 shared BLEND, then .5*(1-.35)+.35.
    source.auto_key_position.z=40;alpha_near(sample(),0.35f);
    front.color=std::array<float,4>{1,0,0,1};
    alpha_near(sample(),0.2f); // Opaque shared key is suppressed by auto-key.
    source.auto_key_position.z=0;alpha_near(sample(),1);
    front.key->draw_key=false;alpha_near(sample(),0.2f);
    front.key->draw_key=true;front.key->draw_rgb=false;alpha_near(sample(),1);

    // A point behind the camera leaves its input unchanged in 4C4300.
    // Default camera is at positive Z; this large positive raw Z then skips
    // the auto-key pass via the caller's depth<=1 check.
    source.auto_key_position.z=1000000;const auto behind=sample();alpha_near(behind,0.2f);
    require(behind.drawn==1,"behind-camera auto-key projection unexpectedly rendered key");
    source.auto_key_position_animated=true;bool rejected=false;
    try {(void)sample();}catch(const std::runtime_error&) {rejected=true;}
    require(rejected,"animated auto-key plane silently used static coordinates");
}
