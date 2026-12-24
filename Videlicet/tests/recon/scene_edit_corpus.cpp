// Builds every scene of a unit from nothing (generated native edit script, see scene_edit_build.cpp) and measures how many come out byte-identical.
//
//   scene_edit_corpus <scene-root> --cfg <VIZ.cfg> --out <dir> --label NAME [--only substring] [--limit N]
//
// Output: <dir>/<label>.csv (scene, commands, unreproduced notes, identical, differing field count, first differing paths), <dir>/<label>.summary.txt (counts and
// the residual field paths with the number of scenes that show them). Inputs are read-only.
#include "scene_edit_proof.hpp"

#include <algorithm>
#include <iostream>
#include <map>
#include <cstdlib>
#include <cstring>
#include <regex>

using namespace videlicet;

namespace {
std::string normalize(const std::string& line) {
    const auto colon = line.find(": ");
    std::string path = colon == std::string::npos ? line : line.substr(0, colon);
    static const std::regex idx(R"(\[\d+\])");
    static const std::regex chain(R"((\.children\.\[\*\])+)");  // depth of the container in the tree does not matter for the classification
    return std::regex_replace(std::regex_replace(path, idx, "[*]"), chain, ".children[*]+");
}
// Differences that are not reachable by an edit command, with the reason (docs/SCENE_EDIT_EVIDENCE.md, "Residue classes")
const char* residue_class(const std::string& normalized, const std::string& line) {
    const auto ends = [&](const char* tail) { return normalized.size() >= std::strlen(tail) && normalized.compare(normalized.size() - std::strlen(tail), std::strlen(tail), tail) == 0; };
    if (ends(".clock_loop")) {
        // the original value ("<n>b -> <m>b"): 0 and 1 are reachable by CLOCK*LOOP SET, any other byte is the constructor's uninitialised bool
        const auto colon = line.find(": ");
        const int original = colon == std::string::npos ? -1 : std::atoi(line.c_str() + colon + 2);
        if (original != 0 && original != 1) return "uninitialised bool byte of GEOM_TEXT (clock_loop not 0 or 1)";
        return "";
    }
    if (ends(".resources") || ends(".resource_count")) return "plugin-maintained file list (I2SceneExport Files, written by the plugin on save)";
    return "";
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: scene_edit_corpus <scene-root> --cfg <VIZ.cfg> --out <dir> --label NAME [--only substring] [--limit N] [--scratch-image <pool image location>]\n";
        return 2;
    }
    proof::fs::path root = argv[1], cfg_path, out_dir;
    std::string label = "corpus", only, scratch_image;
    std::size_t limit = 0;
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--cfg" && i + 1 < argc) cfg_path = argv[++i];
        else if (a == "--out" && i + 1 < argc) out_dir = argv[++i];
        else if (a == "--label" && i + 1 < argc) label = argv[++i];
        else if (a == "--only" && i + 1 < argc) only = argv[++i];
        else if (a == "--scratch-image" && i + 1 < argc) scratch_image = argv[++i];
        else if (a == "--limit" && i + 1 < argc) limit = std::stoul(argv[++i]);
    }
    proof::fs::create_directories(out_dir);
    const auto config = scene_edit::SceneConfig::from_viz_cfg(proof::read_text(cfg_path));
    const auto catalog = proof::corpus_catalog_of({root});
    std::ofstream csv(out_dir / (label + ".csv"));
    csv << "scene\tcommands\tunreproduced\tidentical\tdiff_fields\tfirst_diffs\tfirst_unreproduced\terror\tpaths\n";
    std::map<std::string, int> residual, unrep_kinds;
    int total = 0, identical = 0, errors = 0, identical_modulo_residue = 0, patched_identical = 0;
    std::vector<std::string> identical_scenes, residue_scenes;
    for (const auto& e : proof::fs::recursive_directory_iterator(root)) {
        if (!e.is_regular_file() || e.path().extension() != ".peak") continue;
        const std::string rel = proof::fs::relative(e.path(), root).generic_string();
        if (!only.empty() && rel.find(only) == std::string::npos) continue;
        if (limit && static_cast<std::size_t>(total) >= limit) break;
        ++total;
        std::string loc = rel.substr(0, rel.size() - 5);  // without .peak
        const auto o = proof::build_scene(proof::read_file(e.path()), config, loc, catalog, 60, scratch_image);
        if (!o.error.empty()) {
            ++errors;
            csv << rel << "\t0\t0\t0\t0\t\t\t" << o.error << "\n";
            continue;
        }
        if (o.identical_after_residue_patch && !o.identical) ++patched_identical;
        if (o.identical) {
            ++identical;
            identical_scenes.push_back(rel + "\t" + std::to_string(o.built_file.size()) + "\t" + std::to_string(o.commands.size()));
        }
        std::map<std::string, int> seen;
        bool only_residue = !o.identical;
        for (const auto& d : o.diffs) {
            const std::string n = normalize(d);
            ++seen[n];
            if (!*residue_class(n, d)) only_residue = false;
        }
        if (only_residue && o.unreproduced.empty() == false) {
            // commands that were not reproduced are not residue: the scene is not counted
            bool real = false;
            for (const auto& u : o.unreproduced)
                real = true;
            if (real) only_residue = false;
        }
        if (o.diffs.size() >= 60) only_residue = false;  // the tool lists at most 60 differences: a longer list is not proven to be residue only
        if (only_residue && !o.identical_after_residue_patch) only_residue = false;  // the claim is byte evidence: the writer must reproduce the file after the residue is copied
        if (only_residue) {
            ++identical_modulo_residue;
            residue_scenes.push_back(rel + "\t" + std::to_string(o.commands.size()) + "\t" + std::to_string(o.diffs.size()));
        }
        for (const auto& [k, n] : seen) ++residual[k];
        for (const auto& u : o.unreproduced) {
            const auto colon = u.find(": ");
            ++unrep_kinds[colon == std::string::npos ? u : u.substr(colon + 2, std::min<std::size_t>(70, u.size() - colon - 2))];
        }
        csv << rel << "\t" << o.commands.size() << "\t" << o.unreproduced.size() << "\t" << (o.identical ? 1 : 0) << "\t" << o.diffs.size() << "\t"
            << (o.diffs.empty() ? "" : o.diffs.front()) << "\t" << (o.unreproduced.empty() ? "" : o.unreproduced.front()) << "\t\t";
        {
            std::string joined;
            for (const auto& [k, n] : seen) joined += (joined.empty() ? "" : "|") + k;
            csv << joined << "\n";
        }
        if (total % 25 == 0) std::cerr << total << " scenes\n";
    }
    std::ofstream summary(out_dir / (label + ".summary.txt"));
    summary << "scenes " << total << ", byte-identical " << identical << ", identical except classified residue " << identical_modulo_residue << " (byte-identical after copying the residue fields: " << patched_identical << "), errors " << errors << "\n\nresidual field paths (scenes showing them):\n";
    std::vector<std::pair<std::string, int>> sorted(residual.begin(), residual.end());
    std::sort(sorted.begin(), sorted.end(), [](auto& a, auto& b) { return a.second > b.second; });
    for (const auto& [k, n] : sorted) summary << n << "\t" << k << "\n";
    summary << "\nnot reproduced notes (occurrences):\n";
    std::vector<std::pair<std::string, int>> un(unrep_kinds.begin(), unrep_kinds.end());
    std::sort(un.begin(), un.end(), [](auto& a, auto& b) { return a.second > b.second; });
    for (const auto& [k, n] : un) summary << n << "\t" << k << "\n";
    summary << "\nidentical except classified residue (path, commands, residue fields):\n";
    for (const auto& s : residue_scenes) summary << s << "\n";
    summary << "\nidentical scenes (path, bytes, commands):\n";
    for (const auto& s : identical_scenes) summary << s << "\n";
    std::cout << "scenes " << total << ", byte-identical " << identical << ", identical except classified residue " << identical_modulo_residue << " (byte-identical after copying the residue fields: " << patched_identical << "), errors " << errors << "\n";
    return 0;
}
