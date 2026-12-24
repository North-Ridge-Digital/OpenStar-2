// Property test over a whole unit: for every scene a SceneEditor wraps the loaded document (SceneEditor::from_document), random edit / undo / redo sequences run on it
// (tests/scene_edit_property.hpp), and undo-all must give back the editor's starting bytes exactly. Also counts how many scenes the editor re-writes byte-identically
// to the original payload before any edit (same-version scenes; an older scene gets the Targa / CGP blocks the engine creates on load, docs/SCENE_SAVE_EVIDENCE.md).
//
//   scene_edit_property <scene-root> --cfg <VIZ.cfg> [--seeds N] [--steps K] [--limit N] [--only substring] [--out <file>]
// Inputs are read-only.
#include "../scene_edit_property.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace fs = std::filesystem;
using namespace videlicet;

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: scene_edit_property <scene-root> --cfg <VIZ.cfg> [--seeds N] [--steps K] [--limit N] [--only substring] [--out <file>]\n";
        return 2;
    }
    fs::path root = argv[1], cfg_path, out_path;
    int seeds = 3, steps = 40;
    std::size_t limit = 0;
    std::string only;
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--cfg" && i + 1 < argc) cfg_path = argv[++i];
        else if (a == "--seeds" && i + 1 < argc) seeds = std::stoi(argv[++i]);
        else if (a == "--steps" && i + 1 < argc) steps = std::stoi(argv[++i]);
        else if (a == "--limit" && i + 1 < argc) limit = std::stoul(argv[++i]);
        else if (a == "--only" && i + 1 < argc) only = argv[++i];
        else if (a == "--out" && i + 1 < argc) out_path = argv[++i];
    }
    std::ifstream cfg_in(cfg_path, std::ios::binary);
    const std::string cfg_text((std::istreambuf_iterator<char>(cfg_in)), {});
    const auto config = scene_edit::SceneConfig::from_viz_cfg(cfg_text);
    int scenes = 0, baseline_same = 0, runs = 0, failures = 0, load_errors = 0;
    long long transactions = 0, changed = 0, rejected = 0;
    std::ofstream out;
    if (!out_path.empty()) out.open(out_path);
    for (const auto& e : fs::recursive_directory_iterator(root)) {
        if (!e.is_regular_file() || e.path().extension() != ".peak") continue;
        const std::string rel = fs::relative(e.path(), root).generic_string();
        if (!only.empty() && rel.find(only) == std::string::npos) continue;
        if (limit && static_cast<std::size_t>(scenes) >= limit) break;
        std::ifstream in(e.path(), std::ios::binary);
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        const std::string location = rel.substr(0, rel.size() - 5);
        try {
            const auto loaded = scene_save::load_scene_file(bytes);
            auto editor = scene_edit::SceneEditor::from_document(loaded.scene, config, location);
            ++scenes;
            if (editor.payload() == peak::load(bytes).payload) ++baseline_same;
            for (int s = 1; s <= seeds; ++s) {
                ++runs;
                try {
                    const auto st = scene_edit_property::run_property(static_cast<unsigned>(s * 7919 + scenes), steps, editor, "SCENE*" + location);
                    transactions += st.transactions;
                    changed += st.changed;
                    rejected += st.rejected;
                } catch (const std::exception& ex) {
                    ++failures;
                    const std::string msg = rel + ": " + ex.what();
                    std::cout << "FAIL " << msg << "\n";
                    if (out) out << "FAIL " << msg << "\n";
                }
            }
        } catch (const std::exception& ex) {
            ++load_errors;
            std::cout << "LOAD ERROR " << rel << ": " << ex.what() << "\n";
        }
        if (scenes % 25 == 0) std::cerr << scenes << " scenes\n";
    }
    std::ostringstream summary;
    summary << "scenes " << scenes << ", editor payload equals the original payload before any edit: " << baseline_same << ", property runs " << runs << " (" << steps
            << " transactions each, undo/redo walks inside), failures " << failures << ", load errors " << load_errors << "; of " << transactions << " transactions " << changed
            << " changed the document (" << (transactions ? 100 * changed / transactions : 0) << "%), " << rejected << " were rejected\n";
    std::cout << summary.str();
    if (out) out << summary.str();
    return failures == 0 ? 0 : 1;
}
