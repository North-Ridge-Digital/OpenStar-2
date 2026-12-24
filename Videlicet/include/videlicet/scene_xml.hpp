#pragma once
// Scene document <-> XML. One visitor (src/scene_xml.cpp) walks every member of doc::SceneDoc and either writes it as an XML attribute / element
// (export_scene) or reads it back (import_scene), so the two directions cannot drift apart. import_scene(export_scene(x)) == x is the lossless
// guarantee the exporter tool checks on every scene it writes. Attributes whose name starts with "x-" are annotations for human readers (derived
// values, tree paths, an escaped-text alias); the importer ignores them. No Win32, no OpenGL.
#include "videlicet/scene_doc.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace videlicet::scene_xml {

struct Node {
    std::string name;
    std::vector<std::pair<std::string, std::string>> attrs;  // in document order; values are decoded (not escaped)
    std::vector<Node> children;
    // Reader state (not part of the document).
    std::size_t pos = 0;
    std::vector<char> used;
};

struct AssetUse {
    std::string kind;      // image | font | geometry | material | diskImage
    std::string location;  // the string exactly as the scene stores it
    std::vector<std::string> usedBy;  // tree paths ("1/2/1") of the containers (or "scene")
};

struct Stats {
    std::size_t leaves = 0;      // scalar values written (export) or consumed (import)
    std::size_t containers = 0, directors = 0, channels = 0, keys = 0;
    std::vector<AssetUse> assets;
};

// The `<sceneDoc>` element holding every member of the document.
Node export_scene(const doc::SceneDoc& scene, Stats& stats);
// Throws std::runtime_error when an attribute or element is missing, or when the element carries a value the importer did not consume.
doc::SceneDoc import_scene(const Node& root, Stats& stats);

std::string serialize(const Node& root, bool declaration = true);  // UTF-8, two-space indent
Node parse(std::string_view xml);                                  // the subset serialize() produces (elements, attributes, comments)

// Escaped-string helpers (also used by the tool for its own attributes).
std::string xml_text(const std::string& bytes);  // display form: valid UTF-8 kept, other bytes mapped through Latin-1

}  // namespace videlicet::scene_xml
