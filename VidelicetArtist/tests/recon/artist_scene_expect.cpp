// Reads a scene file with the A1 parser (scene_save::load_scene_file) and prints, one line per container in tree order, the values the Artist UI's editors show:
// path (1-based sibling positions "1/2/1"), name, active, locked, position, rotation, scaling, alpha ("-" without an ALPHA object). Independent of the engine's command
// handlers: the end-to-end UI harness compares the widgets against these lines. Optional second argument: write the scene again with the A1 writer (no edits) to a file.
// Usage: artist_scene_expect <scene.peak> [rewrite-output.peak]       (read-only on the input)
#include "videlicet/scene_save.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace videlicet;

namespace {

void print_nodes(const std::vector<doc::ContainerNode>& list, const std::string& prefix) {
    for (std::size_t i = 0; i < list.size(); ++i) {
        const auto& c = list[i].container;
        const std::string path = prefix + (prefix.empty() ? "" : "/") + std::to_string(i + 1);
        char alpha[32] = "-";
        if (c.alpha) std::snprintf(alpha, sizeof alpha, "%f", static_cast<double>(c.alpha->object.alpha));
        std::printf("%s\t%s\t%u\t%u\t%f %f %f\t%f %f %f\t%f %f %f\t%s\n", path.c_str(), c.name.c_str(), c.active, c.locked, static_cast<double>(c.transformation.position.pos.x),
                    static_cast<double>(c.transformation.position.pos.y), static_cast<double>(c.transformation.position.pos.z), static_cast<double>(c.transformation.rotation.rot.x),
                    static_cast<double>(c.transformation.rotation.rot.y), static_cast<double>(c.transformation.rotation.rot.z), static_cast<double>(c.transformation.scaling.scale.x),
                    static_cast<double>(c.transformation.scaling.scale.y), static_cast<double>(c.transformation.scaling.scale.z), alpha);
        print_nodes(list[i].children, path);
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: artist_scene_expect <scene.peak> [rewrite-output.peak]\n";
        return 2;
    }
    std::ifstream in(argv[1], std::ios::binary);
    if (!in) {
        std::cerr << "cannot read " << argv[1] << "\n";
        return 2;
    }
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    const auto loaded = scene_save::load_scene_file(bytes);
    print_nodes(loaded.scene.tree.roots, "");
    if (argc > 2) scene_save::save_scene_file(argv[2], loaded.scene, loaded.header);
    return 0;
}
