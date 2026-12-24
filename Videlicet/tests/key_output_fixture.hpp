#pragma once

inline void test_key_output_multipass() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* message) {if(!ok) throw std::runtime_error(message);};
    scene::Scene source;source.containers.resize(2);source.roots={0,1};
    for(auto& node:source.containers) {
        node.geometry_kind=4;node.geometry_active=true;node.plugin_names={"Rectangle"};
        node.material_enabled=true;node.expert.emplace();node.expert->line_antialias=false;
    }
    source.containers[0].color=std::array<float,4>{0,0,1,1};
    auto& front=source.containers[1];front.color=std::array<float,4>{1,0,0,0.5f};
    front.transform.position=scene::Vec3{0,0,20};front.key.emplace();front.key_active=true;
    render::FrameSelection config;config.line_antialias=false;
    config.key_output=render::FrameSelection::KeyOutput::multipass_without_separate_blend;
    config.clear_color=std::array<float,4>{0,0,0,0.2f};
    bool alpha_available=false;
    {render::detail::Context context(8,8);GLint bits=0;glGetIntegerv(GL_ALPHA_BITS,&bits);alpha_available=bits>=8;}
    const auto pool=std::filesystem::current_path()/"text-texture-test-pool";
    const auto sample=[&](const scene::Scene& value) {return render::frame(runtime::Instance(value),pool,64,64,0,config);};
    if(!alpha_available) {
        bool rejected=false;try {(void)sample(source);}catch(const std::runtime_error&) {rejected=true;}
        require(rejected,"key output silently used an alpha-less framebuffer");return;
    }
    const auto center=(32*64+32)*4;
    const auto alpha_near=[&](const render::Result& result,float expected) {
        require(result.skipped==0,"key output skipped geometry");
        require(std::abs(int(result.image.rgba[center+3])-int(std::lround(expected*255)))<=2,
                "key alpha differs from recovered multipass blend equation");
    };
    // Opaque no-key background must preserve destination alpha. Transparent
    // key BLEND is A*(1-D)+D, not the RGB pass's A*A+D*(1-A).
    const std::array<float,5> expected{0.7f,0.6f,0.0f,0.3f,0.35f};
    for(unsigned mode=0;mode<expected.size();++mode) {
        front.key->render_mode=mode;
        const auto result=sample(source);alpha_near(result,expected[mode]);
        require(result.drawn==3,"transparent key output did not submit its separate draw");
        require(result.image.rgba[center]>120 && result.image.rgba[center]<140 &&
                result.image.rgba[center+2]>120 && result.image.rgba[center+2]<140,
                "key-only pass modified RGB");
    }
    front.key->render_mode=1;front.key->draw_key=false;
    alpha_near(sample(source),0.2f);
    front.key->draw_key=true;front.key->alpha_as_key_only=true;
    const auto key_only_alpha=sample(source);alpha_near(key_only_alpha,0.6f);
    require(key_only_alpha.image.rgba[center]>240 && key_only_alpha.image.rgba[center+2]<10,
            "alpha-as-key-only failed RGB/key separation");
    front.key->alpha_as_key_only=false;front.key->draw_rgb=false;
    const auto hidden_rgb=sample(source);alpha_near(hidden_rgb,0.6f);
    require(hidden_rgb.drawn==2 && hidden_rgb.image.rgba[center]<10 && hidden_rgb.image.rgba[center+2]>240,
            "RGB-disabled key failed to draw only its key");

    // A foreground depth occluder hides color, not the separate key pass.
    front.key->draw_rgb=true;source.containers[0].transform.position=scene::Vec3{0,0,40};
    const auto occluded=sample(source);alpha_near(occluded,0.6f);
    require(occluded.image.rgba[center]<10 && occluded.image.rgba[center+2]>240,
            "key pass depth override leaked into preceding RGB drawing");
    source.containers[0].transform.position=scene::Vec3{};

    front.key->automatic_alpha=false;front.key->alpha=0.25f;
    front.alpha_active=true;front.transform.alpha=0.8f;
    alpha_near(sample(source),0.36f); // .25*.8*(1-.2)+.2; material .5 replaced.
    front.key->alpha=0;alpha_near(sample(source),0.2f);
    front.key->alpha=0.25f;front.key->automatic_alpha=true;
    alpha_near(sample(source),0.52f); // automatic uses material .5 times local .8.

    // Full alpha enters the opaque list and automatic key shares the draw.
    front.alpha_active=false;front.color=std::array<float,4>{1,0,0,1};
    const auto opaque=sample(source);alpha_near(opaque,1);
    require(opaque.drawn==2,"opaque automatic key unnecessarily redrawn");
    front.key->automatic_alpha=false;
    const auto manual_opaque=sample(source);alpha_near(manual_opaque,0.4f);
    require(manual_opaque.drawn==3,"opaque manual key missed its preceding alpha-only draw");
    front.key->draw_rgb=false;front.key->render_mode=4;
    alpha_near(sample(source),0.45f); // Opaque mode 4 is ADD, unlike transparent fallback.

    front.key->render_mode=1;front.texture_active=true;
    front.texture_refs={"IMAGE*wide-alpha"};front.texture_state.emplace();front.texture_state->type=2;
    alpha_near(sample(source),0.2f+0.25f*(128.0f/255)*0.8f);
    // Disabling depth in the key pass must not disable the cache stencil gate.
    source.containers[0].cache_source_active=true;source.containers[0].cache_source_layer=1;
    front.cache_target_active=true;front.cache_target_layer=1;
    alpha_near(sample(source),0.2f);

    front.key->has_animation=true;
    bool rejected=false;try {(void)sample(source);}catch(const std::runtime_error&) {rejected=true;}
    require(rejected,"animated key output silently treated as static");

    // Cached glyph fixtures have zero advance, so all three fill polygons
    // overlap. A character color override switches to the original material,
    // and the following unstyled character resets to that material too.
    scene::Scene text_scene;text_scene.containers.resize(1);text_scene.roots={0};
    auto& text=text_scene.containers[0];text.geometry_kind=2;text.geometry_active=true;
    text.text_state.emplace();text.text_state->orientation=1;
    text.text_state->font_reference="FONT*expert-outline";text.text_state->text="AAA";
    text.material_enabled=true;text.color=std::array<float,4>{1,1,1,0.2f};
    text.key.emplace();text.key_active=true;text.key->draw_rgb=false;
    text.key->automatic_alpha=false;text.key->alpha=0.1f;text.key->render_mode=0;
    text.expert.emplace();text.expert->line_antialias=false;
    config.clear_color=std::array<float,4>{0,0,0,0};
    const auto glyph_alpha=[&] {
        const auto result=render::frame(runtime::Instance(text_scene),std::filesystem::current_path()/"text-texture-test-pool",64,64,0,config);
        require(!result.skipped && result.drawn==1,"key glyph fixture skipped");
        unsigned maximum=0;for(std::size_t i=3;i<result.image.rgba.size();i+=4) maximum=std::max(maximum,unsigned(result.image.rgba[i]));
        return maximum;
    };
    require(std::abs(int(glyph_alpha())-77)<=3,"manual key glyph alpha not used before character overrides");
    text.text_state->character_properties.resize(2);
    text.text_state->character_properties[1].use_color=1;
    require(std::abs(int(glyph_alpha())-128)<=3,"character material reset incorrectly resumed manual key alpha");
}

