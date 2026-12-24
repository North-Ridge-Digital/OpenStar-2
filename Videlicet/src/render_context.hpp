#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <GL/gl.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include "driver_context.hpp"
#include "videlicet/gl_extensions.hpp"

namespace videlicet::render::detail {
// Cross-frame GL texture objects for immutable sources (decoded pool images,
// font atlases), keyed by source identity plus every definition parameter.
// Owned by the Context: names die with the GL context. Performance only; a
// reused object is restored to the state its fresh upload would leave.
struct TextureReuse {
    struct Entry {GLuint name=0;bool borrowed=false;};
    std::map<std::string,Entry> entries;
    std::map<GLuint,std::string> keys; // cache-owned names
    // Mutable runtime pictures (created/dynamic images): the latest key per
    // picture, so a rewritten picture replaces its stale texture instead of
    // accumulating one per revision. Needs the owning context current.
    std::map<std::string,std::string> group_keys;
    void supersede(const std::string& group,const std::string& key) {
        auto& current=group_keys[group];
        if(!current.empty() && current!=key) {
            if(const auto found=entries.find(current);found!=entries.end() && !found->second.borrowed) {
                glDeleteTextures(1,&found->second.name);
                keys.erase(found->second.name);
                entries.erase(found);
            }
        }
        current=key;
    }
};
// Compiled command streams for immutable cached meshes, keyed by the mesh
// identity plus every state the recorded stream depends on. `keep` pins the
// mesh so its address cannot be reused while the list exists.
// Buffer-object entry points (OpenGL 1.5 / 1.4), resolved once per process.
// Only the driver backend (DriverContext requires compatibility 3.0+) uses them.
struct VertexBufferFunctions {
    using Gen=void (APIENTRY*)(GLsizei,GLuint*);
    using Bind=void (APIENTRY*)(GLenum,GLuint);
    using Data=void (APIENTRY*)(GLenum,std::ptrdiff_t,const void*,GLenum);
    using Delete=void (APIENTRY*)(GLsizei,const GLuint*);
    using Multi=void (APIENTRY*)(GLenum,const GLint*,const GLsizei*,GLsizei);
    Gen gen_buffers=nullptr;Bind bind_buffer=nullptr;Data buffer_data=nullptr;Delete delete_buffers=nullptr;Multi multi_draw_arrays=nullptr;
    bool usable() const {return gen_buffers && bind_buffer && buffer_data && delete_buffers && multi_draw_arrays;}
    static const VertexBufferFunctions& get() {
        static const VertexBufferFunctions functions=[] {
            VertexBufferFunctions f;
            const auto load=[](const char* name)->void* {
                const auto p=wglGetProcAddress(name);
                const auto value=reinterpret_cast<std::intptr_t>(p);
                return (!p || value==1 || value==2 || value==3 || value==-1)?nullptr:reinterpret_cast<void*>(p);
            };
            f.gen_buffers=reinterpret_cast<Gen>(load("glGenBuffers"));
            f.bind_buffer=reinterpret_cast<Bind>(load("glBindBuffer"));
            f.buffer_data=reinterpret_cast<Data>(load("glBufferData"));
            f.delete_buffers=reinterpret_cast<Delete>(load("glDeleteBuffers"));
            f.multi_draw_arrays=reinterpret_cast<Multi>(load("glMultiDrawArrays"));
            return f;
        }();
        return functions;
    }
};
struct DisplayListCache {
    // A compiled command stream, or (driver backend) the same primitives as one
    // vertex buffer drawn with glMultiDrawArrays: identical vertex data and
    // order, without the driver replaying every vertex through the CPU.
    struct Run {GLenum mode=0;std::vector<GLint> first;std::vector<GLsizei> count;};
    struct Entry {
        GLuint list=0;std::shared_ptr<const void> keep;
        GLuint buffer=0;bool colored=false;std::vector<Run> runs;
    };
    std::map<std::string,Entry> entries;
    // Which primitives survive the clip-box test is a pure function of the
    // (immutable) mesh boxes and the exact clip matrix: memoized by both, so a
    // static camera does not re-test every primitive every frame.
    struct Cull {std::shared_ptr<const void> keep;bool culled_any=false;std::vector<std::uint32_t> visible;};
    std::map<std::string,Cull> culls;
    // Keys drawn once already; compiling only on a repeat keeps per-frame
    // animated states (e.g. fading alpha) on the immediate path.
    std::set<std::string> seen;
};
// Compiled command streams for immutable glyph geometry (font cache entries,
// alive as long as their asset set), keyed "a<id>:<geometry>:<mode>". Only
// the untextured, unwired, uncolored stream is compiled; it is exactly the
// immediate-mode sequence, replayed. Compiled on a key's second use.
struct GlyphLists {
    std::map<std::string,GLuint> entries;
    std::set<std::string> seen;
};
// Modelview matrices the driver produced for transform(placement) from
// identity, keyed by the exact bits of every value transform() consumes. A
// hit returns the driver's own earlier result for the identical call
// sequence, replacing a per-glyph glGetFloatv round trip. Performance only.
struct PlacementMatrices {
    using Key=std::array<std::uint32_t,13>;
    std::map<Key,std::array<float,16>> entries;
    // Same idea from a known parent modelview: parent (16) + transform (13).
    using ChildKey=std::array<std::uint32_t,29>;
    std::map<ChildKey,std::array<float,16>> children;
    // Frame projection P*V, keyed by projection kind, frustum, clips and view bytes.
    std::map<std::string,std::array<float,16>> projections;
};
// Driver FBO preferred; memory-DC OpenGL remains the explicit/fallback
// software path. Neither reads pixels from a desktop window framebuffer.
struct Context {
    unsigned width,height;
    const unsigned samples;
    std::unique_ptr<DriverContext> driver;
    std::string fallback;
    TextureReuse texture_reuse;
    DisplayListCache display_lists;
    PlacementMatrices placement_matrices;
    GlyphLists glyph_lists;
    // Snapshot at context initialization, like System's capability table.
    // Capability 11 is extension-derived, not inferred from backend identity.
    bool picture_capability11=false;
    bool picture_capability14=false;
    bool picture_capability10=false;
    // 665F60 sets System +25 (capability 3) true, including before renderer
    // classification. Diagnostic GDI support is a separate backend constraint.
    bool picture_capability3=true;
    // Context constants read once instead of per frame (glGetString).
    std::string renderer_name;
    bool supports_3d_texture=false,supports_cube_map=false;
    GLint max_texture_size=0;
    void initialize_picture_capabilities() {
        const auto* extensions=reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
        picture_capability11=extensions && runtime::has_opengl_extension(extensions,"ARB_texture_non_power_of_two");
        const auto* renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
        const std::string name=renderer?renderer:"";
        renderer_name=name;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE,&max_texture_size);
        int major=0,minor=0;
        if(const auto* version=reinterpret_cast<const char*>(glGetString(GL_VERSION))) std::sscanf(version,"%d.%d",&major,&minor);
        supports_3d_texture=major>1 || (major==1 && minor>=2) ||
            (extensions && runtime::has_opengl_extension(extensions,"EXT_texture3D"));
        supports_cube_map=major>1 || (major==1 && minor>=3) ||
            (extensions && (runtime::has_opengl_extension(extensions,"ARB_texture_cube_map") ||
                            runtime::has_opengl_extension(extensions,"EXT_texture_cube_map")));
        picture_capability10=extensions && runtime::has_opengl_extension(extensions,"ARB_texture_compression") &&
            name.find("Wildcat")==std::string::npos && name.find("wcgdrv")==std::string::npos;
        // 665F60 disables automatic mipmaps for the Wildcat/wcgdrv branch.
        picture_capability14=extensions && runtime::has_opengl_extension(extensions,"SGIS_generate_mipmap") &&
            name.find("Wildcat")==std::string::npos && name.find("wcgdrv")==std::string::npos;
    }
    HDC dc=nullptr; HBITMAP bitmap=nullptr; HGDIOBJ previous=nullptr; HGLRC rc=nullptr;
    HDC saved_dc=wglGetCurrentDC();HGLRC saved_rc=wglGetCurrentContext();
    HGLRC render_rc=nullptr;
    bool is_current() const {return render_rc && wglGetCurrentContext()==render_rc;}
    // Reasserts this context as current. A caller reusing a persisted
    // Context across frames may find another context (e.g. a nested
    // dynamic-image capture pass) current in between; this does not
    // reallocate any GL objects, only rebinds the existing ones.
    void make_current() {
        if(is_current()) return;
        if(driver) driver->make_current();
        else if(!dc || !rc || !wglMakeCurrent(dc,rc)) throw std::runtime_error("failed to reactivate offscreen OpenGL context");
    }
    Context(const Context&)=delete;
    Context& operator=(const Context&)=delete;
    using BlendEquation=void (APIENTRY*)(GLenum);
    using BlendFuncSeparate=void (APIENTRY*)(GLenum,GLenum,GLenum,GLenum);
    using BlendColor=void (APIENTRY*)(GLfloat,GLfloat,GLfloat,GLfloat);
    template<class Function> Function blend_function(const char* core,const char* extension) const {
        const auto proc=wglGetProcAddress(driver?core:extension);
        const auto value=reinterpret_cast<std::intptr_t>(proc);
        if(!proc || value==1 || value==2 || value==3 || value==-1) return nullptr;
        return reinterpret_cast<Function>(proc);
    }
    // Entry points are per-context constants: resolved once, not per frame
    // (wglGetProcAddress can synchronize with a threaded driver).
    template<class Function> Function cached_blend_function(bool& resolved,Function& value,const char* core,const char* extension) const {
        if(!resolved) {value=blend_function<Function>(core,extension);resolved=true;}
        return value;
    }
    BlendFuncSeparate blend_func_separate_function() const {
        return cached_blend_function(separate_resolved_,separate_,"glBlendFuncSeparate","glBlendFuncSeparateEXT");
    }
    BlendColor blend_color_function() const {
        return cached_blend_function(color_resolved_,color_,"glBlendColor","glBlendColorEXT");
    }
    BlendEquation blend_equation_function() const {
        return cached_blend_function(equation_resolved_,equation_,"glBlendEquation","glBlendEquationEXT");
    }
    // GL_ALPHA_BITS of the pass framebuffer never changes for a context.
    mutable int alpha_bits_cache=-1;
    mutable bool separate_resolved_=false,color_resolved_=false,equation_resolved_=false;
    mutable BlendFuncSeparate separate_=nullptr;
    mutable BlendColor color_=nullptr;
    mutable BlendEquation equation_=nullptr;
    bool supports_separate_specular() const {
        // DriverContext requires compatibility OpenGL 3+, which includes
        // color control. The GDI 1.1 backend needs the explicit extension.
        if(driver) return true;
        const auto* extensions=reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
        return extensions && (" "+std::string(extensions)+" ").find(" GL_EXT_separate_specular_color ")!=std::string::npos;
    }
    bool supports_edge_clamp() const {
        if(driver) return true; // Compatibility 3+ required by DriverContext.
        const auto* extensions=reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
        const auto list=extensions?" "+std::string(extensions)+" ":std::string{};
        return list.find(" GL_EXT_texture_edge_clamp ")!=std::string::npos ||
               list.find(" GL_SGIS_texture_edge_clamp ")!=std::string::npos;
    }
    Context(unsigned w,unsigned h,unsigned samples=1):width(w),height(h),samples(samples) {
        if(!samples) throw std::invalid_argument("sample count must be positive");
        const char* setting=std::getenv("VIDELICET_RENDER_BACKEND");
        const std::string mode=setting?setting:"auto";
        if(mode!="auto" && mode!="driver" && mode!="software") throw std::invalid_argument("invalid VIDELICET_RENDER_BACKEND");
        if(mode!="software") {
            try {driver=std::make_unique<DriverContext>(w,h,samples);render_rc=wglGetCurrentContext();initialize_picture_capabilities();return;}
            catch(const std::exception& e) {if(mode=="driver") throw;fallback=e.what();}
        }
        if(samples>1) throw std::runtime_error("multisample rendering requires driver backend"+(fallback.empty()?std::string{}:": "+fallback));
        try {
            dc=CreateCompatibleDC(nullptr);
            BITMAPINFO info{};
            info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth=static_cast<LONG>(w);
            info.bmiHeader.biHeight=static_cast<LONG>(h);
            info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
            void* bits=nullptr;
            bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
            if(!dc || !bitmap) throw std::runtime_error("offscreen bitmap creation failed");
            previous=SelectObject(dc,bitmap);
            PIXELFORMATDESCRIPTOR pfd{};
            pfd.nSize=sizeof(pfd);pfd.nVersion=1;
            pfd.dwFlags=PFD_DRAW_TO_BITMAP|PFD_SUPPORT_OPENGL|PFD_SUPPORT_GDI;
            pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;pfd.cDepthBits=24;pfd.cStencilBits=8;
            const auto pf=ChoosePixelFormat(dc,&pfd);
            if(!pf || !SetPixelFormat(dc,pf,&pfd)) throw std::runtime_error("offscreen OpenGL pixel format failed");
            rc=wglCreateContext(dc);
            if(!rc || !wglMakeCurrent(dc,rc)) throw std::runtime_error("offscreen OpenGL context failed");
            render_rc=rc;
            initialize_picture_capabilities();
            GLint stencil_bits=0;glGetIntegerv(GL_STENCIL_BITS,&stencil_bits);
            if(stencil_bits<8) throw std::runtime_error("software framebuffer requires eight stencil bits");
        } catch(...) {release();throw;}
    }
    void release() {
        if(rc) {wglMakeCurrent(nullptr,nullptr);wglDeleteContext(rc);rc=nullptr;}
        if(previous) SelectObject(dc,previous);
        if(bitmap) DeleteObject(bitmap);
        if(dc) DeleteDC(dc);
        previous=nullptr;bitmap=nullptr;dc=nullptr;
        if(!driver && saved_rc) wglMakeCurrent(saved_dc,saved_rc);
    }
    ~Context(){release();}
};
}
