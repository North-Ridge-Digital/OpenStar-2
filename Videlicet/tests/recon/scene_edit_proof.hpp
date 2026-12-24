#pragma once
// Shared by scene_edit_build (one scene, writes script and files) and scene_edit_corpus (a whole unit, statistics): builds a corpus scene from nothing with native edit
// commands and compares the result with the original file. See scene_edit_build.cpp for the protocol.
#include "../sha256.hpp"
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

namespace proof {

using namespace videlicet;
namespace fs = std::filesystem;

inline std::vector<std::uint8_t> read_file(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)), {});
}
inline std::string read_text(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), {});
}

using Catalog = std::vector<std::pair<std::string, scene_edit::PluginSchema>>;

inline void collect_plugins(const std::vector<doc::ContainerNode>& nodes, std::vector<std::pair<std::string, const doc::PluginRecord*>>& out) {
    for (const auto& n : nodes) {
        if (n.container.function)
            for (const auto& fp : n.container.function->plugins)
                if (fp.plugin) out.emplace_back("FUNCTION", &*fp.plugin);
        if (n.container.geometry && std::holds_alternative<doc::GeometryDoc>(n.container.geometry->object)) {
            const auto& g = std::get<doc::GeometryDoc>(n.container.geometry->object);
            if (std::holds_alternative<doc::GeomPlugin>(g.data) && std::get<doc::GeomPlugin>(g.data).plugin) out.emplace_back("GEOM", &*std::get<doc::GeomPlugin>(g.data).plugin);
        }
        collect_plugins(n.children, out);
    }
}

// The catalog entries of the plugins `target` uses: parameter names, types and order of the scene's own plugin records, defaults from the corpus (most frequent value).
inline Catalog adapt_catalog(const doc::SceneDoc& target, const Catalog& corpus_catalog) {
    Catalog entries;
    std::vector<std::pair<std::string, const doc::PluginRecord*>> used;
    if (target.function)
        for (const auto& fp : target.function->plugins)
            if (fp.plugin) used.emplace_back("FUNCTION", &*fp.plugin);
    collect_plugins(target.tree.roots, used);
    std::set<std::pair<std::string, std::string>> seen;
    for (const auto& [kind, rec] : used) {
        if (!seen.insert({kind, rec->name}).second) continue;
        scene_edit::PluginSchema schema;
        schema.name = rec->name;
        const scene_edit::PluginSchema* from_corpus = nullptr;
        for (const auto& [k, s] : corpus_catalog)
            if (k == kind && s.name == rec->name) from_corpus = &s;
        for (const auto& p : rec->parameters) {
            doc::PluginParameter q;
            q.name = p.name;
            q.type = p.type;
            if (from_corpus)
                for (const auto& cp : from_corpus->parameters)
                    if (cp.name == p.name && cp.type == p.type) {
                        q.scalar = cp.scalar;
                        q.text = cp.text;
                    }
            schema.parameters.push_back(std::move(q));
        }
        entries.emplace_back(kind, std::move(schema));
    }
    return entries;
}

// Copies the classified residue fields (uninitialised GEOM_TEXT clock_loop byte, plugin-maintained resource lists, the background texture quality) from `orig` into
// `built` and reports whether the A1 writer then reproduces the original file byte for byte. A scene counts as "identical except classified residue" only when this holds.
inline void patch_residue_nodes(const std::vector<doc::ContainerNode>& orig, std::vector<doc::ContainerNode>& built) {
    if (orig.size() != built.size()) return;
    for (std::size_t i = 0; i < orig.size(); ++i) {
        const auto& o = orig[i].container;
        auto& b = built[i].container;
        if (o.geometry && b.geometry && std::holds_alternative<doc::GeometryDoc>(o.geometry->object) && std::holds_alternative<doc::GeometryDoc>(b.geometry->object)) {
            const auto& og = std::get<doc::GeometryDoc>(o.geometry->object);
            auto& bg = std::get<doc::GeometryDoc>(b.geometry->object);
            if (std::holds_alternative<doc::GeomText>(og.data) && std::holds_alternative<doc::GeomText>(bg.data) && std::get<doc::GeomText>(og.data).clock_loop.byte > 1)
                std::get<doc::GeomText>(bg.data).clock_loop = std::get<doc::GeomText>(og.data).clock_loop;  // only bytes CLOCK*LOOP SET cannot write
        }
        patch_residue_nodes(orig[i].children, built[i].children);
    }
}

