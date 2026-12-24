// A4b evidence: does Rendercamera::Update_Direction 0061E9B0 (as reconstructed in src/scene_edit/camera_light_ops.cpp) reproduce the saved camera direction (D08) of the corpus?
// For every scene and camera the tool re-applies the camera's own pan through the command `SCENE*<s>*CAMERA<n>*PAN SET <pan>` and compares the direction vector bits before
// and after. Same bits = the engine that wrote the file computed the direction the same way. Prints per scene class counts and the first differences.
// Usage: camera_direction_check <VIZ.cfg of the unit> <scene root> [limit of printed differences]
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>

using namespace videlicet;
namespace fs = std::filesystem;

namespace {
std::uint32_t bits(float v) {
    std::uint32_t b;
    std::memcpy(&b, &v, 4);
    return b;
}
std::string num(float v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.9g", static_cast<double>(v));
    return buf;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: camera_direction_check <VIZ.cfg> <scene root> [limit]\n";
        return 2;
    }
    std::ifstream cfg_in(argv[1], std::ios::binary);
    const std::string cfg_text((std::istreambuf_iterator<char>(cfg_in)), {});
    auto config = scene_edit::SceneConfig::from_viz_cfg(cfg_text);
    config.output_size_x = 1920;
    config.output_size_y = 1080;
    const int limit = argc > 3 ? std::atoi(argv[3]) : 10;
    std::vector<fs::path> files;
    for (fs::recursive_directory_iterator it(argv[2], fs::directory_options::skip_permission_denied), end; it != end; ++it)
        if (it->is_regular_file() && it->path().extension() == ".peak") files.push_back(it->path());
    std::sort(files.begin(), files.end());
    std::size_t cameras = 0, turned = 0, same = 0, different = 0, with_center = 0, center_same = 0, center_different = 0;
    int printed = 0;
    for (const auto& file : files) {
        try {
            std::ifstream in(file, std::ios::binary);
            const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
            auto loaded = scene_save::load_scene_file(bytes);
            const std::string location = "x";
            auto editor = scene_edit::SceneEditor::from_document(loaded.scene, config, location);
            for (std::size_t i = 0; i < loaded.scene.cameras.size(); ++i) {
                const auto& c = loaded.scene.cameras[i];
                ++cameras;
                const std::string base = "SCENE*" + location + "*CAMERA" + std::to_string(i + 1);
                const bool is_turned = c.pan != 0 || c.tilt != 0;
                turned += is_turned;
                editor.execute(base + "*PAN SET " + num(c.pan));
                const auto& d = editor.document().cameras[i].direction.pos;
                const auto& o = c.direction.pos;
                const bool equal = bits(d.x) == bits(o.x) && bits(d.y) == bits(o.y) && bits(d.z) == bits(o.z);
                (equal ? same : different) += 1;
                if (!equal && printed < limit) {
                    ++printed;
                    std::printf("DIFF %s camera %zu pan %s tilt %s: stored %s %s %s, computed %s %s %s\n", file.string().c_str(), i + 1, num(c.pan).c_str(), num(c.tilt).c_str(), num(o.x).c_str(),
                                num(o.y).c_str(), num(o.z).c_str(), num(d.x).c_str(), num(d.y).c_str(), num(d.z).c_str());
                }
                // the centre shift round trip: SET CENTER_SHIFT_X to the stored percent gives back the stored percent
                if (c.cx_percent != 0 || c.cy_percent != 0) {
                    ++with_center;
                    editor.execute(base + "*CENTER_SHIFT_X SET " + num(c.cx_percent));
                    editor.execute(base + "*CENTER_SHIFT_Y SET " + num(c.cy_percent));
                    const auto& after = editor.document().cameras[i];
                    (bits(after.cx_percent) == bits(c.cx_percent) && bits(after.cy_percent) == bits(c.cy_percent) ? center_same : center_different) += 1;
                }
            }
        } catch (const std::exception& e) {
            std::fprintf(stderr, "%s: %s\n", file.string().c_str(), e.what());
        }
    }
    std::printf("scenes %zu, cameras %zu (pan or tilt non-zero: %zu); direction unchanged by PAN SET <own pan>: %zu, changed: %zu; centre shift cameras %zu: round trip same %zu, different %zu\n",
                files.size(), cameras, turned, same, different, with_center, center_same, center_different);
    return 0;
}
