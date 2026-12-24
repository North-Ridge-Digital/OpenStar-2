// scene_export_xml <scene.peak> <pool-root> <out.xml> [--assets <dir>] [--fallback <pool-root>]... [--rel <name>] [--commit <id>] [--png-top-down|--png-stored]
// Exports one Viz scene as well-formed UTF-8 XML (every member of the A1 SceneDoc, see include/videlicet/scene_xml.hpp and docs/SCENE_XML_EXPORT.md) and,
// with --assets, writes every pool image the scene references as a PNG to <dir>/image/<pool relative path>.png. READ ONLY on <scene.peak> and <pool-root>
// and the --fallback roots; it writes only <out.xml> and below <dir>. A fallback root is consulted for an image only when <pool-root> lacks it, and the file used is logged.
// Verification done on every run (exit code 3 when one fails):
//   1. write_scene(parse_scene(payload)) == payload          (the A1 parse is lossless)
//   2. import_scene(parse(serialize(export_scene(doc)))) == doc and write_scene of it == payload   (the XML carries everything)
//   3. leaves exported == leaves imported
#include "videlicet/image_reference.hpp"
#include "videlicet/scene_save.hpp"
#include "videlicet/scene_xml.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <sstream>

namespace fs = std::filesystem;
using namespace videlicet;

namespace {

// ---- SHA-256 ------------------------------------------------------------------------------------------------------------------------------------------
std::string sha256_hex(const std::vector<std::uint8_t>& data) {
    static const std::uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe,
        0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
        0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
        0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    std::uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::vector<std::uint8_t> m = data;
    const std::uint64_t bits = static_cast<std::uint64_t>(data.size()) * 8;
    m.push_back(0x80);
    while (m.size() % 64 != 56) m.push_back(0);
    for (int i = 7; i >= 0; --i) m.push_back(static_cast<std::uint8_t>(bits >> (i * 8)));
    auto rotr = [](std::uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
    for (std::size_t off = 0; off < m.size(); off += 64) {
        std::uint32_t w[64];
        for (int i = 0; i < 16; ++i) w[i] = (std::uint32_t(m[off + i * 4]) << 24) | (std::uint32_t(m[off + i * 4 + 1]) << 16) | (std::uint32_t(m[off + i * 4 + 2]) << 8) | m[off + i * 4 + 3];
        for (int i = 16; i < 64; ++i) {
            const std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3), s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            const std::uint32_t t1 = hh + (rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)) + ((e & f) ^ (~e & g)) + k[i] + w[i];
            const std::uint32_t t2 = (rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            hh = g, g = f, f = e, e = d + t1, d = c, c = b, b = a, a = t1 + t2;
        }
        h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e, h[5] += f, h[6] += g, h[7] += hh;
    }
    char out[65];
    for (int i = 0; i < 8; ++i) std::snprintf(out + i * 8, 9, "%08x", h[i]);
    return out;
}

std::vector<std::uint8_t> read_all(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read " + p.string());
    return {std::istreambuf_iterator<char>(in), {}};
}

scene_xml::Node leaf_node(const char* name, std::vector<std::pair<std::string, std::string>> attrs) {
    scene_xml::Node n;
    n.name = name;
    for (auto& [k, v] : attrs) n.attrs.emplace_back(k, scene_xml::xml_text(v));
    return n;
}

// The location string after its kind prefix, with '\' turned into '/'.
std::string relative_of(const std::string& location) {
    const auto star = location.find('*');
    std::string rel = star == std::string::npos ? location : location.substr(star + 1);
    std::replace(rel.begin(), rel.end(), '\\', '/');
    return rel;
}

bool path_is_forbidden_output(const fs::path& p) {
    std::string s = fs::absolute(p).generic_string();
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s.rfind("f:", 0) == 0 || s.find("/vizrt/") != std::string::npos;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: scene_export_xml <scene.peak> <pool-root> <out.xml> [--assets <dir>] [--fallback <pool-root>]... [--rel <name>] [--commit <id>]\n");
        return 2;
    }
    const fs::path scene_path = argv[1], pool = argv[2], out_xml = argv[3];
    fs::path assets_dir;
    std::vector<fs::path> fallbacks;
    std::string rel_name = scene_path.filename().string(), commit;
    for (int i = 4; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--assets" && i + 1 < argc) assets_dir = argv[++i];
        else if (a == "--fallback" && i + 1 < argc) fallbacks.push_back(argv[++i]);
        else if (a == "--rel" && i + 1 < argc) rel_name = argv[++i];
        else if (a == "--commit" && i + 1 < argc) commit = argv[++i];
        else { std::fprintf(stderr, "unknown argument %s\n", a.c_str()); return 2; }
    }
    if (path_is_forbidden_output(out_xml) || (!assets_dir.empty() && path_is_forbidden_output(assets_dir))) {
        std::fprintf(stderr, "refusing to write below F: or a vizrt folder\n");
        return 2;
    }

