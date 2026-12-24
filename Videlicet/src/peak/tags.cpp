#include "videlicet/peak.hpp"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace videlicet::peak {
namespace {

enum class LeafKind { none, pstr, u8, u32, f32, f64, three_u32, three_f32,
                      u32_optional_close, f32_optional_close };

LeafKind leaf_kind(std::uint8_t group, std::uint8_t subtype) {
    const auto tag = (static_cast<unsigned>(group) << 8) | subtype;
    switch (tag) {
        // GeoRefUnprojected::Save 4D99F0 omits these field complements.
        case 0x2a08: case 0x2a09: case 0x2a0a: case 0x2a0b:
            return LeafKind::f64;
        case 0x021e: case 0x0220: case 0x023e: case 0x0c1f: case 0x0a05:
            return LeafKind::pstr;
        case 0x0224: case 0x0c26: case 0x0c27:
            return LeafKind::u8;
        case 0x0221: case 0x0223: case 0x0242: case 0x025d: case 0x025f:
        case 0x0261: case 0x026b: case 0x0408: case 0x0409: case 0x0c28:
        case 0x0e01: case 0x0e03: case 0x0e04: case 0x0e06: case 0x0e07:
            return LeafKind::u32;
        // proceduralImageData::Save 0061BB90 (071D) and the type Saves 0061BC50 / 0061BD30 / 0061BD60 / 0061BDF0 write these without a complement
        case 0x071d: case 0x0726: case 0x0727: case 0x0728: case 0x0729: case 0x072a: case 0x072b: case 0x072c: case 0x072d: case 0x0732:
        case 0x0738: case 0x0739: case 0x073a: case 0x073b: case 0x073c: case 0x073d: case 0x0741: case 0x0742: case 0x0743: case 0x0744: case 0x0745:
            return LeafKind::u32;
        case 0x0222: case 0x026a: case 0x0c02: case 0x0e02: case 0x0e05:
            return LeafKind::f32;
        case 0x0265: case 0x0266:
            return LeafKind::three_u32;
        case 0x0267:
            return LeafKind::three_f32;
        case 0x0215: case 0x021c: case 0x0272: case 0x023b: case 0x0601:
            return LeafKind::u32_optional_close;
        case 0x023a: case 0x0602:
            return LeafKind::f32_optional_close;
        default:
            return LeafKind::none;
    }
}

std::uint32_t le32(std::span<const std::uint8_t> data, std::size_t pos) {
    return static_cast<std::uint32_t>(data[pos]) |
           (static_cast<std::uint32_t>(data[pos + 1]) << 8) |
           (static_cast<std::uint32_t>(data[pos + 2]) << 16) |
           (static_cast<std::uint32_t>(data[pos + 3]) << 24);
}

bool is_close(std::uint8_t group, std::uint8_t subtype,
              const TagNode& node) {
    return group == static_cast<std::uint8_t>(~node.group) &&
           subtype == static_cast<std::uint8_t>(~node.subtype);
}

struct Leaf {
    std::vector<std::uint8_t> raw;
    std::size_t next = 0;
};

Leaf read_leaf(std::span<const std::uint8_t> data, std::size_t pos,
               LeafKind kind, std::uint8_t group, std::uint8_t subtype) {
    // Some writer paths close a fixed-grammar leaf explicitly, including
    // string references such as 0A 05. Consume that redundant complement.
    const bool optional_close = true;
    std::size_t length = 0;
    if (kind == LeafKind::pstr) {
        if (data.size() - pos < 4) throw std::runtime_error("truncated PEAK string length");
        length = le32(data, pos);
        pos += 4;
    } else if (kind == LeafKind::u8) {
        length = 1;
    } else if (kind == LeafKind::f64) {
        length = 8;
    } else if (kind == LeafKind::three_u32 || kind == LeafKind::three_f32) {
        length = 12;
    } else {
        length = 4;
    }
    if (length > data.size() - pos) throw std::runtime_error("truncated PEAK leaf");

    Leaf leaf;
    leaf.raw.reserve(length);
    while (pos < data.size() && (kind == LeafKind::pstr || leaf.raw.size() < length)) {
        if (data[pos] == 0xfe) {
            if (pos + 1 < data.size() && data[pos + 1] == 0xfe) {
                leaf.raw.push_back(0xfe);
                pos += 2;
                continue;
            }
            break;
        }
        leaf.raw.push_back(data[pos++]);
    }
    if (leaf.raw.size() < length) throw std::runtime_error("unterminated PEAK leaf");
    if (kind == LeafKind::pstr) leaf.raw.resize(length);
    if (optional_close && data.size() - pos >= 3 && data[pos] == 0xfe &&
        data[pos + 1] == static_cast<std::uint8_t>(~group) &&
        data[pos + 2] == static_cast<std::uint8_t>(~subtype)) {
        pos += 3;
    }
    leaf.next = pos;
    return leaf;
}

}  // namespace

