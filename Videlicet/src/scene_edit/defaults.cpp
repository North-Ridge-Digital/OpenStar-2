// Native constructor defaults: what viz.exe's SCENE / CONTAINER / ... constructors produce, expressed as document values.
// Every value cites the constructor (addresses in docs/SCENE_EDIT_EVIDENCE.md). Configuration dependent values come from SceneConfig.
#include "videlicet/scene_edit.hpp"

#include "model.hpp"

#include <bit>
#include <cmath>
#include <map>
#include <sstream>

namespace videlicet::scene_edit {

using namespace doc;

namespace {

float bits_f(std::uint32_t bits) { return std::bit_cast<float>(bits); }

std::string trim(std::string s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return {};
    const auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

AnimChannel empty_channel(ChannelKind kind) {
    AnimChannel c;
    c.kind = kind;
    return c;
}

}  // namespace

// ---- configuration ---------------------------------------------------------------------------------------------------------------

SceneConfig SceneConfig::from_viz_cfg(std::string_view text) {
    // CONFIGURATION_DATA::_readSect_SCENE_DEFAULTS 0055A870 and the RENDER_OPTIONS reader: `key = value` lines inside `SECTION <name>`.
    std::map<std::string, std::map<std::string, std::string>> sections;
    std::string section;
    std::istringstream in{std::string(text)};
    for (std::string line; std::getline(in, line);) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        if (line.rfind("SECTION ", 0) == 0) {
            section = trim(line.substr(8));
            continue;
        }
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        sections[section][trim(line.substr(0, eq))] = trim(line.substr(eq + 1));
    }
    const auto get = [&](const char* sec, const char* key) -> std::string {
        const auto s = sections.find(sec);
        if (s == sections.end()) throw std::runtime_error(std::string("VIZ.cfg has no SECTION ") + sec);
        const auto k = s->second.find(key);
        if (k == s->second.end()) throw std::runtime_error(std::string("VIZ.cfg SECTION ") + sec + " has no key " + key);
        return k->second;
    };
    SceneConfig c;
    const char* d = "SCENE_DEFAULTS";
    c.alpha_clear_mode = std::stoi(get(d, "alpha_clear_mode"));
    c.camera_near = std::stof(get(d, "camera_near"));
    c.camera_far = std::stof(get(d, "camera_far"));
    c.half_height_mode = std::stoi(get(d, "half_height_mode"));
    c.flicker_filter = std::stoi(get(d, "flicker_filter"));
    c.ringing_filter = std::stoi(get(d, "default_ringing_filter"));
    c.camera_aspect = std::stoi(get(d, "default_camera_aspect"));
    c.user_aspect = std::stof(get(d, "default_userAspect"));
    c.animation_style = std::stoi(get(d, "Default_animation_style"));
    c.targa_internal_keyer = std::stoi(get(d, "targa3200_internal_keyer"));
    for (int i = 0; i < 4; ++i) {
        c.targa_priority[i] = std::stof(get(d, ("targa3200_channel_priority" + std::to_string(i + 1)).c_str()));
        c.targa_target[i] = std::stoi(get(d, ("targa3200_channel_target" + std::to_string(i + 1)).c_str()));
    }
    c.text_orientation = std::stoi(get(d, "text_orientation"));
    c.text_bbox_style = std::stoi(get(d, "text_bbox_style"));
    c.text_direction = std::stoi(get(d, "default_text_direction"));
    c.clock_format = get("CLOCK_FORMATS", "Clock-format1");
    if (const auto s = sections.find("FONT_CODE"); s != sections.end())
        if (const auto k = s->second.find("font_code"); k != s->second.end()) c.font_code = std::stoi(k->second);
    c.use_displaylist = std::stoi(get("RENDER_OPTIONS", "use_displaylist"));
    c.auto_key_mode = std::stoi(get("RENDER_OPTIONS", "auto_key_mode"));
    const auto optional_key = [&](const char* key, int fallback) {
        const auto s = sections.find(d);
        if (s == sections.end()) return fallback;
        const auto k = s->second.find(key);
        return k == s->second.end() ? fallback : std::stoi(k->second);
    };
    c.path_animation_speed = optional_key("path_animation_speed", 0);
    c.path_animation_path = optional_key("path_animation_path", 1);
    if (const auto s = sections.find("TARGA3200"); s != sections.end())  // _readSect_TARGA3200 00558920
        if (const auto k = s->second.find("clip_data_directory"); k != s->second.end()) c.targa_clip_directory = k->second;
    return c;
}

// ---- small objects ---------------------------------------------------------------------------------------------------------------

namespace native {

MaterialDoc material_default() {  // Material::Material 005B1B00 (update_color 005B1820 gives color = max(diffuse, emission, ambient * 0.2))
    MaterialDoc m;
    m.ambient = {0.2f, 0.2f, 0.2f};
    m.diffuse = {0.80000001f, 0.80000001f, 0.80000001f};
    m.emission = {0, 0, 0};
    m.specular = {0.2f, 0.2f, 0.2f};
    m.shininess = 25.6f;
    m.alpha = 1.0f;
    m.enlighted = true;
    const auto pick = [](float diffuse, float emission, float ambient) {
        double v = std::fmax(static_cast<double>(diffuse), static_cast<double>(emission));  // native: the smaller-or-equal branch keeps the second
        v = std::fmax(static_cast<double>(ambient) * 0.2000000029802322, v);
        return static_cast<float>(v);
    };
    m.color = {pick(m.diffuse.x, m.emission.x, m.ambient.x), pick(m.diffuse.y, m.emission.y, m.ambient.y), pick(m.diffuse.z, m.emission.z, m.ambient.z)};
    return m;
}

TextureDoc texture_default() {  // TEXTURE::TEXTURE 00668710
    TextureDoc t;
    t.vector_type = 1;
    t.environment = 8448;
    t.quality = 3;
    t.compression = 0;
    t.optimize = 0;
    t.color_quality = 1;
    t.map_pos_x = t.map_pos_y = t.map_rot_z = 0;
    t.map_scale_x = t.map_scale_y = 1;
    t.map_center_x = t.map_center_y = 0;
    t.wrap = 10497;
    t.map_rot_x = t.map_rot_y = t.map_rot_z2 = 0;
    t.resolution_value = 0;
    t.sharpen_value = 0;
    t.resolution_type = 0;
    return t;
}

TransformationDoc transformation_default() {  // TRANSFORMATION::TRANSFORMATION 006763E0 (POSXYZ 0053FF50, ROTATION 00428690, SCALING 0042A710, CENTER 00674E90)
    TransformationDoc t;
    t.scaling.scale = {1, 1, 1};
    t.auto_rotation = 0;
    t.billboard_axis = 2;
    return t;
}

}  // namespace native

namespace {

// Rendercamera::Update_Direction 0061E9B0: direction = (0, 0, -|direction|) * (identity rotated by Matrix::rotate_y(pan) then rotate_x(tilt))
// with Vertex3D::operator*= 004C4C40 (row vector times matrix) and Matrix::rotate_y/x 005DD8B0 / 005DD710. The matrix holds doubles (the
// pseudocode's float casts are the decompiler's), sin/cos are the CRT's double functions, only the result is stored as float.
Vec3 update_direction(Vec3 direction, float pan, float tilt) {
    const double length = static_cast<double>(std::sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z));
    double m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    constexpr double kDegrees = 3.14159265358979323846 / 180.0;  // __basedata.lfData[2]
    const auto rotate_y = [&](float angle) {
        if (angle == 0.0f) return;
        const double a = static_cast<double>(angle) * kDegrees;
        const double c = std::cos(a), s = std::sin(a);
        for (int col = 0; col < 4; ++col) {
            const double m0 = m[col], m8 = m[8 + col];
            m[col] = m0 * c - m8 * s;
            m[8 + col] = m8 * c + m0 * s;
        }
    };
    const auto rotate_x = [&](float angle) {
        if (angle == 0.0f) return;
        const double a = static_cast<double>(angle) * kDegrees;
        const double c = std::cos(a), s = std::sin(a);
        for (int col = 0; col < 4; ++col) {
            const double m4 = m[4 + col], m8 = m[8 + col];
            m[4 + col] = m4 * c + m8 * s;
            m[8 + col] = m8 * c - m4 * s;
        }
    };
    rotate_y(pan);
    rotate_x(tilt);
    const double x = 0, y = 0, z = -length;
    Vec3 out;
    out.x = static_cast<float>(m[4] * y + m[0] * x + m[8] * z + m[12]);
    out.y = static_cast<float>(m[1] * x + m[5] * y + m[9] * z + m[13]);
    out.z = static_cast<float>(m[2] * x + m[6] * y + m[10] * z + m[14]);
    return out;
}

CameraDoc default_camera_doc() {  // Rendercamera::Rendercamera 0061E520
    CameraDoc c;
    c.pos.pos = {0, 0, 500};  // SCENE::SCENE 00646910 camera loop
    c.pan = c.tilt = c.twist = 0;
    c.fovy = 45.0f;
    c.focal_plane_near = 0;
    c.focus_distance_offset = 0;
    c.focal_plane_internal = 0;
    c.focal_f_stop = 5.5999999f;
    c.focal_range_near = 25.0f;
    c.focal_value_near = 0;
    c.focal_plane_far = 0;
    c.focal_range_far = 25.0f;
    c.focal_value_far = 0;
    c.focal_plane = 500.0f;
    c.focal_blank = 100.0f;
    c.focal_falloff_near = 100.0f;
    c.focal_falloff_far = 100.0f;
    c.focal_magnitude = 50.0f;
    c.cx_percent = c.cy_percent = 0;  // cx = cy = 0
    c.direction.pos = {0, 0, bits_f(0xC4160000u)};  // direction.pos.next = -1005191168 = 0xC4160000 = -600.0f
    c.projection = 0;
    c.ortho = {-500.0f, 500.0f, -500.0f, 500.0f};  // orthoLeft, Right, Bottom, Top
    return c;
}

LightDoc default_light_doc(int index) {  // LIGHT::LIGHT 005D8C20 and the position / rotation table of SCENE::SCENE
    LightDoc l;
    l.color = native::material_default();
    l.exponent = 70.0f;
    l.cutoff = 90.0f;
    l.const_attenuation = 1.0f;
    l.linear_attenuation = 0;
    l.quad_attenuation = 0;
    l.active = 0;
    l.type = 3;
    l.name = "Light" + std::to_string(index + 1);
    const float zmag = bits_f(1150681088u);  // 0x44.. (positive); the negative constant -996802560 is its negation
    const float sx = (index & 1) ? 650.0f : -650.0f;
    const float sy = (index < 4) ? 850.0f : -850.0f;
    const float sz = ((index & 2) == 0) ? zmag : -zmag;
    l.position.pos = {sx, sy, sz};
    l.rotation.rot = {-sx, -sy, -sz};
    return l;
}

}  // namespace

