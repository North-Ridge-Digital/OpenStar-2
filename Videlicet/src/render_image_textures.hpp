#pragma once
#include "render_context.hpp"
#include "videlicet/texture_manager_slots.hpp"
#include "videlicet/texture_memory.hpp"
#include "videlicet/texture_binding_state.hpp"
#include <map>
#include <cstdio>

namespace videlicet::render::detail {
// Single-pass diagnostic-context adapter, not original STANDARDPC's handle/
// GL-name ABI or cross-frame storage. Owns ordinary images and font atlases.
class ImageTextures {
public:
    // Recreates a reused object's post-upload state: texture parameters the
    // original upload sets plus any pixel-store side effects. Called bound.
    using ReuseState=std::function<void()>;
    explicit ImageTextures(TextureReuse* reuse=nullptr):context_(wglGetCurrentContext()),reuse_(reuse) {
        if(!context_) throw std::runtime_error("image texture manager requires a current context");
        int major=0,minor=0;
        const auto* version=reinterpret_cast<const char*>(glGetString(GL_VERSION));
        if(version) std::sscanf(version,"%d.%d",&major,&minor);
        const auto* extensions=reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
        supports_3d_=major>1 || (major==1 && minor>=2) ||
            (extensions && runtime::has_opengl_extension(extensions,"EXT_texture3D"));
        supports_cube_=major>1 || (major==1 && minor>=3) ||
            (extensions && (runtime::has_opengl_extension(extensions,"ARB_texture_cube_map") ||
                            runtime::has_opengl_extension(extensions,"EXT_texture_cube_map")));
    }
    // Same, with the capabilities the context read once at creation.
    ImageTextures(const Context& context,TextureReuse* reuse):context_(wglGetCurrentContext()),reuse_(reuse),
        supports_3d_(context.supports_3d_texture),supports_cube_(context.supports_cube_map) {
        if(!context_) throw std::runtime_error("image texture manager requires a current context");
    }
    ImageTextures(const ImageTextures&)=delete;
    ImageTextures& operator=(const ImageTextures&)=delete;
    GLuint create(const runtime::TextureMemory& memory,const std::function<void(GLuint)>& upload,
                  const std::string* reuse_key=nullptr,const ReuseState& reuse_state={}) {
        if(wglGetCurrentContext()!=context_) throw std::runtime_error("image texture context changed");
        pictures_.push_back(std::make_unique<runtime::PictureTextureHandles>(false));
        return create(*pictures_.back(),memory,upload,reuse_key,reuse_state);
    }
    // Caller-owned picture records, valid only in this manager's namespace.
    // The caller retains the picture; teardown only visits manager slots.
    // With a reuse key, an unmodified object from an earlier frame in this
    // context replaces glGenTextures+upload; all bookkeeping is unchanged.
    GLuint create(runtime::PictureTextureHandles& picture,const runtime::TextureMemory& memory,
                  const std::function<void(GLuint)>& upload,
                  const std::string* reuse_key=nullptr,const ReuseState& reuse_state={}) {
        if(wglGetCurrentContext()!=context_) throw std::runtime_error("image texture context changed");
        GLuint name=0;
        TextureReuse::Entry* reused=nullptr;
        if(reuse_ && reuse_key && reuse_state) {
            const auto found=reuse_->entries.find(*reuse_key);
            if(found!=reuse_->entries.end() && !found->second.borrowed) reused=&found->second;
        }
        try {
            const auto handle=slots_.define(picture,0,[&](auto handle) {
                if(reused) {
                    name=reused->name;
                    reused->borrowed=true;
                    names_.emplace(handle,name);
                    glBindTexture(GL_TEXTURE_2D,name);
                    // A fresh object's defaults for every parameter the draw
                    // path may have changed since it was defined.
                    // LOD-clamp parameters are OpenGL 1.2; GL 1.1 (GDI backend) has
                    // neither them nor a way to have changed them.
                    if(supports_3d_) {
                        glTexParameterf(GL_TEXTURE_2D,0x813A,-1000.0f);
                        glTexParameterf(GL_TEXTURE_2D,0x813B,1000.0f);
                        glTexParameteri(GL_TEXTURE_2D,0x813D,1000);
                    }
                    reuse_state();
                } else {
                glGenTextures(1,&name);
                if(!name) throw std::runtime_error("image texture name allocation failed");
                names_.emplace(handle,name);
                upload(name);
                if(reuse_ && reuse_key && reuse_state && !reuse_->entries.contains(*reuse_key)) {
                    reuse_->entries.emplace(*reuse_key,TextureReuse::Entry{name,true});
                    reuse_->keys.emplace(name,*reuse_key);
                }
                }
                return runtime::texture_memory(memory,[](unsigned level,std::int32_t& value) {
                    GLint queried=value;
                    glGetTexLevelParameteriv(GL_TEXTURE_2D,level,0x86a0,&queried);
                    value=queried;
                });
            },[&](auto handle){erase(handle);});
            handles_.emplace(name,static_cast<std::int32_t>(handle));
            qualities_.emplace(name,memory.quality);
            binding_.defined();
            ++definitions_;
            return names_.at(handle);
        } catch(...) {
            // Preserve diagnostic upload-failure cleanup. Manager state stays
            // explicitly size-unknown, not a successful zero-byte allocation.
            if(name && !release_cached(name)) glDeleteTextures(1,&name);
            names_.erase(picture.get_handle(0));
            handles_.erase(name);
            qualities_.erase(name);
            // Native exception recovery, not an original successful definition:
            // upload may have changed GL binding before throwing.
            binding_.defined();
            throw;
        }
    }
    // Current production pass uses unit zero only. Sampling callback contains
    // bind-time filters; per-draw LOD/environment changes stay outside this cache.
    template<class Filters>
    bool bind(GLuint name,std::int32_t mipmap_type,Filters&& filters) {
        if(wglGetCurrentContext()!=context_) throw std::runtime_error("image texture context changed");
        if(!name) return false;
        const auto found=handles_.find(name);
        if(found==handles_.end()) throw std::invalid_argument("unmanaged texture bind");
        return binding_.bind(0,found->second,mipmap_type,[&] {
            glBindTexture(GL_TEXTURE_2D,name);
            filters();
        });
    }
    // A draw-bound external texture (a capture target) changed the actual
    // binding behind the cache's back: invalidate so the next managed bind
    // receives the current state.
    void invalidate_binding() {binding_.defined();}
    std::size_t definitions() const {return definitions_;}
    // Ordinary (no fixed-function chromakey) dispatch of SDK image_subtexload
    // 5FEFC0. Caller resolves the image and its reported texture extent first.
    // This changes GPU storage only, never PictureData or owner change flags.
    bool subtexload(GLuint name,GLsizei texture_width,GLsizei texture_height,
                    GLint level,GLint x,GLint y,GLsizei width,GLsizei height,
                    GLenum format,GLenum type,const void* data,bool capability14) {
        if(wglGetCurrentContext()!=context_) throw std::runtime_error("image texture context changed");
        if(!name || !handles_.contains(name)) return false;
        if(width>texture_width || height>texture_height) return false;
        // Contents diverge from the cached source: this manager owns it now.
        if(reuse_) if(const auto found=reuse_->keys.find(name);found!=reuse_->keys.end()) {
            reuse_->entries.erase(found->second);reuse_->keys.erase(found);
        }
        // Original gate intentionally leaves offsets, negative dimensions and
        // mip-level bounds to GL. It returns success after dispatch, not glGetError.
        // Original OCS helpers only disable targets whose enabled bit is set.
        // This adapter queries actual state; legacy GL may not expose either target.
        if(supports_3d_ && glIsEnabled(0x806f)) glDisable(0x806f);
        if(supports_cube_ && glIsEnabled(0x8513)) glDisable(0x8513);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D,name);
        // Diagnostic manager cache must not hide this direct bind on next draw.
        // This is adapter bookkeeping, not an original SDK notification.
        binding_.defined();
        if(level<0 && capability14) glTexParameteri(GL_TEXTURE_2D,0x8191,1);
        glTexSubImage2D(GL_TEXTURE_2D,level<0?0:level,x,y,width,height,format,type,data);
        if(level<0 && capability14) glTexParameteri(GL_TEXTURE_2D,0x8191,0);
        return true;
    }
    std::uint32_t definition_quality(GLuint name) const {return qualities_.at(name);}
    // Mirror the diagnostic renderer's GL_TEXTURE_BIT push/pop scopes.
    // No definitions may occur inside a scope restored this way.
    runtime::TextureBindingState binding_state() const {return binding_;}
    void restore_binding_state(const runtime::TextureBindingState& saved) {binding_=saved;}
    std::uint32_t used_bytes() const {return slots_.used_bytes();}
    std::uint32_t allocated_bytes() const {return slots_.allocated_bytes();}
    // CPU retirement does not require the owning GL context. Deletion does.
    void retire(runtime::PictureTextureHandles& picture) {slots_.retire_picture(picture);}
    void sweep() {
        if(wglGetCurrentContext()!=context_)throw std::runtime_error("image texture context changed");
        slots_.delete_pending([&](auto handle){erase(handle);});
    }
    ~ImageTextures() {
        // Never delete names in an unrelated context during stack unwinding.
        if(wglGetCurrentContext()!=context_) return;
        for(std::size_t index=0;index<slots_.slot_count();++index) {
            const auto handle=static_cast<std::uint32_t>(index+1);
            const auto& slot=slots_.entry(handle);
            if(slot.state==runtime::TextureManagerSlots::State::live && slot.bytes) slots_.remove(handle);
        }
        slots_.delete_pending([&](auto handle){erase(handle);});
    }
private:
    // Returns a cache-owned name to its context cache instead of deleting it.
    bool release_cached(GLuint name) {
        if(!reuse_) return false;
        const auto found=reuse_->keys.find(name);
        if(found==reuse_->keys.end()) return false;
        reuse_->entries.at(found->second).borrowed=false;
        return true;
    }
    void erase(std::uint32_t handle) {
        const auto found=names_.find(handle);
        if(found!=names_.end()) {
            qualities_.erase(found->second);handles_.erase(found->second);
            if(!release_cached(found->second)) glDeleteTextures(1,&found->second);
            names_.erase(found);
        }
    }
    HGLRC context_;
    TextureReuse* reuse_=nullptr;
    bool supports_3d_=false,supports_cube_=false;
    runtime::TextureManagerSlots slots_;
    std::vector<std::unique_ptr<runtime::PictureTextureHandles>> pictures_;
    std::map<std::uint32_t,GLuint> names_;
    std::map<GLuint,std::int32_t> handles_;
    std::map<GLuint,std::uint32_t> qualities_;
    runtime::TextureBindingState binding_;
    std::size_t definitions_=0;
};
}
