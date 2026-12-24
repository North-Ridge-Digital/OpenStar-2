#include "videlicet/render.hpp"
#include "videlicet/camera.hpp"
#include "videlicet/texture.hpp"
#include "render_context.hpp"
#include "render_frame.hpp"
#include <emmintrin.h>
#include <cstring>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace videlicet::render {
namespace {
Image texture_copy(Image image,unsigned format) {
    image.source_format=format;
    const unsigned channels=format==0x1908?4:3;
    if(channels==3) for(std::size_t at=3;at<image.rgba.size();at+=4) image.rgba[at]=255;
    const std::size_t pixels=std::size_t(image.width)*image.height;
    image.native_pixels.resize(pixels*channels);
    // Export pixels are top-down; the original framebuffer copy is bottom-up.
    if(channels==4) {
        const std::size_t stride=std::size_t(image.width)*4;
        for(unsigned y=0;y<image.height;++y)
            std::memcpy(image.native_pixels.data()+std::size_t(y)*stride,
                        image.rgba.data()+std::size_t(image.height-1-y)*stride,stride);
    } else if(!image.rgba.empty()) {
        const std::size_t source_stride=std::size_t(image.width)*4;
        const std::size_t target_stride=std::size_t(image.width)*3;
        for(unsigned y=0;y<image.height;++y) {
            const auto* src=image.rgba.data()+std::size_t(image.height-1-y)*source_stride;
            auto* dst=image.native_pixels.data()+std::size_t(y)*target_stride;
            for(unsigned x=0;x<image.width;++x) {
                dst[0]=src[0];dst[1]=src[1];dst[2]=src[2];
                src+=4;dst+=3;
            }
        }
    }
    return image;
}
// Read a captured dynamic scene straight into the embedded image's native
// pixel storage. glReadPixels returns bottom-up rows, the same order the old
// readback + texture_copy round trip ended in, so no row flip or temporary
// RGBA image is needed; RGB pictures are packed by the driver directly.
void read_capture_native(detail::Context& context,unsigned format,bool flatten_alpha,Image& destination) {
    const unsigned w=context.width,h=context.height;
    const bool rgba=format==0x1908;
    const unsigned channels=rgba?4:3;
    destination.width=w;destination.height=h;destination.source_format=format;
    auto& pixels=destination.native_pixels;
    pixels.resize(std::size_t(w)*h*channels);
    context.make_current();
    if(context.driver) context.driver->prepare_readback();
    glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(0,0,w,h,rgba?0x1908:0x1907,GL_UNSIGNED_BYTE,pixels.data());
    glPopClientAttrib();
    if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("dynamic capture readback failed");
    if(rgba && flatten_alpha) for(std::size_t i=3;i<pixels.size();i+=4) pixels[i]=255;
    // Keep the top-down RGBA CPU view the legacy Image carries (tests and
    // other consumers read it); the GL upload uses native_pixels directly.
    destination.rgba.resize(std::size_t(w)*h*4);
    if(rgba) {
        const std::size_t stride=std::size_t(w)*4;
        for(unsigned y=0;y<h;++y)
            std::memcpy(destination.rgba.data()+std::size_t(y)*stride,
                        pixels.data()+std::size_t(h-1-y)*stride,stride);
    } else {
        const std::size_t source_stride=std::size_t(w)*3,target_stride=std::size_t(w)*4;
        const __m128i rgb_mask=_mm_set1_epi32(0x00ffffff);
        const __m128i alpha_bits=_mm_set1_epi32(static_cast<int>(0xff000000u));
        for(unsigned y=0;y<h;++y) {
            const auto* src=pixels.data()+std::size_t(h-1-y)*source_stride;
            auto* dst=destination.rgba.data()+std::size_t(y)*target_stride;
            unsigned x=0;
            for(; x+4<w; x+=4) {
                int v0,v1,v2,v3;
                std::memcpy(&v0,src,4);std::memcpy(&v1,src+3,4);
                std::memcpy(&v2,src+6,4);std::memcpy(&v3,src+9,4);
                const auto p0=_mm_or_si128(_mm_and_si128(_mm_cvtsi32_si128(v0),rgb_mask),alpha_bits);
                const auto p1=_mm_or_si128(_mm_and_si128(_mm_cvtsi32_si128(v1),rgb_mask),alpha_bits);
                const auto p2=_mm_or_si128(_mm_and_si128(_mm_cvtsi32_si128(v2),rgb_mask),alpha_bits);
                const auto p3=_mm_or_si128(_mm_and_si128(_mm_cvtsi32_si128(v3),rgb_mask),alpha_bits);
                const auto out=_mm_unpacklo_epi64(_mm_unpacklo_epi32(p0,p1),_mm_unpacklo_epi32(p2,p3));
                _mm_storeu_si128(reinterpret_cast<__m128i*>(dst),out);
                src+=12;dst+=16;
            }
            for(; x<w; ++x) {
                const std::uint32_t packed=std::uint32_t(src[0])|(std::uint32_t(src[1])<<8)|
                                           (std::uint32_t(src[2])<<16)|0xff000000u;
                std::memcpy(dst,&packed,4);
                src+=3;dst+=4;
            }
        }
    }
}
}
FrameResources::DecodedAssets::DecodedAssets():id([] {
    static std::atomic<std::uint64_t> next{1};
    return next++;
}()) {}
RenderSession::RenderSession()=default;
RenderSession::~RenderSession()=default;
Result RenderSession::render_into(ProgramOutput& output,const runtime::Instance& instance,const std::filesystem::path& pool,
                                  double output_aspect,const FrameSelection& selection) {
    auto& context=output.context();
    context.make_current();
    FrameResources cached;cached.decoded_assets=assets_;
    return detail::frame_in_context(instance,pool,context,output_aspect,selection,cached);
}
Result RenderSession::render(const runtime::Instance& instance,const std::filesystem::path& pool,
                             unsigned width,unsigned height,double output_aspect,
                             const FrameSelection& selection,const FrameResources& resources) {
    if(!context_ || context_->width!=width || context_->height!=height || context_->samples!=selection.samples)
        context_=std::make_unique<detail::Context>(width,height,selection.samples);
    else context_->make_current();
    if(!resources.decoded_assets) {
        auto cached=resources;cached.decoded_assets=assets_;
        return detail::frame_in_context(instance,pool,*context_,output_aspect,selection,cached);
    }
    return detail::frame_in_context(instance,pool,*context_,output_aspect,selection,resources);
}
struct CameraTextureSession::GpuTarget {
    DriverContext::RenderTarget target;
    DriverContext* driver=nullptr;
    void* context=nullptr;
    unsigned format=0;
};
CameraTextureSession::~CameraTextureSession() {
    if(gpu_target_context_ && wglGetCurrentContext()==gpu_target_context_)
        for(auto& [owner,target]:gpu_targets_)
            if(target && target->driver) target->driver->destroy_render_target(target->target);
}
CameraTextureSession::CameraTextureSession(runtime::Instance& instance,VideoConfiguration video)
    : instance_(instance),video_(video) {
    if(!video.width || !video.height || video.width>4096 || video.height>4096 ||
       !std::isfinite(video.aspect) || video.aspect<=0)
        throw std::invalid_argument("invalid dynamic video configuration");
    resources_.video_aspect=video.aspect;
    resources_.decoded_assets=std::make_shared<FrameResources::DecodedAssets>();
    // Recovered fresh-load allocation policy. Initialize all registrations
    // before any pass can define/free a peer's texture. Invalid dimensions
    // remain per-resource diagnostics in render(), as before.
    for(const auto& registered:instance_.dynamic_images()) {
        const auto& picture=registered.picture();
        const auto size=dynamic_image_size(picture.width_mode,picture.height_mode,
            video_.width,video_.height,video_.interlaced,video_.render_method);
        if(size && (*size)[0]<=4096 && (*size)[1]<=4096)
            instance_.dynamic_image(registered.owner()).prepare_original_image((*size)[0],(*size)[1]);
    }
}
namespace {
// TEXTURE::draw 668B20 +DD branch. The other configuration-gated ordinary
// cleanup path is not inferred from modern host settings.
void apply_definitions(runtime::Instance& instance,const Result& pass) {
    for(auto owner:pass.defined_dynamic_images) {
        auto& image=instance.dynamic_image(owner);
        if(image.picture().force_free_image_data_after_define) image.free_pixel_data();
    }
}
}
std::vector<std::string> CameraTextureSession::capture(const std::filesystem::path& pool,detail::Context* live_context) {
    std::vector<std::string> warnings;
    bool captured_context=false;
    const auto& source=instance_.source();
    const auto apply_definitions=[&](const Result& pass) {render::apply_definitions(instance_,pass);};
    // 63CA60 performs one rotating AUTO selection over the complete list,
    // then traverses every registered resource in insertion order.
    instance_.request_next_auto_image(scheduler_);
    for(const auto& registered:instance_.dynamic_images()) {
        const auto owner=registered.owner();
        if(instance_.texture_created_picture(owner) || !instance_.texture_image(owner).empty()) continue;
        try {
            const auto& picture=registered.picture();const auto& viewer=registered.viewer();
            auto& resource=instance_.dynamic_image(owner);
            const bool clearing=resource.marked_for_clear();
            // Update modes 0..4 = AUTO, ON_CHANGE, ALWAYS, COMMAND, GRAB. RENDER_TEXTURE::getNeedUpdate
            // 63BAF0: every mode except ALWAYS needs the image visible; AUTO/COMMAND/GRAB also need a
            // pending render request; ON_CHANGE needs neither beyond visibility (begin_update below
            // adds 63CA60's scene-change-counter check for all modes but ALWAYS).
            if(viewer.scene_type!=0 || viewer.viewer!=0 || viewer.crop_mode!=0 ||
               (!clearing && viewer.update_mode>4))
                throw std::runtime_error("dynamic producer currently requires LOCAL CAMERA, no crop, and an AUTO, ON_CHANGE, ALWAYS, COMMAND or GRAB update mode");
            const bool rgba=picture.format==0x1908;
            if(picture.format!=0x1907 && !rgba) throw std::runtime_error("dynamic producer requires RGB or RGBA");
            if(!clearing && rgba && video_.capture_key_profile==FrameSelection::KeyOutput::disabled)
                throw std::runtime_error("RGBA camera capture requires an explicit key capability profile");
            const auto key_mode=source.key_mode?source.key_mode:video_.default_key_mode;
            if(!clearing && !key_mode) throw std::runtime_error("dynamic capture key mode configuration pending");
            // 62FB20 (no viewport, not picking): renderoption_preshaped_key==1 with key
            // mode 4 clears all four channels to 1 if the scene background image is
            // active and resolves, else 0. The background material is not consulted.
            bool preshaped=false;
            if(!clearing && *key_mode==4) {
                if(!video_.preshaped_key)
                    throw std::runtime_error("key mode 4 capture requires the preshaped_key configuration");
                preshaped=*video_.preshaped_key;
                if(preshaped && source.background_image_active)
                    throw std::runtime_error("active scene background image clear resolution pending");
            }
            if(!clearing && !preshaped && source.background_animated)
                throw std::runtime_error("dynamic background animation pending");
            const auto size=dynamic_image_size(picture.width_mode,picture.height_mode,
                video_.width,video_.height,video_.interlaced,video_.render_method);
            if(!size || (*size)[0]>4096 || (*size)[1]>4096)
                throw std::runtime_error("dynamic image allocation dimensions unsupported");
            if(clearing) {
                // 63CA60: AUTO selection still precedes context initialization;
                // marked clears then bypass getNeedUpdate/scene resolution.
                detail::Context context((*size)[0],(*size)[1]);
                captured_context=true;
                glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
                Image image;image.width=(*size)[0];image.height=(*size)[1];
                image.rgba.resize(std::size_t(image.width)*image.height*4);
                glFinish();glReadPixels(0,0,image.width,image.height,GL_RGBA,GL_UNSIGNED_BYTE,image.rgba.data());
                if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("dynamic image clear readback failed");
                // The clear is uniform, so readback row orientation is immaterial.
                // Retain actual framebuffer alpha (GDI may have no alpha plane).
                resources_.embedded_images.insert_or_assign(owner,texture_copy(std::move(image),picture.format));
                resources_.embedded_textures.erase(owner);
                resource.set_mark_for_clear(false);
                continue; // Do not consume an outstanding render request.
            }
            FrameSelection selection;
            selection.camera=subscene_camera_slot(viewer,source.default_camera);
            if(!viewer.draw_me) selection.excluded_subtree=owner;
            selection.run_auto_key_pass=false; // RENDER_TEXTURE::do_redraw 63C060.
            selection.key_output=video_.capture_key_profile;
            selection.clear_color=source.background;
            if(preshaped) {
                selection.clear_color=std::array<float,4>{0,0,0,0};
                if(selection.key_output==FrameSelection::KeyOutput::disabled) (*selection.clear_color)[3]=1;
            } else if(selection.key_output!=FrameSelection::KeyOutput::disabled) {
                // recompute_camera 62FB20: ordinary scene background alpha,
                // except key mode 0 with a valid non-external current camera.
                // 63C060 sets SCENE +5DC8 to the capture slot before 62FB20.
                const auto camera_slot=*selection.camera;
                if(*key_mode==0 && camera_slot<16 &&
                   (camera_slot>=source.cameras.size() || !source.cameras[camera_slot].use_external))
                    (*selection.clear_color)[3]=1;
            } else (*selection.clear_color)[3]=1; // RGB target discards key alpha.
            // 63CA60 requests AUTO before initOcs, but consumes the request and
            // records the scene counter only after context initialization.
            selection.samples=video_.samples;
            // GRAB keeps the original CPU original-image path (and its legacy
            // full image readback). Every other mode reads the resolved frame
            // straight into the embedded native pixel buffer below, or for the
            // live output context renders straight into a capture texture.
            selection.readback=viewer.update_mode==4;
            const bool gpu_eligible=live_context && live_context->driver && live_context->driver->multisampled() &&
                viewer.update_mode!=4 && video_.samples==live_context->samples &&
                (!viewer.draw_me || resources_.embedded_images.contains(owner) || resources_.embedded_textures.contains(owner));
            bool gpu_capture=false;
            GpuTarget* gpu_target=nullptr;
            detail::Context* context=nullptr;
            if(gpu_eligible) {
                if(!resource.begin_update(instance_.scene_change_counter())) continue;
                live_context->make_current();
                void* const context_handle=wglGetCurrentContext();
                if(gpu_target_context_!=context_handle) {
                    gpu_targets_.clear();
                    gpu_target_context_=context_handle;
                }
                auto& slot=gpu_targets_[owner];
                if(!slot) slot=std::make_unique<GpuTarget>();
                if(!slot->target.fbo || slot->target.width!=(*size)[0] || slot->target.height!=(*size)[1] ||
                   slot->target.multisampled!=(video_.samples>1) || slot->context!=context_handle || slot->format!=picture.format) {
                    if(slot->target.fbo && slot->driver && slot->context==context_handle)
                        slot->driver->destroy_render_target(slot->target);
                    resources_.embedded_textures.erase(owner);
                    slot->target=DriverContext::RenderTarget{};
                    slot->driver=live_context->driver.get();
                    slot->context=context_handle;
                    slot->format=picture.format;
                    slot->target=live_context->driver->create_render_target((*size)[0],(*size)[1],video_.samples,
                        rgba?0x8058:0x8051,rgba?0x1908:0x1907);
                }
                gpu_target=slot.get();
                context=live_context;
                gpu_capture=true;
                selection.readback=false;
                selection.check_errors=false;
                captured_context=true;
            } else {
                auto& cached_context=capture_contexts_[{(*size)[0],(*size)[1],video_.samples}];
                if(!cached_context) cached_context=std::make_unique<detail::Context>((*size)[0],(*size)[1],video_.samples);
                else cached_context->make_current();
                context=cached_context.get();
                captured_context=true;
                if(!resource.begin_update(instance_.scene_change_counter())) continue;
            }
            if(viewer.draw_me && !resources_.embedded_images.contains(owner) && !resources_.embedded_textures.contains(owner))
                throw std::runtime_error("dynamic self image initial contents unresolved; clear the resource first");
            // A peer this capture samples before its own first capture (e.g. CurrentConditions'
            // MapView and Reflection) holds what its texture definition uploaded. A type-2 picture
            // in any update mode but GRAB loads with no-image-data (PICTURE::LoadWithSave 5BB440),
            // so PICTURE_DATA::rebuild_data 5BD1B0 points its data at ?ZERO_MEM_64MB (00FAA780,
            // an uninitialized .data array, i.e. zero; the only writer is Video_INCA::Texture_Download
            // 71DEF0, an INCA video board the units do not have), and Texhandle::
            // _define_texture_STANDARDPC 670160 uploads that: transparent black, all channels 0.
            // A GRAB picture keeps an ordinary malloc'd buffer whose first contents viz.exe does not
            // set; it is seeded with the same value and reported.
            for(const auto& peer:instance_.dynamic_images()) {
                if(peer.owner()==owner || instance_.texture_created_picture(peer.owner()) ||
                   !instance_.texture_image(peer.owner()).empty() || resources_.embedded_images.contains(peer.owner()) ||
                   resources_.embedded_textures.contains(peer.owner())) continue;
                const auto& peer_picture=peer.picture();
                const bool zero_memory=peer_picture.type==2 && peer.viewer().update_mode!=4;
                if(video_.strict_dynamic_peers && !zero_memory)
                    throw std::runtime_error("dynamic peer initial image contents unresolved; clear peer resources first");
                const auto peer_size=dynamic_image_size(peer_picture.width_mode,peer_picture.height_mode,
                    video_.width,video_.height,video_.interlaced,video_.render_method);
                if(!peer_size || (*peer_size)[0]>4096 || (*peer_size)[1]>4096)
                    throw std::runtime_error("dynamic peer initial image contents unresolved and its allocation dimensions are unsupported");
                Image blank;blank.width=(*peer_size)[0];blank.height=(*peer_size)[1];
                blank.rgba.assign(std::size_t(blank.width)*blank.height*4,0);
                resources_.embedded_images.insert_or_assign(peer.owner(),texture_copy(std::move(blank),peer_picture.format));
                if(!zero_memory)
                    warnings.push_back("dynamic image "+std::to_string(peer.owner())+": GRAB initial contents not yet captured (malloc'd, unset in viz.exe); sampled as transparent black by dynamic image "+std::to_string(owner));
            }
            Result captured;
            if(gpu_capture) {
                auto* const driver=live_context->driver.get();
                struct GpuScope {
                    detail::Context* context;DriverContext* driver;
                    unsigned width,height;GLuint texture;bool mipmaps;bool resolved=false;
                    ~GpuScope() {
                        if(resolved) {
                            driver->resolve_render_target();
                            if(mipmaps) driver->generate_mipmaps(texture);
                        }
                        driver->clear_render_target();
                        context->width=width;context->height=height;
                    }
                } scope{live_context,driver,live_context->width,live_context->height,gpu_target->target.texture,
                        instance_.texture_quality(owner)==3 || instance_.texture_quality(owner)==4};
                live_context->width=(*size)[0];live_context->height=(*size)[1];
                driver->set_render_target(gpu_target->target);
                captured=detail::frame_in_context(instance_,pool,*live_context,video_.aspect,selection,resources_);
                scope.resolved=true;
            } else {
                captured=detail::frame_in_context(instance_,pool,*context,video_.aspect,selection,resources_);
            }
            apply_definitions(captured);
            for(auto& warning:captured.warnings)
                warnings.push_back("dynamic image "+std::to_string(owner)+": "+warning);
            if(gpu_capture) {
                resources_.embedded_textures[owner]=EmbeddedTexture{gpu_target->target.texture,(*size)[0],(*size)[1],picture.format};
                resources_.embedded_images.erase(owner);
            } else if(viewer.update_mode==4) {
                resources_.embedded_textures.erase(owner);
                if(resource.original_image().has_data()) {
                // 63CA60: CPU readback and GPU copy are mutually exclusive.
                // Keep packed, bottom-up original pixels separate from the
                // sampled texture snapshot, including its previous key alpha.
                if(resource.original_image().storage()!=runtime::PictureData::Storage::owned)
                    throw std::runtime_error("GRAB shared original storage readback unresolved");
                if(resource.original_image().width()!=(*size)[0] || resource.original_image().height()!=(*size)[1] ||
                   resource.original_image().format()!=picture.format)
                    throw std::runtime_error("GRAB original storage differs from capture allocation");
                std::vector<std::uint8_t> pixels(resource.original_image().recorded_size());
                glPixelStorei(GL_PACK_ALIGNMENT,1);
                glReadPixels(0,0,(*size)[0],(*size)[1],picture.format,GL_UNSIGNED_BYTE,pixels.data());
                if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("dynamic original image readback failed");
                resource.write_original_pixels(pixels);
                } else {
                    const auto copy_start=std::chrono::steady_clock::now();
                    resources_.embedded_images.insert_or_assign(owner,texture_copy(std::move(captured.image),picture.format));
                    if(std::getenv("VIDELICET_PERF_DEBUG"))
                        std::cerr<<"[perf]   capture texture_copy="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-copy_start).count()<<"ms\n";
                }
            } else {
                const auto copy_start=std::chrono::steady_clock::now();
                const bool flatten_alpha=selection.key_output==FrameSelection::KeyOutput::disabled && !selection.keep_alpha;
                resources_.embedded_textures.erase(owner);
                read_capture_native(*context,picture.format,flatten_alpha,resources_.embedded_images[owner]);
                if(std::getenv("VIDELICET_PERF_DEBUG"))
                    std::cerr<<"[perf]   capture readback="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-copy_start).count()<<"ms\n";
            }
            // Captured-scene projection can make a later pending resource
            // visible in this same traversal, before the final reset.
            for(auto visible_owner:captured.visible_dynamic_images)
                instance_.dynamic_image(visible_owner).set_visible(true);
        } catch(const std::exception& error) {
            warnings.push_back("dynamic image "+std::to_string(owner)+": "+error.what());
        }
    }
    // 63CA60 calls 63B950 after its successful-context traversal; ordinary
    // main-scene projection then establishes visibility for the next pass.
    // Includes successful-context passes without an actual AUTO refresh.
    if(captured_context) for(const auto& image:instance_.dynamic_images())
        instance_.dynamic_image(image.owner()).set_visible(false);
    return warnings;
}
Result CameraTextureSession::render_into(ProgramOutput& output,const std::filesystem::path& pool,const FrameSelection& composite) {
    const auto capture_start=std::chrono::steady_clock::now();
    auto& context=output.context();
    if(output.samples()!=video_.samples) throw std::invalid_argument("program output sample count differs from the video configuration");
    context.make_current();
    auto warnings=capture(pool,&context);
    const auto capture_end=std::chrono::steady_clock::now();
    // CPU camera captures can leave a separate readback context current.
    context.make_current();
    const auto current_end=std::chrono::steady_clock::now();
    auto selection=composite;selection.samples=video_.samples;
    auto result=detail::frame_in_context(instance_,pool,context,video_.aspect,selection,resources_);
    if(std::getenv("VIDELICET_SNAPSHOT_PERF")) {
        const auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
        std::cerr<<"[perf]   capture="<<ms(capture_start,capture_end)<<"ms make_current="<<ms(capture_end,current_end)
                 <<"ms scene="<<ms(current_end,std::chrono::steady_clock::now())<<"ms\n";
    }
    apply_definitions(instance_,result);
    for(auto owner:result.visible_dynamic_images) instance_.dynamic_image(owner).set_visible(true);
    result.warnings.insert(result.warnings.begin(),warnings.begin(),warnings.end());
    return result;
}
Result CameraTextureSession::render(const std::filesystem::path& pool,unsigned width,unsigned height) {
    const auto perf_session_start=std::chrono::steady_clock::now();
    auto warnings=capture(pool);
    // Reuse one composite-pass graphics context across calls instead of
    // creating and tearing one down every frame; render-sequence always
    // requests the same output dimensions for the whole run.
    const auto perf_before_context=std::chrono::steady_clock::now();
    if(!composite_context_ || composite_context_->width!=width || composite_context_->height!=height ||
       composite_context_->samples!=video_.samples)
        composite_context_=std::make_unique<detail::Context>(width,height,video_.samples);
    else composite_context_->make_current();
    const auto perf_after_context=std::chrono::steady_clock::now();
    FrameSelection composite;composite.samples=video_.samples;
    const auto& source=instance_.source();
    // recompute_camera 62FB20 clears the main frame with the same rule as a
    // capture: preshaped_key=1 with key mode 4 and no active background image
    // clears all four channels to 0 (confirmed against the I2SceneExport
    // ScenePreview back-buffer grabs, whose empty pixels are exactly 0,0,0,0);
    // otherwise the scene background material (constructor black). This RGB
    // diagnostic target keeps alpha 1, as its capture counterpart does.
    composite.key_output=video_.main_key_profile;
    composite.keep_alpha=video_.main_keep_alpha;
    const bool keyed=composite.key_output!=FrameSelection::KeyOutput::disabled || video_.main_keep_alpha;
    if(!source.background_image_active) {
        const auto key_mode=source.key_mode?source.key_mode:video_.default_key_mode;
        if(key_mode && *key_mode==4 && video_.preshaped_key && *video_.preshaped_key)
            composite.clear_color=std::array<float,4>{0,0,0,keyed?0.0f:1.0f};
        else if(!(key_mode && *key_mode==4 && !video_.preshaped_key)) {
            composite.clear_color=source.background;
            if(!keyed) (*composite.clear_color)[3]=1;
            else if(key_mode && *key_mode==0) {
                // recompute_camera 62FB20: ordinary scene background alpha, except key
                // mode 0 with a valid non-external current camera (as for captures).
                const auto slot=source.default_camera;
                if(slot<16 && (slot>=source.cameras.size() || !source.cameras[slot].use_external))
                    (*composite.clear_color)[3]=1;
            }
        }
    }
    auto result=detail::frame_in_context(instance_,pool,*composite_context_,video_.aspect,composite,resources_);
    if(std::getenv("VIDELICET_PERF_DEBUG"))
        std::cerr<<"[perf]   session: before_composite="<<std::chrono::duration<double,std::milli>(perf_before_context-perf_session_start).count()
                 <<"ms make_current="<<std::chrono::duration<double,std::milli>(perf_after_context-perf_before_context).count()
                 <<"ms composite="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-perf_after_context).count()<<"ms\n";
    apply_definitions(instance_,result);
    for(auto owner:result.visible_dynamic_images) instance_.dynamic_image(owner).set_visible(true);
    result.warnings.insert(result.warnings.begin(),warnings.begin(),warnings.end());
    return result;
}
ProgramOutput::ProgramOutput(unsigned width,unsigned height,unsigned samples)
    :context_(std::make_unique<detail::Context>(width,height,samples)) {}
