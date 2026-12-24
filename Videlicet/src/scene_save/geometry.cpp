// Texture, picture and geometry records.
#include "codec.hpp"

#include <cmath>

namespace videlicet::scene_save::detail {

namespace {

// ---- PICTURE (dynamic images only: the static branch carries pixel data and is not part of scene files) -----------

bool procedural_leaf(std::uint16_t t) {
    return (t >= 0x0726 && t <= 0x072d) || t == 0x0732 || (t >= 0x0738 && t <= 0x073d) || (t >= 0x0741 && t <= 0x0745);
}

void sync_procedural(Io& io, ProceduralImage& p) {  // proceduralImageData::Save 0061BB90 and the type specific Save
    io.open(0x071f);
    for (auto& b : p.color_a) io.u8(b);
    io.close(0x071f);
    io.open(0x0720);
    for (auto& b : p.color_b) io.u8(b);
    io.close(0x0720);
    io.m_u32(0x071d, p.type);
    io.mark(0x071e);
    if (io.reading()) {
        while (true) {
            const auto t = io.peek();
            if (!t || !procedural_leaf(*t)) break;
            io.mark(*t);
            std::uint32_t v = 0;
            io.u32(v);
            p.leaves.emplace_back(*t, v);
        }
    } else {
        for (auto& [t, v] : p.leaves) io.m_u32(t, v);
    }
}

void sync_subscene(Io& io, SubSceneImage& s) {  // subSceneImageData::Save 006612B0
    io.m_u32(0x0749, s.scene_type);
    io.m_u32(0x074a, s.camera_type);
    io.m_u32(0x074b, s.camera_number);
    io.m_u32(0x074c, s.light_number);
    io.m_u32(0x074d, s.container_id);
    io.m_str(0x074e, s.scene_name);
    io.m_u32(0x074f, s.render_mode);
    io.m_flag(0x0750, s.always_visible);
    io.m_u8(0x0752, s.update_mode);
    io.m_u32(0x0753, s.crop_scene);
    io.m_f32(0x0756, s.x_offset);
    io.m_f32(0x0757, s.y_offset);
    io.m_f32(0x0754, s.size_x);
    io.m_f32(0x0755, s.size_y);
}

}  // namespace

void sync(Io& io, PictureDoc& p) {  // PICTURE::Save 005B8E70, dynamic branch
    io.open(0x0700);
    if (io.reading()) {
        if (!in(io.peek(), {0x0712})) io.fail("static PICTURE records (076C/0704 pixel data) are not part of the scene document");
        p.dynamic_type = 0;
    } else if (!p.dynamic_type) {
        io.fail("static PICTURE records are not supported by the scene writer");
    }
    io.b_u32(0x0712, *p.dynamic_type);
    io.b_u32(0x0715, p.format);
    io.b_u32(0x0716, p.size_x);
    io.b_u32(0x0717, p.size_y);
    opt(io, p.procedural, {0x071c}, [&](ProceduralImage& pi) {
        io.open(0x071c);
        sync_procedural(io, pi);
        io.close(0x071c);
    });
    opt(io, p.subscene, {0x0748}, [&](SubSceneImage& s) {
        io.open(0x0748);
        sync_subscene(io, s);
        io.close(0x0748);
    });
    io.b_flag(0x0762, p.force_free_image_data);
    io.close(0x0700);
}

void sync(Io& io, TextureDoc& t) {  // TEXTURE::Save 0066E200
    io.open(0x0a00);
    // image: a name / pool location (0A05) or an embedded dynamic PICTURE (0700)
    if (io.reading()) {
        const auto next = io.peek();
        if (next && *next == 0x0a05) {
            std::string name;
            io.b_str(0x0a05, name);
            t.image = std::move(name);
        } else if (next && *next == 0x0700) {
            PictureDoc p;
            sync(io, p);
            t.image = std::move(p);
        }
    } else if (auto* name = std::get_if<std::string>(&t.image)) {
        io.b_str(0x0a05, *name);
    } else if (auto* p = std::get_if<PictureDoc>(&t.image)) {
        sync(io, *p);
    }
    opt(io, t.image2, {0x0a0c}, [&](TextureDoc::Second& s) {
        io.b_str(0x0a0c, s.name);
        io.m_u32(0x0a0d, s.combine);
        io.m_f32(0x0a0e, s.blend_factor);
    });
    io.b_u32(0x0a01, t.vector_type);
    io.b_u32(0x0a02, t.environment);
    io.b_u32(0x0a06, t.quality);
    io.b_u32(0x0a15, t.compression);
    io.b_u32(0x0a14, t.optimize);
    io.b_u32(0x0a13, t.color_quality);
    io.open(0x0a03);
    io.f32(t.map_pos_x);
    io.f32(t.map_pos_y);
    io.f32(t.map_rot_z);
    io.f32(t.map_scale_x);
    io.f32(t.map_scale_y);
    io.f32(t.map_center_x);
    io.f32(t.map_center_y);
    io.u32(t.wrap);
    io.close(0x0a03);
    io.b_f32(0x0a07, t.map_rot_x);
    io.b_f32(0x0a08, t.map_rot_y);
    io.b_f32(0x0a0a, t.map_rot_z2);
    io.b_f32(0x0a10, t.resolution_value);
    io.b_f32(0x0a12, t.sharpen_value);
    io.b_u32(0x0a11, t.resolution_type);
    sync_anim(io, t.animation, GroupKind::Texture, 0x0c36);
    io.close(0x0a00);
}

// ---- geometry data objects --------------------------------------------------------------------------------

namespace {

bool props_default(const TextProps& v) {  // the skip test of GEOM_TEXT::Save 0049F8A0 (use_color is not part of it)
    return v.kerning < 0.0001f && v.kerning > -0.0001f && v.use_position == 0 && v.use_rotation == 0 && v.use_scaling == 0 &&
           v.use_center == 0 && v.use_alpha == 0;
}

void sync_props(Io& io, TextProps& p) {  // GEOM_TEXT_PROPS::Save 0049EF10
    io.open(0x0241);
    io.m_f32(0x0242, p.kerning);
    io.m_u32(0x025d, p.use_position);
    io.m_vec3(0x0265, p.position);
    io.m_u32(0x025f, p.use_rotation);
    io.m_vec3(0x0266, p.rotation);
    io.m_u32(0x0261, p.use_scaling);
    io.m_vec3(0x0267, p.scaling);
    io.m_u32(0x026b, p.use_alpha);
    io.m_f32(0x026a, p.alpha);
    io.m_u32(0x026e, p.use_color);
    io.b_vec3(0x026d, p.color);
    io.m_u32(0x0263, p.use_center);
    io.m_vec3(0x0268, p.center);
    io.m_flag(0x0269, p.center_updates_position);
    io.close(0x0241);
}

void sync_text(Io& io, GeomText& g) {  // GEOM_TEXT::Save 0049F8A0
    io.open(0x0216);
    io.b_str(0x0217, g.text);
    if (io.reading()) {
        if (in(io.peek(), {0x0218})) {
            g.font.emplace();
            io.b_str(0x0218, *g.font);
        }
    } else if (g.font) {
        io.b_str(0x0218, *g.font);
    }
    io.b_f32(0x0219, g.kerning);
    io.b_f32(0x021a, g.line_spacing);
    io.b_f32(0x024d, g.word_spacing);
    io.b_u32(0x021b, g.orientation);
    io.b_u32(0x0237, g.v_orientation);
    io.b_flag(0x022c, g.drop_shadow);
    io.b_f32(0x022d, g.drop_shadow_direction);
    io.b_f32(0x022e, g.drop_shadow_distance);
    io.b_f32(0x022f, g.drop_shadow_z_offset);
    io.b_flag(0x0238, g.use_soft_shadow);
    io.b_u32(0x0239, g.soft_shadow_level);
    sync_material_slot(io, g.material);
    if (io.reading()) {
        while (in(io.peek(), {0x0241})) {
            g.properties.emplace_back();
            sync_props(io, g.properties.back());
        }
    } else {
        bool any = false;
        for (const auto& v : g.properties) any = any || !props_default(v);
        if (any)
            for (auto& v : g.properties) sync_props(io, v);
    }
    if (io.reading()) {
        if (in(io.peek(), {0x0227})) {
            g.clock.emplace();
            io.b_str(0x0227, *g.clock);
        }
    } else if (g.clock) {
        io.b_str(0x0227, *g.clock);
    }
    io.b_str(0x0229, g.clock_format);
    io.b_flag(0x0243, g.clock_active);
    io.b_u32(0x0244, g.clock_depend);
    io.b_f64(0x0245, g.clock_min);
    io.b_f64(0x0246, g.clock_max);
    io.b_u32(0x0247, g.clock_offset);
    io.b_flag(0x0248, g.clock_loop);
    io.b_u32(0x0249, g.clock_dir);
    io.b_u32(0x024a, g.clock_sync);
    io.b_u32(0x024b, g.clock_position);
    io.b_str(0x024c, g.clock_pos_gui);
    io.b_f32(0x024e, g.clock_fixed_kern);
    io.b_flag(0x024f, g.clock_fixed_kern_use);
    io.b_flag(0x0270, g.clock_update_text);
    io.b_f32(0x0250, g.box_width);
    io.b_f32(0x0251, g.box_height);
    io.b_flag(0x0252, g.box_active);
    io.b_u32(0x0253, g.text_quality);
    io.b_u32(0x0254, g.font_style);
    io.b_f32(0x0255, g.sharpen);
    io.b_flag(0x025a, g.char_orient);
    io.b_flag(0x025b, g.fixed_kern_use);
    io.b_u32(0x026c, g.text_direction);
    io.b_flag(0x026f, g.is_ime_editor);
    io.b_u32(0x0276, g.bbox_method);
    io.b_flag(0x0277, g.wrap_on_any_char);
    io.b_flag(0x0278, g.wrap_on_height);
    io.close(0x0216);
}

void sync_clock(Io& io, GeomClock& g) {  // GEOM_CLOCK::Save 0049B590
    io.open(0x0226);
    io.b_str(0x0229, g.format);
    if (io.reading()) {
        if (in(io.peek(), {0x0228})) {
            g.font.emplace();
            io.b_str(0x0228, *g.font);
        }
        if (in(io.peek(), {0x0227})) {
            g.clock.emplace();
            io.b_str(0x0227, *g.clock);
        }
    } else {
        if (g.font) io.b_str(0x0228, *g.font);
        if (g.clock) io.b_str(0x0227, *g.clock);
    }
    io.b_f32(0x022a, g.kerning);
    io.b_u32(0x022b, g.orientation);
    io.close(0x0226);
}

void sync_plugin_geom(Io& io, GeomPlugin& g) {  // GEOM_PLUGIN::Save 0049CCA0
    io.open(0x021d);
    opt(io, g.plugin, {0x021e}, [&](PluginRecord& r) {
        io.m_str(0x021e, r.name);
        sync_plugin_params(io, r.parameters);
    });
    io.close(0x021d);
}

void sync_spline_handle(Io& io, SplineHandle& h) {  // CSplineHandle::Save 006DFE90
    io.open(0x1658);
    io.m_f32(0x1659, h.length_default);
    io.m_f32(0x1660, h.angle_default);
    io.m_f32(0x1661, h.weight);
    io.m_f32(0x1662, h.angle);
    io.mark(0x1663);
    io.f32(h.position[0]);
    io.f32(h.position[1]);
    io.close(0x1658);
}

void sync_spline_point(Io& io, SplinePoint& p) {  // CSplinePoint::Save 006E0A80
    io.open(0x1651);
    if (io.reading()) {
        if (in(io.peek(), {0x1658})) {
            sync_spline_handle(io, p.handles[0]);
            sync_spline_handle(io, p.handles[1]);
        }
    } else if ((p.state & 0x4000) == 0) {
        sync_spline_handle(io, p.handles[0]);
        sync_spline_handle(io, p.handles[1]);
    }
    io.mark(0x1656);
    io.u16(p.state);
    io.mark(0x1657);
    io.f32(p.position[0]);
    io.f32(p.position[1]);
    io.close(0x1651);
}

void sync_spline(Io& io, Spline2d& s) {  // CSpline::Save 006CA930
    io.open(0x1650);
    io.m_u32(0x1654, s.style);
    io.mark(0x1655);
    io.u16(s.state);
    io.m_f64(0x1653, s.closeness);
    io.mark(0x1652);
    for (auto& v : s.range) io.f32(v);
    list(io, s.points, 0x1651, [&](SplinePoint& p) { sync_spline_point(io, p); });
    io.close(0x1650);
}

void sync_polygon(Io& io, EPolygon& g) {  // EPolygon::Save 005AD0F0
    io.open(0x1b00);
    io.m_u32(0x1b01, g.max_splines);
    std::uint32_t count = static_cast<std::uint32_t>(g.splines.size());
    io.m_u32(0x1b02, count);
    if (io.reading()) {
        g.splines.assign(count, Spline2d{});
        for (auto& s : g.splines) {
            io.open(0x1b03);
            sync_spline(io, s);
            io.close(0x1b03);
        }
    } else {
        for (auto& s : g.splines) {
            io.open(0x1b03);
            sync_spline(io, s);
            io.close(0x1b03);
        }
    }
    io.close(0x1b00);
}

void sync_subgeom(Io& io, SubGeom& g) {  // EV_SUBGEOM::Save 004B5690
    io.open(0x0231);
    io.m_u8(0x0232, g.draw_mode);
    io.mark(0x0208);
    for (auto& n : g.normal) io.i16(n);
    std::uint32_t count = static_cast<std::uint32_t>(g.data.size());
    io.m_u32(0x0233, count);
    io.mark(0x0234);
    if (io.reading()) g.data.assign(count, 0.0f);
    for (auto& f : g.data) io.f32(f);
    io.close(0x0231);
}

void sync_indexed(Io& io, std::vector<std::pair<std::uint32_t, SubGeom>>& v, std::uint16_t token) {
    list(io, v, token, [&](std::pair<std::uint32_t, SubGeom>& e) {
        io.open(token);
        io.m_u32(0x0210, e.first);
        sync_subgeom(io, e.second);
        io.close(token);
    });
}

void sync_ev_geom(Io& io, EvGeom& g) {  // EV_GEOM::Save 004B5800
    io.open(0x0230);
    sync_indexed(io, g.outline, 0x0201);
    opt(io, g.imported, {0x0212}, [&](SubGeom& s) {
        io.open(0x0212);
        sync_subgeom(io, s);
        io.close(0x0212);
    });
    sync_indexed(io, g.standard, 0x0202);
    if (io.reading()) {
        if (in(io.peek(), {0x0a00})) {
            g.texture.emplace_back();
            sync(io, g.texture.back());
        }
    } else {
        for (auto& t : g.texture) sync(io, t);
    }
    io.m_flag(0x0273, g.fixed_x);
    io.m_flag(0x0274, g.fixed_y);
    io.m_flag(0x0275, g.fixed_z);
    if (io.reading()) {
        if (in(io.peek(), {0x0235})) {
            g.bounds.emplace();
            io.m_vec3(0x0235, g.bounds->first);
            io.m_vec3(0x0236, g.bounds->second);
        }
    } else if (g.fixed_x || g.fixed_y || g.fixed_z) {
        if (!g.bounds) io.fail("bounding box fixed but no bounds stored");
        io.m_vec3(0x0235, g.bounds->first);
        io.m_vec3(0x0236, g.bounds->second);
    }
    io.close(0x0230);
}

}  // namespace

void sync(Io& io, GeometryDoc& g) {  // GEOMETRY::Save 004AFC10
    io.open(0x0600);
    io.b_str(0x020d, g.name);
    io.m_u32(0x021c, g.detail_setting);
    io.m_f32(0x0272, g.lod_scale);
    io.m_u32(0x023b, g.lod_used);
    io.m_f32(0x023a, g.texcoord_scale);
    io.m_u32(0x0601, g.shading);
    io.m_f32(0x0602, g.shading_angle);
    io.m_u32(0x0215, g.type);
    if (io.reading()) {
        const auto t = io.peek();
        if (t && *t == 0x0216) {
            GeomText v;
            sync_text(io, v);
            g.data = std::move(v);
        } else if (t && *t == 0x021d) {
            GeomPlugin v;
            sync_plugin_geom(io, v);
            g.data = std::move(v);
        } else if (t && *t == 0x0226) {
            GeomClock v;
            sync_clock(io, v);
            g.data = std::move(v);
        } else if (t && *t == 0x1b00) {
            EPolygon v;
            sync_polygon(io, v);
            g.data = std::move(v);
        }
    } else if (auto* v = std::get_if<GeomText>(&g.data)) {
        sync_text(io, *v);
    } else if (auto* v = std::get_if<GeomPlugin>(&g.data)) {
        sync_plugin_geom(io, *v);
    } else if (auto* v = std::get_if<GeomClock>(&g.data)) {
        sync_clock(io, *v);
    } else if (auto* v = std::get_if<EPolygon>(&g.data)) {
        sync_polygon(io, *v);
    }
    if (std::holds_alternative<std::monostate>(g.data)) {  // no data object: EV_GEOM, then the group tree
        opt(io, g.geom, {0x0230}, [&](EvGeom& e) { sync_ev_geom(io, e); });
        if (io.reading()) {
            if (in(io.peek(), {0x0302})) {
                g.tree.emplace_back();
                sync(io, g.tree.back());
            }
        } else {
            for (auto& t : g.tree) sync(io, t);
        }
    }
    opt_gated(io, g.animation, {0x0c1c}, [&](const GeometryDoc::Animation&) { return animation_end(g, io.options()) != 0.0; },
              [&](GeometryDoc::Animation& a) {
                  io.open(0x0c1c);
                  opt(io, a.plugin, {0x0c1d}, [&](NamedChannels& n) { sync_named(io, n, 0x0c1d); });
                  io.close(0x0c1c);
              });
    io.close(0x0600);
}

}  // namespace videlicet::scene_save::detail
