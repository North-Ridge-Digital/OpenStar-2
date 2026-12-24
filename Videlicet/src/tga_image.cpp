#include "videlicet/tga_image.hpp"

#include <fstream>
#include <iterator>

namespace videlicet::runtime {
namespace {
// A FILE* over a byte buffer: fread of one byte fails at the end, fseek never fails (the C runtime lets a seek pass the end).
struct Stream {
    const std::vector<std::uint8_t>& bytes;
    std::size_t at = 0;
    bool read(std::uint8_t& value) {
        if (at >= bytes.size()) return false;
        value = bytes[at++];
        return true;
    }
    void skip(std::size_t count) { at += count; }
};

// tga_get_pixel 0072DDC0: bytes_per_pix bytes little endian; a failed read resets the value to 0 (and the next bytes are added again); with a colormap the value indexes it
unsigned get_pixel(Stream& in, unsigned bytes_per_pix, const std::vector<std::uint8_t>* colormap, unsigned entry_bytes) {
    std::uint32_t value = 0;
    unsigned shift = 0;
    for (unsigned i = 0; i < bytes_per_pix; ++i, shift += 8) {
        std::uint8_t b = 0;
        if (in.read(b)) value += std::uint32_t(b) << (shift & 31);
        else value = 0;
    }
    if (!colormap) return value;
    std::uint32_t result = 0;
    shift = 0;
    const std::size_t base = std::size_t(value) * entry_bytes;
    for (unsigned i = 0; i < entry_bytes; ++i, shift += 8) {
        const std::size_t index = base + i;
        const std::uint32_t b = index < colormap->size() ? (*colormap)[index] : 0u;  // the original reads past its colormap here
        result += b << (shift & 31);
    }
    return result;
}

// tga_convert_color 0072DE50: the stored pixel (B | G << 8 | R << 16 | A << 24 for 32 bit) becomes the bytes R, G, B, A (in memory order) of an unsigned
unsigned convert_color(std::uint32_t pixel, unsigned bits, unsigned alphabits, unsigned format) {
    constexpr double kFive = 8.225799560546875;
    constexpr double kSix = 4.047599792480469;
    if (bits == 15 || (bits == 16 && alphabits == 1)) {
        const auto r = std::uint8_t(int(double((pixel >> 10) & 0x1F) * kFive));
        const auto g = std::uint8_t(int(double((pixel >> 5) & 0x1F) * kFive));
        const auto b = std::uint32_t(int(kFive * double(pixel & 0x1F)));
        pixel = 0xFF000000u + (std::uint32_t(r) << 16) + (std::uint32_t(g) << 8) + b;
    } else if (bits == 16) {
        const auto r = std::uint8_t(int(double(std::uint16_t(pixel) >> 11) * kFive));
        const auto g = std::uint8_t(int(double((pixel >> 5) & 0x3F) * kSix));
        const auto b = std::uint32_t(int(kFive * double(pixel & 0x1F)));
        pixel = 0xFF000000u + (std::uint32_t(r) << 16) + (std::uint32_t(g) << 8) + b;
    } else if (bits == 24) {
        pixel |= 0xFF000000u;
    }
    const std::uint32_t red = (pixel >> 16) & 0xFF, green = (pixel >> 8) & 0xFF, blue = pixel & 0xFF, alpha = pixel >> 24;
    std::uint32_t result = red | (green << 8) | (blue << 16) | (alpha << 24);
    if (format == 3) result &= 0xFFFFFFu;
    return result;
}

// tga_write_pixel_to_mem 0072DD20: the buffer is bottom row first; bits 4 and 5 of the descriptor select the stored origin.
// Origin 1 (right to left, bottom up) divides the pixel number by the height, not the width (the original's behaviour, kept).
void write_pixel(std::vector<std::uint8_t>& dat, unsigned descriptor, std::uint32_t number, std::uint32_t w, std::uint32_t h, std::uint32_t pixel, unsigned format) {
    std::uint32_t x, y;
    switch ((descriptor >> 4) & 3) {
    case 0: x = number % w; y = number / w; break;
    case 1: x = w - number % w - 1; y = number / h; break;
    case 2: x = number % w; y = h - number / w - 1; break;
    default: x = w - number % w - 1; y = h - number / w - 1; break;
    }
    const std::size_t at = std::size_t(format) * (std::size_t(x) + std::size_t(w) * y);  // 32 bit arithmetic in the original
    for (unsigned i = 0; i < format; ++i)
        if (at + i < dat.size()) dat[at + i] = std::uint8_t(pixel >> (8 * i));  // the original writes unchecked (a corrupt file overruns its buffer)
}
}  // namespace

TgaImage tga_load(const std::vector<std::uint8_t>& file, unsigned format) {
    TgaImage out;
    if (format < 3 || format > 4) { out.error = 3; return out; }
    if (file.size() < 18) { out.error = 1; return out; }
    const unsigned id_length = file[0], cmap_type = file[1], image_type = file[2];
    const unsigned cmap_first = file[3] | (file[4] << 8), cmap_length = file[5] | (file[6] << 8), cmap_bits = file[7];
    const unsigned width = file[12] | (file[13] << 8), height = file[14] | (file[15] << 8), bpp = file[16], descriptor = file[17];
    const std::uint32_t pixels = width * height;
    if (pixels == 0) { out.error = 11; return out; }
    const unsigned alpha_bits = descriptor & 0xF;
    Stream in{file, 18};
    in.skip(id_length);
    if (image_type == 0) { out.error = 5; return out; }
    std::vector<std::uint8_t> colormap;
    unsigned entry_bytes = 0;
    if (cmap_type != 0) {
        if (image_type == 3 || image_type == 11) { out.error = 6; return out; }
        if (cmap_bits != 15 && cmap_bits != 16 && cmap_bits != 24 && cmap_bits != 32) { out.error = 7; return out; }
        entry_bytes = (cmap_bits & 7) ? (cmap_bits - (cmap_bits & 7) + 8) >> 3 : cmap_bits >> 3;
        colormap.assign(std::size_t(cmap_length) * entry_bytes, 0);
        for (unsigned entry = 0; entry < cmap_length; ++entry) {
            // the original seeks first_entry * entry size before EVERY entry it reads, not once
            if (cmap_first != 0) in.skip(std::size_t(entry_bytes) * cmap_first);
            std::uint32_t value = 0;
            unsigned shift = 0;
            for (unsigned i = 0; i < entry_bytes; ++i, shift += 8) {
                std::uint8_t b = 0;
                if (!in.read(b)) { out.error = 8; return out; }
                value += std::uint32_t(b) << (shift & 31);
            }
            for (unsigned i = 0, s = 0; i < entry_bytes; ++i, s += 8) colormap[std::size_t(entry) * entry_bytes + i] = std::uint8_t(value >> s);
        }
    }
    unsigned bytes_per_pixel = (bpp & 7) ? (bpp - (bpp & 7) + 8) >> 3 : bpp >> 3;
    if (bytes_per_pixel == 0) bytes_per_pixel = 1;
    const unsigned color_bits = cmap_type != 0 ? cmap_bits : bpp;
    const std::vector<std::uint8_t>* map = cmap_type != 0 ? &colormap : nullptr;
    out.data.assign(std::size_t(format) * pixels, 0);  // the original's malloc is not cleared; pixels the file does not cover are undefined there
    switch (image_type) {
    case 1: case 2: case 3:
        for (std::uint32_t j = 0; j < pixels; ++j)
            write_pixel(out.data, descriptor, j, width, height, convert_color(get_pixel(in, bytes_per_pixel, map, entry_bytes), color_bits, alpha_bits, format), format);
        break;
    case 9: case 10: case 11: {
        std::uint32_t done = 0;
        while (done < pixels) {
            std::uint8_t header = 1;
            if (!in.read(header)) header = 1;
            std::uint32_t count;
            if (!(header & 0x80)) {
                count = (header & 0x7Fu) + 1;
                for (std::uint32_t k = 0; k < count; ++k)
                    write_pixel(out.data, descriptor, done + k, width, height, convert_color(get_pixel(in, bytes_per_pixel, map, entry_bytes), color_bits, alpha_bits, format), format);
            } else {
                const auto pixel = convert_color(get_pixel(in, bytes_per_pixel, map, entry_bytes), color_bits, alpha_bits, format);
                count = std::uint8_t((header & 0x7Fu) + 1);
                for (std::uint32_t k = 0; k < count; ++k) write_pixel(out.data, descriptor, done + k, width, height, pixel, format);
            }
            done += count;
        }
        break;
    }
    default:
        out.data.clear();
        out.error = 10;
        return out;
    }
    out.width = width;
    out.height = height;
    out.channels = format;
    return out;
}

TgaImage tga_load(const std::filesystem::path& path, unsigned channels) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        TgaImage out;
        out.error = 2;
        return out;
    }
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return tga_load(bytes, channels);
}

bool does_image_have_alpha(const std::uint8_t* rgba, unsigned width, unsigned height) {
    const std::size_t count = std::size_t(width) * height;
    for (std::size_t i = 1; i < count; ++i)
        if (rgba[i * 4 + 3] != rgba[(i - 1) * 4 + 3]) return true;
    return false;
}
}  // namespace videlicet::runtime
