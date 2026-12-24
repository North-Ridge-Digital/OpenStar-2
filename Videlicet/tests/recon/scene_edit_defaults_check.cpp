// Checks the native constructor defaults (scene_edit::default_scene / default_container) against a corpus: for every scene, the non-tree part of the document is compared
// with default_scene(config of the unit), and the table below counts, per field path, how many scenes differ. A field that no corpus scene changes but that
// differs from the default would be a wrong default; a field every scene shares but that differs from the default needs an explanation (something sets it on save).
// Usage: scene_edit_defaults_check <scene-root> <VIZ.cfg> [--containers]      (read-only)
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <regex>
#include <sstream>

namespace fs = std::filesystem;
using namespace videlicet;

namespace {
std::string normalize(const std::string& line) {
    // path before ':' with [n] indices replaced by [*]
    const auto colon = line.find(": ");
    std::string path = colon == std::string::npos ? line : line.substr(0, colon);
    static const std::regex idx(R"(\[\d+\])");
    return std::regex_replace(path, idx, "[*]");
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: scene_edit_defaults_check <scene-root> <VIZ.cfg> [--containers]\n";
        return 2;
    }
    std::ifstream cfg_in(argv[2]);
    const std::string cfg_text((std::istreambuf_iterator<char>(cfg_in)), {});
    const auto config = scene_edit::SceneConfig::from_viz_cfg(cfg_text);
    const auto defaults = scene_edit::default_scene(config);
    const bool containers = argc > 3 && std::string(argv[3]) == "--containers";
    const auto def_container = scene_edit::default_container(config);
    struct Row {
        int scenes = 0;
        std::string example, detail;
    };
    std::map<std::string, Row> rows;
    int total = 0;
    for (const auto& entry : fs::recursive_directory_iterator(argv[1])) {
        if (!entry.is_regular_file() || entry.path().extension() != ".peak") continue;
        std::ifstream in(entry.path(), std::ios::binary);
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        try {
            auto loaded = scene_save::load_scene_file(bytes);
            ++total;
            auto scene = loaded.scene;
            // compare against the defaults with the tree removed
            std::vector<std::string> diffs;
            if (containers) {
                std::function<void(const std::vector<doc::ContainerNode>&)> walk = [&](const std::vector<doc::ContainerNode>& nodes) {
                    for (const auto& n : nodes) {
                        for (auto& d : scene_edit::diff_containers(def_container, n.container, 4000)) diffs.push_back(d);
                        walk(n.children);
                    }
                };
                walk(scene.tree.roots);
            } else {
                scene.tree.roots.clear();
                diffs = scene_edit::diff_documents(defaults, scene, 4000);
            }
            std::map<std::string, std::string> seen;
            for (const auto& d : diffs) {
                const auto key = normalize(d);
                if (seen.emplace(key, d).second) {
                    auto& r = rows[key];
                    ++r.scenes;
                    if (r.example.empty()) {
                        r.example = fs::relative(entry.path(), argv[1]).generic_string();
                        r.detail = d;
                    }
                }
            }
        } catch (const std::exception& e) {
            std::cerr << entry.path().generic_string() << ": " << e.what() << "\n";
        }
    }
    std::cout << "scenes " << total << "\n";
    std::vector<std::pair<std::string, Row>> sorted(rows.begin(), rows.end());
    std::sort(sorted.begin(), sorted.end(), [](auto& a, auto& b) { return a.second.scenes > b.second.scenes; });
    for (const auto& [path, r] : sorted) std::cout << r.scenes << "\t" << path << "\t" << r.detail << "\t(" << r.example << ")\n";
    return 0;
}
