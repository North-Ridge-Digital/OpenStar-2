// Archive round trip on a unit's own scenes (docs/ARTIST_ADMIN.md): for each scene the Archive view's ADD (the scene with the geometries, fonts, images and files it refers to), STORE into a
// scratch save root, IMPORT_ALL into an empty scratch pool, and a byte comparison of every imported .peak / .icon / .asset against the unit's file. The reference lists are built from
// peak::parse_tags (a different token walker than the engine's flat scan).
// usage: archive_corpus <pool data dir> <config dir> <scratch dir> (<scene location> | --sample <n>)
// The pool and the configuration directory are only read; everything else is written below <scratch dir> (refused when that is inside either).
#include "videlicet/peak.hpp"
#include "videlicet/viz_engine.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <sstream>

namespace fs = std::filesystem;
using namespace videlicet;

namespace {

std::vector<std::uint8_t> read_bytes(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)), {});
}
std::string slashes(std::string s) {
    for (auto& c : s) if (c == '\\') c = '/';
    return s;
}

struct Lists {
    std::vector<std::string> scene, geom, font, image, resources;
};

// the references of one object in document order (peak::parse_tags: nodes of the reference tokens whose data starts with a length prefixed string)
void walk(const fs::path& pool, const std::string& kind_dir, const std::string& location, Lists& out, int depth, std::set<std::string>& seen_children, std::vector<std::string>& children_out) {
    if (depth > 64) return;
    const fs::path file = pool / kind_dir / (location + ".peak");
    std::error_code ec;
    if (!fs::is_regular_file(file, ec)) return;
    peak::File loaded;
    try { loaded = peak::load(file); } catch (const std::exception&) { return; }
    peak::TagTree tree;
    try { tree = peak::parse_tags(loaded.payload); } catch (const std::exception&) { return; }
    const auto add = [](std::vector<std::string>& v, const std::string& s) { if (std::find(v.begin(), v.end(), s) == v.end()) v.push_back(s); };
    // document order: parse_tags keeps children in order; a depth first walk from the synthetic root
    std::vector<std::size_t> stack{0};
    std::vector<std::size_t> order;
    {
        std::vector<std::size_t> todo{0};
        while (!todo.empty()) {
            const auto n = todo.back();
            todo.pop_back();
            order.push_back(n);
            for (auto it = tree.nodes[n].children.rbegin(); it != tree.nodes[n].children.rend(); ++it) todo.push_back(*it);
        }
    }
    for (const auto n : order) {
        const auto& node = tree.nodes[n];
        const unsigned token = (unsigned(node.group) << 8) | node.subtype;
        const bool geom = token == 0x309, font = token == 0x218 || token == 0x228 || token == 0x259, image = token == 0x258 || token == 0xA05 || token == 0xA0C || token == 0x2330,
                   file_ref = token == 0xF10;
        if (!(geom || font || image || file_ref)) continue;
        std::string s;
        if (token == 0xA05) {  // peak::parse_tags knows 0A05 as a string leaf and keeps only the characters
            s.assign(node.raw.begin(), node.raw.end());
        } else {
            if (node.raw.size() < 4) continue;
            const std::uint32_t length = node.raw[0] | (node.raw[1] << 8) | (node.raw[2] << 16) | (std::uint32_t(node.raw[3]) << 24);
            if (length > node.raw.size() - 4) continue;
            s.assign(node.raw.begin() + 4, node.raw.begin() + 4 + length);
        }
        s = slashes(s);
        if (s.empty()) continue;
        if (geom) {
            const auto star = s.find('*');
            const auto group = star == std::string::npos ? s : s.substr(star + 1);
            if (fs::is_regular_file(pool / "geom" / (group + ".peak"), ec)) {
                add(out.geom, s);
                add(children_out, s);
                std::set<std::string> dummy;
                std::vector<std::string> sub;
                walk(pool, "geom", group, out, depth + 1, dummy, sub);
            }
        } else if (font) {
            add(out.font, s);
            add(children_out, s);
        } else if (image) {
            const auto star = s.find('*');
            if (star != std::string::npos && s.substr(0, star) == "BUILT_IN") continue;
            add(out.image, s);
            add(children_out, s);
        } else {
            for (auto& c : s) if (c == ' ') c = '|';
            add(out.resources, s);
            add(children_out, s);
        }
    }
    (void)seen_children;
}

