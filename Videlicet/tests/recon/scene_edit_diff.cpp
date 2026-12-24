// Field level difference between two scene files (document codec), or between a scene file and the native new-scene defaults.
// Usage: scene_edit_diff <a.peak> <b.peak> [limit]
//        scene_edit_diff --defaults <VIZ.cfg> <a.peak> [limit]     (a.peak against default_scene(config); the tree is shown as containers)
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"

#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>

using namespace videlicet;

namespace {
void describe(const char* label, const std::optional<doc::AnimGroup>& g) {
    if (!g) return;
    std::cout << "    ANIM " << label << " kind " << int(g->kind) << " channels " << g->channels.size() << ":";
    for (std::size_t i = 0; i < g->channels.size(); ++i) {
        const auto& c = g->channels[i];
        std::cout << " [" << i << " kind " << int(c.kind) << " keys " << c.keys.size() << " swing " << int(c.swing.byte) << " loop " << int(c.loop.byte) << " cnt " << c.loop_counter << "]";
        for (const auto& k : c.keys) {
            std::cout << " (t " << k.time << " v " << k.value[0] << "," << k.value[1] << "," << k.value[2] << " '" << k.name << "' locked " << int(k.locked.byte)
                      << " h[" << k.handle.left_angle << "," << k.handle.left_weight << "," << k.handle.left_mode << "," << k.handle.right_angle << ","
                      << k.handle.right_weight << "," << k.handle.right_mode << "," << k.handle.lock_mode << "] sh[" << k.speed_handle.left_angle << ","
                      << k.speed_handle.left_weight << "," << k.speed_handle.left_mode << "," << k.speed_handle.right_angle << "," << k.speed_handle.right_weight << ","
                      << k.speed_handle.right_mode << "," << k.speed_handle.lock_mode << "] usp " << int(k.use_speed_handle.byte) << ")";
        }
    }
    std::cout << "\n";
}
scene_save::LoadedScene load(const char* path) {
    std::ifstream in(path, std::ios::binary);
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    return scene_save::load_scene_file(bytes);
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: scene_edit_diff <a.peak> <b.peak> [limit] | --defaults <VIZ.cfg> <a.peak> [limit]\n";
        return 2;
    }
    if (std::string(argv[1]) == "--defaults") {
        std::ifstream cfg_in(argv[2]);
        const std::string cfg_text((std::istreambuf_iterator<char>(cfg_in)), {});
        const auto defaults = scene_edit::default_scene(scene_edit::SceneConfig::from_viz_cfg(cfg_text));
        auto loaded = load(argv[3]);
        const std::size_t limit = argc > 4 ? std::stoul(argv[4]) : 400;
        auto scene = loaded.scene;
        const auto def_container = scene_edit::default_container(scene_edit::SceneConfig::from_viz_cfg(cfg_text));
        std::function<void(const std::vector<doc::ContainerNode>&, const std::string&)> walk = [&](const std::vector<doc::ContainerNode>& nodes, const std::string& prefix) {
            for (std::size_t i = 0; i < nodes.size(); ++i) {
                const std::string path = prefix + (prefix.empty() ? "" : "/") + std::to_string(i + 1);
                std::cout << "container " << path << " '" << nodes[i].container.name << "'\n";
                for (const auto& d : scene_edit::diff_containers(def_container, nodes[i].container, limit)) std::cout << "    " << d << "\n";
                const auto& k = nodes[i].container;
                if (k.geometry && std::holds_alternative<doc::GeometryDoc>(k.geometry->object)) {
                    const auto& g = std::get<doc::GeometryDoc>(k.geometry->object);
                    if (std::holds_alternative<doc::GeomText>(g.data)) {
                        const auto& tm = std::get<doc::GeomText>(g.data).material;
                        if (std::holds_alternative<doc::MaterialDoc>(tm)) {
                            const auto& m = std::get<doc::MaterialDoc>(tm);
                            std::cout << "    TEXT material amb " << m.ambient.x << " dif " << m.diffuse.x << " spe " << m.specular.x << " emi " << m.emission.x << " col " << m.color.x << " shin " << m.shininess
                                      << " alpha " << m.alpha << " enl " << int(m.enlighted.byte) << " anim " << (m.animation ? 1 : 0) << "\n";
                        }
                    }
                    if (std::holds_alternative<doc::GeomText>(g.data))
                        for (const auto& d :scene_edit::diff_geometries(scene_edit::default_text_geometry(scene_edit::SceneConfig::from_viz_cfg(cfg_text)), g, limit)) std::cout << "    TEXT " << d << "\n";
                    else if (g.geom) {
                        std::cout << "    EV_GEOM fixed " << int(g.geom->fixed_x.byte) << int(g.geom->fixed_y.byte) << int(g.geom->fixed_z.byte) << " textures " << g.geom->texture.size() << " outline " << g.geom->outline.size()
                                  << " standard " << g.geom->standard.size() << " imported " << (g.geom->imported ? 1 : 0) << " bounds " << (g.geom->bounds ? 1 : 0) << "\n";
                        for (const auto& [idx, sg] : g.geom->standard) {
                            std::cout << "      standard[" << idx << "] mode " << int(sg.draw_mode) << " normal " << sg.normal[0] << "," << sg.normal[1] << "," << sg.normal[2] << " data";
                            for (float f : sg.data) std::cout << " " << f;
                            std::cout << "\n";
                        }
                        if (g.geom->bounds) std::cout << "      bounds " << g.geom->bounds->first.x << "," << g.geom->bounds->first.y << "," << g.geom->bounds->first.z << " .. " << g.geom->bounds->second.x << "," << g.geom->bounds->second.y << "," << g.geom->bounds->second.z << "\n";
                        std::cout << "    geometry '" << g.name << "' type " << g.type << " detail " << g.detail_setting << " lod " << g.lod_used << " lodscale " << g.lod_scale << " tcs " << g.texcoord_scale << " shading " << g.shading << " angle " << g.shading_angle << " active " << k.geometry->active << "\n";
                    } else
                        std::cout << "    geometry '" << g.name << "' type " << g.type << " detail " << g.detail_setting << " lod " << g.lod_used << " shading " << g.shading << " angle " << g.shading_angle << " active " << k.geometry->active << "\n";
                }
                describe("position", k.transformation.position.animation);
                describe("rotation", k.transformation.rotation.animation);
                describe("scaling", k.transformation.scaling.animation);
                if (k.animation) std::cout << "    AN_CONTAINER offset " << k.animation->offset << " active-channel keys " << k.animation->active.keys.size() << " director " << (k.director ? *k.director : "-") << "\n";
                if (k.alpha) describe("alpha", k.alpha->object.animation);
                if (k.key) describe("key", k.key->object.animation);
                if (k.texture) describe("texture", k.texture->object.animation);
                if (k.expert) describe("expert", k.expert->object.animation);
                if (k.window_mask) describe("window_mask", k.window_mask->object.animation);
                if (std::holds_alternative<doc::MaterialDoc>(k.material)) {
                    const auto& m = std::get<doc::MaterialDoc>(k.material);
                    const auto v3 = [](const doc::Vec3& v) { return "(" + std::to_string(v.x) + "," + std::to_string(v.y) + "," + std::to_string(v.z) + ")"; };
                    std::cout << "    material amb" << v3(m.ambient) << " dif" << v3(m.diffuse) << " spe" << v3(m.specular) << " emi" << v3(m.emission) << " col" << v3(m.color)
                              << " shin " << m.shininess << " alpha " << m.alpha << " enl " << int(m.enlighted.byte) << "\n";
                    describe("material", m.animation);
                }
                walk(nodes[i].children, path);
            }
        };
        walk(scene.tree.roots, "");
        scene.tree.roots.clear();
        for (const auto& d : scene_edit::diff_documents(defaults, scene, limit)) std::cout << d << "\n";
        for (const auto& d : scene.stage.directors) {
            std::cout << "director '" << d.name << "' offset " << d.offset << " scale " << d.scale << " open " << int(d.open.byte) << " auto " << int(d.auto_start.byte) << " events:";
            for (const auto& k : d.events.keys) std::cout << " (t " << k.time << " '" << k.name << "' v " << k.value[0] << " dir " << k.direction << " pause " << k.pause_length << ")";
            std::cout << " actions " << d.actions.size() << "\n";
        }
        if (scene.function) {
            for (const auto& fp : scene.function->plugins) {
                std::cout << "scene function plugin " << (fp.plugin ? fp.plugin->name : "<none>") << " active=" << (fp.plugin && fp.plugin->active ? int(fp.plugin->active->byte) : -1) << "\n";
                if (fp.plugin)
                    for (const auto& p : fp.plugin->parameters)
                    {
                        std::cout << "    param '" << p.name << "' type " << p.type << " scalar 0x" << std::hex << p.scalar << std::dec << " text '" << p.text << "'\n";
                        if (p.type == 25) {
                            std::cout << "      resources (count " << p.resource_count << "):";
                            for (const auto& r : p.resources) std::cout << " '" << r << "'";
                            std::cout << "\n";
                        }
                    }
            }
        }
        return 0;
    }
    const std::size_t limit = argc > 3 ? std::stoul(argv[3]) : 400;
    for (const auto& d : scene_edit::diff_documents(load(argv[1]).scene, load(argv[2]).scene, limit)) std::cout << d << "\n";
    return 0;
}
