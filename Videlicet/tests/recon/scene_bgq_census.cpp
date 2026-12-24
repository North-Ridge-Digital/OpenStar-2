// Which scenes carry background_image.quality 3 (the native ctor in this binary sets 1)? Prints one line per scene: quality, targa block, cgp block, header
// fields, alpha_clear_value, and a summary of the combinations. Read-only. Usage: scene_bgq_census <scene-root>
#include "videlicet/scene_save.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <string>

namespace fs = std::filesystem;
using namespace videlicet;

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    std::map<std::string, int> combos;
    for (const auto& e : fs::recursive_directory_iterator(argv[1])) {
        if (!e.is_regular_file() || e.path().extension() != ".peak") continue;
        std::ifstream in(e.path(), std::ios::binary);
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        try {
            const auto loaded = scene_save::load_scene_file(bytes);
            const auto& s = loaded.scene;
            const std::string key = "quality " + std::to_string(s.background_image.quality) + " targa " + (s.targa ? "1" : "0") + " cgp " + (s.cgp ? "1" : "0") + " bg_image_active " +
                                    std::to_string(int(s.background_image_active.byte)) + " alpha_clear " + std::to_string(s.alpha_clear_value) + " layout " + std::to_string(s.layout_type) +
                                    " image " + (std::holds_alternative<std::monostate>(s.background_image.image) ? "none" : "set");
            ++combos[key];
            if (argc > 2) std::cout << fs::relative(e.path(), argv[1]).generic_string() << "\t" << key << "\n";
        } catch (const std::exception&) {
        }
    }
    for (const auto& [k, n] : combos) std::cout << n << "\t" << k << "\n";
    return 0;
}
