// Small scene objects: transformation, material, key/alpha/expert/window-mask, extrusion, shader, function plugins.
#include "codec.hpp"

namespace videlicet::scene_save::detail {

void sync(Io& io, PosXyz& p) {  // POSXYZ::Save 00617E40
    io.open(0x0401);
    io.vec3(p.pos);
    sync_anim(io, p.animation, GroupKind::Position, 0x0c11);
    io.close(0x0401);
}

void sync(Io& io, RotationDoc& r) {  // ROTATION::Save 0063D860
    io.open(0x0402);
    io.vec3(r.rot);
    sync_anim(io, r.animation, GroupKind::Rotation, 0x0c33);
    io.close(0x0402);
}

void sync(Io& io, ScalingDoc& s) {  // SCALING::Save 0063EE70
    io.open(0x0403);
    io.vec3(s.scale);
    io.b_u32(0x0405, s.locking);
    sync_anim(io, s.animation, GroupKind::Scaling, 0x0c2c);
    io.close(0x0403);
}

void sync(Io& io, TransformationDoc& t) {  // TRANSFORMATION::Save 006746B0
    io.open(0x0400);
    sync(io, t.position);
    sync(io, t.rotation);
    sync(io, t.scaling);
    io.b_vec3(0x0404, t.center);  // CENTER::Save 00540720
    io.m_u32(0x0408, t.auto_rotation);
    io.m_u32(0x0409, t.billboard_axis);
    io.close(0x0400);
}

void sync(Io& io, MaterialDoc& m) {  // Material::Save 005B1970
    io.open(0x0500);
    io.m_vec3(0x0501, m.ambient);
    io.m_vec3(0x0502, m.diffuse);
    io.m_vec3(0x0504, m.emission);
    io.m_vec3(0x0503, m.specular);
    io.m_f32(0x0505, m.shininess);
    io.m_vec3(0x0506, m.color);
    io.m_f32(0x0507, m.alpha);
    io.m_flag(0x0508, m.enlighted);
    sync_anim(io, m.animation, GroupKind::Material, 0x0c41);
    io.close(0x0500);
}

void sync_material_slot(Io& io, MaterialSlot& slot) {  // 0308 pool reference (Material::is_db) or the inline Material
    if (io.reading()) {
        const auto t = io.peek();
        if (t && *t == 0x0308) {
            std::string location;
            io.b_str(0x0308, location);
            slot = std::move(location);
        } else if (t && *t == 0x0500) {
            MaterialDoc m;
            sync(io, m);
            slot = std::move(m);
        }
    } else if (auto* location = std::get_if<std::string>(&slot)) {
        io.b_str(0x0308, *location);
    } else if (auto* m = std::get_if<MaterialDoc>(&slot)) {
        sync(io, *m);
    }
}

void sync(Io& io, KeyDoc& k) {  // KEY::Save 005AF5A0
    io.open(0x0901);
    io.m_flag(0x0904, k.use_rgb);
    io.m_flag(0x0905, k.use_key);
    io.m_flag(0x0906, k.automatic_alpha);
    io.m_f32(0x0907, k.alpha);
    io.m_flag(0x0908, k.aako);
    io.m_u32(0x090a, k.render_mode);
    sync_anim(io, k.animation, GroupKind::Key, 0x0c4c);
    io.close(0x0901);
}

void sync(Io& io, AlphaDoc& a) {  // ALPHA::Save 005368D0: the value follows the begin token directly
    io.open(0x0900);
    io.f32(a.alpha);
    sync_anim(io, a.animation, GroupKind::Alpha, 0x0c48);
    io.close(0x0900);
}

void sync(Io& io, ExpertDoc& e) {  // EXPERT::Save 005C11F0
    io.open(0x1000);
    io.m_flag(0x1001, e.wireframe);
    io.m_f32(0x1008, e.wireframe_width);
    io.m_flag(0x100b, e.outline);
    io.m_flag(0x1002, e.backside);
    io.m_flag(0x1007, e.twosided_lighting);
    io.m_u32(0x100a, e.mirror);
    io.m_flag(0x100c, e.zbuffer_draw);
    io.m_flag(0x100f, e.line_antialias);
    io.m_u32(0x1010, e.render_mode);
    io.m_flag(0x1011, e.separate_specular);
    io.m_u32(0x1012, e.transparency_mode);
    io.m_u32(0x1013, e.shade_model);
    io.m_flag(0x1014, e.use_display_list);
    sync_anim(io, e.animation, GroupKind::Expert, 0x1003);
    io.close(0x1000);
}

void sync(Io& io, WindowMaskDoc& w) {  // WindowMask::Save 006946E0
    io.open(0x2600);
    io.mark(0x2601);
    io.f32(w.x);
    io.f32(w.y);
    io.mark(0x2602);
    io.f32(w.width);
    io.f32(w.height);
    io.m_u32(0x2603, w.inherit);
    if (io.reading()) {
        if (in(io.peek(), {0x2604})) {
            w.track_container.emplace();
            io.b_str(0x2604, *w.track_container);
        }
    } else if (w.track_container) {
        io.b_str(0x2604, *w.track_container);
    }
    io.b_flag(0x2605, w.track_container_active);
    sync_anim(io, w.animation, GroupKind::WindowMask, 0x2620);
    io.close(0x2600);
}

void sync_cache(Io& io, CacheLayerDoc& c, std::uint16_t token) {  // CACHE_SOURCE 0053F660, CACHE_TARGET 0053FC80, ClipperTarget 005426B0
    io.open(token);
    io.u32(c.layer);
    io.close(token);
}

void sync(Io& io, ShadowCasterDoc& s) {  // CShadowCaster::Save 0065D4D0
    io.open(0x0909);
    io.m_u32(0x1c00, s.layer);
    io.m_u32(0x1c01, s.lights);
    io.m_f32(0x1c02, s.alpha);
    io.m_vec3(0x1c03, s.rgb);
    io.m_u32(0x1c04, s.auto_fading);
    io.close(0x0909);
}

void sync(Io& io, ShadowReceiverDoc& s) {  // CShadowReceiver::Save 0065E2B0
    io.open(0x0910);
    io.m_u32(0x1d00, s.layer);
    io.m_u32(0x1d02, s.clipping);
    io.m_u32(0x1d06, s.culling);
    io.m_f32(0x1d03, s.alpha);
    io.m_u32(0x1d05, s.show);
    io.m_u32(0x1d07, s.draw_key);
    io.m_f32(0x1d08, s.key_alpha);
    io.close(0x0910);
}

void sync(Io& io, ProjectorDoc& p) {  // CVProjector::Save 0061CBF0
    io.open(0x0911);
    io.m_u32(0x1e00, p.layer);
    io.m_f32(0x1e02, p.fovy);
    io.m_u32(0x1e04, p.show);
    io.open(0x1e05);
    for (auto& v : p.tex_scale) io.f32(v);
    io.close(0x1e05);
    io.open(0x1e06);
    for (auto& v : p.tex_bias) io.f32(v);
    io.close(0x1e06);
    io.close(0x0911);
}

void sync(Io& io, ProjectionTargetDoc& p) {  // CVProjectionTarget::Save 0061C240
    io.open(0x0912);
    io.m_u32(0x1e20, p.layer);
    io.m_u32(0x1e26, p.culling);
    io.m_f32(0x1e23, p.alpha);
    io.close(0x0912);
}

void sync(Io& io, Spline3d& s) {  // C3dSpline::Save 0052DFF0
    io.open(0x1600);
    io.m_flag(0x1607, s.interpolate);
    io.m_flag(0x1601, s.closed);
    io.m_f32(0x1602, s.closeness);
    list(io, s.points, 0x1603, [&](BezierPoint3& p) {
        io.b_vec3(0x1603, p.position);
        io.b_vec3(0x1604, p.control_left);
        io.b_vec3(0x1605, p.control_right);
        io.open(0x1606);
        sync(io, p.handle);
        io.close(0x1606);
    });
    io.close(0x1600);
}

void sync(Io& io, ExtrusionDoc& e) {  // EXTRUSION::Save 00507220
    io.open(0x1400);
    io.b_flag(0x1401, e.backface);
    io.b_flag(0x1402, e.follow_path);
    io.b_f32(0x1403, e.shading_angle);
    io.b_f32(0x140a, e.bevel_closeness);
    io.open(0x1404);
    sync(io, e.expert_spline);
    io.close(0x1404);
    io.open(0x1405);
    sync(io, e.simple_spline);
    io.close(0x1405);
    io.b_flag(0x1406, e.mode);
    io.b_u32(0x1407, e.bevel_type);
    io.b_f32(0x1408, e.bevel_size);
    io.b_flag(0x1409, e.bevel_back);
    io.close(0x1400);
}

void sync(Io& io, GeoRefDoc&) {  // GeoRef::Save 004C6510 with no current georeference subtype
    io.open(0x2300);
    if (io.reading() && !io.peek_end(0x2300)) io.fail("GeoRef subtype payloads are not modelled (no corpus occurrence)");
    io.close(0x2300);
}

// ---- plugin parameters ------------------------------------------------------------------------------

void sync_plugin_params(Io& io, std::vector<PluginParameter>& params) {  // Plugin::Save_Parameter 00605CF0
    io.open(0x021f);
    list(io, params, 0x0220, [&](PluginParameter& p) {
        io.mark(0x0220);
        io.str(p.name);
        io.m_u32(0x0221, p.type);
        switch (p.type) {
            case 1: io.m_u32(0x0222, p.scalar); break;
            case 2: case 5: case 12: case 15: io.m_u32(0x0223, p.scalar); break;
            case 3: {
                io.mark(0x0224);
                std::uint8_t b = static_cast<std::uint8_t>(p.scalar);
                io.u8(b);
                p.scalar = b;
                break;
            }
            case 4: io.m_u32(0x0225, p.scalar); break;
            case 7: io.m_str(0x023f, p.text); break;
            case 8: io.m_str(0x023e, p.text); break;
            case 9: io.m_str(0x0240, p.text); break;
            case 11: io.m_str(0x0257, p.text); break;
            case 13: io.m_str(0x0258, p.text); break;
            case 14: io.m_str(0x0259, p.text); break;
            case 16: io.m_str(0x025c, p.text); break;
            case 17:
                io.mark(0x0271);
                io.rest(p.blob);
                break;
            case 25:
                io.open(0x0279);
                io.u32(p.resource_count);
                list(io, p.resources, 0x0f10, [&](std::string& s) { io.b_str(0x0f10, s); });
                io.close(0x0279);
                break;
            default: break;
        }
    });
    io.close(0x021f);
}

namespace {

void sync_plugin_record(Io& io, PluginRecord& r, bool with_active) {
    io.m_str(0x021e, r.name);
    if (with_active) {
        Flag a = r.active.value_or(Flag{});
        io.m_flag(0x1502, a);
        r.active = a;
    }
    sync_plugin_params(io, r.parameters);
}

}  // namespace

void sync(Io& io, FunctionList& f) {  // FUNCTION::Save 005C4B80 and FUNC_PLUGIN::Save 005C35D0
    io.open(0x1500);
    list(io, f.plugins, 0x1501, [&](FunctionPlugin& p) {
        io.open(0x1501);
        io.open(0x021d);
        opt(io, p.plugin, {0x021e}, [&](PluginRecord& r) {
            sync_plugin_record(io, r, true);
        });
        if (p.plugin) {  // the animation is saved only while the plugin object exists
            opt(io, p.animation, {0x1503}, [&](NamedChannels& n) { sync_named(io, n, 0x1503); });
        }
        io.close(0x021d);
        io.close(0x1501);
    });
    io.close(0x1500);
}

void sync(Io& io, ShaderDoc& s) {  // SHADER::Save 00477B10, SHADER_PLUGIN::Save 00478980
    io.open(0x2b00);
    opt(io, s.plugin, {0x2b02}, [&](ShaderDoc::Plugin& p) {
        io.open(0x2b02);
        opt(io, p.record, {0x021e}, [&](PluginRecord& r) { sync_plugin_record(io, r, false); });
        if (p.record) opt(io, p.animation, {0x2b03}, [&](NamedChannels& n) { sync_named(io, n, 0x2b03); });
        io.close(0x2b02);
    });
    io.close(0x2b00);
}

}  // namespace videlicet::scene_save::detail
