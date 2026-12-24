#pragma once
#include "../src/render_layer_clear.hpp"
#include "../src/render_frame.hpp"

inline void test_layer_clear() {
    using namespace videlicet::render::detail;
    const auto require=[](bool value,const char* message) {
        if(!value) throw std::runtime_error(message);
    };
    Context context(8,8);
    const auto integer=[](GLenum state) {GLint value=0;glGetIntegerv(state,&value);return value;};
    const auto stencil=[] {unsigned char value=0;glReadPixels(0,0,1,1,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,&value);return value;};
    const auto depth=[] {float value=0;glReadPixels(0,0,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&value);return value;};
    const auto range_is=[&](double first,double last) {
        GLdouble value[2]{};glGetDoublev(GL_DEPTH_RANGE,value);
        require(std::abs(value[0]-first)<1e-6 && std::abs(value[1]-last)<1e-6,"layer depth partition differs");
    };
    unsigned writes=0;
    const auto write=[&](bool enabled) {require(enabled,"layer clear disabled depth writes");++writes;glDepthMask(GL_TRUE);};
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glClearColor(0.25f,0.5f,0.75f,1);glClearDepth(0.25);glClearStencil(0x36);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    std::array<unsigned char,4> color_before{},color_after{};
    glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,color_before.data());
    glClearDepth(0.75);glDepthMask(GL_FALSE);glStencilMask(0);
    glDepthRange(0.2,0.8);
    LayerMasks masks{};masks[6]=0xa5;
    clear_layer_depth(0,6,masks,write);
    require(writes==1 && integer(GL_DEPTH_WRITEMASK)==1,"clear did not enable depth writes");
    require(stencil()==0xa5 && std::abs(depth()-0.75f)<1e-6,"ordinary layer buffers were not cleared");
    require(integer(GL_STENCIL_WRITEMASK)==0xff && integer(GL_STENCIL_FUNC)==GL_NEVER &&
            integer(GL_STENCIL_REF)==0x5a && integer(GL_STENCIL_VALUE_MASK)==0xff,"ordinary stencil setup differs");
    range_is(0.2,0.8);
    glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,color_after.data());
    require(color_before==color_after,"layer clear erased color output");
    for(unsigned hardware:{12u,15u}) {
        masks={};masks[0]=0x11;masks[6]=0x22;masks[12]=0x44;
        glStencilMask(0x12);glClearStencil(0x77);glClearDepth(0.1);
        clear_layer_depth(hardware,6,masks,write);range_is(1.0/3,2.0/3);
        require(integer(GL_STENCIL_REF)==0xee,"partition path failed slot-zero priority");
        clear_layer_depth(hardware,12,masks,write);range_is(0,1.0/3);
        masks[0].reset();
        clear_layer_depth(hardware,6,masks,write);range_is(0,0.5);
        require(integer(GL_STENCIL_REF)==0xdd,"partition path failed slot-six priority");
        masks[6].reset();
        clear_layer_depth(hardware,12,masks,write);range_is(0,1);
        require(integer(GL_STENCIL_REF)==0xbb,"partition path failed slot-twelve priority");
        masks={};masks[3]=0;
        glStencilFunc(GL_EQUAL,0x19,0x5f);
        clear_layer_depth(hardware,3,masks,write);range_is(1.0/3,2.0/3);
        require(integer(GL_STENCIL_FUNC)==GL_EQUAL && integer(GL_STENCIL_REF)==0x19 &&
                integer(GL_STENCIL_VALUE_MASK)==0x5f,"nonprimary slots replaced stencil function");
        require(integer(GL_STENCIL_WRITEMASK)==0x12 && integer(GL_STENCIL_CLEAR_VALUE)==0x77,
                "partition path changed stencil clear/write state");
        require(stencil()==0xa5 && std::abs(depth()-0.75f)<1e-6,"partition path erased existing buffers");
    }
    require(glGetError()==GL_NO_ERROR,"layer clear generated an OpenGL error");
    {
        videlicet::runtime::Instance empty(videlicet::scene::Scene{});
        videlicet::render::FrameSelection selection;
        selection.clear_color=std::array<float,4>{1,0,0,1};
        const auto first=frame_in_context(empty,{},context,0,selection,{});
        selection.clear_color=std::array<float,4>{0,0,1,1};selection.preserve_color=true;
        const auto overlay=frame_in_context(empty,{},context,0,selection,{});
        require(overlay.image.rgba==first.image.rgba,"shared-target overlay cleared previous RGB");
        selection.preserve_color=false;
        const auto reset=frame_in_context(empty,{},context,0,selection,{});
        require(reset.image.rgba!=first.image.rgba && reset.image.rgba[2]==255,
                "ordinary frame stopped clearing color after overlay");
        selection.readback=false;selection.clear_color=std::array<float,4>{1,0,0,1};
        const auto gpu_only=frame_in_context(empty,{},context,0,selection,{});
        require(gpu_only.image.rgba.empty(),"intermediate composite unexpectedly read back pixels");
        selection.readback=true;selection.preserve_color=true;
        const auto completed=frame_in_context(empty,{},context,0,selection,{});
        require(completed.image.rgba==first.image.rgba,"deferred composite readback changed pixels");
    }
}
