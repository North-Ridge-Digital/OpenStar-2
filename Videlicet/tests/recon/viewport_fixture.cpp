// Writes the scene of the viewport tests: the native new scene plus an edit script (tests/scene_edit/viewport_boxes.edit), saved as a Peak_Scene file.
//   viewport_fixture <VIZ.cfg> <catalog.txt> <script> <scene location> <out.peak>
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>

using namespace videlicet;

static std::string read_text(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), {});
}

int main(int argc, char** argv) {
    if (argc != 6) {
        std::cerr << "usage: viewport_fixture <VIZ.cfg> <catalog.txt> <script> <scene location> <out.peak>\n";
        return 2;
    }
    auto editor = scene_edit::SceneEditor::new_scene(scene_edit::SceneConfig::from_viz_cfg(read_text(argv[1])), argv[4]);
    editor.set_plugin_catalog(scene_edit::read_catalog(read_text(argv[2])));
    std::istringstream script(read_text(argv[3]));
    for (std::string line; std::getline(script, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        try {
            editor.execute(line);
        } catch (const std::exception& e) {
            std::cerr << "rejected: " << line << ": " << e.what() << "\n";
            return 1;
        }
    }
    scene_save::save_scene_file(argv[5], editor.document(), scene_edit::scene_file_header(1, 0));
    return 0;
}
