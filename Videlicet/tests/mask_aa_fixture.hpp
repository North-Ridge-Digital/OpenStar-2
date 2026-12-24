#pragma once

// Code-derived replay of 5A97E0's cache source pass and 585330's contour
// state. Deliberately bypasses the native geometry/submission implementation.
inline void test_mask_antialiasing() {
    using namespace videlicet;
    const auto require=[](bool value,const char* message) {if(!value) throw std::runtime_error(message);};
    scene::Scene source;source.containers.resize(2);source.roots={0,1};source.culling=false;
    source.cameras.emplace_back();auto& camera=source.cameras[0];
    camera.projection=2;camera.ortho_bounds={-128,128,-128,128};
    auto& target=source.containers[0];
    target.geometry_kind=4;target.geometry_active=true;target.plugin_names={"Rectangle"};
    target.geometry_parameters={{"width",180},{"height",180}};
    target.color=std::array<float,4>{1,0,0,1};target.material_enabled=true;
    target.expert.emplace();target.expert->line_antialias=false;
    target.cache_target_active=true;target.cache_target_layer=1;
    auto& mask=source.containers[1];mask=target;
    mask.cache_target_active=false;mask.cache_source_active=true;mask.cache_source_layer=1;
    mask.geometry_parameters={{"width",97},{"height",97},{"use_vertexcolors",1}};
    mask.transform.position=scene::Vec3{0,0,20};
    const auto replay=[&](bool smooth,bool outline,unsigned alpha,bool invert,bool target_aa) {
        render::detail::Context context(64,64);
        glViewport(0,0,64,64);glClearColor(0.035f,0.035f,0.045f,1);
        glStencilMask(0xff);glClearStencil(invert?1:0);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
        const auto frustum=render::camera_frustum(camera,render::camera_aspect(source,1),source.camera_aspect==3);
        glMatrixMode(GL_PROJECTION);glLoadIdentity();
        glOrtho(frustum[0],frustum[1],frustum[2],frustum[3],camera.near_clip,camera.far_clip);
        const auto view=render::camera_view(camera);glMultMatrixf(view.data());
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();
        glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);
        glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CCW);
        glEnable(GL_STENCIL_TEST);glStencilMask(1);
        glStencilFunc(GL_NEVER,invert?0xfe:0xff,0xff);glStencilOp(GL_REPLACE,GL_REPLACE,GL_REPLACE);
        glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glTranslatef(0,0,20);glColor4ub(0,255,0,static_cast<GLubyte>(alpha));
        const auto fill=[](float half) {
            // Rectangle::_drawTriangleStrip, single cell, right-to-left.
            glBegin(GL_TRIANGLE_STRIP);glVertex2f(half,-half);glVertex2f(half,half);
            glVertex2f(-half,-half);glVertex2f(-half,half);glEnd();
        };
        // Plugin geometry enters with line smoothing enabled when requested;
        // it has no effect on the filled triangles, only the outline stream.
        if(smooth) {glEnable(GL_LINE_SMOOTH);glEnable(GL_BLEND);}
        if(!outline) fill(48.5f);
        if(smooth || outline) {
            glBegin(GL_LINE_LOOP);glVertex2f(48.5f,48.5f);glVertex2f(-48.5f,48.5f);
            glVertex2f(-48.5f,-48.5f);glVertex2f(48.5f,-48.5f);glEnd();
        }
        glDisable(GL_LINE_SMOOTH);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);
        glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);glStencilFunc(GL_EQUAL,0,1);
        // 577780 classifies the target as transparent whenever GLOBAL line
        // AA is on, even if its local expert disables contour smoothing.
        if(smooth) {glEnable(GL_BLEND);glEnable(GL_ALPHA_TEST);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);}
        glLoadIdentity();glColor4f(1,0,0,1);fill(90);
        if(smooth && target_aa) {
            glEnable(GL_LINE_SMOOTH);glEnable(GL_BLEND);
            glBegin(GL_LINE_LOOP);glVertex2f(90,90);glVertex2f(-90,90);
            glVertex2f(-90,-90);glVertex2f(90,-90);glEnd();
        }
        std::vector<unsigned char> pixels(64*64*4);
        glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        require(glGetError()==GL_NO_ERROR,"mask AA reference replay raised GL error");
        return pixels;
    };
    std::array<unsigned,4> coverage{};
    for(bool target_aa:{false,true}) for(bool smooth:{false,true}) for(bool outline:{false,true})
    for(unsigned alpha:{0u,1u,255u}) for(bool invert:{false,true}) {
        target.expert->line_antialias=target_aa;
        mask.expert->line_antialias=smooth;mask.expert->outline=outline;
        const auto color=(alpha<<24)|0x0000ff00;
        mask.geometry_colors={{"upperleft",color},{"upperright",color},{"lowerleft",color},{"lowerright",color}};
        source.mask_invert=invert?1:0;
        render::FrameSelection selection;selection.line_antialias=smooth;
        const auto actual=render::frame(runtime::Instance(source),{},64,64,0,selection);
        require(actual.drawn==2 && !actual.skipped,"mask AA integration skipped source or target");
        const auto expected=replay(smooth,outline,alpha,invert,target_aa);
        unsigned visible=0;
        for(unsigned y=0;y<64;++y) for(unsigned x=0;x<64;++x) {
            const auto a=(y*64+x)*4,e=((63-y)*64+x)*4;
            if((actual.image.rgba[a]>200)!=(expected[e]>200))
                throw std::runtime_error("mask AA replay coverage differs: smooth="+std::to_string(smooth)+
                    " outline="+std::to_string(outline)+" alpha="+std::to_string(alpha)+" invert="+std::to_string(invert)+
                    " targetAA="+std::to_string(target_aa));
            require(actual.image.rgba[a+1]<20,"AA mask source wrote color despite stencil NEVER");
            visible+=actual.image.rgba[a]>200;
        }
        if(!target_aa && !outline && !invert && alpha!=1) coverage[(alpha==255?2:0)+(smooth?1:0)]=visible;
    }
    std::cout<<"Mask AA replay target pixels: zero-alpha fill="<<coverage[0]<<", zero-alpha AA="<<coverage[1]
             <<", opaque fill="<<coverage[2]<<", opaque AA="<<coverage[3]<<'\n';
}
