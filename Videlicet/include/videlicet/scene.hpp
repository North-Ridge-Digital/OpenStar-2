#pragma once

#include "videlicet/peak.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <array>
#include <map>
#include <variant>

namespace videlicet::scene {
struct Georeference {
    // SDK EvGeoRefType: none,satellite,polar,GeoTIFF,Vizmaps,spline,radar,
    // unprojected,plugin. Classification is not projection support.
    std::uint32_t type=0;
    peak::TagTree serialized;
};
Georeference read_georeference(const peak::TagTree&,std::size_t index);
struct SubsceneImage {
    std::uint32_t scene_type=0,viewer=0,camera=1,light=1;
    // Load resets update mode to AUTO (0); constructor alone uses CHANGE (1).
    std::uint32_t update_mode=0;
    bool always_visible=false,draw_me=false;
    std::uint32_t crop_mode=0;
    float crop_width=100,crop_height=100,crop_x=0,crop_y=0; // percentages
    std::string scene_name;  // 074E m_OtcSceneName (subSceneImageData::Load 00663C70)
};
std::optional<SubsceneImage> read_subscene_image(const peak::TagTree& tags);
struct DynamicImage {
    std::uint32_t type=0,format=0,width_mode=4,height_mode=4;
    std::uint32_t width=0,height=0;  // 0713 / 0714, the saved picture size
    bool force_free_image_data_after_define=false; // 0762, PICTURE +DD.
};
std::optional<DynamicImage> read_dynamic_image(const peak::TagTree& tags);

struct Vec3 {
    float x = 0, y = 0, z = 0;
};

struct Transform {
    std::optional<Vec3> position;
    std::optional<Vec3> rotation;
    std::optional<Vec3> scaling;
    std::optional<Vec3> center;
    std::optional<float> alpha; // Runtime pose field; loaded from container ALPHA (0900), not TRANSFORMATION.
    std::optional<std::uint32_t> geometry_slot;
    std::optional<std::uint32_t> material_slot;
};

struct BezierHandle {
    float left_angle = 0, left_weight = 0.3f;
    std::uint32_t left_mode = 0;
    float right_angle = 0, right_weight = 0.3f;
    std::uint32_t right_mode = 0, extra = 0;
};

struct Keyframe {
    float time = 0;
    std::vector<float> value;
    bool has_easing = false;
    BezierHandle shape;
    BezierHandle speed{0, 0.3f, 1, 0, 0.3f, 1, 0};
    std::uint8_t time_locked = 0, speed_enabled = 0; // 0C21 / 0C2F, AN_KEY_POS::Load
    std::string name; // 0C1F; named-key lookup used by DataKeyTime.
    std::uint32_t extra_spins = 0, interpolation = 0; // rotation keys 0C34 / 0C35 (AN_KEY_ROTATE::Load; 1 = QUATERNION)
};

struct Channel {
    std::uint8_t property = 0;
    bool runtime_fed = false;
    bool swing = false, loop = false;
    std::uint32_t loop_count = 2;
    std::vector<Keyframe> keys;
};

struct EventKey {
    double time=0;
    std::int32_t value=0,direction=0;
    float pause_length=0;
    std::string name;
};
// AN_KEY_ACTION (token 0C53, Load 447E40): 0C01 command text, 0C02 time, 0C54 mode (1 = TASK, run in a thread),
// 0C6C direction (0 both, 1 forward, 2 reverse), 0C1F name, 0C74 use count down, 0C75 count down value.
struct ActionKey {
    double time=0;
    std::string text,name;
    std::int32_t mode=0,direction=0;
    bool use_count_down=false;
    std::int32_t count_down_value=0;
};
// A director's action actor (AN_ACTION, 1200: 1201 name, 1202 the AN_CHANNEL_ACTION 0C52 with its keys).
struct ActionChannel {
    std::string name;
    std::vector<ActionKey> keys;
};
struct Timeline {
    std::string name;
    float start = 0;
    float duration = 0;
    bool open = false;
    bool auto_start = false;
    std::vector<EventKey> events{}; // serialized event-channel order
    std::vector<ActionChannel> actions{}; // the director's action actors in saved order
};

struct ParameterChannel {std::string name;std::uint8_t kind=0;Channel channel;};

// Stage SOUND object (AN_SOUND_CHANNEL::Save 45AE70, token 1720): 1721 track,
// 1702 clip channel (keys 0C70: 0C02 time, 0C1F name, 1705 clipname, 1706
// start, 1707 end), 1723 balance and 1724 volume float channels. 1709 names
// the owning director.
struct SoundClipKey {double time=0;std::string name,clipname;float start=0,end=0;};
struct SoundTrack {
    std::string director;
    std::uint32_t channel=0; // zero-based track index
    std::vector<SoundClipKey> clips;
    Channel volume,balance;
};

struct Container {
    struct TextState {
        std::string text,font_reference;
        float kerning=0,line_spacing=0,word_spacing=0,box_width=500,box_height=500;
        std::optional<std::uint32_t> orientation; // default comes from configuration
        std::uint32_t vertical_orientation=6;
        bool box_active=false,wrap_any_character=false,wrap_height=true,fixed_kerning=false;
        std::int32_t font_style=-1;
        std::int32_t text_quality=0;
        std::optional<std::int32_t> bounds_method; // 0276; absence has configuration-dependent loader behavior
        float sharpen=0;
        bool has_character_properties=false;
        bool drop_shadow=false,use_soft_shadow=false;
        float shadow_direction=320,shadow_distance=10,shadow_z=-0.5f;
        std::uint32_t soft_shadow_level=1;
        std::optional<std::array<float,4>> shadow_color;
        struct CharacterProperties {
            float kerning=0,alpha=1;
            Vec3 color{1,1,1},position{},rotation{},scaling{1,1,1},center{};
            std::uint32_t use_alpha=0,use_color=0,use_position=0,use_rotation=0,use_scaling=0,use_center=0;
            bool center_updates_position=false;
            bool has_animation=false;
            bool affects_plain_render() const {
                return has_animation || kerning!=0 || use_alpha || use_color || use_position || use_rotation || use_scaling || use_center;
            }
        };
        std::vector<CharacterProperties> character_properties;
        // Preserve unsupported fields without treating them as executed layout.
        std::map<std::uint8_t,std::vector<std::uint8_t>> stored_fields;
    };
    std::optional<TextState> text_state;
    bool reverse_rotation_order=false; // 034E: nonzero selects Z,Y,X
    bool priority_active=false; // 031F: grouped transparent sorting, not a z offset
    std::string name;
    // Absent token and explicitly empty director name have different meaning.
    std::optional<std::string> director_name;
    std::optional<std::size_t> parent;
    std::vector<std::size_t> children;
    bool visible = true;
    bool geometry_active = false; // 0306; separate from subtree activation 0310
    bool texture_active = false; // 0307; first texture slot (multitexture pending)
    bool cache_source_active=false,cache_target_active=false; // 0315/0316
    struct WindowMask {
        float x=0,y=0,width=10,height=10; // viewport percentages, top-left origin
        bool inherit=true,tracking=false,animated=false;
        std::string track_container;
        std::array<Channel,4> channels; // 2621..2624: x,y,width,height
    };
    bool window_mask_active=false; // 034D
    std::optional<WindowMask> window_mask; // 2600
    // CONTAINER::Load 578FF0 token 11008 (2B00) -> SHADER; 2B02 is its
    // SHADER_PLUGIN (SHADER_PLUGIN::Load 478A50: 021E plugin name, 021F
    // Load_Parameter, 2B03 AN_SHADER_PLUGIN). Uniform-only parameters that the
    // plugin recomputes are stored as authored; only scalar values are kept.
    struct Shader {
        std::string plugin;
        std::map<std::string,float> floats; // 0221 type 1 -> 0222
        std::map<std::string,std::int32_t> integers; // type 2 -> 0223
        std::map<std::string,bool> bools; // type 3 -> 0224
        std::vector<ParameterChannel> parameter_channels; // 2B03: 021F name + 0C03 channel
    };
    bool shader_active=false; // 0356
    std::optional<Shader> shader; // 2B00
    std::optional<std::uint32_t> cache_source_layer,cache_target_layer; // 0902/0903; full stored bitsets
    bool extrusion_active = false; // 0320; geometry rebuilding also requires an extrusion object.
    bool has_extrusion = false; // 1400
    struct ExpertState {
        bool wireframe=false,outline=false,line_antialias=true;
        bool zbuffer_draw=true; // 100C; EXPERT +40, depth writes (not depth testing).
        bool backside=false; // 1002; +38, permit back-facing polygons.
        bool twosided_lighting=false; // 1007; +3B, effective only when culling is bypassed.
        bool separate_specular=false; // 1011; +50, add specular after texture application.
        std::uint32_t render_mode=1; // 1010; +48, ADD/BLEND/SUBTRACT/REV_SUBTRACT/MULTIPLY/REV_MULTIPLY.
        std::uint32_t transparency_mode=0; // 1012; +54, blend/mask/automatic.
        bool transparency_mask(bool capability2,bool capability18) const {
            // EXPERT::get_actual_transparency_mode 5C1370.
            return transparency_mode==1 || (transparency_mode==2 && capability2 && !capability18);
        }
        std::uint32_t shade_model=0x1d01; // 1013; +58, GL_SMOOTH (or GL_FLAT).
        std::int32_t mirror=0; // 100A; +44, zero=CCW front, nonzero=CW front.
        float wireframe_width=1;
    };
    std::optional<ExpertState> expert; // Local 1000 object; inheritance/activation is separate.
    bool expert_active=false; // 031B; not a gate on calculate_local_data expert inheritance.
    struct KeyState {
        bool draw_rgb=true,draw_key=true,automatic_alpha=true,alpha_as_key_only=false;
        float alpha=1;
        std::uint32_t render_mode=1; // Constructor BLEND; KEY::Load resets to ADD before reading.
        bool has_animation=false;
    };
    std::optional<KeyState> key; // 0901
    bool key_active=false; // 030D; unlike expert state, gates local key ownership.
    struct Extrusion {
        struct Path {
            struct Point {Vec3 position{},control_left{},control_right{};BezierHandle handle;};
            bool closed=false,interpolate=false;
            float closeness=0.5f;
            std::vector<Point> points{Point{},Point{Vec3{0,0,-10},{},{},{}}};
        };
        bool backface=true,follow_path=false,expert_mode=false,bevel_back=true;
        float shading_angle=30,bevel_size=0,bevel_closeness=2;
        std::uint32_t bevel_type=0;
        Path expert,simple;
    };
    std::optional<Extrusion> extrusion;
    Transform transform;
    std::vector<Channel> channels;
    std::vector<std::string> plugin_names;
    std::vector<std::string> texture_refs;
    std::optional<std::uint32_t> geometry_kind;
    struct Polygon {
        struct Handle {float length=0,default_angle=0,weight=0.5f,angle=0;std::array<float,2> position{};};
        struct Point {std::uint16_t state=0;std::array<float,2> position{};std::vector<Handle> handles;};
        struct Spline {
            std::uint16_t state=2048;
            std::int32_t style=0;
            double closeness=0.5;
            std::array<float,4> range{-50000,-50000,50000,50000};
            std::vector<Point> points;
        };
        std::int32_t max_splines=1,declared_splines=0;
        bool has_animation=false;
        std::vector<Spline> splines;
    };
    std::optional<Polygon> polygon;
    std::uint32_t geometry_detail_setting=999;
    float geometry_lod_scale=0;
    std::map<std::string, float> geometry_parameters;
    std::vector<ParameterChannel> geometry_parameter_channels;
    std::map<std::string, std::uint32_t> geometry_colors; // Raw little-endian RGBA, never float-converted.
    // Type-17 raw 0271 records, including any length/header bytes. The original
    // loader distinguishes file encodings; do not guess a blob layout here.
    std::map<std::string, std::vector<std::uint8_t>> geometry_data;
    std::optional<std::array<float,4>> color;
    bool material_enabled = false;
    bool material_lit = false;
    bool alpha_active = false; // 030C gates the separate 0900 alpha object.
    bool alpha_animated = false;
    bool animation_block = false;  // C07 present (AN_CONTAINER has_animation)
    float animation_offset = 0;    // C29 inside C07: AN_CONTAINER::offset
    std::optional<std::string> material_reference;
    // 0309: a pooled geometry (CONTAINER::Load 578FF0 prefixes "GEOM*" when the
    // stored location lacks it, then Pool::Create on the geometry pool). Resolved
    // against a pool by runtime::apply_pool_geometry_references.
    std::optional<std::string> pool_geometry_reference;
    struct MaterialState {
        std::array<float,4> ambient{0.2f,0.2f,0.2f,1};
        std::array<float,4> diffuse{0.8f,0.8f,0.8f,1};
        std::array<float,4> specular{0.2f,0.2f,0.2f,1};
        std::array<float,4> emission{0,0,0,1};
        float shininess=25.6f;
    };
    std::optional<MaterialState> material_state;
    struct TextureState {
        std::uint32_t type=1, environment=0x2100, wrap=0x2901;
        float x=0,y=0,rotation=0,scale_x=1,scale_y=1,center_x=0,center_y=0;
        float rotation_x=0,rotation_y=0;
        std::uint32_t quality=3,resolution_type=0;
        std::int32_t color_quality=1,optimize=0,compression=0;
        float resolution=0,sharpen=0;
        std::uint32_t combine=0;
        float blend_factor=1;
        std::string secondary_image;
    };
    std::optional<TextureState> texture_state;
    // AN_TEXTURE 0C36 lanes (AN_TEXTURE::Load 463280), property = low token
    // byte: 37/38 map position x/y, 39..3B rotation x/y/z, 3C/3D scale x/y,
    // 49 blend factor, 4B resolution value. Only keyed lanes are retained.
    std::vector<Channel> texture_channels;
    // Runtime group geometry (GEOMETRY type 0 holding a SCENETREE), assigned by
    // CONTAINER::command 57B9D0 GEOM SET. Its roots are drawn as this
    // container's geometry: they are not scene-tree children, so paths, name
    // searches and TREE operations never see them.
    std::vector<std::size_t> geometry_children;
    std::optional<std::string> geometry_location; // "GEOM*<pool path>"
    bool in_geometry=false; // member of some container's group-geometry tree
    // Serialized texture-object order, independent of container/render sorting.
    std::optional<std::size_t> texture_load_order;
    // Private PICTURE record nested in a TEXTURE; retain its full tree for
    // dynamic/embedded resource reconstruction without inventing a pool name.
    std::optional<peak::TagTree> embedded_image;
    std::optional<Georeference> georeference;
    std::optional<bool> georeference_active; // Authored 0354; absent is not inferred.
    std::map<std::string,std::string> geometry_strings; // Typed strings and object references.
};

struct Camera {
    bool use_external=false;
    Vec3 position{0,0,500};
    // FOV and stored pan/tilt/twist are degrees (IDA Matrix::rotate_*).
    float fovy = 45, pan = 0, tilt = 0, twist = 0;
    float center_x_percent=0, center_y_percent=0; // 0D0F/0D10, half-output-size percentages
    float near_clip=1, far_clip=20000; // Rendercamera ctor; not focal-plane tags
    std::array<float,4> ortho_bounds{-500,500,-500,500}; // 0D19: L,R,B,T
    std::uint32_t projection = 0;
};

struct PluginParameter {
    std::string name;
    std::uint32_t type=0;
    // Unknown/InfoText/mismatched values stay unset, not guessed or coerced.
    std::variant<std::monostate,float,std::uint32_t,bool,std::string,
                 std::vector<std::uint8_t>> value;
};
struct FunctionPlugin {
    std::string name;
    std::optional<std::size_t> container; // absent = scene-owned
    std::uint8_t stored_flag=0; // 1502 -> FUNC_PLUGIN +41 active gate (5C3CB0/5C2E20).
    std::vector<PluginParameter> parameters; // authored order, duplicates retained
    bool has_animation=false;
    using ParameterChannel = scene::ParameterChannel;
    std::vector<ParameterChannel> parameter_channels; // known serialized lanes; not executed callbacks
    // A push button parameter's lane (AN_FUNC_PLUGIN::AN_FUNC_PLUGIN 4422C0 case 6: AN_CHANNEL_EVENT,
    // 021F name + 0C1A keys): AN_FUNC_PLUGIN::Animate 440F70 runs the plugin's exec_action when a
    // running director passes one of its STOP keys.
    struct PushButtonChannel {std::string name;std::vector<EventKey> keys;};
    std::vector<PushButtonChannel> push_button_channels;
};

struct Scene {
    struct Light {
        std::string name;
        std::uint32_t type=3,active=0;
        Vec3 position,direction; // rotation record is a direction vector, not Euler angles
        std::array<float,3> color{0.8f,0.8f,0.8f};
        float cutoff=90,exponent=70,constant_attenuation=1,linear_attenuation=0,quadratic_attenuation=0;
        bool has_animation=false,position_tracking=false,rotation_tracking=false;
    };
    std::array<Light,8> lights=[] {
        std::array<Light,8> result;
        for(std::size_t i=0;i<result.size();++i) {
            auto& light=result[i];light.name="Light"+std::to_string(i+1);
            light.position={i%2?650.0f:-650.0f,i<4?850.0f:-850.0f,(i/2)%2?-1200.0f:1200.0f};
            light.direction={-light.position.x,-light.position.y,-light.position.z};
        }
        result[0].active=1;
        return result;
    }();
    std::uint32_t camera_aspect=0; // 034F: output,4:3,16:9,vertical16:9,custom
    std::optional<float> custom_camera_aspect; // 0360
    std::vector<FunctionPlugin> function_plugins;
    std::vector<Container> containers;
    std::vector<std::size_t> roots;
    std::vector<Timeline> timelines;
    std::vector<SoundTrack> sound_tracks;
    std::size_t stage_count = 0;
    std::vector<Camera> cameras;
    std::uint32_t default_camera=0;
    std::array<float,4> background{0,0,0,0}; // 0318 material; constructor black
    bool background_animated=false;
    std::optional<std::uint32_t> key_mode; // 0344; missing means configuration-dependent
    // SCENE::Load 0323 TEXTURE block / 0324 flag. The texture's own image
    // resolution is not reconstructed; only presence of the saved block is kept.
    bool background_image_block=false;
    bool background_image_active=false;
    std::string background_image; // 0323 TEXTURE block's image reference (group 0a/05 leaf, e.g. "IMAGE*folder/name")
    bool use_auto_key=false; // 0328; SCENE +5DD4, not container automatic alpha.
    Vec3 auto_key_position{}; // 0329 / POSXYZ 0401; depth-plane projection input.
    bool auto_key_position_animated=false;
    std::uint32_t zsort=0x10002; // 0345; legacy 1 maps to 0x10002
    bool depth_buffer_enabled=true; // 0346
    bool culling=true; // 0322; projected-origin/bounds visibility gate
    std::uint32_t mask_invert=0; // 0325; low byte initializes stencil, complemented for sources
    std::uint32_t enable_shadows=1; // 0339; constructor 1, file-load reset 0; reserves stencil bits 6/7
    std::vector<std::uint32_t> sort_priority{0,3,5}; // 0347; 5 terminates
    float zsort_order_tolerance=0.0001f; // 0358; renderer divides by 100
};

struct Material {
    Container::MaterialState coefficients;
    std::array<float,4> color{0.8f,0.8f,0.8f,1};
    bool lit=true;
    bool animated=false;
};
Material read_material(const peak::File& file,const peak::TagTree& tags);

// Extract the typed container hierarchy from a parsed Peak_Scene.
// The scene owns its state; it does not retain the PEAK byte buffer.
// `allow_empty`: a scene without containers (the native new scene of SCENE NEW) is read instead of refused.
Scene read(const peak::File& file, const peak::TagTree& tags, bool allow_empty = false);

// A pooled Peak_Geom group geometry (root 0600, type 0215 == 0) as a scene
// holding only its container tree and function plugins. Other geometry types
// stored as pool objects throw.
Scene read_group_geometry(const peak::File& file, const peak::TagTree& tags);

}  // namespace videlicet::scene
