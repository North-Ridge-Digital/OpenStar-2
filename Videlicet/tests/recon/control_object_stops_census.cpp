#include "videlicet/plugin_registry.hpp"
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
// ControlObject `stops` census: the saved `stops` text of every ControlObject against what `store_stops` (PLUGIN_EXEC_ACTION 10019920 case 0) builds now from
// the scene's Default director. A scene whose saved text equals the rebuilt text was last stored with the director as saved.
// control_object_stops_census <catalog.txt> <scene-directory>...
namespace {
using namespace videlicet;
using namespace videlicet::scene_edit;
void collect(std::vector<doc::ContainerNode>& nodes, std::vector<const doc::PluginRecord*>& out) {
    for (auto& n : nodes) {
        if (n.container.function)
            for (const auto& fp : n.container.function->plugins)
                if (fp.plugin && fp.plugin->name == "ControlObject") out.push_back(&*fp.plugin);
        collect(n.children, out);
    }
}
std::string stops_of(const doc::PluginRecord& r) {
    for (const auto& p : r.parameters)
        if (p.name == "stops") return p.text;
    return "<no stops parameter>";
}
}  // namespace

int main(int argc, char** argv) {
    using namespace videlicet::scene_edit;
    if (argc < 3) {
        std::cerr << "usage: control_object_stops_census <catalog.txt> <scene-directory>...\n";
        return 2;
    }
    std::ifstream cat(argv[1], std::ios::binary);
    const std::string catalog_text((std::istreambuf_iterator<char>(cat)), std::istreambuf_iterator<char>());
    // the plugin catalog (plugin_catalog_build.py) as the engine reads it: name and kind of each parameter, the text defaults (viz_engine.cpp plugin_schema)
    const auto registry = std::make_shared<videlicet::plugins::Registry>(videlicet::plugins::Registry::parse(catalog_text));
    const PluginCatalog catalog = [registry](std::string_view kind, std::string_view name) -> std::optional<PluginSchema> {
        const auto* r = registry->find(name);
        if (kind != "FUNCTION" || !r || r->incomplete) return std::nullopt;
        PluginSchema s;
        s.name = r->name;
        for (const auto& p : r->parameters) {
            doc::PluginParameter out;
            out.name = p.name;
            out.type = static_cast<std::uint32_t>(p.kind);
            out.text = p.text;
            s.parameters.push_back(out);
            s.hidden.push_back(p.hidden);
            s.info_text.push_back(std::string());
            s.info_unknown.push_back(false);
        }
        return s;
    };
    std::size_t scenes = 0, with = 0, objects = 0, same = 0, differ = 0, empty_saved = 0, failed = 0, stopped = 0;
    std::map<std::string, std::size_t> reasons;
    for (int a = 2; a < argc; ++a)
        for (const auto& entry : std::filesystem::recursive_directory_iterator(argv[a])) {
            if (!entry.is_regular_file() || entry.path().extension() != ".peak") continue;
            try {
                std::ifstream in(entry.path(), std::ios::binary);
                const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                auto loaded = scene_save::load_scene_file(bytes);
                ++scenes;
                std::vector<const doc::PluginRecord*> found;
                collect(loaded.scene.tree.roots, found);
                if (found.empty()) continue;
                ++with;
                // a scene with the same stage and one container holding a fresh ControlObject: store_stops reads only the Default director
                doc::SceneDoc probe = loaded.scene;
                probe.tree.roots.clear();
                auto ed = SceneEditor::from_document(probe, SceneConfig{}, "census");
                ed.set_plugin_catalog(catalog);
                ed.execute("SCENE*census*TREE ADD");
                ed.execute("SCENE*census*TREE*1*FUNCTION SET BUILT_IN*FUNCTION*ControlObject");
                std::string rebuilt;
                try {
                    ed.execute("SCENE*census*TREE*1*FUNCTION*ControlObject*store_stops INVOKE");
                    rebuilt = ed.execute("SCENE*census*TREE*1*FUNCTION*ControlObject*stops GET");
                } catch (const std::exception& e) {
                    ++stopped;
                    ++reasons[std::string(e.what()).substr(0, 90)];
                    continue;
                }
                for (const auto* r : found) {
                    ++objects;
                    const std::string saved = stops_of(*r);
                    if (saved.empty()) ++empty_saved;
                    else if (saved == rebuilt) ++same;
                    else {
                        ++differ;
                        if (differ <= 15) std::cout << "DIFF " << entry.path().filename().string() << " saved=" << saved << " rebuilt=" << rebuilt << '\n';
                    }
                }
            } catch (const std::exception& e) {
                if (++failed <= 3) std::cout << "FAILED " << entry.path().filename().string() << ": " << e.what() << '\n';
            }
        }
    std::cout << "scenes " << scenes << " with ControlObject " << with << " objects " << objects << " saved empty " << empty_saved << " same " << same
              << " differ " << differ << " store_stops stopped " << stopped << " unreadable " << failed << '\n';
    for (const auto& [r, n] : reasons) std::cout << "  stop x" << n << ": " << r << '\n';
}