SceneDoc default_scene(const SceneConfig& cfg) {
    SceneDoc s;
    // AN_STAGE::AN_STAGE 00646640: one director "Default" (AN_DIRECTOR::AN_DIRECTOR 0043B9B0), duration 10, no devices (AN_DEVICE_MANAGER 00434950)
    s.stage.duration_active = false;
    s.stage.duration = 10.0;
    DirectorDoc d;
    d.name = "Default";
    d.offset = 0;
    d.scale = 1;
    d.open = true;
    d.auto_start = false;
    d.events = empty_channel(ChannelKind::Event);
    s.stage.directors.push_back(std::move(d));

    // Targa3200::Targa3200 007331D0-family constructors 00640B30 / 00640920
    TargaDoc t;
    t.internal_keyer = static_cast<std::uint32_t>(cfg.targa_internal_keyer);
    t.foreground_priority = 100;
    t.foreground_target = 1;
    t.background_target = 1;
    for (int i = 0; i < 4; ++i) {
        TargaChannelDoc& ch = t.channels[i];
        ch.channel_id = static_cast<std::uint32_t>(i);
        ch.target = static_cast<std::uint32_t>(cfg.targa_target[i]);
        ch.pos_x = ch.pos_y = 0;
        ch.size_x = ch.size_y = 1;
        ch.crop_left = ch.crop_right = ch.crop_top = ch.crop_bottom = 0;
        ch.audio_volume = 1;
        ch.alpha = 1;
        ch.priority = static_cast<std::uint32_t>(static_cast<int>(cfg.targa_priority[i]));
        ch.format = 0;
    }
    s.targa = std::move(t);

    // Sound::Sound 0052B340 / SoundChannel::SoundChannel 0052B070
    for (int i = 0; i < 16; ++i) {
        SoundChannelDoc& ch = s.sound.channels[i];
        ch.channel_id = static_cast<std::uint32_t>(i);
        ch.volume = 1.0f;
        ch.balance = 0;
        ch.clip_in = ch.clip_out = 0;
        ch.d3_attenuation = 250.0f;
        ch.d3_gain = 50.0f;
        ch.doppler_effect = 50.0f;
    }
    // CgpClip::CgpClip 0071B920 / CgpClipChannel 0071B6C0
    CgpDoc cgp;
    for (int i = 0; i < 7; ++i) cgp.channels[i].channel_id = static_cast<std::uint32_t>(i);
    s.cgp = std::move(cgp);

    for (int i = 0; i < 8; ++i) s.lights[i] = default_light_doc(i);
    s.lights[0].active = 1;

    // Rendercamera loop of SCENE::SCENE: positions, then cameras 2..4 (index 1..3) get x and pan
    for (int i = 0; i < 16; ++i) s.cameras[i] = default_camera_doc();
    const std::array<std::array<float, 2>, 3> placed = {{{-100.0f, -10.0f}, {100.0f, 10.0f}, {200.0f, 20.0f}}};
    for (int i = 1; i <= 3; ++i) {
        CameraDoc& c = s.cameras[i];
        c.pos.pos.x = placed[i - 1][0];
        c.pan = placed[i - 1][1];
        // SCENE::SCENE calls Rendercamera::Update_Direction twice per camera; the second call starts from the rotated vector, whose length is not
        // exactly the first one's after float rounding (camera 4 differs by one ulp from a single call)
        c.direction.pos = update_direction(c.direction.pos, c.pan, c.tilt);
        c.direction.pos = update_direction(c.direction.pos, c.pan, c.tilt);
    }

    s.default_camera = 0;
    s.background_color = native::material_default();
    s.background_color.enlighted = false;
    s.background_color.color = {0, 0, 0};
    switch (cfg.alpha_clear_mode) {  // SCENE::SCENE: the switch on default_alpha_clear_mode
        case 0: case 2: case 3: case 4: s.alpha_clear_value = static_cast<std::uint32_t>(cfg.alpha_clear_mode); s.background_color.alpha = 0.0f; break;
        case 1: s.alpha_clear_value = 1; s.background_color.alpha = 1.0f; break;
        default: throw std::runtime_error("SceneConfig.alpha_clear_mode must be 0..4 (SCENE::SCENE leaves alpha_clear_value uninitialised otherwise)");
    }
    s.frame_rate = 1;
    for (auto& v : s.video_formats) v.format = 6407;
    s.background_image = native::texture_default();
    s.background_image.vector_type = 2;
    s.background_image.quality = 1;
    s.background_image_active = false;
    s.zsort_order_tolerance = 0.000099999997f;
    s.culling = true;
    s.zsort = 65538;
    s.sort_priority = {0, 3, 5};
    s.depth_buffer_state = true;
    s.mask_invert = 0;
    s.use_auto_key = false;
    s.rampler_area_active = false;
    s.s2v_index = 0;
    for (int i = 0; i < 10; ++i) s.s2v[i].name = "setup" + std::to_string(i + 1);  // S2V::S2V 00640FC0 sets "---", SCENE::SCENE overwrites
    s.draw_output_half_height = static_cast<std::uint32_t>(cfg.half_height_mode);
    s.flicker_filter = static_cast<std::uint32_t>(cfg.flicker_filter);
    s.ringing_filter = static_cast<std::uint32_t>(cfg.ringing_filter);
    s.draw_antialiasing_mode = 2;
    s.draw_defocus_mode = 0;
    s.enable_shadows = 1;
    s.camera_near = cfg.camera_near;
    s.camera_far = cfg.camera_far;
    s.camera_aspect = static_cast<std::uint32_t>(cfg.camera_aspect);
    s.user_aspect = cfg.user_aspect;
    s.use_relevant_area = false;
    s.relevant_area = {0.0f, 0.0f, 1.0f, 1.0f};
    s.cgp_chromakey_mode = 0xFFFFFFFFu;
    s.animation_style_new = cfg.animation_style != 0 ? 1u : 0u;
    return s;
}

