#define NOMINMAX
#include <windows.h>
#include <GL/gl.h>
#include "videlicet/render.hpp"
#include "videlicet/geometry.hpp"
#include "videlicet/surface.hpp"
#include "videlicet/camera.hpp"
#include "videlicet/texture.hpp"
#include "videlicet/text_effect.hpp"
#include "videlicet/unprojected.hpp"
#include <algorithm>
#include <bit>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <list>
#include <mutex>
#include <thread>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <numbers>
#include <stdexcept>
#include <memory>
#include <cstdlib>
#include <cstring>
#include "render_context.hpp"
#include "render_soft_mask.hpp"
#include "render_frame.hpp"
#include "render_image_textures.hpp"
#include "render_derived_cache.hpp"
#include "videlicet/image_pool.hpp"
#include "videlicet/image_reference.hpp"
#include "render_picture_definition.hpp"
#include "videlicet/still_texture.hpp"
#include "videlicet/texture_format.hpp"
#include "render_order.hpp"
#include "videlicet/container_reference.hpp"
#include "videlicet/autofollow.hpp"
#include "videlicet/textbg.hpp"
#include "videlicet/georeference.hpp"
#include "videlicet/geoimage.hpp"
#include "videlicet/rfx_smoke.hpp"
#include "videlicet/maxsize.hpp"
#include "videlicet/navigator.hpp"
#include "videlicet/map_lines.hpp"
#include <emmintrin.h>
#include <cctype>