std::vector<std::string> gui(viz::Engine& engine, const std::vector<std::string>& commands) {
    for (const auto& c : commands) engine.queue_gui(c);
    std::vector<std::string> out;
    for (int field = 0; field < int(commands.size()) + 3; ++field) {
        engine.field(std::uint32_t(field), std::uint64_t(field) * 16);
        for (auto& m : engine.take_gui_messages()) out.push_back(std::move(m));
    }
    return out;
}
std::string answer_of(const std::vector<std::string>& out, const std::string& number) {
    for (const auto& line : out) if (line.rfind(number + " ", 0) == 0) return line.substr(number.size() + 1);
    return "(no answer)";
}
std::vector<std::string> words(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    std::string w;
    while (in >> w) out.push_back(w);
    return out;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 5) {
        std::cerr << "usage: archive_corpus <pool data dir> <config dir> <scratch dir> (<scene location> | --sample <n>)\n";
        return 2;
    }
    const fs::path pool = argv[1], config = argv[2];
    fs::path scratch = fs::weakly_canonical(argv[3]);
    const auto inside = [](const fs::path& child, const fs::path& parent) {
        auto c = fs::weakly_canonical(child), p = fs::weakly_canonical(parent);
        auto ci = c.begin();
        for (auto pi = p.begin(); pi != p.end(); ++pi, ++ci) if (ci == c.end() || *ci != *pi) return false;
        return true;
    };
    if (inside(scratch, pool) || inside(scratch, config) || inside(pool, scratch) || inside(config, scratch)) {
        std::cerr << "refused: the scratch directory must be separate from the pool and the configuration directory\n";
        return 2;
    }
    std::vector<std::string> scenes;
    if (std::string(argv[4]) == "--sample") {
        std::vector<std::string> all;
        for (fs::recursive_directory_iterator it(pool / "scene"), end; it != end; ++it)
            if (it->is_regular_file() && it->path().extension() == ".peak") all.push_back(slashes(fs::relative(it->path(), pool / "scene").replace_extension().string()));
        std::sort(all.begin(), all.end());
        const std::size_t n = argc > 5 ? std::size_t(std::atoi(argv[5])) : 10;
        for (std::size_t i = 0; i < n && !all.empty(); ++i) scenes.push_back(all[i * all.size() / n]);
    } else {
        scenes.push_back(argv[4]);
    }
    fs::remove_all(scratch / "A");
    fs::create_directories(scratch / "A");
    viz::EngineOptions optionsA;
    optionsA.pool = pool;
    optionsA.config_directory = config;
    optionsA.save_root = scratch / "A";
    viz::Engine engineA(optionsA);

    std::size_t total_entries = 0, compared_files = 0, equal_files = 0, list_mismatches = 0, failures = 0, resources_missing = 0;
    int index = 0;
    for (const auto& scene : scenes) {
        ++index;
        gui(engineA, {"1 ARCHIVE*SCENE REMOVE_ALL", "2 ARCHIVE*GEOM REMOVE_ALL", "3 ARCHIVE*FONT REMOVE_ALL", "4 ARCHIVE*IMAGE REMOVE_ALL", "5 ARCHIVE*RESOURCES REMOVE_ALL", "6 ARCHIVE*MATERIAL REMOVE_ALL"});
        const auto out = gui(engineA, {"1 ARCHIVE*SCENE ADD SCENE*" + scene, "2 ARCHIVE*SCENE GET", "3 ARCHIVE*GEOM GET", "4 ARCHIVE*FONT GET", "5 ARCHIVE*IMAGE GET", "6 ARCHIVE*RESOURCES GET"});
        Lists got;
        got.scene = words(answer_of(out, "2"));
        got.geom = words(answer_of(out, "3"));
        got.font = words(answer_of(out, "4"));
        got.image = words(answer_of(out, "5"));
        got.resources = words(answer_of(out, "6"));
        // the expectation from the other walker
        Lists want;
        want.scene = {"SCENE*" + scene};
        std::set<std::string> seen;
        std::vector<std::string> children;
        walk(pool, "scene", scene, want, 0, seen, children);
        const auto same = [](const std::vector<std::string>& a, const std::vector<std::string>& b) { return a == b; };
        if (!same(got.geom, want.geom) || !same(got.font, want.font) || !same(got.image, want.image) || !same(got.resources, want.resources) || !same(got.scene, want.scene)) {
            ++list_mismatches;
            std::cout << scene << ": LISTS DIFFER (geom " << got.geom.size() << "/" << want.geom.size() << ", font " << got.font.size() << "/" << want.font.size() << ", image " << got.image.size() << "/"
                      << want.image.size() << ", resources " << got.resources.size() << "/" << want.resources.size() << ")\n";
            const auto dump = [](const char* label, const std::vector<std::string>& a, const std::vector<std::string>& b) {
                if (a == b) return;
                std::cout << "  " << label << " engine:";
                for (const auto& s : a) std::cout << " [" << s << "]";
                std::cout << "\n  " << label << " walker:";
                for (const auto& s : b) std::cout << " [" << s << "]";
                std::cout << "\n";
            };
            dump("geom", got.geom, want.geom);
            dump("font", got.font, want.font);
            dump("image", got.image, want.image);
            dump("resources", got.resources, want.resources);
        }
        const std::string eva = (scratch / "A" / "archive" / ("n" + std::to_string(index))).generic_string();
        const auto stored = gui(engineA, {"1 ARCHIVE STORE \"" + eva + "\""});
        const auto stored_answer = answer_of(stored, "1");
        if (stored_answer.find("ERROR") != std::string::npos) {
            ++failures;
            std::cout << scene << ": STORE failed: " << stored_answer << "\n";
            continue;
        }
        // an empty pool, a save root of its own, the archive copied into its archive directory
        const fs::path poolB = scratch / ("B" + std::to_string(index) + "_pool");
        const fs::path saveB = scratch / ("B" + std::to_string(index));
        fs::remove_all(poolB);
        fs::remove_all(saveB);
        fs::create_directories(poolB / "scene");
        fs::create_directories(saveB / "archive");
        fs::copy_file(eva + ".eva", saveB / "archive" / "x.eva");
        viz::EngineOptions optionsB;
        optionsB.pool = poolB;
        optionsB.config_directory = config;
        optionsB.save_root = saveB;
        viz::Engine engineB(optionsB);
        const std::string contents = answer_of(gui(engineB, {"1 MAIN IS_IMPORTABLE " + (saveB / "archive" / "x.eva").generic_string()}), "1");
        const auto imported = gui(engineB, {"1 ARCHIVE IMPORT_ALL \"" + (saveB / "archive" / "x.eva").generic_string() + "\""});
        const auto import_answer = answer_of(imported, "1");
        if (import_answer.find("ERROR") != std::string::npos) {
            ++failures;
            std::cout << scene << ": IMPORT_ALL failed: " << import_answer << "\n";
            continue;
        }
        std::size_t entries = 0, equal = 0, compared = 0;
        const auto check_kind = [&](const std::vector<std::string>& locations, const char* dir) {
            for (const auto& location : locations) {
                ++entries;
                const auto star = location.find('*');
                const auto group = star == std::string::npos ? location : location.substr(star + 1);
                for (const char* ext : {".peak", ".icon", ".asset"}) {
                    const fs::path original = pool / dir / (group + ext);
                    if (!fs::exists(original)) {
                        if (fs::exists(saveB / dir / (group + ext))) {++compared;std::cout << scene << ": " << group << ext << " was created without a source\n";}
                        continue;
                    }
                    ++compared;
                    if (read_bytes(original) == read_bytes(saveB / dir / (group + ext))) ++equal;
                    else std::cout << scene << ": " << dir << "/" << group << ext << " DIFFERS or is missing\n";
                }
            }
        };
        check_kind(got.scene, "scene");
        check_kind(got.geom, "geom");
        check_kind(got.font, "font");
        check_kind(got.image, "image");
        for (const auto& r : got.resources) {
            ++entries;
            std::string path = r;
            for (auto& c : path) if (c == '|') c = ' ';
            if (path.rfind("$DATA_ROOT", 0) == 0) path = "./data" + path.substr(10);
            const fs::path source = fs::path(path).is_relative() ? config / path : fs::path(path);
            if (!fs::exists(source)) {++resources_missing;continue;}
            ++compared;
            std::string safe = path;
            while (safe.rfind("./", 0) == 0) safe.erase(0, 2);
            if (read_bytes(source) == read_bytes(saveB / "resources" / safe)) ++equal;
            else std::cout << scene << ": resource " << path << " DIFFERS or is missing\n";
        }
        total_entries += entries;
        compared_files += compared;
        equal_files += equal;
        std::cout << scene << ": " << entries << " entries (" << got.geom.size() << " geom, " << got.font.size() << " font, " << got.image.size() << " image, " << got.resources.size() << " files), "
                  << equal << " of " << compared << " files equal, archive " << fs::file_size(eva + ".eva") << " bytes, is_importable " << contents.size() << " characters\n";
        if (equal != compared) ++failures;
    }
    std::cout << "SUMMARY scenes=" << scenes.size() << " entries=" << total_entries << " files=" << compared_files << " equal=" << equal_files << " list_mismatches=" << list_mismatches
              << " failures=" << failures << " resources_not_found=" << resources_missing << "\n";
    return failures || list_mismatches ? 1 : 0;
}
