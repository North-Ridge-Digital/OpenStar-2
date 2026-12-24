#pragma once

inline void test_expert_blending() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* message) {if(!ok) throw std::runtime_error(message);};
    bool equations=false;
    {render::detail::Context context(8,8);equations=context.blend_equation_function()!=nullptr;}
    scene::Scene base;base.containers.resize(2);base.roots={0,1};
    const std::array<float,3> destination{0.3f,0.5f,0.7f},source{0.8f,0.2f,0.4f};
    for(auto& node:base.containers) {
        node.geometry_kind=4;node.plugin_names={"Rectangle"};node.geometry_active=true;
        node.material_enabled=true;node.expert.emplace();node.expert->line_antialias=false;
    }
    base.containers[0].color=std::array<float,4>{destination[0],destination[1],destination[2],1};
    base.containers[1].color=std::array<float,4>{source[0],source[1],source[2],0.5f};
    base.containers[1].transform.position=scene::Vec3{0,0,20};
    render::FrameSelection no_aa;no_aa.line_antialias=false;
    const auto sample=[&](const scene::Scene& scene) {
        const auto result=render::frame(runtime::Instance(scene),{},64,64,0,no_aa);
        require(!result.skipped,"expert blending fixture skipped geometry");
        std::array<float,3> color{};for(unsigned k=0;k<3;++k) color[k]=result.image.rgba[(32*64+32)*4+k]/255.0f;
        return color;
    };
    const auto equation=[&](unsigned mode,float alpha) {
        std::array<float,3> out{};
        for(unsigned k=0;k<3;++k) {
            const float s=source[k],d=destination[k];
            switch(mode) {
                case 0: out[k]=s*alpha+d;break;
                case 1: out[k]=s*alpha+d*(1-alpha);break;
                case 2: out[k]=equations?d-s*alpha:d+s*alpha;break;
                case 3: out[k]=equations?s*alpha-d:d+s*alpha;break;
                case 4: out[k]=d*s;break;
                case 5: out[k]=d*(1-s);break;
            }
            out[k]=std::clamp(out[k],0.0f,1.0f);
        }
        return out;
    };
    const auto close=[&](const auto& actual,const auto& expected,const char* message) {
        for(unsigned k=0;k<3;++k) require(std::abs(actual[k]-expected[k])<=3.0f/255,message);
    };
    for(unsigned mode=0;mode<6;++mode) {
        auto scene=base;scene.containers[1].expert->render_mode=mode;
        for(float alpha:{0.25f,0.5f,0.75f}) {
            (*scene.containers[1].color)[3]=alpha;
            close(sample(scene),equation(mode,alpha),"expert transparent RGB blend equation/factors differ");
        }
        (*scene.containers[1].color)[3]=1;
        close(sample(scene),source,"expert render mode forced opaque geometry into blend pass");
    }
    auto inherited=base;
    // Mask mode does not override transparent classification without MSAA,
    // on either driver or legacy software rendering.
    for(auto mode:{0u,1u,2u,3u,0xffffffffu}) {
        auto single=base;single.containers[1].expert->transparency_mode=mode;
        close(sample(single),equation(1,0.5f),"single-sample transparency mode changed ordinary blend result");
    }
    scene::Container parent;parent.expert.emplace();parent.expert->render_mode=4;parent.children={1};
    inherited.containers[1].expert.reset();inherited.containers[1].parent=2;
    inherited.containers.push_back(parent);inherited.roots={0,2};
    close(sample(inherited),equation(4,0.5f),"inherited expert blend mode ignored");
    inherited.containers[1].expert.emplace();
    close(sample(inherited),equation(1,0.5f),"local expert did not replace inherited blend mode");
    // A following default or absent expert must restore factors AND equation.
    for(bool absent:{false,true}) {
        auto sequence=base;sequence.containers[1].expert->render_mode=3;
        auto next=base.containers[1];next.color=std::array<float,4>{0.1f,0.6f,0.2f,0.5f};
        next.transform.position=scene::Vec3{0,0,40};if(absent) next.expert.reset();
        sequence.containers.push_back(next);sequence.roots={0,1,2};
        auto expected=equation(3,0.5f);
        for(unsigned k=0;k<3;++k) expected[k]=0.5f*(*next.color)[k]+0.5f*expected[k];
        close(sample(sequence),expected,"expert subtractive blending leaked into following object");
    }
}
