// Which function plugin parameters carry keyframes in a unit? Prints, over all scenes, "plugin / parameter / channel kind" with the number of channels and keys.
// Read-only. Usage: scene_func_anim_census <scene-root>
#include "videlicet/scene_save.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <string>

namespace fs = std::filesystem;
using namespace videlicet;

namespace {
std::map<std::string, std::pair<int, int>> census;

void walk(const std::vector<doc::ContainerNode>& nodes) {
    for (const auto& n : nodes) {
        if (n.container.function)
            for (const auto& fp : n.container.function->plugins) {
                if (!fp.animation || !fp.plugin) continue;
                for (const auto& nc : fp.animation->channels) {
                    const auto key = fp.plugin->name + " / " + nc.name + " / kind " + std::to_string(static_cast<int>(nc.channel.kind));
                    auto& e = census[key];
                    ++e.first;
                    e.second += static_cast<int>(nc.channel.keys.size());
                }
            }
        walk(n.children);
    }
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    for (const auto& e : fs::recursive_directory_iterator(argv[1])) {
        if (!e.is_regular_file() || e.path().extension() != ".peak") continue;
        std::ifstream in(e.path(), std::ios::binary);
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        try {
            walk(scene_save::load_scene_file(bytes).scene.tree.roots);
        } catch (const std::exception&) {
        }
    }
    for (const auto& [k, v] : census) std::cout << v.first << " channels, " << v.second << " keys\t" << k << "\n";
    return 0;
}
