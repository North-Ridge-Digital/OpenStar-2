#pragma once

inline void test_key_output_combined() {
    using namespace videlicet;
    using Profile=render::FrameSelection::KeyOutput;
    const auto require=[](bool ok,const char* message) {if(!ok) throw std::runtime_error(message);};
    scene::Scene source;source.containers.resize(2);source.roots={0,1};
    for(auto& node:source.containers) {
        node.geometry_kind=4;node.geometry_active=true;node.plugin_names={"Rectangle"};
        node.material_enabled=true;node.expert.emplace();node.expert->line_antialias=false;
    }
    source.containers[0].color=std::array<float,4>{0,0,1,1};
    auto& front=source.containers[1];front.color=std::array<float,4>{1,0,0,0.5f};
    front.transform.position=scene::Vec3{0,0,20};front.key.emplace();front.key_active=true;front.key->alpha=0.25f;
    render::FrameSelection config;config.line_antialias=false;
    config.clear_color=std::array<float,4>{0,0,0,0.2f};
    const auto pool=std::filesystem::current_path()/"text-texture-test-pool";
    const auto sample=[&](const scene::Scene& value) {return render::frame(runtime::Instance(value),pool,64,64,0,config);};
    bool supported=false;
    {render::detail::Context context(8,8);GLint bits=0;glGetIntegerv(GL_ALPHA_BITS,&bits);
     supported=bits>=8 && context.blend_func_separate_function() && context.blend_color_function();}
    if(!supported) {
        for(auto profile:{Profile::separate_blend,Profile::separate_blend_and_constant_alpha}) {
            config.key_output=profile;bool rejected=false;
            try {(void)sample(source);}catch(const std::runtime_error&) {rejected=true;}
            require(rejected,"unsupported combined key profile silently downgraded");
        }
        return;
    }
    const auto center=(32*64+32)*4;
    const auto alpha_near=[&](const render::Result& result,float expected) {
        require(!result.skipped,"combined key fixture skipped geometry");
        expected=std::clamp(expected,0.0f,1.0f);
        if(std::abs(int(result.image.rgba[center+3])-int(std::lround(expected*255)))>2)
            throw std::runtime_error("combined key alpha: got "+std::to_string(result.image.rgba[center+3])+" expected "+std::to_string(expected));
    };
    // Cross product protects the actual category comparison (<2), including
    // non-identical subtract/multiply modes and capability-5 manual fallback.
    for(unsigned expert=0;expert<6;++expert) {
        front.expert->render_mode=expert;
        config.key_output=Profile::disabled;const auto rgb=sample(source);
        for(auto profile:{Profile::separate_blend,Profile::separate_blend_and_constant_alpha})
        for(bool automatic:{false,true}) for(unsigned key=0;key<5;++key) {
            config.key_output=profile;front.key->automatic_alpha=automatic;front.key->render_mode=key;
            const bool combined=(automatic || profile==Profile::separate_blend_and_constant_alpha) && ((expert<2)==(key<2));
            float s=0,d=0.2f;unsigned equation=combined?expert:key;
            if(combined) {
                s=automatic?0.5f:0.5f*0.25f;
                if(key==1) {if(automatic) s*=0.5f;d*=automatic?0.5f:0.75f;}
                if(key==4 && automatic) d*=0.5f;
            } else {
                const float a=automatic?0.5f:0.5f*0.25f;
                s=a;
                if(key==1) s*=0.8f;
                if(key==4) d*=1-a;
            }
            const auto result=sample(source);
            alpha_near(result,equation==2?d-s:equation==3?s-d:s+d);
            require(result.drawn==(combined?2u:3u),"combined key eligibility selected wrong number of passes");
            for(unsigned c=0;c<3;++c) require(std::abs(int(result.image.rgba[center+c])-int(rgb.image.rgba[center+c]))<=2,
                                            "combined key changed expert RGB equation");
        }
    }
    // No expert bypasses the category comparison. The default RGB ADD
    // equation is also the alpha equation, even with subtract key modes.
    front.expert.reset();config.key_output=Profile::separate_blend_and_constant_alpha;
    front.key->automatic_alpha=true;
    for(unsigned key:{2u,3u}) {
        front.key->render_mode=key;const auto result=sample(source);alpha_near(result,0.7f);
        require(result.drawn==2,"absent expert incorrectly forced a separate key pass");
    }
    front.key->render_mode=1;front.key->alpha_as_key_only=true;
    alpha_near(sample(source),0.5f); // Shared blending is disabled for RGB AND alpha.
    front.key->alpha_as_key_only=false;
    source.containers[0].transform.position=scene::Vec3{0,0,40};
    alpha_near(sample(source),0.2f); // Shared draw retains depth test, unlike fallback.
    front.key->draw_rgb=false;alpha_near(sample(source),0.6f);
    source.containers[0].transform.position=scene::Vec3{};front.key->draw_rgb=true;

    // Ordinary opaque manual keys share the draw, retaining initial
    // ONE/ZERO RGB and ONE/ONE alpha factors, regardless of stored key mode.
    front.expert.emplace();front.expert->line_antialias=false;
    front.color=std::array<float,4>{1,0,0,1};front.key->automatic_alpha=false;
    for(unsigned key:{0u,1u,4u}) {
        front.key->render_mode=key;const auto result=sample(source);alpha_near(result,0.45f);
        require(result.drawn==2,"opaque manual key missed combined draw");
    }
    front.texture_active=true;front.texture_refs={"IMAGE*stripe"};front.texture_state.emplace();front.texture_state->type=3;
    for(unsigned key:{0u,1u,4u}) {
        front.key->render_mode=key;
        alpha_near(sample(source),key==0?0.45f:key==1?0.2125f:0.4f);
    }

    // Combined alpha state cannot leak into a following no-key RGB object.
    front.texture_active=false;front.color=std::array<float,4>{1,0,0,0.5f};
    front.key->automatic_alpha=true;front.key->render_mode=1;
    auto next=front;next.key.reset();next.transform.position=scene::Vec3{0,0,40};
    next.color=std::array<float,4>{0,1,0,0.5f};
    auto sequence=source;sequence.containers.push_back(next);sequence.roots={0,1,2};
    alpha_near(sample(sequence),0.35f);

    // Container and texture alpha remain fragment inputs, distinct from
    // capability 5's constant blend alpha. Exercise all three profiles.
    front.key->automatic_alpha=false;front.alpha_active=true;front.transform.alpha=0.5f;
    front.texture_active=true;front.texture_refs={"IMAGE*wide-alpha"};front.texture_state->type=2;
    const float fragment=0.5f*0.5f*(128.0f/255);
    config.key_output=Profile::separate_blend_and_constant_alpha;
    alpha_near(sample(source),fragment*0.25f+0.2f*0.75f);
    config.key_output=Profile::separate_blend;
    alpha_near(sample(source),fragment*0.25f*0.8f+0.2f);
    config.key_output=Profile::multipass_without_separate_blend;
    alpha_near(sample(source),0.25f*0.5f*(128.0f/255)*0.8f+0.2f);

    // Ordinary opaque manual drawing intentionally retains blend factors
    // left by a previous key-only draw (5A9D30 has no factor reset).
    config.key_output=Profile::separate_blend;
    auto retained=source;retained.zsort=0;
    retained.containers[1].texture_active=false;retained.containers[1].alpha_active=false;
    retained.containers[1].color=std::array<float,4>{1,0,0,1};
    retained.containers[1].key->draw_rgb=false;retained.containers[1].key->alpha=0.5f;
    auto last=retained.containers[1];last.key->draw_rgb=true;last.key->render_mode=0;last.key->alpha=0.25f;
    last.color=std::array<float,4>{0,1,0,1};last.transform.position=scene::Vec3{0,0,40};
    retained.containers.push_back(last);retained.roots={0,1,2};
    const auto carried=sample(retained);alpha_near(carried,0.7f);
    require(carried.image.rgba[center+1]>99 && carried.image.rgba[center+1]<105 && carried.image.rgba[center+2]>250,
            "opaque manual draw lost original carried blend factors");
}
