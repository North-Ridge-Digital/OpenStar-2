#pragma once
// Included after windows.h and GL/gl.h; no vendor-specific entry points.
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
namespace videlicet::render {
class DriverContext {
    HWND window=nullptr;
    HDC dc=nullptr,old_dc=wglGetCurrentDC();
    HGLRC rc=nullptr,old_rc=wglGetCurrentContext();
    GLuint framebuffer=0,color=0,depth=0;
    GLuint resolve_framebuffer=0,resolve_color=0;
    using Gen=void (APIENTRY*)(GLsizei,GLuint*);
    using Delete=void (APIENTRY*)(GLsizei,const GLuint*);
    using Bind=void (APIENTRY*)(GLenum,GLuint);
    using Storage=void (APIENTRY*)(GLenum,GLenum,GLsizei,GLsizei);
    using MultisampleStorage=void (APIENTRY*)(GLenum,GLsizei,GLenum,GLsizei,GLsizei);
    using Blit=void (APIENTRY*)(GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLbitfield,GLenum);
    using Attach=void (APIENTRY*)(GLenum,GLenum,GLenum,GLuint);
    using TextureAttach=void (APIENTRY*)(GLenum,GLenum,GLenum,GLuint,GLint);
    using Status=GLenum (APIENTRY*)(GLenum);
    using GenerateMipmap=void (APIENTRY*)(GLenum);
    Delete delete_buffers=nullptr,delete_frames=nullptr;
    Bind bind_framebuffer=nullptr;
    Blit blit=nullptr;
    unsigned width_=0,height_=0;
    // Optional render target inside this context (dynamic image capture):
    // draw calls bind target_fbo, reads resolve from it and end_read restores it.
    GLuint target_fbo=0,target_resolve_fbo=0;
    unsigned target_width=0,target_height=0;
    bool target_multisampled=false;
    // Live program output: once presenting, the context stays current on the
    // output window's DC (same pixel format, see adopt_window) so each frame
    // avoids two wglMakeCurrent switches. Drawing goes to FBOs, not to the DC.
    HWND present_window=nullptr;
    HDC present_dc=nullptr;
    template<class T> static T procedure(const char* name) {
        const auto p=wglGetProcAddress(name);
        const auto value=reinterpret_cast<std::intptr_t>(p);
        if(!p || value==1 || value==2 || value==3 || value==-1)
            throw std::runtime_error(std::string("missing OpenGL entry point: ")+name);
        return reinterpret_cast<T>(p);
    }
    void release() noexcept {
        if(rc) {
            if(wglMakeCurrent(dc,rc)) {
                if(depth && delete_buffers) delete_buffers(1,&depth);
                if(resolve_color && delete_buffers) delete_buffers(1,&resolve_color);
                if(resolve_framebuffer && delete_frames) delete_frames(1,&resolve_framebuffer);
                if(color && delete_buffers) delete_buffers(1,&color);
                if(framebuffer && delete_frames) delete_frames(1,&framebuffer);
                wglMakeCurrent(nullptr,nullptr);
            }
            wglDeleteContext(rc);rc=nullptr;
        }
        if(present_dc && present_window && IsWindow(present_window)) ReleaseDC(present_window,present_dc);
        present_dc=nullptr;present_window=nullptr;
        if(dc && window) ReleaseDC(window,dc);
        if(window) DestroyWindow(window);
        dc=nullptr;window=nullptr;
        if(old_rc) wglMakeCurrent(old_dc,old_rc);
    }
public:
    struct RenderTarget {
        GLuint fbo=0,resolve_fbo=0,color=0,depth=0,texture=0;
        unsigned width=0,height=0;
        bool multisampled=false;
    };
    DriverContext(const DriverContext&)=delete;
    DriverContext& operator=(const DriverContext&)=delete;
    DriverContext(unsigned width,unsigned height,unsigned samples=1):width_(width),height_(height) {
        if(!samples) throw std::invalid_argument("sample count must be positive");
        try {
            static const ATOM window_class=[] {
                WNDCLASSW wc{};wc.style=CS_OWNDC;wc.lpfnWndProc=DefWindowProcW;
                wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"VidelicetOffscreenGL";
                const auto atom=RegisterClassW(&wc);
                if(!atom) throw std::runtime_error("offscreen window class registration failed");
                return atom;
            }();
            (void)window_class;
            window=CreateWindowExW(0,L"VidelicetOffscreenGL",L"",WS_POPUP,
                0,0,1,1,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
            if(!window) throw std::runtime_error("hidden OpenGL bootstrap window failed");
            dc=GetDC(window);
            PIXELFORMATDESCRIPTOR pfd{};pfd.nSize=sizeof(pfd);pfd.nVersion=1;
            pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
            pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;pfd.cDepthBits=24;
            const auto format=ChoosePixelFormat(dc,&pfd);
            if(!format || !SetPixelFormat(dc,format,&pfd)) throw std::runtime_error("driver pixel format unavailable");
            rc=wglCreateContext(dc);
            if(!rc || !wglMakeCurrent(dc,rc)) throw std::runtime_error("driver OpenGL context failed");
            int major=0,minor=0;
            const auto* version=reinterpret_cast<const char*>(glGetString(GL_VERSION));
            if(!version || std::sscanf(version,"%d.%d",&major,&minor)!=2 || major<3)
                throw std::runtime_error("driver offscreen backend requires compatibility OpenGL 3.0+");
            const auto gen_frames=procedure<Gen>("glGenFramebuffers");
            const auto bind_frames=procedure<Bind>("glBindFramebuffer");
            bind_framebuffer=bind_frames;
            const auto gen_buffers=procedure<Gen>("glGenRenderbuffers");
            const auto bind_buffers=procedure<Bind>("glBindRenderbuffer");
            const auto storage=procedure<Storage>("glRenderbufferStorage");
            const auto attach=procedure<Attach>("glFramebufferRenderbuffer");
            const auto status=procedure<Status>("glCheckFramebufferStatus");
            delete_buffers=procedure<Delete>("glDeleteRenderbuffers");
            delete_frames=procedure<Delete>("glDeleteFramebuffers");
            GLint maximum=0;glGetIntegerv(0x84E8,&maximum); // MAX_RENDERBUFFER_SIZE
            if(width>unsigned(maximum) || height>unsigned(maximum)) throw std::runtime_error("offscreen framebuffer exceeds driver limit");
            MultisampleStorage multisample_storage=nullptr;
            if(samples>1) {
                GLint max_samples=0;glGetIntegerv(0x8D57,&max_samples);
                if(samples>unsigned(max_samples)) throw std::runtime_error("requested multisample count exceeds driver limit");
                multisample_storage=procedure<MultisampleStorage>("glRenderbufferStorageMultisample");
                blit=procedure<Blit>("glBlitFramebuffer");
                gen_frames(1,&resolve_framebuffer);bind_frames(0x8D40,resolve_framebuffer);
                gen_buffers(1,&resolve_color);bind_buffers(0x8D41,resolve_color);
                storage(0x8D41,GL_RGBA8,width,height);attach(0x8D40,0x8CE0,0x8D41,resolve_color);
                if(status(0x8D40)!=0x8CD5) throw std::runtime_error("multisample resolve framebuffer incomplete");
            }
            gen_frames(1,&framebuffer);bind_frames(0x8D40,framebuffer);
            gen_buffers(1,&color);bind_buffers(0x8D41,color);
            if(multisample_storage) multisample_storage(0x8D41,samples,GL_RGBA8,width,height);
            else storage(0x8D41,GL_RGBA8,width,height);
            attach(0x8D40,0x8CE0,0x8D41,color);
            gen_buffers(1,&depth);bind_buffers(0x8D41,depth);
            // Shared DEPTH24_STENCIL8 storage, attached to both aspects.
            if(multisample_storage) multisample_storage(0x8D41,samples,0x88F0,width,height);
            else storage(0x8D41,0x88F0,width,height);
            attach(0x8D40,0x8D00,0x8D41,depth);
            attach(0x8D40,0x8D20,0x8D41,depth);
            glDrawBuffer(0x8CE0);glReadBuffer(0x8CE0);
            if(status(0x8D40)!=0x8CD5 || glGetError()!=GL_NO_ERROR)
                throw std::runtime_error("driver offscreen framebuffer incomplete");
            GLint stencil_bits=0;glGetIntegerv(GL_STENCIL_BITS,&stencil_bits);
            if(stencil_bits<8) throw std::runtime_error("driver framebuffer requires eight stencil bits");
        } catch(...) {release();throw;}
    }
    // Native offscreen-adapter lifecycle, not original Viz framebuffer ABI.
    void make_current() {
        if(present_dc) {
            if(wglMakeCurrent(present_dc,rc)) return;
            present_dc=nullptr;present_window=nullptr; // The output window is gone.
        }
        if(!wglMakeCurrent(dc,rc)) throw std::runtime_error("failed to reactivate driver OpenGL context");
    }
    // Capture target in this context: draw into target.fbo, then resolve its
    // colour into target.texture (or use the single-sample texture FBO directly).
    RenderTarget create_render_target(unsigned width,unsigned height,unsigned samples,GLint internal_format,GLenum format) {
        RenderTarget target;target.width=width;target.height=height;target.multisampled=samples>1;
        const auto gen_frames=procedure<Gen>("glGenFramebuffers");
        const auto gen_buffers=procedure<Gen>("glGenRenderbuffers");
        const auto bind_buffers=procedure<Bind>("glBindRenderbuffer");
        const auto storage=procedure<Storage>("glRenderbufferStorage");
        const auto attach=procedure<Attach>("glFramebufferRenderbuffer");
        const auto attach_texture=procedure<TextureAttach>("glFramebufferTexture2D");
        const auto status=procedure<Status>("glCheckFramebufferStatus");
        const auto ms_storage=samples>1?procedure<MultisampleStorage>("glRenderbufferStorageMultisample"):MultisampleStorage{};
        glGenTextures(1,&target.texture);
        if(!target.texture) throw std::runtime_error("capture texture allocation failed");
        glBindTexture(GL_TEXTURE_2D,target.texture);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
        glTexImage2D(GL_TEXTURE_2D,0,internal_format,GLsizei(width),GLsizei(height),0,format,GL_UNSIGNED_BYTE,nullptr);
        if(target.multisampled) {
            gen_frames(1,&target.fbo);bind_framebuffer(0x8D40,target.fbo);
            gen_buffers(1,&target.color);bind_buffers(0x8D41,target.color);
            ms_storage(0x8D41,samples,internal_format,width,height);
            attach(0x8D40,0x8CE0,0x8D41,target.color);
            gen_buffers(1,&target.depth);bind_buffers(0x8D41,target.depth);
            ms_storage(0x8D41,samples,0x88F0,width,height);
            attach(0x8D40,0x8D00,0x8D41,target.depth);
            attach(0x8D40,0x8D20,0x8D41,target.depth);
            if(status(0x8D40)!=0x8CD5) throw std::runtime_error("multisample capture framebuffer incomplete");
            gen_frames(1,&target.resolve_fbo);bind_framebuffer(0x8D40,target.resolve_fbo);
            attach_texture(0x8D40,0x8CE0,GL_TEXTURE_2D,target.texture,0);
            if(status(0x8D40)!=0x8CD5) throw std::runtime_error("capture resolve framebuffer incomplete");
        } else {
            gen_frames(1,&target.fbo);bind_framebuffer(0x8D40,target.fbo);
            attach_texture(0x8D40,0x8CE0,GL_TEXTURE_2D,target.texture,0);
            gen_buffers(1,&target.depth);bind_buffers(0x8D41,target.depth);
            storage(0x8D41,0x88F0,width,height);
            attach(0x8D40,0x8D00,0x8D41,target.depth);
            attach(0x8D40,0x8D20,0x8D41,target.depth);
            if(status(0x8D40)!=0x8CD5) throw std::runtime_error("capture framebuffer incomplete");
        }
        bind_framebuffer(0x8D40,framebuffer);
        return target;
    }
    void destroy_render_target(RenderTarget& target) {
        if(target.color && delete_buffers) delete_buffers(1,&target.color);
        if(target.depth && delete_buffers) delete_buffers(1,&target.depth);
        if(target.fbo && delete_frames) delete_frames(1,&target.fbo);
        if(target.resolve_fbo && delete_frames) delete_frames(1,&target.resolve_fbo);
        if(target.texture) glDeleteTextures(1,&target.texture);
        target=RenderTarget{};
    }
    void set_render_target(const RenderTarget& target) {
        target_fbo=target.fbo;target_resolve_fbo=target.resolve_fbo?target.resolve_fbo:target.fbo;
        target_width=target.width;target_height=target.height;target_multisampled=target.multisampled;
    }
    void resolve_render_target() {
        if(!target_fbo || !target_multisampled || !target_resolve_fbo || target_resolve_fbo==target_fbo) return;
        bind_framebuffer(0x8CA8,target_fbo);bind_framebuffer(0x8CA9,target_resolve_fbo);
        blit(0,0,target_width,target_height,0,0,target_width,target_height,GL_COLOR_BUFFER_BIT,GL_NEAREST);
    }
    void clear_render_target() {
        target_fbo=0;target_resolve_fbo=0;target_width=target_height=0;target_multisampled=false;
        bind_framebuffer(0x8D40,framebuffer);
    }
    void generate_mipmaps(GLuint texture) {
        static const GenerateMipmap generate=[]() -> GenerateMipmap {
            const auto p=wglGetProcAddress("glGenerateMipmap");
            const auto value=reinterpret_cast<std::intptr_t>(p);
            if(p && value!=1 && value!=2 && value!=3 && value!=-1) return reinterpret_cast<GenerateMipmap>(p);
            return nullptr;
        }();
        if(!generate) return;
        glBindTexture(GL_TEXTURE_2D,texture);
        generate(GL_TEXTURE_2D);
    }
    void prepare_drawing() {
        bind_framebuffer(0x8D40,target_fbo?target_fbo:framebuffer);
    }
    void prepare_readback() {
        if(target_fbo) {
            if(target_multisampled && target_resolve_fbo && target_resolve_fbo!=target_fbo) {
                bind_framebuffer(0x8CA8,target_fbo);bind_framebuffer(0x8CA9,target_resolve_fbo);
                blit(0,0,target_width,target_height,0,0,target_width,target_height,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            }
            bind_framebuffer(0x8D40,target_resolve_fbo?target_resolve_fbo:target_fbo);
            return;
        }
        if(!resolve_framebuffer) return;
        bind_framebuffer(0x8CA8,framebuffer); // READ_FRAMEBUFFER
        bind_framebuffer(0x8CA9,resolve_framebuffer); // DRAW_FRAMEBUFFER
        blit(0,0,width_,height_,0,0,width_,height_,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        bind_framebuffer(0x8D40,resolve_framebuffer);
    }
    // Gives `target` this context's pixel format so the same context (and its
    // framebuffer objects) can draw into it. Once per window; false if refused.
    bool adopt_window(HWND target) {
        const auto target_dc=GetDC(target);
        if(!target_dc) return false;
        const int format=GetPixelFormat(dc);
        bool ok=GetPixelFormat(target_dc)==format;
        if(!ok) {
            PIXELFORMATDESCRIPTOR pfd{};
            DescribePixelFormat(dc,format,sizeof(pfd),&pfd);
            ok=SetPixelFormat(target_dc,format,&pfd)!=FALSE;
        }
        ReleaseDC(target,target_dc);
        return ok;
    }
    // Resolves (if multisampled) and blits the frame into `target`'s back
    // buffer scaled to its client area, then swaps. The context stays current
    // on the target's DC afterwards (make_current() follows it).
    bool present(HWND target) {
        RECT client{};
        if(!GetClientRect(target,&client) || client.right<=0 || client.bottom<=0) return true;
        if(target!=present_window) {
            present_dc=GetDC(target);present_window=present_dc?target:nullptr;
            if(!present_dc) return false;
        }
        const auto target_dc=present_dc;
        if(!blit) blit=procedure<Blit>("glBlitFramebuffer");
        if(wglGetCurrentContext()!=rc || wglGetCurrentDC()!=target_dc) {
            if(!wglMakeCurrent(target_dc,rc)) {present_dc=nullptr;present_window=nullptr;make_current();return false;}
        }
        static bool interval_set=false;
        if(!interval_set) {
            // Never block the field clock on the monitor's refresh.
            using SwapInterval=BOOL (APIENTRY*)(int);
            if(const auto p=wglGetProcAddress("wglSwapIntervalEXT");reinterpret_cast<std::intptr_t>(p)>3)
                reinterpret_cast<SwapInterval>(p)(0);
            interval_set=true;
        }
        GLuint source=framebuffer;
        if(resolve_framebuffer) {
            bind_framebuffer(0x8CA8,framebuffer);bind_framebuffer(0x8CA9,resolve_framebuffer);
            blit(0,0,width_,height_,0,0,width_,height_,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            source=resolve_framebuffer;
        }
        bind_framebuffer(0x8CA8,source);bind_framebuffer(0x8CA9,0);
        glDrawBuffer(GL_BACK);
        const bool same=unsigned(client.right)==width_ && unsigned(client.bottom)==height_;
        glDisable(GL_SCISSOR_TEST);
        blit(0,0,width_,height_,0,0,client.right,client.bottom,GL_COLOR_BUFFER_BIT,same?GL_NEAREST:GL_LINEAR);
        SwapBuffers(target_dc);
        bind_framebuffer(0x8D40,framebuffer);
        return true; // GL errors are checked periodically by the caller, never per frame
    }
    void bind_draw() {bind_framebuffer(0x8D40,framebuffer);}
    // A mid-frame colour read of a multisampled frame: resolve into the
    // single-sample buffer and read from it; drawing stays on the frame.
    bool multisampled() const {return resolve_framebuffer!=0;}
    void resolve_for_read() {
        if(target_fbo) {resolve_for_read(0,0,target_width,target_height);return;}
        if(!resolve_framebuffer) return;
        bind_framebuffer(0x8CA8,framebuffer);bind_framebuffer(0x8CA9,resolve_framebuffer);
        blit(0,0,width_,height_,0,0,width_,height_,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        bind_framebuffer(0x8CA8,resolve_framebuffer);bind_framebuffer(0x8CA9,framebuffer);
    }
    // Resolve only the pixels a small readback needs (SoftMask's padded object
    // rectangle): glReadPixels(x,y,w,h) from the full-size resolve target then
    // returns the same samples without paying the 8x MSAA resolve of the frame.
    void resolve_for_read(int x,int y,int w,int h) {
        if(target_fbo) {
            const unsigned limit_w=target_width,limit_h=target_height;
            if(x<0) {w+=x;x=0;}if(y<0) {h+=y;y=0;}
            if(x+w>int(limit_w)) w=int(limit_w)-x;if(y+h>int(limit_h)) h=int(limit_h)-y;
            if(w<=0 || h<=0) {end_read();return;}
            if(target_multisampled && target_resolve_fbo && target_resolve_fbo!=target_fbo) {
                bind_framebuffer(0x8CA8,target_fbo);bind_framebuffer(0x8CA9,target_resolve_fbo);
                blit(x,y,x+w,y+h,x,y,x+w,y+h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
                bind_framebuffer(0x8CA8,target_resolve_fbo);bind_framebuffer(0x8CA9,target_fbo);
            } else {
                bind_framebuffer(0x8CA8,target_fbo);bind_framebuffer(0x8CA9,target_fbo);
            }
            return;
        }
        if(!resolve_framebuffer) return;
        if(x<0) {w+=x;x=0;}if(y<0) {h+=y;y=0;}
        if(x+w>width_) w=width_-x;if(y+h>height_) h=height_-y;
        if(w<=0 || h<=0) {end_read();return;}
        bind_framebuffer(0x8CA8,framebuffer);bind_framebuffer(0x8CA9,resolve_framebuffer);
        blit(x,y,x+w,y+h,x,y,x+w,y+h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        bind_framebuffer(0x8CA8,resolve_framebuffer);bind_framebuffer(0x8CA9,framebuffer);
    }
    void end_read() {
        if(target_fbo) {bind_framebuffer(0x8D40,target_fbo);return;}
        if(resolve_framebuffer) bind_framebuffer(0x8D40,framebuffer);
    }
    ~DriverContext(){release();}
};
}
