// Proof tool of phase A2: builds a corpus scene from nothing with native edit commands and compares the saved result with the original file.
//
//   scene_edit_build <original.peak> --cfg <VIZ.cfg> --location <scene location> --out <dir> [--label NAME] [--corpus <scene-root>]...
//
// 1. The original is loaded with the document codec.
// 2. generate_script() writes the commands that rebuild it from SceneEditor::new_scene (the script is generated from the document; every line is a command the
//    engine's dispatcher accepts, except `ANIMATION CREATE`, which is this editor's name for the internal CONTAINER::Create_animation call; a line that our
//    implementation rejects is reported, not kept).
// 3. The script is run again from its text on a fresh editor (the check does not trust the generator's own run), the payload is written with the A1 writer and wrapped
//    with the ORIGINAL file header (compression level and the two stack-residue flag bytes are taken from the original, never invented).
// 4. Byte comparison with the original. If they differ, both payloads are parsed and the field level differences are listed; what is not an edit-reachable field
//    stays visible as a difference.
// Plugin parameter schemas (names, types, order, defaults) are the one input the document layer cannot derive: they come from `--corpus` (most frequent value per
// parameter over the given roots) and are then restricted to the parameters the original scene's own plugin record carries.
#include "scene_edit_proof.hpp"

#include <iostream>

using namespace videlicet;

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: scene_edit_build <original.peak> --cfg <VIZ.cfg> --location <loc> --out <dir> [--label NAME] [--corpus <root>]...\n";
        return 2;
    }
    proof::fs::path original = argv[1], cfg_path, out_dir;
    std::string location, label, scratch_image;
    std::vector<proof::fs::path> corpus;
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--cfg" && i + 1 < argc) cfg_path = argv[++i];
        else if (a == "--location" && i + 1 < argc) location = argv[++i];
        else if (a == "--out" && i + 1 < argc) out_dir = argv[++i];
        else if (a == "--label" && i + 1 < argc) label = argv[++i];
        else if (a == "--scratch-image" && i + 1 < argc) scratch_image = argv[++i];
        else if (a == "--corpus" && i + 1 < argc) corpus.emplace_back(argv[++i]);
    }
    if (label.empty()) label = original.stem().string();
    proof::fs::create_directories(out_dir);
    const auto config = scene_edit::SceneConfig::from_viz_cfg(proof::read_text(cfg_path));
    const auto orig_bytes = proof::read_file(original);
    const auto catalog = proof::corpus_catalog_of(corpus);
    const auto o = proof::build_scene(orig_bytes, config, location, catalog, 400, scratch_image);
    if (!o.error.empty()) {
        std::cout << label << ": ERROR " << o.error << "\n";
        return 3;
    }
    std::ofstream(out_dir / (label + ".edit"), std::ios::binary) << o.script;
    std::ofstream(out_dir / (label + ".catalog.txt"), std::ios::binary) << o.catalog_text;
    std::ofstream(out_dir / (label + ".built.peak"), std::ios::binary).write(reinterpret_cast<const char*>(o.built_file.data()), static_cast<std::streamsize>(o.built_file.size()));
    std::cout << label << ": " << o.commands.size() << " commands, " << o.unreproduced.size() << " not reproduced\n";
    for (const auto& u : o.unreproduced) std::cout << "  NOT REPRODUCED: " << u << "\n";
    std::cout << label << ": payload sha256 " << o.payload_sha256 << "\n";
    std::cout << label << ": built " << o.built_file.size() << " bytes, original " << orig_bytes.size() << " bytes: " << (o.identical ? "BYTE-IDENTICAL" : "DIFFERENT") << "\n";
    if (!o.identical) {
        std::cout << "  " << o.diffs.size() << " field differences (original -> built):\n";
        for (const auto& d : o.diffs) std::cout << "    " << d << "\n";
        std::cout << "  after copying the classified residue fields (clock_loop bytes, plugin-maintained resource lists) from the original: " << (o.identical_after_residue_patch ? "BYTE-IDENTICAL" : "still different") << "\n";
        std::cout << "  payload " << o.built_payload << " vs " << o.original_payload << " bytes, first byte difference at " << o.first_payload_difference << "\n";
    }
    return o.identical ? 0 : 1;
}