// Default (key_output disabled) preshaped-key colour path: the transparent
// pass must add destination alpha with ONE,ONE, not SRC_ALPHA/ONE_MINUS_SRC_ALPHA.
inline void test_default_preshaped_alpha() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* message) {if(!ok) throw std::runtime_error(message);};
    bool alpha_available=false;
    {render::detail::Context context(8,8);GLint bits=0;glGetIntegerv(GL_ALPHA_BITS,&bits);alpha_available=bits>=8;}
    if(!alpha_available) return; // software backend owns no destination alpha here
    scene::Scene scene;scene.containers.resize(1);scene.roots={0};
    auto& object=scene.containers[0];
    object.geometry_kind=4;object.geometry_active=true;object.plugin_names={"Rectangle"};
    object.geometry_parameters={{"width",40},{"height",40}};
    object.material_enabled=true;object.color=std::array<float,4>{1,0,0,0.5f};
    object.expert.emplace();object.expert->line_antialias=false;
    const auto center=(32*64+32)*4;
    render::FrameSelection opaque;opaque.line_antialias=false;opaque.keep_alpha=true;
    opaque.clear_color=std::array<float,4>{0.05f,0.1f,0.2f,1.0f};
    const auto kept=render::frame(runtime::Instance(scene),{},64,64,0,opaque);
    require(kept.skipped==0 && kept.drawn==1,"default preshaped alpha object not drawn");
    require(kept.image.rgba[center+3]==255,"default preshaped key did not saturate destination alpha over opaque clear");
    render::FrameSelection flattened=opaque;flattened.keep_alpha=false;
    const auto rgb=render::frame(runtime::Instance(scene),{},64,64,0,flattened);
    require(kept.image.rgba.size()==rgb.image.rgba.size(),"default preshaped alpha size differs");
    for(std::size_t at=0;at<kept.image.rgba.size();at+=4)
        require(kept.image.rgba[at]==rgb.image.rgba[at] && kept.image.rgba[at+1]==rgb.image.rgba[at+1] &&
                kept.image.rgba[at+2]==rgb.image.rgba[at+2],"default preshaped alpha changed RGB");
    // Transparent clear: ordinary additive transparent draws add destination
    // alpha ONE,ONE (0 + 0.5 = 128), not SRC_ALPHA/ONE_MINUS f^2 = 64.
    render::FrameSelection transparent=opaque;
    transparent.clear_color=std::array<float,4>{0,0,0,0};
    const auto over_clear=render::frame(runtime::Instance(scene),{},64,64,0,transparent);
    require(std::abs(int(over_clear.image.rgba[center+3])-128)<=2,
            "ordinary transparent draw did not accumulate alpha ONE,ONE");
    const auto corner=std::size_t(0)*64*4+0;
    require(over_clear.image.rgba[corner+3]==0,"clear pixel outside object gained alpha");
    // Expert reverse-subtract mode affects RGB only; alpha stays the opaque
    // clear's 255 (V theme Dark-BOTTOM-Gradient case).
    object.expert->render_mode=2;
    const auto subtract_overlay=render::frame(runtime::Instance(scene),{},64,64,0,opaque);
    require(subtract_overlay.image.rgba[center+3]==255,
            "subtractive transparent gradient reduced destination alpha below 255");

}