inline void patch_residue_functions(const std::optional<doc::FunctionList>& orig, std::optional<doc::FunctionList>& built) {
    if (!orig || !built || orig->plugins.size() != built->plugins.size()) return;
    for (std::size_t i = 0; i < orig->plugins.size(); ++i) {
        const auto& op = orig->plugins[i];
        auto& bp = built->plugins[i];
        if (!op.plugin || !bp.plugin || op.plugin->parameters.size() != bp.plugin->parameters.size()) continue;
        for (std::size_t k = 0; k < op.plugin->parameters.size(); ++k)
            if (op.plugin->parameters[k].type == 25) {
                bp.plugin->parameters[k].resources = op.plugin->parameters[k].resources;
                bp.plugin->parameters[k].resource_count = op.plugin->parameters[k].resource_count;
            }
    }
}

inline bool identical_after_residue_patch(const std::vector<std::uint8_t>& orig_bytes, const std::vector<std::uint8_t>& built_file) {
    try {
        const auto orig = scene_save::load_scene_file(orig_bytes);
        auto built = scene_save::load_scene_file(built_file);
        patch_residue_nodes(orig.scene.tree.roots, built.scene.tree.roots);
        patch_residue_functions(orig.scene.function, built.scene.function);
        return scene_save::write_scene_file(built.scene, orig.header, {}) == orig_bytes;
    } catch (const std::exception&) {
        return false;
    }
}
struct Outcome {
    std::string script;                       // the generated script text (escaped lines)
    std::string catalog_text;
    std::vector<std::string> commands, unreproduced;
    std::vector<std::uint8_t> built_file;     // original header + built payload
    bool identical = false, identical_after_residue_patch = false;
    std::vector<std::string> diffs;           // field differences original -> built (parsed payloads), when not identical
    std::size_t first_payload_difference = 0, built_payload = 0, original_payload = 0;
    std::string payload_sha256;               // SHA-256 of the payload the editor built (the golden value of tests/scene_edit/proofs.tsv)
    std::string error;                        // a thrown error ends the attempt
};

inline Outcome build_scene(const std::vector<std::uint8_t>& orig_bytes, const scene_edit::SceneConfig& config, const std::string& location, const Catalog& corpus_catalog,
                           std::size_t diff_limit = 400, const std::string& scratch_image = {}) {
    Outcome o;
    try {
        const auto loaded = scene_save::load_scene_file(orig_bytes);
        const doc::SceneDoc& target = loaded.scene;
        o.catalog_text = scene_edit::write_catalog(adapt_catalog(target, corpus_catalog));
        const auto catalog = scene_edit::read_catalog(o.catalog_text);
        const auto generated = scene_edit::generate_script(target, config, location, catalog, scratch_image);
        o.commands = generated.commands;
        o.unreproduced = generated.unreproduced;
        o.script = "# generated by scene_edit_build (document diff against the native new scene)\n";
        for (const auto& line : generated.commands) o.script += scene_edit::script_escape(line) + "\n";
        auto editor = scene_edit::SceneEditor::new_scene(config, location);
        editor.set_plugin_catalog(catalog);
        scene_edit::run_script(editor, o.script);
        const auto payload = editor.payload();
        o.payload_sha256 = sha256_hex(payload);
        o.built_file = scene_save::write_scene_file(editor.document(), loaded.header, {});
        o.identical = o.built_file == orig_bytes;
        o.identical_after_residue_patch = o.identical || identical_after_residue_patch(orig_bytes, o.built_file);
        if (!o.identical) {
            const auto orig_payload = peak::load(orig_bytes).payload;
            o.diffs = scene_edit::diff_documents(scene_save::parse_scene(orig_payload), scene_save::parse_scene(payload), diff_limit);
            std::size_t at = 0;
            while (at < payload.size() && at < orig_payload.size() && payload[at] == orig_payload[at]) ++at;
            o.first_payload_difference = at;
            o.built_payload = payload.size();
            o.original_payload = orig_payload.size();
        }
    } catch (const std::exception& e) {
        o.error = e.what();
    }
    return o;
}


// The catalog of a set of scene roots (every scene, most frequent value per parameter)
inline Catalog corpus_catalog_of(const std::vector<fs::path>& roots) {
    std::vector<doc::SceneDoc> docs;
    for (const auto& root : roots)
        for (const auto& e : fs::recursive_directory_iterator(root)) {
            if (!e.is_regular_file() || e.path().extension() != ".peak") continue;
            try {
                docs.push_back(scene_save::load_scene_file(read_file(e.path())).scene);
            } catch (const std::exception&) {
            }
        }
    std::vector<const doc::SceneDoc*> ptrs;
    for (const auto& d : docs) ptrs.push_back(&d);
    return scene_edit::catalog_from_documents(ptrs);
}

}  // namespace proof
