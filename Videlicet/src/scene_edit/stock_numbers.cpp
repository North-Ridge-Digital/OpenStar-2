// Stock system numbers of a loaded scene's objects (docs/OBJECT_MODEL.md "Numbers").
//
// OBJECTBASE::OBJECTBASE 005E22E0 gives every object the next free slot of OBJECTBASE::all by a next-fit seek. The table is made
// with DynArrayObject(500000) (its static initializer 008640F0) and grows 1.5x (operator[] 005E2140); the seek wraps to 1 only at
// the end. So below 500,000 constructions a number is the count of OBJECTBASE constructions so far in the process, frees or not.
//
// The construction order of a scene load was read off the stock object trace (integration run objtrace-viz: the OBJECTBASE ctor
// hooked from process start, every caller named in IDA). Back.peak, the first scene of a fresh process:
//   1-90    startup (pools, editors, clocks, device plugins ...)
//   91      SCENE, then SCENETREE, 16 cameras (Camera_base + POSXYZ/ROTATION x3: 7), 8 lights (LIGHT, POSXYZ, ROTATION, Material: 4),
//           AN_STAGE, AN_DEVICE_MANAGER, the stage's own AN_DIRECTOR + channel, Material, TEXTURE, 21 POSXYZ, 6 clippers (Clipper,
//           ROTATION, POSXYZ), KEY, Targa3200 + 4 channels, Sound + 16 channels, CgpClip + 7 channels: 222 objects in all
//   313     each director: AN_DIRECTOR, its event channel, one AN_KEY_BASE per event key
//   316     the containers in pre order, each with the objects below.
// A container: CONTAINER, TRANSFORMATION, POSXYZ, ROTATION, SCALING, CENTER; per transformation animation AN_BASE, its channels
// (group_layout), its keys, and for rotation / scaling a ROTATION / SCALING; then the parts in file order: Material (+ animation),
// GEOMETRY + its data object (GEOM_IMAGE for a picture geometry, GEOM_PLUGIN, ...), TEXTURE (+ animation) + PICTURE, KEY, CACHE_*,
// FUNCTION + per plugin FUNC_PLUGIN (+ AN_BASE and one channel per numeric parameter when the plugin has an animation block).
// Not modelled (the numbers after them differ from stock): a text geometry (GEOM_TEXT makes the font cache's objects on a font's
// first use and per character temporary containers), a group geometry's tree, a container animation block, and the parts this
// file does not count.
#include "videlicet/scene_edit.hpp"

#include "model.hpp"

