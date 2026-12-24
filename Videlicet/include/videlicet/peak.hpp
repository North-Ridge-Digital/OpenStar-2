#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace videlicet::peak {

struct Header {
    std::uint16_t type_id = 0;
    std::string kind;
    std::string version;
    std::uint32_t block_size = 0;
    std::uint32_t flags = 0;
};

struct Chunk {
    std::size_t file_offset = 0;
    std::uint32_t stored_size = 0;
    std::size_t decoded_size = 0;
    bool raw = false;
};

struct File {
    Header header;
    std::vector<Chunk> chunks;
    std::vector<std::uint8_t> payload;
};

// Throws std::runtime_error for malformed or unreadable input.
File load(std::span<const std::uint8_t> bytes);
File load(const std::filesystem::path& path);

struct TagNode {
    std::uint8_t group = 0;
    std::uint8_t subtype = 0;
    std::size_t parent = 0;
    std::vector<std::size_t> children;
    std::vector<std::uint8_t> raw;
};

// Nodes live in an index-addressed arena; index 0 is a synthetic root.
struct TagTree {
    std::vector<TagNode> nodes;
    std::size_t recovered_ancestor_closes = 0;
    std::size_t recovered_duplicate_closes = 0;
    std::size_t recovered_orphan_child_closes = 0;
};

// Throws std::runtime_error for truncated tags, leaves or unclosed nodes.
TagTree parse_tags(std::span<const std::uint8_t> payload);

}  // namespace videlicet::peak
