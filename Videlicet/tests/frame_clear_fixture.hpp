#pragma once

inline void test_frame_clear_write_state() {
    using namespace videlicet;
    const auto require=[](bool value,const char* message) {
        if(!value) throw std::runtime_error(message);
    };
    render::detail::Context context(8,8);
    scene::Scene source;source.mask_invert=0xa5;
    runtime::Instance instance(source);
    render::FrameSelection selection;
    selection.clear_color=std::array<float,4>{0.2f,0.4f,0.6f,0.8f};
    GLint alpha_bits=0;glGetIntegerv(GL_ALPHA_BITS,&alpha_bits);
    if(alpha_bits>=8) selection.key_output=render::FrameSelection::KeyOutput::multipass_without_separate_blend;
    // Seed all three buffers, then leave masks/scissor inconsistent with the
    // requested pass. This tests recovered pre-clear setup, not general reuse.
    glClearColor(1,0,1,0);glClearDepth(0.25);glClearStencil(0x36);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    glClearDepth(0.75);glDepthMask(GL_FALSE);glStencilMask(0);
    glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
    glEnable(GL_SCISSOR_TEST);glScissor(2,2,1,1);
    const auto result=render::detail::frame_in_context(instance,{},context,0,selection,{});
    require(result.drawn==0 && result.skipped==0,"empty clear fixture unexpectedly drew geometry");
    for(std::size_t i=0;i<result.image.rgba.size();i+=4) {
        require(std::abs(int(result.image.rgba[i])-51)<=1 &&
                std::abs(int(result.image.rgba[i+1])-102)<=1 &&
                std::abs(int(result.image.rgba[i+2])-153)<=1,"frame clear inherited color mask or scissor");
        if(alpha_bits>=8) require(std::abs(int(result.image.rgba[i+3])-204)<=1,"frame clear inherited alpha write mask");
    }
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    std::array<float,64> depth{};std::array<unsigned char,64> stencil{};
    glReadPixels(0,0,8,8,GL_DEPTH_COMPONENT,GL_FLOAT,depth.data());
    glReadPixels(0,0,8,8,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,stencil.data());
    for(unsigned i=0;i<64;++i) {
        require(std::abs(depth[i]-0.75f)<1e-6,"frame clear inherited disabled depth writes");
        require(stencil[i]==0xa5,"frame clear inherited stencil write mask");
    }
    require(glGetError()==GL_NO_ERROR,"frame clear fixture produced GL error");
}