ContainerDoc default_container(const SceneConfig&) {  // CONTAINER::CONTAINER 0057A500
    ContainerDoc c;
    c.name = "noname";
    c.active = 1;
    c.open = 1;
    c.transformation = native::transformation_default();
    c.locked = 0;
    c.rotation_order = 0;
    return c;
}

MaterialDoc default_material() { return native::material_default(); }  // Material::Material 005B1B00: what Materialpool::create_object makes

GeometryDoc default_text_geometry(const SceneConfig& cfg) {
    GeometryDoc g;
    g.name = "Text";  // set_type: an empty name becomes "Text"
    g.detail_setting = 999;
    g.lod_scale = 0;
    g.lod_used = 1;
    g.texcoord_scale = 1;
    g.shading = 1;
    g.shading_angle = 60.0f;
    g.type = 2;
    GeomText t;
    t.kerning = t.line_spacing = t.word_spacing = 0;
    t.orientation = static_cast<std::uint32_t>(cfg.text_orientation);
    t.v_orientation = 6;
    t.drop_shadow = Flag(false);
    t.drop_shadow_direction = 320.0f;
    t.drop_shadow_distance = 10.0f;
    t.drop_shadow_z_offset = -0.5f;
    t.use_soft_shadow = Flag(false);
    t.soft_shadow_level = 1;
    MaterialDoc m = native::material_default();
    m.enlighted = Flag(false);  // GEOM_TEXT::GEOM_TEXT: material->m_enlighted = false
    t.material = m;
    t.clock_format = cfg.clock_format;
    t.clock_active = Flag(false);
    t.clock_depend = 0;
    t.clock_min = t.clock_max = 0;
    t.clock_offset = 0;
    t.clock_loop = Flag(false);  // never initialised by the constructor: the engine writes whatever the heap held
    t.clock_dir = t.clock_sync = t.clock_position = 0;
    t.clock_pos_gui = "-1";
    t.clock_fixed_kern = 50.0f;
    t.clock_fixed_kern_use = Flag(false);
    t.clock_update_text = Flag(true);
    t.box_width = t.box_height = 500.0f;
    t.box_active = Flag(false);
    t.text_quality = 0;
    t.font_style = 0xFFFFFFFFu;
    t.sharpen = 0;
    t.char_orient = Flag(false);
    t.char_orient.byte = 46;
    t.fixed_kern_use = Flag(false);
    t.text_direction = static_cast<std::uint32_t>(cfg.text_direction);
    t.is_ime_editor = Flag(false);
    t.bbox_method = cfg.text_bbox_style != 0 ? 1u : 0u;
    t.wrap_on_any_char = Flag(false);
    t.wrap_on_height = Flag(true);
    g.data = std::move(t);
    return g;
}

}  // namespace videlicet::scene_edit
