#pragma once

// RENDER_EDITOR::do_redraw 62A8A0: all occupied layers draw back to front into
// one framebuffer; only the first pass clears color (calculate_zsort 62FF40),
// later layers clear depth/stencil only (zbuffer_clear 62D3B0), so a later
// layer composites over earlier color. recompute_camera 62FB20 takes the clear
// from the MAIN-layer scene.
inline void test_program_output() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* why){if(!ok) throw std::runtime_error(why);};
    const auto quad=[](std::array<float,4> color,float width) {
        scene::Scene s;s.containers.resize(1);s.roots={0};
        auto& c=s.containers[0];c.name="panel";c.geometry_kind=4;c.plugin_names={"Rectangle"};c.geometry_active=true;
        c.color=color;c.material_enabled=true;c.geometry_parameters["width"]=width;c.geometry_parameters["height"]=width;
        return s;
    };
    const runtime::Instance back(quad({1,0,0,1},200)),front(quad({0,0,1,0.5f},60));
    render::ProgramOutput output(128,96,1);
    render::RenderSession back_session,front_session;
    render::FrameSelection first;first.readback=false;first.clear_color=std::array<float,4>{0,1,0,1};first.clear_stencil=0;
    render::FrameSelection later;later.readback=false;later.preserve_color=true;
    back_session.render_into(output,back,{},0,first);
    front_session.render_into(output,front,{},0,later);
    const auto image=output.read();
    require(image.width==128 && image.height==96,"program frame size");
    const auto at=[&](unsigned x,unsigned y) {
        const std::size_t p=(std::size_t(y)*image.width+x)*4;
        return std::array<int,3>{image.rgba[p],image.rgba[p+1],image.rgba[p+2]};
    };
    const auto centre=at(64,48),edge=at(2,2);
    // Front: 50% blue over the back layer's opaque red, never over a fresh clear.
    require(centre[0]>115 && centre[0]<140 && centre[1]<10 && centre[2]>115 && centre[2]<140,
            "later layer did not blend over the earlier layer's color");
    // Outside both quads the first pass's clear survives the later layer.
    require(edge[0]<10 && edge[1]>245 && edge[2]<10,"later layer cleared the first layer's color");
    // Preshaped key: opaque items write destination alpha; ordinary shared
    // transparent key draws add with ONE,ONE. A non-key transparent colour
    // pass has alpha color-mask off, so it must not turn the opaque clear's
    // 255 into 255-255*f*(1-f) (~191 for this 50% quad), nor turn a
    // transparent clear's 0 into coverage alpha.
    GLint alpha_bits=0;glGetIntegerv(GL_ALPHA_BITS,&alpha_bits);
    if(alpha_bits>=8) {
        const auto kept=output.read(true);
        const auto kept_alpha=[&](unsigned x,unsigned y) {
            return int(kept.rgba[(std::size_t(y)*kept.width+x)*4+3]);
        };
        require(kept_alpha(64,48)==255,"preshaped key: 50% layer over opaque lowered destination alpha");
        require(kept_alpha(2,2)==255,"preshaped key: opaque clear lost destination alpha");
        render::FrameSelection solo; solo.readback=false;
        solo.clear_color=std::array<float,4>{0,0,0,0}; solo.clear_stencil=0;
        front_session.render_into(output,front,{},0,solo);
        const auto clear_kept=output.read(true);
        const int solo_a=int(clear_kept.rgba[(std::size_t(48)*clear_kept.width+64)*4+3]);
        require(solo_a>=120 && solo_a<=136,"preshaped key: transparent clear did not accumulate ONE,ONE alpha");
    }
    // No layer drew: the frame still clears (calculate_zsort runs regardless).
    output.clear({0,1,0,1},0);
    const auto empty=output.read();
    require(empty.rgba[1]==255 && empty.rgba[0]==0,"empty program frame was not cleared");
    require(render::program_clear_color(nullptr,4u,true)==std::array<float,4>{0,0,0,0},
            "no MAIN scene must clear to zero");
    require(output.take_error().empty(),"program output left a GL error");
}
