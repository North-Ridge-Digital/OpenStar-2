#pragma once
// Document model of a Viz 2.8 Peak_Scene: one struct per native Save() record, in the member order
// the engine's own Save functions emit them (docs/SCENE_SAVE_EVIDENCE.md has the address table).
// It is the lossless counterpart of scene::Scene (which is a render model and drops most of this).
//
// Rules the model follows:
//  * every presence-gated record is an explicit optional taken from the file, never re-inferred;
//  * numbers are stored as the type the native writer emits (a double member written through a float
//    is stored as float), so Save(Load(x)) can be bit exact;
//  * nothing here depends on Win32, OpenGL or the renderer.
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace videlicet::doc {

struct Vec3 {
    float x = 0, y = 0, z = 0;
    bool operator==(const Vec3&) const = default;
};

// A native `bool` member as the engine writes it: one raw byte. Uninitialised bool members reach the file with arbitrary bytes
// (GEOM_TEXT clock_loop shows 0x62, 0x4c, 0xe9 ...), so the model keeps the byte, not a normalised truth value.
struct Flag {
    std::uint8_t byte = 0;
    constexpr Flag() = default;
    constexpr Flag(bool v) : byte(v ? 1 : 0) {}
    constexpr explicit operator bool() const { return byte != 0; }
    bool operator==(const Flag&) const = default;
};

// BEZIER_HANDLE::Save 0053EBD0 (E00, fields E01..E07).
struct BezierHandle {
    float left_angle = 0, left_weight = 0;
    std::uint32_t left_mode = 0;
    float right_angle = 0, right_weight = 0;
    std::uint32_t right_mode = 0, lock_mode = 0;
    bool operator==(const BezierHandle&) const = default;
};

// ---- animation channels (AN_CHANNEL_* ::Save) -------------------------------------------------
// token of the channel block: Float C03, Int C08, Flag C0A, Pos C0F, Rotate C32, Scale C2A, Color C3E,
// Event C1A, Action C52, Sound C6F, CgpClip 1727, Device 1703, Targa C65.
enum class ChannelKind : std::uint8_t { Float, Int, Flag, Pos, Rotate, Scale, Color, Event, Action, Sound, CgpClip, Device, Targa };

struct Scaling {  // SCALING::Save 0063EE70 without animation (AN_KEY_SCALE value)
    float x = 1, y = 1, z = 1;
    std::uint32_t locking = 0;
    bool operator==(const Scaling&) const = default;
};

// One keyframe of any kind; the channel kind selects which members are meaningful.
//   Float C00: value[0], time, handle, name        Int C09 / Flag C0B / Event C1B: value[0] holds float(value)
//   Pos C10: value[0..2], time, locked, handle (C2D), speed_handle (C2E), use_speed_handle, name
//   Rotate C31: rotation, handle, time, extra_spins, interpolation, name
//   Scale C2B: scale, handle, time, name           Color C3F: value[0..3], time, name
//   Event C1B adds direction, pause_length          Action C53: text, time, mode, direction, name, use_count_down, count_down_value
//   Sound C70 / CgpClip 1727 / Device 1704 / Targa C66: time, name, clipname, timecode_start, timecode_end
struct AnimKey {
    float time = 0;
    std::string name;
    std::array<float, 4> value{};
    BezierHandle handle, speed_handle;
    Flag locked = false, use_speed_handle = false;
    Vec3 rotation;
    std::uint32_t extra_spins = 0, interpolation = 0;
    Scaling scale;
    std::uint32_t direction = 0;
    float pause_length = 0;
    std::string text;
    std::uint32_t mode = 0, count_down_value = 0;
    Flag use_count_down = false;
    std::string clipname;
    float timecode_start = 0, timecode_end = 0;
    bool operator==(const AnimKey&) const = default;
};

// Members of the engine's AN_CHANNEL_* object that Save does not write but that later commands read (CHANGE_INTERPOLATE and the configuration set them; the next
// ADD uses them). Not part of the document: operator== ignores them, the writer never reads them.
struct AnimChannelRuntime {
    std::optional<std::uint32_t> default_interpolate;   // AN_CHANNEL_BASE::default_interpolate_value: 0 SMOOTH, 1 LINEAR, 991 F_L_LINEAR (Pos); unset = the constructor's value
    std::optional<bool> default_locked;                 // AN_CHANNEL_POS::default_locked_value; unset = gp_CONFIGURATION->default_path_animation_speed
    std::uint32_t default_rotate_interpolation = 0;     // AN_CHANNEL_ROTATE::default_key_rotate_interpolation
    std::optional<std::array<float, 4>> current_value;  // A5b: AN_CHANNEL_*::current_value, what DoAnimateCalculation evaluated last (the next ADD takes it); unset = the constructor's value
    bool operator==(const AnimChannelRuntime&) const { return true; }
};

struct AnimChannel {
    ChannelKind kind = ChannelKind::Float;
    // Header (swing C26, loop C27, loop_counter C28): Float/Int/Flag/Pos/Rotate/Scale/Color only.
    Flag swing = false, loop = false;
    std::uint32_t loop_counter = 2;
    Flag closed = false;  // Pos only: C1E
    std::vector<AnimKey> keys;
    AnimChannelRuntime runtime;
    bool operator==(const AnimChannel&) const = default;
    // AN_CHANNEL_BASE::Get_animation_end 00417340 and the per-kind overrides (event-style kinds use the last key time).
    double end() const;
    // True when the native writer emits the key list: header kinds need Get_animation_end != 0 (two or more keys).
    bool writes_keys() const;
};

// AN_* objects that are a fixed list of channel slots. channels follow the native slot order.
enum class GroupKind : std::uint8_t { Position, Rotation, Scaling, Alpha, Key, Material, Texture, Expert, WindowMask, Camera, Light };
struct AnimGroup {
    GroupKind kind = GroupKind::Position;
    std::vector<AnimChannel> channels;
    bool operator==(const AnimGroup&) const = default;
    double end() const;  // max of the channel ends (what the Get_animation_end of these AN_ classes computes)
};
// The channel slots (kinds, in native order) of an AN_* group: what the group constructor (AN_POSITION::AN_POSITION 00617EC0 ...) creates and the group writer expects.
std::vector<ChannelKind> group_layout(GroupKind kind);

struct NamedChannel {  // 021F name + channel, AN_FUNC_PLUGIN / AN_GEOM_PLUGIN / AN_SHADER_PLUGIN
    std::string name;
    AnimChannel channel;
    bool operator==(const NamedChannel&) const = default;
};
struct NamedChannels {  // 1503 / 0C1D / 2B03 block
    std::vector<NamedChannel> channels;
    bool operator==(const NamedChannels&) const = default;
    double end() const;
};

// ---- small scene objects ----------------------------------------------------------------------
struct PosXyz {  // POSXYZ::Save 00617E40 (401)
    Vec3 pos;
    std::optional<AnimGroup> animation;  // AN_POSITION C11
    bool operator==(const PosXyz&) const = default;
};
struct RotationDoc {  // ROTATION::Save 0063D860 (402)
    Vec3 rot;
    std::optional<AnimGroup> animation;  // AN_ROTATION C33
    bool operator==(const RotationDoc&) const = default;
};
struct ScalingDoc {  // SCALING::Save 0063EE70 (403)
    Vec3 scale{1, 1, 1};
    std::uint32_t locking = 0;
    std::optional<AnimGroup> animation;  // AN_SCALING C2C
    bool operator==(const ScalingDoc&) const = default;
};
struct TransformationDoc {  // TRANSFORMATION::Save 006746B0 (400)
    PosXyz position;
    RotationDoc rotation;
    ScalingDoc scaling;
    Vec3 center;  // CENTER::Save 00540720 (404)
    std::uint32_t auto_rotation = 0, billboard_axis = 0;  // 408/409 (uchar members written as 4 bytes)
    bool operator==(const TransformationDoc&) const = default;
};

struct MaterialDoc {  // Material::Save 005B1970 (500)
    Vec3 ambient, diffuse, emission, specular;
    float shininess = 0;
    Vec3 color;
    float alpha = 1;
    Flag enlighted = false;
    std::optional<AnimGroup> animation;  // AN_MATERIAL C41
    bool operator==(const MaterialDoc&) const = default;
};

struct KeyDoc {  // KEY::Save 005AF5A0 (901)
    Flag use_rgb = true, use_key = true, automatic_alpha = true;
    float alpha = 1;
    Flag aako = false;
    std::uint32_t render_mode = 1;
    std::optional<AnimGroup> animation;  // AN_KEY C4C
    bool operator==(const KeyDoc&) const = default;
};
struct AlphaDoc {  // ALPHA::Save 005368D0 (900)
    float alpha = 1;
    std::optional<AnimGroup> animation;  // AN_ALPHA C48
    bool operator==(const AlphaDoc&) const = default;
};
struct ExpertDoc {  // EXPERT::Save 005C11F0 (1000)
    Flag wireframe = false;
    float wireframe_width = 1;
    Flag outline = false, backside = false, twosided_lighting = false;
    std::uint32_t mirror = 0;
    Flag zbuffer_draw = true, line_antialias = true;
    std::uint32_t render_mode = 1;
    Flag separate_specular = false;
    std::uint32_t transparency_mode = 0, shade_model = 0x1d01;
    Flag use_display_list = false;
    std::optional<AnimGroup> animation;  // AN_EXPERT 1003
    bool operator==(const ExpertDoc&) const = default;
};
struct WindowMaskDoc {  // WindowMask::Save 006946E0 (2600)
    float x = 0, y = 0, width = 0, height = 0;
    std::uint32_t inherit = 0;
    std::optional<std::string> track_container;  // 2604
    Flag track_container_active = false;          // 2605
    std::optional<AnimGroup> animation;           // AN_WindowMask 2620
    bool operator==(const WindowMaskDoc&) const = default;
};
struct CacheLayerDoc {  // CACHE_SOURCE 0053F660 (902) / CACHE_TARGET 0053FC80 (903) / ClipperTarget 005426B0 (913)
    std::uint32_t layer = 0;
    bool operator==(const CacheLayerDoc&) const = default;
};
struct ShadowCasterDoc {  // CShadowCaster::Save 0065D4D0 (909)
    std::uint32_t layer = 0, lights = 0;
    float alpha = 0;
    Vec3 rgb;
    std::uint32_t auto_fading = 0;
    bool operator==(const ShadowCasterDoc&) const = default;
};
struct ShadowReceiverDoc {  // CShadowReceiver::Save 0065E2B0 (910)
    std::uint32_t layer = 0, clipping = 0, culling = 0;
    float alpha = 0;
    std::uint32_t show = 0, draw_key = 0;
    float key_alpha = 0;
    bool operator==(const ShadowReceiverDoc&) const = default;
};
struct ProjectorDoc {  // CVProjector::Save 0061CBF0 (911)
    std::uint32_t layer = 0;
    float fovy = 0;
    std::uint32_t show = 0;
    std::array<float, 4> tex_scale{}, tex_bias{};
    bool operator==(const ProjectorDoc&) const = default;
};
struct ProjectionTargetDoc {  // CVProjectionTarget::Save 0061C240 (912)
    std::uint32_t layer = 0, culling = 0;
    float alpha = 0;
    bool operator==(const ProjectionTargetDoc&) const = default;
};

// C3dSpline::Save 0052DFF0 (1600) and EXTRUSION::Save 00507220 (1400)
struct BezierPoint3 {
    Vec3 position, control_left, control_right;  // 1603 / 1604 / 1605
    BezierHandle handle;                         // 1606 { E00 }
    bool operator==(const BezierPoint3&) const = default;
};
struct Spline3d {
    Flag interpolate = false, closed = false;  // 1607, 1601
    float closeness = 0;                       // 1602
    std::vector<BezierPoint3> points;
    bool operator==(const Spline3d&) const = default;
};
struct ExtrusionDoc {
    Flag backface = false, follow_path = false;
    float shading_angle = 0, bevel_closeness = 0;
    Spline3d expert_spline, simple_spline;
    Flag mode = false;
    std::uint32_t bevel_type = 0;
    float bevel_size = 0;
    Flag bevel_back = false;
    bool operator==(const ExtrusionDoc&) const = default;
};

// ---- plugin functions -------------------------------------------------------------------------
// Plugin::Save_Parameter 00605CF0: name (220), type (221) and a value record chosen by type:
//   1 -> 222 (4 bytes)   2,5,12,15 -> 223 (4)   3 -> 224 (1)   4 -> 225 (4)
//   7 -> 23F (string)    8 -> 23E (string)      9 -> 240 (string)
//   11 -> 257 (string)   13 -> 258 (string)     14 -> 259 (string)   16 -> 25C (string)
//   17 -> 271 (raw block, rest of the data run)   25 -> 279 block (count + 0F10 string entries)
//   every other type writes no value record.
struct PluginParameter {
    std::string name;
    std::uint32_t type = 0;
    std::uint32_t scalar = 0;  // 222/223/225 raw bits, 224 low byte
    std::string text;          // string-valued types
    std::vector<std::uint8_t> blob;      // type 17
    std::vector<std::string> resources;  // type 25 entries
    std::uint32_t resource_count = 0;    // type 25 leading count as stored
    bool operator==(const PluginParameter&) const = default;
};
struct PluginRecord {  // FUNC_PLUGIN::Save 005C35D0 / GEOM_PLUGIN 0049CCA0 / SHADER_PLUGIN 00478980 / DEVICE_PLUGIN 00593390
    std::string name;                   // 021E
    std::optional<Flag> active;         // 1502 (FUNC_PLUGIN, DEVICE_PLUGIN)
    std::vector<PluginParameter> parameters;  // 021F block
    bool operator==(const PluginRecord&) const = default;
};
struct FunctionPlugin {  // one 1501 entry
    std::optional<PluginRecord> plugin;           // 021D block (empty block when the plugin is gone)
    std::optional<NamedChannels> animation;       // AN_FUNC_PLUGIN 1503
    bool operator==(const FunctionPlugin&) const = default;
};
struct FunctionList {  // FUNCTION::Save 005C4B80 (1500), written only when it holds at least one plugin
    std::vector<FunctionPlugin> plugins;
    bool operator==(const FunctionList&) const = default;
};

// ---- textures and pictures --------------------------------------------------------------------
struct ProceduralImage {  // proceduralImageData::Save 0061BB90 (71F, 720, 71D, 71E {type specific})
    std::array<std::uint8_t, 4> color_a{}, color_b{};
    std::uint32_t type = 0;
    // 726..72D noise / 732 gradient / 738..73D grid / 741..745 light blur: four-byte fields in file order
    std::vector<std::pair<std::uint16_t, std::uint32_t>> leaves;
    bool operator==(const ProceduralImage&) const = default;
};
struct SubSceneImage {  // subSceneImageData::Save 006612B0 (749 .. 757)
    std::uint32_t scene_type = 0, camera_type = 0, camera_number = 0, light_number = 0, container_id = 0;
    std::string scene_name;
    std::uint32_t render_mode = 0;
    Flag always_visible = false;
    std::uint8_t update_mode = 0;  // 752 (first byte of the object)
    std::uint32_t crop_scene = 0;
    float x_offset = 0, y_offset = 0, size_x = 0, size_y = 0;
    bool operator==(const SubSceneImage&) const = default;
};
struct PictureDoc {  // PICTURE::Save 005B8E70 (700)
    // Dynamic images: 712 type, 715 format, 716/717 size, optional 71C procedural / 748 subscene.
    std::optional<std::uint32_t> dynamic_type;
    std::uint32_t format = 0, size_x = 0, size_y = 0;
    std::optional<ProceduralImage> procedural;
    std::optional<SubSceneImage> subscene;
    Flag force_free_image_data = false;  // 762
    bool operator==(const PictureDoc&) const = default;
};
using ImageSlot = std::variant<std::monostate, std::string /*0A05 name or pool location*/, PictureDoc>;
struct TextureDoc {  // TEXTURE::Save 0066E200 (A00)
    ImageSlot image;
    struct Second {  // A0C name, A0D combine, A0E blend factor (marks A0D/A0E not closed)
        std::string name;
        std::uint32_t combine = 0;
        float blend_factor = 0;
        bool operator==(const Second&) const = default;
    };
    std::optional<Second> image2;
    std::uint32_t vector_type = 0, environment = 0, quality = 0, compression = 0, optimize = 0, color_quality = 0;
    float map_pos_x = 0, map_pos_y = 0, map_rot_z = 0, map_scale_x = 1, map_scale_y = 1, map_center_x = 0, map_center_y = 0;
    std::uint32_t wrap = 0;
    float map_rot_x = 0, map_rot_y = 0, map_rot_z2 = 0;  // A07, A08, A0A
    float resolution_value = 0, sharpen_value = 0;
    std::uint32_t resolution_type = 0;
    std::optional<AnimGroup> animation;  // AN_TEXTURE C36
    bool operator==(const TextureDoc&) const = default;
};

// ---- geometry ---------------------------------------------------------------------------------
struct TextProps {  // GEOM_TEXT_PROPS::Save 0049EF10 (241)
    float kerning = 0;
    std::uint32_t use_position = 0;
    Vec3 position;
    std::uint32_t use_rotation = 0;
    Vec3 rotation;
    std::uint32_t use_scaling = 0;
    Vec3 scaling;
    std::uint32_t use_alpha = 0;
    float alpha = 0;
    std::uint32_t use_color = 0;
    Vec3 color;
    std::uint32_t use_center = 0;
    Vec3 center;
    Flag center_updates_position = false;
    bool operator==(const TextProps&) const = default;
};
using MaterialSlot = std::variant<std::monostate, std::string /*0308 pool location*/, MaterialDoc>;
struct GeomText {  // GEOM_TEXT::Save 0049F8A0 (216)
    std::string text;
    std::optional<std::string> font;  // 0218
    float kerning = 0, line_spacing = 0, word_spacing = 0;
    std::uint32_t orientation = 0, v_orientation = 0;
    Flag drop_shadow = false;
    float drop_shadow_direction = 0, drop_shadow_distance = 0, drop_shadow_z_offset = 0;
    Flag use_soft_shadow = false;
    std::uint32_t soft_shadow_level = 0;
    MaterialSlot material;
    std::vector<TextProps> properties;  // see evidence doc: native count is min(properties, glyph count)
    std::optional<std::string> clock;   // 0227
    std::string clock_format;           // 0229
    Flag clock_active = false;
    std::uint32_t clock_depend = 0;
    double clock_min = 0, clock_max = 0;
    std::uint32_t clock_offset = 0;
    Flag clock_loop = false;
    std::uint32_t clock_dir = 0, clock_sync = 0, clock_position = 0;
    std::string clock_pos_gui;
    float clock_fixed_kern = 0;
    Flag clock_fixed_kern_use = false, clock_update_text = false;
    float box_width = 0, box_height = 0;
    Flag box_active = false;
    std::uint32_t text_quality = 0, font_style = 0;
    float sharpen = 0;
    Flag char_orient = false, fixed_kern_use = false;
    std::uint32_t text_direction = 0;
    Flag is_ime_editor = false;
    std::uint32_t bbox_method = 0;
    Flag wrap_on_any_char = false, wrap_on_height = false;
    // GEOM_TEXT::old_clock_location: not saved; Load sets it to the 0227 location (here: empty stands for `clock`, so a loaded document equals its parse), CLOCK*GENERATOR
    // SET to its argument. `clock` above is the bound CLOCK object (Save writes 0227 only for a bound clock): CLOCK*STATE SET 0 unbinds it, SET 1 binds old_clock_location again.
    std::string old_clock_location;
    bool operator==(const GeomText&) const = default;
};
struct GeomClock {  // GEOM_CLOCK::Save 0049B590 (226)
    std::string format;
    std::optional<std::string> font, clock;  // 0228, 0227
    float kerning = 0;
    std::uint32_t orientation = 0;
    bool operator==(const GeomClock&) const = default;
};
struct GeomPlugin {  // GEOM_PLUGIN::Save 0049CCA0 (21D)
    std::optional<PluginRecord> plugin;
    bool operator==(const GeomPlugin&) const = default;
};
struct SubGeom {  // EV_SUBGEOM::Save 004B5690 (231)
    std::uint8_t draw_mode = 0;
    std::array<std::int16_t, 3> normal{};  // 208, six bytes
    std::vector<float> data;               // 233 count, 234 4*count bytes
    bool operator==(const SubGeom&) const = default;
};
struct EvGeom {  // EV_GEOM::Save 004B5800 (230)
    std::vector<std::pair<std::uint32_t, SubGeom>> outline;   // 201 { 210 index, 231 }, ascending index
    std::optional<SubGeom> imported;                          // 212
    std::vector<std::pair<std::uint32_t, SubGeom>> standard;  // 202 { 210 index, 231 }
    std::vector<TextureDoc> texture;                          // zero or one nested texture (0A00)
    Flag fixed_x = false, fixed_y = false, fixed_z = false;   // 273 274 275
    std::optional<std::pair<Vec3, Vec3>> bounds;              // 235 / 236, present when any fixed_* is set
    bool operator==(const EvGeom&) const = default;
};

// CSpline / CSplinePoint / CSplineHandle (1650 / 1651 / 1658) and EPolygon (1B00)
struct SplineHandle {
    float length_default = 0, angle_default = 0, weight = 0, angle = 0;
    std::array<float, 2> position{};
    bool operator==(const SplineHandle&) const = default;
};
struct SplinePoint {
    std::array<SplineHandle, 2> handles;  // written only when (state & 0x4000) == 0
    std::uint16_t state = 0;
    std::array<float, 2> position{};
    bool operator==(const SplinePoint&) const = default;
};
struct Spline2d {
    std::uint32_t style = 0;
    std::uint16_t state = 0;
    double closeness = 0;
    std::array<float, 4> range{};  // rangeLo.x, rangeLo.y, rangeHi.x, rangeHi.y
    std::vector<SplinePoint> points;
    bool operator==(const Spline2d&) const = default;
};
struct EPolygon {
    std::uint32_t max_splines = 0;
    std::vector<Spline2d> splines;  // 1B02 stores min(count, max)
    bool operator==(const EPolygon&) const = default;
};

struct TreeDoc;  // SCENETREE::Save (302), below
struct GeometryDoc {  // GEOMETRY::Save 004AFC10 (600)
    std::string name;
    std::uint32_t detail_setting = 0;
    float lod_scale = 0;
    std::uint32_t lod_used = 0;
    float texcoord_scale = 0;
    std::uint32_t shading = 0;
    float shading_angle = 0;
    std::uint32_t type = 0;
    // `data` virtual Save (GEOM_TEXT / GEOM_PLUGIN / GEOM_CLOCK / EPolygon), else EV_GEOM then SCENETREE.
    std::variant<std::monostate, GeomText, GeomPlugin, GeomClock, EPolygon> data;
    std::optional<EvGeom> geom;
    std::vector<TreeDoc> tree;  // zero or one group tree
    struct Animation {  // AN_GEOMETRY::Save 00445840 (C1C) wrapping the data object's AN_GEOM_PLUGIN (C1D)
        std::optional<NamedChannels> plugin;
        bool operator==(const Animation&) const = default;
    };
    std::optional<Animation> animation;  // written only when its Get_animation_end != 0
    bool operator==(const GeometryDoc&) const = default;
};

// ---- georeference (container 0354 / 2300) -----------------------------------------------------
struct GeoRefDoc {  // GeoRef::Save 004C6510 wrapper; subtype payloads other than "empty" are not modelled
    Flag empty = true;
    bool operator==(const GeoRefDoc&) const = default;
};

// ---- containers and the scene tree ------------------------------------------------------------
template <class T>
struct Gated {  // `<gate token> { active } end` followed by the object itself
    std::uint32_t active = 0;
    T object;
    bool operator==(const Gated&) const = default;
};
struct ShaderDoc {  // SHADER::Save 00477B10 (2B00)
    struct Plugin {  // SHADER_PLUGIN::Save 00478980 (2B02)
        std::optional<PluginRecord> record;
        std::optional<NamedChannels> animation;  // AN_SHADER_PLUGIN 2B03
        bool operator==(const Plugin&) const = default;
    };
    std::optional<Plugin> plugin;
    bool operator==(const ShaderDoc&) const = default;
};
struct ContainerDoc {  // CONTAINER::Save 005779F0 (301)
    std::string name;                // 304
    std::uint32_t active = 1, open = 1;  // 310, 30A
    TransformationDoc transformation;    // 400
    MaterialSlot material;               // 0308 pool reference or 0500 inline
    struct GeometrySlot {
        std::uint32_t active = 0;                                // 306
        std::variant<std::string /*0309 pool location*/, GeometryDoc> object;
        bool operator==(const GeometrySlot&) const = default;
    };
    std::optional<GeometrySlot> geometry;
    std::optional<Gated<TextureDoc>> texture;         // 307 + A00
    std::optional<Gated<AlphaDoc>> alpha;             // 30C + 900
    std::optional<Gated<KeyDoc>> key;                 // 30D + 901
    std::optional<Gated<CacheLayerDoc>> cache_source; // 315 + 902
    std::optional<Gated<CacheLayerDoc>> cache_target; // 316 + 903
    std::optional<Gated<ShadowCasterDoc>> shadow_caster;       // 333 + 909
    std::optional<Gated<ShadowReceiverDoc>> shadow_receiver;   // 334 + 910
    std::optional<Gated<ProjectorDoc>> projector;              // 342 + 911
    std::optional<Gated<ProjectionTargetDoc>> projection_target;  // 343 + 912
    std::optional<Gated<CacheLayerDoc>> clipper_target;        // 349 + 913
    std::optional<Gated<ExpertDoc>> expert;           // 31B + 1000
    std::optional<Gated<WindowMaskDoc>> window_mask;  // 34D + 2600
    std::optional<Gated<ShaderDoc>> shader;           // 356 + 2B00
    std::optional<Gated<GeoRefDoc>> georef;           // 354 + 2300
    std::optional<std::uint32_t> priority_active;     // 31F + 1100 (empty block)
    std::optional<Gated<ExtrusionDoc>> extrusion;     // 320 + 1400
    std::optional<FunctionList> function;             // 1500
    struct AnimationBlock {  // AN_CONTAINER::Save 0042ECE0 (C07)
        float offset = 0;
        AnimChannel active;  // flag channel
        bool operator==(const AnimationBlock&) const = default;
    };
    std::optional<AnimationBlock> animation;
    std::optional<std::string> director;  // 312
    std::uint32_t locked = 0;             // 313
    std::uint32_t rotation_order = 0;     // 34E
    bool operator==(const ContainerDoc&) const = default;
};
struct ContainerNode {  // one container plus the `down` list written after it as 303 ... ~303
    ContainerDoc container;
    std::vector<ContainerNode> children;
    bool operator==(const ContainerNode&) const = default;
};
struct ControlChannel {  // 030E name, 030F location
    std::string name, location;
    bool operator==(const ControlChannel&) const = default;
};
struct TreeDoc {  // SCENETREE::Save 0065A070 (302)
    std::vector<ContainerNode> roots;  // the sibling list: containers, each optionally followed by 303 { children } ~303; ~303 closes the list
    std::vector<ControlChannel> control_channels;
    bool operator==(const TreeDoc&) const = default;
};

// ---- stage / directors ------------------------------------------------------------------------
struct ActionDoc {  // AN_ACTION::Save 0040E9E0 (1200)
    std::string name;
    AnimChannel events;  // kind Action, token C52 inside 1202
    bool operator==(const ActionDoc&) const = default;
};
struct DirectorDoc {  // AN_DIRECTOR::Save 00435C00 (C14)
    float offset = 0, scale = 1;
    std::string name;
    Flag open = false, auto_start = false;
    AnimChannel events;  // kind Event inside C16
    std::vector<ActionDoc> actions;
    bool operator==(const DirectorDoc&) const = default;
};
struct DeviceDoc {  // AN_DEVICE::Save 004328B0 (1700)
    std::uint32_t id = 0;
    std::optional<std::string> director;  // 1709 (mark)
    std::vector<AnimChannel> channels;    // 1702 { 1703 }
    bool operator==(const DeviceDoc&) const = default;
};
struct StageDoc {  // AN_STAGE::Save 0045C9D0 (C18)
    Flag duration_active = false;
    double duration = 0;
    std::vector<DirectorDoc> directors;
    std::vector<DeviceDoc> devices;  // AN_DEVICE_MANAGER 1708 { 1700 ... }
    bool operator==(const StageDoc&) const = default;
};

// ---- scene level lists ------------------------------------------------------------------------
struct TrackingRef {  // 0806/0807, 0808/0809, 0D09/0D0A, 0D0B/0D0C
    std::string location;
    Flag active = false;
    bool operator==(const TrackingRef&) const = default;
};
struct LightDoc {  // LIGHT::Save 005D8290 (800)
    PosXyz position;
    RotationDoc rotation;
    MaterialDoc color;
    std::uint32_t type = 0, active = 0;
    float cutoff = 0, exponent = 0;
    std::string name;
    std::optional<TrackingRef> pos_tracking, rot_tracking;
    std::optional<AnimGroup> animation;  // AN_LIGHT C5C, written only when its Get_animation_end != 0
    std::optional<std::string> director;  // 080A
    float const_attenuation = 0, linear_attenuation = 0, quad_attenuation = 0;
    bool operator==(const LightDoc&) const = default;
};
struct ClipperDoc {  // Clipper::Save 00540B80 (2200)
    PosXyz position;
    RotationDoc rotation;
    Flag active = false, show = false, reverse_plane = false;
    std::optional<std::string> container;  // 2204
    Flag track_container_active = false;   // 2205
    bool operator==(const ClipperDoc&) const = default;
};
struct CameraDoc {  // Rendercamera::Save 0061EB00 (D00)
    PosXyz pos;
    // D01 / D02 / D07 write the camera ROTATION members rot.y, rot.x, rot.z (pan, tilt, twist); the render loader reads the same
    // tokens as pan, tilt, twist (checked against scene::read over the corpus, docs/SCENE_SAVE_EVIDENCE.md)
    float pan = 0, tilt = 0, twist = 0;
    float fovy = 0, focal_plane_near = 0, focus_distance_offset = 0, focal_plane_internal = 0, focal_f_stop = 0;
    float focal_range_near = 0, focal_value_near = 0, focal_plane_far = 0, focal_range_far = 0, focal_value_far = 0;
    float focal_plane = 0, focal_blank = 0, focal_falloff_near = 0, focal_falloff_far = 0, focal_magnitude = 0;
    float cx_percent = 0, cy_percent = 0;  // D0F / D10: native writes cx*100/(VID_output_size_x*0.5)
    PosXyz direction;                      // D08 { 0401 }
    std::optional<TrackingRef> pos_tracking;  // D09 / D0A
    struct RotTracking {
        std::string location;
        Flag active = false, track_focus_active = false;  // D0B, D0C, D14
        bool operator==(const RotTracking&) const = default;
    };
    std::optional<RotTracking> rot_tracking;
    std::uint32_t projection = 0;  // D0D
    Flag use_external = false;     // D0E
    Flag locked = false;           // D11
    std::optional<AnimGroup> animation;  // AN_CAMERA C55, gated on Get_animation_end
    std::optional<std::string> director; // D12
    std::array<float, 4> ortho{};        // D19
    Flag tracking_remote_focus_active = false, link_fov_to_focus_blur = false, use_front_lens_offset = false;  // D1A D1B D1F
    bool operator==(const CameraDoc&) const = default;
};

struct SoundChannelDoc {  // SoundChannel::Save 0052A6A0 (2802)
    std::uint32_t channel_id = 0;
    Flag active = false;
    float volume = 0, balance = 0;
    std::string clip_name;
    float clip_in = 0, clip_out = 0;
    Flag clip_autorun = false, doppler_active = false;
    float doppler_effect = 0, d3_gain = 0;
    struct D3 {
        std::string container;  // 2813
        Flag active = false;    // 2814
        bool operator==(const D3&) const = default;
    };
    std::optional<D3> d3;
    float d3_attenuation = 0;
    struct Animation {  // AN_SOUND_CHANNEL::Save 0045AE70 (1720)
        std::uint32_t channel = 0;  // 1721
        AnimChannel events;         // kind Sound inside 1702
        AnimChannel balance, volume; // inside 1723 / 1724
        bool operator==(const Animation&) const = default;
    };
    std::optional<Animation> animation;
    std::optional<std::string> director;  // 1709
    bool operator==(const SoundChannelDoc&) const = default;
};
struct CgpClipChannelDoc {  // CgpClipChannel::Save 0071B1E0 (2901)
    std::uint32_t channel_id = 0;
    std::string clip_name;
    float clip_in = 0, clip_out = 0;
    Flag clip_autorun = false;
    struct Animation {  // AN_CGP_CLIP_CHANNEL::Save 00414EF0 (1725)
        std::uint32_t channel = 0;  // 1726
        AnimChannel events;         // kind CgpClip inside 1702
        bool operator==(const Animation&) const = default;
    };
    std::optional<Animation> animation;
    std::optional<std::string> director;
    bool operator==(const CgpClipChannelDoc&) const = default;
};
struct TargaChannelDoc {  // CVTarga3200Channel::Save 00734950 (2302)
    std::uint32_t channel_id = 0, target = 0;
    float pos_x = 0, pos_y = 0, size_x = 0, size_y = 0, crop_left = 0, crop_right = 0, crop_top = 0, crop_bottom = 0;
    float audio_volume = 0, alpha = 0;
    std::uint32_t priority = 0;
    std::string clip_name_relative;
    float clip_in = 0, clip_out = 0;
    Flag clip_autorun = false;
    std::uint32_t format = 0;
    std::optional<std::string> alpha_mask_image;  // 2330 (mark)
    struct Animation {  // AN_TARGA3200_CHANNEL::Save 004600F0 (170B), followed by the 1709 director block
        std::uint32_t channel = 0;                    // 170C
        std::optional<AnimChannel> events;            // 1702 { 1703 } when has_event_channel
        std::array<AnimChannel, 11> floats;           // 170D pos_x, 170E pos_y, 170F size_x, 1710 size_y, 1711..1714 crop, 1718 audio, 1715 alpha, 1716 priority (int)
        std::string director;
        bool operator==(const Animation&) const = default;
    };
    std::optional<Animation> animation;
    bool operator==(const TargaChannelDoc&) const = default;
};
struct TargaDoc {  // Targa3200::Save 007331D0 (2300 at scene level)
    std::uint32_t internal_keyer = 0, foreground_priority = 0, foreground_target = 0, background_target = 0;
    std::array<TargaChannelDoc, 4> channels;
    bool operator==(const TargaDoc&) const = default;
};
struct SoundDoc {  // Sound::Save 0052A2D0 (2800)
    std::array<SoundChannelDoc, 16> channels;
    bool operator==(const SoundDoc&) const = default;
};
struct CgpDoc {  // CgpClip::Save 0071AE80 (2900)
    std::array<CgpClipChannelDoc, 7> channels;
    bool operator==(const CgpDoc&) const = default;
};

struct S2VDoc {  // 033A { index (the array position), name, position x y z, rotation }
    std::string name;
    float x = 0, y = 0, z = 0, rot = 0;
    bool operator==(const S2VDoc&) const = default;
};
struct VideoFormat {  // 031A { index (the array position), format, the constant 2 }
    std::uint32_t format = 0;
    bool operator==(const VideoFormat&) const = default;
};

struct SceneDoc {  // SCENE::Save 006459D0 (300), licensed path
    StageDoc stage;
    TreeDoc tree;
    std::optional<TargaDoc> targa;  // absent in scenes written before Targa3200 existed
    SoundDoc sound;
    std::optional<CgpDoc> cgp;      // absent in scenes written before CgpClip existed
    std::array<LightDoc, 8> lights;
    std::array<ClipperDoc, 6> clippers;
    std::array<CameraDoc, 16> cameras;
    std::uint32_t default_camera = 0, alpha_clear_value = 0;
    MaterialDoc background_color;
    std::uint32_t frame_rate = 0;
    Flag culling = true;
    std::uint32_t zsort = 0;
    float zsort_order_tolerance = 0;
    Flag depth_buffer_state = true, background_image_active = false;
    TextureDoc background_image;
    std::uint32_t layout_type = 0, layout_number = 0;
    std::array<VideoFormat, 4> video_formats;
    std::optional<std::string> misc_info;  // 0352
    std::optional<FunctionList> function;
    std::uint32_t enable_shadows = 0, mask_invert = 0;
    Flag use_auto_key = false;
    PosXyz auto_key_pos;
    Flag rampler_area_active = false;
    float rampler_area_left = 0, rampler_area_right = 0, rampler_area_top = 0, rampler_area_bottom = 0;
    float rampler_time_begin = 0, rampler_time_end = 0;
    std::uint32_t draw_output_half_height = 0, flicker_filter = 0, ringing_filter = 0, draw_antialiasing_mode = 0, draw_defocus_mode = 0;
    std::uint32_t s2v_index = 0;
    std::array<S2VDoc, 10> s2v;
    float camera_near = 0, camera_far = 0;
    std::uint32_t camera_aspect = 0;
    float user_aspect = 0;
    std::vector<std::uint32_t> sort_priority;  // 0347 entries as stored (native: array prefix through the first 5, at most 6)
    std::array<float, 4> relevant_area{};      // 034A
    Flag use_relevant_area = false;            // 034B
    std::uint32_t cgp_chromakey_mode = 0, animation_style_new = 0;  // 0355, 0361
    bool operator==(const SceneDoc&) const = default;
};

}  // namespace videlicet::doc
