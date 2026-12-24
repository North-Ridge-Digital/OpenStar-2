#pragma once
#include "videlicet/runtime.hpp"
#include "videlicet/text.hpp"
#include "videlicet/picture_load_policy.hpp"
#include "videlicet/pick.hpp"
#include <array>
#include <atomic>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>

namespace videlicet::runtime {class PictureData;}
namespace videlicet::render {
struct Image {
    unsigned width=0, height=0;
    std::vector<std::uint8_t> rgba;
    unsigned source_format=0; // Original GL pixel format; RGBA conversion must not erase this.
    // Non-RGBA formats stay native at upload: storage quantization and border
    // alpha differ from RGBA. rgba remains the CPU/export view.
    std::vector<std::uint8_t> native_pixels;
    // Present only for decoded pool assets, not generated frame/readback images.
    std::optional<runtime::PictureLoadPolicy> picture_load_policy;
    std::optional<scene::Georeference> georeference;
    unsigned texture_format() const {return native_pixels.empty()?0x1908:source_format;}
    const std::uint8_t* texture_pixels() const {return native_pixels.empty()?rgba.data():native_pixels.data();}
};
Image decode_image(const peak::File& file);
// Snapshot initialized ordinary runtime pixels; no fabricated blank allocation.
Image image_from_picture_data(const runtime::PictureData& data);
void save_png(const std::filesystem::path& path, const Image& image);
struct Result {
    Image image;
    std::size_t drawn=0, skipped=0;
    std::vector<std::string> warnings;
    std::string driver;
    // Ordinary images only, before diagnostic pass teardown; excludes font
    // atlases. Recovered engine estimates, not modern GPU measurements.
    struct ImageTextureAccounting {
        std::size_t definitions=0;
        std::uint32_t used_bytes=0,allocated_bytes=0;
    } image_textures;
    ImageTextureAccounting font_textures; // Atlas-only share of the same pass manager.
    std::size_t released_picture_sources=0; // Ordinary owner CPU releases after successful definition.
    // Embedded resource owners marked by supported ordinary projection paths,
    // before draw/key/expert gates. Not pixel-occlusion or draw-count feedback.
    std::vector<std::size_t> visible_dynamic_images;
    // Successfully defined embedded dynamic textures. Allows the owning
    // session to apply PICTURE force-free policy after draw, before readback.
    std::vector<std::size_t> defined_dynamic_images;
    struct LayoutChange {
        std::size_t container,reference;
        scene::Vec3 before,after;
        float reference_extent,distance;
    };
    // Diagnostic snapshot of supported Autofollow callbacks in this pass.
    std::vector<LayoutChange> layout_changes;
    struct TextBGChange {
        std::size_t container,reference;
        float width,height;
        scene::Vec3 position;
        bool active;
    };
    std::vector<TextBGChange> textbg_changes;
    // NavScale (10001590) outputs of this pass: the navigator distance FocusOnMap
    // kept and the uniform scaling applied to the plugin's container.
    // `scale` is what OnExecPerField (or an 'RFSH' from a label design) computes. `per_field` is false when
    // CONTAINER::calculate_local_data never visits the container (a template under an inactive container):
    // the scaling is then applied only to containers in FrameSelection::measure, the designs RFSH reaches.
    struct NavScaleChange {
        std::size_t plugin,container;
        float distance,scale;
        bool per_field=true;
    };
    std::vector<NavScaleChange> navscale_changes;
    // FocusOnMap (UpdateCameraNow 100018E0 -> CNavigatorCamera::Update): the render
    // camera it drives was moved over the live map window centre at the navigator
    // distance (docs/NAVIGATOR_NAVSCALE.md). `authored` is the saved camera position.
    struct FocusCameraChange {
        std::size_t plugin,camera_slot;
        scene::Vec3 authored,position;
        float distance;
    };
    std::vector<FocusCameraChange> focus_camera_changes;
    // Opt-in pre-geometry submission state; not a fragment-coverage trace.
    struct MaskSubmission {
        std::size_t container=0;
        bool cache_pass=false,stencil_enabled=false,scissor_enabled=false,alpha_test=false;
        unsigned source=0,target=0;
        float inherited_alpha=1,material_alpha=1;
        int stencil_function=0,stencil_reference=0,stencil_compare_mask=0,stencil_write_mask=0;
        std::array<int,3> stencil_operations{};
        std::array<int,4> scissor{};
        std::array<float,16> modelview{};
    };
    std::vector<MaskSubmission> mask_submissions;
    // FrameSelection::measure results: lbb xyz, rtf xyz; absent when empty.
    std::map<std::size_t,std::array<float,6>> measured;
    // Also for FrameSelection::measure containers: geometry parameters and
    // active state after this pass's layout callbacks (TextBG writes).
    std::map<std::size_t,std::map<std::string,float>> measured_parameters;
    std::map<std::size_t,bool> measured_visibility;
    // FrameSelection::screen_data: CONTAINER::calculate_and_get_bounding_box 58E720's four corners of the subtree box (rtf, (r,b,f), lbf, (l,t,f)),
    // multiplied by the container's matrix and projected by Vertex3D::project 4C4300 (window pixels, y up; a corner behind the camera keeps its
    // world position, as the original ignores the return); `texture_size` is the size of the container's texture image (get_local_texture(0)).
    struct ScreenCorners {
        std::array<std::array<float,3>,4> corner{};
        std::optional<std::array<unsigned,2>> texture_size;
        bool text=false;     // a text geometry: the corners are the font's 'L' box (get_screen_data 674790), and set_screen_size scales x by the y factor
        bool no_font=false;  // a text geometry without a font: get_screen_data fails before writing its outputs
        // get_screen_data's text position: the container's origin through its matrix, projected (world position when behind the camera)
        std::array<float,3> origin{};
        // set_screen_position 675F90: CONTAINER::get_parent_matrix (the parent chain, no camera) and the camera's result matrix (P*V,
        // Camera_base::Load_Matrix) that Vertex3D::unproject 4C5010 hands to gluUnProject
        std::array<float,16> parent_world{};
        std::array<float,16> projection{};
    };
    std::map<std::size_t,ScreenCorners> screen_corners;
    // FrameSelection::statistics: containers, vertices, primitives of each subtree; the reason a subtree is not counted
    std::map<std::size_t,std::array<int,3>> statistics;
    std::map<std::size_t,std::string> statistics_unsupported;
    // WPosition (updateMapPosition 10001C00) projected position per owner container, before any settled
    // plugin move is honoured: the m_InitialPos that WPosition sends I2DataPointDesign as 'LALO'.
    std::map<std::size_t,scene::Vec3> wposition_positions;
    // FrameSelection::pick_pass: the second, flat coloured drawing of the editors' picking (docs/ARTIST_VIEWPORT.md section 3).
    std::optional<pick::Buffer> pick;
};
// Supported scene visualization subset; defaults to the scene's selected camera.
// output_aspect=0 uses square pixels; positive values describe display aspect
// independently of raster dimensions. Authored scene aspect can override it.
struct FrameSelection {
    // Explicit recovered replay profile, not a hardware auto-detection policy.
    // Multipass selects System capability 4=false and an absent separate-blend
    // entry point. Separate profiles select capability 4=true; the constant
    // profile also selects capability 5=true. Required entry points and
    // destination alpha must exist; key is preserved in image.rgba alpha.
    enum class KeyOutput { disabled, multipass_without_separate_blend,
                           separate_blend, separate_blend_and_constant_alpha };
    KeyOutput key_output=KeyOutput::disabled;
    // With key_output disabled the colour passes still accumulate destination
    // alpha (opaque items write theirs, transparent ones add with ONE,ONE), which
    // is the preshaped key the engine's back buffer carries. false flattens it to
    // 255 at readback (the RGB diagnostic); true reads it back untouched.
    bool keep_alpha=false;
    // RENDER_EDITOR calls Editor::draw_key after draw_scene;
    // RENDER_TEXTURE calls only draw_scene, retaining its auto-key gates.
    bool run_auto_key_pass=true;
    // CONFIGURATION_DATA +1358; installed VIZ.cfg enables this. MSAA
    // suppresses ordinary contour AA; SAA accumulation remains unimplemented.
    bool line_antialias=true;
    unsigned samples=1; // Explicit diagnostic sample count; >1 requires driver MSAA.
    // System::open_dummy_window initial capability values. Explicit replay
    // inputs until the full legacy hardware-policy layer is reconstructed;
    // neither flag is the GL multisample-support capability (15).
    struct TransparencyCapabilities {bool capability2=false,capability18=true;};
    TransparencyCapabilities transparency_capabilities;
    std::optional<unsigned> camera; // zero-based engine camera slot
    std::optional<std::size_t> excluded_subtree; // preDraw draw-me=false owner
    std::optional<std::array<float,4>> clear_color; // explicit pass clear; default remains diagnostic
    // Explicit stencil clear value; default is this scene's mask_invert.
    // recompute_camera 62FB20 takes the frame clear from layer 0, 6 or 12.
    std::optional<int> clear_stencil;
    // Diagnostic shared-target layer pass: retain prior RGB, clear depth/stencil.
    // Not a multi-scene scheduler or hardware-partitioned layer implementation.
    bool preserve_color=false;
    // Composite intermediates stay on the GPU. The final pass reads the target.
    bool readback=true;
    // Without readback, check glGetError at the end of the pass. A live program
    // frame defers this: each query drains the driver's queue, which would
    // serialize our CPU work with the driver's (ProgramOutput checks instead).
    bool check_errors=true;
    bool trace_mask_submissions=false; // diagnostic GL queries, disabled by default
    // Containers to measure like CONTAINER::calculate_bounding_box 58AB30:
    // root-local subtree bounds after this pass's layout (Result::measured).
    std::vector<std::size_t> measure;
    // Containers whose screen rectangle TRANSFORMATION::get_screen_data 674790 projects (Result::screen_corners).
    std::vector<std::size_t> screen_data;
    // Containers whose subtree CONTAINER::get_statistics counts (Result::statistics): docs/ARTIST_GL.md. Empty in every ordinary path.
    std::vector<std::size_t> statistics;
    // Stop after layout and measurement; nothing is drawn or read back.
    bool measure_only=false;
    // The editors' picking pass (Editor::draw_scene_for_picking 005A7700): after the colour passes and their readback the visible containers are drawn again in flat
    // colours, in the same order (cache sources, opaque, sorted transparent), and colours and depths are read back into Result::pick. Off in every render path of the engine
    // and the sweeps: the colour image of the pass is the same with it on or off.
    bool pick_pass=false;
    // Called after the scene passes and before the readback, with the frame's OpenGL state current (projection * view loaded): what the editors draw over the scene
    // (docs/ARTIST_VIEWPORT.md section 5). Empty in every other render path.
    std::function<void(const Result&)> overlay;
    // The side views (Viewingcamera, docs/ARTIST_VIEWPORT.md section 7) draw the scene through their own orthographic camera instead of one of the scene's: the view
    // matrix, the frustum and the clip planes replace the scene camera's. Empty in every other render path.
    struct ViewOverride {
        std::array<float,16> view{};
        std::array<double,4> frustum{};
        float near_clip=1,far_clip=20000;
        // The object editors' Generalcamera is a perspective camera (docs/ARTIST_GL.md): the frustum is then glFrustum's. Off for the side views.
        bool perspective=false;
    };
    std::optional<ViewOverride> view_override;
    // Called once with the camera loaded (projection * view in the projection matrix, identity modelview) before anything of the scene is drawn: the side views' grid and
    // zoom rectangle (do_redraw 00653B80 draws them before Editor::draw_scene). Empty in every other render path.
    std::function<void()> underlay;
};
// Caller-owned snapshots for embedded PICTURE resources, keyed by owning
// container. Reuse across passes/frames; never confuse them with pool paths.
namespace detail {struct DerivedCache;}
// Pool images and fonts decoded ahead of the first frame, keyed exactly as a
// decoded-asset set keys them. Holds no GL or scene state; safe to produce on
// a worker thread and hand to a session on the render thread.
struct PrefetchedAssets {
    std::map<std::string,Image> images;
    std::map<std::string,Font> fonts;
};
// The pool IMAGE*/FONT* references a scene names at load time (initial texture
// and font references). Cheap, pure; read the scene on the thread that owns it.
struct AssetRefs {
    std::vector<std::string> images,fonts;
    // Shapefiles the map plugins read (3DBorderManager/3DRoadsManager SHPfile,
    // I2RoadLabelManager FileName) as saved in the scene, and whether the .dbf is used.
    std::vector<std::pair<std::string,bool>> shapes;
};
AssetRefs asset_refs(const scene::Scene& source);
// Decodes `refs` from `pool` with the same functions and keys the render pass
// uses on demand. Missing or undecodable assets are skipped so the on-demand
// path still reports them exactly as before. `cancel` is polled between assets.
PrefetchedAssets prefetch_assets(const AssetRefs& refs,const std::filesystem::path& pool,const std::atomic<bool>* cancel=nullptr);
struct EmbeddedTexture {
    unsigned name=0,width=0,height=0,format=0;
};
struct FrameResources {
    // Opt-in immutable-pool snapshot for offline exports. Clear/recreate when
    // assets change; this is not Viz's mutable picture/texture lifetime cache.
    struct DecodedAssets {
        DecodedAssets();
        // Process-unique; tags GL objects derived from these assets in a
        // context shared by several scenes, so names never alias across them.
        const std::uint64_t id;
        std::map<std::string,Image> images;std::map<std::string,Font> fonts;
        // Adds prefetched assets this set does not already hold (an on-demand
        // decode wins; both decode the same file identically).
        void adopt(PrefetchedAssets&& assets) {
            for(auto& [key,image]:assets.images) images.try_emplace(key,std::move(image));
            for(auto& [key,font]:assets.fonts) fonts.try_emplace(key,std::move(font));
        }
        // Cross-frame memo of pure derivations from these assets (created lazily).
        std::shared_ptr<detail::DerivedCache> derived;
    };
    std::shared_ptr<DecodedAssets> decoded_assets;
    std::map<std::size_t,Image> embedded_images;
    // Capture targets rendered directly into this output context (render_into
    // live path): sampled without CPU readback or upload.
    std::map<std::size_t,EmbeddedTexture> embedded_textures;
    std::optional<double> video_aspect;
};
// The key a decoded-asset set files a pool reference under, and the load that
// files it: decodes on first use, exactly as the render pass does, so any
// consumer that needs an image's pixels or size shares one decode with it.
std::string asset_key(const std::filesystem::path& pool,const std::string& ref);
const Image& load_pool_image(FrameResources::DecodedAssets& assets,const std::filesystem::path& pool,const std::string& ref);
Result frame(const runtime::Instance& instance, const std::filesystem::path& pool,
             unsigned width=960, unsigned height=720,double output_aspect=0,
             const FrameSelection& selection={},const FrameResources& resources={});
namespace detail {struct Context;}
// Reuses one graphics context across render() calls (recreated only if a
// caller requests different dimensions/samples), for the plain diagnostic
// path the way CameraTextureSession already does for the --video path.
class ProgramOutput;
class RenderSession {
public:
    RenderSession();
    ~RenderSession();
    Result render(const runtime::Instance& instance,const std::filesystem::path& pool,
                  unsigned width=960,unsigned height=720,double output_aspect=0,
                  const FrameSelection& selection={},const FrameResources& resources={});
    // One layer of a program frame drawn into the shared output framebuffer.
    Result render_into(ProgramOutput& output,const runtime::Instance& instance,const std::filesystem::path& pool,
                       double output_aspect,const FrameSelection& selection);
    std::uint64_t assets_id() const {return assets_->id;}
    FrameResources::DecodedAssets& assets() {return *assets_;}
    // Hands the session's own decoded-asset set assets decoded ahead of time.
    void adopt_assets(PrefetchedAssets&& assets) {assets_->adopt(std::move(assets));}
private:
    std::unique_ptr<detail::Context> context_;
    // Used when the caller supplies no decoded-asset snapshot.
    std::shared_ptr<FrameResources::DecodedAssets> assets_=std::make_shared<FrameResources::DecodedAssets>();
};
struct VideoConfiguration {
    unsigned width=0,height=0;
    double aspect=0;
    bool interlaced=false;
    unsigned render_method=0;
    std::optional<std::uint32_t> default_key_mode;
    // VIZ.cfg render option preshaped_key (gp_CONFIGURATION renderoption_preshaped_key).
    // 62FB20 consults it only for key mode 4; unknown keeps that mode unsupported.
    std::optional<bool> preshaped_key;
    // Explicit original capability replay for camera producers. Required for
    // RGBA; disabled retains the earlier RGB-only diagnostic behavior.
    FrameSelection::KeyOutput capture_key_profile=FrameSelection::KeyOutput::disabled;
    // Same capability replay for the main (program) frame: disabled keeps the
    // RGB diagnostic (alpha flattened to 1); a separate-blend profile keeps the
    // key the engine writes into destination alpha, as the ScenePreview grabs do.
    FrameSelection::KeyOutput main_key_profile=FrameSelection::KeyOutput::disabled;
    // Main frame keeps the framebuffer's accumulated alpha (see FrameSelection::keep_alpha).
    bool main_keep_alpha=false;
    // Engine render-context sample count for capture and composite passes.
    // OCS_Context::Create 6C0930 requests WGL_SAMPLES_ARB 8 for the output
    // window (geForceHack is never set), and recompute_camera 62FB20 then
    // enables GL_MULTISAMPLE every frame, which 577780 reads to suppress
    // global line-AA transparency. 1 keeps the single-sampled diagnostic model.
    unsigned samples=1;
    // Refuse (instead of seeding transparent black) when a dynamic capture would sample a peer
    // whose contents were never captured or cleared. Contents are unspecified by the engine.
    bool strict_dynamic_peers=false;
};
// Instance must outlive this session. CPU snapshots persist across frame calls,
// and the final composite pass now reuses one graphics context across calls
// (recreated only if a caller requests different output dimensions) instead
// of creating and tearing one down every frame.
class CameraTextureSession {
public:
    CameraTextureSession(runtime::Instance& instance,VideoConfiguration video);
    ~CameraTextureSession();
    Result render(const std::filesystem::path& pool,unsigned width,unsigned height);
    // Camera captures as render(), then the scene pass drawn into the shared
    // program framebuffer with `composite` (clear/preserve/readback) instead
    // of this session's own composite context.
    Result render_into(ProgramOutput& output,const std::filesystem::path& pool,const FrameSelection& composite);
    const FrameResources& resources() const {return resources_;}
    // Hands this session's decoded-asset set assets decoded ahead of time.
    void adopt_assets(PrefetchedAssets&& assets) {resources_.decoded_assets->adopt(std::move(assets));}
private:
    struct GpuTarget;
    // Runs the dynamic-image capture passes; returns their warnings. A live
    // output context enables GPU capture targets in that context.
    std::vector<std::string> capture(const std::filesystem::path& pool,detail::Context* live_context=nullptr);
    runtime::Instance& instance_;
    VideoConfiguration video_;
    FrameResources resources_;
    runtime::DynamicImageScheduler scheduler_;
    std::unique_ptr<detail::Context> composite_context_;
    // Camera-capture pass contexts, keyed by {width,height,samples}.
    std::map<std::array<unsigned,3>,std::unique_ptr<detail::Context>> capture_contexts_;
    std::map<std::size_t,std::unique_ptr<GpuTarget>> gpu_targets_;
    void* gpu_target_context_=nullptr;
};
// One program frame in a single framebuffer, as RENDER_EDITOR::do_redraw
// 62A8A0 draws it: calculate_zsort 62FF40 clears color/depth/stencil once,
// then every occupied layer 0..12 draws back to front, with zbuffer_clear
// 62D3B0 (depth + stencil only) before each layer after the first. Layers
// see earlier layers' color; nothing is read back unless asked.
class ProgramOutput {
public:
    ProgramOutput(unsigned width,unsigned height,unsigned samples);
    ~ProgramOutput();
    ProgramOutput(const ProgramOutput&)=delete;
    ProgramOutput& operator=(const ProgramOutput&)=delete;
    unsigned width() const;
    unsigned height() const;
    unsigned samples() const;
    detail::Context& context();
    // Resolves the frame and reads it back (RENDERER SNAPSHOT), alpha flattened
    // like the single-scene readback. Empty frames still clear first.
    // keep_alpha: preserve framebuffer alpha (key output) instead of flattening it to 255.
    Image read(bool keep_alpha=false);
    // The resolved frame as VideoOutStar::OutputFieldFromFramebufferPlain 00725930 reads it into the TSii slot:
    // glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE) straight into `destination` (w*h*4 bytes), rows bottom-up,
    // framebuffer alpha (the key) kept.
    void read_gl_order(std::uint8_t* destination);
    // The frame as the stock engine leaves it in the TSii slot: rows top-down (the first row is the top of the picture), alpha kept. Measured on the unit
    // (integration run stockref-viz, 2026-12-19): stock draws the on-air frame upside down before VideoOutStar's glReadPixels, so the slot is top-down
    // although the read is in GL order (docs/TSII_OUTPUT.md "Row order").
    void read_slot_order(std::uint8_t* destination);
    // Blits the resolved frame to a window's client area and swaps its buffers.
    // False if the window cannot share this context's pixel format.
    bool present(void* window);
    // Clears the frame when no layer drew (calculate_zsort still clears).
    void clear(const std::array<float,4>& color,int stencil);
    // Releases reused GL objects of asset sets no longer in `live`.
    void prune(const std::vector<std::uint64_t>& live);
    // Pending GL error as text, or empty. Drains the driver queue: call rarely.
    std::string take_error();
private:
    std::unique_ptr<detail::Context> context_;
    std::optional<std::uintptr_t> window_format_; // window whose pixel format was set
};
// recompute_camera 62FB20 frame clear color from the MAIN layer (6) scene;
// no MAIN scene clears to zero. key_mode is the scene's alpha_clear_value.
std::array<float,4> program_clear_color(const runtime::Instance* main_scene,
                                        std::optional<std::uint32_t> default_key_mode,
                                        std::optional<bool> preshaped_key,std::string* warning=nullptr);
// Recovered Temo per-field subset for local, static textures. Only image
// geometry is resized; other owner geometry receives tile mapping alone.
// Call after animation and before camera/main render passes. Instance must outlive it.
class TemoImageSession {
public:
    explicit TemoImageSession(runtime::Instance& instance):instance_(instance) {}
    // With `assets`, the tile-sheet's size comes from (and fills) that decoded-
    // asset set instead of a private throwaway decode of the same file.
    std::vector<std::string> update(const std::filesystem::path& pool,FrameResources::DecodedAssets* assets=nullptr);
private:
    struct State {int horizontal=-1,vertical=-1;std::vector<float> x,y;};
    runtime::Instance& instance_;
    std::map<std::size_t,State> states_;
    std::map<std::string,std::array<unsigned,2>> dimensions_;
};
// Diagnostic fitted view of cached polygon glyphs; not the scene camera path.
Image font_preview(const Font& font,std::string_view text,const PlainTextOptions& options,
                   unsigned lod,unsigned width=960,unsigned height=240);
}
