#include "videlicet/psd_reader.hpp"

#include <cstring>

namespace videlicet::runtime::psd {
namespace {

// CVBinaryReader over the file's bytes, big endian (ResetMembers sets m_fileEndianess = BigEndian). fseek may move past the end; a read that finds fewer
// bytes than asked throws "ferror" (fread < n).
struct Reader {
    std::span<const std::uint8_t> data;
    long pos = 0;
    void need(long n) const {
        if (n < 0 || pos < 0 || pos > long(data.size()) || long(data.size()) - pos < n) throw Error("ferror");
    }
    std::uint8_t byte() {need(1); return data[std::size_t(pos++)];}
    // ReadShort returns a short; every caller sign extends it (movsx at 004F1514, 004F1529, 004F1891, 004F1BF9)
    int short_() {need(2); const int v = (data[std::size_t(pos)] << 8) | data[std::size_t(pos) + 1]; pos += 2; return std::int16_t(std::uint16_t(v));}
    int int_() {
        need(4);
        const std::uint32_t v = (std::uint32_t(data[std::size_t(pos)]) << 24) | (std::uint32_t(data[std::size_t(pos) + 1]) << 16) | (std::uint32_t(data[std::size_t(pos) + 2]) << 8) | data[std::size_t(pos) + 3];
        pos += 4;
        return std::int32_t(v);
    }
    // ReadChars 0053F020: n bytes as a C string (cut at the first NUL); n <= 0 is the empty string
    std::string chars(int n) {
        if (n <= 0) return {};
        need(n);
        std::string text(reinterpret_cast<const char*>(data.data()) + pos, std::size_t(n));
        pos += n;
        const auto nul = text.find('\0');
        if (nul != std::string::npos) text.resize(nul);
        return text;
    }
    // ReadBytes(int, vector&) 0053F200: a negative count reads nothing
    std::vector<std::uint8_t> bytes(int n) {
        if (n < 0) n = 0;
        need(n);
        std::vector<std::uint8_t> out(data.begin() + pos, data.begin() + pos + n);
        pos += n;
        return out;
    }
    void seek_cur(long offset) {pos += offset;}
    void seek_set(long offset) {pos = offset;}
};

struct ChannelInfo {
    int id = 0, length = 0;
};

// the pixel buffer of a record: operator new[] of bytes_per_pixel * height * width, or none when that is 0
std::vector<std::uint8_t> allocate(long long size) {
    if (size == 0) return {};
    if (size < 0 || size > (1ll << 31)) throw Error("bad allocation");  // INFERRED: operator new of a negative / huge size throws bad_alloc
    return std::vector<std::uint8_t>(std::size_t(size), 0);
}

}  // namespace

std::vector<std::uint8_t> unpack_bits(std::span<const std::uint8_t> compressed) {
    std::vector<std::uint8_t> out;
    std::size_t i = 0;
    const auto at = [&](std::size_t k) {
        if (k >= compressed.size()) throw Error("ferror");  // INFERRED: the original's checked vector index (__invalid_parameter_noinfo) ends the process
        return compressed[k];
    };
    while (i < compressed.size()) {
        const auto header = std::int8_t(compressed[i++]);
        if (std::uint8_t(header) > 0x7F) {
            if (header == std::int8_t(0x80)) continue;
            const auto d = at(i++);
            for (int n = 1 - header; n > 0; --n) out.push_back(d);
        } else {
            const std::size_t end = std::size_t(header) + i + 1;
            for (; i < end; ++i) out.push_back(at(i));
        }
    }
    return out;
}

std::vector<Layer> read_all(std::span<const std::uint8_t> file) {
    Reader in{file};
    // ReadHeader 004F1100
    if (in.chars(4) != "8BPS") throw Error("invalid signature -- not a valid photoshop file");
    in.short_();  // version
    in.seek_cur(6);
    Layer combined;
    combined.channels = in.short_();
    combined.bottom = in.int_();
    combined.right = in.int_();
    combined.bytes_per_pixel = combined.channels;
    in.short_();  // depth
    const int mode = in.short_();
    const int limit = mode == 1 ? 2 : 4;
    if (combined.bytes_per_pixel > limit) combined.bytes_per_pixel = limit;
    in.seek_cur(in.int_());  // colour mode data
    in.seek_cur(in.int_());  // image resources
    const int layer_and_mask = in.int_();
    const long image_data_pos = layer_and_mask + in.pos;
    int layer_count = 0;
    if (layer_and_mask > 0 && in.int_() > 0) {
        layer_count = in.short_();
        if (layer_count < 0) layer_count = -layer_count;
    }
    // ReadAll 004F1420: the layer records
    std::vector<Layer> layers;
    std::vector<std::vector<ChannelInfo>> channel_infos;
    for (int layer = 0; layer < layer_count; ++layer) {
        Layer rec;
        rec.top = in.int_();
        rec.left = in.int_();
        rec.bottom = in.int_();
        rec.right = in.int_();
        rec.channels = in.short_();
        std::vector<ChannelInfo> infos;
        for (int c = 0; c < rec.channels; ++c) {
            ChannelInfo info;
            info.id = in.short_();
            info.length = in.int_();
            infos.push_back(info);
        }
        in.int_();  // blend mode signature
        in.int_();  // blend mode key
        in.byte();  // opacity
        in.byte();  // clipping
        in.byte();  // flags
        in.byte();  // filler
        const int extra = in.int_();
        const long next = extra + in.pos;
        in.seek_cur(in.int_());  // layer mask data
        in.seek_cur(in.int_());  // blending ranges
        rec.name = in.chars(in.byte());
        if (rec.name.empty()) rec.name = layer != 0 ? "layer" + std::to_string(layer) : "Background";
        in.seek_set(next);
        layers.push_back(std::move(rec));
        channel_infos.push_back(std::move(infos));
    }
    // the channel image data of the layers
    for (int layer = 0; layer < layer_count; ++layer) {
        auto& rec = layers[std::size_t(layer)];
        const int height = rec.height(), width = rec.width();
        rec.bytes_per_pixel = rec.channels;
        rec.pixels = allocate((long long)width * height * rec.channels);
        for (const auto& info : channel_infos[std::size_t(layer)]) {
            const long end = info.length + in.pos;
            if (rec.pixels.empty() || unsigned(info.id + 1) > 3u) {
                in.seek_set(end);
                continue;
            }
            const bool rle = in.short_() == 1;
            std::vector<int> counts;
            if (rle) for (int row = 0; row < height; ++row) counts.push_back(in.short_());
            for (int row = 0; row < height; ++row) {
                const int target_row = height - 1 - row;
                std::size_t dst = std::size_t(target_row) * std::size_t(width) * std::size_t(rec.channels) + std::size_t(info.id < 0 ? rec.channels - 1 : info.id);
                const auto line = rle ? unpack_bits(in.bytes(counts[std::size_t(row)])) : in.bytes(width);
                if (int(line.size()) != width) throw Error("Error in image data section.");
                for (int x = 0; x < width; ++x, dst += std::size_t(rec.channels)) rec.pixels[dst] = line[std::size_t(x)];
            }
            in.seek_set(end);
        }
    }
    // the combined image at m_imageDataPos: the first bytes_per_pixel channels, rows bottom first
    in.seek_set(image_data_pos);
    const int width = combined.width(), height = combined.height(), bpp = combined.bytes_per_pixel;
    combined.pixels = allocate((long long)bpp * height * width);
    if (!combined.pixels.empty()) {
        const bool rle = in.short_() == 1;
        std::vector<int> counts;
        if (rle && height * combined.channels > 0)
            for (int k = 0; k < height * combined.channels; ++k) counts.push_back(in.short_());
        std::size_t line_counter = 0;
        for (int c = 0; c < bpp; ++c)
            for (int y = 0; y < height; ++y) {
                std::size_t dst = std::size_t(c) + std::size_t(width) * std::size_t(bpp) * std::size_t(height - 1 - y);
                if (rle && line_counter >= counts.size()) throw Error("ferror");  // INFERRED: checked vector index
                const auto line = rle ? unpack_bits(in.bytes(counts[line_counter])) : in.bytes(width);
                if (int(line.size()) != width) throw Error("Error in image data section.");
                for (int x = 0; x < width; ++x, dst += std::size_t(bpp)) combined.pixels[dst] = line[std::size_t(x)];
                ++line_counter;
            }
    }
    combined.name.clear();  // ReadHeader set it to "" before the copy into m_layers; "noname" is set on the member after the copy
    layers.push_back(std::move(combined));
    return layers;
}

}  // namespace videlicet::runtime::psd
