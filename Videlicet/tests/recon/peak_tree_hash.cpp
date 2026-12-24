// Hashes the parsed tag tree of every PEAK file under a directory (FNV-1a over node
// group/subtype/parent/children/raw and the recovery counters), to compare two builds
// of peak::parse_tags byte for byte.
//   peak_tree_hash <directory> [extension=.peak]
#include "videlicet/peak.hpp"
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>

namespace {
void mix(std::uint64_t& h, std::uint64_t v) {
    for (int i = 0; i < 8; ++i) {
        h ^= (v >> (8 * i)) & 0xff;
        h *= 1099511628211ull;
    }
}
}

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    const std::string extension = argc > 2 ? argv[2] : ".peak";
    std::uint64_t total = 14695981039346656037ull;
    std::size_t files = 0, failed = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(argv[1])) {
        if (!entry.is_regular_file() || entry.path().extension() != extension) continue;
        try {
            const auto file = videlicet::peak::load(entry.path());
            const auto tree = videlicet::peak::parse_tags(file.payload);
            std::uint64_t h = 14695981039346656037ull;
            for (const auto& n : tree.nodes) {
                mix(h, n.group); mix(h, n.subtype); mix(h, n.parent);
                for (const auto c : n.children) mix(h, c);
                mix(h, n.children.size());
                for (const auto b : n.raw) { h ^= b; h *= 1099511628211ull; }
                mix(h, n.raw.size());
            }
            mix(h, tree.recovered_ancestor_closes); mix(h, tree.recovered_duplicate_closes); mix(h, tree.recovered_orphan_child_closes);
            mix(total, h);
            ++files;
        } catch (const std::exception&) {
            ++failed;
            mix(total, 0xdead);
        }
    }
    std::cout << "files=" << files << " unparsable=" << failed << " hash=" << std::hex << total << "\n";
}