namespace videlicet::render {
thread_local bool prewarm_geometry_only=false;
void set_prewarm_geometry_only(bool on) {prewarm_geometry_only=on;}
namespace {
using detail::Context;
__m128 soft_mask_alpha4(const detail::SoftMaskUniforms& u,float x0,float y) {
    const __m128 xx=_mm_add_ps(_mm_set_ps(x0+3.0f,x0+2.0f,x0+1.0f,x0),_mm_set1_ps(0.5f));
    const __m128 dx=_mm_sub_ps(xx,_mm_set1_ps(u.center_x));
    const __m128 dy=_mm_set1_ps(y+0.5f-u.center_y);
    const __m128 dir=_mm_add_ps(_mm_mul_ps(dx,_mm_set1_ps(u.direction_y)),_mm_mul_ps(dy,_mm_set1_ps(u.direction_x)));
    const __m128 zero=_mm_setzero_ps(),one=_mm_set1_ps(1.0f);
    const __m128 sign=_mm_set1_ps(-0.0f);
    const __m128 dist=_mm_andnot_ps(sign,dir);
    __m128 mask=_mm_or_ps(_mm_cmplt_ps(dist,_mm_set1_ps(u.blank)),
                          u.mirror?zero:_mm_cmpgt_ps(dir,zero));
    const float e0=u.gradient_width,e1=-0.000001f;
    const __m128 num=_mm_sub_ps(_mm_sub_ps(dist,_mm_set1_ps(u.blank)),_mm_set1_ps(e0));
    const __m128 denom=_mm_set1_ps(e1-e0);
    __m128 t=_mm_div_ps(num,denom);
    t=_mm_max_ps(zero,_mm_min_ps(one,t));
    __m128 alpha=_mm_mul_ps(_mm_mul_ps(t,t),_mm_sub_ps(_mm_set1_ps(3.0f),_mm_mul_ps(_mm_set1_ps(2.0f),t)));
    if(u.invert) alpha=_mm_sub_ps(one,alpha);
    return _mm_or_ps(_mm_and_ps(mask,one),_mm_andnot_ps(mask,alpha));
}

std::filesystem::path image_path(const std::filesystem::path& pool,const std::string& ref) {
    // IMAGE* pool elements and literal disk paths (see image_reference.hpp).
    return image_reference_path(pool,ref);
}
std::filesystem::path font_path(const std::filesystem::path& pool,const std::string& ref) {
    if(!ref.starts_with("FONT*")) throw std::runtime_error("unsupported font reference: "+ref);
    const std::filesystem::path relative=ref.substr(5);
    if(relative.is_absolute() || relative.has_root_name()) throw std::runtime_error("absolute font reference rejected");
    for(const auto& part:relative) if(part=="..") throw std::runtime_error("font traversal rejected");
    auto path=pool/"FONT"/relative;path+=".peak";return path;
}
// Pool::activate_element 611830 activates a location only via Has_Location or
// Is_in_database (the file itself); there is no alternate directory, default
// asset or case-folding fallback beyond the host filesystem's own.
bool pool_file_missing(const std::filesystem::path& path) {
    std::error_code error;
    return !std::filesystem::exists(path,error);
}
void transform(const scene::Transform& t,bool reverse_rotation_order) {
    auto p=t.position.value_or(scene::Vec3{}), c=t.center.value_or(scene::Vec3{});
    auto r=t.rotation.value_or(scene::Vec3{}), s=t.scaling.value_or(scene::Vec3{1,1,1});
    glTranslatef(p.x,p.y,p.z);
    if(reverse_rotation_order) {glRotatef(r.z,0,0,1);glRotatef(r.y,0,1,0);glRotatef(r.x,1,0,0);}
    else {glRotatef(r.x,1,0,0);glRotatef(r.y,0,1,0);glRotatef(r.z,0,0,1);}
    glScalef(s.x,s.y,s.z);glTranslatef(c.x,c.y,c.z);
}
}
AssetRefs asset_refs(const scene::Scene& source) {
    AssetRefs refs;
    std::set<std::string> images,fonts;
    for(const auto& container:source.containers) {
        if(!container.texture_refs.empty() && is_image_reference(container.texture_refs.front()) &&
           images.insert(container.texture_refs.front()).second) refs.images.push_back(container.texture_refs.front());
        if(container.text_state && container.text_state->font_reference.starts_with("FONT*") &&
           fonts.insert(container.text_state->font_reference).second) refs.fonts.push_back(container.text_state->font_reference);
    }
    // The map plugins' shapefiles: parsed once per process, so warming them here
    // takes the parse out of the scene's first frame and its label Cut.
    std::set<std::string> shapes;
    for(const auto& plugin:source.function_plugins) {
        const bool border=plugin.name=="3DBorderManager",roads=plugin.name=="3DRoadsManager",labels=plugin.name=="I2RoadLabelManager";
        if(!border && !roads && !labels) continue;
        for(const auto& parameter:plugin.parameters) {
            if(parameter.name!=(labels?"FileName":"SHPfile")) continue;
            if(const auto* text=std::get_if<std::string>(&parameter.value))
                if(!text->empty() && shapes.insert(*text+(border?"|b":"|t")).second) refs.shapes.emplace_back(*text,!border);
        }
    }
    return refs;
}
std::string asset_key(const std::filesystem::path& pool,const std::string& ref) {
    return std::filesystem::absolute(pool.empty()?std::filesystem::path("."):pool).lexically_normal().generic_string()+"/"+ref;
}
namespace {
struct GlobalImageCache {
    static constexpr std::size_t limit_bytes=256u*1024u*1024u;
    struct Entry {std::shared_ptr<const Image> image;std::size_t bytes=0;std::list<std::string>::iterator order;};
    std::mutex lock;std::condition_variable wake;
    std::map<std::string,Entry> ready;
    std::list<std::string> lru; // front oldest
    std::size_t total_bytes=0;
    std::set<std::string> submitted;
    std::deque<std::pair<std::filesystem::path,std::string>> queue;
    bool started=false,stop=false;
    static std::size_t image_bytes(const Image& image) {
        return std::size_t(image.width)*image.height*4;
    }
    void insert_locked(const std::string& key,std::shared_ptr<const Image> decoded) {
        const auto bytes=image_bytes(*decoded);
        if(auto found=ready.find(key);found!=ready.end()) {
            total_bytes-=found->second.bytes;lru.erase(found->second.order);ready.erase(found);
        }
        lru.push_back(key);const auto order=std::prev(lru.end());
        ready.emplace(key,Entry{std::move(decoded),bytes,order});
        total_bytes+=bytes;
        while(total_bytes>limit_bytes && lru.size()>1) {
            const auto victim=lru.front();lru.pop_front();
            if(auto found=ready.find(victim);found!=ready.end()) {
                total_bytes-=found->second.bytes;ready.erase(found);
            }
            submitted.erase(victim);
        }
    }
    void start() {
        if(started) return;started=true;
        for(int workers=0;workers<4;++workers)
        std::thread([this] {
            for(;;) {
                std::pair<std::filesystem::path,std::string> job;
                {std::unique_lock<std::mutex> guard(lock);wake.wait(guard,[&]{return stop||!queue.empty();});if(stop)return;job=std::move(queue.front());queue.pop_front();}
                try {
                    auto decoded=std::make_shared<const Image>(decode_image_reference(job.first,job.second));
                    std::lock_guard<std::mutex> guard(lock);insert_locked(asset_key(job.first,job.second),std::move(decoded));
                } catch(...) {
                    std::lock_guard<std::mutex> guard(lock);submitted.erase(asset_key(job.first,job.second));
                }
            }
        }).detach();
    }
};
GlobalImageCache& global_image_cache() {static GlobalImageCache cache;return cache;}
bool cached_image(const std::string& key,Image& destination) {
    auto& cache=global_image_cache();std::lock_guard<std::mutex> guard(cache.lock);
    const auto found=cache.ready.find(key);if(found==cache.ready.end()) return false;
    destination=*found->second.image;
    cache.lru.splice(cache.lru.end(),cache.lru,found->second.order);
    return true;
}
void store_cached_image(const std::string& key,const Image& image) {
    auto& cache=global_image_cache();std::lock_guard<std::mutex> guard(cache.lock);
    if(cache.ready.contains(key)) return;
    cache.insert_locked(key,std::make_shared<const Image>(image));
}
}
void enqueue_image_async(const std::filesystem::path& pool,const std::string& ref,bool front) {
    if(!is_image_reference(ref)) return;
    auto& cache=global_image_cache();std::lock_guard<std::mutex> guard(cache.lock);
    cache.start();
    const auto key=asset_key(pool,ref);
    if(cache.ready.contains(key) || !cache.submitted.insert(key).second) return;
    if(front) cache.queue.emplace_front(pool,ref);else cache.queue.emplace_back(pool,ref);
    cache.wake.notify_one();
}
void prefetch_image_async(const std::filesystem::path& pool,const std::string& ref) {
    enqueue_image_async(pool,ref,true);
}
const Image& load_pool_image(FrameResources::DecodedAssets& assets,const std::filesystem::path& pool,const std::string& ref) {
    const auto key=asset_key(pool,ref);
    auto it=assets.images.find(key);
    if(it==assets.images.end()) {
        Image decoded;
        if(!cached_image(key,decoded)) {decoded=decode_image_reference(pool,ref);store_cached_image(key,decoded);}
        it=assets.images.emplace(key,std::move(decoded)).first;
    }
    return it->second;
}
PrefetchedAssets prefetch_assets(const AssetRefs& refs,const std::filesystem::path& pool,const std::atomic<bool>* cancel) {
    PrefetchedAssets assets;
    const auto pool_key=asset_key(pool,"");
    const auto cancelled=[&] {return cancel && cancel->load();};
    for(const auto& ref:refs.images) {
        if(cancelled()) break;
        try {
            const auto path=image_path(pool,ref);
            if(pool_file_missing(path)) continue;
            assets.images.emplace(pool_key+ref,decode_image_reference(pool,ref));
            // Data-bound icon libraries (Temo weather icons, holiday banners)
            // swap a container's static image to a sibling at the first field;
            // warming the small icon directory keeps that decode off the field.
            const auto lowered=[&] {std::string text=ref;for(auto& ch:text) ch=char(std::tolower((unsigned char)ch));return text;}();
            if(lowered.find("/icons/")!=std::string::npos || lowered.find("/holidays/")!=std::string::npos) {
                const auto parent=path.parent_path();
                const auto prefix=ref.substr(0,ref.rfind('/')+1);
                std::error_code error;
                for(const auto& entry:std::filesystem::directory_iterator(parent,error)) {
                    if(cancelled() || error) break;
                    if(entry.path().extension()!=".peak") continue;
                    const auto ref_sibling=prefix+entry.path().stem().generic_string();
                    const auto key=pool_key+ref_sibling;
                    if(assets.images.contains(key)) continue;
                    enqueue_image_async(pool,ref_sibling,false);
                }
            }
        } catch(const std::exception&) {} // The on-demand path reports it as before.
    }
    for(const auto& ref:refs.fonts) {
        if(cancelled()) break;
        try {
            const auto path=font_path(pool,ref);
            if(pool_file_missing(path)) continue;
            assets.fonts.emplace(pool_key+ref,*load_font_file(path)); // a copy: the sessions own theirs
        } catch(const std::exception&) {}
    }
    for(const auto& [text,table]:refs.shapes) {
        if(cancelled()) break;
        try {
            // The same $DATA_ROOT / authoring-path resolution the overlays use.
            std::string lower=text;for(auto& ch:lower) ch=char(std::tolower((unsigned char)ch));
            std::filesystem::path path=text;
            if(lower.rfind("$data_root",0)==0) path=pool/std::filesystem::path(text.substr(10)).relative_path();
            else if(const auto at=lower.find("\\viz\\data\\");at!=std::string::npos) path=pool/std::filesystem::path(text.substr(at+10));
            if(!pool_file_missing(path)) (void)geometry::shape_data(path,table);
        } catch(const std::exception&) {}
    }
    return assets;
}
namespace {
void validate_frame_target(const runtime::Instance& instance,unsigned width,unsigned height,const FrameSelection& selection) {
    if(!width || !height || width>4096 || height>4096) throw std::invalid_argument("invalid render dimensions");
    const auto& source=instance.source();
    const auto camera_slot=selection.camera.value_or(source.default_camera);
    if(camera_slot>=16) throw std::invalid_argument("invalid render camera slot");
    if(selection.excluded_subtree && *selection.excluded_subtree>=source.containers.size())
        throw std::invalid_argument("invalid render excluded subtree");
}
}
Result frame(const runtime::Instance& instance,const std::filesystem::path& pool,unsigned width,unsigned height,double output_aspect,const FrameSelection& selection,const FrameResources& resources) {
    validate_frame_target(instance,width,height,selection);
    const auto t0=std::chrono::steady_clock::now();
    Context context(width,height,selection.samples);
    const auto t1=std::chrono::steady_clock::now();
    auto result=detail::frame_in_context(instance,pool,context,output_aspect,selection,resources);
    const auto t2=std::chrono::steady_clock::now();
    if(std::getenv("VIDELICET_PERF_DEBUG"))
        std::cerr<<"[perf] context="<<std::chrono::duration<double,std::milli>(t1-t0).count()
            <<"ms frame_in_context="<<std::chrono::duration<double,std::milli>(t2-t1).count()<<"ms capability14="<<context.picture_capability14<<" driver="<<context.driver<<"\n";
    return result;
}
Result detail::frame_in_context(const runtime::Instance& instance,const std::filesystem::path& pool,Context& context,double output_aspect,const FrameSelection& selection,const FrameResources& resources) {
    const bool perf_debug=std::getenv("VIDELICET_PERF_DEBUG")!=nullptr;
    const auto perf_t0=std::chrono::steady_clock::now();
    // Destroyed last: reports the whole call including local destruction.
    struct PerfTotal {
        bool on;std::chrono::steady_clock::time_point start;std::chrono::steady_clock::time_point* reported;
        ~PerfTotal(){
            if(!on) return;
            const auto end=std::chrono::steady_clock::now();
            std::cerr<<"[perf]   frame_total="<<std::chrono::duration<double,std::milli>(end-start).count()
                     <<"ms after_report="<<std::chrono::duration<double,std::milli>(end-*reported).count()<<"ms\n";
        }
    };
    std::chrono::steady_clock::time_point perf_reported=perf_t0;
    PerfTotal perf_total{perf_debug,perf_t0,&perf_reported};
    std::vector<std::pair<const char*,std::chrono::steady_clock::time_point>> perf_marks;
    const auto perf_mark=[&](const char* name) {if(perf_debug) perf_marks.emplace_back(name,std::chrono::steady_clock::now());};
    std::map<std::string,double> perf_geometry; // inclusive ms per geometry kind (nested calls double count)
    const auto width=context.width,height=context.height;
    validate_frame_target(instance,width,height,selection);
    if(selection.samples!=context.samples) throw std::invalid_argument("render sample count differs from context allocation");
    if(!context.is_current()) throw std::invalid_argument("render context is not current");
    if(context.driver) context.driver->prepare_drawing();
    // Frame-local callback results feed geometry, bounds, masks and drawing.
    std::map<std::size_t,std::map<std::string,float>> layout_parameters;
    std::map<std::size_t,bool> layout_visibility;
    const auto parameters_for=[&](std::size_t index)->const std::map<std::string,float>& {
        if(auto it=layout_parameters.find(index);it!=layout_parameters.end()) return it->second;
        return instance.geometry_parameters(index);
    };
    const auto visible=[&](std::size_t index) {
        if(auto it=layout_visibility.find(index);it!=layout_visibility.end()) return it->second;
        return instance.visible(index);
    };
    const auto& source=instance.source();
    const auto camera_slot=selection.camera.value_or(source.default_camera);
    const bool multisampled=selection.samples>1;
    const bool global_line_aa=selection.line_antialias && !multisampled;
    const bool separate_specular_supported=context.supports_separate_specular();
    const auto blend_equation=context.blend_equation_function();
    const bool key_output=selection.key_output!=FrameSelection::KeyOutput::disabled;
    const bool separate_key=selection.key_output==FrameSelection::KeyOutput::separate_blend ||
                            selection.key_output==FrameSelection::KeyOutput::separate_blend_and_constant_alpha;
    const bool constant_key=selection.key_output==FrameSelection::KeyOutput::separate_blend_and_constant_alpha;
    // Preshaped-key colour passes (the default on-air path) also use the
    // separate-blend entry point: the transparent pass sets alpha factors
    // ONE,ONE so destination alpha is the engine's preshaped key. Only the
    // explicit multipass replay profile models a GL without the entry point.
    const auto separate_blend=(selection.key_output==FrameSelection::KeyOutput::multipass_without_separate_blend)
        ?nullptr:context.blend_func_separate_function();
    const auto blend_color=constant_key?context.blend_color_function():nullptr;
    if((separate_key && !separate_blend) || (constant_key && !blend_color))
        throw std::runtime_error("requested key profile requires unavailable blend entry points");
    // OCS_Context 6BEA60 falls back to ordinary RGB factors, not a no-op.
    const auto blend_separate=[&](GLenum src,GLenum dst,GLenum src_alpha,GLenum dst_alpha) {
        if(separate_blend) separate_blend(src,dst,src_alpha,dst_alpha);else glBlendFunc(src,dst);
    };
    if(key_output) {
        if(context.alpha_bits_cache<0) {GLint bits=0;glGetIntegerv(GL_ALPHA_BITS,&bits);context.alpha_bits_cache=bits;}
        const GLint alpha_bits=context.alpha_bits_cache;
        if(alpha_bits<8) throw std::runtime_error("key output requires a framebuffer with destination alpha");
        if(source.use_auto_key && selection.run_auto_key_pass && source.auto_key_position_animated)
            throw std::runtime_error("animated auto-key plane not reconstructed");
        if(source.use_auto_key && selection.run_auto_key_pass) for(float value:{source.auto_key_position.x,source.auto_key_position.y,source.auto_key_position.z})
            if(!std::isfinite(value)) throw std::runtime_error("nonfinite auto-key position");
    }
    Result result;
    const bool edge_clamp_supported=context.supports_edge_clamp();
    bool approximate_clamp=false;
    const auto texture_wrap=[&](GLenum authored) -> GLenum {
        // Texturemanager::Bind_Environment 66F530: CLAMP -> CLAMP_TO_EDGE.
        if(authored!=GL_CLAMP) return authored;
        if(edge_clamp_supported) return 0x812f;
        approximate_clamp=true; // Existing GL1.1 diagnostic lane, reported below.
        return GL_CLAMP;
    };
    if(!context.fallback.empty()) result.warnings.push_back("driver backend unavailable; using software: "+context.fallback);
    result.driver=context.renderer_name;
    // FocusOnMap repositions the camera it drives after the layout callbacks run
    // (see the navigator block below), so these are rebuilt by load_camera.
    auto camera=camera_slot<source.cameras.size()?source.cameras[camera_slot]:scene::Camera{};
    if(camera.use_external) throw std::runtime_error("external camera/scene-to-video path not reconstructed");
    auto view=camera_view(camera);
    if(output_aspect==0) output_aspect=double(width)/height; // diagnostic square-pixel default
    auto frustum=camera_frustum(camera,camera_aspect(source,output_aspect),source.camera_aspect==3);
    if(selection.view_override) {  // a side view's orthographic camera (editors only)
        camera.projection=selection.view_override->perspective?0:2;camera.near_clip=selection.view_override->near_clip;camera.far_clip=selection.view_override->far_clip;
        view=selection.view_override->view;frustum=selection.view_override->frustum;
    }
    glViewport(0,0,width,height);
    const auto clear=selection.clear_color.value_or(std::array<float,4>{0.035f,0.035f,0.045f,key_output?0.0f:1.0f});
    for(auto value:clear) if(!std::isfinite(value)) throw std::invalid_argument("nonfinite pass clear color");
    // InitializeOpenGLStates 62F480 restores write masks before the clear.
    // This diagnostic target uses its ordinary full-frame scissor branch;
    // the original +91/global-counter restricted-output branch is not exposed.
    // These operations do not constitute a full OCS/context reset.
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glEnable(GL_SCISSOR_TEST);glScissor(0,0,width,height);
    glDepthMask(GL_TRUE);
    glClearColor(clear[0],clear[1],clear[2],clear[3]);
    glStencilMask(0xff);glClearStencil(selection.clear_stencil.value_or(source.mask_invert)&0xff);
    glClear((selection.preserve_color?0:GL_COLOR_BUFFER_BIT)|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    if(source.depth_buffer_enabled) glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0);
    glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);
    if(context.driver) {if(multisampled) glEnable(0x809d);else glDisable(0x809d);}
    std::array<float,16> sort_projection{};
    const auto load_camera=[&] {
        glMatrixMode(GL_PROJECTION);glLoadIdentity();
        if(camera.projection==2)
            glOrtho(frustum[0],frustum[1],frustum[2],frustum[3],camera.near_clip,camera.far_clip);
        else glFrustum(frustum[0],frustum[1],frustum[2],frustum[3],camera.near_clip,camera.far_clip);
        // Camera_base::Load_Matrix loads P*V into projection. Geometry and light
        // coordinates stay in the scene modelview convention, not eye space.
        glMultMatrixf(view.data());
        // The driver's P*V for these exact inputs; a hit skips the query.
        std::string key(1,camera.projection==2?'o':'f');
        const auto append=[&](const void* data,std::size_t size) {key.append(static_cast<const char*>(data),size);};
        append(frustum.data(),sizeof(frustum));
        append(&camera.near_clip,sizeof(camera.near_clip));append(&camera.far_clip,sizeof(camera.far_clip));
        append(view.data(),sizeof(view));
        auto& memo=context.placement_matrices.projections;
        const bool caches=resources.decoded_assets && !std::getenv("VIDELICET_DISABLE_FRAME_CACHES");
        if(auto found=caches?memo.find(key):memo.end();found!=memo.end()) sort_projection=found->second;
        else {
            glGetFloatv(GL_PROJECTION_MATRIX,sort_projection.data());
            if(caches) {
                if(memo.size()>=4096) memo.clear();
                memo.emplace(std::move(key),sort_projection);
            }
        }
    };
    load_camera();
    // Diagnostic only: VIDELICET_DISABLE_CAMSPACE_SPHERE=1 draws sphere-mapped containers under
    // P x V like everything else, i.e. without Editor::load_spheremapped_matrices 5A7A20.
    const bool camera_space_sphere=!std::getenv("VIDELICET_DISABLE_CAMSPACE_SPHERE");
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    if(selection.underlay) {selection.underlay();glMatrixMode(GL_MODELVIEW);glLoadIdentity();}
    // Light positions/directions are transformed by the modelview matrix at the
    // time of the call, so they can be re-issued under another eye space.
    const auto place_lights=[&] {
        for(std::size_t i=0;i<source.lights.size();++i) {
            const auto& light=source.lights[i];
            if(!light.active || light.has_animation || light.position_tracking || light.rotation_tracking) continue;
            const GLenum slot=GL_LIGHT0+static_cast<GLenum>(i);
            const GLfloat position[]{light.type==3?-light.direction.x:light.position.x,
                                     light.type==3?-light.direction.y:light.position.y,
                                     light.type==3?-light.direction.z:light.position.z,light.type==3?0.0f:1.0f};
            const GLfloat direction[]{light.direction.x,light.direction.y,light.direction.z};
            glLightfv(slot,GL_POSITION,position);
            if(light.type==2) glLightfv(slot,GL_SPOT_DIRECTION,direction);
        }
    };
    const std::function<void()> place_lights_fn=place_lights;
    for(std::size_t i=0;i<source.lights.size();++i) {
        const auto& light=source.lights[i];const GLenum slot=GL_LIGHT0+static_cast<GLenum>(i);
        glDisable(slot);
        if(!light.active) continue;
        if(light.has_animation || light.position_tracking || light.rotation_tracking) {
            result.warnings.push_back(light.name+": animated/tracked light not implemented");continue;
        }
        const GLfloat color[]{light.color[0],light.color[1],light.color[2],1};
        const GLfloat ambient[]{0,0,0,1};
        const GLfloat position[]{light.type==3?-light.direction.x:light.position.x,
                                 light.type==3?-light.direction.y:light.position.y,
                                 light.type==3?-light.direction.z:light.position.z,light.type==3?0.0f:1.0f};
        const GLfloat direction[]{light.direction.x,light.direction.y,light.direction.z};
        glLightfv(slot,GL_POSITION,position);glLightfv(slot,GL_AMBIENT,ambient);
        glLightfv(slot,GL_DIFFUSE,color);glLightfv(slot,GL_SPECULAR,color);
        glLightf(slot,GL_SPOT_CUTOFF,light.type==2?light.cutoff:180);
        if(light.type==2) {glLightfv(slot,GL_SPOT_DIRECTION,direction);glLightf(slot,GL_SPOT_EXPONENT,light.exponent);}
        if(light.type!=3) {
            glLightf(slot,GL_CONSTANT_ATTENUATION,light.constant_attenuation);
            glLightf(slot,GL_LINEAR_ATTENUATION,light.linear_attenuation);
            glLightf(slot,GL_QUADRATIC_ATTENUATION,light.quadratic_attenuation);
        }
        glEnable(slot);
    }
    glEnable(GL_NORMALIZE);
    std::map<std::pair<std::string,unsigned>,GLuint> textures;
    // Cross-frame GL reuse requires immutable, persistent sources: only the
    // caller-owned decoded-asset snapshot guarantees that for pool images/fonts.
    // VIDELICET_DISABLE_FRAME_CACHES recomputes everything per frame, as a
    // byte-identity reference for these performance-only caches.
    const bool frame_caches=resources.decoded_assets && !std::getenv("VIDELICET_DISABLE_FRAME_CACHES");
    // Reuse keys start with the asset set's id ("a<id>:"): a shared program
    // context holds several scenes' textures, and ProgramOutput::prune parses it.
    const std::string asset_tag=resources.decoded_assets?"a"+std::to_string(resources.decoded_assets->id)+":":std::string{};
    detail::ImageTextures image_textures(context,frame_caches?&context.texture_reuse:nullptr);
    detail::DerivedCache* derived=nullptr;
    if(frame_caches) {
        if(!resources.decoded_assets->derived) resources.decoded_assets->derived=std::make_shared<detail::DerivedCache>();
        derived=resources.decoded_assets->derived.get();
    }
    // Diagnostic pass domain, not the Session's persistent image pool. Keep
    // its manager alive until texture leases and pooled owners are released.
    runtime::ImagePool scene_image_pool(std::make_shared<runtime::ObjectRegistry>(),
        {{},[&](runtime::StillPicture& picture){image_textures.retire(picture.texture_handles());},{},{}});
    // Shared pool identity within this pass, independent of per-texture quality.
    // Cross-frame lifetime and runtime attachment events remain separate work.
    std::map<std::string,std::shared_ptr<runtime::StillPicture>> scene_pictures;
    std::vector<std::unique_ptr<runtime::StillTexture>> scene_textures(source.containers.size());
    std::vector<std::string> attachment_errors(source.containers.size());
    Result::ImageTextureAccounting font_accounting;
    std::map<std::string,Image> local_images;
    std::map<std::string,Font> local_fonts;
    auto& images=resources.decoded_assets?resources.decoded_assets->images:local_images;
    auto& fonts=resources.decoded_assets?resources.decoded_assets->fonts:local_fonts;
    const auto pool_key=std::filesystem::absolute(pool.empty()?std::filesystem::path("."):pool).lexically_normal().generic_string()+"/";
    std::map<std::pair<std::string,int>,GLuint> font_textures;
    std::map<std::string,scene::Container> pooled_materials;
    // Frame snapshots must not enter the path-keyed pool cache: equal saved
    // #names create distinct owners and callbacks can replace their pixels.
    std::map<std::size_t,Image> created_images;
    const auto primary_attached=[&](std::size_t index) {
        return instance.texture_created_picture(index) || !instance.texture_image(index).empty();
    };
    const auto external_texture=[&](std::size_t index)->const EmbeddedTexture* {
        if(primary_attached(index)) return nullptr;
        const auto found=resources.embedded_textures.find(index);
        return found==resources.embedded_textures.end()?nullptr:&found->second;
    };
    const auto image_identity=[&](std::size_t index) {
        if(const auto& owner=instance.texture_created_picture(index))
            return "runtime:"+std::to_string(reinterpret_cast<std::uintptr_t>(owner.get()));
        return instance.texture_image(index).empty()?"embedded:"+std::to_string(index):instance.texture_image(index);
    };
    const auto resolve_image=[&](const std::string& ref)->const Image& {
        const auto key=pool_key+ref;
        auto it=images.find(key);
        if(it==images.end()) {
            const auto decode_start=std::chrono::steady_clock::now();
            Image decoded;
            if(!cached_image(key,decoded)) {
                decoded=decode_image_reference(pool,ref);
                store_cached_image(key,decoded);
            }
            it=images.emplace(key,std::move(decoded)).first;
            if(perf_debug) {perf_geometry["decode:image"]+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-decode_start).count();perf_geometry["decode:image_n"]+=1;}
        }
        return it->second;
    };
    const auto resolve_texture_image=[&](std::size_t index)->const Image& {
        const auto state=instance.texture_mapping(index).value_or(source.containers[index].texture_state.value_or(scene::Container::TextureState{}));
        const auto& embedded=source.containers[index].embedded_image;
        if(!state.secondary_image.empty() && (primary_attached(index) || embedded))
            throw std::runtime_error("secondary-image merge/3D texture reconstruction pending");
        if(const auto& created=instance.texture_created_picture(index)) {
            if(auto found=created_images.find(index);found!=created_images.end()) return found->second;
            if(!created->original().contents_known())
                throw std::runtime_error("created texture image has no initialized pixels; empty-image draw path pending");
            auto snapshot=image_from_picture_data(created->original());
            snapshot.georeference=created->georeference();
            return created_images.emplace(index,std::move(snapshot)).first->second;
        }
        if(!primary_attached(index) && embedded) {
            const auto it=resources.embedded_images.find(index);
            if(it==resources.embedded_images.end()) throw std::runtime_error("embedded image has no rendered resource");
            const auto& image=it->second;
            const auto format=image.texture_format();
            const unsigned channels=format==0x1908?4:format==0x1907?3:format==0x190a?2:
                                    format==0x1906 || format==0x1909?1:0;
            const std::size_t pixel_count=std::size_t(image.width)*image.height;
            if(!image.width || !image.height || image.width>8192 || image.height>8192 || !channels ||
               (image.native_pixels.empty()?image.rgba.size()!=pixel_count*4:
                image.native_pixels.size()!=pixel_count*channels))
                throw std::runtime_error("invalid embedded image pixel layout");
            if(const auto metadata=scene::read_dynamic_image(*embedded); metadata &&
               (metadata->format!=image.source_format || format!=image.source_format))
                throw std::runtime_error("embedded dynamic image format differs from allocation");
            return image;
        }
        return resolve_image(instance.texture_image(index));
    };
    const auto has_image=[&](std::size_t index) {
        return primary_attached(index) || source.containers[index].embedded_image.has_value();
    };
    // TEXTURE::Load 66D820: an IMAGE* location the pool cannot activate falls
    // back to Imagepool::Search_for_image_file 5D1470, which only matches an
    // already-imported picture by exact name or a literal disk path, so the
    // texture keeps a null image ("Missing image in Texture on container").
    // TEXTURE::draw 668B20 then disables texturing, get_is_transparent 6697E0
    // is false, and CONTAINER::Load's GEOM_IMAGE::Make_geom 49C1B0 builds nothing.
    const auto missing_pool_image=[&](std::size_t index) {
        if(instance.texture_created_picture(index)) return false;
        const auto& ref=instance.texture_image(index);
        if(!is_image_reference(ref) || images.contains(pool_key+ref)) return false;
        try {return pool_file_missing(image_path(pool,ref));}
        catch(const std::exception&) {return false;} // Rejected references keep their own error.
    };
    // A created PICTURE whose data pointer is still null (no live producer yet).
    // _define_texture_STANDARDPC 670160 returns before glBindTexture/glTexImage
    // when data is null and no compressed data exists, yet Define_Texture 671560
    // still enables GL_TEXTURE_2D and TEXTURE::draw 668B20 binds the unspecified
    // name: an incomplete texture, so fixed-function texturing is disabled for the
    // unit and the geometry draws untextured. IMAGE::get_size reports 0x0 and
    // TEXTURE::get_is_transparent 6697E0 sees format 0 (not transparent).
    const auto absent_created=[&](std::size_t index) {
        const auto& created=instance.texture_created_picture(index);
        return created && !created->original().has_data() && !created_images.contains(index);
    };
    // CWMClient fills its owner's texture from a local Curious CMR map file
    // (getLocalCmr 10004840 via CMRDLLWrapper.dll) at load; render::
    // apply_cwm_basemaps does that. When the CMR is unavailable or not
    // decodable, OnLoad 1000EB60 / GetMapOnLoad 1000E950 only redraw, so the
    // saved empty picture stands; report it rather than leave it unexplained.
    for(const auto& plugin:source.function_plugins) {
        if(plugin.name!="CWMClient" || !plugin.container || !absent_created(*plugin.container)) continue;
        std::string cmr;bool use_cmr=false;
        for(const auto& p:plugin.parameters) {
            if(p.name=="CMR") if(const auto* s=std::get_if<std::string>(&p.value)) cmr=*s;
            if(p.name=="UseCmr") {
                if(const auto* b=std::get_if<bool>(&p.value)) use_cmr=*b;
                else if(const auto* u=std::get_if<std::uint32_t>(&p.value)) use_cmr=*u!=0;
                else if(const auto* f=std::get_if<float>(&p.value)) use_cmr=*f!=0;
            }
        }
        result.warnings.push_back(source.containers[*plugin.container].name+": CWMClient basemap "+
            (use_cmr?"CMR \""+cmr+"\" not loaded":std::string("map-server request not reconstructed"))+
            "; drawing the saved empty picture");
    }
    std::vector<std::size_t> attachment_order;
    for(std::size_t i=0;i<source.containers.size();++i)
        if(primary_attached(i)) attachment_order.push_back(i);
    std::stable_sort(attachment_order.begin(),attachment_order.end(),[&](auto a,auto b) {
        return source.containers[a].texture_load_order.value_or(a)<source.containers[b].texture_load_order.value_or(b);
    });
    // Loading attaches even inactive texture objects; visibility/render sorting
    // must not decide which texture's settings reach the shared picture last.
    for(const auto index:attachment_order) {
        if(missing_pool_image(index)) {
            result.warnings.push_back(source.containers[index].name+": Missing image in Texture: "+
                instance.texture_image(index)+(is_pool_image_reference(instance.texture_image(index))?" not in pool":" not found on disk")+"; drawing without it");
            continue;
        }
        try {
            const auto& img=resolve_texture_image(index);
            const auto ref=image_identity(index);
            auto& picture=scene_pictures[ref];
            if(!picture) {
                auto loaded=scene_image_pool.create();
                loaded->set_location(ref);
                const std::span<const std::uint8_t> source_pixels{img.texture_pixels(),
                    std::size_t(img.width)*img.height*runtime::PictureData::pixel_size(img.texture_format())};
                // Decoded pool images are immutable and outlive the frame: borrow
                // their bytes instead of copying them into every frame's picture.
                if(frame_caches && !instance.texture_created_picture(index) && !instance.texture_image(index).empty())
                    loaded->original().assign_view(img.width,img.height,img.texture_format(),source_pixels,resources.decoded_assets);
                else {
                    loaded->original().set_size(img.width,img.height);
                    loaded->original().set_format(img.texture_format());
                    loaded->original().write(source_pixels);
                }
                loaded->rebuild_texture();
                if(img.picture_load_policy) loaded->apply_load_policy(*img.picture_load_policy);
                const auto& owner=instance.texture_created_picture(index);
                loaded->set_is_db(owner?owner->is_db():true);
                picture=std::move(loaded);
            }
            const auto settings=instance.texture_mapping(index).value_or(source.containers[index].texture_state.value_or(scene::Container::TextureState{}));
            auto attachment=std::make_unique<runtime::StillTexture>();
            attachment->set_quality(instance.texture_quality(index));
            attachment->set_color_quality(settings.color_quality);
            attachment->set_optimize(settings.optimize,context.picture_capability11);
            attachment->set_compression(settings.compression);
            attachment->set_image(picture,context.picture_capability11,[]{},[]{});
            // Runtime already resolves quality events (including private local
            // values) independently of serialized attachment order. Restore its
            // authoritative picture value after reconstructing this attachment.
            picture->set_quality(instance.texture_picture_quality(index));
            attachment->enable_affect_image_quality(instance.texture_affects_image_quality(index));
            scene_textures[index]=std::move(attachment);
        } catch(const std::exception& error) {
            // Preserve per-draw diagnostic failure handling, not a whole-frame
            // exception for missing or unsupported inactive resources.
            attachment_errors[index]=error.what();
        }
    }
    const auto perf_t1=std::chrono::steady_clock::now();
    // Deferred to the end-of-frame report: a mid-frame write to a redirected
    // stream would be charged to the next measured phase.
    const std::string perf_attach=perf_debug?"[perf]   texture_attach="+std::to_string(std::chrono::duration<double,std::milli>(perf_t1-perf_t0).count())+
        "ms ("+std::to_string(attachment_order.size())+" textures)\n":std::string{};
    const auto resolve_font=[&](const std::string& ref)->const Font& {
        const auto path=font_path(pool,ref);
        const auto key=pool_key+ref;
        auto it=fonts.find(key);
        if(it==fonts.end()) {
            const auto decode_start=std::chrono::steady_clock::now();
            it=fonts.emplace(key,*load_font_file(path)).first;
            if(perf_debug) {perf_geometry["decode:font"]+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-decode_start).count();perf_geometry["decode:font_n"]+=1;}
        }
        return it->second;
    };
    // GEOM_TEXT::Load 4A17C0 keeps a null font when root_get_object_for_location
    // finds no FONT* pool element; rebuild_object 49EC50 then builds nothing and
    // get_use_soft_shadow 576E40 reports false. There is no default font.
    const auto missing_font=[&](const std::string& ref) {
        if(!ref.starts_with("FONT*") || fonts.contains(pool_key+ref)) return false;
        try {return pool_file_missing(font_path(pool,ref));}
        catch(const std::exception&) {return false;} // Rejected references keep their own error.
    };
    // An empty reference (tag 0x218 read as "" or never present) resolves through
    // root_get_object_for_location to nothing as well: the same null font.
    const auto null_font=[&](const std::string& ref) {return ref.empty() || missing_font(ref);};
    std::set<std::size_t> reported_missing_fonts;
    const auto resolve_material=[&](const std::string& ref)->const scene::Container* {
        if(auto it=pooled_materials.find(ref);it!=pooled_materials.end()) return &it->second;
        if(!ref.starts_with("MATERIAL*")) throw std::runtime_error("unsupported material reference: "+ref);
        const std::filesystem::path relative=ref.substr(9);
        if(relative.empty() || relative.is_absolute() || relative.has_root_name())
            throw std::runtime_error("invalid material reference: "+ref);
        for(const auto& part:relative) if(part=="..") throw std::runtime_error("material traversal rejected");
        auto path=pool/"MATERIAL"/relative;path+=".peak";
        const auto file=peak::load(path);
        const auto parsed=scene::read_material(file,peak::parse_tags(file.payload));
        if(parsed.animated) throw std::runtime_error("shared material animation pending: "+ref);
        scene::Container resolved;resolved.color=parsed.color;resolved.material_state=parsed.coefficients;
        resolved.material_lit=parsed.lit;resolved.material_enabled=true;
        return &pooled_materials.emplace(ref,std::move(resolved)).first->second;
    };
    std::map<std::size_t,std::vector<scene::Container::TextState::CharacterProperties>> effect_properties;
    const auto resolved_properties=[&](std::size_t index)->const auto& {
        if(auto found=effect_properties.find(index);found!=effect_properties.end()) return found->second;
        const Font* order_font=nullptr;
        for(std::size_t id=0;id<source.function_plugins.size();++id) {
            const auto& plugin=source.function_plugins[id];
            // TFxArrange always reads the layout records and the font's character widths; the other TextFx plugins only in sorted order
            if(plugin.container==index && ((plugin.name=="TFxArrange" && plugin.stored_flag) ||
               ((plugin.name=="TFxAlpha" || plugin.name=="TFxScale" || plugin.name=="TFxRotate") &&
                instance.function_integer(id,"iTextOrder").value_or(0)>0))) {
                const auto& ref=source.containers[index].text_state->font_reference;
                if(!null_font(ref)) order_font=&resolve_font(ref);
                break;
            }
        }
        return effect_properties.emplace(index,text_effect_properties(instance,index,order_font)).first->second;
    };
    // Driver modelview for transform(placement,false) from identity.
    const auto placement_matrix=[&](const scene::Transform& placement) {
        const auto p=placement.position.value_or(scene::Vec3{}),c=placement.center.value_or(scene::Vec3{});
        const auto r=placement.rotation.value_or(scene::Vec3{}),s=placement.scaling.value_or(scene::Vec3{1,1,1});
        detail::PlacementMatrices::Key key{};
        const float values[12]{p.x,p.y,p.z,r.x,r.y,r.z,s.x,s.y,s.z,c.x,c.y,c.z};
        for(int i=0;i<12;++i) std::memcpy(&key[i],&values[i],4);
        key[12]=0; // rotation order: character placements always use X,Y,Z
        if(frame_caches) if(auto found=context.placement_matrices.entries.find(key);found!=context.placement_matrices.entries.end())
            return found->second;
        std::array<float,16> matrix{};
        glPushMatrix();glLoadIdentity();transform(placement,false);
        glGetFloatv(GL_MODELVIEW_MATRIX,matrix.data());glPopMatrix();
        if(frame_caches) {
            if(context.placement_matrices.entries.size()>=65536) context.placement_matrices.entries.clear();
            context.placement_matrices.entries.emplace(key,matrix);
        }
        return matrix;
    };
    // Driver modelview for transform(pose) applied to `parent`. The driver keeps
    // the matrix as floats after every operation, so a chain from identity is
    // exactly this step repeated; a hit returns the driver's own earlier result.
    const auto step_matrix=[&](const std::array<float,16>& parent,const scene::Transform& pose,bool reverse) {
        detail::PlacementMatrices::ChildKey key{};
        std::memcpy(key.data(),parent.data(),64);
        const auto p=pose.position.value_or(scene::Vec3{}),cc=pose.center.value_or(scene::Vec3{});
        const auto r=pose.rotation.value_or(scene::Vec3{}),s=pose.scaling.value_or(scene::Vec3{1,1,1});
        const float values[12]{p.x,p.y,p.z,r.x,r.y,r.z,s.x,s.y,s.z,cc.x,cc.y,cc.z};
        std::memcpy(key.data()+16,values,48);
        key[28]=reverse?1:0;
        auto& memo=context.placement_matrices.children;
        if(frame_caches) if(auto found=memo.find(key);found!=memo.end()) return found->second;
        std::array<float,16> matrix{};
        glPushMatrix();glLoadMatrixf(parent.data());transform(pose,reverse);
        glGetFloatv(GL_MODELVIEW_MATRIX,matrix.data());glPopMatrix();
        if(frame_caches) {
            if(memo.size()>=65536) memo.clear();
            memo.emplace(key,matrix);
        }
        return matrix;
    };
    static constexpr std::array<float,16> identity_matrix{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    struct TextDraw {const CachedFontSubgeometry* geometry;scene::Transform transformation;const scene::Container::TextState::CharacterProperties* property;const CachedFontSubgeometry* outline=nullptr;const Font* font=nullptr;};
    struct PreparedText {
        std::vector<TextDraw> draws,shadows;
        const Font::Atlas* atlas=nullptr;
        const Font::Atlas* shadow_atlas=nullptr;
        std::optional<TextureSampling> face_sampling,shadow_sampling;
        std::optional<std::pair<detail::Point3,detail::Point3>> bounds;
    };
    // The layout options of a GEOM_TEXT and its detail level (GEOMETRY::detail of AUTO, resolved like any geometry over the font's extent):
    // shared by the drawing and by STATISTICS GET.
    const auto text_options=[&](const scene::Container::TextState& state) {
        if(!state.orientation) throw std::runtime_error("text alignment configuration unresolved");
        PlainTextOptions options;
        options.horizontal=*state.orientation;options.vertical=state.vertical_orientation;
        options.kerning=state.kerning;options.line_spacing=state.line_spacing;options.word_spacing=state.word_spacing;
        options.fixed_kerning=state.fixed_kerning;
        options.box_active=state.box_active;options.box_width=state.box_width;options.box_height=state.box_height;
        options.wrap_any_character=state.wrap_any_character;
        for(const auto& property:state.character_properties) options.character_kerning.push_back(property.kerning);
        if(auto a=state.stored_fields.find(0x5a);a!=state.stored_fields.end()) {
            if(a->second.size()!=1) throw std::runtime_error("invalid text alignment character");
            options.alignment_character=a->second[0];
        }
        return options;
    };
    const auto text_detail=[&](const scene::Container& c,const Font& font,const std::array<float,16>& combined) {
        return geometry::resolve_detail(c.geometry_detail_setting,c.geometry_lod_scale,
            std::max(font.bounds[2]-font.bounds[0],font.bounds[3]-font.bounds[1]),combined,width,0);
    };
    // STATISTICS GET of a text (CONTAINER::get_statistics_local 0058A0E0, GEOMETRY type 2: the GEOM_TEXT tree; docs/ARTIST_GL.md section 6):
    // the containers, vertices and primitives below the text container, as GEOM_TEXT_REBUILD::rebuild 4AE870 builds the tree from the
    // loaded text (one rebuild: the containers a longer earlier text left inactive in the tree are not known here).
    const auto text_statistics=[&](const scene::Container& c,const std::array<float,16>& combined)->std::array<int,3> {
        const auto& state=*c.text_state;
        // GEOM_TEXT::rebuild_object 49EC50 builds nothing without a font: the text has no tree, only its own container counts
        if(null_font(state.font_reference)) return {0,0,0};
        const auto active=[&](unsigned tag) {
            const auto it=state.stored_fields.find(tag);
            return it!=state.stored_fields.end() && !it->second.empty() && it->second[0]!=0;
        };
        if(active(0x43)) throw std::runtime_error("text statistics: the clock text (GEOM_TEXT_REBUILD::rebuild_clock 4AE2C0) is not reconstructed");
        if(active(0x6c)) throw std::runtime_error("text statistics: text direction (make_vertical_orientation) is not reconstructed");
        if(c.extrusion_active && c.has_extrusion)
            throw std::runtime_error("text statistics: extruded characters (CFontExtrusionData::Get_Geometry) are not reconstructed");
        const auto& font=resolve_font(state.font_reference);
        const auto text=effective_text(instance,std::size_t(&c-source.containers.data()));
        const auto options=text_options(state);
        const auto placed=layout_plain_text(font,text,options);
        // A wrapped or cut text box: rebuild 4AE870's word wrap rewinds front_work to the space's container and the same pass lays the
        // rest of the word from there; cutting at the box height stops with the index sentinel before taking a container. After an inline
        // word wrap the second pass starts from front_node->down and reuses/extends that same chain, so the tree has one container per
        // placed character (or the single init_rebuild_vars container for an empty text), never an extra first-pass container.
        const unsigned detail=text_detail(c,font,combined);
        // get_statistics_local: GEOM_TEXT +1D0 (font_style) -1 counts the characters at the detail level, a texture style at level 6;
        // the shadow characters at level 6 with a soft shadow (get_use_soft_shadow 576E40), else at the detail level
        const unsigned front_lod=state.font_style==-1?detail:6;
        std::optional<unsigned> shadow_lod;
        if(state.drop_shadow) shadow_lod=state.use_soft_shadow?6u:detail;
        return text_tree_statistics(font,placed,front_lod,shadow_lod);
    };
    const auto prepare_text=[&](const scene::Container& c,const scene::Container* material,
                               const scene::Container* texture,const std::array<float,16>& combined) {
        PreparedText prepared;
        auto& text_draws=prepared.draws;auto& shadow_draws=prepared.shadows;
        auto& atlas=prepared.atlas;auto& shadow_atlas=prepared.shadow_atlas;
        auto& face_sampling=prepared.face_sampling;auto& shadow_sampling=prepared.shadow_sampling;
        const auto& state=*c.text_state;
        if(missing_font(state.font_reference)) {
            // Null GEOM_TEXT::font: no glyphs, so the same empty-text bounds rule
            // as a text with no characters.
            if(reported_missing_fonts.insert(std::size_t(&c-source.containers.data())).second)
                result.warnings.push_back(c.name+": missing font "+state.font_reference+" not in pool; text not drawn");
            if(state.bounds_method==1 && !(c.extrusion_active && c.has_extrusion))
                prepared.bounds=std::make_pair(detail::Point3{},detail::Point3{});
            return prepared;
        }
        const auto& properties=resolved_properties(std::size_t(&c-source.containers.data()));
        const auto* text_expert=instance.resolved_expert(std::size_t(&c-source.containers.data()));
        const bool outline_only=text_expert && text_expert->outline;
        const bool text_smooth=(state.text_quality==1 && state.font_style==-1) ||
            (global_line_aa && (!text_expert || text_expert->line_antialias || outline_only));
        const auto active=[&](unsigned tag) {
            const auto it=state.stored_fields.find(tag);
            return it!=state.stored_fields.end() && !it->second.empty() && it->second[0]!=0;
        };
        if(state.font_style < -1 || state.font_style>4) throw std::runtime_error("invalid text atlas style");
        const bool styled=std::any_of(state.character_properties.begin(),state.character_properties.end(),[](const auto& p){return p.has_animation;}) ||
            (state.has_character_properties && state.character_properties.empty());
        if(styled) throw std::runtime_error("active per-character styling pending");
        if(state.drop_shadow) {
            if(!state.shadow_color) throw std::runtime_error("text shadow material unresolved");
            for(float value:*state.shadow_color) if(!std::isfinite(value))
                throw std::runtime_error("nonfinite text shadow material");
        }
        if(active(0x43)) throw std::runtime_error("text clock pending");
        if(active(0x6c)) throw std::runtime_error("text direction pending");
        if(!state.orientation) throw std::runtime_error("text alignment configuration unresolved");
        const auto& ref=state.font_reference;
        if(ref.empty()) {
            // Null GEOM_TEXT::font (see missing_font above), reached after the feature checks.
            if(reported_missing_fonts.insert(std::size_t(&c-source.containers.data())).second)
                result.warnings.push_back(c.name+": missing font (no font set); text not drawn");
            if(state.bounds_method==1 && !(c.extrusion_active && c.has_extrusion))
                prepared.bounds=std::make_pair(detail::Point3{},detail::Point3{});
            return prepared;
        }
        const auto& font=resolve_font(ref);
        if(state.drop_shadow && state.use_soft_shadow && font.has_texture(state.soft_shadow_level))
            shadow_atlas=&font.atlases[state.soft_shadow_level];
        if(state.font_style>=0 && font.has_texture(state.font_style)) {
            atlas=&font.atlases[state.font_style];
            if(state.font_style==0) {
                if(font_texture_load_bias(state.sharpen)!=0 && !context.driver)
                    throw std::runtime_error("font atlas sharpening requires texture LOD backend");
            }
        }
        // Fonts::Load forces all atlas pictures/textures to quality 3.
        // Calculate before drawing either pass; cache identity excludes
        // sharpening because it is rebound per pass, not baked into pixels.
        if(atlas && context.driver)
            face_sampling=texture_sampling(atlas->width,atlas->height,3,0,context.picture_capability3,0,0,
                state.font_style==0?font_texture_load_bias(state.sharpen):0);
        if(shadow_atlas && context.driver)
            shadow_sampling=texture_sampling(shadow_atlas->width,shadow_atlas->height,3,0,context.picture_capability3,0,0);
        const auto options=text_options(state);
        const auto lod=text_detail(c,font,combined);
        detail::TreeBounds tree_bounds;
        const auto add_bounds=[&](const CachedFontGeometry& geometry,const scene::Transform& placement) {
            if(geometry.subgeometry.empty() && !geometry.bounds_override[0] && !geometry.bounds_override[1] && !geometry.bounds_override[2]) return;
            const auto scale=placement.scaling.value_or(scene::Vec3{1,1,1});
            if(scale.x==0 || scale.y==0 || scale.z==0) return;
            const auto [low,high]=font_geometry_bounds(geometry,lod);
            tree_bounds.add(low,high,placement_matrix(placement));
        };
        for(const auto& character:layout_plain_text(font,effective_text(instance,std::size_t(&c-source.containers.data())),options)) {
            const auto& cache=font.characters.at(character.code).geometry;
            const auto found=cache.subgeometry.find({2,6});
            const auto* sub=atlas?(found==cache.subgeometry.end()?nullptr:&found->second):select_font_subgeometry(cache,2,lod);
            const auto* property=character.index<properties.size()?&properties[character.index]:nullptr;
            if(property) {
                if(property->use_alpha && !std::isfinite(property->alpha)) throw std::runtime_error("nonfinite character alpha");
                if(property->use_color) {
                    if(!std::isfinite(property->color.x) || !std::isfinite(property->color.y) || !std::isfinite(property->color.z))
                        throw std::runtime_error("nonfinite character color");
                }
            }
            const auto front=character_transform(character,font,property);
            // Glyph tree detail is independent of atlas drawing's LOD 6.
            if(state.bounds_method==1) {
                add_bounds(cache,front);
                if(state.drop_shadow) add_bounds(cache,text_shadow_transform(front,state));
            }
            const auto prepare=[&](const CachedFontSubgeometry* geometry,bool textured_glyph,
                                   const scene::Transform& placement,std::vector<TextDraw>& target) {
                if(!geometry) return; // original null character geometry draws nothing
                if(textured_glyph) {if(!font_atlas_quad(*geometry)) return;}
                for(const auto& batch:geometry->batches) if(batch.primitive>9) throw std::runtime_error("invalid glyph primitive");
                const auto* outline=!textured_glyph && (outline_only || text_smooth)?
                    select_font_subgeometry(cache,1,lod):nullptr;
                if(outline) {
                    for(const auto& batch:outline->batches) if(batch.primitive>9) throw std::runtime_error("invalid glyph outline primitive");
                }
                target.push_back({geometry,placement,property,outline,&font});
            };
            prepare(sub,atlas!=nullptr,front,text_draws);
            if(state.drop_shadow)
                prepare(shadow_atlas?(found==cache.subgeometry.end()?nullptr:&found->second):select_font_subgeometry(cache,2,lod),shadow_atlas!=nullptr,
                        text_shadow_transform(front,state),shadow_draws);
        }
        if(state.bounds_method==1 && !(c.extrusion_active && c.has_extrusion))
            prepared.bounds=tree_bounds.any?std::make_pair(tree_bounds.low,tree_bounds.high):
                std::make_pair(detail::Point3{},detail::Point3{});
        return prepared;
    };
    struct PreparedGeometry {
        geometry::PolygonMesh mesh;
        // Immutable cross-frame mesh shared from the derived cache instead of
        // copied into `mesh`; read both through polygon().
        std::shared_ptr<const geometry::PolygonMesh> shared_mesh;
        std::shared_ptr<const std::vector<std::array<float,6>>> shared_boxes; // per shared_mesh primitive
        const geometry::PolygonMesh& polygon() const {return shared_mesh?*shared_mesh:mesh;}
        std::optional<std::vector<geometry::ShadedPolygonPrimitive>> extrusion;
        std::optional<geometry::Mesh> noggi;
        std::optional<geometry::GeoImageMesh> georeferenced;
        float picture_height=100;
        detail::Point3 low{},high{};
        bool empty=false; // Unbound GEOM_IMAGE: no EV_GEOM, submits nothing.
    };
    const georef::ImageLookup georef_image=[&](std::size_t index)->std::optional<georef::ImageReference> {
        const auto& c=source.containers.at(index);
        const Image* image=nullptr;
        if(absent_created(index)) return georef::ImageReference{nullptr,0,0};
        if(const auto* gpu=external_texture(index))
            return georef::ImageReference{nullptr,int(gpu->width),int(gpu->height)};
        if(has_image(index)) image=&resolve_texture_image(index);
        else {
            const auto state=instance.texture_mapping(index).value_or(c.texture_state.value_or(scene::Container::TextureState{}));
            if(!state.secondary_image.empty()) image=&resolve_image(state.secondary_image);
        }
        if(!image) return std::nullopt;
        return georef::ImageReference{image->georeference?&*image->georeference:nullptr,int(image->width),int(image->height)};
    };
    struct ProjectionState {std::optional<georef::GeoTiffProjection> projection;std::optional<georef::Unprojected> unprojected;bool wrap=false;};
    std::map<const scene::Georeference*,std::shared_ptr<ProjectionState>> georef_projections;
    const auto projection_for=[&](const georef::Resolved& resolved) {
        auto& cached=georef_projections[resolved.record];
        if(!cached) {
            auto state=std::make_shared<ProjectionState>();
            if(resolved.record->type==3) state->projection.emplace(georef::decode_geotiff(*resolved.record));
            else if(resolved.record->type==7) state->unprojected=georef::decode_unprojected(*resolved.record);
            else if(resolved.record->type!=0) throw std::runtime_error("georeference type not reconstructed: "+std::to_string(resolved.record->type));
            cached=std::move(state);
        }
        geometry::GeoImageProjection p;const auto state=cached;
        if(state->projection) p.rectangular=state->projection->data().model==0 || state->projection->data().model==2;
        if(state->unprojected) p.rectangular=true;
        const auto width=resolved.image_width,height=resolved.image_height;
        p.forward=[state,width,height](georef::GeographicPoint ll,georef::NormalizedPoint& xy,bool wrap) {
            state->wrap|=wrap;xy={};
            if(state->unprojected) return state->unprojected->to_normalized(ll,xy,state->wrap);
            return state->projection && state->projection->to_normalized(width,height,ll,xy,state->wrap);
        };
        p.inverse=[state,width,height](georef::NormalizedPoint xy,georef::GeographicPoint& ll) {
            ll={};if(state->unprojected) return state->unprojected->from_normalized(xy,ll);
            return state->projection && state->projection->from_normalized(width,height,xy,ll);
        };
        p.enable_wrap=[state] {state->wrap=true;};return p;
    };
    // RFxSmoke emitters, simulated jointly just before collection (below).
    struct RfxEmitter {
        runtime::rfx_smoke::EmitterParameters parameters;
        runtime::rfx_smoke::EmitterState state;
        runtime::rfx_smoke::CurveTables curves;
        std::array<float,16> world{};
        std::array<float,3> absolute_scaling{1,1,1};
        std::string error;
    };
    std::map<std::size_t,RfxEmitter> rfx_emitters;
    std::array<float,16> rfx_billboard{};
    const auto is_rfx_smoke=[&](const scene::Container& c) {
        return c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"RFxSmoke"};
    };
    std::set<std::size_t> geometry_dependencies;
    std::function<std::optional<PreparedGeometry>(std::size_t,const std::array<float,16>&)> prepare_geometry;
    prepare_geometry=[&](std::size_t index,const std::array<float,16>& combined)->std::optional<PreparedGeometry> {
        if(!geometry_dependencies.insert(index).second) throw std::runtime_error("cyclic GeoImage geometry dependency");
        struct Visiting {std::set<std::size_t>& set;std::size_t index;~Visiting(){set.erase(index);}} visiting{geometry_dependencies,index};
        const auto& c=source.containers[index];
        struct PerfScope {
            std::map<std::string,double>* totals;std::string name;std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
            ~PerfScope(){if(totals) (*totals)[name]+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();}
        } perf_scope{perf_debug?&perf_geometry:nullptr,
                     "prep:"+(c.plugin_names.empty()?"kind"+std::to_string(c.geometry_kind.value_or(-1)):c.plugin_names.front())};
        const bool rectangle=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Rectangle"};
        const bool ring=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Ring"};
        const bool circle=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Circle"};
        const bool polygon=c.geometry_kind==6 && c.polygon.has_value();
        const bool picture=c.geometry_kind==3;
        const bool noggi=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Noggi"};
        const bool ribbon=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"2DRibbon"};
        const bool nquad=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Nquad"};
        const bool arrow=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Arrow"};
        const bool fade_rectangle=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Fade_Rectangle"};
        const bool graph=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Graph"};
        const bool geoimage=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"GeoImage"};
        const bool cylinder=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Cylinder"};
        const bool sphere=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Sphere"};
        const bool cube=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Cube"};
        const bool rfx_smoke=is_rfx_smoke(c);
        const bool map_border=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"3DBorder"};
        const bool map_roads=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"3DRoads"};
        const bool scroller=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Scroller"};
        if(!(rectangle || ring || circle || polygon || picture || noggi || ribbon || nquad || arrow || fade_rectangle || geoimage || cylinder || sphere || cube || graph || rfx_smoke || map_border || map_roads || scroller)) return std::nullopt;
        PreparedGeometry prepared;
        if(scroller) {
            // Scroller::createGeometry 10002A90: evNewGeom with no mesh on air
            // or with showBounds off; its content is separate element copies.
            prepared.empty=true;
            return prepared;
        }
        if(picture) {
            if(!primary_attached(index) && !resources.embedded_images.contains(index) && !resources.embedded_textures.contains(index)) {
                if(c.embedded_image) {
                    if(const auto dynamic=scene::read_subscene_image(*c.embedded_image))
                        throw std::runtime_error("embedded subscene rendering pending: type="+std::to_string(dynamic->scene_type)+
                            " viewer="+std::to_string(dynamic->viewer)+" camera="+std::to_string(dynamic->camera)+
                            " update="+std::to_string(dynamic->update_mode));
                    throw std::runtime_error("embedded image resource requires reconstruction");
                }
                // 578FF0 CONTAINER::Load calls 49C1B0 Make_geom only for a
                // container holding a texture (57B580 does the same on later
                // assignment). The 49C050 constructor and GEOM_IMAGE's Load
                // virtuals build nothing, so 585330's type-3 draw submits no mesh.
                prepared.empty=true;
                return prepared;
            }
            // Make_geom 49C1B0 is passed the texture's null image and returns
            // before creating any EV_GEOM.
            if(missing_pool_image(index)) {prepared.empty=true;return prepared;}
            if(absent_created(index)) {
                // Make_geom 49C1B0: a picture with a zero width or height gives aspect 1.0, so the
                // quad is 100x100; the texture stays incomplete and draws untextured.
                prepared.picture_height=100.0f;
            } else if(const auto* external=external_texture(index)) {
                prepared.picture_height=100.0f*float(external->height)/float(external->width);
            } else {
                const auto& shape=resolve_texture_image(index);
                prepared.picture_height=100.0f*shape.height/shape.width;
            }
            if(const auto size=instance.image_size(index)) prepared.picture_height=100.0f*(*size)[1]/(*size)[0];
            else if(!primary_attached(index) && c.embedded_image) {
                if(const auto dynamic=scene::read_dynamic_image(*c.embedded_image)) {
                    prepared.picture_height=100;
                    if(dynamic->type==2 && dynamic->width_mode==9 && dynamic->height_mode==9 &&
                       scene::read_subscene_image(*c.embedded_image)) {
                        if(!resources.video_aspect || !std::isfinite(*resources.video_aspect) || *resources.video_aspect<=0)
                            throw std::runtime_error("dynamic image geometry requires video aspect");
                        prepared.picture_height=float(1.0 / *resources.video_aspect)*100.0f;
                    }
                }
            }
            if(!std::isfinite(prepared.picture_height) || prepared.picture_height<=0)
                throw std::runtime_error("invalid geometry dimensions");
            prepared.low={-50,-prepared.picture_height/2,0};prepared.high={50,prepared.picture_height/2,0};
            return prepared;
        }
        if(noggi) {
            prepared.noggi=geometry::noggi(parameters_for(index));
            bool first=true;
            for(const auto& v:prepared.noggi->vertices) {
                const detail::Point3 point{static_cast<float>(v.x),static_cast<float>(v.y),0};
                if(first) {prepared.low=prepared.high=point;first=false;}
                for(unsigned k=0;k<3;++k) {
                    prepared.low[k]=std::min(prepared.low[k],point[k]);prepared.high[k]=std::max(prepared.high[k],point[k]);
                }
            }
            if(!(c.extrusion_active && c.has_extrusion)) return prepared;
            const auto& flat=*prepared.noggi;
            prepared.mesh.outlines=flat.outlines;
            if(!flat.vertices.empty()) {
                geometry::PolygonPrimitive face;
                face.mode=flat.strip?5:6;face.texcoords=flat.texcoords;
                for(const auto& v:flat.vertices) face.vertices.push_back({float(v.x),float(v.y),0});
                prepared.mesh.primitives.push_back(std::move(face));
            }
        }
        const auto bounds=[&] {
            bool first=true;prepared.low={};prepared.high={};
            const auto batch=[&](const geometry::PolygonPrimitive& primitive) {
                for(const auto& v:primitive.vertices) {
                    if(first) {prepared.low=prepared.high=v;first=false;}
                    for(unsigned k=0;k<3;++k) {
                        prepared.low[k]=std::min(prepared.low[k],v[k]);prepared.high[k]=std::max(prepared.high[k],v[k]);
                    }
                }
            };
            if(prepared.extrusion) for(const auto& primitive:*prepared.extrusion) batch(primitive.primitive);
            else for(const auto& primitive:prepared.polygon().primitives) batch(primitive);
        };
        bool bounds_cached=false; // set with a shared cached mesh whose bounds were memoized
        if(noggi) {} // Prepared above; extrusion consumes its separate contours.
        else if(polygon) prepared.mesh=geometry::polygon_mesh(*c.polygon);
        else if(ribbon) prepared.mesh=geometry::ribbon(parameters_for(index));
        else if(nquad) prepared.mesh=geometry::nquad(parameters_for(index));
        else if(arrow) prepared.mesh=geometry::arrow(parameters_for(index));
        else if(fade_rectangle) {
            const auto colors=c.geometry_colors.find("color");
            const auto packed=colors==c.geometry_colors.end()?0xffffffffu:colors->second;
            prepared.mesh=geometry::fade_rectangle(parameters_for(index),packed);
        }
        else if(graph) {
            const auto colors=c.geometry_colors.find("color");
            const auto packed=colors==c.geometry_colors.end()?0xffffffffu:colors->second;
            prepared.mesh=geometry::graph(parameters_for(index),packed);
        }
        else if(rfx_smoke) {
            const auto found=rfx_emitters.find(index);
            if(found==rfx_emitters.end()) throw std::runtime_error("RFxSmoke emitter was not simulated");
            if(!found->second.error.empty()) throw std::runtime_error(found->second.error);
            const auto& emitter=found->second;
            prepared.mesh=runtime::rfx_smoke::particle_mesh(emitter.state,emitter.parameters,emitter.world,
                                                            rfx_billboard,emitter.absolute_scaling);
        }
        else if(geoimage) {
            geometry::GeoImageInput input;
            if(const auto image=georef_image(index)) {input.image_width=image->width;input.image_height=image->height;}
            const auto own_res=georef::closest(source,index,true,georef_image);
            const auto uses_base=[&](std::size_t i) {
                const auto& p=parameters_for(i);const auto found=p.find("UseBaseMap");
                return found==p.end() || found->second!=0;
            };
            std::optional<georef::Resolved> base_res;
            std::optional<std::size_t> base_container;
            std::optional<std::array<float,4>> base_bounds;
            if(uses_base(index)) {
                const auto reference=instance.geometry_string(index,"BaseContainer").value_or("");
                const auto explicit_index=reference.empty()?std::nullopt:scene::numeric_container_reference(source,reference);
                const auto selected=georef::geoimage_base(source,index,explicit_index,!reference.empty(),georef_image,uses_base);
                if(selected.georeference) base_res=selected.georeference;
                if(selected.container && source.containers[*selected.container].geometry_kind) {
                    base_container=selected.container;
                    const auto base_geometry=prepare_geometry(*selected.container,combined);
                    if(!base_geometry) throw std::runtime_error("GeoImage base geometry bounds not reconstructed");
                    base_bounds=std::array<float,4>{base_geometry->low[0],base_geometry->low[1],base_geometry->high[0],base_geometry->high[1]};
                }
            }
            std::string key;
            if(derived) {
                const auto put=[&](const auto& value){key.append(reinterpret_cast<const char*>(&value),sizeof value);};
                const auto put_sequence=[&](const auto& values) {
                    using Value=typename std::decay_t<decltype(values)>::value_type;
                    put(std::uint64_t(values.size()));
                    if(!values.empty()) key.append(reinterpret_cast<const char*>(values.data()),values.size()*sizeof(Value));
                };
                const auto put_georef=[&](const scene::Georeference* record) {
                    put(std::uint8_t(record?1:0));
                    if(!record) return;
                    put(record->type);
                    put(std::uint64_t(record->serialized.nodes.size()));
                    for(const auto& node:record->serialized.nodes) {
                        put(node.group);put(node.subtype);put(node.parent);
                        put_sequence(node.children);put_sequence(node.raw);
                    }
                    put(record->serialized.recovered_ancestor_closes);
                    put(record->serialized.recovered_duplicate_closes);
                    put(record->serialized.recovered_orphan_child_closes);
                };
                for(const auto& [name,value]:parameters_for(index)) {key+=name;key.push_back('\0');put(value);}
                put(input.image_width);put(input.image_height);
                // Key by georeference content, not record pointers: created images
                // copy/update their record in place between frames.
                put_georef(own_res?own_res->record:nullptr);
                if(own_res) {put(own_res->container);put(own_res->image_width);put(own_res->image_height);}
                put_georef(base_res?base_res->record:nullptr);
                if(base_res) {put(base_res->container);put(base_res->image_width);put(base_res->image_height);}
                if(base_container) {
                    put(*base_container);
                    for(const auto& [name,value]:parameters_for(*base_container)) {key+=name;key.push_back('\0');put(value);}
                }
                if(base_bounds) for(const auto value:*base_bounds) put(value);
            }
            const detail::DerivedCache::GeoImageCached* hit=nullptr;
            if(derived) {
                const auto found=derived->geoimages.find(key);
                if(found!=derived->geoimages.end()) hit=&found->second;
            }
            if(hit) {
                prepared.georeferenced=hit->info;
                prepared.shared_mesh=hit->mesh;
                prepared.mesh={};
            } else {
                if(own_res) input.own=projection_for(*own_res);
                if(base_res) input.base=projection_for(*base_res);
                if(base_bounds) input.base_bounds=*base_bounds;
                auto mesh=geometry::geoimage(parameters_for(index),input);
                if(derived) {
                    detail::DerivedCache::GeoImageCached cached;
                    cached.info=mesh;cached.info.mesh={};
                    cached.mesh=std::make_shared<const geometry::PolygonMesh>(mesh.mesh);
                    if(derived->geoimages.size()>=256) derived->geoimages.clear();
                    auto inserted=derived->geoimages.emplace(std::move(key),std::move(cached)).first;
                    prepared.georeferenced=inserted->second.info;
                    prepared.shared_mesh=inserted->second.mesh;
                    prepared.mesh={};
                } else {
                    prepared.georeferenced=std::move(mesh);
                    prepared.mesh=std::move(prepared.georeferenced->mesh);
                }
            }
        }
        else if(map_border || map_roads) {
            // CVizGeomPos::FindGeoCont: nearest GeoImage ancestor that does not
            // use a base map, else the last base-using one passed on the way up.
            std::optional<std::size_t> geo,base_using;
            for(auto p=c.parent;p;p=source.containers[*p].parent) {
                const auto& a=source.containers[*p];
                if(a.geometry_kind!=4 || a.plugin_names!=std::vector<std::string>{"GeoImage"}) continue;
                const auto& ap=parameters_for(*p);const auto found=ap.find("UseBaseMap");
                if(found!=ap.end() && found->second==0) {geo=*p;break;}
                base_using=*p;
            }
            if(!geo) geo=base_using;
            if(!geo) throw std::runtime_error("map line georeference other than a GeoImage ancestor not reconstructed");
            const auto geo_prepared=prepare_geometry(*geo,combined);
            if(!geo_prepared || !geo_prepared->georeferenced || !geo_prepared->georeferenced->projection)
                throw std::runtime_error("map line GeoImage projection unavailable");
            const auto& map=*geo_prepared->georeferenced;
            const auto& bounds_ll=map.geographic_bounds; // west,east,south,north
            float lon_span=bounds_ll[1]-bounds_ll[0];if(lon_span<0) lon_span+=360;
            if(lon_span>355) throw std::runtime_error("full-world map line dateline split not reconstructed");
            if(map.projection->enable_wrap) map.projection->enable_wrap(); // CalculateVerticesFlat: "wrap" = width<=360
            const float lat_span=std::abs(bounds_ll[3]-bounds_ll[2]);
            const float map_height=std::abs(geo_prepared->high[1]-geo_prepared->low[1]);
            const auto upp=geometry::map_units_per_pixel(combined,height);
            if(!upp || lat_span<=0 || map_height<=0) throw std::runtime_error("map line pixel scale unavailable");
            const auto plugin_on=[&](std::optional<std::size_t> owner,std::string_view name)->const scene::FunctionPlugin* {
                for(const auto& plugin:source.function_plugins) if(plugin.container==owner && plugin.name==name) return &plugin;
                return nullptr;
            };
            const auto text=[](const scene::FunctionPlugin& plugin,std::string_view name)->std::string {
                for(const auto& q:plugin.parameters) if(q.name==name) if(const auto* s=std::get_if<std::string>(&q.value)) return *s;
                return {};
            };
            const auto number=[](const scene::FunctionPlugin& plugin,std::string_view name,float fallback)->float {
                for(const auto& q:plugin.parameters) if(q.name==name) {
                    if(const auto* f=std::get_if<float>(&q.value)) return *f;
                    if(const auto* u=std::get_if<std::uint32_t>(&q.value)) return float(std::int32_t(*u));
                    if(const auto* b=std::get_if<bool>(&q.value)) return *b?1.0f:0.0f;
                }
                return fallback;
            };
            // $DATA_ROOT, or the authoring machine's absolute ...\viz\data\ path.
            const auto data_path=[&](const std::string& path)->std::filesystem::path {
                std::string lower=path;for(auto& ch:lower) ch=char(std::tolower((unsigned char)ch));
                if(lower.rfind("$data_root",0)==0) return pool/std::filesystem::path(path.substr(10)).relative_path();
                if(const auto at=lower.find("\\viz\\data\\");at!=std::string::npos) return pool/std::filesystem::path(path.substr(at+10));
                return path;
            };
            geometry::MapOverlayRequest request;
            request.kind=map_border?geometry::MapOverlayRequest::Kind::border:geometry::MapOverlayRequest::Kind::roads;
            request.parameters=parameters_for(index);
            if(const auto* manager=plugin_on(c.parent,map_border?"3DBorderManager":"3DRoadsManager")) {
                request.shapefile=data_path(text(*manager,"SHPfile"));
                request.border_type=int(number(*manager,"BorderType",0));
                request.road_type_column=int(number(*manager,"RoadTypeColumn",0));
                for(int k=0;k<5;++k) request.road_types[k]=text(*manager,"RoadType"+std::to_string(k+1));
            } else if(map_border) {
                // PLUGIN_LOAD -> RebuildDRegionFromCache: a Dummy_Cache_Folder of 10+
                // characters is shape mode, rebuilt from that folder's shapefile.
                const auto folder=instance.geometry_string(index,"Dummy_Cache_Folder").value_or("");
                if(folder.size()<10) throw std::runtime_error("3DBorder CWM (non-shapefile) region data not reconstructed");
                const auto directory=data_path(folder);
                // Resolved at PLUGIN_LOAD in the original, not per field: scan once per session.
                std::vector<std::filesystem::path> scanned;
                auto* cached_scan=derived?&derived->shape_folders[directory.generic_string()]:nullptr;
                if(!cached_scan || !cached_scan->first) {
                    if(std::filesystem::is_directory(directory))
                        for(const auto& entry:std::filesystem::directory_iterator(directory))
                            if(entry.is_regular_file() && entry.path().extension()==".shp") scanned.push_back(entry.path());
                    if(cached_scan) *cached_scan={true,scanned};
                }
                const auto& found=cached_scan?cached_scan->second:scanned;
                if(found.size()!=1) throw std::runtime_error("3DBorder shape folder has no unique shapefile: "+directory.string());
                request.shapefile=found.front();
                request.border_type=-1; // level is chosen by the absent manager
            } else throw std::runtime_error("3DRoads without a parent 3DRoadsManager not reconstructed");
            const scene::FunctionPlugin* setting=nullptr;
            for(const auto& plugin:source.function_plugins) if(plugin.name=="3DMapSetting") {setting=&plugin;break;}
            request.map_setting=setting!=nullptr;
            if(setting) {
                request.polygon_quality=int(number(*setting,"PolygonQuality",3));
                request.polygon_quality_factor=number(*setting,"PolygonQualityFactor",20);
            }
            for(const auto& plugin:source.function_plugins)
                if(plugin.name=="FocusOnMap" || plugin.name=="NavFinder") request.navigator_or_focus=true;
            request.project=[&map](double longitude,double latitude) {
                const auto point=map.project({longitude,latitude,0});
                return std::array<float,3>{point[0],point[1],point[2]};
            };
            request.unprojected=map.projection->rectangular;
            request.units_per_pixel=*upp;
            request.units_per_km=map_height/(lat_span*111.319f);
            request.degrees_per_pixel=*upp*lat_span/map_height;
            if(c.color) request.material_color=*c.color;
            if(const auto found=c.geometry_colors.find("OutLineColor");found!=c.geometry_colors.end()) request.outline_color=found->second;
            {   // identifies the projection for the projected-line cache of map_overlay (bit-exact bounds and a sample grid, as the derived-mesh key below)
                std::string fingerprint;
                const auto put=[&](float v){fingerprint.append(reinterpret_cast<const char*>(&v),sizeof v);};
                for(auto v:map.geographic_bounds) put(v);
                for(auto v:map.projection_bounds) put(v);
                for(int i=0;i<5;++i) for(int j=0;j<5;++j) {
                    const double lon=bounds_ll[0]+lon_span*i/4.0,lat=bounds_ll[2]+(bounds_ll[3]-bounds_ll[2])*j/4.0;
                    for(auto v:request.project(lon,lat)) put(v);
                }
                request.projection_key=std::move(fingerprint);
            }
            if(!derived) prepared.mesh=geometry::map_overlay(request);
            else {
                // Every request input, bit-exact, plus a projected-sample grid
                // that fingerprints the GeoImage projection function itself.
                // Raw bytes (not decimal text): exact and cheap to build/compare.
                std::string key;key.reserve(1024);
                const auto put=[&](float v){key.append(reinterpret_cast<const char*>(&v),sizeof v);};
                const auto put_i=[&](long long v){key.append(reinterpret_cast<const char*>(&v),sizeof v);};
                const auto put_s=[&](const std::string& s){put_i((long long)s.size());key+=s;};
                put_s(request.shapefile.generic_string());
                put_i(int(request.kind));put_i(request.border_type);put_i(request.road_type_column);
                for(const auto& t:request.road_types) put_s(t);
                put_i(request.map_setting);put_i(request.polygon_quality);put(request.polygon_quality_factor);
                put_i(request.navigator_or_focus);put_i(request.unprojected);
                put(request.units_per_pixel);put(request.units_per_km);put(request.degrees_per_pixel);
                for(auto v:request.material_color) put(v);
                put_i(request.outline_color?(long long)*request.outline_color:-1);
                put_i((long long)request.parameters.size());
                for(const auto& [name,value]:request.parameters) {put_s(name);put(value);}
                for(auto v:map.geographic_bounds) put(v);
                for(auto v:map.projection_bounds) put(v);
                for(int i=0;i<5;++i) for(int j=0;j<5;++j) {
                    const double lon=bounds_ll[0]+lon_span*i/4.0,lat=bounds_ll[2]+(bounds_ll[3]-bounds_ll[2])*j/4.0;
                    for(auto v:request.project(lon,lat)) put(v);
                }
                auto& cache=derived->map_overlays;
                auto found=cache.find(key);
                if(found==cache.end()) {
                    detail::DerivedCache::bound(cache);
                    prepared.mesh=geometry::map_overlay(request);
                    bounds();
                    auto boxes=std::make_shared<const detail::DerivedCache::PrimitiveBoxes>(detail::DerivedCache::primitive_boxes(prepared.mesh));
                    found=cache.emplace(std::move(key),detail::DerivedCache::SharedMesh{
                        std::make_shared<const geometry::PolygonMesh>(std::move(prepared.mesh)),prepared.low,prepared.high,std::move(boxes)}).first;
                    prepared.mesh={};
                }
                prepared.shared_mesh=found->second.mesh;
                prepared.shared_boxes=found->second.boxes;
                prepared.low=found->second.low;prepared.high=found->second.high;
                bounds_cached=true;
            }
        }
        else if(cylinder || sphere) {
            const auto generate=[&](unsigned lod) {return sphere?geometry::sphere(parameters_for(index),lod):geometry::cylinder(parameters_for(index),lod);};
            prepared.extrusion=generate(0);bounds();
            float size=0;for(unsigned k=0;k<3;++k) size=std::max(size,prepared.high[k]-prepared.low[k]);
            const auto lod=geometry::resolve_detail(c.geometry_detail_setting,c.geometry_lod_scale,size,combined,width,0);
            if(lod) prepared.extrusion=generate(lod);
        }
        else {
            const auto generate=[&](unsigned lod) {
                return rectangle?geometry::rectangle(parameters_for(index),lod,c.geometry_colors):
                    circle?geometry::circle(parameters_for(index),lod):
                    cube?geometry::cube(parameters_for(index),lod):geometry::ring(parameters_for(index),lod);
            };
            prepared.mesh=generate(0);bounds();
            float size=0;for(unsigned k=0;k<3;++k) size=std::max(size,prepared.high[k]-prepared.low[k]);
            const auto lod=geometry::resolve_detail(c.geometry_detail_setting,c.geometry_lod_scale,size,combined,width,0);
            if(lod) prepared.mesh=generate(lod);
        }
        if(c.extrusion_active && c.has_extrusion) {
            if(ribbon || geoimage || cylinder || sphere) throw std::runtime_error("ribbon/GeoImage/Cylinder/Sphere extrusion integration pending");
            if(prepared.shared_mesh) {prepared.mesh=*prepared.shared_mesh;prepared.shared_mesh.reset();prepared.shared_boxes.reset();bounds_cached=false;}
            if(std::any_of(prepared.mesh.primitives.begin(),prepared.mesh.primitives.end(),
                           [](const auto& face){return !face.colors.empty();}))
                throw std::runtime_error("colored extrusion submission pending");
            if(!c.extrusion) throw std::runtime_error("polygon extrusion data unresolved");
            prepared.extrusion=geometry::polygon_extrusion_mesh(prepared.mesh,*c.extrusion);
        }
        if(!bounds_cached) bounds();
        return prepared;
    };
    // The render measurement phase currently executes the stateless single-axis
    // Autofollow subset. Keep evaluated transforms separate from authored data
    // and feed them to BOTH drawing and tracked-mask projection.
    auto layout_pose=instance.pose();
    // WPosition (WPosition.evp): PLUGIN_LOAD 10002590 and the changed/per-field
    // callbacks all reach updateMapPosition 10001C00, which sets the container's
    // position to CVizGeomPos::GeomLonLat2XYZ(lon+offset, lat+offset, altitude)
    // (VizMapsManager 10029350) on the geo container found by FindGeoCont
    // 10029780 from GetStartContainer 10001AE0 (the parent, or remoteContainer).
    // A label design that answers 'OVER' would take the 2D-label branch instead;
    // I2DataPointDesign (the only design in the corpus) does not answer it.
    for(std::size_t p=0;p<source.function_plugins.size();++p) {
        const auto& plugin=source.function_plugins[p];
        if(plugin.name!="WPosition" || !plugin.container || instance.removed(*plugin.container)) continue;
        const auto owner=*plugin.container;
        const auto real=[&](const char* name){return double(instance.function_float(p,name).value_or(0));};
        if(!instance.function_string(p,"remoteContainer").value_or("").empty()) {
            result.warnings.push_back(source.containers[owner].name+": WPosition remoteContainer not reconstructed; position unchanged");
            continue;
        }
        const auto& own=source.containers[owner];
        if(!own.parent) continue; // level_up_2 on a root: no start container
        // FindGeoCont: the first loop only accepts ancestors carrying a Navigator plugin.
        bool navigator=false;
        for(auto a=own.parent;a && !navigator;a=source.containers[*a].parent)
            for(const auto& other:source.function_plugins) if(other.container==a && other.name=="Navigator") navigator=true;
        if(navigator) {result.warnings.push_back(own.name+": WPosition under a Navigator not reconstructed; position unchanged");continue;}
        std::optional<std::size_t> geo,base_using;
        std::string refused;
        for(auto a=own.parent;a && !geo && refused.empty();a=source.containers[*a].parent) {
            const auto& c=source.containers[*a];
            if(c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"GeoImage"}) {
                const auto& ap=parameters_for(*a);const auto found=ap.find("UseBaseMap");
                if(found!=ap.end() && found->second==0) geo=*a; else base_using=*a;
            } else if(c.geometry_kind==4 && !c.plugin_names.empty() &&
                      (c.plugin_names[0]=="Globe" || c.plugin_names[0]=="CMR" || c.plugin_names[0]=="C3DTerrain")) {
                refused=c.plugin_names[0];
            } else if(c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"3DRegion"}) {
                continue;
            } else if(const auto image=georef_image(*a); image && image->georeference) {
                refused="georeferenced texture (geom type 0)";
            }
        }
        if(!refused.empty()) {result.warnings.push_back(own.name+": WPosition on a "+refused+" map not reconstructed; position unchanged");continue;}
        if(!geo) geo=base_using;
        if(!geo) continue; // UpdateGeoRefData fails: position unchanged
        try {
            static const std::array<float,16> identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
            const auto geo_prepared=prepare_geometry(*geo,identity);
            if(!geo_prepared || !geo_prepared->georeferenced || !geo_prepared->georeferenced->projection) continue;
            const auto xyz=geo_prepared->georeferenced->project({real("longitude")+real("LongitudeOffset"),
                                                                 real("latitude")+real("LatitudeOffset"),0});
            const scene::Vec3 projected{xyz[0],xyz[1],float(real("m_fAltitude"))+xyz[2]};
            result.wposition_positions[owner]=projected;
            // PER_FIELD 10002320 only re-applies the position when longitude/latitude changed since the last
            // update; a plugin move made after it (I2DataPointDesign MoveToPreset) stays.
            const auto settled=instance.settled_wposition(owner);
            const float applied_longitude=float(real("longitude")+real("LongitudeOffset")),applied_latitude=float(real("latitude")+real("LatitudeOffset"));
            if(!(settled && (*settled)[0]==applied_longitude && (*settled)[1]==applied_latitude)) layout_pose[owner].position=projected;
        } catch(const std::exception& e) {
            result.warnings.push_back(own.name+": WPosition "+e.what()+"; position unchanged");
        }
    }
    const auto subtree_bounds=[&](std::size_t root) {
        detail::TreeBounds bounds;
        const auto walk=[&](auto&& self,std::size_t index,bool is_root,const std::array<float,16>& parent)->void {
            const auto& c=source.containers[index];
            if(!is_root && !visible(index)) return;
            // Root-local model matrix (the root itself is identity).
            const auto model=is_root?parent:step_matrix(parent,layout_pose[index],c.reverse_rotation_order);
            // The bounds union is root-local, but projected geometry detail
            // still depends on the real scene/camera placement.
            std::vector<std::size_t> ancestors;
            for(auto at=std::optional<std::size_t>(index);at;at=source.containers[*at].parent) ancestors.push_back(*at);
            auto world=identity_matrix;
            for(auto at=ancestors.rbegin();at!=ancestors.rend();++at)
                world=step_matrix(world,layout_pose[*at],source.containers[*at].reverse_rotation_order);
            std::array<float,16> combined{};
            for(unsigned col=0;col<4;++col) for(unsigned row=0;row<4;++row)
                for(unsigned k=0;k<4;++k) combined[col*4+row]+=sort_projection[k*4+row]*world[col*4+k];
            const auto scale=layout_pose[index].scaling.value_or(scene::Vec3{1,1,1});
            if(visible(index) && c.geometry_active && c.geometry_kind && scale.x!=0 && scale.y!=0 && scale.z!=0) {
                if(auto geometry=prepare_geometry(index,combined)) {if(!geometry->empty) bounds.add(geometry->low,geometry->high,model);}
                else if(c.geometry_kind==2 && c.text_state) {
                    auto text=prepare_text(c,nullptr,nullptr,combined);
                    if(!text.bounds) throw std::runtime_error("Autofollow text bounds method not reconstructed");
                    bounds.add(text.bounds->first,text.bounds->second,model);
                } else if(c.geometry_kind==0) {
                    // Built-in geometry type 0 (the Azul "CircleFlare"): no draw path exists either, so it has no
                    // bounds here; the label layout would otherwise lose the whole design's box. Logged, not evidenced.
                    result.warnings.push_back(c.name+": geometry type 0 bounds not reconstructed; left out of the subtree box");
                } else throw std::runtime_error("Autofollow target geometry bounds not reconstructed (container "+c.name+" kind "+std::to_string(c.geometry_kind.value_or(99))+")");
            }
            if(c.geometry_active) for(auto root:c.geometry_children) self(self,root,false,model);
            for(auto child:c.children) self(self,child,false,model);
        };
        walk(walk,root,true,identity_matrix);
        return bounds;
    };
    // Mute.evp PLUGIN_CHANGED_CALLBACK/PLUGIN_AFTER_LOAD 10001080 forwards m_iMute
    // ("Draw Geometry": index 0 Off, 1 On, default 1) to
    // CONTAINER::set_draw_geometry_active 5E6250 on its own container.
    std::vector<char> geometry_muted(source.containers.size(),0);
    for(std::size_t p=0;p<source.function_plugins.size();++p) {
        const auto& plugin=source.function_plugins[p];
        if(plugin.name!="Mute" || !plugin.stored_flag || !plugin.container || *plugin.container>=geometry_muted.size()) continue;
        geometry_muted[*plugin.container]=instance.function_integer(p,"m_iMute").value_or(1)==0;
    }
    // NavScale.evp OnExecPerField 10001590 scales its container from the navigator
    // distance FocusOnMap.evp CalcPosition 10003510 keeps for the scene
    // (docs/NAVIGATOR_NAVSCALE.md). FocusOnMap's container precedes the design
    // containers, so the distance is current when NavScale runs. Only a
    // FocusOnMap scene with a georeferenced flat map is reconstructed; any other
    // state leaves the authored scaling, which the engine saved after running
    // the plugin.
    {
        std::vector<std::size_t> nav_scales;
        bool has_focus=false;
        for(std::size_t p=0;p<source.function_plugins.size();++p) {
            const auto& plugin=source.function_plugins[p];
            if(plugin.name=="NavScale" && plugin.stored_flag && plugin.container) nav_scales.push_back(p);
            if(plugin.name=="FocusOnMap" && plugin.stored_flag && plugin.container) has_focus=true;
        }
        if(!nav_scales.empty() || has_focus) try {
            const auto integer_of=[&](std::size_t p,const char* name,int fallback) {
                if(const auto i=instance.function_integer(p,name)) return int(*i);
                if(const auto b=instance.function_bool(p,name)) return int(*b);
                return fallback;
            };
            const auto float_of=[&](std::size_t p,const char* name,float fallback) {
                if(const auto v=instance.function_float(p,name)) return *v;
                if(const auto i=instance.function_integer(p,name)) return float(*i);
                return fallback;
            };
            std::optional<std::size_t> focus;
            for(std::size_t p=0;p<source.function_plugins.size() && !focus;++p) {
                const auto& plugin=source.function_plugins[p];
                if(plugin.name=="FocusOnMap" && plugin.stored_flag && plugin.container) focus=p;
            }
            std::optional<runtime::NavigatorDistance> navigator;
            std::string unavailable;
            // CFocusOnMap::UpdateCameraNow -> CNavigatorCamera::Update (setReverseCamFlat
            // 10005AD0): the camera it drives follows the live map window.
            std::optional<std::array<float,3>> map_centre;
            std::size_t focus_slot=0;
            std::size_t focus_geo=0;
            bool focus_pan_tilt_zero=false;
            if(focus) {
                const auto owner=*source.function_plugins[*focus].container;
                runtime::NavigatorWindow window;
                for(std::size_t p=0;p<source.function_plugins.size();++p) {
                    const auto& plugin=source.function_plugins[p];
                    if(plugin.name!="3DMapSetting" || plugin.container) continue;
                    float window_width=float_of(p,"windowWidthPixels",720),window_height=float_of(p,"windowHeightPixels",480);
                    // windowUnits 0 is " Percents", 1 is " Pixels" (sUnits, 3DMapSetting 10004080); the
                    // constructor then runs ConvertPercentsToPixels 10001E90 against the output window.
                    if(integer_of(p,"windowUnits",0)==0) {
                        window_width=runtime::navigator_window_pixels(float_of(p,"windowWidthPercents",100),int(width));
                        window_height=runtime::navigator_window_pixels(float_of(p,"windowHeightPercents",100),int(height));
                    }
                    window=runtime::navigator_window(integer_of(p,"windowActive",0)!=0,window_width,window_height,int(width),int(height));
                    break;
                }
                const auto position_source=integer_of(*focus,"PositionSource",0);
                const auto extra_zoom=float_of(*focus,"fExtraZoom",10);
                const auto& own=source.containers[owner];
                if(position_source==1) {
                    const auto absolute=float_of(*focus,"AbsoluteDistance",400);
                    navigator=runtime::NavigatorDistance{absolute,runtime::absolute_navigator_distance(absolute,extra_zoom,window.height_factor)};
                } else if(position_source!=0) {
                    unavailable="FocusOnMap PositionSource "+std::to_string(position_source)+" not reconstructed";
                } else if(!(own.geometry_kind==4 && own.plugin_names==std::vector<std::string>{"GeoImage"})) {
                    unavailable="FocusOnMap container geometry is not a flat GeoImage";
                } else if(source.camera_aspect==3) {
                    unavailable="vertical camera aspect: Rendercamera::recompute leaves fovx unchanged (not reconstructed)";
                } else {
                    const auto image=georef_image(owner);
                    if(!image || !image->georeference) unavailable="FocusOnMap texture has no georeference";
                    else if(image->georeference->type!=7) unavailable="FocusOnMap georeference type "+std::to_string(image->georeference->type)+" not reconstructed";
                    else {
                        static const std::array<float,16> identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
                        const auto geometry=prepare_geometry(owner,identity);
                        if(!geometry || geometry->empty) unavailable="FocusOnMap container has no geometry";
                        else {
                            const auto slot=std::size_t(std::max(1,integer_of(*focus,"Camera",1))-1);
                            const auto camera_data=slot<source.cameras.size()?source.cameras[slot]:scene::Camera{};
                            if(camera_data.projection!=0) unavailable="orthographic navigator camera not reconstructed";
                            else {
                                const auto extents=runtime::unprojected_extents(georef::decode_unprojected(*image->georeference));
                                runtime::FlatNavigatorInput input;
                                input.dist_calc_mode=integer_of(*focus,"DistCalcMode",2);
                                input.extra_zoom=extra_zoom;
                                input.geometry_width=std::fabs(geometry->low[0]-geometry->high[0]);
                                input.geometry_height=std::fabs(geometry->low[1]-geometry->high[1]);
                                input.window_width_degrees=input.map_width_degrees=extents.width_degrees;
                                input.window_height_degrees=input.map_height_degrees=extents.height_degrees;
                                input.fov=runtime::navigator_camera_fov(camera_data.fovy,camera_aspect(source,output_aspect),window);
                                navigator=runtime::flat_navigator_distance(input);
                                if(!navigator) unavailable="FocusOnMap map extent is zero";
                                else if(geometry->georeferenced && geometry->georeferenced->projection) {
                                    // CalcPosition: the window centre is GEOREF::xy2LonLatNormalized(0.5,0.5)
                                    // of the live texture, plus the fDeltaLong/fDeltaLat offsets.
                                    const auto centre=runtime::unprojected_centre(georef::decode_unprojected(*image->georeference));
                                    const auto xyz=geometry->georeferenced->project(
                                        {centre.longitude+double(float_of(*focus,"fDeltaLong",0)),
                                         centre.latitude+double(float_of(*focus,"fDeltaLat",0)),0});
                                    map_centre=std::array<float,3>{xyz[0],xyz[1],xyz[2]};
                                    focus_slot=slot;focus_geo=owner;
                                    focus_pan_tilt_zero=float_of(*focus,"Pan",0)==0 && float_of(*focus,"FlatTilt",0)==0;
                                }
                                if(navigator && std::getenv("VIDELICET_NAV_DEBUG"))
                                    std::cerr<<"[navigator] geometry "<<input.geometry_width<<"x"<<input.geometry_height<<" window deg "
                                             <<input.window_width_degrees<<"x"<<input.window_height_degrees<<" fov "<<input.fov.x<<"x"<<input.fov.y
                                             <<" mode "<<input.dist_calc_mode<<" zoom "<<input.extra_zoom<<'\n';
                                if(navigator && std::getenv("VIDELICET_NAV_DEBUG"))
                                    std::cerr<<"[navigator] absolute="<<navigator->absolute_distance<<" distance="<<navigator->distance
                                             <<" saved AbsoluteDistance="<<float_of(*focus,"AbsoluteDistance",0)<<'\n';
                            }
                        }
                    }
                }
            }
            if(navigator) {
                // Parents run before their children (calculate_local_data recurses through `down` inside
                // the visit), so a NavScale that zeroes an ancestor is seen by the containers below it.
                const auto depth=[&](std::size_t container) {
                    std::size_t d=0;
                    for(auto at=source.containers[container].parent;at;at=source.containers[*at].parent) ++d;
                    return d;
                };
                std::stable_sort(nav_scales.begin(),nav_scales.end(),[&](std::size_t a,std::size_t b) {
                    return depth(*source.function_plugins[a].container)<depth(*source.function_plugins[b].container);
                });
                std::vector<char> has_function(source.containers.size(),0);
                for(const auto& other:source.function_plugins)
                    if(other.container && *other.container<has_function.size() && !instance.removed(*other.container)) has_function[*other.container]=1;
                const auto gate_of=[&](std::size_t c) {
                    const auto scale=layout_pose[c].scaling.value_or(scene::Vec3{1,1,1});
                    return runtime::ContainerGate{has_function[c]!=0,visible(c),scale.x,scale.y,scale.z};
                };
                const auto parent_of=[&](std::size_t c) {return source.containers[c].parent;};
                for(const auto p:nav_scales) {
                    runtime::NavScaleParameters parameters;
                    parameters.scale=float_of(p,"scale",100);
                    const auto container=*source.function_plugins[p].container;
                    const auto s=runtime::navscale_uniform_scale(parameters,navigator->distance);
                    // OnExecPerField only runs where calculate_local_data visits the container; elsewhere the
                    // saved scaling stands until a label design INIT sends 'RFSH' (the containers being measured
                    // are those designs: docs/NAVSCALE_EVIDENCE.md).
                    const bool per_field=!runtime::first_unvisited_container(container,parent_of,gate_of);
                    const bool refreshed=std::find(selection.measure.begin(),selection.measure.end(),container)!=selection.measure.end();
                    if(per_field || refreshed) layout_pose[container].scaling=scene::Vec3{s,s,s};
                    result.navscale_changes.push_back({p,container,navigator->distance,s,per_field});
                }
            } else if(!unavailable.empty() && !nav_scales.empty()) {
                result.warnings.push_back("NavScale: navigator distance unavailable ("+unavailable+"); authored scaling kept");
            }
            if(has_focus && std::getenv("VIDELICET_NAV_DEBUG"))
                std::cerr<<"[navigator] distance="<<(navigator?"yes":"no")<<" centre="<<(map_centre?"yes":"no")<<" focus camera slot "
                         <<focus_slot<<" rendering slot "<<camera_slot<<(unavailable.empty()?"":" unavailable: "+unavailable)<<'\n';
            if(navigator && map_centre) {
                if(!focus_pan_tilt_zero) {
                    result.warnings.push_back("FocusOnMap: camera placement with pan/tilt not reconstructed; authored camera kept");
                } else {
                    // The geo container's root-space transform (CONTAINER::geo_llz2rs answers in root space).
                    auto world=identity_matrix;
                    std::vector<std::size_t> ancestors;
                    for(auto at=std::optional<std::size_t>(focus_geo);at;at=source.containers[*at].parent) ancestors.push_back(*at);
                    for(auto at=ancestors.rbegin();at!=ancestors.rend();++at)
                        world=step_matrix(world,layout_pose[*at],source.containers[*at].reverse_rotation_order);
                    std::array<float,3> target{};
                    for(unsigned row=0;row<3;++row)
                        target[row]=world[0*4+row]*(*map_centre)[0]+world[1*4+row]*(*map_centre)[1]+
                                    world[2*4+row]*(*map_centre)[2]+world[3*4+row];
                    const auto placed=runtime::flat_navigator_camera_position(target,navigator->distance);
                    const auto authored=focus_slot<source.cameras.size()?source.cameras[focus_slot].position:scene::Camera{}.position;
                    if(std::getenv("VIDELICET_NAV_DEBUG"))
                        std::cerr<<"[navigator] camera "<<focus_slot<<" authored ("<<authored.x<<","<<authored.y<<","<<authored.z
                                 <<") -> ("<<placed[0]<<","<<placed[1]<<","<<placed[2]<<")"
                                 <<(focus_slot==camera_slot?" applied":" (not the rendering camera)")<<'\n';
                    // Recorded for every pass (the label layer culls through this camera from a pass that
                    // renders another one); only the camera actually being rendered is moved.
                    result.focus_camera_changes.push_back({*focus,focus_slot,authored,
                                                           scene::Vec3{placed[0],placed[1],placed[2]},navigator->distance});
                    if(focus_slot==camera_slot) {
                        camera.position=scene::Vec3{placed[0],placed[1],placed[2]};
                        camera.pan=camera.tilt=camera.twist=0;
                        view=camera_view(camera);
                        frustum=camera_frustum(camera,camera_aspect(source,output_aspect),source.camera_aspect==3);
                        load_camera();
                        glMatrixMode(GL_MODELVIEW);
                    }
                }
            }
        } catch(const std::exception& e) {result.warnings.push_back(std::string("NavScale: ")+e.what());}
    }
    // Maxsize.evp 1000111B runs on its own container before the layout
    // consumers below (TextBG, Autofollow): they read the container's scaling.
    // Its local bounds exclude the container's own transform, so its output
    // never feeds back into its own measurement.
    for(std::size_t p=0;p<source.function_plugins.size();++p) {
        const auto& plugin=source.function_plugins[p];
        if(plugin.name!="Maxsize" || !plugin.stored_flag || !plugin.container) continue;
        const auto owner=*plugin.container;
        try {
            const auto flag=[&](const char* name) {
                if(const auto b=instance.function_bool(p,name)) return *b;
                return instance.function_integer(p,name).value_or(0)!=0;
            };
            runtime::MaxsizeParameters parameters;
            parameters.default_scale_x=instance.function_float(p,"DEFAULT_SCALE_X").value_or(1.0f);
            parameters.default_scale_y=instance.function_float(p,"DEFAULT_SCALE_Y").value_or(1.0f);
            parameters.max_width=instance.function_float(p,"WIDTH_X").value_or(1000.0f);
            parameters.scale_y=flag("SCALEY");
            const auto bounds=subtree_bounds(owner);
            std::optional<std::array<float,2>> x_range;
            if(bounds.any) x_range=std::array<float,2>{bounds.low[0],bounds.high[0]};
            layout_pose[owner].scaling=runtime::maxsize_scaling(
                parameters,layout_pose[owner].scaling.value_or(scene::Vec3{1,1,1}),x_range);
        } catch(const std::exception& e) {result.warnings.push_back(source.containers[owner].name+": Maxsize: "+e.what());}
    }
    // TextBG consumes rebuilt text geometry. Its output must be visible to
    // Autofollow's subsequent subtree measurement (including the background).
    for(std::size_t p=0;p<source.function_plugins.size();++p) {
        const auto& plugin=source.function_plugins[p];
        if(plugin.name!="TextBG" || !plugin.stored_flag || !plugin.container) continue;
        const auto owner=*plugin.container;
        try {
            const auto integer=[&](const char* name,int fallback) {return instance.function_integer(p,name).value_or(fallback);};
            const auto boolean=[&](const char* name,bool fallback) {
                for(const auto& v:plugin.parameters) if(v.name==name) {
                    if(const auto* b=std::get_if<bool>(&v.value)) return *b;
                    throw std::runtime_error("invalid TextBG boolean");
                }return fallback;
            };
            // OnExecPerField1 10002756: m_iSizeParam 1 selects the SCALE callbacks for any
            // background geometry; 0 dispatches width/height by geometry type.
            const int size_mode=integer("m_iSizeParam",0);
            if(size_mode!=0 && size_mode!=1) throw std::runtime_error("invalid TextBG size mode");
            const int which=integer("m_iWhichTextContainer",0);
            const auto parent=source.containers[owner].parent;
            std::optional<std::size_t> reference;
            if(which==1) reference=parent;
            else if(which==0 || which==2) {
                const auto& siblings=parent?source.containers[*parent].children:source.roots;
                const auto at=std::find(siblings.begin(),siblings.end(),owner);
                if(at!=siblings.end()) {
                    if(which==0 && at!=siblings.begin()) reference=*(at-1);
                    if(which==2 && at+1!=siblings.end()) reference=*(at+1);
                }
            } else throw std::runtime_error("invalid TextBG reference selector");
            if(!reference) continue; // Original unresolved geometry is a no-op.
            const auto& background=source.containers[owner];
            const auto& target=source.containers[*reference];
            if(!target.geometry_kind) continue;
            if(size_mode==0 && !background.geometry_kind) continue;
            const auto& names=background.plugin_names;
            const bool rectangle=names==std::vector<std::string>{"Rectangle"};
            const bool noggi=names==std::vector<std::string>{"Noggi"};
            // CTextBG constructor 10002576 registers width/height for Rectangle, Noggi and
            // Fade_Rectangle, and size_X/size_Y plus center_Y for Cube.
            const bool fade_rectangle=names==std::vector<std::string>{"Fade_Rectangle"};
            const bool cube=names==std::vector<std::string>{"Cube"};
            if(size_mode==0 && !rectangle && !noggi && !fade_rectangle && !cube)
                throw std::runtime_error("TextBG geometry size registration not reconstructed");
            const char* width_name=cube?"size_X":"width";
            const char* height_name=cube?"size_Y":"height";
            auto parameters=parameters_for(owner);
            if(size_mode==0 && (!parameters.contains(width_name) || !parameters.contains(height_name)))
                throw std::runtime_error("TextBG missing size parameters");
            std::array<float,16> combined{};
            std::vector<std::size_t> chain;
            for(auto at=reference;at;at=source.containers[*at].parent) chain.push_back(*at);
            auto world=identity_matrix;
            for(auto at=chain.rbegin();at!=chain.rend();++at)
                world=step_matrix(world,layout_pose[*at],source.containers[*at].reverse_rotation_order);
            for(unsigned col=0;col<4;++col) for(unsigned row=0;row<4;++row)
                for(unsigned k=0;k<4;++k) combined[col*4+row]+=sort_projection[k*4+row]*world[col*4+k];
            detail::Point3 low{},high{};
            if(target.geometry_kind==2 && target.text_state) {
                const auto text=prepare_text(target,nullptr,nullptr,combined);
                if(!text.bounds) throw std::runtime_error("TextBG text bounds method not reconstructed");
                low=text.bounds->first;high=text.bounds->second;
            } else if(const auto geometry=prepare_geometry(*reference,combined)) {low=geometry->low;high=geometry->high;}
            else throw std::runtime_error("TextBG reference geometry bounds not reconstructed");
            if(size_mode==1) {
                // Background's own subtree box at unit scale (the plugin API's container
                // bounding box); no box means zero extent.
                const auto box=subtree_bounds(owner);
                const auto scale=runtime::textbg_scale({low[0],low[1],low[2]},{high[0],high[1],high[2]},
                    layout_pose[*reference],layout_pose[owner],
                    box.any?scene::Vec3{box.low[0],box.low[1],box.low[2]}:scene::Vec3{},
                    box.any?scene::Vec3{box.high[0],box.high[1],box.high[2]}:scene::Vec3{},
                    which==1,integer("m_iDirection",2),
                    integer("m_iRightMargin",10),integer("m_iLeftMargin",10),integer("m_iBottomMargin",10),integer("m_iTopMargin",10),
                    boolean("m_bHideOnEmpty",true),visible(owner));
                layout_pose[owner].scaling=scale.scaling;layout_pose[owner].position=scale.position;
                layout_visibility[owner]=scale.active;
                result.textbg_changes.push_back({owner,*reference,scale.width,scale.height,scale.position,scale.active});
                continue;
            }
            // Cube's vertical alignment comes from center_Y: 1 -> 0, 2 -> 2, otherwise 1.
            int vertical_alignment=1;
            if(cube) {
                const int center_y=int(parameters.contains("center_Y")?parameters.at("center_Y"):0);
                vertical_alignment=center_y==1?0:center_y==2?2:1;
            }
            const auto size=runtime::textbg_size({low[0],low[1],low[2]},{high[0],high[1],high[2]},
                layout_pose[*reference],layout_pose[owner],which==1,integer("m_iDirection",2),
                noggi?int(parameters.at("hAlignment")):1,noggi?int(parameters.at("vAlignment")):cube?vertical_alignment:1,
                integer("m_iRightMargin",10),integer("m_iLeftMargin",10),integer("m_iBottomMargin",10),integer("m_iTopMargin",10),
                boolean("m_bHideOnEmpty",true),visible(owner));
            if(integer("m_iDirection",2)!=1) parameters[width_name]=size.width;
            if(integer("m_iDirection",2)!=0) parameters[height_name]=size.height;
            layout_parameters[owner]=std::move(parameters);layout_pose[owner].position=size.position;
            layout_visibility[owner]=size.active;
            result.textbg_changes.push_back({owner,*reference,size.width,size.height,size.position,size.active});
        } catch(const std::exception& e) {result.warnings.push_back(source.containers[owner].name+": "+e.what());}
    }
    for(std::size_t p=0;p<source.function_plugins.size();++p) {
        const auto& plugin=source.function_plugins[p];
        if(plugin.name!="Autofollow" || !plugin.stored_flag || !plugin.container) continue;
        const auto owner=*plugin.container;
        try {
            const auto string_value=[&](const char* name,std::string fallback) {
                for(const auto& v:plugin.parameters) if(v.name==name) {
                    if(const auto* value=std::get_if<std::string>(&v.value)) return *value;
                    throw std::runtime_error("invalid Autofollow string parameter");
                }
                return fallback;
            };
            const auto boolean=[&](const char* name) {
                for(const auto& v:plugin.parameters) if(v.name==name) {
                    if(const auto* value=std::get_if<bool>(&v.value)) return *value;
                    throw std::runtime_error("invalid Autofollow boolean parameter");
                }
                return false;
            };
            if(boolean("ignoreDefOnHide")) throw std::runtime_error("Autofollow stateful hide-distance lifecycle not reconstructed");
            auto which=instance.function_integer(p,"WHICH_CONTAINER").value_or(0);
            if(string_value("PLUGIN_VERSION","1.1")=="1.0") which=boolean("LOOK_FIRST")?1:0;
            std::optional<std::size_t> reference;
            if(which==2) reference=scene::numeric_container_reference(source,string_value("REFER_CONTAINER",""));
            else if(which==0 || which==1) {
                const auto parent=source.containers[owner].parent;
                const auto& siblings=parent?source.containers[*parent].children:source.roots;
                const auto at=std::find(siblings.begin(),siblings.end(),owner);
                if(which==1) {if(parent && !siblings.empty()) reference=siblings.front();}
                else if(at!=siblings.begin() && at!=siblings.end()) reference=*(at-1);
            } else throw std::runtime_error("invalid Autofollow reference mode");
            if(!reference) continue;
            const int axis=instance.function_integer(p,"DIRECTION").value_or(0);
            if(axis<0 || axis>2) throw std::runtime_error("Autofollow coupled-axis branch not reconstructed");
            const char* previous_names[]{"X_PREV_CENTER","Y_PREV_CENTER","Z_PREV_CENTER"};
            const char* local_names[]{"X_LOCAL_CENTER","Y_LOCAL_CENTER","Z_LOCAL_CENTER"};
            const int previous=instance.function_integer(p,previous_names[axis]).value_or(axis?1:0);
            const int local=instance.function_integer(p,local_names[axis]).value_or(axis?1:0);
            const auto ref_bounds=subtree_bounds(*reference);
            const auto own_bounds=subtree_bounds(owner);
            const auto component=[&](scene::Vec3 value){return axis==0?value.x:axis==1?value.y:value.z;};
            const float ref_extent=ref_bounds.any?ref_bounds.high[axis]-ref_bounds.low[axis]:0;
            const float own_extent=own_bounds.any?own_bounds.high[axis]-own_bounds.low[axis]:0;
            const float distance=instance.function_float(p,"DEFAULT_DISTANCE").value_or(0);
            const auto before=layout_pose[owner].position.value_or(scene::Vec3{});
            auto after=before;
            const float position=runtime::autofollow_axis(
                component(layout_pose[*reference].position.value_or(scene::Vec3{})),ref_extent,
                component(layout_pose[*reference].scaling.value_or(scene::Vec3{1,1,1})),own_extent,
                component(layout_pose[owner].scaling.value_or(scene::Vec3{1,1,1})),previous,local,
                boolean("PLUSS"),distance,instance.function_float(p,"MAXIMUM_DISTANCE").value_or(0),
                instance.function_float(p,"PROGRESS").value_or(0));
            if(axis==0) after.x=position;else if(axis==1) after.y=position;else after.z=position;
            layout_pose[owner].position=after;
            result.layout_changes.push_back({owner,*reference,before,after,ref_extent,distance});
        } catch(const std::exception& e) {result.warnings.push_back(source.containers[owner].name+": "+e.what());}
    }
    for(const auto index:selection.measure) {
        try {
            if(index>=source.containers.size()) continue;
            result.measured_parameters[index]=parameters_for(index);
            result.measured_visibility[index]=visible(index);
            const auto bounds=subtree_bounds(index);
            if(bounds.any) result.measured[index]={bounds.low[0],bounds.low[1],bounds.low[2],bounds.high[0],bounds.high[1],bounds.high[2]};
        } catch(const std::exception& e) {result.warnings.push_back(source.containers[index].name+": measurement: "+e.what());}
    }
    for(const auto index:selection.screen_data) {
        try {
            if(index>=source.containers.size()) continue;
            Result::ScreenCorners out;
            const auto& c=source.containers[index];
            out.text=c.geometry_kind==2;
            std::optional<std::array<float,4>> letter;
            if(out.text) {
                // get_screen_data 674790, GEOM_TEXT (type 68): a null font returns false at once; otherwise the box is the 'L' (76)
                // character box {llx,lly,urx,ury} at z 0, in the container's own space, whatever the text says.
                const auto ref=c.text_state?c.text_state->font_reference:std::string{};
                if(null_font(ref)) out.no_font=true;
                else letter=font_character_bbox(resolve_font(ref),76);
            }
            if(!out.no_font) {
                // calculate_bounding_box(include_inactive 0): the subtree box in the container's own space; an empty box is the origin
                detail::Point3 low{},high{};
                if(letter) {low={(*letter)[0],(*letter)[1],0};high={(*letter)[2],(*letter)[3],0};}
                else if(const auto bounds=subtree_bounds(index);bounds.any) {low=bounds.low;high=bounds.high;}
                std::vector<std::size_t> chain;
                for(auto at=std::optional<std::size_t>(index);at;at=source.containers[*at].parent) chain.push_back(*at);
                auto world=identity_matrix;
                for(auto at=chain.rbegin();at!=chain.rend();++at) {
                    if(*at==index) out.parent_world=world;
                    world=step_matrix(world,layout_pose[*at],source.containers[*at].reverse_rotation_order);
                }
                out.projection=sort_projection;
                {
                    const detail::Point3 w{world[12],world[13],world[14]};
                    const auto projected=detail::project_point(sort_projection,w,width,height);
                    const auto& value=projected?*projected:w;
                    out.origin={value[0],value[1],value[2]};
                }
                const std::array<detail::Point3,4> box{{{high[0],high[1],high[2]},{high[0],low[1],high[2]},{low[0],low[1],high[2]},{low[0],high[1],high[2]}}};
                for(unsigned i=0;i<4;++i) {
                    detail::Point3 w{};
                    for(unsigned row=0;row<3;++row) w[row]=world[row]*box[i][0]+world[4+row]*box[i][1]+world[8+row]*box[i][2]+world[12+row];
                    const auto projected=detail::project_point(sort_projection,w,width,height);
                    const auto& value=projected?*projected:w;
                    out.corner[i]={value[0],value[1],value[2]};
                }
            }
            if(const auto* gpu=external_texture(index)) out.texture_size=std::array<unsigned,2>{gpu->width,gpu->height};
            else if(has_image(index)) {
                try {const auto& image=resolve_texture_image(index);if(image.width && image.height) out.texture_size=std::array<unsigned,2>{unsigned(image.width),unsigned(image.height)};}
                catch(const std::exception& e) {result.warnings.push_back(c.name+": screen data texture: "+e.what());}
            }
            result.screen_corners[index]=out;
        } catch(const std::exception& e) {result.warnings.push_back(source.containers[index].name+": screen data: "+e.what());}
    }
    // CONTAINER::get_statistics_local / get_statistics 0058A0E0 / 0058A290 of the subtree of each container in selection.statistics (docs/ARTIST_GL.md): the containers,
    // and the vertices and primitives (draw batches) of the active geometries of the subtree. Geometries whose batches this renderer does not build are not counted:
    // the root is then in `statistics_unsupported` with the reason.
    for(const auto root:selection.statistics) {
        if(root>=source.containers.size()) continue;
        try {
            std::array<int,3> total{0,0,0};
            const auto walk=[&](auto&& self,std::size_t index,const std::array<float,16>& parent_world,bool is_root)->void {
                const auto& c=source.containers[index];
                ++total[0];
                auto world=identity_matrix;
                if(!is_root) world=step_matrix(parent_world,layout_pose[index],c.reverse_rotation_order);
                else {
                    std::vector<std::size_t> ancestors;
                    for(auto at=std::optional<std::size_t>(index);at;at=source.containers[*at].parent) ancestors.push_back(*at);
                    for(auto at=ancestors.rbegin();at!=ancestors.rend();++at) world=step_matrix(world,layout_pose[*at],source.containers[*at].reverse_rotation_order);
                }
                if(visible(index) && c.geometry_active && c.geometry_kind) {
                    std::array<float,16> combined{};
                    for(unsigned col=0;col<4;++col) for(unsigned row=0;row<4;++row)
                        for(unsigned k=0;k<4;++k) combined[col*4+row]+=sort_projection[k*4+row]*world[col*4+k];
                    if(c.geometry_kind==2 && c.text_state) {
                        const auto counted=text_statistics(c,combined);
                        for(unsigned k=0;k<3;++k) total[k]+=counted[k];
                    } else {
                    const auto geometry=prepare_geometry(index,combined);
                    if(!geometry) throw std::runtime_error(c.name+": geometry kind "+std::to_string(*c.geometry_kind)+" has no batches built here");
                    if(!geometry->empty) {
                        // GEOM_IMAGE::Make_geom 0049C1B0: one evBegin(9) quad of 4 vertices in standard[0] (the detail levels above fall back to it, _get_statistics 00589560)
                        if(c.geometry_kind==3) {++total[2];total[1]+=4;}
                        // GeoImage (CGeoImage::BuildGeometry 100020A0): its rows are the triangle strips of the mesh, counted as built (EV_SUBGEOM::get_statistics 004B55A0)
                        else if(geometry->extrusion) {for(const auto& shaded:*geometry->extrusion) {++total[2];total[1]+=int(shaded.primitive.vertices.size());}}
                        else if(geometry->noggi) {++total[2];total[1]+=int(geometry->noggi->vertices.size());}
                        else for(const auto& primitive:geometry->polygon().primitives) {++total[2];total[1]+=int(primitive.vertices.size());}
                    }
                    }
                }
                if(c.geometry_active) for(auto child:c.geometry_children) self(self,child,world,false);
                for(auto child:c.children) self(self,child,world,false);
            };
            walk(walk,root,identity_matrix,true);
            result.statistics[root]=total;
        } catch(const std::exception& e) {result.statistics_unsupported[root]=e.what();}
    }
    if(selection.measure_only) {
        if(perf_debug) std::cerr<<"[perf]   measure_only layout="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-perf_t1).count()<<"ms\n";
        scene_textures.clear();
        try{scene_image_pool.rethrow_pending_error();scene_image_pool.cleanup();}
        catch(const std::exception& error){result.warnings.push_back(std::string("image retirement: ")+error.what());}
        image_textures.sweep();
        return result;
    }
    // WindowMask::calc_container_tracking 694950: project the referenced
    // container's local geometry bounds, not its submitted/visible pixels.
    std::map<const scene::Container::WindowMask*,scene::Container::WindowMask> tracked_masks;
    const auto tracked_mask=[&](const scene::Container::WindowMask* authored)->const scene::Container::WindowMask* {
        if(!authored || !authored->tracking || authored->track_container.empty()) return authored;
        if(auto it=tracked_masks.find(authored);it!=tracked_masks.end()) return &it->second;
        const auto target=scene::numeric_container_reference(source,authored->track_container);
        if(!target) return authored;
        std::vector<std::size_t> chain;
        for(auto owner=target;owner;owner=source.containers[*owner].parent) chain.push_back(*owner);
        std::array<float,16> combined{};
        auto model=identity_matrix;
        for(auto it=chain.rbegin();it!=chain.rend();++it)
            model=step_matrix(model,layout_pose[*it],source.containers[*it].reverse_rotation_order);
        for(unsigned col=0;col<4;++col) for(unsigned row=0;row<4;++row)
            for(unsigned k=0;k<4;++k) combined[col*4+row]+=sort_projection[k*4+row]*model[col*4+k];
        const auto& container=source.containers[*target];
        detail::Point3 low{},high{};
        const auto scale=layout_pose[*target].scaling.value_or(scene::Vec3{1,1,1});
        if(visible(*target) && container.geometry_active && container.geometry_kind && scale.x!=0 && scale.y!=0 && scale.z!=0) {
            if(auto geometry=prepare_geometry(*target,combined)) {low=geometry->low;high=geometry->high;}
            else throw std::runtime_error("tracked window-mask target bounds not reconstructed");
        }
        const auto projected=detail::project_bounds(combined,low,high,width,height,false);
        auto value=*authored;
        value.x=projected.low[0]*100/width;
        value.y=100-projected.high[1]*100/height;
        value.width=(projected.high[0]-projected.low[0])*100/width;
        value.height=(projected.high[1]-projected.low[1])*100/height;
        return &tracked_masks.emplace(authored,std::move(value)).first->second;
    };
    struct DrawItem {
        std::size_t index;
        float alpha;
        std::array<float,4> color;
        const scene::Container* material;
        const scene::Container* texture;
        std::array<float,16> matrix;
        std::optional<PreparedGeometry> geometry;
        std::optional<PreparedText> text;
        unsigned cache_source=0,cache_target=0;
        const scene::Container::WindowMask* window_mask=nullptr;
        std::optional<std::size_t> soft_mask; // owner of the local SoftMask SHADER
        std::optional<std::array<int,4>> soft_mask_rect; // padded window rect x0,y0,x1,y1 (bottom-left origin)
    };
    std::vector<DrawItem> items;
    std::vector<detail::DepthNode> opaque;
    std::vector<std::size_t> cache_sources;
    detail::TransparentLists transparent;
    const unsigned sort_mode=source.zsort==1?0x10002:source.zsort;
    if((sort_mode&0xffff)==3 || (sort_mode&0xffff)==4)
        throw std::runtime_error("opaque state/order-aware sorting not reconstructed");
    // Validate before collection (including scenes with no transparent nodes).
    (void)transparent.flatten(sort_mode);
    const auto is_transparent=[&](const DrawItem& item) {
        const auto& c=source.containers[item.index];
        const auto* expert=instance.resolved_expert(item.index);
        const auto& caps=selection.transparency_capabilities;
        // 577780: mask mode overrides even alpha/text/texture predicates,
        // but only while the actual context is multisampled.
        if(multisampled && expert && expert->transparency_mask(caps.capability2,caps.capability18)) return false;
        // 577780: local_shader -> SHADER::get_is_transparent 477B60, set by
        // SHADER_PLUGIN::execute 478C90 from SoftMask's GET_GEOMETRY_STATUS (always 1).
        if(item.soft_mask) return true;
        const auto* key=instance.resolved_key(item.index);
        if(key && (key->render_mode==2 || key->render_mode==3)) return true; // 577780, KEY +40.
        // 577780 compares inherited container and material alpha separately.
        if(item.alpha<0.99999 || item.color[3]<0.99999) return true;
        if(item.texture) {
            const auto index=std::size_t(item.texture-source.containers.data());
            // GPU camera captures have no CPU image. Classify the actual capture
            // format here or the missing readback drops the whole draw item.
            if(has_image(index) && !absent_created(index) && !missing_pool_image(index)) {
                const auto* gpu=external_texture(index);
                if(detail::alpha_pixel_format(gpu?gpu->format:resolve_texture_image(index).source_format)) return true;
            }
        }
        if(c.geometry_kind==2 && c.text_state) {
            const auto& state=*c.text_state;
            if(global_line_aa || state.text_quality==1 || state.font_style!=-1) return true;
            const bool no_font=null_font(state.font_reference);
            if(state.drop_shadow && ((state.shadow_color && (*state.shadow_color)[3]<0.99999) ||
               (!no_font && state.use_soft_shadow && resolve_font(state.font_reference).has_texture(state.soft_shadow_level)))) return true;
            // get_is_text_property_transparent 577750 reads the loaded text
            // properties; with no font there are no characters to reorder.
            const auto& properties=no_font?state.character_properties:resolved_properties(item.index);
            return std::any_of(properties.begin(),properties.end(),
                               [](const auto& p){return p.use_alpha!=0;});
        }
        // Rectangle::Start enables the vertex-color draw-mode bit. 577780
        // tests that bit, not whether any individual color is translucent.
        if(c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Rectangle"}) {
            const auto& parameters=parameters_for(item.index);
            const auto it=parameters.find("use_vertexcolors");
            if(it!=parameters.end() && it->second!=0) return true;
        }
        // Fade_Rectangle's generate_square always bakes per-vertex alpha (the
        // fade is the entire point of the plugin), so unlike Rectangle's
        // optional bit, 577780's kind-4 vertex-color draw_mode test is always
        // set here -- always route through the transparent pass.
        if(c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Fade_Rectangle"}) return true;
        // 577780's kind-4 tail (57797F..57799D) returns true when
        // GEOMETRY::data (+44, GEOM_PLUGIN) -> plugin (+3C, Plugin*) ->
        // ogl_render (+148, PDB-named; filled from GetProcAddress
        // "PLUGIN_RENDER_OPENGL" in PluginHandler::search_plugins 60AA0B) is
        // non-null. Of the geometry plugins reconstructed here, only these
        // export it (RealFxSmoke.evp, 2DRibbon.evp, 3DBorders.evp, 3DRoads.evp).
        if(c.geometry_kind==4 && c.plugin_names.size()==1) {
            const auto& name=c.plugin_names.front();
            if(name=="RFxSmoke" || name=="2DRibbon" || name=="3DBorder" || name=="3DRoads") return true;
        }
        // Graph.cc's evNewGeom(...,iUseVertexColor!=0) mirrors Rectangle's own
        // optional vertex-color bit exactly (a uniform per-segment color, not
        // Fade_Rectangle's non-uniform fade), gated on its own "use_vertexcolor"
        // (singular) parameter name.
        if(c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Graph"}) {
            const auto& parameters=parameters_for(item.index);
            const auto it=parameters.find("use_vertexcolor");
            if(it!=parameters.end() && it->second!=0) return true;
        }
        // 577780 classifies using GLOBAL AA and the cached outline stream,
        // not effective expert AA. Images are transparent with global AA too.
        // Successful simple extrusion clears outlines; do not use its inputs.
        if(global_line_aa) {
            if(c.geometry_kind==3 || c.geometry_kind==5) return true;
            if(item.geometry && !item.geometry->extrusion &&
               (!item.geometry->polygon().outline_primitives.empty() ||
                (item.geometry->noggi && !item.geometry->noggi->outlines.empty()))) return true;
        }
        return false;
    };
    // Resolve hierarchy-dependent state before submission. A draw item owns
    // its full model matrix, so later queue ordering cannot change inheritance.
    std::vector<std::array<float,16>> modelview_stack; // mirrors the GL stack during collect
    const auto collect=[&](auto&& self,std::size_t index,float inherited_alpha,std::array<float,4> inherited_color,const scene::Container* inherited_material,const scene::Container* inherited_texture,std::size_t list,bool reenable_sort,unsigned parent_source,unsigned parent_target)->void {
        const auto& c=source.containers.at(index);
        // 662EE0/662FB0 temporarily deactivate the dynamic image's owner.
        // Keep that drawing effect pass-local, without mutating authored state.
        if(!visible(index) || selection.excluded_subtree==index) return;
        // 58D990 skips this container AND its descendants when any local
        // scale component is nonpositive; only the next sibling is visited.
        const auto scale=layout_pose[index].scaling.value_or(scene::Vec3{1,1,1});
        if(scale.x<=0 || scale.y<=0 || scale.z<=0) return;
        const auto cache_bits=[](unsigned parent,bool active,const std::optional<std::uint32_t>& layer) {
            if(active && !layer) throw std::runtime_error("active cache mask has no layer record");
            return parent | (active?(*layer&0xff):0);
        };
        const auto cache_source=cache_bits(parent_source,c.cache_source_active,c.cache_source_layer);
        const auto cache_target=cache_bits(parent_target,c.cache_target_active,c.cache_target_layer);
        glPushMatrix();transform(layout_pose[index],c.reverse_rotation_order);
        const float alpha=inherited_alpha*(c.alpha_active?layout_pose[index].alpha.value_or(1):1);
        if(c.alpha_active && c.alpha_animated && std::none_of(c.channels.begin(),c.channels.end(),[](const auto& channel){return channel.property==5;}))
            result.warnings.push_back(c.name+": alpha animation not sampled; using stored alpha");
        const auto* runtime_material=instance.material_override(index); // DataMaterial/DataMaterialIndex edits
        const auto own_material=runtime_material?runtime_material:
            c.material_enabled && c.material_reference?resolve_material(*c.material_reference):&c;
        const auto material=c.material_enabled && own_material->color?own_material:inherited_material;
        const auto resolved_color=material && material->color?*material->color:inherited_color;
        const auto texture=c.texture_active?&c:inherited_texture;
        DrawItem item{index,alpha,resolved_color,material,texture,{}};
        // CVizBorderManager::Render / C3DBorders::OnRenderReal and the street
        // renderer disable GL_TEXTURE_2D before drawing: never textured.
        if(c.geometry_kind==4 && (c.plugin_names==std::vector<std::string>{"3DBorder"} ||
                                  c.plugin_names==std::vector<std::string>{"3DRoads"})) item.texture=nullptr;
        // 58D990: local active mask replaces inherited mask (no rectangle
        // intersection). A non-inheriting mask applies to its owner only and
        // terminates inheritance to descendants.
        for(auto owner=std::optional<std::size_t>(index);owner;owner=source.containers[*owner].parent) {
            const auto& ancestor=source.containers[*owner];
            if(ancestor.window_mask_active && ancestor.window_mask) {
                if(*owner==index || ancestor.window_mask->inherit) item.window_mask=&*instance.window_mask(*owner);
                break;
            }
        }
        // CONTAINER::calculate_local_data 58E8E0: an active own SHADER replaces the
        // parent's local shader (use_shaders = 1 on every unit's VIZ.cfg).
        for(auto owner=std::optional<std::size_t>(index);owner;owner=source.containers[*owner].parent) {
            const auto& ancestor=source.containers[*owner];
            if(ancestor.shader_active && ancestor.shader) {
                if(ancestor.shader->plugin=="SoftMask") item.soft_mask=*owner;
                break;
            }
        }
        item.cache_source=cache_source;item.cache_target=cache_target;
        {
            // The driver's modelview after transform() from the parent's; a
            // hit returns its own earlier result for identical inputs.
            detail::PlacementMatrices::ChildKey key{};
            const auto& parent=modelview_stack.back();
            std::memcpy(key.data(),parent.data(),64);
            const auto& pose=layout_pose[index];
            const auto p=pose.position.value_or(scene::Vec3{}),cc=pose.center.value_or(scene::Vec3{});
            const auto r=pose.rotation.value_or(scene::Vec3{}),s=pose.scaling.value_or(scene::Vec3{1,1,1});
            const float values[12]{p.x,p.y,p.z,r.x,r.y,r.z,s.x,s.y,s.z,cc.x,cc.y,cc.z};
            std::memcpy(key.data()+16,values,48);
            key[28]=c.reverse_rotation_order?1:0;
            auto& memo=context.placement_matrices.children;
            if(auto found=frame_caches?memo.find(key):memo.end();found!=memo.end()) item.matrix=found->second;
            else {
                glGetFloatv(GL_MODELVIEW_MATRIX,item.matrix.data());
                if(frame_caches) {
                    if(memo.size()>=65536) memo.clear();
                    memo.emplace(key,item.matrix);
                }
            }
        }
        modelview_stack.push_back(item.matrix);
        struct PopModelview {std::vector<std::array<float,16>>& stack;~PopModelview(){stack.pop_back();}} pop_modelview{modelview_stack};
        const auto projected=detail::projected_origin_depth(sort_projection,item.matrix);
        const float depth=projected.value_or(0);
        const auto item_index=items.size();
        if(c.geometry_kind && c.geometry_active && alpha>0.0001 && resolved_color[3]>0.0001) {
            try {
                item.window_mask=tracked_mask(item.window_mask);
                if(item.window_mask) {
                    const auto& mask=*item.window_mask;
                    for(float value:{mask.x,mask.y,mask.width,mask.height})
                        if(!std::isfinite(value)||std::abs(value)>100000)
                            throw std::runtime_error("invalid window-mask rectangle");
                    if(mask.width<0||mask.height<0) throw std::runtime_error("negative window-mask size");
                }
                std::array<float,16> combined{};
                for(unsigned col=0;col<4;++col) for(unsigned row=0;row<4;++row)
                    for(unsigned k=0;k<4;++k) combined[col*4+row]+=sort_projection[k*4+row]*item.matrix[col*4+k];
                auto collect_start=std::chrono::steady_clock::now();
                const auto collect_lap=[&](const char* name) {
                    if(!perf_debug) return;
                    const auto now=std::chrono::steady_clock::now();
                    perf_geometry[name]+=std::chrono::duration<double,std::milli>(now-collect_start).count();
                    collect_start=now;
                };
                item.geometry=prepare_geometry(index,combined);
                collect_lap("collect:geometry");
                if(c.geometry_kind==2 && c.text_state)
                    item.text=prepare_text(c,material,texture,combined);
                collect_lap("collect:text");
                const auto origin=detail::project_point(combined,{},width,height);
                const bool origin_inside=origin && (*origin)[0]>=0 && (*origin)[0]<=width && (*origin)[1]>=0 && (*origin)[1]<=height;
                bool visible=!(item.geometry && item.geometry->empty);
                if(visible && source.culling && !origin_inside) {
                    if(item.geometry) visible=detail::project_bounds(combined,item.geometry->low,item.geometry->high,width,height,false).visible;
                    else if(item.text && item.text->bounds)
                        visible=detail::project_bounds(combined,item.text->bounds->first,item.text->bounds->second,width,height,false).visible;
                    else result.warnings.push_back(c.name+": projected bounds for this geometry path pending; retaining submission");
                }
                collect_lap("collect:bounds");
                if(item.soft_mask) {
                    // A padded screen rectangle for the mask's readback. Unknown or
                    // W-crossing bounds, and text with a drop shadow, use the frame.
                    std::optional<detail::ProjectedBounds> bounds;
                    if(item.geometry && !item.geometry->empty)
                        bounds=detail::project_bounds(combined,item.geometry->low,item.geometry->high,width,height,false);
                    else if(item.text && item.text->bounds && !(c.text_state && c.text_state->drop_shadow))
                        bounds=detail::project_bounds(combined,item.text->bounds->first,item.text->bounds->second,width,height,false);
                    if(bounds && bounds->failed_corners==0) {
                        constexpr float pad=16;
                        const auto clampi=[](float v,int hi){return int(std::clamp(v,0.0f,float(hi)));};
                        item.soft_mask_rect=std::array<int,4>{clampi(std::floor(bounds->low[0]-pad),int(width)),
                            clampi(std::floor(bounds->low[1]-pad),int(height)),clampi(std::ceil(bounds->high[0]+pad),int(width)),
                            clampi(std::ceil(bounds->high[1]+pad),int(height))};
                    }
                }
                if(visible) {
                    // CONTAINER::_calculate_zsort 58CD90 (+58D797): mark the
                    // resolved dynamic image before later draw dispatch.
                    const bool projection_known=origin_inside || !source.culling || item.geometry ||
                        (item.text && item.text->bounds);
                    if(texture && projection_known) {
                        const auto owner=static_cast<std::size_t>(texture-source.containers.data());
                        if(!primary_attached(owner) &&
                           std::any_of(instance.dynamic_images().begin(),instance.dynamic_images().end(),
                               [&](const auto& image){return image.owner()==owner;})) {
                            if(std::find(result.visible_dynamic_images.begin(),result.visible_dynamic_images.end(),owner)==
                               result.visible_dynamic_images.end()) result.visible_dynamic_images.push_back(owner);
                        }
                    }
                    if(cache_source) cache_sources.push_back(item_index);
                    else if(is_transparent(item)) transparent.add(list,item_index,depth);
                    else opaque.push_back({item_index,depth});
                }
                collect_lap("collect:classify");
            } catch(const std::exception& e) {++result.skipped;result.warnings.push_back(c.name+": "+e.what());}
        }
        items.push_back(std::move(item));
        // A group geometry (GEOMETRY::tree) is this container's own geometry:
        // drawn in its context and list, before descendants get their list.
        if(c.geometry_active)
            for(auto root:c.geometry_children) self(self,root,alpha,resolved_color,material,texture,list,reenable_sort,cache_source,cache_target);
        // 58D990 inserts OWN geometry before pushing a list for descendants.
        // A priority child stays in authored order; only its descendants get
        // the re-enabled sorting list. Opaque nodes never enter these lists.
        auto child_list=list;
        if(!c.children.empty()) {
            if(c.priority_active) child_list=transparent.push(list,depth,false);
            else if(reenable_sort) child_list=transparent.push(list,0,true);
        }
        for(auto child:c.children) self(self,child,alpha,resolved_color,material,texture,child_list,c.priority_active,cache_source,cache_target);
        glPopMatrix();
    };
    {
        // RFxSmoke's PLUGIN_NEW_GEOM steps its simulation once per field
        // (10001930 returns the field period when the retrace counter moves).
        // A still at scene time t replays that history: each emitter's
        // preroll_fields at initialization, in container order, then
        // floor(t*fields/s)+1 live fields interleaved across emitters, all on
        // one CRT rand() stream (other plugins' rand() calls are not modeled).
        namespace rfx=runtime::rfx_smoke;
        const auto multiply=[](const std::array<float,16>& a,const std::array<float,16>& b) {
            std::array<float,16> out{};
            for(int col=0;col<4;++col) for(int row=0;row<4;++row) for(int k=0;k<4;++k)
                out[col*4+row]+=a[k*4+row]*b[col*4+k];
            return out;
        };
        const auto rotation=[](float degrees,int axis) {
            std::array<float,16> m{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
            const auto radians=double(degrees)*std::numbers::pi/180.0;
            const auto c=float(std::cos(radians)),s=float(std::sin(radians));
            const int a=(axis+1)%3,b=(axis+2)%3;
            m[a*4+a]=c;m[a*4+b]=s;m[b*4+a]=-s;m[b*4+b]=c;
            return m;
        };
        const auto affine=[](scene::Vec3 v,bool translation) {
            std::array<float,16> m{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
            if(translation) {m[12]=v.x;m[13]=v.y;m[14]=v.z;}
            else {m[0]=v.x;m[5]=v.y;m[10]=v.z;}
            return m;
        };
        rfx::RandomState random=1; // MSVC CRT initial state.
        std::vector<std::size_t> order;
        std::string rfx_key; // bit-exact simulation inputs, for cross-frame continuation
        const auto key_float=[&](float v){rfx_key+=std::to_string(std::bit_cast<std::uint32_t>(v));rfx_key+=',';};
        for(std::size_t index=0;index<source.containers.size();++index) {
            const auto& c=source.containers[index];
            if(!is_rfx_smoke(c) || !c.geometry_active) continue;
            std::vector<std::size_t> chain;
            bool drawn=true;
            for(auto at=std::optional<std::size_t>(index);at;at=source.containers[*at].parent) {
                const auto scale=layout_pose[*at].scaling.value_or(scene::Vec3{1,1,1});
                if(!visible(*at) || scale.x<=0 || scale.y<=0 || scale.z<=0) drawn=false;
                chain.push_back(*at);
            }
            if(!drawn) continue;
            RfxEmitter emitter;
            emitter.world={1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
            for(auto at=chain.rbegin();at!=chain.rend();++at) {
                const auto& pose=layout_pose[*at];
                const auto s=pose.scaling.value_or(scene::Vec3{1,1,1});
                const auto r=pose.rotation.value_or(scene::Vec3{});
                emitter.world=multiply(emitter.world,affine(pose.position.value_or(scene::Vec3{}),true));
                if(source.containers[*at].reverse_rotation_order)
                    for(auto step:{std::pair{r.z,2},std::pair{r.y,1},std::pair{r.x,0}}) emitter.world=multiply(emitter.world,rotation(step.first,step.second));
                else
                    for(auto step:{std::pair{r.x,0},std::pair{r.y,1},std::pair{r.z,2}}) emitter.world=multiply(emitter.world,rotation(step.first,step.second));
                emitter.world=multiply(emitter.world,affine(s,false));
                emitter.world=multiply(emitter.world,affine(pose.center.value_or(scene::Vec3{}),true));
                emitter.absolute_scaling={emitter.absolute_scaling[0]*s.x,emitter.absolute_scaling[1]*s.y,
                                          emitter.absolute_scaling[2]*s.z};
            }
            rfx_key+="#"+std::to_string(index)+":";
            for(const auto& [name,value]:parameters_for(index)) {rfx_key+=name;rfx_key+='=';key_float(value);}
            try {
                emitter.parameters=rfx::emitter_parameters(parameters_for(index),
                    [&](const std::string& name){
                        auto value=instance.geometry_string(index,name);
                        rfx_key+="s:"+name+"="+(value?"1"+*value:std::string("0"))+"|";
                        return value;
                    });
                rfx::require_supported(emitter.parameters);
                emitter.curves=rfx::bake_curves(emitter.parameters);
            } catch(const std::exception& e) {emitter.error=e.what();}
            rfx_key+="e:"+emitter.error+"|";
            rfx_emitters.emplace(index,std::move(emitter));
            if(rfx_emitters.at(index).error.empty()) order.push_back(index);
        }
        if(!rfx_emitters.empty()) rfx_billboard=rfx::billboard_matrix(camera.pan,camera.tilt,view);
        std::map<std::size_t,rfx::FieldContext> fields;
        for(const auto index:order) {
            auto& emitter=rfx_emitters.at(index);
            rfx::FieldContext field;
            // sub_10001930: __api__everest_get_refreshrate, the output's refresh period, once per retrace.
            field.dt=instance.field_period();
            field.absolute_scaling=emitter.absolute_scaling;
            // this+456 (absolute rotation, then scaling) as the world 3x3.
            for(int col=0;col<3;++col) for(int row=0;row<3;++row)
                field.follow_path_basis[col*3+row]=emitter.world[col*4+row];
            fields.emplace(index,field);
        }
        const auto step=[&](std::size_t index) {
            auto& emitter=rfx_emitters.at(index);
            try {rfx::simulate_field(emitter.state,emitter.parameters,emitter.curves,fields.at(index),random);}
            catch(const std::exception& e) {emitter.error=e.what();}
        };
        for(const auto index:order) {
            const auto& field=fields.at(index);
            rfx_key+="f"+std::to_string(index)+":";
            for(auto v:field.absolute_scaling) key_float(v);
            for(auto v:field.follow_path_basis) key_float(v);
            rfx_key+=std::to_string(std::bit_cast<std::uint64_t>(field.dt))+"|";
        }
        // On air the plugin runs once per engine field; offline stills replay from the seek time.
        const auto live=instance.field_ticks()>0?std::int64_t(instance.field_ticks())
            :std::int64_t(std::floor(std::max(0.0,instance.time())/instance.field_period()))+1;
        // Replaying from field zero every frame is O(scene time). The joint
        // step sequence is deterministic, so a cached history with identical
        // inputs and no more live fields continues to exactly the same state.
        auto* history=derived && !order.empty()?&derived->rfx[reinterpret_cast<std::uintptr_t>(&instance)]:nullptr;
        std::int64_t done=0;
        if(history && history->key==rfx_key && history->fields>=0 && history->fields<=live) {
            for(const auto& [index,saved]:history->emitters) {
                auto& emitter=rfx_emitters.at(index);
                emitter.state=saved.first;emitter.error=saved.second;
            }
            random=history->random;done=history->fields;
        } else {
            for(const auto index:order)
                for(std::int32_t k=0;k<rfx_emitters.at(index).parameters.preroll_fields;++k) step(index);
        }
        for(std::int64_t k=done;k<live;++k) for(const auto index:order) step(index);
        if(history) {
            history->key=rfx_key;history->fields=live;history->random=random;history->emitters.clear();
            for(const auto index:order) {
                const auto& emitter=rfx_emitters.at(index);
                history->emitters.emplace(index,std::make_pair(emitter.state,emitter.error));
            }
        }
    }
    perf_mark("layout+sim");
    // The modelview is the identity loaded at frame start: every earlier
    // push is popped, so collect's root parent needs no query.
    modelview_stack.assign(1,identity_matrix);
    for(auto root:source.roots) collect(collect,root,1,{1,1,1,1},nullptr,nullptr,detail::TransparentLists::root,false,0,0);
    perf_mark("collect");
    if(key_output) for(const auto& item:items) {
        const auto* key=instance.resolved_key(item.index);
        if(key && key->draw_key) {
            if(key->has_animation) throw std::runtime_error("animated key output not reconstructed");
            if(!key->automatic_alpha && !std::isfinite(key->alpha)) throw std::runtime_error("nonfinite key alpha");
        }
    }
    // Background prewarm: geometry/text/map-overlay collection is done; skip
    // GL draw/readback so the worker does not compete with the on-air frame.
    if(prewarm_geometry_only) return result;
    const auto combines_transparent_key=[&](const DrawItem& item) {
        const auto* key=instance.resolved_key(item.index);
        const auto* expert=instance.resolved_expert(item.index);
        // 5AA0D5 and 5AA548: compare signed mode categories, not exact
        // blend equations. No expert bypasses that comparison entirely.
        return separate_key && key && key->draw_rgb && key->draw_key &&
               (constant_key || key->automatic_alpha) &&
               (!expert || ((std::bit_cast<std::int32_t>(expert->render_mode)<2)==
                            (std::bit_cast<std::int32_t>(key->render_mode)<2)));
    };
    // Original EV_SUBGEOM emits short-domain texture attributes only when
    // present. Keep that current attribute independently of CPU-mapped UVs.
    std::array<double,2> raw_texture_coord{};
    const auto draw=[&](const DrawItem& item,bool cache_pass=false,bool transparent_pass=false,bool key_pass=false,bool key_material_pass=false) {
        const auto index=item.index;
        const auto& c=source.containers.at(index);
        struct DrawPerf {
            std::map<std::string,double>* totals;std::string name;std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
            ~DrawPerf(){if(totals) (*totals)[name]+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();}
        } draw_perf{perf_debug?&perf_geometry:nullptr,
                    "draw:"+(c.plugin_names.empty()?"kind"+std::to_string(c.geometry_kind.value_or(-1)):c.plugin_names.front())};
        // Diagnostic only: skip one named container, e.g. to expose geometry an
        // opaque sibling would hide when verifying renderer changes.
        if(const char* hidden=std::getenv("VIDELICET_DEBUG_HIDE_CONTAINER"); hidden && c.name==hidden) return;
        if(const char* hidden=std::getenv("VIDELICET_DEBUG_HIDE_INDEX")) {  // comma list of container indices
            const std::string list=std::string(",")+hidden+",";
            if(list.find(","+std::to_string(index)+",")!=std::string::npos) return;
        }
        const auto* expert=instance.resolved_expert(index);
        const auto* key=instance.resolved_key(index);
        // Editor::draw_scene skips RGB-disabled keys in ordinary color lists,
        // not in its cache-source or separate key passes.
        if(!cache_pass && !key_pass && key && !key->draw_rgb) return;
        const bool allow_contour_blend=key_pass || !transparent_pass || !key || !key->alpha_as_key_only;
        // CONTAINER::draw 585330 returns before geometry for zero line width,
        // even when neither wireframe nor outline is selected. Not a subtree gate.
        if(expert && expert->wireframe_width==0) return;
        // SHADER::PreRenderOpenGL 477C80 binds SoftMask.frag around CONTAINER::draw:
        // gl_FragColor = (fixed-function colour) with alpha *= final_alpha. With
        // the alpha-linear blends of every pass, that equals lerp(before, after,
        // final_alpha) per pixel; alpha test GREATER 0 discards final_alpha==0
        // fragments, so their depth writes are undone too.
        struct SoftMaskScope {
            int width=0,height=0;bool active=false,alpha_test=false;
            int x0=0,y0=0,rw=0,rh=0; // the region read back and blended
            decltype(context.driver.get()) driver=nullptr; // multisampled: colour via a resolve, depth not restorable
            detail::SoftMaskUniforms uniforms;
            std::vector<std::uint8_t> before;std::vector<float> depth_before;
            void read(std::vector<std::uint8_t>& rgba,std::vector<float>& depth) const {
                glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);glPixelStorei(GL_PACK_ALIGNMENT,4);
                glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
                rgba.resize(std::size_t(rw)*rh*4);depth.resize(std::size_t(rw)*rh);
                if(driver) {
                    driver->resolve_for_read(x0,y0,rw,rh);
                    glPixelStorei(GL_PACK_ALIGNMENT,4);
                    glReadPixels(x0,y0,rw,rh,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
                    driver->end_read();
                } else {
                    glReadPixels(x0,y0,rw,rh,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
                    glReadPixels(x0,y0,rw,rh,GL_DEPTH_COMPONENT,GL_FLOAT,depth.data());
                }
                glPopClientAttrib();
            }
            ~SoftMaskScope() {
                if(!active) return;
                std::vector<std::uint8_t> after;std::vector<float> depth_after;read(after,depth_after);
                bool depth_changed=false;
                if(driver) {
                    const __m128 half=_mm_set1_ps(0.5f);
                    const __m128i zero=_mm_setzero_si128();
                    for(int y=0;y<rh;++y) {
                        int x=0;
                        for(;x+4<=rw;x+=4) {
                            float mv[4];
                            _mm_storeu_ps(mv,soft_mask_alpha4(uniforms,float(x0+x),float(y0+y)));
                            const std::size_t at=(std::size_t(y)*rw+x)*4;
                            const __m128i b8=_mm_loadu_si128(reinterpret_cast<const __m128i*>(before.data()+at));
                            const __m128i a8=_mm_loadu_si128(reinterpret_cast<const __m128i*>(after.data()+at));
                            const __m128i blo=_mm_unpacklo_epi8(b8,zero),bhi=_mm_unpackhi_epi8(b8,zero);
                            const __m128i alo=_mm_unpacklo_epi8(a8,zero),ahi=_mm_unpackhi_epi8(a8,zero);
                            const __m128i b0=_mm_unpacklo_epi16(blo,zero),b1=_mm_unpackhi_epi16(blo,zero);
                            const __m128i b2=_mm_unpacklo_epi16(bhi,zero),b3=_mm_unpackhi_epi16(bhi,zero);
                            const __m128i a0=_mm_unpacklo_epi16(alo,zero),a1=_mm_unpackhi_epi16(alo,zero);
                            const __m128i a2=_mm_unpacklo_epi16(ahi,zero),a3=_mm_unpackhi_epi16(ahi,zero);
                            const auto blend=[&](__m128i bv,__m128i av,float m) {
                                const __m128 bf=_mm_cvtepi32_ps(bv),af=_mm_cvtepi32_ps(av);
                                const __m128 value=_mm_add_ps(bf,_mm_mul_ps(_mm_sub_ps(af,bf),_mm_set1_ps(m)));
                                return _mm_cvttps_epi32(_mm_add_ps(value,half));
                            };
                            const __m128i r0=blend(b0,a0,mv[0]),r1=blend(b1,a1,mv[1]);
                            const __m128i r2=blend(b2,a2,mv[2]),r3=blend(b3,a3,mv[3]);
                            const __m128i out=_mm_packus_epi16(_mm_packs_epi32(r0,r1),_mm_packs_epi32(r2,r3));
                            _mm_storeu_si128(reinterpret_cast<__m128i*>(after.data()+at),out);
                        }
                        for(;x<rw;++x) {
                            const std::size_t at=std::size_t(y)*rw+x;
                            const float m=detail::soft_mask_alpha(uniforms,float(x0+x)+0.5f,float(y0+y)+0.5f);
                            for(unsigned k=0;k<4;++k) {
                                const float b=before[at*4+k],a=after[at*4+k];
                                after[at*4+k]=std::uint8_t(static_cast<int>(b+(a-b)*m+0.5f));
                            }
                        }
                    }
                } else for(int y=0;y<rh;++y) for(int x=0;x<rw;++x) {
                    const std::size_t at=std::size_t(y)*rw+x;
                    const float m=detail::soft_mask_alpha(uniforms,float(x0+x)+0.5f,float(y0+y)+0.5f);
                    for(unsigned k=0;k<4;++k) {
                        const float b=before[at*4+k],a=after[at*4+k];
                        after[at*4+k]=std::uint8_t(std::lround(b+(a-b)*m));
                    }
                    if(alpha_test && m<=0.0f && depth_after[at]!=depth_before[at]) {depth_after[at]=depth_before[at];depth_changed=true;}
                }
                glPushAttrib(GL_ALL_ATTRIB_BITS);glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
                glPixelStorei(GL_UNPACK_ALIGNMENT,4);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
                glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
                glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
                glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
                glViewport(0,0,width,height);glPixelZoom(1,1);
                for(const GLenum cap:{GL_BLEND,GL_ALPHA_TEST,GL_DEPTH_TEST,GL_STENCIL_TEST,GL_SCISSOR_TEST,
                                      GL_TEXTURE_1D,GL_TEXTURE_2D,GL_FOG,GL_LIGHTING,GL_DITHER}) glDisable(cap);
                glRasterPos2f(2.0f*float(x0)/float(width)-1.0f,2.0f*float(y0)/float(height)-1.0f);
                glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
                glDrawPixels(rw,rh,GL_RGBA,GL_UNSIGNED_BYTE,after.data());
                if(depth_changed) {
                    glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
                    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_ALWAYS);glDepthMask(GL_TRUE);
                    glDrawPixels(rw,rh,GL_DEPTH_COMPONENT,GL_FLOAT,depth_after.data());
                }
                glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopMatrix();
                glPopClientAttrib();glPopAttrib();
            }
        } soft_mask_scope;
        if(item.soft_mask && !cache_pass) {
            const auto& shader=*source.containers[*item.soft_mask].shader;
            const auto flag=[&](const char* name){const auto f=shader.bools.find(name);return f!=shader.bools.end() && f->second;};
            auto& scope=soft_mask_scope;
            scope.width=width;scope.height=height;
            scope.uniforms=detail::soft_mask_uniforms(instance.shader_floats(*item.soft_mask),
                flag("Invert"),flag("MirrorGradient"),width,height);
            // Rendering-cost bound, not a Viz behaviour: only the object's padded
            // screen rectangle can change; the whole frame when it is unknown.
            const auto rect=item.soft_mask_rect.value_or(std::array<int,4>{0,0,int(width),int(height)});
            scope.x0=rect[0];scope.y0=rect[1];scope.rw=rect[2]-rect[0];scope.rh=rect[3]-rect[1];
            // final_alpha is 1 throughout when every corner lies on the open side
            // of the edge (a half-plane, so convex): then the draw is unchanged.
            const auto& u=scope.uniforms;
            bool unchanged=!u.invert && !u.mirror;
            for(const auto [cx,cy]:{std::pair{rect[0],rect[1]},std::pair{rect[2],rect[1]},std::pair{rect[0],rect[3]},std::pair{rect[2],rect[3]}})
                unchanged=unchanged && (float(cx)-u.center_x)*u.direction_y+(float(cy)-u.center_y)*u.direction_x>0.0f;
            if(scope.rw>0 && scope.rh>0 && !unchanged) {
                if(context.driver && context.driver->multisampled()) scope.driver=context.driver.get();
                scope.alpha_test=glIsEnabled(GL_ALPHA_TEST);
                scope.read(scope.before,scope.depth_before);
                scope.active=true;
            }
        }
        // CONTAINER::draw 585330: viewport-relative top-left percentages,
        // truncation toward zero, with the scissor state restored after drawing.
        glPushAttrib(GL_SCISSOR_BIT);
        if(item.window_mask) {
            const auto& mask=*item.window_mask;
            glScissor(int(float(width)*mask.x/100.0f),
                      int(float(height)*((100.0f-mask.y)-mask.height)/100.0f),
                      int(float(width)*mask.width/100.0f),int(float(height)*mask.height/100.0f));
        }
        // CONTAINER::draw 585330, EXPERT +40: ordinary color passes write
        // depth unless explicitly disabled. System +20 forces writes during
        // picking, which this offscreen renderer does not execute. Set per
        // object, including the no-expert case; retain depth testing itself.
        glDepthMask(!expert || expert->zbuffer_draw ? GL_TRUE : GL_FALSE);
        // RFxSmoke 10005C50: disable_depth masks depth writes around its draw.
        if(is_rfx_smoke(c)) if(auto e=rfx_emitters.find(index);e!=rfx_emitters.end() && e->second.parameters.disable_depth)
            glDepthMask(GL_FALSE);
        // 585330: mirror changes front winding, not the object transform.
        // The no-expert branch uses param_4 (cache pass permits backfaces);
        // an actual expert instead uses its own backside flag. Projector
        // drawing has a separate global override, not part of these passes.
        glFrontFace(expert && expert->mirror!=0 ? GL_CW : GL_CCW);
        glCullFace(GL_BACK);
        if(expert ? expert->backside : cache_pass) glDisable(GL_CULL_FACE);
        else glEnable(GL_CULL_FACE);
        // 5854FC forces one-sided lighting when culling is enabled; 585628
        // uses +3B only on the bypass branch. No expert always resets it.
        glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,expert && expert->backside && expert->twosided_lighting);
        const float alpha=item.alpha;
        auto resolved_color=item.color;
        const auto material=item.material,texture=item.texture;
        const bool key_material=key_pass || key_material_pass;
        // 583660: capability 4 retains material lighting and MULTIPLIES
        // material alpha by manual key; without it, manual key replaces
        // material alpha. Local alpha and texture modulation remain separate.
        if(key_material) {
            if(!separate_key) {
                const float rgb=material?0.0f:1.0f;
                resolved_color[0]=resolved_color[1]=resolved_color[2]=rgb;
            }
            if(key && !key->automatic_alpha)
                resolved_color[3]=separate_key?resolved_color[3]*key->alpha:key->alpha;
        }
        // 585330: source+target keeps the source pass comparison; target-only
        // tests selected bits against zero. Ordinary unmasked nodes disable it.
        if(item.cache_source || item.cache_target) {
            glEnable(GL_STENCIL_TEST);
            if(!item.cache_source) glStencilFunc(GL_EQUAL,0,item.cache_target & (source.enable_shadows?0x3f:0xff));
        } else glDisable(GL_STENCIL_TEST);
        glPushMatrix();glLoadMatrixf(item.matrix.data());
        // Sphere-mapped draws use camera-space eye positions (docs/SPHERE_MAP_EYE_SPACE.md).
        struct SphereSpaceRestore {
            GLfloat saved_projection[16];bool active=false;const std::function<void()>& place_lights;
            ~SphereSpaceRestore() {
                if(!active) return;
                glMatrixMode(GL_PROJECTION);glLoadMatrixf(saved_projection);
                glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();place_lights();glPopMatrix();
            }
        } sphere_space_restore{{},false,place_lights_fn};
        const bool rectangle=c.geometry_kind==4 && c.plugin_names.size()==1 && c.plugin_names[0]=="Rectangle";
        const bool picture=c.geometry_kind==3;
        const bool text=c.geometry_kind==2 && c.text_state.has_value();
        const bool noggi=c.geometry_kind==4 && c.plugin_names.size()==1 && c.plugin_names[0]=="Noggi";
        const bool polygon=c.geometry_kind==6 && c.polygon.has_value();
        const bool ring=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Ring"};
        const bool circle=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Circle"};
        const bool ribbon=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"2DRibbon"};
        const bool nquad=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Nquad"};
        const bool arrow=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Arrow"};
        const bool fade_rectangle=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Fade_Rectangle"};
        const bool graph=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Graph"};
        const bool geoimage=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"GeoImage"};
        const bool cylinder=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Cylinder"};
        const bool sphere=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Sphere"};
        const bool cube=c.geometry_kind==4 && c.plugin_names==std::vector<std::string>{"Cube"};
        const bool rfx_smoke=is_rfx_smoke(c);
        const bool map_line=c.geometry_kind==4 && (c.plugin_names==std::vector<std::string>{"3DBorder"} ||
                                                   c.plugin_names==std::vector<std::string>{"3DRoads"});
        const auto parameter=[&](const std::string& name,float fallback) {
            const auto& parameters=parameters_for(item.index);
            auto i=parameters.find(name);return i==parameters.end()?fallback:i->second;
        };
        bool supported=picture || rectangle || noggi || text || polygon || ring || circle || ribbon || nquad || arrow || fade_rectangle || geoimage || cylinder || sphere || cube || graph || rfx_smoke || map_line;
        // CONTAINER::draw 585330 tests geometry_active AND m_bDrawGeometryActive;
        // Mute.evp (m_iMute 0 = "Off") clears the latter. Bounds and children are unaffected.
        const bool drawable=c.geometry_active && !geometry_muted[index] && alpha>0.0001 && item.color[3]>0.0001;
        if(selection.trace_mask_submissions && supported && drawable) {
            Result::MaskSubmission state;
            state.container=index;state.cache_pass=cache_pass;
            state.source=item.cache_source;state.target=item.cache_target;
            state.inherited_alpha=alpha;state.material_alpha=resolved_color[3];
            state.stencil_enabled=glIsEnabled(GL_STENCIL_TEST)!=0;
            state.scissor_enabled=glIsEnabled(GL_SCISSOR_TEST)!=0;
            state.alpha_test=glIsEnabled(GL_ALPHA_TEST)!=0;
            glGetIntegerv(GL_STENCIL_FUNC,&state.stencil_function);
            glGetIntegerv(GL_STENCIL_REF,&state.stencil_reference);
            glGetIntegerv(GL_STENCIL_VALUE_MASK,&state.stencil_compare_mask);
            glGetIntegerv(GL_STENCIL_WRITEMASK,&state.stencil_write_mask);
            glGetIntegerv(GL_STENCIL_FAIL,&state.stencil_operations[0]);
            glGetIntegerv(GL_STENCIL_PASS_DEPTH_FAIL,&state.stencil_operations[1]);
            glGetIntegerv(GL_STENCIL_PASS_DEPTH_PASS,&state.stencil_operations[2]);
            glGetIntegerv(GL_SCISSOR_BOX,state.scissor.data());
            glGetFloatv(GL_MODELVIEW_MATRIX,state.modelview.data());
            result.mask_submissions.push_back(state);
        }
        if(supported && drawable) {
            try {
                if(transparent_pass) {
                    // Editor::draw_scene 5AA07D: ordinary transparent COLOR
                    // pass. Render mode neither reclassifies opaque objects
                    // nor changes the cache-source pass. Eligible key alpha
                    // shares the equation with independently selected factors.
                    const auto mode=expert?expert->render_mode:1;
                    GLenum src=GL_SRC_ALPHA,dst=GL_ONE_MINUS_SRC_ALPHA,equation=0x8006;
                    switch(mode) {
                        case 0: dst=GL_ONE;break;
                        case 1: break;
                        case 2: dst=GL_ONE;equation=0x800b;break;
                        case 3: dst=GL_ONE;equation=0x800a;break;
                        case 4: src=GL_ZERO;dst=GL_SRC_COLOR;break;
                        case 5: src=GL_ZERO;dst=GL_ONE_MINUS_SRC_COLOR;break;
                        default: throw std::runtime_error("unsupported expert render mode "+std::to_string(mode));
                    }
                    // OCS_Context::glBlendEquationEXT 6BEAD0 intentionally
                    // does nothing without its optional entry point.
                    if(blend_equation) blend_equation(equation);
                    const bool combined=combines_transparent_key(item);
                    if(combined) {
                        if(key->render_mode>4) throw std::runtime_error("unsupported key render mode "+std::to_string(key->render_mode));
                        GLenum sa=GL_ONE,da=GL_ONE;
                        if(key->automatic_alpha) {
                            if(key->render_mode==1) {sa=GL_SRC_ALPHA;da=GL_ONE_MINUS_SRC_ALPHA;}
                            if(key->render_mode==4) da=GL_ONE_MINUS_SRC_ALPHA;
                        } else {
                            blend_color(1,1,1,key->alpha);
                            sa=0x8003; // CONSTANT_ALPHA, not replacement fragment alpha.
                            if(key->render_mode==1) da=0x8004;
                        }
                        blend_separate(src,dst,sa,da);
                        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
                    } else if(!key_output && mode!=2 && mode!=3) {
                        // Preshaped-key colour pass (default on-air): ordinary
                        // additive transparent draws accumulate destination alpha
                        // ONE,ONE, so transparent scenes/content reach alpha 255.
                        // Subtract/reverse-subtract RGB equations stay off alpha.
                        blend_separate(src,dst,GL_ONE,GL_ONE);
                        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
                    } else {
                        // Explicit key profiles / subtract modes: write RGB only;
                        // the colour mask keeps alpha unchanged and the subtract
                        // equation cannot reduce destination alpha.
                        glBlendFunc(src,dst);
                        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
                    }
                    // 5AA223: alpha-as-key-only disables color blending. The
                    // same flag becomes CONTAINER::draw param_8 for contour AA.
                    if(key && key->alpha_as_key_only) glDisable(GL_BLEND);else glEnable(GL_BLEND);
                }
                const auto shade_model=expert?expert->shade_model:GL_SMOOTH;
                if(shade_model!=GL_SMOOTH && shade_model!=GL_FLAT)
                    throw std::runtime_error("unsupported expert shade model "+std::to_string(shade_model));
                glShadeModel(shade_model); // 58564A; no-expert 585736 restores smooth.
                const auto& caps=selection.transparency_capabilities;
                const bool mask=expert && expert->transparency_mask(caps.capability2,caps.capability18);
                // 5855D3: mask enables blending and sample alpha-to-coverage.
                // Other/default experts disable coverage, not depth testing.
                if(mask) glEnable(GL_BLEND);
                if(context.driver) {if(mask) glEnable(0x809e);else glDisable(0x809e);}
                // 585512: +50 chooses SINGLE_COLOR (81F9) or SEPARATE_SPECULAR
                // (81FA). 5856C5 restores SINGLE_COLOR without an expert.
                if(separate_specular_supported)
                    glLightModeli(0x81f8,expert && expert->separate_specular ? 0x81fa : 0x81f9);
                else if(expert && expert->separate_specular)
                    throw std::runtime_error("separate specular color unsupported by render backend");
                const auto* polygon_mesh=item.geometry?&item.geometry->polygon():nullptr;
                const auto* extrusion_mesh=item.geometry && item.geometry->extrusion?&*item.geometry->extrusion:nullptr;
                const PreparedText empty_text;
                const auto& prepared_text=item.text?*item.text:empty_text;
                const auto& text_draws=prepared_text.draws;
                const auto& shadow_draws=prepared_text.shadows;
                const auto atlas=prepared_text.atlas,shadow_atlas=prepared_text.shadow_atlas;
                const auto& face_sampling=prepared_text.face_sampling;
                const auto& shadow_sampling=prepared_text.shadow_sampling;
                GLuint atlas_texture=0,shadow_atlas_texture=0;
                if(text) {
                    const auto& state=*c.text_state;
                    const auto& ref=state.font_reference;
                    const auto upload_atlas=[&](const Font::Atlas* selected,int slot) -> GLuint {
                        if(!selected) return 0;
                        const auto key=std::make_pair(ref,slot);
                        auto texture_it=font_textures.find(key);
                        if(texture_it==font_textures.end()) {
                            const GLint maximum=context.max_texture_size;
                            if(selected->width>unsigned(maximum) || selected->height>unsigned(maximum) ||
                               (!context.driver && ((selected->width&(selected->width-1)) || (selected->height&(selected->height-1)))))
                                throw std::runtime_error("font atlas exceeds backend size/layout limits");
                            // Fonts use ordinary PICTURE/TEXTURE manager ownership
                            // (482180, font load setup, CONTAINER draw -> TEXTURE::draw).
                            const auto before=image_textures.allocated_bytes();
                            const auto font_start=std::chrono::steady_clock::now();
                            struct FontPerf {std::map<std::string,double>* t;std::chrono::steady_clock::time_point s;
                                ~FontPerf(){if(t) (*t)["tex:font"]+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-s).count();}}
                                font_perf{perf_debug?&perf_geometry:nullptr,font_start};
                            const bool pool_font=ref.starts_with("FONT*");
                            const auto font_reuse_key=(pool_font?std::string():asset_tag)+"font:"+
                                (pool_font?pool_key+ref:std::to_string(reinterpret_cast<std::uintptr_t>(selected)))+":"+
                                std::to_string(slot)+":"+std::to_string(selected->width)+"x"+std::to_string(selected->height)+":"+
                                std::to_string(context.driver?1:0)+":"+std::to_string(texture_wrap(GL_CLAMP));
                            const auto font_reuse_state=[&] {
                                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
                                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,texture_wrap(GL_CLAMP));
                                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,texture_wrap(GL_CLAMP));
                                glPixelStorei(GL_UNPACK_ALIGNMENT,1);
                            };
                            const auto id=image_textures.create({selected->width,selected->height,GL_ALPHA,0,3},[&](GLuint name) {
                            glBindTexture(GL_TEXTURE_2D,name);
                            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
                            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,texture_wrap(GL_CLAMP));
                            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,texture_wrap(GL_CLAMP));
                            glPixelStorei(GL_UNPACK_ALIGNMENT,1);
                            // Texhandle::build_mipmaps capability-14 branch: enable
                            // automatic generation only for the base-level upload.
                            if(context.driver) glTexParameteri(GL_TEXTURE_2D,0x8191,GL_FALSE);
                            glTexImage2D(GL_TEXTURE_2D,0,GL_ALPHA,selected->width,selected->height,0,GL_ALPHA,GL_UNSIGNED_BYTE,selected->alpha.data());
                            if(context.driver) context.driver->generate_mipmaps(name);
                            if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("font atlas upload failed");
                            },&font_reuse_key,font_reuse_state);
                            ++font_accounting.definitions;
                            font_accounting.allocated_bytes+=image_textures.allocated_bytes()-before;
                            font_accounting.used_bytes=font_accounting.allocated_bytes;
                            texture_it=font_textures.emplace(key,id).first;
                        }
                        return texture_it->second;
                    };
                    atlas_texture=upload_atlas(atlas,state.font_style);
                    shadow_atlas_texture=upload_atlas(shadow_atlas,static_cast<int>(state.soft_shadow_level));
                }
                float w=picture?100:parameter("width",100), h=picture?item.geometry->picture_height:parameter("height",100);
                // Rectangle/Noggi dimensions are validated by their generators.
                // CNoggi 100013B0 expands to bevel sums; 10002820 accepts zero
                // effective dimensions and emits no geometry. Raw width zero
                // is therefore neither an error nor necessarily an empty mesh.
                if(!rectangle && !noggi && !nquad && !arrow && (!std::isfinite(w) || !std::isfinite(h) || w<=0 || h<=0))
                    throw std::runtime_error("invalid geometry dimensions");
                glDisable(GL_TEXTURE_2D);
                glDisable(GL_TEXTURE_GEN_S);glDisable(GL_TEXTURE_GEN_T);
                glMatrixMode(GL_TEXTURE);glLoadIdentity();glMatrixMode(GL_MODELVIEW);
                glNormal3f(0,0,1);
                if(polygon_mesh && polygon_mesh->normal) glNormal3sv(polygon_mesh->normal->data());
                double texture_aspect=1;
                runtime::PictureGeometry picture_geometry;
                auto mapping=texture?instance.texture_mapping(static_cast<std::size_t>(texture-source.containers.data())).value_or(
                    texture->texture_state.value_or(scene::Container::TextureState{})):scene::Container::TextureState{};
                // GeoImage::OnExecPerField1 writes map type 2 on its LOCAL
                // texture object. Inherited textures are not changed by it.
                if(texture && texture->geometry_kind==4 && texture->plugin_names==std::vector<std::string>{"GeoImage"}) mapping.type=2;
                const bool textured=texture && has_image(texture-source.containers.data()) &&
                    !absent_created(std::size_t(texture-source.containers.data())) &&
                    !missing_pool_image(std::size_t(texture-source.containers.data())) &&
                    (!text || !atlas || (c.text_state->drop_shadow && !shadow_atlas));
                // Missing UV streams, including EPolygon's position-only
                // geometry, retain the current coordinate in emit().
                if(textured) {
                    const auto index=std::size_t(texture-source.containers.data());
                    const auto external=external_texture(index);
                    if(!external) {
                    const auto ref=image_identity(index);
                    std::shared_ptr<runtime::StillPicture> picture_owner;
                    if(primary_attached(index)) {
                        if(!attachment_errors[index].empty()) throw std::runtime_error(attachment_errors[index]);
                        picture_owner=scene_textures[index]->image();picture_geometry=picture_owner->geometry();
                    }
                    const auto quality=picture_owner?unsigned(scene_textures[index]->quality()):instance.texture_quality(index);
                    // A different private texture quality changes sampling, not
                    // picture identity or its existing handle's dirty state.
                    const auto texture_key=std::make_pair(ref,picture_owner?0u:quality);
                    auto it=textures.find(texture_key);
                    if(it==textures.end()) {
                        const auto& img=resolve_texture_image(texture-source.containers.data());
                        const GLint maximum=context.max_texture_size;
                        if(!picture_owner) {
                            picture_geometry.original=picture_geometry.texture={static_cast<std::int32_t>(img.width),static_cast<std::int32_t>(img.height)};
                            picture_geometry.rebuild();
                        }
                        const auto allocated=picture_geometry.allocation_size();
                        if(allocated[0]>maximum || allocated[1]>maximum)
                            throw std::runtime_error("texture exceeds backend limit "+std::to_string(maximum)+": "+ref);
                        // Until padded scene ownership is connected, do not send
                        // raw NPOT extents when original capability 11 is absent.
                        if(!picture_owner && !context.picture_capability11 && ((img.width&(img.width-1)) || (img.height&(img.height-1))))
                            throw std::runtime_error("non-power-of-two texture requires pending padded-picture integration: "+ref);
                        const auto sampling=texture_sampling(allocated[0],allocated[1],quality,0,context.picture_capability3,0,0);
                        const auto compression=picture_owner?picture_owner->compression():0;
                        const auto color_quality=picture_owner?picture_owner->color_quality():0;
                        const auto internal=runtime::texture_internal_format(img.texture_format(),compression,color_quality,context.picture_capability10);
                        const bool gpu_pool_picture=!instance.texture_created_picture(index) && !instance.texture_image(index).empty() && context.driver;
                        const unsigned memory_compression=gpu_pool_picture && runtime::is_compressed_image(internal)?0u:unsigned(compression);
                        const runtime::TextureMemory memory{unsigned(allocated[0]),unsigned(allocated[1]),img.texture_format(),unsigned(color_quality),quality,memory_compression,context.picture_capability10};
                        const auto upload=[&](GLuint name) {
                            glBindTexture(GL_TEXTURE_2D,name);
                            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
                            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);
                            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
                            glPixelStorei(GL_UNPACK_ALIGNMENT,1); // packed rows, including ALPHA/LA
                            // One-buffer diagnostic owner; persistent PICTURE selection remains pending.
                            const auto& picture=picture_geometry;
                            const auto* pixels=picture_owner?picture_owner->definition_data(quality).pixels().data():img.texture_pixels();
                            if(quality!=3 && quality!=4)
                                detail::define_still_picture_2d(picture,quality,internal,img.texture_format(),pixels,pixels,
                                    picture_owner && picture_owner->is_db(),picture_owner?&picture_owner->saved_compressed():nullptr);
                            else if(!picture_owner && !context.picture_capability14 && img.width==1 && img.height==1) {
                                // Retain the diagnostic backend's prior base-only case.
                                // The original do/while reaches unresolved out-of-bounds
                                // scale_by_half reads here; do not invent their bytes.
                                detail::define_still_picture_2d(picture,2,img.texture_format(),img.texture_format(),img.texture_pixels(),img.texture_pixels());
                                result.warnings.push_back("diagnostic software approximation: 1x1 manual mipmap extra level unresolved; base level only");
                            }
                            else if(gpu_pool_picture) {
                                // Ordinary pool pictures: generate the chain on the GPU.
                                // Legacy compressed internals with ordinary CPU pixels make
                                // drivers software-compress during glTexImage2D (~200 ms for
                                // a Temo icon); uncompressed RGBA/RGB8 uploads and GPU mips
                                // are equivalent at broadcast display and fast.
                                GLint upload_internal=internal;
                                if(runtime::is_compressed_image(internal))
                                    upload_internal=runtime::texture_internal_format(img.texture_format(),0,color_quality,context.picture_capability10);
                                if(upload_internal==0x1908) upload_internal=0x8058; // sized RGBA8: mipmap generation requires sized internal storage
                                else if(upload_internal==0x1907) upload_internal=0x8051;
                                detail::define_still_picture_2d(picture,2,upload_internal,img.texture_format(),pixels,pixels,false,nullptr);
                                context.driver->generate_mipmaps(name);
                            }
                            else detail::define_still_picture_mipmaps(picture,quality,internal,img.texture_format(),pixels,pixels,context.picture_capability14,
                                picture_owner && picture_owner->is_db(),picture_owner?&picture_owner->saved_compressed():nullptr);
                            if(auto error=glGetError();error!=GL_NO_ERROR)
                                throw std::runtime_error("texture upload error "+std::to_string(error)+": "+ref);
                        };
                        // Reuse only immutable decoded pool images, never created/embedded
                        // pixels, and not the base-only branch whose upload also warns.
                        const auto source_index=std::size_t(texture-source.containers.data());
                        const bool reusable_pool=resources.decoded_assets && !instance.texture_created_picture(source_index) &&
                            !instance.texture_image(source_index).empty() &&
                            !((quality==3 || quality==4) && !picture_owner && !context.picture_capability14 && img.width==1 && img.height==1);
                        // A runtime-created picture (a CWM basemap, an imageClip frame)
                        // is mutable, but PictureData stamps every change: an unchanged
                        // stamp means the same pixels and layout, so its texture is
                        // reused until the picture is rewritten. Owners that free their
                        // pixels after upload never qualify.
                        const auto& created_source=instance.texture_created_picture(source_index);
                        const bool reusable_created=resources.decoded_assets && created_source && picture_owner &&
                            created_source->original().contents_known() &&
                            !created_source->force_free_pixel_data() && !picture_owner->force_free_pixel_data();
                        const bool reusable_source=reusable_pool || reusable_created;
                        std::string reuse_key;
                        if(reusable_source) {
                            const auto& g=picture_geometry;
                            const bool is_db=picture_owner && picture_owner->is_db();
                            std::size_t saved_size=0;
                            if(picture_owner && runtime::is_compressed_image(internal))
                                saved_size=picture_owner->saved_compressed().size(runtime::compressed_image_id(internal));
                            // Pool images are immutable and shared by value across
                            // scene runtime copies; key their GPU texture by pool
                            // path so a new scene reuses the upload + mip chain.
                            const std::string source_identity=reusable_created?
                                "created:"+std::to_string(reinterpret_cast<std::uintptr_t>(created_source.get()))+":"+
                                    std::to_string(created_source->original().revision()):
                                reusable_pool?"pool:"+pool_key+ref:
                                "img:"+std::to_string(reinterpret_cast<std::uintptr_t>(&img));
                            reuse_key=(reusable_pool?std::string():asset_tag)+source_identity+":"+std::to_string(picture_owner?1:0)+":"+
                                std::to_string(quality)+":"+std::to_string(internal)+":"+std::to_string(img.texture_format())+":"+
                                std::to_string(g.original[0])+"x"+std::to_string(g.original[1])+":"+std::to_string(g.texture[0])+"x"+std::to_string(g.texture[1])+":"+
                                std::to_string(g.requested_optimization)+":"+std::to_string(g.effective_optimization)+":"+std::to_string(g.use_original?1:0)+":"+
                                std::to_string(is_db?1:0)+":"+std::to_string(compression)+":"+std::to_string(color_quality)+":"+
                                std::to_string(context.picture_capability14?1:0)+":"+std::to_string(context.driver?1:0)+":"+std::to_string(saved_size);
                        }
                        const auto reuse_state=[&] {
                            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
                            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);
                            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
                            glPixelStorei(GL_UNPACK_ALIGNMENT,1);
                            // define_still_picture_2d's pixel-store side effect (the
                            // mipmap path defines its base level as quality 2).
                            const int defining_quality=quality==3 || quality==4?2:int(quality);
                            if(picture_geometry.requested_optimization==1 || defining_quality==6) {
                                glPixelStorei(GL_PACK_ALIGNMENT,1);
                                glPixelStorei(GL_UNPACK_ALIGNMENT,1);
                            }
                        };
                        const auto* reuse_key_pointer=reusable_source?&reuse_key:nullptr;
                        if(reusable_created && frame_caches)
                            context.texture_reuse.supersede(asset_tag+"created-group:"+
                                std::to_string(reinterpret_cast<std::uintptr_t>(created_source.get())),reuse_key);
                        const auto create_start=std::chrono::steady_clock::now();
                        const auto tex=picture_owner?image_textures.create(picture_owner->texture_handles(),memory,upload,reuse_key_pointer,reuse_state):
                                                     image_textures.create(memory,upload,reuse_key_pointer,reuse_state);
                        if(perf_debug) perf_geometry["tex:create"]+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-create_start).count();
                        if(picture_owner && picture_owner->force_free_pixel_data() && picture_owner->texture_data().has_data()) {
                            picture_owner->free_pixel_data();
                            ++result.released_picture_sources;
                        }
                        it=textures.emplace(texture_key,tex).first;
                        if(!primary_attached(index) &&
                           std::any_of(instance.dynamic_images().begin(),instance.dynamic_images().end(),
                               [&](const auto& resource){return resource.owner()==index;}) &&
                           std::find(result.defined_dynamic_images.begin(),result.defined_dynamic_images.end(),index)==
                               result.defined_dynamic_images.end())
                            result.defined_dynamic_images.push_back(index);
                    }
                    glEnable(GL_TEXTURE_2D);
                    const auto& img=resolve_texture_image(texture-source.containers.data());
                    texture_aspect=double(img.height)/img.width;
                    const auto lod_extent=picture_geometry.allocation_size();
                    const auto sampling=texture_sampling(lod_extent[0],lod_extent[1],quality,0,context.picture_capability3,mapping.resolution,mapping.sharpen);
                    image_textures.bind(it->second,std::bit_cast<std::int32_t>(mapping.resolution_type),[&] {
                        // Bind_Texture uses the defining Texhandle's quality,
                        // not the currently drawing texture's effective quality.
                        const auto filters=texture_sampling(img.width,img.height,image_textures.definition_quality(it->second),
                            std::bit_cast<std::int32_t>(mapping.resolution_type),false,0,0);
                        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,filters.min_filter);
                        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,filters.mag_filter);
                    });
                    // Diagnostic GDI backend cannot issue these enums. This is
                    // NOT Viz capability 3; original startup rejects GDI Generic.
                    if(context.driver) {
                        glTexParameterf(GL_TEXTURE_2D,0x813A,sampling.min_lod);
                        glTexParameterf(GL_TEXTURE_2D,0x813B,sampling.max_lod);
                        glTexParameteri(GL_TEXTURE_2D,0x813D,sampling.max_level);
                    }
                    } else {
                        const auto quality=instance.texture_quality(index);
                        glEnable(GL_TEXTURE_2D);
                        texture_aspect=double(external->height)/double(external->width);
                        picture_geometry.original=picture_geometry.texture={
                            static_cast<std::int32_t>(external->width),static_cast<std::int32_t>(external->height)};
                        picture_geometry.rebuild();
                        const auto sampling=texture_sampling(external->width,external->height,quality,0,
                            context.picture_capability3,mapping.resolution,mapping.sharpen);
                        const auto filters=texture_sampling(external->width,external->height,quality,
                            std::bit_cast<std::int32_t>(mapping.resolution_type),false,0,0);
                        image_textures.invalidate_binding();
                        glBindTexture(GL_TEXTURE_2D,external->name);
                        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,filters.min_filter);
                        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,filters.mag_filter);
                        if(context.driver) {
                            glTexParameterf(GL_TEXTURE_2D,0x813A,sampling.min_lod);
                            glTexParameterf(GL_TEXTURE_2D,0x813B,sampling.max_lod);
                            glTexParameteri(GL_TEXTURE_2D,0x813D,sampling.max_level);
                        }
                    }
                    if(mapping.wrap!=GL_REPEAT && mapping.wrap!=GL_CLAMP)
                        throw std::runtime_error("unsupported texture wrap mode");
                    // Bind_Environment 66F530 passes the authored mode to glTexEnvi
                    // unvalidated; InitializeOpenGLStates 62F480 even defaults every
                    // unit to GL_BLEND, and nothing in the engine sets
                    // GL_TEXTURE_ENV_COLOR, so BLEND uses GL's default (0,0,0,0).
                    if(mapping.environment!=GL_MODULATE && mapping.environment!=GL_DECAL &&
                       mapping.environment!=GL_REPLACE && mapping.environment!=GL_BLEND)
                        throw std::runtime_error("unsupported texture environment mode "+std::to_string(mapping.environment));
                    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,texture_wrap(mapping.wrap));
                    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,texture_wrap(mapping.wrap));
                    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,mapping.environment);
                    if(mapping.type==3) {
                        // Editor::draw_scene 5A97E0 calls Editor::load_spheremapped_matrices
                        // 5A7A20 for a container whose local texture is mapping type 3 or 4:
                        // GL_PROJECTION = the camera's proj_matrix alone, GL_MODELVIEW =
                        // view_matrix x CONTAINER::get_matrix, and (for a lit material) the
                        // lights re-placed under the view matrix (LIGHT::reset_position);
                        // load_original_matrices restores P x V afterwards. The GL sphere-map
                        // generator therefore sees camera-space positions (docs/SPHERE_MAP_EYE_SPACE.md).
                        // Type 4 (cube/reflection maps) is rejected before this point.
                        if(camera_space_sphere && !sphere_space_restore.active) {
                            GLfloat model[16];glGetFloatv(GL_MODELVIEW_MATRIX,model);
                            glMatrixMode(GL_PROJECTION);glGetFloatv(GL_PROJECTION_MATRIX,sphere_space_restore.saved_projection);
                            glLoadIdentity();
                            if(camera.projection==2) glOrtho(frustum[0],frustum[1],frustum[2],frustum[3],camera.near_clip,camera.far_clip);
                            else glFrustum(frustum[0],frustum[1],frustum[2],frustum[3],camera.near_clip,camera.far_clip);
                            glMatrixMode(GL_MODELVIEW);
                            glPushMatrix();glLoadMatrixf(view.data());place_lights();glPopMatrix();
                            glLoadMatrixf(view.data());glMultMatrixf(model);
                            sphere_space_restore.active=true;
                        }
                        auto validated=mapping;validated.type=2;
                        (void)surface::coordinates(validated,0,0,0,0,texture_aspect,0,picture_geometry);
                        glTexGeni(GL_S,GL_TEXTURE_GEN_MODE,GL_SPHERE_MAP);
                        glTexGeni(GL_T,GL_TEXTURE_GEN_MODE,GL_SPHERE_MAP);
                        glEnable(GL_TEXTURE_GEN_S);glEnable(GL_TEXTURE_GEN_T);
                        glMatrixMode(GL_TEXTURE);
                        const auto scale=picture_geometry.scaling();
                        glScaled(1.0/(mapping.scale_x*scale[0]),1.0/(mapping.scale_y*scale[1]*texture_aspect),0);
                        glTranslated(-mapping.x/10.0,-mapping.y/10.0,0);
                        glMatrixMode(GL_MODELVIEW);
                    } else (void)surface::coordinates(mapping,0,0,0,0,texture_aspect,0,picture_geometry);
                }
                const auto color=resolved_color;
                // Tracked instead of queried: glIsEnabled drains the driver queue.
                bool lighting_on=(!key_material || separate_key) && material && material->material_lit && material->material_state;
                if(lighting_on) {
                    const auto& state=*material->material_state;
                    auto diffuse=state.diffuse;diffuse[3]=color[3]*alpha;
                    glEnable(GL_LIGHTING);
                    glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT,state.ambient.data());
                    glMaterialfv(GL_FRONT_AND_BACK,GL_DIFFUSE,diffuse.data());
                    glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,state.specular.data());
                    glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,state.emission.data());
                    glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,state.shininess);
                } else {
                    glDisable(GL_LIGHTING);
                    glColor4f(color[0],color[1],color[2],color[3]*alpha);
                }
                const auto emit=[&](double u,double v,double x,double y,double z=0,bool has_uv=true) {
                    if(textured && has_uv) raw_texture_coord={u*32767,v*32767};
                    if(textured && mapping.type!=3) {const auto uv=surface::coordinates(mapping,raw_texture_coord[0]/32767,raw_texture_coord[1]/32767,x,y,texture_aspect,z,picture_geometry);glTexCoord2d(uv[0],uv[1]);}
                    glVertex3d(x,y,z);
                };
                if(text) {
                    const bool outline_only=expert && expert->outline;
                    const bool smooth=(c.text_state->text_quality==1 && c.text_state->font_style==-1) ||
                        (global_line_aa && (!expert || expert->line_antialias || outline_only));
                    glPushAttrib(GL_LINE_BIT|GL_ENABLE_BIT|GL_DEPTH_BUFFER_BIT);
                    glLineWidth(expert?expert->wireframe_width:1);
                    if(smooth) {
                        glEnable(GL_LINE_SMOOTH);if(allow_contour_blend) glEnable(GL_BLEND);
                        if(alpha<0.999f || resolved_color[3]<0.999f) glDepthFunc(GL_LESS);
                    }
                    const auto draw_text_pass=[&](const std::vector<TextDraw>& draws,bool shadow) {
                    // Atlas passes replace local binding/mapping. Restore it
                    // for a following polygon face after a soft-shadow atlas.
                    glPushAttrib(GL_TEXTURE_BIT|GL_ENABLE_BIT|GL_DEPTH_BUFFER_BIT);
                    const auto saved_binding=image_textures.binding_state();
                    glMatrixMode(GL_TEXTURE);glPushMatrix();glMatrixMode(GL_MODELVIEW);
                    const bool textured_pass=shadow?shadow_atlas!=nullptr:atlas!=nullptr;
                    const auto material_pass_color=shadow?*c.text_state->shadow_color:item.color;
                    bool character_material_override=false;
                    if(!textured && !textured_pass) glDisable(GL_TEXTURE_2D);
                    if(textured_pass) {
                        // 585330 atlas/soft-shadow branches use System +20,
                        // initialized false at 665E30. Depth testing remains on.
                        glDepthMask(GL_FALSE);
                        glDisable(GL_TEXTURE_GEN_S);glDisable(GL_TEXTURE_GEN_T);
                        glMatrixMode(GL_TEXTURE);glLoadIdentity();glMatrixMode(GL_MODELVIEW);
                        glEnable(GL_TEXTURE_2D);
                        const auto& sampling=shadow?shadow_sampling:face_sampling;
                        image_textures.bind(shadow?shadow_atlas_texture:atlas_texture,0,[&] {
                            if(sampling) {
                                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,sampling->min_filter);
                                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,sampling->mag_filter);
                            }
                        });
                        if(sampling) {
                            glTexParameterf(GL_TEXTURE_2D,0x813A,sampling->min_lod);
                            glTexParameterf(GL_TEXTURE_2D,0x813B,sampling->max_lod);
                            glTexParameteri(GL_TEXTURE_2D,0x813D,sampling->max_level);
                        }
                        glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
                        glNormal3f(0,0,1);
                    }
                    for(const auto& glyph:draws) {
                        const auto* property=glyph.property;
                        const float glyph_alpha=property && property->use_alpha?property->alpha:1;
                        if(glyph_alpha==0) continue;
                        const auto glyph_scale=*glyph.transformation.scaling;
                        if(glyph_scale.x==0 || glyph_scale.y==0 || glyph_scale.z==0) continue;
                        // 583D10 character color/alpha dispatch uses the
                        // original material, not the key-adjusted current GL
                        // color. Its subsequent reset calls draw_material(...,0)
                        // too: manual key does not resume for following glyphs.
                        if(property && (property->use_alpha || property->use_color)) character_material_override=true;
                        auto pass_color=material_pass_color;
                        const bool glyph_key_material=key_material && !character_material_override;
                        if(glyph_key_material && key && !key->automatic_alpha)
                            pass_color[3]=separate_key?pass_color[3]*key->alpha:key->alpha;
                        const bool lit=(!glyph_key_material || separate_key) && !shadow && material && material->material_lit && material->material_state;
                        if(lit) glEnable(GL_LIGHTING);else glDisable(GL_LIGHTING);
                        if(lit) {
                            auto state=*material->material_state;
                            if(property && property->use_color) {
                                // 583D10 constructs Material(R,G,B); 5B1640 derives
                                // coefficients rather than tinting the parent material.
                                const float rgb[]{property->color.x,property->color.y,property->color.z};
                                for(unsigned k=0;k<3;++k) {
                                    state.ambient[k]=std::min(float(double(rgb[k])*double(0.2f)),1.0f);
                                    state.diffuse[k]=std::min(float(double(rgb[k])*double(0.8f)),1.0f);
                                }
                                state.ambient[3]=1;
                                state.specular={0,0,0,1};state.emission={0,0,0,1};
                            }
                            state.diffuse[3]=pass_color[3]*alpha*glyph_alpha;
                            glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT,state.ambient.data());
                            glMaterialfv(GL_FRONT_AND_BACK,GL_DIFFUSE,state.diffuse.data());
                            glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,state.specular.data());
                            glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,state.emission.data());
                            glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,state.shininess);
                        } else {
                            const auto rgb=property && property->use_color?property->color:scene::Vec3{pass_color[0],pass_color[1],pass_color[2]};
                            glColor4f(rgb.x,rgb.y,rgb.z,pass_color[3]*alpha*glyph_alpha);
                        }
                        glPushMatrix();transform(glyph.transformation,false);
                        if(textured_pass) {
                            const auto quad=*font_atlas_quad(*glyph.geometry);
                            glBegin(GL_QUADS);
                            for(unsigned i=0;i<4;++i) {
                                raw_texture_coord={quad.texture_coordinates[i][0],quad.texture_coordinates[i][1]};
                                glTexCoord2f(quad.texture_coordinates[i][0]/32767.0f,quad.texture_coordinates[i][1]/32767.0f);
                                glVertex3fv(quad.positions[i].data());
                            }
                            glEnd();glPopMatrix();continue;
                        }
                        const auto emit_geometry=[&](const CachedFontSubgeometry& geometry,bool contour) {
                        const bool vertex_colors=(geometry.draw_mode&4)!=0;
                        const bool wire=!contour && expert && expert->wireframe;
                        if(vertex_colors && lit) {
                            glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
                            glEnable(GL_COLOR_MATERIAL);
                        }
                        glNormal3sv(geometry.normal.data());
                        for(const auto& batch:geometry.batches) {
                            const auto emit_vertex=[&](std::size_t index) {
                                const auto& vertex=batch.vertices[index];
                                if(geometry.draw_mode&1) glNormal3sv(vertex.normal.data());
                                if(vertex_colors) {
                                    // 4BDF20 receives container local_alpha, not the
                                    // temporary material/character-property alpha.
                                    const auto packed=vertex.color;
                                    const auto a=std::uint8_t(packed>>24);
                                    glColor4ub(std::uint8_t(packed),std::uint8_t(packed>>8),std::uint8_t(packed>>16),
                                        alpha>=0.9999?a:std::uint8_t(int(double(a)*alpha)));
                                }
                                if(textured) {
                                    if(geometry.draw_mode&2) raw_texture_coord={double(vertex.texture[0]),double(vertex.texture[1])};
                                    if(mapping.type!=3) {
                                        const auto uv=surface::coordinates(mapping,raw_texture_coord[0]/32767,
                                            raw_texture_coord[1]/32767,vertex.position[0],vertex.position[1],texture_aspect,vertex.position[2],picture_geometry);
                                        glTexCoord2d(uv[0],uv[1]);
                                    }
                                }
                                glVertex3fv(vertex.position.data());
                            };
                            const auto wires=wire && !vertex_colors?
                                geometry::wire_batches(batch.primitive,batch.vertices.size()):std::vector<geometry::WireBatch>{};
                            glPushAttrib(GL_POLYGON_BIT);
                            if(wire && !vertex_colors) {
                                for(const auto& edge:wires) {
                                    glBegin(edge.mode);
                                    for(auto index:edge.indices) emit_vertex(index);
                                    glEnd();
                                }
                            } else {
                                glPolygonMode(GL_FRONT_AND_BACK,wire?GL_LINE:GL_FILL);
                                glBegin(batch.primitive);
                                for(std::size_t i=0;i<batch.vertices.size();++i) emit_vertex(i);
                                glEnd();
                            }
                            glPopAttrib();
                        }
                        if(vertex_colors) glDisable(GL_COLOR_MATERIAL);
                        };
                        // The untextured, unwired, uncolored stream depends only on the
                        // immutable glyph geometry: replay it from a compiled list.
                        const auto emit_cached=[&](const CachedFontSubgeometry& geometry,bool contour) {
                            const bool plain=frame_caches && !textured && !(expert && expert->wireframe) && (geometry.draw_mode&4)==0;
                            if(!plain) {emit_geometry(geometry,contour);return;}
                            auto& lists=context.glyph_lists;
                            const bool pool_font=glyph.font && c.text_state && c.text_state->font_reference.starts_with("FONT*");
                            const auto key=pool_font?
                                "poolfont:"+pool_key+c.text_state->font_reference+":"+
                                    std::to_string(reinterpret_cast<std::uintptr_t>(&geometry)-reinterpret_cast<std::uintptr_t>(glyph.font))+
                                    ":"+std::to_string(geometry.draw_mode)+":"+std::to_string(contour):
                                asset_tag+std::to_string(reinterpret_cast<std::uintptr_t>(&geometry))+":"+std::to_string(geometry.draw_mode);
                            auto found=lists.entries.find(key);
                            if(found==lists.entries.end()) {
                                if(!lists.seen.contains(key)) {
                                    if(lists.seen.size()>=16384) lists.seen.clear();
                                    lists.seen.insert(key);
                                    emit_geometry(geometry,contour);return;
                                }
                                if(lists.entries.size()>=8192) {
                                    for(auto& [k,list]:lists.entries) glDeleteLists(list,1);
                                    lists.entries.clear();
                                }
                                const auto list=glGenLists(1);
                                if(!list) {emit_geometry(geometry,contour);return;}
                                glNewList(list,GL_COMPILE);emit_geometry(geometry,contour);glEndList();
                                found=lists.entries.emplace(key,list).first;
                            }
                            glCallList(found->second);
                        };
                        if(!outline_only) emit_cached(*glyph.geometry,false);
                        if(glyph.outline) emit_cached(*glyph.outline,true);
                        glPopMatrix();
                    }
                    glMatrixMode(GL_TEXTURE);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();
                    image_textures.restore_binding_state(saved_binding);
                    };
                    if(c.text_state->drop_shadow) draw_text_pass(shadow_draws,true);
                    draw_text_pass(text_draws,false);
                    glPopAttrib();
                } else if(polygon || ring || circle || rectangle || ribbon || nquad || arrow || geoimage || cylinder || sphere || fade_rectangle || cube || graph || rfx_smoke || map_line || (noggi && extrusion_mesh)) {
                    // 10005C50 disables lighting before its immediate-mode quads.
                    if(rfx_smoke) {glDisable(GL_LIGHTING);lighting_on=false;}
                    const bool outline_only=expert && expert->outline;
                    const bool contour_ready=!extrusion_mesh && (circle || rectangle || ring || polygon || ribbon || nquad || arrow || geoimage);
                    // Successful CExtrusion::Extrusion 497F70 clears its
                    // outline list. convert_to_geom then has no contour stream:
                    // expert outline-only suppresses the solid without drawing edges.
                    if(outline_only && !contour_ready && !extrusion_mesh)
                        throw std::runtime_error("expert mesh contour pass integration pending");
                    const auto submit=[&](const geometry::PolygonPrimitive& primitive,const auto& vertex,bool contour=false) {
                        const bool wire=!contour && expert && expert->wireframe;
                        // draw_V/VN/VT/VNT explicitly emit line batches. The
                        // colored VC/VCN/VCT/VCNT paths use polygon mode instead.
                        const auto batches=wire && primitive.colors.empty()?
                            geometry::wire_batches(primitive.mode,primitive.vertices.size()):
                            std::vector<geometry::WireBatch>{};
                        glPushAttrib(GL_LINE_BIT|GL_POLYGON_BIT);
                        glLineWidth(expert?expert->wireframe_width:1);
                        if(wire && primitive.colors.empty()) {
                            for(const auto& batch:batches) {
                                glBegin(batch.mode);
                                for(auto i:batch.indices) vertex(i);
                                glEnd();
                            }
                        } else {
                            glPolygonMode(GL_FRONT_AND_BACK,wire?GL_LINE:GL_FILL);
                            glBegin(primitive.mode);
                            for(std::size_t i=0;i<primitive.vertices.size();++i) vertex(i);
                            glEnd();
                        }
                        glPopAttrib();
                    };
                    if(extrusion_mesh && !outline_only) {
                        for(const auto& batch:*extrusion_mesh) {
                            // draw_VN 4BEE50 specifically skips short wire
                            // triangle strips; VNT does not have this guard.
                            if(expert && expert->wireframe && batch.primitive.mode==5 &&
                               batch.primitive.texcoords.empty() && batch.primitive.vertices.size()<3) continue;
                            submit(batch.primitive,[&](std::size_t i) {
                                glNormal3sv(batch.normals[i].data());
                                const auto v=batch.primitive.vertices[i];
                                const bool has_uv=!batch.primitive.texcoords.empty();
                                const double u=has_uv?batch.primitive.texcoords[i][0]/32767.0:0;
                                const double t=has_uv?batch.primitive.texcoords[i][1]/32767.0:0;
                                emit(u,t,v[0],v[1],v[2],has_uv);
                            });
                        }
                    }
                    const auto draw_flat=[&](const geometry::PolygonPrimitive& primitive,bool contour) {
                        const bool vertex_colors=!primitive.colors.empty();
                        if(vertex_colors && lighting_on) {
                            glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
                            glEnable(GL_COLOR_MATERIAL);
                        }
                        // Cube.cc: a fresh evNormal precedes each strip; other
                        // generators share one constant PolygonMesh::normal instead.
                        if(primitive.normal) glNormal3sv(primitive.normal->data());
                        submit(primitive,[&](std::size_t i) {
                            const auto v=primitive.vertices[i];
                            const double u=primitive.texcoords.empty()?0:primitive.texcoords[i][0]/32767.0;
                            const double t=primitive.texcoords.empty()?0:primitive.texcoords[i][1]/32767.0;
                            if(vertex_colors) {
                                const auto rgba=primitive.colors[i];
                                const auto a=alpha>=0.9999?rgba[3]:static_cast<std::uint8_t>(int(double(rgba[3])*alpha));
                                glColor4ub(rgba[0],rgba[1],rgba[2],a);
                            }
                            emit(u,t,v[0],v[1],v[2],!primitive.texcoords.empty());
                        },contour);
                        if(vertex_colors) glDisable(GL_COLOR_MATERIAL);
                    };
                    if(!extrusion_mesh && !outline_only) {
                        // An immutable cached mesh drawn untextured records the same
                        // command stream every frame; replay it from a display list.
                        const auto& shared=item.geometry?item.geometry->shared_mesh:nullptr;
                        if(frame_caches && shared && !textured && !(expert && expert->wireframe)) {
                            const bool lit=lighting_on;
                            // Skip primitives whose every vertex lies beyond one clip plane:
                            // they rasterize nothing. Unlit only, so per-vertex colors
                            // cannot also drive material state via GL_COLOR_MATERIAL.
                            const auto& boxes=item.geometry->shared_boxes;
                            std::vector<const geometry::PolygonPrimitive*> visible_primitives;
                            bool culled_any=false;
                            std::array<double,16> clip{};
                            if(!lit && boxes && boxes->size()==polygon_mesh->primitives.size()) {
                                for(int col=0;col<4;++col) for(int row=0;row<4;++row) {
                                    double sum=0;
                                    for(int k=0;k<4;++k) sum+=double(sort_projection[k*4+row])*item.matrix[col*4+k];
                                    clip[col*4+row]=sum;
                                }
                                std::string cull_key=std::to_string(reinterpret_cast<std::uintptr_t>(shared.get()));
                                for(auto v:clip) {cull_key+=':';cull_key+=std::to_string(std::bit_cast<std::uint64_t>(v));}
                                auto& culls=context.display_lists.culls;
                                if(const auto memo=culls.find(cull_key);memo!=culls.end()) {
                                    culled_any=memo->second.culled_any;
                                    visible_primitives.reserve(memo->second.visible.size());
                                    for(const auto index:memo->second.visible) visible_primitives.push_back(&polygon_mesh->primitives[index]);
                                } else {
                                std::vector<std::uint32_t> visible_indices;
                                for(std::size_t i=0;i<polygon_mesh->primitives.size();++i) {
                                    const auto& box=(*boxes)[i];
                                    unsigned outside_all=0x3f;
                                    for(unsigned corner=0;corner<8 && outside_all;++corner) {
                                        const double x=corner&1?box[3]:box[0],y=corner&2?box[4]:box[1],z=corner&4?box[5]:box[2];
                                        double p[4];
                                        for(int row=0;row<4;++row) p[row]=clip[row]*x+clip[4+row]*y+clip[8+row]*z+clip[12+row];
                                        const double w=p[3],m=std::abs(w)*1e-3+1e-6;
                                        unsigned outside=0;
                                        if(w>1e-6) {
                                            if(p[0]<-w-m) outside|=1;if(p[0]>w+m) outside|=2;
                                            if(p[1]<-w-m) outside|=4;if(p[1]>w+m) outside|=8;
                                            if(p[2]<-w-m) outside|=16;if(p[2]>w+m) outside|=32;
                                        }
                                        outside_all&=outside;
                                    }
                                    if(outside_all) culled_any=true;
                                    else {
                                        visible_primitives.push_back(&polygon_mesh->primitives[i]);
                                        visible_indices.push_back(std::uint32_t(i));
                                    }
                                }
                                if(culls.size()>=16) culls.clear();
                                culls.emplace(std::move(cull_key),detail::DisplayListCache::Cull{shared,culled_any,std::move(visible_indices)});
                                }
                            } else for(const auto& primitive:polygon_mesh->primitives) visible_primitives.push_back(&primitive);
                            std::string key=std::to_string(reinterpret_cast<std::uintptr_t>(shared.get()))+":"+
                                std::to_string(std::bit_cast<std::uint32_t>(alpha))+":"+std::to_string(lit?1:0)+":"+
                                std::to_string(std::bit_cast<std::uint32_t>(float(expert?expert->wireframe_width:1)));
                            if(culled_any) for(auto v:clip) {key+=':';key+=std::to_string(std::bit_cast<std::uint64_t>(v));}
                            auto& cache=context.display_lists;
                            auto found=cache.entries.find(key);
                            // Vertex-array form: unlit, no per-primitive normals, and either
                            // every or no primitive carries vertex colors (so the immediate
                            // stream's current-color evolution is reproduced below).
                            using Buffers=detail::VertexBufferFunctions;
                            const auto& buffers=Buffers::get();
                            bool arrays=context.driver && buffers.usable() && !lit && !visible_primitives.empty();
                            bool colored=false;
                            if(arrays) {
                                colored=!visible_primitives.front()->colors.empty();
                                for(const auto* primitive:visible_primitives) {
                                    if(primitive->normal || primitive->vertices.empty() ||
                                       (!primitive->colors.empty())!=colored ||
                                       (colored && primitive->colors.size()!=primitive->vertices.size())) {arrays=false;break;}
                                }
                            }
                            if(found==cache.entries.end() && cache.seen.contains(key)) {
                                if(cache.entries.size()>=64) {
                                    for(auto& [k,e]:cache.entries) {
                                        glDeleteLists(e.list,1);
                                        if(e.buffer) buffers.delete_buffers(1,&e.buffer);
                                    }
                                    cache.entries.clear();
                                }
                                if(arrays) {
                                    struct Vertex {float x,y,z;std::uint8_t r,g,b,a;};
                                    static_assert(sizeof(Vertex)==16);
                                    std::vector<Vertex> data;
                                    detail::DisplayListCache::Entry entry;
                                    entry.keep=shared;entry.colored=colored;
                                    for(const auto* primitive:visible_primitives) {
                                        if(entry.runs.empty() || entry.runs.back().mode!=primitive->mode) {
                                            entry.runs.emplace_back();entry.runs.back().mode=primitive->mode;
                                        }
                                        entry.runs.back().first.push_back(GLint(data.size()));
                                        entry.runs.back().count.push_back(GLsizei(primitive->vertices.size()));
                                        for(std::size_t i=0;i<primitive->vertices.size();++i) {
                                            const auto& v=primitive->vertices[i];
                                            Vertex vertex{v[0],v[1],v[2],255,255,255,255};
                                            if(colored) {
                                                const auto rgba=primitive->colors[i];
                                                vertex.r=rgba[0];vertex.g=rgba[1];vertex.b=rgba[2];
                                                vertex.a=alpha>=0.9999?rgba[3]:static_cast<std::uint8_t>(int(double(rgba[3])*alpha));
                                            }
                                            data.push_back(vertex);
                                        }
                                    }
                                    buffers.gen_buffers(1,&entry.buffer);
                                    buffers.bind_buffer(0x8892,entry.buffer);
                                    buffers.buffer_data(0x8892,std::ptrdiff_t(data.size()*sizeof(Vertex)),data.data(),0x88E4); // STATIC_DRAW
                                    buffers.bind_buffer(0x8892,0);
                                    found=cache.entries.emplace(key,std::move(entry)).first;
                                } else {
                                const auto list=glGenLists(1);
                                if(!list) throw std::runtime_error("display list allocation failed");
                                glNewList(list,GL_COMPILE);
                                for(const auto* primitive:visible_primitives) draw_flat(*primitive,false);
                                glEndList();
                                found=cache.entries.emplace(key,detail::DisplayListCache::Entry{list,shared}).first;
                                }
                            }
                            if(perf_debug) {
                                perf_geometry[found!=cache.entries.end()?"list:call":"list:immediate"]+=1;
                                for(const auto* primitive:visible_primitives) perf_geometry["list:vertices"]+=double(primitive->vertices.size());
                                perf_geometry["list:primitives"]+=double(visible_primitives.size());
                            }
                            if(found!=cache.entries.end() && found->second.buffer) {
                                // Same state scope as draw_flat's per-primitive submit(), once for the batch.
                                const auto& entry=found->second;
                                if(perf_debug) perf_geometry["vbo:call"]+=1;
                                glPushAttrib(GL_LINE_BIT|GL_POLYGON_BIT);
                                glLineWidth(expert?expert->wireframe_width:1);
                                glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
                                buffers.bind_buffer(0x8892,entry.buffer);
                                glEnableClientState(GL_VERTEX_ARRAY);
                                glVertexPointer(3,GL_FLOAT,16,reinterpret_cast<const void*>(std::uintptr_t(0)));
                                if(entry.colored) {
                                    glEnableClientState(GL_COLOR_ARRAY);
                                    glColorPointer(4,GL_UNSIGNED_BYTE,16,reinterpret_cast<const void*>(std::uintptr_t(12)));
                                }
                                for(const auto& run:entry.runs)
                                    buffers.multi_draw_arrays(run.mode,run.first.data(),run.count.data(),GLsizei(run.first.size()));
                                glDisableClientState(GL_VERTEX_ARRAY);
                                if(entry.colored) glDisableClientState(GL_COLOR_ARRAY);
                                buffers.bind_buffer(0x8892,0);
                                glPopAttrib();
                                // draw_flat disables color material after each colored primitive.
                                if(entry.colored) glDisable(GL_COLOR_MATERIAL);
                            } else if(found!=cache.entries.end()) glCallList(found->second.list);
                            else {
                                if(cache.seen.size()>=1024) cache.seen.clear();
                                cache.seen.insert(key);
                                for(const auto* primitive:visible_primitives) draw_flat(*primitive,false);
                            }
                            if(culled_any || (found!=cache.entries.end() && found->second.buffer)) {
                                // Leave the current color/normal exactly as the full stream would.
                                // (Array draws never touch the current color.)
                                const geometry::PolygonPrimitive* last_color=nullptr;const geometry::PolygonPrimitive* last_normal=nullptr;
                                for(const auto& primitive:polygon_mesh->primitives) {
                                    if(!primitive.colors.empty() && !primitive.vertices.empty()) last_color=&primitive;
                                    if(primitive.normal) last_normal=&primitive;
                                }
                                if(last_color) {
                                    const auto rgba=last_color->colors[last_color->vertices.size()-1];
                                    const auto a=alpha>=0.9999?rgba[3]:static_cast<std::uint8_t>(int(double(rgba[3])*alpha));
                                    glColor4ub(rgba[0],rgba[1],rgba[2],a);
                                }
                                if(last_normal) glNormal3sv(last_normal->normal->data());
                            }
                        } else for(const auto& primitive:polygon_mesh->primitives) draw_flat(primitive,false);
                    }
                    const bool smooth=global_line_aa && (!expert || expert->line_antialias || outline_only);
                    if(contour_ready && (smooth || outline_only)) {
                        glPushAttrib(GL_LINE_BIT|GL_ENABLE_BIT|GL_DEPTH_BUFFER_BIT);
                        if(smooth) {
                            glEnable(GL_LINE_SMOOTH);if(allow_contour_blend) glEnable(GL_BLEND);
                            if(alpha<0.999f || resolved_color[3]<0.999f) glDepthFunc(GL_LESS);
                        }
                        for(const auto& contour:polygon_mesh->outline_primitives) draw_flat(contour,true);
                        glPopAttrib();
                    }
                } else if(noggi) {
                    const auto& mesh=*item.geometry->noggi;
                    const bool outline_only=expert && expert->outline;
                    const bool smooth=global_line_aa &&
                        (!expert || expert->line_antialias || outline_only);
                    // Noggi outline uses draw_V: no UV emission, but material
                    // texture remains enabled and current coordinates persist.
                    const auto vertex=[&](std::size_t i) {
                        const auto& v=mesh.vertices[i];
                        const double u=mesh.strip?0:mesh.texcoords[i][0]/32767.0;
                        const double t=mesh.strip?0:mesh.texcoords[i][1]/32767.0;
                        emit(u,t,v.x,v.y,0,!mesh.strip);
                    };
                    if(!outline_only && expert && expert->wireframe) {
                        const auto batches=geometry::wire_batches(mesh.strip?5:6,mesh.vertices.size());
                        glPushAttrib(GL_LINE_BIT);
                        glLineWidth(expert->wireframe_width);
                        for(const auto& batch:batches) {
                            glBegin(batch.mode);
                            for(auto i:batch.indices) vertex(i);
                            glEnd();
                        }
                        glPopAttrib();
                    } else if(!outline_only) {
                        glBegin(mesh.strip?GL_TRIANGLE_STRIP:GL_TRIANGLE_FAN);
                        for(std::size_t i=0;i<mesh.vertices.size();++i) vertex(i);
                        glEnd();
                    }
                    if(smooth || outline_only) {
                        // 585330 default geometry branch: separate contour
                        // submission. Area Noggi has VT outlines initialized
                        // to zero UVs; thick-outline Noggi has V outlines.
                        glPushAttrib(GL_LINE_BIT|GL_ENABLE_BIT|GL_DEPTH_BUFFER_BIT);
                        glLineWidth(expert?expert->wireframe_width:1);
                        if(smooth) {
                            glEnable(GL_LINE_SMOOTH);if(allow_contour_blend) glEnable(GL_BLEND);
                            if(alpha<0.999f || resolved_color[3]<0.999f) glDepthFunc(GL_LESS);
                        }
                        for(const auto& contour:mesh.outlines) {
                            glBegin(GL_LINE_LOOP);
                            for(const auto& v:contour) emit(0,0,v[0],v[1],0,!mesh.strip);
                            glEnd();
                        }
                        glPopAttrib();
                    }
                } else {
                glBegin(GL_QUADS);
                emit(0,0,-w/2,-h/2);emit(1,0,w/2,-h/2);
                emit(1,1,w/2,h/2);emit(0,1,-w/2,h/2);
                glEnd();
                }
                ++result.drawn;
                // CONTAINER::draw 585330, epilogue 586547: ordinary rendering
                // restores alpha testing after each completed container. The
                // editor disables it on entry to the opaque pass, not per item.
                // Stencil-count/picking mode (original DAT_00f96b1a) is not run.
                glEnable(GL_ALPHA_TEST);
            } catch(const std::exception& e) {++result.skipped;result.warnings.push_back(c.name+": "+e.what());}
        } else if(c.geometry_kind && drawable) {
            ++result.skipped;
            result.warnings.push_back(c.name+": unsupported geometry/mask kind "+std::to_string(*c.geometry_kind));
        }
        glPopAttrib(); // window-mask scissor scope
        glPopMatrix();
    };
    if((sort_mode&0xffff)==2) detail::depth_sort(opaque,false);
    // 62FB20 initializes NEVER with the complement of scene mask inversion.
    // 5A97E0 uses REPLACE even on stencil failure: source fragments write
    // mask bits but cannot reach color/depth. 475C20 appends in traversal order.
    glStencilFunc(GL_NEVER,(~source.mask_invert)&0xff,0xff);
    glStencilOp(GL_REPLACE,GL_REPLACE,GL_REPLACE);
    glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0);
    for(const auto index:cache_sources) {
        glStencilMask(items[index].cache_source);draw(items[index],true);
    }
    glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);
    // Editor::draw_scene 5A97E0; ordinary CONTAINER::draw 585330 retains depth writes
    // in BOTH color passes unless expert zbuffer_draw disables them. Separate
    // key drawing disables depth tests; shadow-receiver overrides remain open.
    glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);blend_separate(GL_ONE,GL_ZERO,GL_ONE,GL_ONE);
    if(blend_equation) blend_equation(0x8006);
    const auto draw_key=[&](const DrawItem& item,bool opaque_pass,bool auto_key_pass=false) {
        const auto* key=instance.resolved_key(item.index);
        if(!key || !key->draw_key) return;
        GLenum src=GL_ONE,dst=GL_ONE,equation=0x8006;
        // Editor::draw_scene 5A9C34 / 5AA604. Mode 4's transparent
        // separate-blend call falls back to glBlendFunc(SRC_ALPHA,
        // ONE_MINUS_SRC_ALPHA) in OCS_Context 6BEA60 without its entry point.
        switch(key->render_mode) {
            case 0: break;
            case 1: src=GL_ONE_MINUS_DST_ALPHA;break;
            case 2: equation=0x800b;break;
            case 3: equation=0x800a;break;
            case 4: if(!opaque_pass && !auto_key_pass) {src=GL_SRC_ALPHA;dst=GL_ONE_MINUS_SRC_ALPHA;}break;
            default: throw std::runtime_error("unsupported key render mode "+std::to_string(key->render_mode));
        }
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_TRUE);
        if(auto_key_pass) glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);glEnable(GL_ALPHA_TEST);
        glBlendFunc(src,dst);if(blend_equation) blend_equation(equation);
        if(key->render_mode==4 && !opaque_pass && !auto_key_pass)
            blend_separate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        draw(item,false,false,true);
    };
    for(const auto& node:opaque) {
        const auto& item=items[node.container];
        const auto* key=instance.resolved_key(item.index);
        bool write_key=false;
        if(key_output && !source.use_auto_key && key && key->draw_key) {
            // 5A9BC0: capability 4 lets manual RGB+key share this draw too.
            write_key=key->draw_rgb && (separate_key || key->automatic_alpha);
            if(!write_key) {
                draw_key(item,true);
                glEnable(GL_DEPTH_TEST);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);
            }
        }
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,!key_output || write_key);
        const bool manual_combined=separate_key && key && key->draw_rgb && !key->automatic_alpha;
        if(manual_combined) {
            glEnable(GL_BLEND);
            // The ordinary opaque path retains current factors. The sphere
            // path explicitly dispatches key mode at 5A9DA2 instead.
            bool sphere=false;
            if(item.texture) {
                const auto index=std::size_t(item.texture-source.containers.data());
                const auto mapping=instance.texture_mapping(index).value_or(item.texture->texture_state.value_or(scene::Container::TextureState{}));
                sphere=has_image(index) && (mapping.type==3 || mapping.type==4);
            }
            if(sphere) {
                GLenum sa=GL_ONE,da=GL_ONE,equation=0x8006;
                switch(key->render_mode) {
                    case 0: break;
                    case 1: sa=GL_SRC_ALPHA;da=GL_ONE_MINUS_SRC_ALPHA;break;
                    case 2: equation=0x800b;break;
                    case 3: equation=0x800a;break;
                    case 4: da=GL_ONE_MINUS_SRC_ALPHA;break;
                    default: throw std::runtime_error("unsupported key render mode "+std::to_string(key->render_mode));
                }
                blend_separate(GL_ONE,GL_ZERO,sa,da);if(blend_equation) blend_equation(equation);
            }
        }
        draw(item,false,false,false,manual_combined);
        if(manual_combined) glDisable(GL_BLEND);
    }
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,!key_output);
    glEnable(GL_BLEND);blend_separate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE);
    if(blend_equation) blend_equation(0x8006);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
    glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0);
    const auto transparent_order=transparent.flatten(sort_mode);
    for(const auto index:transparent_order) draw(items[index],false,true);
    if(key_output && !source.use_auto_key) for(const auto index:transparent_order)
        if(!combines_transparent_key(items[index])) draw_key(items[index],false);
    if(key_output && source.use_auto_key && selection.run_auto_key_pass) {
        // Editor::draw_key 5A8CC0 follows draw_scene. Vertex3D::project
        // 4C4300 leaves the input unchanged when W<=0; its return is ignored.
        const auto& position=source.auto_key_position;
        const auto projected=detail::project_point(sort_projection,{position.x,position.y,position.z},width,height);
        const float depth=projected?(*projected)[2]:position.z;
        if(depth<=1) {
            // Preserve call order: the incoming depth write mask affects this
            // clear. CONTAINER::draw can subsequently change the mask again.
            glClearDepth(depth);glClear(GL_DEPTH_BUFFER_BIT);
            glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);glLineWidth(1);
            glAlphaFunc(GL_GREATER,0);glBlendFunc(GL_ONE,GL_ONE);
            glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_TRUE);
            glEnable(GL_BLEND);glEnable(GL_DEPTH_TEST);glEnable(GL_ALPHA_TEST);glDepthMask(GL_FALSE);
            for(const auto& node:opaque) draw_key(items[node.container],true,true);
            for(const auto index:transparent_order) draw_key(items[index],false,true);
            glDepthMask(GL_TRUE);glClearDepth(1);
        }
    }
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);glEnable(GL_DEPTH_TEST);
    if(blend_equation) blend_equation(0x8006);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    perf_mark("submit");
    if(selection.overlay) selection.overlay(result);
    if(selection.readback) {
    glFinish();
    perf_mark("gpu");
    if(context.driver) context.driver->prepare_readback();
    result.image.width=width;result.image.height=height;
    result.image.rgba.resize(std::size_t(width)*height*4);
    glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,result.image.rgba.data());
    if(auto error=glGetError();error!=GL_NO_ERROR) throw std::runtime_error("OpenGL render/readback error "+std::to_string(error));
    for(unsigned y=0;y<height/2;++y) {
        auto a=result.image.rgba.begin()+std::size_t(y)*width*4;
        auto b=result.image.rgba.begin()+std::size_t(height-1-y)*width*4;
        std::swap_ranges(a,a+width*4,b);
    }
    // Flatten over the opaque diagnostic clear; GDI has no destination alpha.
    if(!key_output && !selection.keep_alpha) for(std::size_t i=3;i<result.image.rgba.size();i+=4) result.image.rgba[i]=255;
    } else if(selection.check_errors) if(auto error=glGetError();error!=GL_NO_ERROR)
        throw std::runtime_error("OpenGL composite draw error "+std::to_string(error));
    if(selection.pick_pass) {
        // Editor::draw_scene_for_picking 005A7700 (docs/ARTIST_VIEWPORT.md section 3): the same nodes in the same order (cache sources, opaque, sorted transparent), each in the
        // flat colour of its counter value (pick::color), without lighting, textures, blending, alpha test, stencil or window masks; CONTAINER::draw_for_picking 584C40 draws
        // only the geometry (EV_SUBGEOM::draw, the text glyphs, a plugin's own render). Back faces are culled for the transparent nodes only (their `backside` argument is
        // false), unless the node's expert asks for back sides. Picture quads, polygon meshes, extrusions, Noggi and text are drawn; the plugin kinds that draw through their own
        // OpenGL entry points (RFxSmoke, the map lines) are not pickable here and say so in the result warnings.
        glFinish();
        glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_TEXTURE_GEN_S);glDisable(GL_TEXTURE_GEN_T);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);
        glDisable(GL_STENCIL_TEST);glDisable(GL_SCISSOR_TEST);glDisable(GL_DITHER);glDisable(GL_LINE_SMOOTH);glDisable(GL_NORMALIZE);glDisable(GL_COLOR_MATERIAL);
        if(context.driver) glDisable(0x809d);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glShadeModel(GL_FLAT);
        glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);glCullFace(GL_BACK);
        glClearColor(0,0,0,0);glClearDepth(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_MODELVIEW);
        pick::Buffer buffer;
        buffer.width=width;buffer.height=height;buffer.view_projection=sort_projection;
        unsigned counter=0;
        const auto flat_batch=[&](unsigned mode,const auto& vertices,auto&& position) {
            glBegin(mode);
            for(const auto& vertex:vertices) {const auto p=position(vertex);glVertex3f(p[0],p[1],p[2]);}
            glEnd();
        };
        const auto pick_item=[&](const DrawItem& item,bool culled) {
            ++counter;
            buffer.items.push_back(item.index);
            const auto rgb=pick::color(counter);
            glColor3ub(rgb[0],rgb[1],rgb[2]);
            const auto& c=source.containers.at(item.index);
            if(!c.geometry_active || geometry_muted[item.index]) return;
            const auto* expert=instance.resolved_expert(item.index);
            glFrontFace(expert && expert->mirror!=0?GL_CW:GL_CCW);
            if(culled && !(expert && expert->backside)) glEnable(GL_CULL_FACE);else glDisable(GL_CULL_FACE);
            glPushMatrix();glLoadMatrixf(item.matrix.data());
            if(c.geometry_kind==3 && item.geometry && !item.geometry->empty) {
                const float h=item.geometry->picture_height*0.5f;
                glBegin(GL_QUADS);glVertex3f(-50,-h,0);glVertex3f(50,-h,0);glVertex3f(50,h,0);glVertex3f(-50,h,0);glEnd();
            } else if(item.geometry && !item.geometry->empty) {
                const auto& geometry=*item.geometry;
                if(geometry.extrusion) {
                    for(const auto& face:*geometry.extrusion)
                        flat_batch(face.primitive.mode,face.primitive.vertices,[](const std::array<float,3>& v){return v;});
                } else if(geometry.noggi && !(c.extrusion_active && c.has_extrusion)) {
                    if(!geometry.noggi->vertices.empty())
                        flat_batch(geometry.noggi->strip?5u:6u,geometry.noggi->vertices,[](const geometry::Vertex& v){return std::array<float,3>{float(v.x),float(v.y),0};});
                } else {
                    for(const auto& primitive:geometry.polygon().primitives)
                        flat_batch(primitive.mode,primitive.vertices,[](const std::array<float,3>& v){return v;});
                }
            } else if(item.text) {
                const bool quads=item.text->atlas!=nullptr;
                for(const auto& glyph:item.text->draws) {
                    if(!glyph.geometry) continue;
                    glPushMatrix();transform(glyph.transformation,false);
                    if(quads) {
                        if(const auto quad=font_atlas_quad(*glyph.geometry)) {
                            glBegin(GL_QUADS);
                            for(const auto& position:quad->positions) glVertex3fv(position.data());
                            glEnd();
                        }
                    } else {
                        for(const auto& batch:glyph.geometry->batches)
                            flat_batch(batch.primitive,batch.vertices,[](const auto& v){return v.position;});
                    }
                    glPopMatrix();
                }
            } else if(c.geometry_kind==4 && (is_rfx_smoke(c) || c.plugin_names==std::vector<std::string>{"3DBorder"} || c.plugin_names==std::vector<std::string>{"3DRoads"}))
                result.warnings.push_back(c.name+": not pickable (the plugin draws through its own OpenGL entry points)");
            glPopMatrix();
        };
        for(const auto index:cache_sources) pick_item(items[index],false);
        for(const auto& node:opaque) pick_item(items[node.container],false);
        for(const auto index:transparent_order) pick_item(items[index],true);
        glFinish();
        buffer.rgb.resize(std::size_t(width)*height*3);buffer.depth.resize(std::size_t(width)*height);
        glPixelStorei(GL_PACK_ALIGNMENT,1);
        glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,buffer.rgb.data());
        glReadPixels(0,0,width,height,GL_DEPTH_COMPONENT,GL_FLOAT,buffer.depth.data());
        if(auto error=glGetError();error!=GL_NO_ERROR) throw std::runtime_error("OpenGL picking pass error "+std::to_string(error));
        result.pick=std::move(buffer);
    }
    result.font_textures=font_accounting;
    if(approximate_clamp) result.warnings.push_back("diagnostic software approximation: CLAMP_TO_EDGE unavailable; border-blended CLAMP is not Viz-equivalent");
    result.image_textures={image_textures.definitions()-font_accounting.definitions,
        image_textures.used_bytes()-font_accounting.used_bytes,
        image_textures.allocated_bytes()-font_accounting.allocated_bytes};
    const auto perf_t2=std::chrono::steady_clock::now();
    scene_textures.clear(); // Last native leases retire their pooled images.
    try{scene_image_pool.rethrow_pending_error();scene_image_pool.cleanup();}
    catch(const std::exception& error){result.warnings.push_back(std::string("image retirement: ")+error.what());}
    image_textures.sweep(); // Physical deletion only with the pass context current.
    if(perf_debug) {
        const auto perf_t3=std::chrono::steady_clock::now();
        std::cerr<<perf_attach;
        std::cerr<<"[perf]   draw="<<std::chrono::duration<double,std::milli>(perf_t2-perf_t1).count()
            <<"ms teardown="<<std::chrono::duration<double,std::milli>(perf_t3-perf_t2).count()<<"ms";
        auto previous=perf_t1;
        for(const auto& [name,at]:perf_marks) {
            std::cerr<<" "<<name<<"="<<std::chrono::duration<double,std::milli>(at-previous).count();
            previous=at;
        }
        std::cerr<<" readback="<<std::chrono::duration<double,std::milli>(perf_t2-previous).count()<<"\n";
        if(!perf_geometry.empty()) {
            std::cerr<<"[perf]    ";
            for(const auto& [name,ms]:perf_geometry) std::cerr<<" "<<name<<"="<<ms;
            std::cerr<<"\n";
        }
        perf_reported=std::chrono::steady_clock::now();
    }
    return result;
}
Image font_preview(const Font& font,std::string_view text,const PlainTextOptions& options,unsigned lod,unsigned width,unsigned height) {
    if(!width || !height || width>8192 || height>8192) throw std::runtime_error("invalid font preview dimensions");
    const auto placed=layout_plain_text(font,text,options);
    struct Draw {const CachedFontSubgeometry* geometry;float x,y;};
    std::vector<Draw> draws;
    double left=0,right=0,bottom=0,top=0;
    bool any=false;
    for(const auto& character:placed) {
        const auto* sub=select_font_subgeometry(font.characters.at(character.code).geometry,2,lod);
        if(!sub || sub->batches.empty()) {
            if(character.code==32) continue;
            throw std::runtime_error("missing cached preview glyph "+std::to_string(character.code));
        }
        if(sub->draw_mode>1) throw std::runtime_error("font preview requires untextured, uncolored polygon LOD");
        for(const auto& batch:sub->batches) {
            if(batch.primitive>9) throw std::runtime_error("invalid cached glyph primitive");
            for(const auto& vertex:batch.vertices) {
                const double x=vertex.position[0]+character.x,y=vertex.position[1]+character.y;
                if(!std::isfinite(x) || !std::isfinite(y)) throw std::runtime_error("nonfinite preview glyph");
                if(!any) {left=right=x;bottom=top=y;any=true;}
                left=std::min(left,x);right=std::max(right,x);bottom=std::min(bottom,y);top=std::max(top,y);
            }
        }
        draws.push_back({sub,character.x,character.y});
    }
    if(!any) throw std::runtime_error("font preview has no vertices");
    const double cx=(left+right)*0.5,cy=(bottom+top)*0.5;
    const double half_height=std::max({(top-bottom)*0.6,(right-left)*0.6*height/width,1.0});
    const double half_width=half_height*width/height;
    Context context(width,height);
    glViewport(0,0,width,height);glClearColor(0.04f,0.06f,0.09f,1);glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(cx-half_width,cx+half_width,cy-half_height,cy+half_height,-1000,1000);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();glColor3f(1,1,1);
    for(const auto& draw:draws) {
        glPushMatrix();glTranslatef(draw.x,draw.y,0);
        for(const auto& batch:draw.geometry->batches) {
            glBegin(batch.primitive);
            for(const auto& vertex:batch.vertices) glVertex3fv(vertex.position.data());
            glEnd();
        }
        glPopMatrix();
    }
    glFinish();Image image;image.width=width;image.height=height;image.rgba.resize(std::size_t(width)*height*4);
    glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,image.rgba.data());
    if(glGetError()!=GL_NO_ERROR) throw std::runtime_error("font preview OpenGL failure");
    for(unsigned y=0;y<height/2;++y) {
        auto a=image.rgba.begin()+std::size_t(y)*width*4;
        auto b=image.rgba.begin()+std::size_t(height-1-y)*width*4;
        std::swap_ranges(a,a+width*4,b);
    }
    for(std::size_t i=3;i<image.rgba.size();i+=4) image.rgba[i]=255;
    return image;
}
}