    int status = 0;
    try {
        const auto bytes = read_all(scene_path);
        const auto file = scene_save::load_scene_file(bytes);
        const auto loaded = peak::load(bytes);  // payload
        // geometry animation gate: pooled geometry files supply their animation end
        scene_save::SaveOptions options;
        options.geometry_animation_end = [&](const std::string& location) -> std::optional<double> {
            const auto path = pool / "GEOM" / (relative_of(location) + ".peak");
            std::error_code ec;
            if (!fs::exists(path, ec)) return std::nullopt;
            try {
                const auto g = scene_save::parse_geometry(peak::load(path).payload);
                return scene_save::animation_end(g, {});
            } catch (const std::exception&) {
                return std::nullopt;
            }
        };

        // 1. parse is lossless
        const auto rewritten = scene_save::write_scene(file.scene, options);
        const bool payload_identical = rewritten == loaded.payload;
        const bool file_identical = scene_save::write_scene_file(file.scene, file.header, options) == bytes;

        // 2. XML carries everything
        scene_xml::Stats exported;
        scene_xml::Node scene_node = scene_xml::export_scene(file.scene, exported);

        scene_xml::Node root;
        root.name = "vizScene";
        root.attrs = {{"format", "videlicet-scene-xml/1"}};
        root.children.push_back(leaf_node("source", {{"file", rel_name},
                                                     {"bytes", std::to_string(bytes.size())},
                                                     {"sha256", sha256_hex(bytes)},
                                                     {"peakKind", file.header.kind},
                                                     {"peakVersion", file.header.version},
                                                     {"peakBlockSize", std::to_string(file.header.block_size)},
                                                     {"peakFlags", std::to_string(file.header.flags)},
                                                     {"payloadBytes", std::to_string(loaded.payload.size())},
                                                     {"exporterCommit", commit}}));

        // assets
        struct Asset { scene_xml::AssetUse use; std::string status, detail, png; unsigned w = 0, h = 0; std::string source; };
        std::vector<Asset> assets;
        std::size_t exported_png = 0, missing = 0;
        for (const auto& use : exported.assets) {
            Asset a{use, "listed", "", "", 0, 0, ""};
            const std::string rel = relative_of(use.location);
            std::vector<fs::path> roots{pool};
            roots.insert(roots.end(), fallbacks.begin(), fallbacks.end());
            if (use.kind == "image") {
                bool done = false;
                for (std::size_t r = 0; r < roots.size() && !done; ++r) {
                    auto path = render::image_reference_path(roots[r], use.location);
                    path.make_preferred();
                    std::error_code ec;
                    if (!fs::exists(path, ec)) continue;
                    try {
                        const auto image = render::decode_image(peak::load(path));
                        a.w = image.width, a.h = image.height;
                        a.source = (r == 0 ? "pool: " : "FALLBACK: ") + path.string();
                        if (!assets_dir.empty()) {
                            const fs::path png = assets_dir / "image" / fs::path(rel + ".png");
                            fs::create_directories(png.parent_path());
                            // stored pixel rows are bottom-up (GL convention); a PNG is top-down
                            render::Image flipped = image;
                            for (unsigned y = 0; y < image.height; ++y)
                                std::memcpy(&flipped.rgba[std::size_t(y) * image.width * 4], &image.rgba[std::size_t(image.height - 1 - y) * image.width * 4], std::size_t(image.width) * 4);
                            render::save_png(png, flipped);
                            a.png = "image/" + rel + ".png";
                            a.status = "exported";
                            ++exported_png;
                        } else a.status = "decodable";
                        done = true;
                    } catch (const std::exception& e) {
                        a.status = "decode-failed";
                        a.detail = path.string() + ": " + e.what();
                        done = true;
                    }
                }
                if (!done) { a.status = "missing"; a.detail = "no Peak_Image file for this location in the pool or a fallback pool"; ++missing; }
                if (a.status == "decode-failed") ++missing;
            } else if (use.kind == "diskImage") {
                try {
                    const auto image = render::decode_image_reference(pool, use.location);
                    a.w = image.width, a.h = image.height;
                    a.status = "disk-image-decodable";
                    if (!assets_dir.empty()) {
                        const fs::path png = assets_dir / "diskImage" / fs::path(rel.substr(rel.find(':') == std::string::npos ? 0 : rel.find(':') + 1) + ".png");
                        fs::create_directories(png.parent_path());
                        render::Image flipped = image;
                        for (unsigned y = 0; y < image.height; ++y)
                            std::memcpy(&flipped.rgba[std::size_t(y) * image.width * 4], &image.rgba[std::size_t(image.height - 1 - y) * image.width * 4], std::size_t(image.width) * 4);
                        render::save_png(png, flipped);
                        a.png = png.generic_string().substr(assets_dir.generic_string().size() + 1);
                        a.status = "exported";
                        ++exported_png;
                    }
                } catch (const std::exception& e) {
                    a.status = "missing";
                    a.detail = e.what();
                    ++missing;
                }
            } else {
                const char* folder = use.kind == "font" ? "FONT" : use.kind == "geometry" ? "GEOM" : "MATERIAL";
                auto path = pool / folder / fs::path(rel + ".peak");
                path.make_preferred();
                std::error_code ec;
                if (fs::exists(path, ec)) { a.status = "listed"; a.source = "pool: " + path.string(); }
                else { a.status = "listed-not-found"; a.detail = "file not found in the pool"; }
            }
            assets.push_back(std::move(a));
        }
        scene_xml::Node refs;
        refs.name = "referencedAssets";
        for (const auto& a : assets) {
            std::string used;
            for (const auto& u : a.use.usedBy) used += (used.empty() ? "" : " ") + u;
            std::vector<std::pair<std::string, std::string>> at = {{"kind", a.use.kind}, {"location", a.use.location}, {"usedBy", used}, {"status", a.status}};
            if (!a.png.empty()) at.push_back({"png", a.png});
            if (a.w) { at.push_back({"width", std::to_string(a.w)}); at.push_back({"height", std::to_string(a.h)}); }
            if (!a.source.empty()) at.push_back({"source", a.source});
            if (!a.detail.empty()) at.push_back({"detail", a.detail});
            refs.children.push_back(leaf_node("asset", std::move(at)));
        }

        // serialise, re-read, import, compare
        scene_xml::Node doc_root = root;
        doc_root.children.push_back(refs);
        doc_root.children.push_back(scene_node);
        const std::string text = scene_xml::serialize(doc_root);
        const scene_xml::Node reparsed = scene_xml::parse(text);
        const scene_xml::Node* scene_back = nullptr;
        for (const auto& c : reparsed.children)
            if (c.name == "sceneDoc") scene_back = &c;
        scene_xml::Stats imported;
        bool model_equal = false, rewrite_equal = false;
        std::string import_error;
        if (scene_back) {
            try {
                const auto back = scene_xml::import_scene(*scene_back, imported);
                model_equal = back == file.scene;
                rewrite_equal = scene_save::write_scene(back, options) == loaded.payload;
            } catch (const std::exception& e) {
                import_error = e.what();
            }
        }
        const bool leaves_equal = exported.leaves == imported.leaves;

        // summary element (placed before the document)
        std::size_t channels = exported.channels;
        scene_xml::Node summary = leaf_node("summary", {{"containers", std::to_string(exported.containers)},
                                                        {"directors", std::to_string(exported.directors)},
                                                        {"channels", std::to_string(channels)},
                                                        {"keys", std::to_string(exported.keys)},
                                                        {"leafValues", std::to_string(exported.leaves)},
                                                        {"assetsReferenced", std::to_string(assets.size())},
                                                        {"imagesExported", std::to_string(exported_png)},
                                                        {"assetsMissing", std::to_string(missing)},
                                                        {"parseRewriteByteIdentical", file_identical ? "true" : "false"},
                                                        {"payloadRewriteIdentical", payload_identical ? "true" : "false"},
                                                        {"xmlRoundTripModelEqual", model_equal ? "true" : "false"},
                                                        {"xmlRoundTripPayloadIdentical", rewrite_equal ? "true" : "false"},
                                                        {"leavesExportedEqualImported", leaves_equal ? "true" : "false"}});
        doc_root.children.insert(doc_root.children.begin() + 1, summary);
        const std::string final_text = scene_xml::serialize(doc_root);
        fs::create_directories(out_xml.parent_path().empty() ? fs::path(".") : out_xml.parent_path());
        {
            std::ofstream out(out_xml, std::ios::binary);
            out << final_text;
            if (!out) throw std::runtime_error("cannot write " + out_xml.string());
        }
        std::printf("%s containers=%zu directors=%zu channels=%zu keys=%zu leaves=%zu/%zu assets=%zu exported=%zu missing=%zu file_identical=%d payload_identical=%d model_equal=%d rewrite_equal=%d %s\n",
                    rel_name.c_str(), exported.containers, exported.directors, channels, exported.keys, exported.leaves, imported.leaves, assets.size(), exported_png, missing,
                    file_identical, payload_identical, model_equal, rewrite_equal, import_error.c_str());
        for (const auto& a : assets)
            if (a.status != "exported" && a.status != "listed" && a.status != "decodable") std::printf("  ASSET %s %s [%s] %s\n", a.use.kind.c_str(), a.use.location.c_str(), a.status.c_str(), a.detail.c_str());
        for (const auto& a : assets)
            if (a.source.rfind("FALLBACK", 0) == 0) std::printf("  FALLBACK %s -> %s\n", a.use.location.c_str(), a.source.c_str());
        if (!(payload_identical && model_equal && rewrite_equal && leaves_equal)) status = 3;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "scene_export_xml: %s\n", e.what());
        return 1;
    }
    return status;
}