TagTree parse_tags(std::span<const std::uint8_t> payload) {
    TagTree tree;
    tree.nodes.emplace_back();
    std::vector<std::size_t> stack{0};
    std::vector<std::uint8_t> pending_raw;
    std::size_t last_close_end = 0;
    std::uint8_t last_close_group = 0, last_close_subtype = 0;
    const auto flush = [&] {
        if (pending_raw.empty()) return;
        auto& raw = tree.nodes[stack.back()].raw;
        if (raw.empty()) raw.swap(pending_raw);  // no copy for the common single-run node
        else raw.insert(raw.end(), pending_raw.begin(), pending_raw.end());
        pending_raw.clear();
    };
    const auto add_node = [&](std::uint8_t group, std::uint8_t subtype,
                              std::vector<std::uint8_t> raw = {}) {
        const auto parent = stack.back();
        const auto index = tree.nodes.size();
        tree.nodes.push_back(TagNode{group, subtype, parent, {}, std::move(raw)});
        tree.nodes[parent].children.push_back(index);
        return index;
    };

    std::size_t pos = 0;
    while (pos < payload.size()) {
        if (payload[pos] != 0xfe) {
            // Copy the whole run up to the next 0xfe at once (byte-wise push_back
            // was ~55 ms for a 7.7 MB font payload).
            const auto run_end = static_cast<std::size_t>(
                std::find(payload.begin() + static_cast<std::ptrdiff_t>(pos), payload.end(), std::uint8_t{0xfe}) - payload.begin());
            pending_raw.insert(pending_raw.end(), payload.begin() + static_cast<std::ptrdiff_t>(pos),
                               payload.begin() + static_cast<std::ptrdiff_t>(run_end));
            pos = run_end;
            continue;
        }
        if (pos + 1 >= payload.size()) throw std::runtime_error("truncated PEAK tag");
        if (payload[pos + 1] == 0xfe) {
            pending_raw.push_back(0xfe);
            pos += 2;
            continue;
        }
        if (pos + 2 >= payload.size()) throw std::runtime_error("truncated PEAK tag");
        const auto group = payload[pos + 1];
        const auto subtype = payload[pos + 2];
        if (stack.size() > 1 && is_close(group, subtype, tree.nodes[stack.back()])) {
            flush();
            stack.pop_back();
            last_close_group = group;
            last_close_subtype = subtype;
            last_close_end = pos + 3;
            pos += 3;
            continue;
        }
        if (group == 0xfc && subtype == 0xfc &&
            tree.nodes[stack.back()].group == 0x03 &&
            tree.nodes[stack.back()].subtype == 0x02) {
            // Empty container lists can emit a 03 03 terminator without
            // an opening 03 03 group (seen in NullProduct scenes, and at the
            // end of embedded group-geometry trees inside a 06 00 record, e.g.
            // HD Azul NowMetroMap/ForecastMetroMap). This must take precedence
            // over ancestor recovery: an outer 03 03 list is usually open, and
            // recovering to it would discard the still-open 03 02 and 06 00.
            ++tree.recovered_orphan_child_closes;
            pos += 3;
            continue;
        }
        bool recovered = false;
        for (std::size_t depth = stack.size(); depth > 2; --depth) {
            if (is_close(group, subtype, tree.nodes[stack[depth - 2]])) {
                flush();
                stack.resize(depth - 2);
                ++tree.recovered_ancestor_closes;
                last_close_group = group;
                last_close_subtype = subtype;
                last_close_end = pos + 3;
                pos += 3;
                recovered = true;
                break;
            }
        }
        if (recovered) continue;
        if (pos == last_close_end && group == last_close_group &&
            subtype == last_close_subtype) {
            // Viz writers sometimes repeat a compound close immediately.
            ++tree.recovered_duplicate_closes;
            pos += 3;
            last_close_end = pos;
            continue;
        }
        if (group >= 0x80) {
            std::string context;
            for (const auto index : stack) {
                context += " " + std::to_string(tree.nodes[index].group) +
                           "," + std::to_string(tree.nodes[index].subtype);
            }
            throw std::runtime_error("unmatched PEAK close tag at byte " +
                                     std::to_string(pos) + " (" +
                                     std::to_string(group) + "," +
                                     std::to_string(subtype) + "); stack:" + context);
        }

        const auto kind = leaf_kind(group, subtype);
        if (kind != LeafKind::none) {
            auto leaf = read_leaf(payload, pos + 3, kind, group, subtype);
            flush();
            add_node(group, subtype, std::move(leaf.raw));
            pos = leaf.next;
            continue;
        }
        flush();
        stack.push_back(add_node(group, subtype));
        pos += 3;
    }
    flush();
    if (stack.size() != 1) throw std::runtime_error("unclosed PEAK tag nodes");
    return tree;
}

}  // namespace videlicet::peak