ProgramOutput::~ProgramOutput()=default;
unsigned ProgramOutput::width() const {return context_->width;}
unsigned ProgramOutput::height() const {return context_->height;}
unsigned ProgramOutput::samples() const {return context_->samples;}
detail::Context& ProgramOutput::context() {return *context_;}
void ProgramOutput::clear(const std::array<float,4>& color,int stencil) {
    context_->make_current();
    if(context_->driver) context_->driver->prepare_drawing();
    // InitializeOpenGLStates 62F480 write masks, then the calculate_zsort clear.
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_TRUE);glStencilMask(0xff);
    glEnable(GL_SCISSOR_TEST);glScissor(0,0,context_->width,context_->height);
    glViewport(0,0,context_->width,context_->height);
    glClearColor(color[0],color[1],color[2],color[3]);glClearStencil(stencil&0xff);glClearDepth(1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
}
Image ProgramOutput::read(bool keep_alpha) {
    context_->make_current();
    glFinish();
    if(context_->driver) context_->driver->prepare_readback();
    Image image;image.width=context_->width;image.height=context_->height;
    image.rgba.resize(std::size_t(image.width)*image.height*4);
    glPixelStorei(GL_PACK_ALIGNMENT,4);
    glReadPixels(0,0,image.width,image.height,GL_RGBA,GL_UNSIGNED_BYTE,image.rgba.data());
    if(auto error=glGetError();error!=GL_NO_ERROR) throw std::runtime_error("program frame readback error "+std::to_string(error));
    for(unsigned y=0;y<image.height/2;++y) {
        auto a=image.rgba.begin()+std::size_t(y)*image.width*4;
        auto b=image.rgba.begin()+std::size_t(image.height-1-y)*image.width*4;
        std::swap_ranges(a,a+image.width*4,b);
    }
    // Same flattening as the single-scene readback unless key output is kept.
    if(!keep_alpha) for(std::size_t i=3;i<image.rgba.size();i+=4) image.rgba[i]=255;
    return image;
}
void ProgramOutput::read_gl_order(std::uint8_t* destination) {
    context_->make_current();
    if(context_->driver) context_->driver->prepare_readback();
    glPixelStorei(GL_PACK_ALIGNMENT,4);
    glReadPixels(0,0,context_->width,context_->height,GL_RGBA,GL_UNSIGNED_BYTE,destination);
    if(auto error=glGetError();error!=GL_NO_ERROR) throw std::runtime_error("program frame readback error "+std::to_string(error));
}
void ProgramOutput::read_slot_order(std::uint8_t* destination) {
    read_gl_order(destination);
    const std::size_t stride=std::size_t(context_->width)*4;
    std::vector<std::uint8_t> row(stride);
    for(unsigned y=0;y<context_->height/2;++y) {
        auto* a=destination+std::size_t(y)*stride;
        auto* b=destination+std::size_t(context_->height-1-y)*stride;
        std::memcpy(row.data(),a,stride);std::memcpy(a,b,stride);std::memcpy(b,row.data(),stride);
    }
}
std::string ProgramOutput::take_error() {
    context_->make_current();
    std::string errors;
    for(int guard=0;guard<32;++guard) {
        const GLenum error=glGetError();
        if(error==GL_NO_ERROR) break;
        errors+=(errors.empty()?"":" ")+std::to_string(error);
    }
    return errors;
}
bool ProgramOutput::present(void* window) {
    if(!context_->driver) return false;
    const auto hwnd=static_cast<HWND>(window);
    const auto key=reinterpret_cast<std::uintptr_t>(hwnd);
    if(window_format_!=key) {
        if(!context_->driver->adopt_window(hwnd)) return false;
        window_format_=key;
    }
    return context_->driver->present(hwnd);
}
void ProgramOutput::prune(const std::vector<std::uint64_t>& live) {
    // Keys of asset-derived objects start "a<id>:" (see frame_in_context).
    const auto dead=[&](const std::string& key) {
        unsigned long long id=0;
        return key.size()>1 && key[0]=='a' && std::sscanf(key.c_str()+1,"%llu",&id)==1 &&
               std::find(live.begin(),live.end(),std::uint64_t(id))==live.end();
    };
    auto& reuse=context_->texture_reuse;
    auto& glyphs=context_->glyph_lists;
    if(reuse.entries.empty() && glyphs.entries.empty()) return;
    context_->make_current();
    for(auto it=reuse.entries.begin();it!=reuse.entries.end();) {
        if(!it->second.borrowed && dead(it->first)) {
            GLuint name=it->second.name;
            glDeleteTextures(1,&name);
            reuse.keys.erase(name);
            it=reuse.entries.erase(it);
        } else ++it;
    }
    // Shared pool image/font textures outlive their scene copies; keep the
    // 32-bit front's address space bounded by retiring unused shared entries.
    constexpr std::size_t shared_texture_limit=96;
    std::size_t shared_textures=0;
    for(const auto& [key,entry]:reuse.entries) if(!key.empty() && key[0]!='a') ++shared_textures;
    for(auto it=reuse.entries.begin();it!=reuse.entries.end() && shared_textures>shared_texture_limit;) {
        if(!it->first.empty() && it->first[0]!='a' && !it->second.borrowed) {
            GLuint name=it->second.name;
            glDeleteTextures(1,&name);
            reuse.keys.erase(name);
            it=reuse.entries.erase(it);
            --shared_textures;
        } else ++it;
    }
    for(auto it=glyphs.entries.begin();it!=glyphs.entries.end();) {
        if(dead(it->first)) {glDeleteLists(it->second,1);it=glyphs.entries.erase(it);}
        else ++it;
    }
    std::erase_if(glyphs.seen,dead);
}
std::array<float,4> program_clear_color(const runtime::Instance* main_scene,std::optional<std::uint32_t> default_key_mode,
                                        std::optional<bool> preshaped_key,std::string* warning) {
    if(!main_scene) return {0,0,0,0};
    const auto& source=main_scene->source();
    const auto key=source.key_mode?source.key_mode:default_key_mode;
    if(key && *key==4 && preshaped_key && *preshaped_key) {
        // All four channels 1 if the background image is active and
        // resolves, else 0. Background images are not resolved here.
        if(source.background_image_active && warning) *warning="active scene background image frame clear pending; clearing to 0";
        return {0,0,0,0};
    }
    if(key && *key==4 && !preshaped_key && warning)
        *warning="key mode 4 frame clear needs preshaped_key; using the background color";
    auto color=source.background;
    if(key && *key==0) {
        const auto slot=source.default_camera;
        if(slot<16 && (slot>=source.cameras.size() || !source.cameras[slot].use_external)) color[3]=1;
    }
    return color;
}
}
