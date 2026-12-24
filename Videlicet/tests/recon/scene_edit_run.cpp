// Runs native edit commands on a new scene and prints what the engine would answer: the command line tool of the A2 editor.
//   scene_edit_run <VIZ.cfg> <scene location> <script file | -c "command" ...> [--catalog <file>] [--out <payload.bin>]
// Each line of the script (or each -c argument) is executed in order; the answer, or the error text (UNRECONSTRUCTED marks commands that exist in viz.exe but are
// not reconstructed), is printed after it. The built payload size and SHA-256 are printed at the end; --out writes the payload.
#include "../sha256.hpp"
#include "videlicet/scene_edit.hpp"

#include <fstream>
#include <iostream>
#include <iterator>

using namespace videlicet;

static std::string read_text(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), {});
}

int main(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "usage: scene_edit_run <VIZ.cfg> <scene location> <script file | -c command ...> [--catalog <file>] [--out <payload.bin>]\n";
        return 2;
    }
    std::vector<std::string> lines;
    std::string catalog_path, out_path;
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--catalog" && i + 1 < argc) catalog_path = argv[++i];
        else if (a == "--out" && i + 1 < argc) out_path = argv[++i];
        else if (a == "-c" && i + 1 < argc) lines.push_back(argv[++i]);
        else {
            std::istringstream in(read_text(a));
            for (std::string l; std::getline(in, l);) {
                if (!l.empty() && l.back() == '\r') l.pop_back();
                if (l.empty() || l[0] == '#') continue;
                lines.push_back(scene_edit::script_unescape(l));
            }
        }
    }
    auto ed = scene_edit::SceneEditor::new_scene(scene_edit::SceneConfig::from_viz_cfg(read_text(argv[1])), argv[2]);
    if (!catalog_path.empty()) ed.set_plugin_catalog(scene_edit::read_catalog(read_text(catalog_path)));
    int failed = 0;
    for (const auto& l : lines) {
        std::cout << "> " << l << "\n";
        try {
            const auto answer = ed.execute(l);
            if (!answer.empty()) std::cout << "  " << answer << "\n";
        } catch (const scene_edit::Unreconstructed& e) {
            ++failed;
            std::cout << "  UNRECONSTRUCTED: " << e.what() << "\n";
        } catch (const scene_edit::CommandError& e) {
            ++failed;
            std::cout << "  ERROR: " << e.what() << "\n";
        }
    }
    const auto payload = ed.payload();
    std::cout << payload.size() << " payload bytes, sha256 " << sha256_hex(payload) << ", " << failed << " command(s) rejected\n";
    if (!out_path.empty()) std::ofstream(out_path, std::ios::binary).write(reinterpret_cast<const char*>(payload.data()), static_cast<std::streamsize>(payload.size()));
    return 0;
}