namespace videlicet::scene_edit {

using namespace doc;

namespace {

std::uint32_t group_count(const std::optional<AnimGroup>& g, std::uint32_t extra = 0) {
    if (!g) return 0;
    std::uint32_t n = 1 + extra + static_cast<std::uint32_t>(group_layout(g->kind).size());
    // AN_KEY_ROTATE / AN_KEY_SCALE construct their rotation / scaling object beside the key base (two OBJECTBASE records per key);
    // position, float and int keys construct one.
    const std::uint32_t per_key = g->kind == GroupKind::Rotation || g->kind == GroupKind::Scaling ? 2u : 1u;
    for (const auto& c : g->channels) n += per_key * static_cast<std::uint32_t>(c.keys.size());
    return n;
}
bool numeric_parameter(std::uint32_t type) { return type == 1 || type == 2 || type == 3 || type == 5; }

// Characters of a text geometry that get a temporary container in GEOM_TEXT_REBUILD::rebuild (0x4ae870): every glyph except the
// line feed (code 10, handled by the line advance without a node). The saved text is the font-code byte string the rebuild
// walks (font_code 0: one glyph record per byte).
std::uint32_t text_glyphs(const std::string& text) {
    std::uint32_t count = 0;
    for (const char ch : text) if (ch != '\n') ++count;
    return count;
}

// CONTAINER::Create_animation 0x578550 when the loaded container has a C07 animation block: AN_CONTAINER (AN_BASE + its
// active AN_CHANNEL_FLAG), AN_TRANSFORMATION, and one AN_* object for each transformation group or optional part whose own
// animation object was not loaded from the file (POSXYZ/ROTATION/SCALING, ALPHA, KEY, EXPERT, WINDOW_MASK, Material, TEXTURE,
// GEOMETRY, SHADER); FUNCTION::Create_animation 0x5c4530 always makes an AN_FUNCTION and one AN_FUNC_PLUGIN per plugin that
// has no loaded animation object. Returns the number of objects, or 0 with `why` set for an unmodelled part.
std::uint32_t container_animation_objects(const ContainerDoc& c, const char*& why) {
    std::uint32_t add = 3;  // AN_CONTAINER (AN_BASE, AN_CHANNEL_FLAG) and AN_TRANSFORMATION
    const auto& t = c.transformation;
    const auto new_group = [&](GroupKind kind, bool extra) { return 1u + (extra ? 1u : 0u) + static_cast<std::uint32_t>(group_layout(kind).size()); };
    if (!t.position.animation) add += new_group(GroupKind::Position, false);
    if (!t.rotation.animation) add += new_group(GroupKind::Rotation, true);
    if (!t.scaling.animation) add += new_group(GroupKind::Scaling, true);
    if (c.alpha && !c.alpha->object.animation) add += new_group(GroupKind::Alpha, false);
    if (c.key && !c.key->object.animation) add += new_group(GroupKind::Key, false);
    if (c.expert && !c.expert->object.animation) add += new_group(GroupKind::Expert, false);
    if (c.window_mask && !c.window_mask->object.animation) add += new_group(GroupKind::WindowMask, false);
    if (const auto* m = std::get_if<MaterialDoc>(&c.material); m && !m->animation) add += new_group(GroupKind::Material, false);
    if (c.texture && !c.texture->object.animation) add += new_group(GroupKind::Texture, false);
    if (c.geometry) {
        if (const auto* g = std::get_if<GeometryDoc>(&c.geometry->object)) {
            if (!g->animation) {  // a loaded geometry animation already has its AN_GEOMETRY through GEOMETRY::Load
                add += 1;  // AN_GEOMETRY
                if (const auto* gp = std::get_if<GeomPlugin>(&g->data); gp && gp->plugin) {
                    add += 1;  // AN_GEOM_PLUGIN, its channels built from the plugin's numeric parameter records
                    for (const auto& p : gp->plugin->parameters) add += p.type >= 1 && p.type <= 5 ? 1u : 0u;
                }
            }
        } else { why = "pool geometry reference not modelled"; return 0; }
    }
    if (c.shader) {
        add += 1;  // AN_SHADER
        const auto& sp = c.shader->object.plugin;
        if (sp && sp->record && !sp->animation) {  // SHADER_PLUGIN::Create_animation: AN_SHADER_PLUGIN and its channels
            add += 1;
            for (const auto& p : sp->record->parameters)
                add += (p.type >= 1 && p.type <= 5 && (p.name.empty() || p.name.front() != 'u')) ? 1u : 0u;
        }
    }
    if (c.function) {
        add += 1;  // AN_FUNCTION (FUNCTION::Create_animation 5c4530)
        for (const auto& p : c.function->plugins)
            if (p.plugin && !p.animation) add += 1;  // AN_FUNC_PLUGIN created empty
    }
    return add;
}

}  // namespace

StockCount stock_container_count(const ContainerDoc& c, StockNumbering* numbering) {
    StockCount out;
    std::uint32_t n = 6;  // CONTAINER, TRANSFORMATION, POSXYZ, ROTATION, SCALING, CENTER
    const auto& t = c.transformation;
    n += group_count(t.position.animation);
    n += group_count(t.rotation.animation, 1);
    n += group_count(t.scaling.animation, 1);
    if (c.priority_active) n += 1;  // PRIORITY object
    const auto diverge = [&](const char* why) {
        if (out.exact) {out.exact = false; out.reason = why;}
    };
    if (!std::holds_alternative<std::monostate>(c.material)) {
        out.material_offset = n;
        n += 1;
        if (const auto* m = std::get_if<MaterialDoc>(&c.material)) n += group_count(m->animation);
    }
    if (c.geometry) {
        out.geometry_offset = n;
        n += 1;  // GEOMETRY
        if (const auto* g = std::get_if<GeometryDoc>(&c.geometry->object)) {
            if (std::holds_alternative<GeomText>(g->data)) {
                // GEOMETRY, GEOM_TEXT (whose constructor makes its own Material: Pool::Create), the global font cache on the
                // font's first use (Fonts + 5 TEXTURE/PICTURE pairs), the rebuild's SCENETREE and root container, and one
                // temporary container (CONTAINER + transformation + GEOMETRY = 7 objects) per glyph except line feeds.
                const auto& text = std::get<GeomText>(g->data);
                n += 2;
                if (text.font && !text.font->empty()) {
                    const bool first = numbering ? numbering->fonts.insert(*text.font).second : true;
                    if (first) n += 11;
                    n += 1 + 6;  // SCENETREE and the root ("Text") container
                    n += 7 * text_glyphs(text.text);  // one work container per glyph (the last carries the container's plugins)
                    // init_rebuild_vars 0x4aa290: a "Shadow" root container and one shadow work container per glyph.
                    if (text.drop_shadow) n += 6 + 7 * text_glyphs(text.text);
                }
            }
            else if (std::holds_alternative<GeomPlugin>(g->data)) {
                n += 1;  // GEOM_PLUGIN
                if (g->animation) {
                    // GEOMETRY::Load token C1C (GEOMETRY::Create_animation): AN_GEOMETRY, AN_GEOM_PLUGIN and one channel
                    // per numeric parameter record of the plugin (AN_GEOM_PLUGIN ctor 0x445240); keys of the channels.
                    n += 1 + 1;
                    const auto& gp = std::get<GeomPlugin>(g->data);
                    if (gp.plugin) for (const auto& p : gp.plugin->parameters) n += p.type >= 1 && p.type <= 5 ? 1u : 0u;
                    if (g->animation->plugin)
                        for (const auto& channel : g->animation->plugin->channels) n += static_cast<std::uint32_t>(channel.channel.keys.size());
                }
            }
            else if (std::holds_alternative<std::monostate>(g->data) && g->type == 3) n += 1;  // GEOM_IMAGE
            else if (const auto* polygon = std::get_if<EPolygon>(&g->data)) {
                // GEOM_POLYGON: its data object, one spline object (SPL) per spline and one point object (SPT) per point.
                n += 1;
                for (const auto& spline : polygon->splines) n += 1 + static_cast<std::uint32_t>(spline.points.size());
            }
            else diverge("geometry data object not modelled");
            if (!g->tree.empty()) diverge("group geometry tree not modelled");
        } else {
            diverge("pool geometry reference not modelled");
        }
    }
    if (c.texture) {
        n += 1 + group_count(c.texture->object.animation);  // TEXTURE, its animation
        // PICTURE is made by TEXTURE::Load for a new image location only: a repeated pool image shares the existing picture.
        bool new_picture = true;
        const auto& image = c.texture->object.image;
        if (std::holds_alternative<std::monostate>(image)) new_picture = false;
        else if (const auto* ref = std::get_if<std::string>(&image)) {
            if (ref->empty()) new_picture = false;
            else if (numbering) new_picture = numbering->texture_images.insert(*ref).second;
        }
        if (new_picture) n += 1;
    }
    if (c.alpha) n += 1 + group_count(c.alpha->object.animation);
    if (c.key) n += 1 + group_count(c.key->object.animation);
    if (c.cache_source) n += 1;
    if (c.cache_target) n += 1;
    if (c.expert) n += 1 + group_count(c.expert->object.animation);
    if (c.shader) {
        n += 1;  // SHADER
        const auto& p = c.shader->object.plugin;
        if (p) {
            n += 1;  // SHADER_PLUGIN
            if (p->animation) {
                n += 1;  // AN_SHADER_PLUGIN (SHADER_PLUGIN::Load token 2B03 -> Create_animation)
                if (p->record)
                    for (const auto& q : p->record->parameters)
                        n += (q.type >= 1 && q.type <= 5 && (q.name.empty() || q.name.front() != 'u')) ? 1u : 0u;
                for (const auto& channel : p->animation->channels) n += static_cast<std::uint32_t>(channel.channel.keys.size());
            }
        }
    }
    if (c.shadow_caster || c.shadow_receiver || c.projector || c.projection_target || c.clipper_target || c.window_mask || c.georef ||
        c.extrusion)
        diverge("container part not modelled");
    if (c.function) {
        n += 1;  // FUNCTION
        for (const auto& p : c.function->plugins) {
            n += 1;  // FUNC_PLUGIN
            if (p.animation && p.plugin) {
                n += 1;  // AN_FUNC_PLUGIN and its channels from the plugin's numeric parameters
                for (const auto& parameter : p.plugin->parameters) n += numeric_parameter(parameter.type) ? 1 : 0;
                for (const auto& channel : p.animation->channels) n += static_cast<std::uint32_t>(channel.channel.keys.size());  // key objects
            }
        }
    }
    if (c.animation) {
        const char* why = nullptr;
        const auto added = container_animation_objects(c, why);
        if (why) diverge(why);
        else n += added;
    }
    out.total = n;
    return out;
}

namespace {
struct Constructed {
    const char* what;
    std::uint32_t count;
};
// What viz.exe constructs at startup, before the first SCENE (objtrace-viz records 1-90, in this order).
constexpr Constructed startup[] = {
    {"AN_KEY_BASE (the key template)", 1}, {"Material(float,float,float): the 5 default materials", 5}, {"PICTURE", 1}, {"CVPlayList", 1},
    {"CommandFeedBack", 1}, {"POSXYZ, ROTATION", 2}, {"Pool (scene pool)", 1}, {"Fonts", 1}, {"Editor + Camera_base + POSXYZ + ROTATION", 4},
    {"Pool", 1}, {"PICTURE x2", 2}, {"Pool", 1}, {"Editor + Camera_base + POSXYZ + ROTATION", 4}, {"Pool", 1}, {"GEOMETRY", 1},
    {"Editor + Camera_base + POSXYZ + ROTATION", 4}, {"GEOM_IMPORTED", 1}, {"Pool", 1}, {"Material", 1}, {"Editor + Camera_base + POSXYZ + ROTATION", 4},
    {"CLOCKPOOL", 1}, {"CLOCK x10", 10}, {"TEXTURE", 1}, {"Editor + TEXTURE x2 + PICTURE", 4}, {"Editor + TEXTURE x2 + PICTURE + TEXTURE", 5},
    {"Camera_base + POSXYZ x2 + ROTATION + POSXYZ + ROTATION + POSXYZ", 7}, {"Editor + TEXTURE x2 + PICTURE", 4}, {"DEVICE_PLUGIN x10", 10},
    {"Editor + TEXTURE x2 + PICTURE x2 + TEXTURE + PICTURE + TEXTURE + PICTURE + TEXTURE", 10},
};
// A scene load before its tree (objtrace-viz records 91-312 for Back.peak).
std::uint32_t scene_objects(const SceneDoc& scene) {
    const std::uint32_t camera = 7;  // Camera_base, POSXYZ, POSXYZ, ROTATION, POSXYZ, ROTATION, POSXYZ
    const std::uint32_t light = 4;   // LIGHT, POSXYZ, ROTATION, Material
    return 1 /*SCENE*/ + 1 /*SCENETREE*/ + camera * static_cast<std::uint32_t>(scene.cameras.size()) + light * static_cast<std::uint32_t>(scene.lights.size()) +
           4 /*AN_STAGE, AN_DEVICE_MANAGER, the stage's AN_DIRECTOR and its channel*/ + 2 /*Material, TEXTURE*/ + 21 /*POSXYZ*/ +
           6 * 3 /*6 x Clipper, ROTATION, POSXYZ*/ + 1 /*KEY*/ + 1 + 4 /*Targa3200 + 4 channels*/ + 1 + 16 /*Sound + 16 channels*/ + 1 + 7 /*CgpClip + 7 channels*/;
}
}  // namespace

std::uint32_t stock_startup_population() {
    std::uint32_t n = 0;
    for (const auto& c : startup) n += c.count;
    return n;
}

std::uint32_t stock_scene_preamble(const SceneDoc& scene) {
    std::uint32_t n = scene_objects(scene);
    for (const auto& d : scene.stage.directors) n += 2 + static_cast<std::uint32_t>(d.events.keys.size());  // AN_DIRECTOR, its event channel, its keys
    return n;
}

}  // namespace videlicet::scene_edit
