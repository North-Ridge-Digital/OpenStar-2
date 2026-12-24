#pragma once

inline void test_key_rgb_controls() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* message) {if(!ok) throw std::runtime_error(message);};
    scene::Scene source;source.containers.resize(2);source.roots={0,1};
    for(auto& n:source.containers) {
        n.geometry_kind=4;n.geometry_active=true;n.plugin_names={"Rectangle"};n.material_enabled=true;
        n.expert.emplace();n.expert->line_antialias=false;
    }
    source.containers[0].color=std::array<float,4>{0,0,1,1};
    auto& front=source.containers[1];front.color=std::array<float,4>{1,0,0,0.5f};
    front.transform.position=scene::Vec3{0,0,20};front.key.emplace();front.key_active=true;
    render::FrameSelection config;config.line_antialias=false;
    const auto sample=[&](const scene::Scene& scene) {
        auto r=render::frame(runtime::Instance(scene),{},64,64,0,config);
        require(!r.skipped,"key RGB fixture skipped geometry");return r;
    };
    const auto center=(32*64+32)*4;const auto blended=sample(source);
    front.key->draw_rgb=false;
    const auto hidden=sample(source);
    require(hidden.drawn==1 && hidden.image.rgba[center+2]>240 && hidden.image.rgba[center]<10,
            "RGB-disabled key drew into color pass");
    front.key_active=false;
    require(sample(source).image.rgba==blended.image.rgba,"inactive key suppressed RGB");
    front.key_active=true;front.key->draw_rgb=true;front.key->draw_key=false;
    front.key->automatic_alpha=false;front.key->alpha=0.1f;
    require(sample(source).image.rgba==blended.image.rgba,"key-channel controls incorrectly changed RGB opacity");
    front.key->alpha_as_key_only=true;
    const auto solid=sample(source);
    require(solid.image.rgba[center]>240 && solid.image.rgba[center+2]<10,"alpha-as-key-only did not disable RGB blending");
    auto next=front;next.key.reset();next.color=std::array<float,4>{0,1,0,0.5f};next.transform.position=scene::Vec3{0,0,40};
    auto sequence=source;sequence.containers.push_back(next);sequence.roots={0,1,2};
    const auto restored=sample(sequence);
    require(restored.image.rgba[center]>120 && restored.image.rgba[center]<140 &&
            restored.image.rgba[center+1]>120 && restored.image.rgba[center+1]<140,
            "key blend-disable leaked into following no-key object");
    // Cache sources still write stencil even if their key disables RGB.
    front.key->draw_rgb=false;front.cache_source_active=true;front.cache_source_layer=1;
    source.containers[0].cache_target_active=true;source.containers[0].cache_target_layer=1;
    const auto stencil=sample(source);
    require(stencil.drawn==2 && stencil.image.rgba[center]<20 && stencil.image.rgba[center+2]<20,
            "RGB-disabled key incorrectly suppressed cache-source stencil draw");

    // 577780: key modes 2/3 force the transparent queue even at full
    // material/container alpha. Expert ADD makes that dispatch observable;
    // the key mode itself must not replace the expert's RGB blend equation.
    auto classified=source;
    classified.containers[0].cache_target_active=false;
    auto& classified_front=classified.containers[1];
    classified_front.cache_source_active=false;
    classified_front.color=std::array<float,4>{1,0,0,1};
    classified_front.key.emplace();classified_front.expert->render_mode=0;
    for(unsigned mode: {0u,1u,2u,3u,4u,0xffffffffu}) {
        classified_front.key->render_mode=mode;
        const auto result=sample(classified);
        require(result.image.rgba[center]>240,"key classification lost foreground RGB");
        require((mode==2 || mode==3)?result.image.rgba[center+2]>240:result.image.rgba[center+2]<10,
                "key mode dispatched into the wrong RGB draw queue");
    }

    // Resolve through an actual render hierarchy, not only runtime getters:
    // an inactive local key inherits the parent's RGB gate; an active local
    // key replaces it, including draw_rgb's constructor default.
    auto inherited=classified;
    inherited.containers.resize(3);inherited.roots={0,2};
    inherited.containers[2].children={1};inherited.containers[1].parent=2;
    inherited.containers[2].key.emplace();inherited.containers[2].key_active=true;
    inherited.containers[2].key->draw_rgb=false;
    inherited.containers[1].key_active=false;
    const auto inherited_hidden=sample(inherited);
    require(inherited_hidden.image.rgba[center]<10 && inherited_hidden.image.rgba[center+2]>240,
            "inherited RGB gate did not reach child drawing");
    inherited.containers[1].key_active=true;
    const auto replaced=sample(inherited);
    require(replaced.image.rgba[center]>240 && replaced.image.rgba[center+2]<10,
            "active child key did not replace inherited RGB gate");
}
