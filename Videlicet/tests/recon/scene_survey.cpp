// Per-scene feature counts over a corpus (document codec, read-only): picks simple scenes of different kinds for the A2 edit proofs.
// Usage: scene_survey <scene-root>   -> tab separated: scene, bytes, containers, text, plugin geometry, texture, material inline, material ref,
//        function plugins, container animation blocks, keys, director count, director events, other geometry
#include "videlicet/scene_save.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace videlicet;

namespace {
struct Counts {
    std::string gnames, fnames;
    int containers = 0, text = 0, plugin_geom = 0, other_geom = 0, geom_ref = 0, texture = 0, mat_inline = 0, mat_ref = 0, functions = 0, anim = 0, keys = 0,
        group_tree = 0, alpha = 0, key_rec = 0, expert = 0, kpos = 0, krot = 0, kscale = 0, kother = 0;
};

int count_keys(const doc::AnimGroup& g) {
    int n = 0;
    for (const auto& c : g.channels) n += int(c.keys.size());
    return n;
}

void walk(const std::vector<doc::ContainerNode>& nodes, Counts& c) {
    for (const auto& n : nodes) {
        const auto& k = n.container;
        ++c.containers;
        if (k.geometry) {
            if (std::holds_alternative<std::string>(k.geometry->object)) ++c.geom_ref;
            else {
                const auto& g = std::get<doc::GeometryDoc>(k.geometry->object);
                if (std::holds_alternative<doc::GeomText>(g.data)) ++c.text;
                else if (std::holds_alternative<doc::GeomPlugin>(g.data)) {
                    ++c.plugin_geom;
                    const auto& gp = std::get<doc::GeomPlugin>(g.data);
                    c.gnames += (gp.plugin ? gp.plugin->name : std::string("?")) + ",";
                }
                else ++c.other_geom;
                if (!g.tree.empty()) ++c.group_tree;
            }
        }
        if (k.texture) ++c.texture;
        if (k.alpha) ++c.alpha;
        if (k.key) ++c.key_rec;
        if (k.expert) ++c.expert;
        if (std::holds_alternative<doc::MaterialDoc>(k.material)) ++c.mat_inline;
        if (std::holds_alternative<std::string>(k.material)) ++c.mat_ref;
        if (k.function) {
            c.functions += int(k.function->plugins.size());
            for (const auto& fp : k.function->plugins) c.fnames += (fp.plugin ? fp.plugin->name : std::string("?")) + ",";
        }
        if (k.animation) ++c.anim;
        if (k.transformation.position.animation) c.kpos += count_keys(*k.transformation.position.animation);
        if (k.transformation.rotation.animation) c.krot += count_keys(*k.transformation.rotation.animation);
        if (k.transformation.scaling.animation) c.kscale += count_keys(*k.transformation.scaling.animation);
        if (k.alpha && k.alpha->object.animation) c.kother += count_keys(*k.alpha->object.animation);
        if (k.key && k.key->object.animation) c.kother += count_keys(*k.key->object.animation);
        if (k.texture && k.texture->object.animation) c.kother += count_keys(*k.texture->object.animation);
        if (k.expert && k.expert->object.animation) c.kother += count_keys(*k.expert->object.animation);
        if (k.window_mask && k.window_mask->object.animation) c.kother += count_keys(*k.window_mask->object.animation);
        if (std::holds_alternative<doc::MaterialDoc>(k.material) && std::get<doc::MaterialDoc>(k.material).animation) c.kother += count_keys(*std::get<doc::MaterialDoc>(k.material).animation);
        if (k.function)
            for (const auto& fp : k.function->plugins)
                if (fp.animation) for (const auto& nc : fp.animation->channels) c.kother += int(nc.channel.keys.size());
        walk(n.children, c);
    }
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    const fs::path root = argv[1];
    for (const auto& entry : fs::recursive_directory_iterator(root)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".peak") continue;
        std::ifstream in(entry.path(), std::ios::binary);
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        try {
            const auto loaded = scene_save::load_scene_file(bytes);
            Counts c;
            walk(loaded.scene.tree.roots, c);
            std::size_t events = 0;
            for (const auto& d : loaded.scene.stage.directors) events += d.events.keys.size();
            std::cout << fs::relative(entry.path(), root).generic_string() << '\t' << bytes.size() << '\t' << c.containers << '\t' << c.text << '\t' << c.plugin_geom
                      << '\t' << c.texture << '\t' << c.mat_inline << '\t' << c.mat_ref << '\t' << c.functions << '\t' << c.anim << '\t' << c.keys << '\t'
                      << loaded.scene.stage.directors.size() << '\t' << events << '\t' << c.other_geom << '\t' << c.geom_ref << '\t' << c.group_tree << '\t'
                      << c.alpha << '\t' << c.key_rec << '\t' << c.expert << '\t' << c.gnames << '\t' << c.fnames << '\t' << c.kpos << '\t' << c.krot << '\t' << c.kscale << '\t' << c.kother << '\n';
        } catch (const std::exception& e) {
            std::cerr << entry.path().generic_string() << ": " << e.what() << "\n";
        }
    }
    return 0;
}
