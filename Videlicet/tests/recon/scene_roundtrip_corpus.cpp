// Scene round trip over a corpus: load every Peak_Scene (or, with --geom, every Peak_Geom) with the document codec, save it
// with the writer, compare with the original. Never rewrites the inputs; saved files go to <out-dir>/<label>/<relative path>
// and a per-scene CSV to <out-dir>/<label>.csv.
//
// Classes: parse-error | identical | payload-identical-file-differs | payload-differs (first divergent event with token path).
//
// Usage: scene_roundtrip_corpus <out-dir> --label NAME <root> [--geom] [--geom-root DIR] [--limit N] [--no-write] [--only substring]
//   --geom-root   pool geometry directory (<unit>\data\geom): resolves "GEOM*path" container references for the writer's
//                 AN_CONTAINER gate (SaveOptions::geometry_animation_end)
#include "videlicet/peak.hpp"
#include "videlicet/peak_writer.hpp"
#include "scene_doc_cross_check.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/scene_save.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using videlicet::peak::File;

namespace {

std::vector<std::uint8_t> read_all(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

struct Ev {
    char kind;  // B begin, E end, D data
    std::uint16_t token;
    std::size_t offset, length;
};

std::vector<Ev> events(const std::vector<std::uint8_t>& p) {
    std::vector<Ev> out;
    for (std::size_t i = 0; i < p.size();) {
        if (p[i] == 0xfe && i + 2 < p.size() && p[i + 1] != 0xfe) {
            const unsigned t = (p[i + 1] << 8) | p[i + 2];
            if (p[i + 1] >= 0x80) out.push_back({'E', static_cast<std::uint16_t>(~t), i, 3});
            else out.push_back({'B', static_cast<std::uint16_t>(t), i, 3});
            i += 3;
            continue;
        }
        const auto start = i;
        while (i < p.size()) {
            if (p[i] == 0xfe) {
                if (i + 1 < p.size() && p[i + 1] == 0xfe) {i += 2; continue;}
                break;
            }
            ++i;
        }
        out.push_back({'D', 0, start, i - start});
    }
    return out;
}

std::string hex4(unsigned v) {
    char b[8];
    std::snprintf(b, sizeof b, "%04x", v & 0xffff);
    return b;
}

std::string ev_text(const std::vector<std::uint8_t>& p, const Ev& e) {
    if (e.kind == 'D') {
        std::string s = "D" + std::to_string(e.length) + ":";
        for (std::size_t i = 0; i < std::min<std::size_t>(e.length, 12); ++i) {
            char b[4];
            std::snprintf(b, sizeof b, "%02x", p[e.offset + i]);
            s += b;
        }
        return s;
    }
    return std::string(1, e.kind) + hex4(e.token);
}

struct Diff {
    std::size_t index = 0;
    std::string path, original, written;
};

Diff first_divergence(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b) {
    const auto ea = events(a), eb = events(b);
    std::vector<std::uint16_t> stack;
    Diff d;
    const auto n = std::min(ea.size(), eb.size());
    for (std::size_t i = 0; i < n; ++i) {
        const auto& x = ea[i];
        const auto& y = eb[i];
        bool same = x.kind == y.kind && x.token == y.token && x.length == y.length;
        if (same && x.kind == 'D')
            same = std::equal(a.begin() + static_cast<std::ptrdiff_t>(x.offset), a.begin() + static_cast<std::ptrdiff_t>(x.offset + x.length),
                              b.begin() + static_cast<std::ptrdiff_t>(y.offset));
        if (!same) {
            d.index = i;
            for (auto t : stack) d.path += (d.path.empty() ? "" : " ") + hex4(t);
            d.original = ev_text(a, x);
            d.written = ev_text(b, y);
            return d;
        }
        if (x.kind == 'B') stack.push_back(x.token);
        else if (x.kind == 'E') {
            for (std::size_t k = stack.size(); k > 0; --k)
                if (stack[k - 1] == x.token) {stack.resize(k - 1); break;}
        }
    }
    d.index = n;
    for (auto t : stack) d.path += (d.path.empty() ? "" : " ") + hex4(t);
    d.original = n < ea.size() ? ev_text(a, ea[n]) : "(end)";
    d.written = n < eb.size() ? ev_text(b, eb[n]) : "(end)";
    return d;
}

// Fingerprint of what the (independent, tag-tree based) render loader makes of a payload; two payloads that load to the
// same scene model give the same string. Floats are printed as raw bits.
std::string loader_fingerprint(const videlicet::peak::File& file) {
    namespace sc = videlicet::scene;
    const auto tags = videlicet::peak::parse_tags(file.payload);
    const auto model = sc::read(file, tags);
    std::ostringstream o;
    const auto f = [&](float v) { std::uint32_t b; std::memcpy(&b, &v, 4); o << std::hex << b << std::dec << ' '; };
    const auto v3 = [&](const std::optional<sc::Vec3>& v) { if (v) {f(v->x); f(v->y); f(v->z);} else o << "- "; };
    o << "containers " << model.containers.size() << " roots " << model.roots.size() << " timelines " << model.timelines.size()
      << " sound " << model.sound_tracks.size() << " cameras " << model.cameras.size() << " plugins " << model.function_plugins.size() << '\n';
    for (const auto& c : model.containers) {
        o << c.name << '|' << (c.parent ? int(*c.parent) : -1) << '|' << c.children.size() << '|' << c.visible << c.geometry_active << c.texture_active
          << c.alpha_active << c.expert_active << c.key_active << '|';
        v3(c.transform.position); v3(c.transform.rotation); v3(c.transform.scaling); v3(c.transform.center);
        if (c.transform.alpha) f(*c.transform.alpha);
        o << (c.geometry_kind ? long(*c.geometry_kind) : -1L) << '|' << c.channels.size() << '|' << c.plugin_names.size() << '|';
        if (c.text_state) o << c.text_state->text << '|' << c.text_state->font_reference;
        if (c.color) for (float v : *c.color) f(v);
        if (c.expert) {f(c.expert->wireframe_width); o << c.expert->render_mode << c.expert->zbuffer_draw;}
        for (const auto& ch : c.channels) {
            o << int(ch.property) << ':' << ch.keys.size() << ' ';
            for (const auto& k : ch.keys) {f(k.time); for (float v : k.value) f(v);}
        }
        o << '\n';
    }
    for (const auto& t : model.timelines) {o << t.name << '|'; f(t.start); f(t.duration); o << t.events.size() << '\n';}
    for (const auto& c : model.cameras) {f(c.position.x); f(c.position.y); f(c.position.z); f(c.fovy); f(c.pan); f(c.tilt); o << '\n';}
    for (const auto& p : model.function_plugins) o << p.name << '|' << p.parameters.size() << '|' << p.parameter_channels.size() << '\n';
    for (const auto& l : model.lights) {o << l.name << l.active; f(l.position.x); f(l.position.y); f(l.position.z);}
    for (float v : model.background) f(v);
    return o.str();
}

std::string csv(const std::string& s) {
    std::string r = "\"";
    for (char c : s) r += c == '"' ? std::string("\"\"") : std::string(1, c);
    return r + "\"";
}

}  // namespace

int main(int argc, char** argv) {
    fs::path out_dir, root, geom_root;
    std::string label = "corpus", only;
    std::size_t limit = 0;
    bool write = true, geom = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--label" && i + 1 < argc) label = argv[++i];
        else if (a == "--limit" && i + 1 < argc) limit = std::stoul(argv[++i]);
        else if (a == "--only" && i + 1 < argc) only = argv[++i];
        else if (a == "--geom-root" && i + 1 < argc) geom_root = argv[++i];
        else if (a == "--geom") geom = true;
        else if (a == "--no-write") write = false;
        else if (out_dir.empty()) out_dir = a;
        else root = a;
    }
    if (out_dir.empty() || root.empty()) {
        std::cerr << "usage: scene_roundtrip_corpus <out-dir> --label NAME <root> [--geom] [--geom-root DIR] [--limit N] [--no-write] [--only substring]\n";
        return 2;
    }
    const std::string want_kind = geom ? "Peak_Geom" : "Peak_Scene";

