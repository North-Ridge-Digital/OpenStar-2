// Independent reader for the A4a editor harness: parses a scene file with the A1 parser (scene_save::load_scene_file, no command handler of the editor layer is involved) and
// prints, one line per value, what the Artist editors show for every container:  <tree path> TAB <editor>.<field> TAB <value>.
// Values are in the units the widgets show (percent for alpha / blend / effect / shininess, the words of the enumerations); the word tables and the display scalings (alpha * 100,
// shininess / 1.28) are the decompiled ones of the GET handlers (docs/ARTIST_EDITORS.md lists the addresses) and are shared knowledge with the engine handlers, not an independent
// measurement. The tree path is the 1 based sibling position chain ("1/2/1"), as `TREE GET` and the Scene Tree widget use it.
// Usage: artist_scene_dump <scene.peak>        (read only)
#include "videlicet/scene_save.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <variant>

using namespace videlicet;

namespace {

std::string num(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.4f", v);
    return b;
}
std::string flag(bool v) { return v ? "1" : "0"; }
std::string flag(const doc::Flag& f) { return f ? "1" : "0"; }

const char* name_of(std::uint32_t v, std::initializer_list<std::pair<std::uint32_t, const char*>> names, const char* fallback = "?") {
    for (const auto& n : names)
        if (n.first == v) return n.second;
    return fallback;
}

void emit(const std::string& path, const std::string& field, const std::string& value) { std::printf("%s\t%s\t%s\n", path.c_str(), field.c_str(), value.c_str()); }

void rgb(const std::string& path, const std::string& prefix, const doc::Vec3& c) { emit(path, prefix, num(c.x) + " " + num(c.y) + " " + num(c.z)); }

void material(const std::string& path, const std::string& prefix, const doc::MaterialDoc& m) {
    rgb(path, prefix + ".ambient", m.ambient);
    rgb(path, prefix + ".diffuse", m.diffuse);
    rgb(path, prefix + ".specular", m.specular);
    rgb(path, prefix + ".emission", m.emission);
    rgb(path, prefix + ".color", m.color);
    emit(path, prefix + ".shininess", num(static_cast<double>(m.shininess) / 1.28));  // Material::command DATA / SHININESS GET 005B1C40
    emit(path, prefix + ".alpha", num(static_cast<double>(m.alpha) * 100.0));
    emit(path, prefix + ".enlighted", flag(m.enlighted));
}

// A5: the animation. One header line per channel, one line per key, in the units the Stage editor's widgets show (times in seconds, rotation in degrees, handles as
// BEZIER_HANDLE::convert_data_to_string prints them). The readings are the document's members, nothing is recomputed.
std::string handle_text(const doc::BezierHandle& h) {
    const double to_degrees = 180.0 / 3.14159265358979323846;
    return std::to_string(h.left_mode) + " " + num(static_cast<double>(static_cast<float>(h.left_angle * to_degrees))) + " " + num(h.left_weight * 100.0) + " " + std::to_string(h.right_mode) + " " +
           num(static_cast<double>(static_cast<float>(h.right_angle * to_degrees))) + " " + num(h.right_weight * 100.0) + " " + std::to_string(h.lock_mode);
}
const char* kind_word(doc::ChannelKind k) {
    switch (k) {
        case doc::ChannelKind::Float: return "float";
        case doc::ChannelKind::Int: return "int";
        case doc::ChannelKind::Flag: return "flag";
        case doc::ChannelKind::Pos: return "pos";
        case doc::ChannelKind::Rotate: return "rotate";
        case doc::ChannelKind::Scale: return "scale";
        case doc::ChannelKind::Color: return "color";
        case doc::ChannelKind::Event: return "event";
        case doc::ChannelKind::Action: return "action";
        default: return "other";
    }
}
void channel(const std::string& path, const std::string& base, const doc::AnimChannel& ch) {
    emit(path, base, std::string(kind_word(ch.kind)) + " keys " + std::to_string(ch.keys.size()) + " swing " + flag(ch.swing) + " loop " + flag(ch.loop) + " counter " + std::to_string(ch.loop_counter) +
                         (ch.kind == doc::ChannelKind::Pos ? " closed " + flag(ch.closed) : std::string()));
    for (std::size_t i = 0; i < ch.keys.size(); ++i) {
        const auto& k = ch.keys[i];
        std::string v = num(k.time) + " {" + k.name + "} ";
        switch (ch.kind) {
            case doc::ChannelKind::Float: v += num(k.value[0]) + " | " + handle_text(k.handle); break;
            case doc::ChannelKind::Int: case doc::ChannelKind::Flag: v += std::to_string(static_cast<int>(k.value[0])); break;
            case doc::ChannelKind::Color: v += num(k.value[0]) + " " + num(k.value[1]) + " " + num(k.value[2]) + " " + num(k.value[3]); break;
            case doc::ChannelKind::Pos:
                v += num(k.value[0]) + " " + num(k.value[1]) + " " + num(k.value[2]) + " locked " + flag(k.locked) + " speed " + flag(k.use_speed_handle) + " | " + handle_text(k.handle) + " | " + handle_text(k.speed_handle);
                break;
            case doc::ChannelKind::Rotate:
                v += num(k.rotation.x) + " " + num(k.rotation.y) + " " + num(k.rotation.z) + " spins " +  // A5b: the key holds the container's units (AN_ROTATION::Animate / Update_keyframe copy the rotation member), degrees; the earlier radians to degrees conversion was wrong
                     
                     std::to_string(k.extra_spins) + " interp " + std::to_string(k.interpolation) + " | " + handle_text(k.handle);
                break;
            case doc::ChannelKind::Scale: v += num(k.scale.x) + " " + num(k.scale.y) + " " + num(k.scale.z) + " lock " + std::to_string(k.scale.locking) + " | " + handle_text(k.handle); break;
            case doc::ChannelKind::Event: v += name_of(static_cast<std::uint32_t>(k.value[0]), {{0, "STOP"}, {1, "TAG"}, {2, "NONE"}, {3, "PAUSE"}, {4, "NEXT"}}) + std::string(" dir ") + std::to_string(k.direction) + " pause " + num(k.pause_length); break;
            case doc::ChannelKind::Action:
                v += "mode " + std::to_string(k.mode) + " dir " + std::to_string(k.direction) + " countdown " + flag(k.use_count_down) + " " + std::to_string(k.count_down_value) + " text {" + k.text + "}";
                break;
            default: break;
        }
        emit(path, base + ".key" + std::to_string(i + 1), v);
    }
}
void group(const std::string& path, const std::string& base, const std::optional<doc::AnimGroup>& g) {
    if (!g) return;
    for (std::size_t i = 0; i < g->channels.size(); ++i) channel(path, base + ".channel" + std::to_string(i + 1), g->channels[i]);
}
void named(const std::string& path, const std::string& base, const std::optional<doc::NamedChannels>& n) {
    if (!n) return;
    for (const auto& c : n->channels) channel(path, base + "." + c.name, c.channel);
}
void animation(const std::string& path, const doc::ContainerDoc& c) {
    if (c.animation) {
        emit(path, "anim.director", c.director ? *c.director : std::string());
        emit(path, "anim.offset", num(c.animation->offset));
        channel(path, "anim.active", c.animation->active);
    }
    group(path, "anim.position", c.transformation.position.animation);
    group(path, "anim.rotation", c.transformation.rotation.animation);
    group(path, "anim.scaling", c.transformation.scaling.animation);
    if (c.alpha) group(path, "anim.alpha", c.alpha->object.animation);
    if (c.key) group(path, "anim.key", c.key->object.animation);
    if (std::holds_alternative<doc::MaterialDoc>(c.material)) group(path, "anim.material", std::get<doc::MaterialDoc>(c.material).animation);
    if (c.texture) group(path, "anim.texture", c.texture->object.animation);
    if (c.expert) group(path, "anim.expert", c.expert->object.animation);
    if (c.window_mask) group(path, "anim.window_mask", c.window_mask->object.animation);
    if (c.function)
        for (std::size_t i = 0; i < c.function->plugins.size(); ++i)
            if (c.function->plugins[i].plugin) named(path, "anim.function" + std::to_string(i + 1), c.function->plugins[i].animation);
    if (c.geometry && std::holds_alternative<doc::GeometryDoc>(c.geometry->object)) {
        const auto& g = std::get<doc::GeometryDoc>(c.geometry->object);
        if (g.animation) named(path, "anim.geometry", g.animation->plugin);
    }
}

// the saved value of a plugin parameter as the dump prints it (types without a printable value: false)
bool plugin_value(const doc::PluginParameter& q, std::string& value) {
    char b[64];
    switch (q.type) {
        case 1: {
            float f;
            std::memcpy(&f, &q.scalar, 4);
            std::snprintf(b, sizeof b, "%.6g", static_cast<double>(f));
            value = b;
            return true;
        }
        case 2: case 5: case 12: case 15: value = std::to_string(static_cast<std::int32_t>(q.scalar)); return true;
        case 3: value = q.scalar ? "1" : "0"; return true;
        case 4: std::snprintf(b, sizeof b, "0x%08X", q.scalar); value = b; return true;
        case 7: case 8: case 9: case 11: case 13: case 14: case 16: value = q.text; return true;
        default: return false;
    }
}

void container(const std::string& path, const doc::ContainerDoc& c) {
    animation(path, c);
    // function plugins (A1 reader): "function.<plugin>" = active flag, "function.<plugin>.<parameter>" = saved value
    if (c.function)
        for (const auto& fp : c.function->plugins)
            if (fp.plugin) {
                emit(path, "function." + fp.plugin->name, fp.plugin->active ? flag(*fp.plugin->active) : std::string("-"));
                for (const auto& q : fp.plugin->parameters) {
                    std::string value;
                    if (plugin_value(q, value)) emit(path, "function." + fp.plugin->name + "." + q.name, value);
                }
            }
    emit(path, "container.name", c.name);
    emit(path, "container.active", std::to_string(c.active));
    emit(path, "container.locked", std::to_string(c.locked));
    if (std::getenv("ARTIST_DUMP_POSE")) {  // A5b: the objects' live members (what a playback writes: AN_POSITION::Animate ...); off by default so that the sessions that edit them through their own editors keep their field sets
        rgb(path, "xform.position", c.transformation.position.pos);
        rgb(path, "xform.rotation", c.transformation.rotation.rot);
        rgb(path, "xform.scaling", c.transformation.scaling.scale);
    }
    if (c.alpha) emit(path, "alpha.alpha", num(static_cast<double>(c.alpha->object.alpha) * 100.0));
    if (c.alpha) emit(path, "alpha.active", std::to_string(c.alpha->active));
    if (c.key) {
        const auto& k = c.key->object;
        emit(path, "key.draw_rgb", flag(k.use_rgb));
        emit(path, "key.draw_key", flag(k.use_key));
        emit(path, "key.automatic_alpha", flag(k.automatic_alpha));
        emit(path, "key.aako", flag(k.aako));
        emit(path, "key.alpha", num(static_cast<double>(k.alpha) * 100.0));
        emit(path, "key.render_mode", name_of(k.render_mode, {{0, "ADD"}, {1, "BLEND"}, {2, "REV_SUBTRACT"}, {3, "SUBTRACT"}, {4, "ONE_MINUS_SRC_ALPHA"}}));
        emit(path, "key.active", std::to_string(c.key->active));
    }
    if (c.expert) {
        const auto& e = c.expert->object;
        emit(path, "expert.backside", flag(e.backside));
        emit(path, "expert.wireframe", flag(e.wireframe));
        emit(path, "expert.outline", flag(e.outline));
        emit(path, "expert.wireframe_width", num(e.wireframe_width));
        emit(path, "expert.twosided_lighting", flag(e.twosided_lighting));
        emit(path, "expert.separate_specular", flag(e.separate_specular));
        emit(path, "expert.zbuffer_draw", flag(e.zbuffer_draw));
        emit(path, "expert.line_antialias", flag(e.line_antialias));
        emit(path, "expert.display_list", flag(e.use_display_list));
        emit(path, "expert.mirror", name_of(e.mirror, {{0, "MIRROR_NONE"}, {1, "MIRROR_X"}, {2, "MIRROR_Y"}, {3, "MIRROR_Z"}}));
        emit(path, "expert.render_mode", name_of(e.render_mode, {{0, "ADD"}, {1, "BLEND"}, {2, "REV_SUBTRACT"}, {3, "SUBTRACT"}, {4, "MULTIPLY"}, {5, "REV_MULTIPLY"}}));
        emit(path, "expert.transparency_mode", name_of(e.transparency_mode, {{0, "BLEND"}, {1, "MASK"}, {2, "FASTEST"}, {3, "HIGH_QUALITY"}}));
        emit(path, "expert.shade_model", name_of(e.shade_model, {{7424, "FLAT"}, {7425, "SMOOTH"}}));
        emit(path, "expert.active", std::to_string(c.expert->active));
    }
    if (c.window_mask) {
        const auto& w = c.window_mask->object;
        emit(path, "window_mask.x", num(w.x));
        emit(path, "window_mask.y", num(w.y));
        emit(path, "window_mask.width", num(w.width));
        emit(path, "window_mask.height", num(w.height));
        emit(path, "window_mask.inherit", std::to_string(w.inherit));
        emit(path, "window_mask.track_active", flag(w.track_container_active));
        emit(path, "window_mask.track_object", w.track_container ? *w.track_container : std::string());
        emit(path, "window_mask.active", std::to_string(c.window_mask->active));
    }
    if (std::holds_alternative<doc::MaterialDoc>(c.material)) material(path, "material", std::get<doc::MaterialDoc>(c.material));
    if (std::holds_alternative<std::string>(c.material)) emit(path, "material.pool", std::get<std::string>(c.material));
    if (c.texture) {
        const auto& t = c.texture->object;
        emit(path, "texture.active", std::to_string(c.texture->active));
        emit(path, "texture.image", std::holds_alternative<std::string>(t.image) ? std::get<std::string>(t.image) : std::string());
        emit(path, "texture.image2", t.image2 ? t.image2->name : std::string());
        emit(path, "texture.combine", t.image2 ? (t.image2->combine ? "BLEND" : "ALPHA") : "ALPHA");
        emit(path, "texture.blend", num((t.image2 ? static_cast<double>(t.image2->blend_factor) : 1.0) * 100.0));
        emit(path, "texture.mapping", name_of(t.vector_type, {{1, "LINEAR"}, {2, "VERTEX"}, {3, "SPHERE"}, {4, "CUBEMAP"}}));
        emit(path, "texture.environment", name_of(t.environment, {{7681, "REPLACE"}, {260, "ADD"}, {3042, "BLEND"}, {8448, "MODULATE"}, {8449, "DECAL"}}));
        emit(path, "texture.quality", name_of(t.quality, {{1, "PIXEL"}, {2, "LINEAR"}, {3, "MIPMAP"}, {4, "SHARPEN"}, {6, "CUBEMAP"}}));
        emit(path, "texture.wrap", name_of(t.wrap, {{10496, "CLAMP"}, {10497, "REPEAT"}}));
        emit(path, "texture.optimize", t.optimize == 1 ? "QUALITY" : "MEMORY");
        emit(path, "texture.compression", name_of(t.compression, {{0, "NONE"}, {1, "DXT1"}, {2, "DXT3"}, {3, "DXT5"}}));
        emit(path, "texture.effect_type", t.resolution_type ? "MOSAIC" : "BLUR");
        emit(path, "texture.effect_value", num(static_cast<double>(t.resolution_value) * 100.0));
        emit(path, "texture.sharpen", num(static_cast<double>(t.sharpen_value) * 100.0));
        emit(path, "texture.pos_x", num(t.map_pos_x));
        emit(path, "texture.pos_y", num(t.map_pos_y));
        emit(path, "texture.rot_x", num(t.map_rot_x));
        emit(path, "texture.rot_y", num(t.map_rot_y));
        emit(path, "texture.rot_z", num(t.map_rot_z));
        emit(path, "texture.scale_x", num(t.map_scale_x));
        emit(path, "texture.scale_y", num(t.map_scale_y));
        emit(path, "texture.center_x", num(t.map_center_x));
        emit(path, "texture.center_y", num(t.map_center_y));
    }
    // A4b: the layer fields print the numbers of the set bits (1..8, the words of LAYER GET without the trailing blank)
    const auto bits = [](std::uint32_t v, int count) {
        std::string t;
        for (int i = 0; i < count; ++i)
            if ((1u << i) & v) t += (t.empty() ? "" : " ") + std::to_string(i + 1);
        return t;
    };
    if (c.shadow_caster) {
        const auto& o = c.shadow_caster->object;
        emit(path, "shadow_caster.active", std::to_string(c.shadow_caster->active));
        emit(path, "shadow_caster.layer", bits(o.layer, 8));
        emit(path, "shadow_caster.lights", bits(o.lights, 8));
        emit(path, "shadow_caster.alpha", num(static_cast<double>(o.alpha) * 100.0));
        rgb(path, "shadow_caster.color", o.rgb);
        emit(path, "shadow_caster.auto_fading", std::to_string(o.auto_fading));
    }
    if (c.shadow_receiver) {
        const auto& o = c.shadow_receiver->object;
        emit(path, "shadow_receiver.active", std::to_string(c.shadow_receiver->active));
        emit(path, "shadow_receiver.layer", bits(o.layer, 8));
        emit(path, "shadow_receiver.clipping", std::to_string(o.clipping));
        emit(path, "shadow_receiver.culling", std::to_string(o.culling));
        emit(path, "shadow_receiver.show", std::to_string(o.show));
        emit(path, "shadow_receiver.alpha", num(static_cast<double>(o.alpha) * 100.0));
        emit(path, "shadow_receiver.draw_key", std::to_string(o.draw_key));
        emit(path, "shadow_receiver.key_alpha", num(static_cast<double>(o.key_alpha) * 100.0));
    }
    if (c.projector) {
        const auto& o = c.projector->object;
        emit(path, "projector.active", std::to_string(c.projector->active));
        emit(path, "projector.layer", bits(o.layer, 8));
        emit(path, "projector.fovy", num(o.fovy));
        emit(path, "projector.show", std::to_string(o.show));
        emit(path, "projector.tex_scale", num(o.tex_scale[0]) + " " + num(o.tex_scale[1]) + " " + num(o.tex_scale[2]) + " " + num(o.tex_scale[3]));
        emit(path, "projector.tex_bias", num(o.tex_bias[0]) + " " + num(o.tex_bias[1]) + " " + num(o.tex_bias[2]) + " " + num(o.tex_bias[3]));
    }
    if (c.projection_target) {
        const auto& o = c.projection_target->object;
        emit(path, "projection_target.active", std::to_string(c.projection_target->active));
        emit(path, "projection_target.layer", bits(o.layer, 8));
        emit(path, "projection_target.culling", std::to_string(o.culling));
        emit(path, "projection_target.alpha", num(static_cast<double>(o.alpha) * 100.0));
    }
    if (c.clipper_target) {
        emit(path, "clipper_target.active", std::to_string(c.clipper_target->active));
        emit(path, "clipper_target.planes", bits(c.clipper_target->object.layer, 6));
    }
    if (c.extrusion) {
        const auto& e = c.extrusion->object;
        emit(path, "extrusion.active", std::to_string(c.extrusion->active));
        emit(path, "extrusion.backface", flag(e.backface));
        emit(path, "extrusion.follow_path", flag(e.follow_path));
        emit(path, "extrusion.shading_angle", num(e.shading_angle));
        emit(path, "extrusion.mode", flag(e.mode));
        emit(path, "extrusion.bevel_type", "TYPE" + std::to_string(e.bevel_type + 1));
        emit(path, "extrusion.bevel_size", num(e.bevel_size));
        emit(path, "extrusion.bevel_back", flag(e.bevel_back));
        emit(path, "extrusion.bevel_closeness", num(e.bevel_closeness));
        const auto spline = [&](const char* name, const doc::Spline3d& sp) {
            emit(path, std::string("extrusion.") + name + ".interpolate", flag(sp.interpolate));
            emit(path, std::string("extrusion.") + name + ".closed", flag(sp.closed));
            emit(path, std::string("extrusion.") + name + ".closeness", num(sp.closeness));
            emit(path, std::string("extrusion.") + name + ".points", std::to_string(sp.points.size()));
            for (std::size_t i = 0; i < sp.points.size(); ++i) {
                const auto& pt = sp.points[i];
                const std::string base = std::string("extrusion.") + name + ".point" + std::to_string(i + 1);
                rgb(path, base + ".position", pt.position);
                rgb(path, base + ".control_left", pt.control_left);
                rgb(path, base + ".control_right", pt.control_right);
                // BEZIER_HANDLE::convert_data_to_string: angles in degrees, weights in percent
                const auto& h = pt.handle;
                emit(path, base + ".handle", std::to_string(h.left_mode) + " " + num(static_cast<double>(static_cast<float>(h.left_angle * (180.0 / 3.14159265358979323846)))) + " " + num(h.left_weight * 100.0) + " " +
                                                std::to_string(h.right_mode) + " " + num(static_cast<double>(static_cast<float>(h.right_angle * (180.0 / 3.14159265358979323846)))) + " " + num(h.right_weight * 100.0) + " " +
                                                std::to_string(h.lock_mode));
            }
        };
        spline("expert", e.expert_spline);
        spline("simple", e.simple_spline);
    }
    if (c.shader) {
        emit(path, "shader.active", std::to_string(c.shader->active));
        if (c.shader->object.plugin && c.shader->object.plugin->record) {
            const auto& r = *c.shader->object.plugin->record;
            emit(path, "shader.name", r.name);
            for (const auto& q : r.parameters) {
                std::string value;
                char b[64];
                switch (q.type) {
                    case 1: {
                        float f;
                        std::memcpy(&f, &q.scalar, 4);
                        std::snprintf(b, sizeof b, "%.6g", static_cast<double>(f));
                        value = b;
                        break;
                    }
                    case 2: case 5: case 12: case 15: value = std::to_string(static_cast<std::int32_t>(q.scalar)); break;
                    case 3: value = q.scalar ? "1" : "0"; break;
                    case 4: std::snprintf(b, sizeof b, "0x%08X", q.scalar); value = b; break;
                    case 7: case 8: case 9: case 11: case 13: case 14: case 16: value = q.text; break;
                    default: continue;
                }
                emit(path, "shader.param." + q.name, value);
            }
        }
    }
    if (c.cache_source) emit(path, "mask_source.layer", std::to_string(c.cache_source->object.layer));
    if (c.cache_target) emit(path, "mask_target.layer", std::to_string(c.cache_target->object.layer));
    if (c.geometry) {
        emit(path, "geometry.active", std::to_string(c.geometry->active));
        if (std::holds_alternative<std::string>(c.geometry->object)) {
            emit(path, "geometry.pool", std::get<std::string>(c.geometry->object));
        } else {
            const auto& g = std::get<doc::GeometryDoc>(c.geometry->object);
            emit(path, "geometry.name", g.name);
            emit(path, "geometry.type", std::to_string(g.type));
            emit(path, "geometry.detail", g.detail_setting == 999 ? "AUTO" : std::to_string(g.detail_setting + 1));
            emit(path, "geometry.shading", g.shading ? "SMOOTH" : "FLAT");
            emit(path, "geometry.shading_angle", num(g.shading_angle));
            emit(path, "geometry.lod_scale", num(g.lod_scale));
            if (const auto* t = std::get_if<doc::GeomText>(&g.data)) {
                emit(path, "text.text", t->text);
                emit(path, "text.font", t->font ? *t->font : std::string());
                emit(path, "text.kerning", num(t->kerning));
                emit(path, "text.line_spacing", num(t->line_spacing));
                emit(path, "text.word_spacing", num(t->word_spacing));
                emit(path, "text.orientation", name_of(t->orientation, {{1, "LEFT"}, {2, "RIGHT"}, {3, "CENTER"}, {7, "CHAR"}}));
                emit(path, "text.v_orientation", name_of(t->v_orientation, {{3, "CENTER"}, {4, "TOP"}, {5, "BOTTOM"}, {6, "FIRST_LINE"}}));
                emit(path, "text.style", name_of(t->font_style, {{0, "T"}, {1, "B1"}, {2, "B2"}, {3, "B3"}, {4, "B4"}}, "NONE"));
                emit(path, "text.quality", t->text_quality ? "HIGH" : "NORMAL");
                emit(path, "text.sharpen", num(t->sharpen));
                emit(path, "text.direction", name_of(t->text_direction, {{0, "LEFT_TO_RIGHT"}, {1, "RIGHT_TO_LEFT"}, {2, "TOP_TO_BOTTOM"}}));
                emit(path, "text.usefixed", flag(t->fixed_kern_use));
                emit(path, "text.bbox_style", t->bbox_method ? "NEW_STYLE" : "OLD_STYLE");
                emit(path, "text.tbox_width", num(t->box_width));
                emit(path, "text.tbox_height", num(t->box_height));
                emit(path, "text.tbox_state", flag(t->box_active));
                emit(path, "text.tbox_anychar", flag(t->wrap_on_any_char));
                emit(path, "text.tbox_use_height", flag(t->wrap_on_height));
                emit(path, "text.drop_shadow", flag(t->drop_shadow));
                emit(path, "text.drop_shadow_direction", num(t->drop_shadow_direction));
                emit(path, "text.drop_shadow_distance", num(t->drop_shadow_distance));
                emit(path, "text.drop_shadow_z_offset", num(t->drop_shadow_z_offset));
                emit(path, "text.soft_shadow", flag(t->use_soft_shadow));
                emit(path, "text.soft_shadow_level", std::to_string(t->soft_shadow_level));
                emit(path, "text.properties", std::to_string(t->properties.size()));
                if (std::holds_alternative<doc::MaterialDoc>(t->material)) material(path, "text.material", std::get<doc::MaterialDoc>(t->material));
            } else if (const auto* p = std::get_if<doc::GeomPlugin>(&g.data)) {
                if (p->plugin) {
                    emit(path, "plugin.name", p->plugin->name);
                    for (const auto& q : p->plugin->parameters) {
                        std::string value;
                        char b[64];
                        switch (q.type) {
                            case 1: {
                                float f;
                                std::memcpy(&f, &q.scalar, 4);
                                std::snprintf(b, sizeof b, "%.6g", static_cast<double>(f));
                                value = b;
                                break;
                            }
                            case 2: case 5: case 12: case 15: value = std::to_string(static_cast<std::int32_t>(q.scalar)); break;
                            case 3: value = q.scalar ? "1" : "0"; break;
                            case 4: std::snprintf(b, sizeof b, "0x%08X", q.scalar); value = b; break;
                            case 7: case 8: case 9: case 11: case 13: case 14: case 16: value = q.text; break;
                            default: continue;
                        }
                        emit(path, "plugin.param." + q.name, value);
                    }
                }
            }
        }
    }
}

// Scene level objects (A4b), path "-": the light / camera / clipper / Targa / sound / CGP / scene setup fields the editors show.
void scene_level(const doc::SceneDoc& sc) {
    const std::string path = "-";
    const auto tracking = [&](const std::string& field, const std::optional<doc::TrackingRef>& t) {
        emit(path, field + ".object", t ? t->location : std::string());
        emit(path, field + ".active", t ? flag(t->active) : "0");
    };
    for (std::size_t i = 0; i < sc.lights.size(); ++i) {
        const auto& l = sc.lights[i];
        const std::string b = "light" + std::to_string(i + 1);
        emit(path, b + ".active", std::to_string(l.active));
        emit(path, b + ".type", name_of(l.type, {{1, "LOCAL"}, {2, "SPOT"}, {3, "INFINITE"}}, ""));
        rgb(path, b + ".position", l.position.pos);
        rgb(path, b + ".rotation", l.rotation.rot);
        material(path, b + ".color", l.color);
        emit(path, b + ".cutoff", num(l.cutoff));
        emit(path, b + ".exponent", num(l.exponent));
        emit(path, b + ".name", l.name);
        emit(path, b + ".attenuation", num(l.const_attenuation) + " " + num(l.linear_attenuation) + " " + num(l.quad_attenuation));
        tracking(b + ".position_track", l.pos_tracking);
        tracking(b + ".rotation_track", l.rot_tracking);
    }
    for (std::size_t i = 0; i < sc.cameras.size(); ++i) {
        const auto& c = sc.cameras[i];
        const std::string b = "camera" + std::to_string(i + 1);
        rgb(path, b + ".position", c.pos.pos);
        emit(path, b + ".pan", num(c.pan));
        emit(path, b + ".tilt", num(c.tilt));
        emit(path, b + ".twist", num(c.twist));
        emit(path, b + ".fovy", num(c.fovy));
        emit(path, b + ".focal", num(c.focal_plane_near) + " " + num(c.focal_range_near) + " " + num(c.focal_value_near) + " " + num(c.focal_plane_far) + " " + num(c.focal_range_far) + " " + num(c.focal_value_far));
        emit(path, b + ".focus", num(c.focus_distance_offset) + " " + num(c.focal_plane_internal) + " " + num(c.focal_f_stop) + " " + num(c.focal_plane) + " " + num(c.focal_blank) + " " + num(c.focal_falloff_near) + " " +
                                     num(c.focal_falloff_far) + " " + num(c.focal_magnitude));
        emit(path, b + ".center_shift", num(c.cx_percent) + " " + num(c.cy_percent));
        rgb(path, b + ".direction", c.direction.pos);
        tracking(b + ".position_track", c.pos_tracking);
        emit(path, b + ".rotation_track.object", c.rot_tracking ? c.rot_tracking->location : std::string());
        emit(path, b + ".rotation_track.active", c.rot_tracking ? flag(c.rot_tracking->active) : "0");
        emit(path, b + ".rotation_track.focus", c.rot_tracking ? flag(c.rot_tracking->track_focus_active) : "0");
        emit(path, b + ".view", c.projection ? "ORTHOGONAL" : "PERSPECTIVE");
        emit(path, b + ".ortho", num(c.ortho[0]) + " " + num(c.ortho[1]) + " " + num(c.ortho[2]) + " " + num(c.ortho[3]));
        emit(path, b + ".external", flag(c.use_external));
        emit(path, b + ".locked", flag(c.locked));
        emit(path, b + ".remote_plane", flag(c.tracking_remote_focus_active));
        emit(path, b + ".link_fov_blur", flag(c.link_fov_to_focus_blur));
        emit(path, b + ".link_front_lens", flag(c.use_front_lens_offset));
    }
    for (std::size_t i = 0; i < sc.clippers.size(); ++i) {
        const auto& c = sc.clippers[i];
        const std::string b = "clipper" + std::to_string(i + 1);
        emit(path, b + ".active", flag(c.active));
        emit(path, b + ".show", flag(c.show));
        emit(path, b + ".reverse", flag(c.reverse_plane));
        rgb(path, b + ".position", c.position.pos);
        rgb(path, b + ".rotation", c.rotation.rot);
        emit(path, b + ".track_object", c.container ? *c.container : std::string());
        emit(path, b + ".track_active", flag(c.track_container_active));
    }
    if (sc.targa) {
        emit(path, "targa.internal_keyer", std::to_string(sc.targa->internal_keyer));
        emit(path, "targa.foreground_priority", std::to_string(sc.targa->foreground_priority));
        emit(path, "targa.foreground_target", std::to_string(sc.targa->foreground_target));
        emit(path, "targa.background_target", std::to_string(sc.targa->background_target));
        for (std::size_t i = 0; i < sc.targa->channels.size(); ++i) {
            const auto& c = sc.targa->channels[i];
            const std::string b = "targa" + std::to_string(i + 1);
            emit(path, b + ".target", name_of(c.target, {{0, "INACTIVE"}, {1, "TARGA3200"}, {2, "LIVE_VIDEO"}}, ""));
            emit(path, b + ".position", num(c.pos_x * 100.0) + " " + num(c.pos_y * 100.0));
            emit(path, b + ".size", num(c.size_x * 100.0) + " " + num(c.size_y * 100.0));
            emit(path, b + ".crop", num(c.crop_left * 100.0) + " " + num(c.crop_right * 100.0) + " " + num(c.crop_top * 100.0) + " " + num(c.crop_bottom * 100.0));
            emit(path, b + ".audio_volume", num(c.audio_volume * 100.0));
            emit(path, b + ".alpha", num(c.alpha * 100.0));
            emit(path, b + ".priority", std::to_string(c.priority));
            emit(path, b + ".format", c.format == 0 ? "RGB" : "RGBA");
            emit(path, b + ".clip", c.clip_name_relative);
            emit(path, b + ".clip_in_out", num(c.clip_in) + " " + num(c.clip_out));
            emit(path, b + ".autorun", flag(c.clip_autorun));
            emit(path, b + ".mask", c.alpha_mask_image ? *c.alpha_mask_image : std::string());
        }
    }
    for (std::size_t i = 0; i < sc.sound.channels.size(); ++i) {
        const auto& c = sc.sound.channels[i];
        const std::string b = "sound" + std::to_string(i + 1);
        emit(path, b + ".active", flag(c.active));
        emit(path, b + ".volume", num(c.volume * 100.0));
        emit(path, b + ".balance", num(c.balance * 100.0));
        emit(path, b + ".clip", c.clip_name);
        emit(path, b + ".clip_in_out", num(c.clip_in) + " " + num(c.clip_out));
        emit(path, b + ".autorun", flag(c.clip_autorun));
        emit(path, b + ".doppler", flag(c.doppler_active) + " " + num(c.doppler_effect));
        emit(path, b + ".d3", std::string(c.d3 ? flag(c.d3->active) : "0") + " " + num(c.d3_gain) + " " + num(c.d3_attenuation));
        emit(path, b + ".d3_object", c.d3 ? c.d3->container : std::string());
    }
    if (sc.cgp)
        for (std::size_t i = 0; i < sc.cgp->channels.size(); ++i) {
            const auto& c = sc.cgp->channels[i];
            const std::string b = "cgp" + std::to_string(i + 1);
            emit(path, b + ".clip", c.clip_name);
            emit(path, b + ".clip_in_out", num(c.clip_in) + " " + num(c.clip_out));
            emit(path, b + ".autorun", flag(c.clip_autorun));
        }
    {  // the Stage editor: duration, directors with their event keys and actions
        emit(path, "stage.duration", num(sc.stage.duration));
        emit(path, "stage.duration_active", flag(sc.stage.duration_active));
        for (std::size_t i = 0; i < sc.stage.directors.size(); ++i) {
            const auto& d = sc.stage.directors[i];
            const std::string b = "stage.director" + std::to_string(i + 1);
            emit(path, b, d.name + " offset " + num(d.offset) + " scale " + num(d.scale) + " open " + flag(d.open) + " auto_start " + flag(d.auto_start));
            channel(path, b + ".events", d.events);
            for (std::size_t a = 0; a < d.actions.size(); ++a) channel(path, b + ".action" + std::to_string(a + 1) + "." + d.actions[a].name, d.actions[a].events);
        }
    }
    emit(path, "scene.default_camera", std::to_string(sc.default_camera + 1));
    emit(path, "scene.background_alpha", name_of(sc.alpha_clear_value, {{0, "VIRTUAL"}, {1, "FULLSCREEN"}, {2, "OVERLAY"}, {3, "BACKGROUND_IMAGE"}, {4, "AUTO_KEY"}}, ""));
    material(path, "scene.background_color", sc.background_color);
    emit(path, "scene.background_image_active", flag(sc.background_image_active));
    emit(path, "scene.background_image", std::holds_alternative<std::string>(sc.background_image.image) ? std::get<std::string>(sc.background_image.image) : std::string());
    emit(path, "scene.background_image_optimize", sc.background_image.optimize == 1 ? "QUALITY" : "MEMORY");
    emit(path, "scene.frame_rate", std::to_string(sc.frame_rate));
    emit(path, "scene.culling", flag(sc.culling));
    emit(path, "scene.zsort", std::to_string(sc.zsort));
    emit(path, "scene.depth_buffer", flag(sc.depth_buffer_state));
    emit(path, "scene.layout", std::to_string(sc.layout_type) + " " + std::to_string(sc.layout_number + 1));
    for (std::size_t i = 0; i < sc.video_formats.size(); ++i) emit(path, "scene.video" + std::to_string(i + 1) + "_format", sc.video_formats[i].format == 6407 ? "RGB" : "RGBA");
    emit(path, "scene.enable_shadows", std::to_string(sc.enable_shadows));
    emit(path, "scene.mask_invert", std::to_string(sc.mask_invert));
    emit(path, "scene.use_auto_key", flag(sc.use_auto_key));
    rgb(path, "scene.auto_key_pos", sc.auto_key_pos.pos);
    emit(path, "scene.rampler", flag(sc.rampler_area_active) + " " + num(sc.rampler_area_left) + " " + num(sc.rampler_area_right) + " " + num(sc.rampler_area_top) + " " + num(sc.rampler_area_bottom) + " " +
                                    num(sc.rampler_time_begin) + " " + num(sc.rampler_time_end));
    emit(path, "scene.half_height", std::to_string(sc.draw_output_half_height));
    emit(path, "scene.fsaa", std::to_string(sc.draw_antialiasing_mode));
    emit(path, "scene.defocus", std::to_string(sc.draw_defocus_mode));
    emit(path, "scene.flicker", std::to_string(sc.flicker_filter));
    emit(path, "scene.ringing", std::to_string(sc.ringing_filter));
    emit(path, "scene.camera_near_far", num(sc.camera_near) + " " + num(sc.camera_far));
    emit(path, "scene.camera_aspect", name_of(sc.camera_aspect, {{0, "ASPECT_CONFIG"}, {1, "ASPECT_4X3"}, {2, "ASPECT_16X9_HORIZONTAL"}, {3, "ASPECT_16X9_VERTICAL"}, {4, "ASPECT_USER"}}, ""));
    emit(path, "scene.user_aspect", num(sc.user_aspect));
    emit(path, "scene.animation_style", sc.animation_style_new ? "NEW" : "OLD");
    emit(path, "scene.s2v_index", std::to_string(sc.s2v_index));
    for (std::size_t i = 0; i < sc.s2v.size(); ++i)
        emit(path, "scene.s2v" + std::to_string(i), sc.s2v[i].name + " " + num(sc.s2v[i].x) + " " + num(sc.s2v[i].y) + " " + num(sc.s2v[i].z) + " " + num(sc.s2v[i].rot));
    if (sc.function)
        for (std::size_t i = 0; i < sc.function->plugins.size(); ++i)
            if (sc.function->plugins[i].plugin) {
                const auto& p = *sc.function->plugins[i].plugin;
                emit(path, "scene.function" + std::to_string(i + 1), p.name + " " + (p.active ? flag(*p.active) : std::string("-")));
            }
}

void walk(const std::vector<doc::ContainerNode>& list, const std::string& prefix) {
    for (std::size_t i = 0; i < list.size(); ++i) {
        const std::string path = prefix + (prefix.empty() ? "" : "/") + std::to_string(i + 1);
        container(path, list[i].container);
        walk(list[i].children, path);
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: artist_scene_dump <scene.peak>\n";
        return 2;
    }
    std::ifstream in(argv[1], std::ios::binary);
    if (!in) {
        std::cerr << "cannot read " << argv[1] << "\n";
        return 2;
    }
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    const auto loaded = scene_save::load_scene_file(bytes);
    walk(loaded.scene.tree.roots, "");
    scene_level(loaded.scene);
    return 0;
}
