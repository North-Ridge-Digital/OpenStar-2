#pragma once
#include "videlicet/peak.hpp"
#include <cstdint>
#include <span>
#include <vector>

namespace videlicet::peak {
// Modern 36-byte little-endian header; compression is flags byte 1 (0..9).
// Returns bytes only, with no filesystem overwrite or pool-save side effects.
std::vector<std::uint8_t> encode_file(const Header& header,std::span<const std::uint8_t> payload);
// evFile's FE token/data writer. Explicit event ordering avoids pretending the
// reader's recovered TagTree preserves arbitrary original byte ordering.
class TagWriter {
public:
    void begin(std::uint16_t token);
    void data(std::span<const std::uint8_t> bytes);
    // Fixed-grammar fields whose native writer emits no complement token.
    void leaf(std::uint16_t token,std::span<const std::uint8_t> bytes);
    void end(std::uint16_t token);
    // A complement token the native writer emits without a matching begin on this writer's stack (SCENETREE::save_loop writes
    // one ~0303 per sibling list, GeoRefHdr::Save closes 2406 for 2407). Deliberate and explicit; end() stays strict.
    void unchecked_end(std::uint16_t token);
    std::vector<std::uint8_t> finish() &&;
private:
    void token(std::uint16_t value);
    std::vector<std::uint8_t> bytes_;
    std::vector<std::uint16_t> stack_;
};
}
