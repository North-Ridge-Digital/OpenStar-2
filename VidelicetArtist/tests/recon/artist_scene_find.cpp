// Corpus search for the A4a editor harness: walks a scene root (read only), parses every scene with the A1 parser and prints, per scene, the containers that carry
// the content each Artist editor shows (text geometry, plugin geometry, textured picture, inline material, KEY, EXPERT, WINDOW_MASK, ...), so that a harness scenario can be
// pointed at a real scene per editor. Output: one TSV line per (scene, feature): <scene location>\t<feature>\t<container path "1/2/1">\t<container name>\t<count in scene>.
// Usage: artist_scene_find <scene root> [feature]        (scene root = <pool>\scene; read-only)
#include "videlicet/scene_save.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <variant>

using namespace videlicet;
namespace fs = std::filesystem;

namespace {

struct Hit {
    std::string path, name;
    int count = 0;
};

void note(std::map<std::string, Hit>& hits, const std::string& feature, const std::string& path, const std::string& name) {
    auto& h = hits[feature];
    if (h.count++ == 0) {
        h.path = path;
        h.name = name;
    }
}

void walk(const std::vector<doc::ContainerNode>& list, const std::string& prefix, std::map<std::string, Hit>& hits) {
    for (std::size_t i = 0; i < list.size(); ++i) {
        const auto& c = list[i].container;
        const std::string path = prefix + (prefix.empty() ? "" : "/") + std::to_string(i + 1);
        const auto n = [&](const char* f) { note(hits, f, path, c.name); };
        if (c.geometry) {
            if (std::holds_alternative<std::string>(c.geometry->object)) n("geom_pool");
            else {
                const auto& g = std::get<doc::GeometryDoc>(c.geometry->object);
                if (const auto* t = std::get_if<doc::GeomText>(&g.data)) {
                    n("text");
                    if (t->font) n("text_font");
                    if (t->drop_shadow) n("text_dropshadow");
                    if (t->box_active) n("text_box");
                    if (!t->properties.empty()) n("text_props");
                    if (std::holds_alternative<doc::MaterialDoc>(t->material)) n("text_material");
                } else if (std::holds_alternative<doc::GeomPlugin>(g.data)) {
                    n(("geom_plugin_" + (std::get<doc::GeomPlugin>(g.data).plugin ? std::get<doc::GeomPlugin>(g.data).plugin->name : std::string("?"))).c_str());
                    n("geom_plugin");
                } else if (std::holds_alternative<doc::GeomClock>(g.data)) n("geom_clock");
                else if (std::holds_alternative<doc::EPolygon>(g.data)) n("geom_polygon");
                else if (g.type == 3) n("geom_image");
                else if (g.geom) n("geom_imported");
                else n("geom_other");
            }
        }
        if (c.texture) {
            n("texture");
            if (std::holds_alternative<std::string>(c.texture->object.image)) n("texture_image");
            if (c.texture->object.image2) n("texture_image2");
        }
        if (std::holds_alternative<doc::MaterialDoc>(c.material)) n("material_inline");
        if (std::holds_alternative<std::string>(c.material)) n("material_pool");
        if (c.alpha) n("alpha");
        if (c.key) n("key");
        if (c.expert) n("expert");
        if (c.window_mask) {
            n("window_mask");
            if (c.window_mask->object.track_container) note(hits, "window_mask_track", path, *c.window_mask->object.track_container);
        }
        if (c.cache_source) n("mask_source");
        if (c.cache_target) n("mask_target");
        if (c.shader) n("shader");
        if (c.extrusion) n("extrusion");
        if (c.shadow_caster) n("shadow_caster");
        if (c.shadow_receiver) n("shadow_receiver");
        if (c.projector) n("projector");
        if (c.projection_target) n("projection_target");
        if (c.clipper_target) n("clipper_target");
        if (c.priority_active) n("priority");
        if (c.shader && c.shader->object.plugin && c.shader->object.plugin->record) n(("shader_" + c.shader->object.plugin->record->name).c_str());
        if (c.extrusion) {
            n(c.extrusion->object.mode ? "extrusion_expert_mode" : "extrusion_simple_mode");
            if (!c.extrusion->object.simple_spline.points.empty()) n("extrusion_simple_points");
            if (!c.extrusion->object.expert_spline.points.empty()) n("extrusion_expert_points");
        }
        if (c.function) n("function");
        if (c.animation) n("animation");
        if (!list[i].children.empty()) n("has_children");
        walk(list[i].children, path, hits);
    }
}

// Scene level features (container path "-"): the objects the camera / light / clipper / Targa / sound / background editors show.
void scene_features(const doc::SceneDoc& sc, std::map<std::string, Hit>& hits) {
    const auto n = [&](const std::string& f, const std::string& what) { note(hits, f, "-", what); };
    for (std::size_t i = 0; i < sc.lights.size(); ++i) {
        const auto& l = sc.lights[i];
        const std::string w = "LIGHT" + std::to_string(i + 1);
        if (l.active) n("scene_light_active", w);
        if (l.type == 1) n("scene_light_local", w);
        if (l.type == 2) n("scene_light_spot", w);
        if (l.pos_tracking && l.pos_tracking->active) n("scene_light_pos_tracking", w);
        if (l.rot_tracking && l.rot_tracking->active) n("scene_light_rot_tracking", w);
        if (l.animation) n("scene_light_animation", w);
    }
    for (std::size_t i = 0; i < sc.cameras.size(); ++i) {
        const auto& c = sc.cameras[i];
        const std::string w = "CAMERA" + std::to_string(i + 1);
        if (i > 0 && (c.pos.pos.x != 0 || c.pos.pos.y != 0 || c.pos.pos.z != 0)) n("scene_camera_moved", w);
        if (c.projection != 0) n("scene_camera_ortho", w);
        if (c.pos_tracking && c.pos_tracking->active) n("scene_camera_pos_tracking", w);
        if (c.rot_tracking && c.rot_tracking->active) n("scene_camera_rot_tracking", w);
        if (c.pan != 0 || c.tilt != 0) n("scene_camera_pan_tilt", w);
        if (c.twist != 0) n("scene_camera_twist", w);
        if (c.locked) n("scene_camera_locked", w);
        if (c.use_external) n("scene_camera_external", w);
        if (c.cx_percent != 0 || c.cy_percent != 0) n("scene_camera_center_shift", w);
        if (c.focal_plane_near != 0 || c.focal_value_near != 0) n("scene_camera_dof", w);
        if (c.animation) n("scene_camera_animation", w);
        if (c.link_fov_to_focus_blur) n("scene_camera_link_fov_blur", w);
    }
    for (std::size_t i = 0; i < sc.clippers.size(); ++i) {
        const auto& c = sc.clippers[i];
        const std::string w = "CLIPPER" + std::to_string(i + 1);
        if (c.active) n("scene_clipper_active", w);
        if (c.show) n("scene_clipper_show", w);
        if (c.reverse_plane) n("scene_clipper_reverse", w);
        if (c.container) n("scene_clipper_track", w);
    }
    if (sc.targa) {
        for (std::size_t i = 0; i < sc.targa->channels.size(); ++i) {
            const auto& c = sc.targa->channels[i];
            const std::string w = "TARGA" + std::to_string(i + 1);
            if (c.target != 0) n("scene_targa_active", w);
            if (!c.clip_name_relative.empty()) n("scene_targa_clip", w);
            if (c.alpha_mask_image) n("scene_targa_mask", w);
        }
        if (sc.targa->foreground_target != 0 || sc.targa->background_target != 0) n("scene_targa_graphics", "TARGA");
        if (sc.targa->internal_keyer) n("scene_targa_keyer", "TARGA");
    }
    for (std::size_t i = 0; i < sc.sound.channels.size(); ++i) {
        const auto& c = sc.sound.channels[i];
        const std::string w = "SOUND" + std::to_string(i + 1);
        if (c.active) n("scene_sound_active", w);
        if (!c.clip_name.empty()) n("scene_sound_clip", w);
        if (c.d3 && c.d3->active) n("scene_sound_3d", w);
    }
    if (sc.cgp)
        for (std::size_t i = 0; i < sc.cgp->channels.size(); ++i)
            if (!sc.cgp->channels[i].clip_name.empty()) n("scene_cgp_clip", "CGP" + std::to_string(i + 1));
    if (sc.background_image_active) n("scene_background_image", "-");
    n("scene_background_alpha_" + std::to_string(sc.alpha_clear_value), "-");
    n("scene_default_camera_" + std::to_string(sc.default_camera + 1), "-");
    n("scene_frame_rate_" + std::to_string(sc.frame_rate), "-");
    for (std::size_t i = 0; i < sc.video_formats.size(); ++i)
        if (sc.video_formats[i].format != 6407) n("scene_video_rgba", "VIDEO" + std::to_string(i + 1));
    if (sc.function && !sc.function->plugins.empty()) n("scene_function", "-");
    if (sc.draw_antialiasing_mode) n("scene_fsaa_" + std::to_string(sc.draw_antialiasing_mode), "-");
    if (sc.draw_defocus_mode) n("scene_defocus_" + std::to_string(sc.draw_defocus_mode), "-");
    if (sc.draw_output_half_height) n("scene_half_height_" + std::to_string(sc.draw_output_half_height), "-");
    if (sc.enable_shadows) n("scene_shadows", "-");
    if (sc.rampler_area_active) n("scene_rampler", "-");
    if (sc.use_auto_key) n("scene_auto_key", "-");
    if (sc.use_relevant_area) n("scene_relevant_area", "-");
    if (sc.camera_near != 0 || sc.camera_far != 0) n("scene_camera_near_far", "-");
    if (sc.flicker_filter) n("scene_flicker_" + std::to_string(sc.flicker_filter), "-");
    if (sc.mask_invert) n("scene_mask_invert", "-");
    if (sc.layout_type) n("scene_layout", "-");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: artist_scene_find <scene root> [feature]\n";
        return 2;
    }
    const fs::path root = argv[1];
    const std::string only = argc > 2 ? argv[2] : "";
    std::vector<fs::path> files;
    for (fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied), end; it != end; ++it)
        if (it->is_regular_file() && it->path().extension() == ".peak") files.push_back(it->path());
    std::sort(files.begin(), files.end());
    for (const auto& file : files) {
        try {
            std::ifstream in(file, std::ios::binary);
            const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
            const auto loaded = scene_save::load_scene_file(bytes);
            std::map<std::string, Hit> hits;
            walk(loaded.scene.tree.roots, "", hits);
            scene_features(loaded.scene, hits);
            std::string location = fs::relative(file, root).generic_string();
            location.erase(location.size() - 5);
            for (const auto& [feature, h] : hits)
                if (only.empty() || feature == only) std::printf("%s\t%s\t%s\t%s\t%d\n", location.c_str(), feature.c_str(), h.path.c_str(), h.name.c_str(), h.count);
        } catch (const std::exception& e) {
            std::fprintf(stderr, "%s: %s\n", file.string().c_str(), e.what());
        }
    }
    return 0;
}