    videlicet::scene_save::SaveOptions options;
    std::map<std::string, std::optional<double>> resolved;
    if (!geom_root.empty()) {
        options.geometry_animation_end = [&](const std::string& location) -> std::optional<double> {
            const auto found = resolved.find(location);
            if (found != resolved.end()) return found->second;
            std::optional<double> result;
            std::string rel = location;
            if (rel.rfind("GEOM*", 0) == 0) rel.erase(0, 5);
            const auto file = geom_root / (rel + ".peak");
            if (fs::exists(file)) {
                try {
                    const auto loaded = videlicet::peak::load(file);
                    const auto g = videlicet::scene_save::parse_geometry(loaded.payload);
                    result = videlicet::scene_save::animation_end(g, {});
                } catch (const std::exception&) {
                }
            }
            resolved[location] = result;
            return result;
        };
    }

    std::vector<fs::path> files;
    for (const auto& e : fs::recursive_directory_iterator(root))
        if (e.is_regular_file() && e.path().extension() == ".peak") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    fs::create_directories(out_dir);
    std::ofstream csvf(out_dir / (label + ".csv"));
    csvf << "path,file_bytes,payload_bytes,status,file_identical,model_equal,loader_equal,first_event,path_stack,original_event,written_event,detail\n";
    struct Gates {std::size_t block_and_end = 0, block_without_end = 0, end_without_block = 0, neither = 0, unresolved = 0;} gates, geometry_gates;
    std::size_t loader_checked = 0, loader_equal_count = 0;
    cross::Checker checker;

