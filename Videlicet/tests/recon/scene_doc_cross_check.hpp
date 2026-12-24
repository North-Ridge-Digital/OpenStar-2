#pragma once
// Field-by-field comparison of doc::SceneDoc (event-stream reader) with scene::Scene (tag-tree render loader) for every value
// both models hold. The two readers share no code, so agreement validates the *meaning* the document model gives each token
// (byte-identical round trip only validates token order). Disagreements are reported per field with the first example; which side
// is wrong has to be decided from the decompile.
#include "videlicet/scene.hpp"
#include "videlicet/scene_doc.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <map>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

namespace cross {

struct Stat {
    std::size_t compared = 0, mismatched = 0;
    std::string example;
};

class Checker {
public:
    std::map<std::string, Stat> stats;
    std::string where, prefix;

    void u(const std::string& field, std::uint64_t doc_value, std::uint64_t loader_value) {
        auto& s = stats[field];
        ++s.compared;
        if (doc_value != loader_value) note(s, std::to_string(doc_value), std::to_string(loader_value));
    }
    void f(const std::string& field, float doc_value, float loader_value) {
        auto& s = stats[field];
        ++s.compared;
        if (std::bit_cast<std::uint32_t>(doc_value) != std::bit_cast<std::uint32_t>(loader_value) && !(doc_value == loader_value))
            note(s, std::to_string(doc_value), std::to_string(loader_value));
    }
    void str(const std::string& field, const std::string& doc_value, const std::string& loader_value) {
        auto& s = stats[field];
        ++s.compared;
        if (doc_value != loader_value) note(s, "'" + doc_value + "'", "'" + loader_value + "'");
    }
    void v3(const std::string& field, const videlicet::doc::Vec3& d, const videlicet::scene::Vec3& l) {
        f(field + ".x", d.x, l.x);
        f(field + ".y", d.y, l.y);
        f(field + ".z", d.z, l.z);
    }
    void present(const std::string& field, bool doc_has, bool loader_has) { u(field + " present", doc_has, loader_has); }

private:
    void note(Stat& s, const std::string& d, const std::string& l) {
        ++s.mismatched;
        if (s.example.empty()) s.example = prefix + " | " + where + ": doc " + d + " vs loader " + l;
    }
};

inline float clamp_alpha(float a) { return a < 0 || a > 1 ? 1.0f : a; }

inline void containers(Checker& c, const videlicet::doc::SceneDoc& d, const videlicet::scene::Scene& m) {
    using namespace videlicet;
    struct Flat {
        const doc::ContainerDoc* c;
        int parent;
        std::size_t children;
    };
    std::vector<Flat> flat;
    const auto walk = [&](auto&& self, const std::vector<doc::ContainerNode>& nodes, int parent) -> void {
        for (const auto& n : nodes) {
            const int index = static_cast<int>(flat.size());
            flat.push_back({&n.container, parent, n.children.size()});
            self(self, n.children, index);
        }
    };
    walk(walk, d.tree.roots, -1);
    c.u("tree.container count", flat.size(), m.containers.size());
    if (flat.size() != m.containers.size()) return;
    for (std::size_t i = 0; i < flat.size(); ++i) {
        const auto& k = *flat[i].c;
        const auto& l = m.containers[i];
        c.where = "container " + std::to_string(i) + " '" + k.name + "'";
        c.str("container.name (0304)", k.name, l.name);
        c.u("container.parent (0303 nesting)", static_cast<std::uint64_t>(flat[i].parent + 1), l.parent ? *l.parent + 1 : 0);
        c.u("container.children count", flat[i].children, l.children.size());
        c.u("container.active (0310) -> visible", k.active != 0, l.visible);
        c.present("container.director (0312)", k.director.has_value(), l.director_name.has_value());
        if (k.director && l.director_name) c.str("container.director name", *k.director, *l.director_name);
        c.u("container.rotation order (034E) -> reverse", k.rotation_order != 0, l.reverse_rotation_order);
        c.u("container.priority (031F) active", k.priority_active.value_or(0) != 0, l.priority_active);
        c.present("transform.position (0401)", true, l.transform.position.has_value());
        if (l.transform.position) c.v3("transform.position", k.transformation.position.pos, *l.transform.position);
        if (l.transform.rotation) c.v3("transform.rotation", k.transformation.rotation.rot, *l.transform.rotation);
        if (l.transform.scaling) c.v3("transform.scaling", k.transformation.scaling.scale, *l.transform.scaling);
        if (l.transform.center) c.v3("transform.center", k.transformation.center, *l.transform.center);
        if (l.transform.geometry_slot) c.u("transform.0408 -> geometry_slot", k.transformation.auto_rotation, *l.transform.geometry_slot);
        if (l.transform.material_slot) c.u("transform.0409 -> material_slot", k.transformation.billboard_axis, *l.transform.material_slot);
        // alpha
        c.present("alpha record (0900)", k.alpha.has_value(), l.transform.alpha.has_value());
        if (k.alpha) {
            c.u("alpha.active (030C)", k.alpha->active != 0, l.alpha_active);
            if (l.transform.alpha) c.f("alpha.value", k.alpha->object.alpha, *l.transform.alpha);
        }
        // geometry
        c.u("geometry.active (0306)", k.geometry ? k.geometry->active != 0 : 0, l.geometry_active);
        const doc::GeometryDoc* g = k.geometry ? std::get_if<doc::GeometryDoc>(&k.geometry->object) : nullptr;
        if (g) {
            c.u("geometry.type (0215)", g->type, l.geometry_kind.value_or(~0u));
            c.u("geometry.detail setting (021C)", g->detail_setting, l.geometry_detail_setting);
            c.f("geometry.lod scale (0272)", g->lod_scale, l.geometry_lod_scale);
        }
        const auto* t = g ? std::get_if<doc::GeomText>(&g->data) : nullptr;
        c.present("text state (0216)", t != nullptr, l.text_state.has_value());
        if (t && l.text_state) {
            const auto& s = *l.text_state;
            c.str("text.text (0217)", t->text, s.text);
            c.str("text.font (0218)", t->font.value_or(""), s.font_reference);
            c.f("text.kerning (0219)", t->kerning, s.kerning);
            c.f("text.line spacing (021A)", t->line_spacing, s.line_spacing);
            c.f("text.word spacing (024D)", t->word_spacing, s.word_spacing);
            c.u("text.orientation (021B)", t->orientation, s.orientation.value_or(~0u));
            c.u("text.v orientation (0237)", t->v_orientation, s.vertical_orientation);
            c.u("text.drop shadow (022C)", t->drop_shadow != 0, s.drop_shadow);
            c.f("text.shadow direction (022D)", t->drop_shadow_direction, s.shadow_direction);
            c.f("text.shadow distance (022E)", t->drop_shadow_distance, s.shadow_distance);
            c.f("text.shadow z (022F)", t->drop_shadow_z_offset, s.shadow_z);
            c.u("text.soft shadow (0238)", t->use_soft_shadow != 0, s.use_soft_shadow);
            c.u("text.soft shadow level (0239)", t->soft_shadow_level, s.soft_shadow_level);
            c.f("text.box width (0250)", t->box_width, s.box_width);
            c.f("text.box height (0251)", t->box_height, s.box_height);
            c.u("text.box active (0252)", t->box_active != 0, s.box_active);
            c.u("text.quality (0253)", t->text_quality, static_cast<std::uint32_t>(s.text_quality));
            c.u("text.font style (0254)", t->font_style, static_cast<std::uint32_t>(s.font_style));
            c.f("text.sharpen (0255)", t->sharpen, s.sharpen);
            c.u("text.fixed kerning use (025B)", t->fixed_kern_use != 0, s.fixed_kerning);
            c.u("text.wrap any char (0277)", t->wrap_on_any_char != 0, s.wrap_any_character);
            c.u("text.wrap height (0278)", t->wrap_on_height != 0, s.wrap_height);
            c.u("text.bbox method (0276)", t->bbox_method, static_cast<std::uint32_t>(s.bounds_method.value_or(-1)));
            c.u("text.glyph property count (0241)", t->properties.size(), s.character_properties.size());
        }
        // material
        if (const auto* m1 = std::get_if<doc::MaterialDoc>(&k.material)) {
            c.u("material.enabled (0500)", 1, l.material_enabled);
            if (l.color) {
                c.f("material.color r (0506)", m1->color.x, (*l.color)[0]);
                c.f("material.color g", m1->color.y, (*l.color)[1]);
                c.f("material.color b", m1->color.z, (*l.color)[2]);
                c.f("material.alpha (0507)", clamp_alpha(m1->alpha), (*l.color)[3]);
            }
            if (l.material_state) {
                c.f("material.ambient (0501)", m1->ambient.x, l.material_state->ambient[0]);
                c.f("material.diffuse (0502)", m1->diffuse.y, l.material_state->diffuse[1]);
                c.f("material.specular (0503)", m1->specular.z, l.material_state->specular[2]);
                c.f("material.emission (0504)", m1->emission.x, l.material_state->emission[0]);
                c.f("material.shininess (0505)", m1->shininess, l.material_state->shininess);
            }
            c.u("material.lit (0508)", m1->enlighted != 0, l.material_lit);
        } else if (const auto* ref = std::get_if<std::string>(&k.material)) {
            c.str("material.reference (0308)", *ref, l.material_reference.value_or("<none>"));
        }
        // texture
        c.present("texture (0A00)", k.texture.has_value(), l.texture_state.has_value());
        if (k.texture && l.texture_state) {
            const auto& tx = k.texture->object;
            const auto& s = *l.texture_state;
            c.u("texture.active (0307)", k.texture->active != 0, l.texture_active);
            c.u("texture.vector type (0A01)", tx.vector_type, s.type);
            c.u("texture.environment (0A02)", tx.environment, s.environment);
            c.u("texture.wrap (0A03)", tx.wrap, s.wrap);
            c.f("texture.map x (0A03)", tx.map_pos_x, s.x);
            c.f("texture.map y (0A03)", tx.map_pos_y, s.y);
            c.f("texture.rotation z (0A0A)", tx.map_rot_z2, s.rotation);
            c.f("texture.rotation x (0A07)", tx.map_rot_x, s.rotation_x);
            c.f("texture.rotation y (0A08)", tx.map_rot_y, s.rotation_y);
            c.f("texture.scale x (0A03)", tx.map_scale_x, s.scale_x);
            c.f("texture.scale y (0A03)", tx.map_scale_y, s.scale_y);
            c.f("texture.center x (0A03)", tx.map_center_x, s.center_x);
            c.f("texture.center y (0A03)", tx.map_center_y, s.center_y);
            c.u("texture.quality (0A06)", tx.quality, s.quality);
            c.u("texture.compression (0A15)", tx.compression, static_cast<std::uint32_t>(s.compression));
            c.u("texture.optimize (0A14)", tx.optimize, static_cast<std::uint32_t>(s.optimize));
            c.u("texture.color quality (0A13)", tx.color_quality, static_cast<std::uint32_t>(s.color_quality));
            c.f("texture.resolution value (0A10)", tx.resolution_value, s.resolution);
            c.u("texture.resolution type (0A11)", tx.resolution_type, s.resolution_type);
            c.f("texture.sharpen (0A12)", tx.sharpen_value, s.sharpen);
            if (const auto* name = std::get_if<std::string>(&tx.image)) {
                c.u("texture.image name (0A05) present", 1, !l.texture_refs.empty());
                if (!l.texture_refs.empty()) c.str("texture.image name (0A05)", *name, l.texture_refs.front());
            } else if (std::holds_alternative<doc::PictureDoc>(tx.image)) {
                c.u("texture.embedded picture (0700) present", 1, l.embedded_image.has_value());
            }
            if (tx.image2) {
                c.u("texture.combine (0A0D)", tx.image2->combine, s.combine);
                c.f("texture.blend factor (0A0E)", tx.image2->blend_factor, s.blend_factor);
                c.str("texture.second image (0A0C)", tx.image2->name, s.secondary_image);
            }
        }
        // expert
        c.present("expert (1000)", k.expert.has_value(), l.expert.has_value());
        if (k.expert && l.expert) {
            const auto& e = k.expert->object;
            const auto& s = *l.expert;
            c.u("expert.active (031B)", k.expert->active != 0, l.expert_active);
            c.u("expert.wireframe (1001)", e.wireframe != 0, s.wireframe);
            c.f("expert.wireframe width (1008)", e.wireframe_width, s.wireframe_width);
            c.u("expert.outline (100B)", e.outline != 0, s.outline);
            c.u("expert.backside (1002)", e.backside != 0, s.backside);
            c.u("expert.two sided (1007)", e.twosided_lighting != 0, s.twosided_lighting);
            c.u("expert.mirror (100A)", e.mirror, static_cast<std::uint32_t>(s.mirror));
            c.u("expert.zbuffer draw (100C)", e.zbuffer_draw != 0, s.zbuffer_draw);
            c.u("expert.line antialias (100F)", e.line_antialias != 0, s.line_antialias);
            c.u("expert.render mode (1010)", e.render_mode, s.render_mode);
            c.u("expert.separate specular (1011)", e.separate_specular != 0, s.separate_specular);
            c.u("expert.transparency mode (1012)", e.transparency_mode, s.transparency_mode);
            c.u("expert.shade model (1013)", e.shade_model, s.shade_model);
        }
        // key
        c.present("key (0901)", k.key.has_value(), l.key.has_value());
        if (k.key && l.key) {
            const auto& e = k.key->object;
            c.u("key.active (030D)", k.key->active != 0, l.key_active);
            c.u("key.use rgb (0904)", e.use_rgb != 0, l.key->draw_rgb);
            c.u("key.use key (0905)", e.use_key != 0, l.key->draw_key);
            c.u("key.automatic alpha (0906)", e.automatic_alpha != 0, l.key->automatic_alpha);
            c.f("key.alpha (0907)", e.alpha, l.key->alpha);
            c.u("key.aako (0908)", e.aako != 0, l.key->alpha_as_key_only);
            c.u("key.render mode (090A)", e.render_mode, l.key->render_mode);
        }
        // caches, window mask, extrusion
        c.present("cache source (0902)", k.cache_source.has_value(), l.cache_source_layer.has_value());
        if (k.cache_source && l.cache_source_layer) {
            c.u("cache source.layer", k.cache_source->object.layer, *l.cache_source_layer);
            c.u("cache source.active (0315)", k.cache_source->active != 0, l.cache_source_active);
        }
        c.present("cache target (0903)", k.cache_target.has_value(), l.cache_target_layer.has_value());
        if (k.cache_target && l.cache_target_layer) {
            c.u("cache target.layer", k.cache_target->object.layer, *l.cache_target_layer);
            c.u("cache target.active (0316)", k.cache_target->active != 0, l.cache_target_active);
        }
        c.present("window mask (2600)", k.window_mask.has_value(), l.window_mask.has_value());
        if (k.window_mask && l.window_mask) {
            const auto& w = k.window_mask->object;
            const auto& s = *l.window_mask;
            c.u("window mask.active (034D)", k.window_mask->active != 0, l.window_mask_active);
            c.f("window mask.x (2601)", w.x, s.x);
            c.f("window mask.y (2601)", w.y, s.y);
            c.f("window mask.width (2602)", w.width, s.width);
            c.f("window mask.height (2602)", w.height, s.height);
            c.u("window mask.inherit (2603)", w.inherit != 0, s.inherit);
            c.u("window mask.tracking (2605)", w.track_container_active != 0, s.tracking);
            c.str("window mask.container (2604)", w.track_container.value_or(""), s.track_container);
        }
        c.present("extrusion (1400)", k.extrusion.has_value(), l.has_extrusion);
        if (k.extrusion && l.extrusion) {
            const auto& e = k.extrusion->object;
            const auto& s = *l.extrusion;
            c.u("extrusion.active (0320)", k.extrusion->active != 0, l.extrusion_active);
            c.u("extrusion.backface (1401)", e.backface != 0, s.backface);
            c.u("extrusion.follow path (1402)", e.follow_path != 0, s.follow_path);
            c.f("extrusion.shading angle (1403)", e.shading_angle, s.shading_angle);
            c.u("extrusion.mode (1406)", e.mode != 0, s.expert_mode);
            c.u("extrusion.bevel type (1407)", e.bevel_type, s.bevel_type);
            c.f("extrusion.bevel size (1408)", e.bevel_size, s.bevel_size);
            c.u("extrusion.bevel back (1409)", e.bevel_back != 0, s.bevel_back);
            c.f("extrusion.bevel closeness (140A)", e.bevel_closeness, s.bevel_closeness);
        }
    }
}

// Function plugins in stream order: a container's group-geometry trees first, then its own list, then its children, scene list last.
inline void functions(Checker& c, const videlicet::doc::SceneDoc& d, const videlicet::scene::Scene& m) {
    using namespace videlicet;
    std::vector<const doc::FunctionPlugin*> plugins;
    const auto list = [&](const std::optional<doc::FunctionList>& f) {
        if (f) for (const auto& p : f->plugins) plugins.push_back(&p);
    };
    const auto walk = [&](auto&& self, const std::vector<doc::ContainerNode>& nodes) -> void {
        for (const auto& n : nodes) {
            if (n.container.geometry)
                if (const auto* g = std::get_if<doc::GeometryDoc>(&n.container.geometry->object))
                    for (const auto& t : g->tree) self(self, t.roots);
            list(n.container.function);
            self(self, n.children);
        }
    };
    walk(walk, d.tree.roots);
    list(d.function);
    c.where = "scene function plugins";
    c.u("function plugin count (1501)", plugins.size(), m.function_plugins.size());
    if (plugins.size() != m.function_plugins.size()) return;
    for (std::size_t i = 0; i < plugins.size(); ++i) {
        const auto& p = *plugins[i];
        const auto& l = m.function_plugins[i];
        if (!p.plugin) continue;
        c.where = "plugin " + std::to_string(i) + " '" + p.plugin->name + "'";
        c.str("plugin.name (021E)", p.plugin->name, l.name);
        c.u("plugin.active (1502)", p.plugin->active.value_or(doc::Flag{}).byte, l.stored_flag);
        c.u("plugin.parameter count (0220)", p.plugin->parameters.size(), l.parameters.size());
        if (p.plugin->parameters.size() != l.parameters.size()) continue;
        for (std::size_t k = 0; k < l.parameters.size(); ++k) {
            const auto& a = p.plugin->parameters[k];
            const auto& b = l.parameters[k];
            c.str("plugin.parameter name", a.name, b.name);
            c.u("plugin.parameter type (0221)", a.type, b.type);
            switch (a.type) {
                case 1:
                    if (const auto* v = std::get_if<float>(&b.value)) c.f("plugin.parameter float (0222)", std::bit_cast<float>(a.scalar), *v);
                    else c.u("plugin.parameter float (0222) decoded", 1, 0);
                    break;
                case 2: case 5: case 12: case 15: case 4:
                    if (const auto* v = std::get_if<std::uint32_t>(&b.value)) c.u("plugin.parameter u32 (0223/0225)", a.scalar, *v);
                    else c.u("plugin.parameter u32 (0223/0225) decoded", 1, 0);
                    break;
                case 3:
                    if (const auto* v = std::get_if<bool>(&b.value)) c.u("plugin.parameter bool (0224)", (a.scalar & 255) != 0, *v);
                    else c.u("plugin.parameter bool (0224) decoded", 1, 0);
                    break;
                case 7: case 8: case 9: case 11: case 13: case 14: case 16:
                    if (const auto* v = std::get_if<std::string>(&b.value)) c.str("plugin.parameter string", a.text, *v);
                    else c.u("plugin.parameter string decoded", 1, 0);
                    break;
                default: break;
            }
        }
    }
}

inline void scene_level(Checker& c, const videlicet::doc::SceneDoc& d, const videlicet::scene::Scene& m) {
    using namespace videlicet;
    c.where = "scene";
    c.u("scene.camera aspect (034F)", d.camera_aspect, m.camera_aspect);
    c.present("scene.user aspect (0360)", true, m.custom_camera_aspect.has_value());
    if (m.custom_camera_aspect) c.f("scene.user aspect (0360)", d.user_aspect, *m.custom_camera_aspect);
    c.u("scene.default camera (0314)", d.default_camera, m.default_camera);
    c.u("scene.alpha clear value (0344) -> key mode", d.alpha_clear_value, m.key_mode.value_or(~0u));
    c.u("scene.background image active (0324)", d.background_image_active != 0, m.background_image_active);
    c.u("scene.background image block (0323)", 1, m.background_image_block);
    c.u("scene.use auto key (0328)", d.use_auto_key != 0, m.use_auto_key);
    c.v3("scene.auto key position (0329)", d.auto_key_pos.pos, m.auto_key_position);
    c.u("scene.zsort (0345)", d.zsort == 1 ? 0x10002u : d.zsort, m.zsort);
    c.u("scene.depth buffer (0346)", d.depth_buffer_state != 0, m.depth_buffer_enabled);
    c.u("scene.culling (0322)", d.culling != 0, m.culling);
    c.u("scene.mask invert (0325)", d.mask_invert, m.mask_invert);
    c.u("scene.enable shadows (0339)", d.enable_shadows, m.enable_shadows);
    c.f("scene.zsort tolerance (0358)", d.zsort_order_tolerance, m.zsort_order_tolerance);
    std::vector<std::uint32_t> expected;
    for (std::size_t i = 0; i < d.sort_priority.size() && i < 6; ++i) {
        expected.push_back(d.sort_priority[i]);
        if (d.sort_priority[i] == 5) break;
    }
    c.u("scene.sort priority list (0347) equal", expected == m.sort_priority, 1);
    c.f("scene.background r (0318/0506)", d.background_color.color.x, m.background[0]);
    c.f("scene.background g", d.background_color.color.y, m.background[1]);
    c.f("scene.background b", d.background_color.color.z, m.background[2]);
    c.f("scene.background alpha (0507)", clamp_alpha(d.background_color.alpha), m.background[3]);
    for (std::size_t i = 0; i < 8; ++i) {
        const auto& a = d.lights[i];
        const auto& b = m.lights[i];
        c.where = "light " + std::to_string(i);
        c.u("light.type (0801)", a.type, b.type);
        c.u("light.active (0802)", a.active, b.active);
        c.v3("light.position (0401)", a.position.pos, b.position);
        c.v3("light.direction (0402 rotation record)", a.rotation.rot, b.direction);
        c.f("light.color r (0506)", a.color.color.x, b.color[0]);
        c.f("light.color g", a.color.color.y, b.color[1]);
        c.f("light.color b", a.color.color.z, b.color[2]);
        c.f("light.exponent (0804)", a.exponent, b.exponent);
        c.str("light.name (0805)", a.name, b.name);
        c.f("light.constant attenuation (080B)", a.const_attenuation, b.constant_attenuation);
        c.f("light.linear attenuation (080C)", a.linear_attenuation, b.linear_attenuation);
        c.f("light.quadratic attenuation (080D)", a.quad_attenuation, b.quadratic_attenuation);
    }
    c.u("scene.camera count", 16, m.cameras.size());
    for (std::size_t i = 0; i < 16 && i < m.cameras.size(); ++i) {
        const auto& a = d.cameras[i];
        const auto& b = m.cameras[i];
        c.where = "camera " + std::to_string(i);
        c.v3("camera.position (0401)", a.pos.pos, b.position);
        c.f("camera.pan (0D01)", a.pan, b.pan);
        c.f("camera.tilt (0D02)", a.tilt, b.tilt);
        c.f("camera.twist (0D07)", a.twist, b.twist);
        const float fov = a.fovy < 0.001 || a.fovy > 179.999 ? 45.0f : a.fovy;
        c.f("camera.fovy (0D03, out of range reset)", fov, b.fovy);
        c.u("camera.projection (0D0D)", a.projection, b.projection);
        c.u("camera.use external (0D0E)", a.use_external != 0, b.use_external);
        c.f("camera.center x percent (0D0F)", a.cx_percent, b.center_x_percent);
        c.f("camera.center y percent (0D10)", a.cy_percent, b.center_y_percent);
        bool ortho_differs = false;
        for (int k = 0; k < 4; ++k) {
            c.f("camera.ortho bounds (0D19)", a.ortho[k], b.ortho_bounds[k]);
            ortho_differs = ortho_differs || a.ortho[k] != b.ortho_bounds[k];
        }
        // does the loader's miss matter? (only for a non-perspective projection)
        c.u("camera.ortho bounds differ while projection != 0 (loader miss with effect)", 0, ortho_differs && a.projection != 0);
        c.u("camera.ortho bounds differ while projection == 0 (loader miss, no effect)", 0, ortho_differs && a.projection == 0);
    }
    c.where = "stage";
    c.u("stage.count (0C18)", 1, m.stage_count);
    c.u("stage.director count (0C14)", d.stage.directors.size(), m.timelines.size());
    for (std::size_t i = 0; i < d.stage.directors.size() && i < m.timelines.size(); ++i) {
        const auto& a = d.stage.directors[i];
        const auto& b = m.timelines[i];
        c.where = "director " + std::to_string(i) + " '" + a.name + "'";
        c.str("director.name (0C15)", a.name, b.name);
        c.f("director.offset (0C15) -> loader start", a.offset, b.start);
        c.f("director.scale (0C15) -> loader 'duration'", a.scale, b.duration);
        c.u("director.open (0C30)", a.open != 0, b.open);
        c.u("director.auto start (0C6D)", a.auto_start != 0, b.auto_start);
        c.u("director.event key count (0C1B)", a.events.keys.size(), b.events.size());
        for (std::size_t k = 0; k < a.events.keys.size() && k < b.events.size(); ++k) {
            const auto& ka = a.events.keys[k];
            const auto& kb = b.events[k];
            c.f("event.time (0C02)", ka.time, static_cast<float>(kb.time));
            c.u("event.value (0C01)", static_cast<std::uint32_t>(ka.value[0]), static_cast<std::uint32_t>(kb.value));
            c.str("event.name (0C1F)", ka.name, kb.name);
            c.u("event.direction (0C6E)", ka.direction, static_cast<std::uint32_t>(kb.direction));
            c.f("event.pause length (0C71)", ka.pause_length, kb.pause_length);
        }
    }
    c.where = "sound";
    std::size_t animated = 0;
    for (const auto& ch : d.sound.channels) animated += ch.animation.has_value();
    c.u("sound.animated channel count (1720)", animated, m.sound_tracks.size());
}

inline void check(Checker& c, const videlicet::doc::SceneDoc& d, const videlicet::scene::Scene& m) {
    containers(c, d, m);
    functions(c, d, m);
    scene_level(c, d, m);
}

}  // namespace cross
