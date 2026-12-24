#include "videlicet/peak.hpp"

#include <array>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>

#include <zlib.h>

namespace videlicet::peak {
namespace {

constexpr std::size_t header_size = 36;
constexpr std::uint16_t magic = 1998;
constexpr std::uint32_t corpus_block_size = 102400;

std::uint16_t le16(std::span<const std::uint8_t> data, std::size_t at) {
    return static_cast<std::uint16_t>(data[at] | (data[at + 1] << 8));
}

std::uint32_t le32(std::span<const std::uint8_t> data, std::size_t at) {
    return static_cast<std::uint32_t>(data[at]) |
           (static_cast<std::uint32_t>(data[at + 1]) << 8) |
           (static_cast<std::uint32_t>(data[at + 2]) << 16) |
           (static_cast<std::uint32_t>(data[at + 3]) << 24);
}

std::uint32_t be32(std::span<const std::uint8_t> data, std::size_t at) {
    return (static_cast<std::uint32_t>(data[at]) << 24) |
           (static_cast<std::uint32_t>(data[at + 1]) << 16) |
           (static_cast<std::uint32_t>(data[at + 2]) << 8) |
           static_cast<std::uint32_t>(data[at + 3]);
}

std::string nul_string(std::span<const std::uint8_t> data) {
    std::size_t size = 0;
    while (size < data.size() && data[size] != 0) ++size;
    return {reinterpret_cast<const char*>(data.data()), size};
}

}  // namespace

File load(std::span<const std::uint8_t> bytes) {
    if (bytes.size() < header_size) throw std::runtime_error("truncated PEAK header");

    File result;
    result.header.type_id = le16(bytes, 0);
    if (le16(bytes, 2) != magic) throw std::runtime_error("bad PEAK magic");
    result.header.kind = nul_string(bytes.subspan(4, 18));
    result.header.version = nul_string(bytes.subspan(22, 6));
    result.header.block_size = le32(bytes, 28);
    result.header.flags = le32(bytes, 32);
    if (result.header.block_size != corpus_block_size) {
        throw std::runtime_error("unsupported PEAK block size");
    }

    // evFile::WriteFile/ReadFile: compression zero is a plain payload, not a
    // sequence of raw-marked compressed-stream chunks.
    if(((result.header.flags>>8)&255)==0) {
        const auto size=bytes.size()-header_size;
        if(size>std::numeric_limits<std::uint32_t>::max())
            throw std::runtime_error("plain PEAK payload exceeds supported size");
        result.payload.assign(bytes.begin()+header_size,bytes.end());
        result.chunks.push_back({header_size,static_cast<std::uint32_t>(size),size,true});
        return result;
    }

    std::size_t pos = header_size;
    while (pos < bytes.size()) {
        if (bytes.size() - pos < 8) throw std::runtime_error("trailing PEAK chunk header");
        const std::uint32_t stored = le32(bytes, pos);
        const std::uint32_t mode = be32(bytes, pos + 4);
        if (stored > bytes.size() - pos - 8) throw std::runtime_error("PEAK chunk overruns file");
        const auto encoded = bytes.subspan(pos + 8, stored);
        Chunk chunk{pos, stored, 0, mode == 0xffffffffU};

        if (chunk.raw) {
            if (stored > result.header.block_size) {
                throw std::runtime_error("raw PEAK chunk exceeds block size");
            }
            result.payload.insert(result.payload.end(), encoded.begin(), encoded.end());
            chunk.decoded_size = stored;
        } else {
            if (mode != stored) throw std::runtime_error("PEAK chunk length mismatch");
            std::array<std::uint8_t, corpus_block_size> decoded{};
            uLongf decoded_size = decoded.size();
            const int status = uncompress(decoded.data(), &decoded_size,
                                          encoded.data(), encoded.size());
            if (status != Z_OK) throw std::runtime_error("PEAK zlib chunk decode failed");
            result.payload.insert(result.payload.end(), decoded.begin(),
                                  decoded.begin() + static_cast<std::size_t>(decoded_size));
            chunk.decoded_size = static_cast<std::size_t>(decoded_size);
        }
        result.chunks.push_back(chunk);
        pos += 8 + stored;
    }
    if (result.chunks.empty()) throw std::runtime_error("PEAK file has no chunks");
    return result;
}

File load(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) throw std::runtime_error("cannot open PEAK file: " + path.string());
    const auto end = input.tellg();
    if (end < 0) throw std::runtime_error("cannot size PEAK file: " + path.string());
    const auto size = static_cast<std::uintmax_t>(end);
    if (size > std::numeric_limits<std::size_t>::max()) {
        throw std::runtime_error("PEAK file is too large");
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char*>(bytes.data()),
                    static_cast<std::streamsize>(bytes.size()))) {
        throw std::runtime_error("cannot read PEAK file: " + path.string());
    }
    return load(bytes);
}

}  // namespace videlicet::peak
