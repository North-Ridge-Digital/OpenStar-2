// Scene XML exporter tests (include/videlicet/scene_xml.hpp, tests/recon/scene_export_xml.cpp). The lossless claim is
//   import_scene(parse(serialize(export_scene(doc)))) == doc
// checked on documents built here with every optional engaged and values that are not the defaults, on the synthetic scene of tests/synthetic_scene.hpp, and on strings and
// floats the XML text has to escape. The mutation check of the exporter is in docs/SCENE_XML_EXPORT.md (a perturbed visitor fails the first test).
#include "synthetic_scene.hpp"

#include "videlicet/scene_save.hpp"
#include "videlicet/scene_xml.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

using namespace videlicet;
using namespace videlicet::doc;

namespace {
void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

AnimChannel channel(ChannelKind kind, int keys, float base) {
    AnimChannel c;
    c.kind = kind;
    c.swing = true;
    c.loop = kind == ChannelKind::Float;
    c.loop_counter = 5;
    c.closed = kind == ChannelKind::Pos;
    for (int i = 0; i < keys; ++i) {
        AnimKey k;
        k.time = base + static_cast<float>(i) * 0.5f;
        k.name = "k" + std::to_string(i);
        k.value = {base + 1.f, base + 2.f, base + 3.f, base + 4.f};
        k.handle.left_angle = 0.25f * (i + 1);
        k.handle.right_weight = 0.75f;
        k.handle.lock_mode = 2;
        k.speed_handle.left_mode = 3;
        k.locked = true;
        k.use_speed_handle = true;
        k.rotation = {10, 20, 30};
        k.extra_spins = 2;
        k.interpolation = 1;
        k.scale = {2, 3, 4, 1};
        k.direction = 1;
        k.pause_length = 1.5f;
        k.text = "TAKE \"A\"";
        k.mode = 2;
        k.count_down_value = 9;
        k.use_count_down = true;
        k.clipname = "clip.avi";
        k.timecode_start = 3;
        k.timecode_end = 4;
        c.keys.push_back(k);
    }
    return c;
}

AnimGroup group(GroupKind kind, float base) {
    AnimGroup g;
    g.kind = kind;
    for (const ChannelKind k : group_layout(kind)) g.channels.push_back(channel(k, 2, base));
    return g;
}

MaterialDoc material(float v) {
    MaterialDoc m;
    m.ambient = {v, v + .1f, v + .2f};
    m.diffuse = {.3f, .4f, .5f};
    m.emission = {.6f, .7f, .8f};
    m.specular = {.9f, 1.f, .1f};
    m.shininess = 12.5f;
    m.color = {.25f, .5f, .75f};
    m.alpha = .5f;
    m.enlighted = true;
    m.animation = group(GroupKind::Material, 1);
    return m;
}

TextureDoc texture(bool picture) {
    TextureDoc t;
    if (picture) {
        PictureDoc p;
        p.dynamic_type = 3;
        p.format = 0x1908;
        p.size_x = 64;
        p.size_y = 32;
        ProceduralImage pi;
        pi.color_a = {1, 2, 3, 4};
        pi.color_b = {250, 251, 252, 253};
        pi.type = 2;
        pi.leaves = {{0x726, 7}, {0x732, 99}};
        p.procedural = pi;
        SubSceneImage s;
        s.scene_name = "Sub";
        s.scene_type = 1;
        s.x_offset = 1.5f;
        p.subscene = s;
        p.force_free_image_data = true;
        t.image = p;
    } else t.image = std::string("IMAGE*domesticSD/test/Icon&<>\"");
    t.image2 = TextureDoc::Second{"IMAGE*other", 4, .5f};
    t.vector_type = 1;
    t.environment = 2;
    t.quality = 3;
    t.map_pos_x = 1.f;
    t.map_scale_x = 2.f;
    t.map_rot_z2 = 7.f;
    t.resolution_value = 8.f;
    t.resolution_type = 2;
    t.animation = group(GroupKind::Texture, 2);
    return t;
}

PluginRecord plugin() {
    PluginRecord p;
    p.name = "Test_Plugin";
    p.active = Flag(true);
    const std::pair<std::uint32_t, std::uint32_t> scalars[] = {{1, 5}, {2, std::bit_cast<std::uint32_t>(2.5f)}, {3, 1}, {4, 0xfffffffeu}};
    for (const auto& [type, v] : scalars) {
        PluginParameter q;
        q.name = "p" + std::to_string(type);
        q.type = type;
        q.scalar = v;
        p.parameters.push_back(q);
    }
    PluginParameter s;
    s.name = "text";
    s.type = 7;
    s.text = "line1\nline2\ttab \xe9\x01";
    p.parameters.push_back(s);
    PluginParameter b;
    b.name = "blob";
    b.type = 17;
    b.blob = {0, 1, 0xfe, 0xff};
    p.parameters.push_back(b);
    PluginParameter r;
    r.name = "res";
    r.type = 25;
    r.resource_count = 2;
    r.resources = {"IMAGE*a/b", "FONT*x/y"};
    p.parameters.push_back(r);
    return p;
}

ContainerNode container(const std::string& name, int depth) {
    ContainerNode n;
    ContainerDoc& c = n.container;
    c.name = name;
    c.active = 0;
    c.open = 0;
    c.locked = 1;
    c.rotation_order = 4;
    c.director = std::string("Dir");
    c.transformation.position.pos = {1, 2, 3};
    c.transformation.position.animation = group(GroupKind::Position, 3);
    c.transformation.rotation.rot = {4, 5, 6};
    c.transformation.rotation.animation = group(GroupKind::Rotation, 4);
    c.transformation.scaling = {{7, 8, 9}, 1, group(GroupKind::Scaling, 5)};
    c.transformation.center = {-1, -2, -3};
    c.transformation.auto_rotation = 2;
    c.transformation.billboard_axis = 1;
    c.material = material(.1f);
    ContainerDoc::GeometrySlot g;
    g.active = 1;
    GeometryDoc geo;
    geo.name = "Geo";
    geo.type = 7;
    geo.lod_scale = 2;
    GeomText t;
    t.text = "Hello, \xb0 world";
    t.font = std::string("FONT*domesticSD/Test/Font");
    t.kerning = 1.5f;
    t.material = std::string("MATERIAL*pool/mat");
    TextProps tp;
    tp.use_color = 1;
    tp.color = {1, 0, 0};
    tp.position = {9, 8, 7};
    t.properties = {tp, tp};
    t.clock = std::string("clock");
    t.clock_min = 1.25;
    t.clock_max = 1e300;
    t.clock_loop = Flag(0x62);
    t.box_active = true;
    t.line_spacing = 1.1f, t.word_spacing = 1.2f, t.orientation = 2, t.v_orientation = 3, t.drop_shadow = true, t.drop_shadow_direction = 1.3f, t.drop_shadow_distance = 1.4f;
    t.drop_shadow_z_offset = 1.5f, t.use_soft_shadow = true, t.soft_shadow_level = 4, t.clock_format = "%H:%M", t.clock_active = true, t.clock_depend = 5, t.clock_offset = 6, t.clock_dir = 7;
    t.clock_sync = 8, t.clock_position = 9, t.clock_pos_gui = "gui", t.clock_fixed_kern = 1.6f, t.clock_fixed_kern_use = true, t.clock_update_text = true, t.box_width = 1.7f, t.box_height = 1.8f;
    t.text_quality = 10, t.font_style = 11, t.sharpen = 1.9f, t.char_orient = true, t.fixed_kern_use = true, t.text_direction = 12, t.is_ime_editor = true, t.bbox_method = 13;
    t.wrap_on_any_char = true, t.wrap_on_height = true;
    tp.kerning = 2.1f, tp.use_position = 1, tp.use_rotation = 2, tp.rotation = {1, 2, 3}, tp.use_scaling = 3, tp.scaling = {4, 5, 6}, tp.use_alpha = 4, tp.alpha = 2.2f, tp.use_center = 5;
    tp.center = {7, 8, 9}, tp.center_updates_position = true;
    t.properties = {tp, tp};
    geo.detail_setting = 3, geo.lod_used = 4, geo.texcoord_scale = 2.5f, geo.shading = 5, geo.shading_angle = 2.6f;
    geo.data = t;
    geo.animation = GeometryDoc::Animation{NamedChannels{{NamedChannel{"param", channel(ChannelKind::Float, 3, 7)}}}};
    g.object = geo;
    c.geometry = g;
    c.texture = Gated<TextureDoc>{1, texture(depth % 2 == 0)};
    c.alpha = Gated<AlphaDoc>{1, AlphaDoc{.5f, group(GroupKind::Alpha, 6)}};
    c.key = Gated<KeyDoc>{1, KeyDoc{Flag(false), Flag(false), Flag(true), .25f, Flag(true), 3, group(GroupKind::Key, 7)}};
    c.cache_source = Gated<CacheLayerDoc>{1, {3}};
    c.cache_target = Gated<CacheLayerDoc>{0, {4}};
    c.shadow_caster = Gated<ShadowCasterDoc>{1, {1, 2, .5f, {1, 2, 3}, 1}};
    c.shadow_receiver = Gated<ShadowReceiverDoc>{1, {1, 2, 3, .5f, 4, 5, .25f}};
    c.projector = Gated<ProjectorDoc>{1, {1, 2.f, 3, {1, 2, 3, 4}, {5, 6, 7, 8}}};
    c.projection_target = Gated<ProjectionTargetDoc>{1, {1, 2, .5f}};
    c.clipper_target = Gated<CacheLayerDoc>{1, {2}};
    ExpertDoc e;
    e.wireframe = true;
    e.wireframe_width = 3;
    e.mirror = 2;
    e.shade_model = 0x1d00;
    e.animation = group(GroupKind::Expert, 8);
    c.expert = Gated<ExpertDoc>{1, e};
    WindowMaskDoc w;
    w.x = 1, w.y = 2, w.width = 3, w.height = 4, w.inherit = 1;
    w.track_container = std::string("Other");
    w.track_container_active = true;
    w.animation = group(GroupKind::WindowMask, 9);
    c.window_mask = Gated<WindowMaskDoc>{1, w};
    ShaderDoc sh;
    sh.plugin = ShaderDoc::Plugin{plugin(), NamedChannels{{NamedChannel{"sp", channel(ChannelKind::Color, 2, 1)}}}};
    c.shader = Gated<ShaderDoc>{1, sh};
    c.georef = Gated<GeoRefDoc>{1, GeoRefDoc{Flag(false)}};
    c.priority_active = 1;
    ExtrusionDoc x;
    x.backface = true;
    x.shading_angle = 30;
    x.expert_spline.closed = true;
    x.expert_spline.points.push_back({{1, 2, 3}, {4, 5, 6}, {7, 8, 9}, {}});
    x.simple_spline.points.push_back({{3, 2, 1}, {6, 5, 4}, {9, 8, 7}, {}});
    x.bevel_type = 2;
    c.extrusion = Gated<ExtrusionDoc>{1, x};
    FunctionList fl;
    fl.plugins.push_back({plugin(), NamedChannels{{NamedChannel{"fp", channel(ChannelKind::Float, 2, 2)}}}});
    fl.plugins.push_back({std::nullopt, std::nullopt});
    c.function = fl;
    c.animation = ContainerDoc::AnimationBlock{1.5f, channel(ChannelKind::Flag, 2, 0)};
    if (depth < 2)
        for (int i = 0; i < 2; ++i) n.children.push_back(container(name + "." + std::to_string(i), depth + 1));
    return n;
}

// The geometry variants the text container does not reach: plugin, clock, polygon with splines, EV_GEOM with sub geometries and a texture, a group geometry with its own tree, a pooled reference.
std::vector<ContainerNode> geometry_variants() {
    std::vector<ContainerNode> out;
    auto make = [&](const std::string& name, GeometryDoc geo) {
        ContainerNode n;
        n.container.name = name;
        ContainerDoc::GeometrySlot g;
        g.active = 1;
        geo.name = name + "Geo";
        g.object = std::move(geo);
        n.container.geometry = g;
        out.push_back(n);
        return &out.back();
    };
    GeometryDoc plug;
    plug.type = 3;
    plug.data = GeomPlugin{plugin()};
    plug.animation = GeometryDoc::Animation{NamedChannels{{NamedChannel{"w", channel(ChannelKind::Float, 2, 1)}}}};
    make("PluginGeo", plug);
    GeometryDoc clk;
    clk.type = 4;
    clk.data = GeomClock{"%S", std::string("FONT*f/clk"), std::string("clk"), 2.5f, 3};
    make("ClockGeo", clk);
    GeometryDoc poly;
    poly.type = 5;
    EPolygon e;
    e.max_splines = 4;
    for (int i = 0; i < 2; ++i) {
        Spline2d s;
        s.style = 1 + i, s.state = 2 + i, s.closeness = 0.1 + i, s.range = {1.f, 2.f, 3.f, 4.f};
        for (int p = 0; p < 3; ++p) {
            SplinePoint sp;
            sp.state = p == 2 ? 0x4000 : p;
            sp.position = {1.f + p, 2.f + p};
            if (p != 2)
                for (auto& h : sp.handles) h = SplineHandle{1.f + p, 2.f, 3.f, 4.f, {5.f, 6.f + p}};
            s.points.push_back(sp);
        }
        e.splines.push_back(s);
    }
    poly.data = e;
    make("PolygonGeo", poly);
    GeometryDoc ev;
    ev.type = 6;
    EvGeom eg;
    SubGeom sg;
    sg.draw_mode = 4, sg.normal = {1, -2, 3}, sg.data = {1.f, 2.f, 3.f, 4.5f};
    eg.outline = {{0, sg}, {2, sg}};
    eg.imported = sg;
    eg.standard = {{1, sg}};
    eg.texture = {texture(false)};
    eg.fixed_x = true, eg.fixed_y = true, eg.fixed_z = true;
    eg.bounds = std::make_pair(Vec3{1, 2, 3}, Vec3{4, 5, 6});
    ev.geom = eg;
    TreeDoc inner;
    inner.roots.push_back(container("Inner", 2));
    inner.control_channels = {{"cc", "cl"}};
    ev.tree = {inner};
    make("EvGeo", ev);
    ContainerNode pooled;
    pooled.container.name = "Pooled";
    pooled.container.geometry = ContainerDoc::GeometrySlot{1, std::string("GEOM*pool/shape")};
    pooled.container.material = material(.7f);
    out.push_back(pooled);
    return out;
}

SceneDoc rich_scene() {
    SceneDoc s;
    s.stage.duration_active = true;
    s.stage.duration = 100.0 / 7.0;
    DirectorDoc d;
    d.name = "Director \"1\"";
    d.offset = 1;
    d.scale = 2;
    d.open = true;
    d.auto_start = true;
    d.events = channel(ChannelKind::Event, 3, 0);
    ActionDoc a;
    a.name = "Act";
    a.events = channel(ChannelKind::Action, 2, 0);
    d.actions = {a};
    s.stage.directors = {d};
    DeviceDoc dev;
    dev.id = 4;
    dev.director = std::string("Director");
    dev.channels = {channel(ChannelKind::Device, 2, 0)};
    s.stage.devices = {dev};
    s.tree.roots = {container("Top", 0), container("Second", 1)};
    for (auto& v : geometry_variants()) s.tree.roots[1].children.push_back(v);
    s.tree.control_channels = {{"chan", "loc"}};
    // every remaining member gets a distinct non-default value (a visitor that skips one makes the round trip fail)
    float fv = 0.37f;
    std::uint32_t uv = 100;
    auto F = [&] { fv += 0.731f; return fv; };
    auto U = [&] { return ++uv; };
    TargaDoc tg;
    tg.internal_keyer = U(), tg.foreground_priority = U(), tg.foreground_target = U(), tg.background_target = U();
    for (auto& c : tg.channels) {
        c.channel_id = U(), c.target = U(), c.pos_x = F(), c.pos_y = F(), c.size_x = F(), c.size_y = F(), c.crop_left = F(), c.crop_right = F(), c.crop_top = F(), c.crop_bottom = F();
        c.audio_volume = F(), c.alpha = F(), c.priority = U(), c.clip_name_relative = "clip" + std::to_string(U()), c.clip_in = F(), c.clip_out = F(), c.clip_autorun = true, c.format = U();
    }
    tg.channels[1].alpha_mask_image = std::string("mask");
    TargaChannelDoc::Animation an;
    an.channel = 2;
    an.events = channel(ChannelKind::Targa, 1, 0);
    an.floats[3] = channel(ChannelKind::Float, 2, 1);
    an.director = "Dir";
    tg.channels[1].animation = an;
    s.targa = tg;
    for (auto& c : s.sound.channels) {
        c.channel_id = U(), c.active = true, c.volume = F(), c.balance = F(), c.clip_name = "snd" + std::to_string(U()), c.clip_in = F(), c.clip_out = F(), c.clip_autorun = true;
        c.doppler_active = true, c.doppler_effect = F(), c.d3_gain = F(), c.d3_attenuation = F();
    }
    s.sound.channels[2].d3 = SoundChannelDoc::D3{"cont", Flag(true)};
    SoundChannelDoc::Animation sa;
    sa.channel = 2;
    sa.events = channel(ChannelKind::Sound, 2, 0);
    sa.balance = channel(ChannelKind::Float, 2, 0);
    sa.volume = channel(ChannelKind::Float, 2, 1);
    s.sound.channels[2].animation = sa;
    s.sound.channels[2].director = std::string("D");
    CgpDoc cg;
    for (auto& c : cg.channels) c.channel_id = U(), c.clip_name = "cgp" + std::to_string(U()), c.clip_in = F(), c.clip_out = F(), c.clip_autorun = true;
    cg.channels[0].animation = CgpClipChannelDoc::Animation{1, channel(ChannelKind::CgpClip, 2, 0)};
    cg.channels[0].director = std::string("cgd");
    s.cgp = cg;
    for (auto& l : s.lights) {
        l.position.pos = {F(), F(), F()}, l.rotation.rot = {F(), F(), F()}, l.color = material(F()), l.type = U(), l.active = U(), l.cutoff = F(), l.exponent = F(), l.name = "L" + std::to_string(U());
        l.const_attenuation = F(), l.linear_attenuation = F(), l.quad_attenuation = F();
    }
    s.lights[3].pos_tracking = TrackingRef{"loc", true};
    s.lights[3].rot_tracking = TrackingRef{"loc2", false};
    s.lights[3].animation = group(GroupKind::Light, 1);
    s.lights[3].director = std::string("d");
    s.lights[3].position.animation = group(GroupKind::Position, 2);
    s.lights[3].rotation.animation = group(GroupKind::Rotation, 3);
    for (auto& c : s.clippers) c.position.pos = {F(), F(), F()}, c.rotation.rot = {F(), F(), F()}, c.active = true, c.show = true, c.reverse_plane = true, c.track_container_active = true;
    s.clippers[2].container = std::string("cl");
    for (auto& c : s.cameras) {
        c.pos.pos = {F(), F(), F()}, c.pan = F(), c.tilt = F(), c.twist = F(), c.fovy = F(), c.focal_plane_near = F(), c.focus_distance_offset = F(), c.focal_plane_internal = F(), c.focal_f_stop = F();
        c.focal_range_near = F(), c.focal_value_near = F(), c.focal_plane_far = F(), c.focal_range_far = F(), c.focal_value_far = F(), c.focal_plane = F(), c.focal_blank = F();
        c.focal_falloff_near = F(), c.focal_falloff_far = F(), c.focal_magnitude = F(), c.cx_percent = F(), c.cy_percent = F(), c.direction.pos = {F(), F(), F()};
        c.projection = U(), c.use_external = true, c.locked = true, c.ortho = {F(), F(), F(), F()};
        c.tracking_remote_focus_active = true, c.link_fov_to_focus_blur = true, c.use_front_lens_offset = true;
    }
    s.cameras[5].fovy = 1.f / 3.f;
    s.cameras[5].pos_tracking = TrackingRef{"t", true};
    s.cameras[5].rot_tracking = CameraDoc::RotTracking{"r", Flag(true), Flag(true)};
    s.cameras[5].animation = group(GroupKind::Camera, 1);
    s.cameras[5].director = std::string("cd");
    s.cameras[5].pos.animation = group(GroupKind::Position, 4);
    s.cameras[5].direction.animation = group(GroupKind::Position, 5);
    s.default_camera = 5;
    s.alpha_clear_value = U();
    s.background_color = material(.9f);
    s.frame_rate = 30;
    s.culling = false, s.zsort = U(), s.zsort_order_tolerance = .125f, s.depth_buffer_state = false;
    s.background_image_active = true;
    s.background_image = texture(false);
    s.layout_type = U(), s.layout_number = U();
    for (auto& v : s.video_formats) v.format = U();
    s.misc_info = std::string("misc");
    s.function = FunctionList{{{plugin(), std::nullopt}}};
    s.enable_shadows = U(), s.mask_invert = U(), s.use_auto_key = true, s.auto_key_pos.pos = {F(), F(), F()}, s.auto_key_pos.animation = group(GroupKind::Position, 6);
    s.rampler_area_active = true, s.rampler_area_left = F(), s.rampler_area_right = F(), s.rampler_area_top = F(), s.rampler_area_bottom = F(), s.rampler_time_begin = F(), s.rampler_time_end = F();
    s.draw_output_half_height = U(), s.flicker_filter = U(), s.ringing_filter = U(), s.draw_antialiasing_mode = U(), s.draw_defocus_mode = U(), s.s2v_index = U();
    for (auto& e : s.s2v) e = S2VDoc{"s2v" + std::to_string(U()), F(), F(), F(), F()};
    s.camera_near = F(), s.camera_far = 1000.f, s.camera_aspect = U(), s.user_aspect = F();
    s.sort_priority = {3, 2, 1};
    s.relevant_area = {F(), F(), F(), F()};
    s.use_relevant_area = true;
    s.cgp_chromakey_mode = U(), s.animation_style_new = U();
    return s;
}

void round_trip(const SceneDoc& scene, const std::string& what, bool nan_member = false) {
    scene_xml::Stats exported, imported;
    const scene_xml::Node node = scene_xml::export_scene(scene, exported);
    const std::string text = scene_xml::serialize(node);
    const scene_xml::Node back = scene_xml::parse(text);
    const SceneDoc again = scene_xml::import_scene(back, imported);
    // NaN members never compare equal under operator==; those documents are compared through the exported text instead
    scene_xml::Stats again_stats;
    const bool same = nan_member ? scene_xml::serialize(scene_xml::export_scene(again, again_stats)) == text : again == scene;
    require(same, what + ": import(export(doc)) != doc");
    require(exported.leaves == imported.leaves && exported.leaves > 0, what + ": leaf counts differ");
    require(scene_xml::serialize(back) == text, what + ": serialise/parse is not idempotent");
    require(scene_save::write_scene(again) == scene_save::write_scene(scene), what + ": rewritten payloads differ");
}

void test_rich_document() {
    const SceneDoc scene = rich_scene();
    round_trip(scene, "rich scene");
    // the rich document also survives the binary codec, so the XML covers what the writer writes
    const auto payload = scene_save::write_scene(scene);
    round_trip(scene_save::parse_scene(payload), "rich scene through the A1 codec");
    scene_xml::Stats st;
    const std::string text = scene_xml::serialize(scene_xml::export_scene(scene, st));
    require(text.find("name=\"Top\"") != std::string::npos, "container name missing");
    require(text.find("text=\"Hello, \xc2\xb0 world\"") != std::string::npos, "text (Windows-1252 degree sign shown as UTF-8) missing");
    require(text.find("x-raw-text=\"") != std::string::npos, "raw alias of a non-UTF-8 string missing");
    require(text.find("fontstyle") == std::string::npos && text.find("font=\"FONT*domesticSD/Test/Font\"") != std::string::npos, "font missing");
    require(text.find("shininess=\"12.5\"") != std::string::npos, "material shininess missing");
    require(st.containers == 16, "container count");  // Top 7, Second 3, the five geometry variants, the inner container of the group geometry
    bool image = false, font = false, material_ref = false;
    for (const auto& a : st.assets) {
        image |= a.kind == "image" && a.location == "IMAGE*a/b";
        font |= a.kind == "font" && a.location == "FONT*domesticSD/Test/Font";
        material_ref |= a.kind == "material";
    }
    require(image && font && material_ref, "assets not collected (image from plugin resources, font, material)");
}

void test_scalars_and_text() {
    SceneDoc s;
    s.frame_rate = 0xffffffffu;
    s.zsort_order_tolerance = std::bit_cast<float>(0x7fc00123u);  // NaN with a payload
    s.user_aspect = -0.0f;
    s.camera_near = std::numeric_limits<float>::infinity();
    s.camera_far = std::numeric_limits<float>::denorm_min();
    s.alpha_clear_value = 7;
    s.misc_info = std::string("a&b<c>\"d'\r\n\t\x01\x7f\xff\xc3\x28 \xe2\x82\xac end");
    s.s2v[0].name = std::string("\0nul\0", 5);
    s.lights[0].name = "\xe6\x97\xa5\xe6\x9c\xac";  // valid UTF-8 kept as is
    s.sort_priority = {0xffffffffu};
    round_trip(s, "scalars and text", true);
    {  // the same document without the NaN is compared member by member, and the NaN keeps its payload bits
        SceneDoc t = s;
        t.zsort_order_tolerance = 0.5f;
        round_trip(t, "scalars and text without NaN");
        scene_xml::Stats st2;
        const std::string x = scene_xml::serialize(scene_xml::export_scene(s, st2));
        require(x.find("zsortOrderTolerance=\"nan:0x7fc00123\"") != std::string::npos, "NaN payload bits not written");
        require(x.find("userAspect=\"-0\"") != std::string::npos && x.find("cameraNear=\"inf\"") != std::string::npos, "-0 / inf not written");
    }
    // a value that is not a number or a missing attribute makes the importer throw
    scene_xml::Stats st;
    scene_xml::Node node = scene_xml::export_scene(s, st);
    bool threw = false;
    node.attrs.erase(std::remove_if(node.attrs.begin(), node.attrs.end(), [](const auto& a) { return a.first == "frameRate"; }), node.attrs.end());
    try { scene_xml::import_scene(node, st); } catch (const std::runtime_error&) { threw = true; }
    require(threw, "a missing attribute was accepted");
    node = scene_xml::export_scene(s, st);
    node.attrs.emplace_back("surprise", "1");
    threw = false;
    try { scene_xml::import_scene(node, st); } catch (const std::runtime_error&) { threw = true; }
    require(threw, "an unconsumed attribute was accepted");
    node = scene_xml::export_scene(s, st);
    node.children.emplace_back();
    node.children.back().name = "surprise";
    threw = false;
    try { scene_xml::import_scene(node, st); } catch (const std::runtime_error&) { threw = true; }
    require(threw, "an unconsumed element was accepted");
    // the escaped text is well-formed XML for the parser (control characters only as the raw alias)
    const std::string text = scene_xml::serialize(scene_xml::export_scene(s, st));
    for (const char c : text) require(static_cast<unsigned char>(c) >= 0x20 || c == '\n', "control character in the XML text");
}

void test_synthetic_scene() {
    const auto bytes = synthetic::scene_with_plugins("Top", {synthetic::Plugin{"Plug", {{"f", 2, 1.5f}, {"i", 1, std::int32_t(7)}, {"b", 3, true}, {"s", 7, std::string("text")}}}});
    // The fixture of synthetic_scene.hpp is a render-loader scene without the stage block, so the strict A1 parser rejects it: the exporter works on parsed documents only.
    bool rejected = false;
    try { scene_save::load_scene_file(bytes); } catch (const scene_save::ParseFailure&) { rejected = true; }
    require(rejected, "the synthetic fixture is expected to be rejected by the strict A1 parser");
    // The same content as a document: one container "Top" owning the same plugin and parameters.
    SceneDoc scene;
    ContainerNode top;
    top.container.name = "Top";
    PluginRecord rec;
    rec.name = "Plug";
    rec.active = Flag(true);
    PluginParameter pf{"f", 2, std::bit_cast<std::uint32_t>(1.5f), "", {}, {}, 0}, pi{"i", 1, 7, "", {}, {}, 0}, pb{"b", 3, 1, "", {}, {}, 0}, ps{"s", 7, 0, "text", {}, {}, 0};
    rec.parameters = {pf, pi, pb, ps};
    top.container.function = FunctionList{{{rec, std::nullopt}}};
    scene.tree.roots = {top};
    round_trip(scene, "synthetic scene");
    scene_xml::Stats st;
    const std::string text = scene_xml::serialize(scene_xml::export_scene(scene, st));
    require(text.find("name=\"Plug\"") != std::string::npos && text.find("name=\"f\"") != std::string::npos, "plugin parameters missing from the synthetic export");
    require(text.find("text=\"text\"") != std::string::npos, "plugin string parameter missing");
    require(st.containers == 1, "synthetic scene has one container");
}

void test_parser_errors() {
    for (const char* bad : {"<a", "<a b=1/>", "<a></b>", "<a/><b/>", "<a b=\"&bogus;\"/>", ""}) {
        bool threw = false;
        try { scene_xml::parse(bad); } catch (const std::runtime_error&) { threw = true; }
        require(threw, std::string("malformed XML accepted: ") + bad);
    }
    const auto n = scene_xml::parse("<?xml version=\"1.0\"?><!-- c --><a x=\"&#65;&#x42;&amp;&#10;\"><b/></a>");
    require(n.attrs.size() == 1 && n.attrs[0].second == "AB&\n" && n.children.size() == 1, "entity decoding");
}
}  // namespace

int main() {
    try {
        test_rich_document();
        test_scalars_and_text();
        test_synthetic_scene();
        test_parser_errors();
        std::cout << "scene_xml tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
