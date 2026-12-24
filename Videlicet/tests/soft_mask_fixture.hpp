#pragma once
#include "../src/render_soft_mask.hpp"
// SoftMask shader plugin: uniforms (sub_100011D0), fragment alpha
// (SoftMask.frag), inheritance (calculate_local_data 58E8E0), transparency
// (577780 local_shader) and the AN_SHADER_PLUGIN Progress lane.
inline void test_soft_mask() {
    using namespace videlicet;
    namespace d=render::detail;
    const auto require=[](bool ok,const char* what){if(!ok) throw std::runtime_error(std::string("soft mask: ")+what);};
    const auto near=[](float a,float b){return std::abs(a-b)<1e-4f;};
    // Defaults on a 100x80 window: centre (50,40), direction (cos 90, sin 90).
    auto u=d::soft_mask_uniforms({},false,false,100,80);
    require(near(u.center_x,50) && near(u.center_y,40) && near(u.direction_x,0) && near(u.direction_y,1),"default uniforms");
    require(near(u.gradient_width,5) && near(u.blank,0),"default widths");
    require(d::soft_mask_alpha(u,60,10)==1,"positive side not opaque");
    require(near(d::soft_mask_alpha(u,47.5f,10),0.5f),"gradient midpoint");
    require(d::soft_mask_alpha(u,44,70)==0,"beyond gradient not clear");
    require(near(d::soft_mask_alpha(u,49,10),0.896f),"gradient curve");
    // Progress moves the centre along (sin a, cos a) in units of width/height.
    u=d::soft_mask_uniforms({{"Progress",10}},false,false,100,80);
    require(near(u.center_x,60) && near(u.center_y,40),"progress centre");
    require(near(d::soft_mask_alpha(u,57.5f,0),0.5f),"progress gradient");
    u=d::soft_mask_uniforms({{"CenterX",20},{"CenterY",25},{"GradientWidth",10},{"Blank",4}},false,false,100,80);
    require(near(u.center_x,20) && near(u.center_y,20) && near(u.gradient_width,10) && near(u.blank,4),"stored parameters");
    require(d::soft_mask_alpha(u,16.5f,0)==1,"blank band not opaque");
    require(near(d::soft_mask_alpha(u,11,0),0.5f),"gradient after blank");
    u=d::soft_mask_uniforms({},true,false,100,80);
    require(d::soft_mask_alpha(u,60,10)==0 && d::soft_mask_alpha(u,44,10)==1,"invert");
    u=d::soft_mask_uniforms({},false,true,100,80);
    require(near(d::soft_mask_alpha(u,52.5f,10),0.5f) && d::soft_mask_alpha(u,56,10)==0,"mirror");
    // Rotation 90: direction (-1,0); the opaque side is below the centre.
    u=d::soft_mask_uniforms({{"Rotation",90}},false,false,100,80);
    require(near(u.direction_x,-1) && near(u.direction_y,0),"rotation direction");
    require(d::soft_mask_alpha(u,90,30)==1 && d::soft_mask_alpha(u,90,45)==0 && near(d::soft_mask_alpha(u,10,42.5f),0.5f),"rotated mask");
    // Rotation 45: direction (-0.707,0.707). The program's "proj" subtracts the
    // y term, so (45,45) (offset -5,5) has proj 0 and dist 7.07: cleared.
    u=d::soft_mask_uniforms({{"Rotation",45}},false,false,100,80);
    require(d::soft_mask_alpha(u,45,45)==0 && d::soft_mask_alpha(u,55,35)==1,"diagonal mask");

    // Rendering: a red rectangle under a SoftMask group equals lerp(background,
    // unmasked, final_alpha) at every pixel.
    scene::Scene s;s.containers.resize(2);s.roots={0};
    s.containers[0].children={1};
    auto& group=s.containers[0];
    group.shader_active=true;group.shader.emplace();group.shader->plugin="SoftMask";
    auto& rect=s.containers[1];rect.parent=0;rect.geometry_kind=4;rect.geometry_active=true;
    rect.plugin_names={"Rectangle"};rect.material_enabled=true;rect.color=std::array<float,4>{1,0,0,1};
    rect.geometry_parameters={{"width",400},{"height",400}};
    const int w=64,h=64;
    const auto draw=[&](const scene::Scene& scene){return render::frame(runtime::Instance(scene),{},w,h);};
    const auto expect_masked=[&](const render::Result& masked,const render::Result& full,const render::Result& empty,
                                 const d::SoftMaskUniforms& uniforms) {
        for(int y=0;y<h;++y) for(int x=0;x<w;++x) for(int k=0;k<4;++k) {
            const auto at=(std::size_t(y)*w+x)*4+k;
            const float m=d::soft_mask_alpha(uniforms,x+0.5f,y+0.5f);
            const float b=empty.image.rgba[at],a=full.image.rgba[at];
            if(masked.image.rgba[at]!=std::uint8_t(std::lround(b+(a-b)*m))) return false;
        }
        return true;
    };
    group.shader_active=false;const auto full=draw(s);
    rect.geometry_active=false;const auto empty=draw(s);rect.geometry_active=true;
    require(full.skipped==0 && full.image.rgba!=empty.image.rgba,"fixture rectangle not drawn");
    group.shader_active=true;
    const auto masked=draw(s);
    require(masked.skipped==0 && masked.image.rgba!=full.image.rgba,"mask ignored");
    require(expect_masked(masked,full,empty,d::soft_mask_uniforms({},false,false,w,h)),"masked pixels differ from lerp");
    // A small object: only its padded screen rectangle is read back and blended,
    // at its own window offset; one wholly on the open side is drawn unchanged.
    {
        auto small=s;auto& r=small.containers[1];
        r.geometry_parameters={{"width",40},{"height",40}};r.transform.position=scene::Vec3{0,10,0};
        group.shader_active=false;small.containers[0].shader_active=false;
        const auto small_full=draw(small);
        small.containers[0].shader_active=true;
        const auto small_masked=draw(small);
        require(small_full.image.rgba!=empty.image.rgba && small_masked.image.rgba!=small_full.image.rgba,"small object not masked");
        require(expect_masked(small_masked,small_full,empty,d::soft_mask_uniforms({},false,false,w,h)),"small object region misplaced");
        r.transform.position=scene::Vec3{35,10,0};
        const auto open_masked=draw(small);
        small.containers[0].shader_active=false;
        require(open_masked.image.rgba==draw(small).image.rgba && open_masked.image.rgba!=empty.image.rgba,"open-side object changed");
        group.shader_active=true;
    }
    group.shader->floats["Progress"]=-20;group.shader->bools["Invert"]=true;
    require(expect_masked(draw(s),full,empty,d::soft_mask_uniforms({{"Progress",-20}},true,false,w,h)),"stored parameters ignored");
    group.shader->floats.clear();group.shader->bools.clear();
    // An own active shader replaces the inherited one; an inactive one does not.
    rect.shader.emplace();rect.shader->plugin="WaterShader";
    require(draw(s).image.rgba==masked.image.rgba,"inactive own shader replaced inherited mask");
    rect.shader_active=true;
    require(draw(s).image.rgba==full.image.rgba,"own shader did not replace inherited mask");
    rect.shader_active=false;rect.shader.reset();
    group.shader->plugin="WaterShader";
    require(draw(s).image.rgba==full.image.rgba,"other shader plugin masked");
    group.shader->plugin="SoftMask";
    // A multisampled frame is read through its resolve (a direct read of a
    // multisampled framebuffer is GL_INVALID_OPERATION).
    bool driver=false;
    {render::detail::Context probe(8,8);driver=bool(probe.driver);}
    if(driver) {
        render::FrameSelection msaa;msaa.samples=4;
        const auto ms=[&](const scene::Scene& scene){return render::frame(runtime::Instance(scene),{},w,h,0,msaa);};
        group.shader_active=false;const auto ms_full=ms(s);
        rect.geometry_active=false;const auto ms_empty=ms(s);rect.geometry_active=true;
        group.shader_active=true;const auto ms_masked=ms(s);
        require(ms_masked.skipped==0 && ms_masked.warnings.empty(),"multisampled mask failed");
        require(expect_masked(ms_masked,ms_full,ms_empty,d::soft_mask_uniforms({},false,false,w,h)),"multisampled mask differs from lerp");
    }

    // Animated Progress (AN_SHADER_PLUGIN::Animate case 1) on the owner's director.
    {
        auto animated=s;auto& shader=*animated.containers[0].shader;
        animated.containers[0].director_name="Default";shader.floats["Progress"]=0;
        scene::ParameterChannel lane;lane.name="Progress";lane.kind=3;
        lane.channel.keys.resize(2);
        lane.channel.keys[0].time=0;lane.channel.keys[0].value={0};
        lane.channel.keys[1].time=1;lane.channel.keys[1].value={30};
        shader.parameter_channels.push_back(lane);
        runtime::Instance instance(animated);
        instance.seek_stage(1);
        require(near(instance.shader_floats(0).at("Progress"),30),"Progress lane not sampled");
        const auto end=render::frame(instance,{},w,h);
        require(expect_masked(end,full,empty,d::soft_mask_uniforms({{"Progress",30}},false,false,w,h)),"animated Progress not rendered");
        instance.seek_stage(0);
        require(near(instance.shader_floats(0).at("Progress"),0),"Progress lane start");
        auto unbound=animated;unbound.containers[0].shader->floats.erase("Progress");
        runtime::Instance loose(unbound);loose.seek_stage(1);
        require(!loose.shader_floats(0).contains("Progress"),"lane bound to absent parameter");
    }

    // 577780: the masked node is transparent, so a later opaque node is drawn
    // first and shows through the cleared side; fragments with final alpha 0 are
    // discarded by the alpha test and leave no depth behind.
    {
        scene::Scene layered;layered.containers.resize(3);layered.roots={0};
        auto& root=layered.containers[0];root.children={1,2};root.priority_active=true;
        auto& front=layered.containers[1];front=rect;front.parent=0;front.transform.position=scene::Vec3{0,0,10};
        front.shader_active=true;front.shader.emplace();front.shader->plugin="SoftMask";
        auto& back=layered.containers[2];back=rect;back.parent=0;back.color=std::array<float,4>{0,1,0,1};
        const auto left=(std::size_t(32)*w+2)*4,right=(std::size_t(32)*w+60)*4;
        // Without global line antialiasing (577780's geometry case) the plain
        // rectangles are opaque, so only the shader makes the front transparent.
        render::FrameSelection no_line_aa;no_line_aa.line_antialias=false;
        const auto opaque_back=render::frame(runtime::Instance(layered),{},w,h,0,no_line_aa);
        require(opaque_back.image.rgba[right]>240 && opaque_back.image.rgba[right+1]<10,"front not in front");
        require(opaque_back.image.rgba[left+1]>240 && opaque_back.image.rgba[left]<10,"masked node drawn in opaque pass");
        // Both transparent, authored order under the priority group: front first.
        back.alpha_active=true;back.transform.alpha=0.5f;
        const auto blended_back=draw(layered);
        require(blended_back.image.rgba[left+1]>100 && blended_back.image.rgba[left+1]<160,"discarded fragments kept depth");
        require(blended_back.image.rgba[right]>240 && blended_back.image.rgba[right+1]<10,"front depth lost");
    }
}
