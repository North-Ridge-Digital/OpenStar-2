// Containers, the scene tree, the stage and the scene block itself.
#include "codec.hpp"

namespace videlicet::scene_save::detail {

namespace {

// `<gate> { active } end` followed by the object record: CONTAINER::Save 005779F0 writes one such pair per optional member.
template <class T, class Fn>
void gated(Io& io, std::uint16_t gate, std::optional<Gated<T>>& g, Fn&& object) {
    if (io.reading()) {
        if (in(io.peek(), {gate})) {
            g.emplace();
            io.b_u32(gate, g->active);
            object(g->object);
        }
    } else if (g) {
        io.b_u32(gate, g->active);
        object(g->object);
    }
}

void sync_container(Io& io, ContainerDoc& c) {  // CONTAINER::Save 005779F0
    io.open(0x0301);
    io.b_str(0x0304, c.name);
    io.b_u32(0x0310, c.active);
    io.b_u32(0x030a, c.open);
    sync(io, c.transformation);
    sync_material_slot(io, c.material);
    opt(io, c.geometry, {0x0306}, [&](ContainerDoc::GeometrySlot& s) {
        io.b_u32(0x0306, s.active);
        if (io.reading()) {
            if (in(io.peek(), {0x0309})) {
                std::string location;
                io.b_str(0x0309, location);
                s.object = std::move(location);
            } else {
                GeometryDoc g;
                sync(io, g);
                s.object = std::move(g);
            }
        } else if (auto* location = std::get_if<std::string>(&s.object)) {
            io.b_str(0x0309, *location);
        } else {
            sync(io, std::get<GeometryDoc>(s.object));
        }
    });
    gated(io, 0x0307, c.texture, [&](TextureDoc& t) { sync(io, t); });
    gated(io, 0x030c, c.alpha, [&](AlphaDoc& a) { sync(io, a); });
    gated(io, 0x030d, c.key, [&](KeyDoc& k) { sync(io, k); });
    gated(io, 0x0315, c.cache_source, [&](CacheLayerDoc& l) { sync_cache(io, l, 0x0902); });
    gated(io, 0x0316, c.cache_target, [&](CacheLayerDoc& l) { sync_cache(io, l, 0x0903); });
    gated(io, 0x0333, c.shadow_caster, [&](ShadowCasterDoc& s) { sync(io, s); });
    gated(io, 0x0334, c.shadow_receiver, [&](ShadowReceiverDoc& s) { sync(io, s); });
    gated(io, 0x0342, c.projector, [&](ProjectorDoc& p) { sync(io, p); });
    gated(io, 0x0343, c.projection_target, [&](ProjectionTargetDoc& p) { sync(io, p); });
    gated(io, 0x0349, c.clipper_target, [&](CacheLayerDoc& l) { sync_cache(io, l, 0x0913); });
    gated(io, 0x031b, c.expert, [&](ExpertDoc& e) { sync(io, e); });
    gated(io, 0x034d, c.window_mask, [&](WindowMaskDoc& w) { sync(io, w); });
    gated(io, 0x0356, c.shader, [&](ShaderDoc& s) { sync(io, s); });
    gated(io, 0x0354, c.georef, [&](GeoRefDoc& g) { sync(io, g); });
    if (io.reading()) {
        if (in(io.peek(), {0x031f})) {
            std::uint32_t active = 0;
            io.b_u32(0x031f, active);
            c.priority_active = active;
            io.open(0x1100);  // PRIORITY::Save 00618220: an empty block
            io.close(0x1100);
        }
    } else if (c.priority_active) {
        std::uint32_t active = *c.priority_active;
        io.b_u32(0x031f, active);
        io.open(0x1100);
        io.close(0x1100);
    }
    gated(io, 0x0320, c.extrusion, [&](ExtrusionDoc& e) { sync(io, e); });
    opt_gated(io, c.function, {0x1500}, [](const FunctionList& f) { return !f.plugins.empty(); }, [&](FunctionList& f) { sync(io, f); });
    opt_gated(io, c.animation, {0x0c07}, [&](const ContainerDoc::AnimationBlock&) { return animation_end(c, io.options()) != 0.0; },
              [&](ContainerDoc::AnimationBlock& a) {  // AN_CONTAINER::Save 0042ECE0
                  io.open(0x0c07);
                  io.m_f32(0x0c29, a.offset);
                  a.active.kind = ChannelKind::Flag;
                  sync(io, a.active);
                  io.close(0x0c07);
              });
    if (io.reading()) {
        if (in(io.peek(), {0x0312})) {
            c.director.emplace();
            io.b_str(0x0312, *c.director);
        }
    } else if (c.director) {
        io.b_str(0x0312, *c.director);
    }
    io.b_u32(0x0313, c.locked);
    io.b_u32(0x034e, c.rotation_order);
    io.close(0x0301);
}

// SCENETREE::save_loop 006572F0: a container, then (when it has children) 0303 and the child list; every list ends with ~0303,
// including the top-level one, whose ~0303 has no begin.
void sync_siblings(Io& io, std::vector<ContainerNode>& nodes, bool top) {
    if (io.reading()) {
        while (in(io.peek(), {0x0301})) {
            nodes.emplace_back();
            sync_container(io, nodes.back().container);
            if (in(io.peek(), {0x0303})) {
                io.open(0x0303);
                sync_siblings(io, nodes.back().children, false);
            }
        }
    } else {
        for (auto& n : nodes) {
            sync_container(io, n.container);
            if (!n.children.empty()) {
                io.open(0x0303);
                sync_siblings(io, n.children, false);
            }
        }
    }
    if (top) {
        if (!nodes.empty()) io.stray_end(0x0303);
    } else {
        io.close(0x0303);
    }
}

void sync_director(Io& io, DirectorDoc& d) {  // AN_DIRECTOR::Save 00435C00
    io.open(0x0c14);
    io.open(0x0c15);
    io.f32(d.offset);
    io.f32(d.scale);
    io.str(d.name);
    io.close(0x0c15);
    io.b_flag(0x0c30, d.open);
    io.m_flag(0x0c6d, d.auto_start);
    io.open(0x0c16);
    d.events.kind = ChannelKind::Event;
    sync(io, d.events);
    io.close(0x0c16);
    list(io, d.actions, 0x1200, [&](ActionDoc& a) {  // AN_ACTION::Save 0040E9E0
        io.open(0x1200);
        io.m_str(0x1201, a.name);
        io.open(0x1202);
        a.events.kind = ChannelKind::Action;
        sync(io, a.events);
        io.close(0x1202);
        io.close(0x1200);
    });
    io.close(0x0c14);
}

void sync_device(Io& io, DeviceDoc& d) {  // AN_DEVICE::Save 004328B0
    io.open(0x1700);
    io.m_u32(0x1701, d.id);
    if (io.reading()) {
        if (in(io.peek(), {0x1709})) {
            d.director.emplace();
            io.m_str(0x1709, *d.director);
        }
    } else if (d.director) {
        io.m_str(0x1709, *d.director);
    }
    list(io, d.channels, 0x1702, [&](AnimChannel& c) {
        io.open(0x1702);
        c.kind = ChannelKind::Device;
        sync(io, c);
        io.close(0x1702);
    });
    io.close(0x1700);
}

void sync_tracking(Io& io, std::optional<TrackingRef>& t, std::uint16_t location, std::uint16_t active) {
    if (io.reading()) {
        if (in(io.peek(), {location})) {
            t.emplace();
            io.b_str(location, t->location);
            io.b_flag(active, t->active);
        }
    } else if (t) {
        io.b_str(location, t->location);
        io.b_flag(active, t->active);
    }
}

void sync_director_ref(Io& io, std::optional<std::string>& d, std::uint16_t token) {
    if (io.reading()) {
        if (in(io.peek(), {token})) {
            d.emplace();
            io.b_str(token, *d);
        }
    } else if (d) {
        io.b_str(token, *d);
    }
}

}  // namespace

void sync(Io& io, TreeDoc& t) {  // SCENETREE::Save 0065A070
    io.open(0x0302);
    sync_siblings(io, t.roots, true);
    list(io, t.control_channels, 0x030e, [&](ControlChannel& c) {
        io.m_str(0x030e, c.name);
        io.m_str(0x030f, c.location);
    });
    io.close(0x0302);
}

void sync(Io& io, StageDoc& s) {  // AN_STAGE::Save 0045C9D0
    io.open(0x0c18);
    io.m_flag(0x0c72, s.duration_active);
    io.m_f64(0x0c73, s.duration);
    list(io, s.directors, 0x0c14, [&](DirectorDoc& d) { sync_director(io, d); });
    io.open(0x1708);  // AN_DEVICE_MANAGER::Save 00433E50
    list(io, s.devices, 0x1700, [&](DeviceDoc& d) { sync_device(io, d); });
    io.close(0x1708);
    io.close(0x0c18);
}

void sync(Io& io, LightDoc& l) {  // LIGHT::Save 005D8290
    io.open(0x0800);
    sync(io, l.position);
    sync(io, l.rotation);
    sync(io, l.color);
    io.b_u32(0x0801, l.type);
    io.b_u32(0x0802, l.active);
    io.b_f32(0x0803, l.cutoff);
    io.b_f32(0x0804, l.exponent);
    io.b_str(0x0805, l.name);
    sync_tracking(io, l.pos_tracking, 0x0806, 0x0807);
    sync_tracking(io, l.rot_tracking, 0x0808, 0x0809);
    opt_gated(io, l.animation, {0x0c5c}, [](const AnimGroup& g) { return g.end() != 0.0; },
              [&](AnimGroup& g) {
                  g.kind = GroupKind::Light;
                  sync(io, g);
              });
    sync_director_ref(io, l.director, 0x080a);
    io.b_f32(0x080b, l.const_attenuation);
    io.b_f32(0x080c, l.linear_attenuation);
    io.b_f32(0x080d, l.quad_attenuation);
    io.close(0x0800);
}

void sync(Io& io, ClipperDoc& c) {  // Clipper::Save 00540B80
    io.open(0x2200);
    sync(io, c.position);
    sync(io, c.rotation);
    io.b_flag(0x2201, c.active);
    io.b_flag(0x2202, c.show);
    io.b_flag(0x2203, c.reverse_plane);
    sync_director_ref(io, c.container, 0x2204);
    io.b_flag(0x2205, c.track_container_active);
    io.close(0x2200);
}

void sync(Io& io, CameraDoc& c) {  // Rendercamera::Save 0061EB00
    io.open(0x0d00);
    sync(io, c.pos);
    io.b_f32(0x0d01, c.pan);
    io.b_f32(0x0d02, c.tilt);
    io.b_f32(0x0d07, c.twist);
    io.b_f32(0x0d03, c.fovy);
    io.b_f32(0x0d04, c.focal_plane_near);
    io.b_f32(0x0d1c, c.focus_distance_offset);
    io.b_f32(0x0d1e, c.focal_plane_internal);
    io.b_f32(0x0d1d, c.focal_f_stop);
    io.b_f32(0x0d13, c.focal_range_near);
    io.b_f32(0x0d15, c.focal_value_near);
    io.b_f32(0x0d16, c.focal_plane_far);
    io.b_f32(0x0d17, c.focal_range_far);
    io.b_f32(0x0d18, c.focal_value_far);
    io.b_f32(0x0d20, c.focal_plane);
    io.b_f32(0x0d21, c.focal_blank);
    io.b_f32(0x0d22, c.focal_falloff_near);
    io.b_f32(0x0d23, c.focal_falloff_far);
    io.b_f32(0x0d24, c.focal_magnitude);
    io.b_f32(0x0d0f, c.cx_percent);
    io.b_f32(0x0d10, c.cy_percent);
    io.open(0x0d08);
    sync(io, c.direction);
    io.close(0x0d08);
    sync_tracking(io, c.pos_tracking, 0x0d09, 0x0d0a);
    if (io.reading()) {
        if (in(io.peek(), {0x0d0b})) {
            c.rot_tracking.emplace();
            io.b_str(0x0d0b, c.rot_tracking->location);
            io.b_flag(0x0d0c, c.rot_tracking->active);
            io.b_flag(0x0d14, c.rot_tracking->track_focus_active);
        }
    } else if (c.rot_tracking) {
        io.b_str(0x0d0b, c.rot_tracking->location);
        io.b_flag(0x0d0c, c.rot_tracking->active);
        io.b_flag(0x0d14, c.rot_tracking->track_focus_active);
    }
    io.m_u32(0x0d0d, c.projection);
    io.m_flag(0x0d0e, c.use_external);
    io.m_flag(0x0d11, c.locked);
    opt_gated(io, c.animation, {0x0c55}, [](const AnimGroup& g) { return g.end() != 0.0; },
              [&](AnimGroup& g) {
                  g.kind = GroupKind::Camera;
                  sync(io, g);
              });
    sync_director_ref(io, c.director, 0x0d12);
    io.open(0x0d19);
    for (auto& v : c.ortho) io.f32(v);
    io.close(0x0d19);
    io.b_flag(0x0d1a, c.tracking_remote_focus_active);
    io.b_flag(0x0d1b, c.link_fov_to_focus_blur);
    io.b_flag(0x0d1f, c.use_front_lens_offset);
    io.close(0x0d00);
}

namespace {

void sync_sound_channel(Io& io, SoundChannelDoc& s) {  // SoundChannel::Save 0052A6A0
    io.open(0x2802);
    io.m_u32(0x2803, s.channel_id);
    io.m_flag(0x2804, s.active);
    io.m_f32(0x2818, s.volume);
    io.m_f32(0x2817, s.balance);
    io.m_str(0x280f, s.clip_name);
    io.m_f32(0x2810, s.clip_in);
    io.m_f32(0x2811, s.clip_out);
    io.m_flag(0x2812, s.clip_autorun);
    io.m_flag(0x2819, s.doppler_active);
    io.m_f32(0x281a, s.doppler_effect);
    io.m_f32(0x281b, s.d3_gain);
    opt(io, s.d3, {0x2813}, [&](SoundChannelDoc::D3& d) {
        io.m_str(0x2813, d.container);
        io.m_flag(0x2814, d.active);
    });
    io.m_f32(0x2815, s.d3_attenuation);
    opt_gated(io, s.animation, {0x1720}, [](const SoundChannelDoc::Animation& a) { return animation_end(a) != 0.0; },
              [&](SoundChannelDoc::Animation& a) {  // AN_SOUND_CHANNEL::Save 0045AE70
                  io.open(0x1720);
                  io.b_u32(0x1721, a.channel);
                  io.open(0x1702);
                  a.events.kind = ChannelKind::Sound;
                  sync(io, a.events);
                  io.close(0x1702);
                  io.open(0x1723);
                  a.balance.kind = ChannelKind::Float;
                  sync(io, a.balance);
                  io.close(0x1723);
                  io.open(0x1724);
                  a.volume.kind = ChannelKind::Float;
                  sync(io, a.volume);
                  io.close(0x1724);
                  io.close(0x1720);
              });
    sync_director_ref(io, s.director, 0x1709);
    io.close(0x2802);
}

void sync_cgp_channel(Io& io, CgpClipChannelDoc& c) {  // CgpClipChannel::Save 0071B1E0
    io.open(0x2901);
    io.m_u32(0x2902, c.channel_id);
    io.m_str(0x2904, c.clip_name);
    io.m_f32(0x2905, c.clip_in);
    io.m_f32(0x2906, c.clip_out);
    io.m_flag(0x2907, c.clip_autorun);
    opt_gated(io, c.animation, {0x1725}, [](const CgpClipChannelDoc::Animation& a) { return a.events.end() != 0.0; },
              [&](CgpClipChannelDoc::Animation& a) {  // AN_CGP_CLIP_CHANNEL::Save 00414EF0
                  io.open(0x1725);
                  io.b_u32(0x1726, a.channel);
                  io.open(0x1702);
                  a.events.kind = ChannelKind::CgpClip;
                  sync(io, a.events);
                  io.close(0x1702);
                  io.close(0x1725);
              });
    sync_director_ref(io, c.director, 0x1709);
    io.close(0x2901);
}

void sync_targa_animation(Io& io, TargaChannelDoc::Animation& a) {  // AN_TARGA3200_CHANNEL::Save 004600F0
    static constexpr std::uint16_t tokens[11] = {0x170d, 0x170e, 0x170f, 0x1710, 0x1711, 0x1712, 0x1713, 0x1714, 0x1718, 0x1715, 0x1716};
    io.open(0x170b);
    io.b_u32(0x170c, a.channel);
    if (io.reading()) {
        if (in(io.peek(), {0x1702})) {
            a.events.emplace();
            io.open(0x1702);
            a.events->kind = ChannelKind::Targa;
            sync(io, *a.events);
            io.close(0x1702);
        }
    } else if (a.events) {
        io.open(0x1702);
        sync(io, *a.events);
        io.close(0x1702);
    }
    for (int i = 0; i < 11; ++i) {
        io.open(tokens[i]);
        a.floats[i].kind = i == 10 ? ChannelKind::Int : ChannelKind::Float;
        sync(io, a.floats[i]);
        io.close(tokens[i]);
    }
    io.close(0x170b);
}

void sync_targa_channel(Io& io, TargaChannelDoc& t) {  // CVTarga3200Channel::Save 00734950
    io.open(0x2302);
    io.m_u32(0x2303, t.channel_id);
    io.m_u32(0x2313, t.target);
    io.m_f32(0x2305, t.pos_x);
    io.m_f32(0x2306, t.pos_y);
    io.m_f32(0x2307, t.size_x);
    io.m_f32(0x2308, t.size_y);
    io.m_f32(0x2309, t.crop_left);
    io.m_f32(0x230a, t.crop_right);
    io.m_f32(0x230b, t.crop_top);
    io.m_f32(0x230c, t.crop_bottom);
    io.m_f32(0x2318, t.audio_volume);
    io.m_f32(0x230d, t.alpha);
    io.m_u32(0x230e, t.priority);
    io.m_str(0x230f, t.clip_name_relative);
    io.m_f32(0x2310, t.clip_in);
    io.m_f32(0x2311, t.clip_out);
    io.m_flag(0x2312, t.clip_autorun);
    io.m_u32(0x2314, t.format);
    if (io.reading()) {
        if (in(io.peek(), {0x2330})) {
            t.alpha_mask_image.emplace();
            io.m_str(0x2330, *t.alpha_mask_image);
        }
    } else if (t.alpha_mask_image) {
        io.m_str(0x2330, *t.alpha_mask_image);
    }
    // animation block, then the 1709 director block; native condition: animation && end != 0 && director != null
    opt_gated(io, t.animation, {0x170b}, [](const TargaChannelDoc::Animation& a) { return animation_end(a) != 0.0; },
              [&](TargaChannelDoc::Animation& a) {
                  sync_targa_animation(io, a);
                  io.b_str(0x1709, a.director);
              });
    io.close(0x2302);
}

}  // namespace

void sync(Io& io, ContainerDoc& c) { sync_container(io, c); }
void sync(Io& io, DirectorDoc& d) { sync_director(io, d); }
void sync(Io& io, DeviceDoc& d) { sync_device(io, d); }
void sync(Io& io, SoundChannelDoc& s) { sync_sound_channel(io, s); }
void sync(Io& io, CgpClipChannelDoc& c) { sync_cgp_channel(io, c); }
void sync(Io& io, TargaChannelDoc& t) { sync_targa_channel(io, t); }

void sync(Io& io, SoundDoc& s) {  // Sound::Save 0052A2D0
    io.open(0x2800);
    for (auto& c : s.channels) sync_sound_channel(io, c);
    io.close(0x2800);
}

void sync(Io& io, CgpDoc& c) {  // CgpClip::Save 0071AE80
    io.open(0x2900);
    for (auto& ch : c.channels) sync_cgp_channel(io, ch);
    io.close(0x2900);
}

void sync(Io& io, TargaDoc& t) {  // Targa3200::Save 007331D0
    io.open(0x2300);
    io.m_u32(0x2301, t.internal_keyer);
    io.m_u32(0x2315, t.foreground_priority);
    io.m_u32(0x2316, t.foreground_target);
    io.m_u32(0x2317, t.background_target);
    for (auto& ch : t.channels) sync_targa_channel(io, ch);
    io.close(0x2300);
}

namespace {

template <class T, std::size_t N>
void indexed(Io& io, std::uint16_t token, std::array<T, N>& items) {  // `token { index, object }` repeated for each array element
    for (std::uint32_t i = 0; i < N; ++i) {
        io.open(token);
        std::uint32_t index = i;
        io.u32(index);
        if (io.reading() && index != i) io.fail("indexed record out of order");
        sync(io, items[i]);
        io.close(token);
    }
}

}  // namespace

void sync(Io& io, SceneDoc& s) {  // SCENE::Save 006459D0, licensed path
    io.open(0x0300);
    sync(io, s.stage);
    sync(io, s.tree);
    opt(io, s.targa, {0x2300}, [&](TargaDoc& t) { sync(io, t); });
    sync(io, s.sound);
    opt(io, s.cgp, {0x2900}, [&](CgpDoc& c) { sync(io, c); });
    indexed(io, 0x030b, s.lights);
    indexed(io, 0x0348, s.clippers);
    indexed(io, 0x031c, s.cameras);
    io.m_u32(0x0314, s.default_camera);
    io.m_u32(0x0344, s.alpha_clear_value);
    io.mark(0x0318);
    sync(io, s.background_color);
    io.m_u32(0x0319, s.frame_rate);
    io.m_flag(0x0322, s.culling);
    io.m_u32(0x0345, s.zsort);
    io.m_f32(0x0358, s.zsort_order_tolerance);
    io.m_flag(0x0346, s.depth_buffer_state);
    io.m_flag(0x0324, s.background_image_active);
    io.open(0x0323);
    sync(io, s.background_image);
    io.close(0x0323);
    io.m_u32(0x031d, s.layout_type);
    io.m_u32(0x031e, s.layout_number);
    for (std::uint32_t i = 0; i < 4; ++i) {
        io.open(0x031a);
        std::uint32_t index = i;
        io.u32(index);
        if (io.reading() && index != i) io.fail("video format record out of order");
        io.u32(s.video_formats[i].format);
        std::uint32_t two = 2;  // SCENE::Save writes the literal 2 (v17) as the third value
        io.u32(two);
        if (io.reading() && two != 2) io.fail("031A constant is not 2");
        io.close(0x031a);
    }
    if (io.reading()) {
        if (in(io.peek(), {0x0352})) {
            s.misc_info.emplace();
            io.b_str(0x0352, *s.misc_info);
        }
    } else if (s.misc_info && !s.misc_info->empty()) {
        io.b_str(0x0352, *s.misc_info);
    }
    opt_gated(io, s.function, {0x1500}, [](const FunctionList& f) { return !f.plugins.empty(); }, [&](FunctionList& f) { sync(io, f); });
    io.m_u32(0x0339, s.enable_shadows);
    io.m_u32(0x0325, s.mask_invert);
    io.m_flag(0x0328, s.use_auto_key);
    io.open(0x0329);
    sync(io, s.auto_key_pos);
    io.close(0x0329);
    io.m_flag(0x0330, s.rampler_area_active);
    io.m_f32(0x032c, s.rampler_area_left);
    io.m_f32(0x032d, s.rampler_area_right);
    io.m_f32(0x032e, s.rampler_area_top);
    io.m_f32(0x032f, s.rampler_area_bottom);
    io.m_f32(0x0331, s.rampler_time_begin);
    io.m_f32(0x0332, s.rampler_time_end);
    io.m_u32(0x0335, s.draw_output_half_height);
    io.m_u32(0x0353, s.flicker_filter);
    io.m_u32(0x0362, s.ringing_filter);
    io.m_u32(0x0350, s.draw_antialiasing_mode);
    io.m_u32(0x0359, s.draw_defocus_mode);
    io.m_u32(0x0337, s.s2v_index);
    for (std::uint32_t i = 0; i < 10; ++i) {  // 033A { index, name, x, y, z, rotation }
        io.open(0x033a);
        std::uint32_t index = i;
        io.u32(index);
        if (io.reading() && index != i) io.fail("s2v record out of order");
        auto& e = s.s2v[i];
        io.str(e.name);
        io.f32(e.x);
        io.f32(e.y);
        io.f32(e.z);
        io.f32(e.rot);
        io.close(0x033a);
    }
    io.m_f32(0x033d, s.camera_near);  // native writes camera_far here when the licence check failed; pinned to the licensed path
    io.m_f32(0x033e, s.camera_far);
    io.m_u32(0x034f, s.camera_aspect);
    io.m_f32(0x0360, s.user_aspect);
    io.open(0x0347);
    if (io.reading()) {
        while (io.at_data()) {
            std::uint32_t v = 0;
            io.u32(v);
            s.sort_priority.push_back(v);
        }
    } else {
        for (auto v : s.sort_priority) io.u32(v);
    }
    io.close(0x0347);
    io.open(0x034a);
    for (auto& v : s.relevant_area) io.f32(v);
    io.close(0x034a);
    io.m_flag(0x034b, s.use_relevant_area);
    io.m_u32(0x0355, s.cgp_chromakey_mode);
    io.m_u32(0x0361, s.animation_style_new);
    io.close(0x0300);
}

}  // namespace videlicet::scene_save::detail