    std::map<std::string, std::size_t> counts;
    std::map<std::string, std::size_t> classes;
    std::size_t scenes = 0, skipped = 0;
    for (const auto& path : files) {
        if (!only.empty() && path.string().find(only) == std::string::npos) continue;
        if (limit && scenes >= limit) break;
        const auto bytes = read_all(path);
        File file;
        try {
            file = videlicet::peak::load(bytes);
        } catch (const std::exception&) {
            ++skipped;
            continue;
        }
        if (file.header.kind != want_kind) {++skipped; continue;}
        ++scenes;
        const auto rel = fs::relative(path, root).generic_string();
        std::string status, detail, path_stack, orig_ev, new_ev;
        std::size_t first_event = 0;
        bool file_identical = false, model_equal = false, loader_equal = false;
        try {
            std::vector<std::uint8_t> payload;
            if (geom) {
                const auto g = videlicet::scene_save::parse_geometry(file.payload);
                payload = videlicet::scene_save::write_geometry(g, options);
                model_equal = videlicet::scene_save::parse_geometry(payload) == g;
                if (!model_equal) {
                    // IEEE equality fails on NaN vertex data even when the model is bit-identical; count them to say so.
                    std::size_t nan = 0;
                    const auto count_geometry = [&](auto&& self, const videlicet::doc::GeometryDoc& gd) -> void {
                        if (gd.geom) {
                            for (const auto& [i, s] : gd.geom->outline) for (float v : s.data) nan += std::isnan(v);
                            for (const auto& [i, s] : gd.geom->standard) for (float v : s.data) nan += std::isnan(v);
                            if (gd.geom->imported) for (float v : gd.geom->imported->data) nan += std::isnan(v);
                        }
                        for (const auto& t : gd.tree) {
                            const auto walk = [&](auto&& w, const std::vector<videlicet::doc::ContainerNode>& nodes) -> void {
                                for (const auto& n : nodes) {
                                    if (n.container.geometry)
                                        if (const auto* sub = std::get_if<videlicet::doc::GeometryDoc>(&n.container.geometry->object)) self(self, *sub);
                                    w(w, n.children);
                                }
                            };
                            walk(walk, t.roots);
                        }
                    };
                    count_geometry(count_geometry, g);
                    detail = "model != under IEEE ==; NaN floats in vertex data: " + std::to_string(nan);
                    model_equal = nan > 0 && videlicet::scene_save::write_geometry(videlicet::scene_save::parse_geometry(payload), options) == payload;
                }
            } else {
                const auto s = videlicet::scene_save::parse_scene(file.payload);
                payload = videlicet::scene_save::write_scene(s, options);
                model_equal = videlicet::scene_save::parse_scene(payload) == s;
            }
            if (payload == file.payload) {
                const auto encoded = videlicet::peak::encode_file(file.header, payload);
                file_identical = encoded == bytes;
                status = file_identical ? "identical" : "payload-identical-file-differs";
                if (!file_identical) {
                    const auto reread = videlicet::peak::load(encoded);
                    std::ostringstream d;
                    d << "chunks " << file.chunks.size() << " vs " << reread.chunks.size();
                    std::size_t raw_a = 0, raw_b = 0;
                    for (auto& c : file.chunks) raw_a += c.raw;
                    for (auto& c : reread.chunks) raw_b += c.raw;
                    d << " raw " << raw_a << " vs " << raw_b << " size " << bytes.size() << " vs " << encoded.size();
                    detail = d.str();
                }
            } else {
                status = "payload-differs";
                const auto d = first_divergence(file.payload, payload);
                first_event = d.index;
                path_stack = d.path;
                orig_ev = d.original;
                new_ev = d.written;
            }
            File reloaded;
            reloaded.header = file.header;
            reloaded.payload = payload;
            if (write) {
                const auto target = out_dir / label / rel;
                fs::create_directories(target.parent_path());
                const auto saved = videlicet::peak::encode_file(file.header, payload);
                std::ofstream o(target, std::ios::binary);
                o.write(reinterpret_cast<const char*>(saved.data()), static_cast<std::streamsize>(saved.size()));
                o.close();
                reloaded = videlicet::peak::load(target);  // the file as a reader sees it from disk
            }
            // Gate consistency: the AN_CONTAINER block (C07) and the AN_GEOMETRY block (C1C) are written exactly when their
            // Get_animation_end is non-zero. Counted for every container / geometry in the file.
            const auto classify = [&](Gates& g, bool block, double end) {
                if (std::isinf(end)) ++g.unresolved;
                else if (block && end != 0.0) ++g.block_and_end;
                else if (block) ++g.block_without_end;
                else if (end != 0.0) ++g.end_without_block;
                else ++g.neither;
            };
            const auto geometry_gate = [&](auto&& self, const videlicet::doc::GeometryDoc& g) -> void {
                classify(geometry_gates, g.animation.has_value(), videlicet::scene_save::animation_end(g, options));
                const auto walk = [&](auto&& w, const std::vector<videlicet::doc::ContainerNode>& nodes) -> void {
                    for (const auto& n : nodes) {
                        if (n.container.geometry)
                            if (const auto* sub = std::get_if<videlicet::doc::GeometryDoc>(&n.container.geometry->object)) self(self, *sub);
                        w(w, n.children);
                    }
                };
                for (const auto& t : g.tree) walk(walk, t.roots);
            };
            if (geom) {
                geometry_gate(geometry_gate, videlicet::scene_save::parse_geometry(file.payload));
            } else {
                loader_equal = loader_fingerprint(file) == loader_fingerprint(reloaded);
                const auto s = videlicet::scene_save::parse_scene(file.payload);
                // SceneDoc against the independent loader, field by field (tests/recon/scene_doc_cross_check.hpp)
                checker.prefix = rel;
                cross::check(checker, s, videlicet::scene::read(file, videlicet::peak::parse_tags(file.payload)));
                const auto walk = [&](auto&& self, const std::vector<videlicet::doc::ContainerNode>& nodes) -> void {
                    for (const auto& n : nodes) {
                        classify(gates, n.container.animation.has_value(), videlicet::scene_save::animation_end(n.container, options));
                        if (n.container.geometry)
                            if (const auto* sub = std::get_if<videlicet::doc::GeometryDoc>(&n.container.geometry->object)) geometry_gate(geometry_gate, *sub);
                        self(self, n.children);
                    }
                };
                walk(walk, s.tree.roots);
            }
        } catch (const videlicet::scene_save::ParseFailure& e) {
            status = "parse-error";
            detail = e.what();
            path_stack = e.path;
            first_event = e.offset;
        } catch (const std::exception& e) {
            status = "error";
            detail = e.what();
        }
        ++counts[status];
        std::string key = status;
        if (status == "parse-error") key += " | " + detail + " | " + path_stack;
        else if (status == "payload-differs") key += " | " + path_stack + " | " + orig_ev + " vs " + new_ev;
        else if (status == "payload-identical-file-differs") key += " | " + detail;
        ++classes[key];
        if (!geom && status != "parse-error" && status != "error") {
            ++loader_checked;
            if (loader_equal) ++loader_equal_count;
        }
        csvf << csv(rel) << ',' << bytes.size() << ',' << file.payload.size() << ',' << status << ',' << file_identical << ',' << model_equal << ',' << loader_equal << ','
             << first_event << ',' << csv(path_stack) << ',' << csv(orig_ev) << ',' << csv(new_ev) << ',' << csv(detail) << '\n';
    }
    std::printf("label=%s kind=%s files=%zu skipped_other_kind=%zu\n", label.c_str(), want_kind.c_str(), scenes, skipped);
    for (const auto& [k, v] : counts) std::printf("  %-34s %zu\n", k.c_str(), v);
    if (!geom) {
        std::printf("reload with the independent loader (scene::read): %zu of %zu fingerprints equal\n", loader_equal_count, loader_checked);
        std::printf("container gate (C07 block vs Get_animation_end): block+end=%zu block-without-end=%zu end-without-block=%zu neither=%zu unresolved-geometry=%zu\n",
                    gates.block_and_end, gates.block_without_end, gates.end_without_block, gates.neither, gates.unresolved);
    }
    if (!geom) {
        std::ofstream cc(out_dir / (label + ".crosscheck.txt"));
        std::size_t total = 0, bad_fields = 0, bad_values = 0;
        for (const auto& [name, st] : checker.stats) {
            total += st.compared;
            if (st.mismatched) {++bad_fields; bad_values += st.mismatched;}
            cc << name << " | compared " << st.compared << " | mismatched " << st.mismatched;
            if (!st.example.empty()) cc << " | e.g. " << st.example;
            cc << '\n';
        }
        std::printf("SceneDoc vs scene::Scene field cross-check: %zu fields, %zu values compared, %zu fields with mismatches (%zu values); details in %s.crosscheck.txt\n",
                    checker.stats.size(), total, bad_fields, bad_values, label.c_str());
        for (const auto& [name, st] : checker.stats)
            if (st.mismatched) std::printf("  MISMATCH %s: %zu of %zu, e.g. %s\n", name.c_str(), st.mismatched, st.compared, st.example.c_str());
    }
    std::printf("geometry gate (C1C block vs Get_animation_end, inline geometries%s): block+end=%zu block-without-end=%zu end-without-block=%zu neither=%zu\n",
                geom ? " and nested pool geometry trees" : "", geometry_gates.block_and_end, geometry_gates.block_without_end,
                geometry_gates.end_without_block, geometry_gates.neither);
    std::printf("classes:\n");
    std::vector<std::pair<std::size_t, std::string>> sorted;
    for (const auto& [k, v] : classes) sorted.emplace_back(v, k);
    std::sort(sorted.rbegin(), sorted.rend());
    for (const auto& [v, k] : sorted) std::printf("  %5zu  %s\n", v, k.c_str());
    return 0;
}
