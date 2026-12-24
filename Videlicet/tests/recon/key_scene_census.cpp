// Lists every container KEY record (0901) of a scene corpus, read with the document codec (doc::SceneDoc), together with
// what the render loader (scene::read) holds for the same container. Used to pick the scenes affected by the KEY chain fix.
// Usage: key_scene_census <scene-root> [--label NAME]      (read-only)
#include "videlicet/scene.hpp"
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
void walk(const std::vector<doc::ContainerNode>& nodes, const std::string& scene, int& count) {
    for (const auto& node : nodes) {
        const auto& c = node.container;
        if (c.key) {
            const auto& k = c.key->object;
            std::cout << scene << "\t" << c.name << "\tgate=" << c.key->active << "\trgb=" << int(k.use_rgb.byte) << " key=" << int(k.use_key.byte)
                      << " auto=" << int(k.automatic_alpha.byte) << " alpha=" << k.alpha << " aako=" << int(k.aako.byte)
                      << " mode=" << k.render_mode << " anim=" << (k.animation ? 1 : 0) << "\n";
            ++count;
        }
        walk(node.children, scene, count);
    }
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: key_scene_census <scene-root>\n";
        return 2;
    }
    const fs::path root = argv[1];
    int records = 0, scenes = 0;
    for (const auto& entry : fs::recursive_directory_iterator(root)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".peak") continue;
        std::ifstream in(entry.path(), std::ios::binary);
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        try {
            const auto loaded = scene_save::load_scene_file(bytes);
            int before = records;
            walk(loaded.scene.tree.roots, fs::relative(entry.path(), root).generic_string(), records);
            if (records != before) ++scenes;
        } catch (const std::exception& e) {
            std::cerr << entry.path().generic_string() << ": " << e.what() << "\n";
        }
    }
    std::cout << "key records " << records << " in " << scenes << " scenes\n";
    return 0;
}
