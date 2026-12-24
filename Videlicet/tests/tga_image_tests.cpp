// tga_load (_tga_load 0072E0F0 and its helpers): hand-built TGA files per the file format, decoded again and compared with an independent expectation.
#include "videlicet/tga_image.hpp"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

using videlicet::runtime::tga_load;
using Bytes = std::vector<std::uint8_t>;

namespace {
int failures = 0;
void require(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::cerr << "FAIL: " << what << '\n';
    }
}

struct Pixel { std::uint8_t r, g, b, a; };

constexpr unsigned kW = 4, kH = 3;

// the picture as the viewer sees it, row 0 on top
Pixel logical(unsigned row, unsigned col) {
    return Pixel{std::uint8_t(10 + row * 40 + col * 3), std::uint8_t(20 + row * 17 + col * 29), std::uint8_t(250 - row * 31 - col * 11), std::uint8_t(30 + row * 50 + col * 20)};
}

Bytes header(unsigned id_length, unsigned cmap_type, unsigned image_type, unsigned cmap_first, unsigned cmap_length, unsigned cmap_bits, unsigned w, unsigned h, unsigned bpp, unsigned descriptor) {
    return Bytes{std::uint8_t(id_length), std::uint8_t(cmap_type), std::uint8_t(image_type), std::uint8_t(cmap_first), std::uint8_t(cmap_first >> 8), std::uint8_t(cmap_length), std::uint8_t(cmap_length >> 8),
                 std::uint8_t(cmap_bits), 0, 0, 0, 0, std::uint8_t(w), std::uint8_t(w >> 8), std::uint8_t(h), std::uint8_t(h >> 8), std::uint8_t(bpp), std::uint8_t(descriptor)};
}

// the position (column, row from the top) of the n-th stored pixel: bit 4 of the descriptor = right to left, bit 5 = top to bottom (the TGA specification)
void stored_position(unsigned n, unsigned descriptor, unsigned& col, unsigned& row) {
    const unsigned c = n % kW, r = n / kW;
    col = (descriptor & 0x10) ? kW - 1 - c : c;
    row = (descriptor & 0x20) ? r : kH - 1 - r;
}

// the expected buffer: the bottom row first
Bytes expected(unsigned channels, bool force_alpha) {
    Bytes out;
    for (unsigned brow = 0; brow < kH; ++brow)
        for (unsigned col = 0; col < kW; ++col) {
            const auto p = logical(kH - 1 - brow, col);
            out.push_back(p.r);
            out.push_back(p.g);
            out.push_back(p.b);
            if (channels == 4) out.push_back(force_alpha ? 255 : p.a);
        }
    return out;
}

Bytes plain32(unsigned descriptor) {
    auto file = header(0, 0, 2, 0, 0, 0, kW, kH, 32, descriptor);
    for (unsigned n = 0; n < kW * kH; ++n) {
        unsigned col, row;
        stored_position(n, descriptor, col, row);
        const auto p = logical(row, col);
        file.insert(file.end(), {p.b, p.g, p.r, p.a});
    }
    return file;
}

Bytes plain24(unsigned descriptor, unsigned id_length = 0) {
    auto file = header(id_length, 0, 2, 0, 0, 0, kW, kH, 24, descriptor);
    for (unsigned i = 0; i < id_length; ++i) file.push_back(0xEE);
    for (unsigned n = 0; n < kW * kH; ++n) {
        unsigned col, row;
        stored_position(n, descriptor, col, row);
        const auto p = logical(row, col);
        file.insert(file.end(), {p.b, p.g, p.r});
    }
    return file;
}

void test_truecolor() {
    for (const unsigned descriptor : {0x08u, 0x28u, 0x18u, 0x38u}) {  // the four origins
        const auto file = plain32(descriptor);
        const auto rgba = tga_load(file, 4);
        require(rgba.error == 0 && rgba.width == kW && rgba.height == kH && rgba.channels == 4, "32 bit loads, descriptor " + std::to_string(descriptor));
        // origin 1 (right to left, bottom up) divides by the height, so the 4 x 3 file is not placed like the others: only the other origins are compared here
        if ((descriptor & 0x30) != 0x10) require(rgba.data == expected(4, false), "32 bit pixels, descriptor " + std::to_string(descriptor));
        const auto rgb = tga_load(file, 3);
        if ((descriptor & 0x30) != 0x10) require(rgb.error == 0 && rgb.data == expected(3, false), "32 bit as RGB, descriptor " + std::to_string(descriptor));
    }
    for (const unsigned descriptor : {0x00u, 0x20u, 0x30u}) {
        const auto file = plain24(descriptor, descriptor == 0x20 ? 5 : 0);
        const auto rgba = tga_load(file, 4);
        require(rgba.error == 0 && rgba.data == expected(4, true), "24 bit has alpha 255, descriptor " + std::to_string(descriptor));
        require(tga_load(file, 3).data == expected(3, false), "24 bit as RGB, descriptor " + std::to_string(descriptor));
    }
}

// origin 1 on a square picture is placed like any other (the division by the height is the width then)
void test_square_right_to_left_bottom_up() {
    const unsigned s = 3;
    Bytes file = header(0, 0, 2, 0, 0, 0, s, s, 24, 0x10);
    // stored: bottom row first, each row right to left; pixel value encodes (col, brow)
    for (unsigned n = 0; n < s * s; ++n) {
        const unsigned col = s - 1 - n % s, brow = n / s;
        file.insert(file.end(), {std::uint8_t(brow), std::uint8_t(col), std::uint8_t(7)});
    }
    const auto image = tga_load(file, 3);
    bool same = image.error == 0 && image.data.size() == s * s * 3;
    for (unsigned brow = 0; same && brow < s; ++brow)
        for (unsigned col = 0; col < s; ++col) {
            const auto at = (std::size_t(brow) * s + col) * 3;
            same = same && image.data[at] == 7 && image.data[at + 1] == col && image.data[at + 2] == brow;  // file bytes B, G, R = brow, col, 7
        }
    require(same, "square right-to-left bottom-up picture");
}

void test_origin_one_divides_by_height() {
    // 4 wide, 3 high: pixel n goes to row n / 3 (the original divides by the height); rows 3 and above fall outside the buffer
    Bytes file = header(0, 0, 2, 0, 0, 0, kW, kH, 24, 0x10);
    for (unsigned n = 0; n < kW * kH; ++n) file.insert(file.end(), {0, 0, std::uint8_t(n + 1)});  // R = n + 1
    const auto image = tga_load(file, 3);
    require(image.error == 0 && image.data.size() == kW * kH * 3, "origin 1 loads");
    // n = 5: x = 4 - 5 % 4 - 1 = 2, y = 5 / 3 = 1 -> the pixel at (2, 1)
    const auto at = (1 * kW + 2) * 3;
    require(image.data[at] == 6, "origin 1: pixel 5 sits at x 2, row 1 (division by the height)");
    require(image.data[(0 * kW + 3) * 3] == 1, "origin 1: pixel 0 sits at x 3, row 0");
    // pixel 3 (R = 4): x = 4 - 3 - 1 = 0, y = 3 / 3 = 1 (dividing by the width would give row 0)
    require(image.data[(1 * kW + 0) * 3] == 4, "origin 1: pixel 3 sits at x 0, row 1 (division by the height)");
}

void test_high_colour() {
    // 16 bit without alpha bits: 5-6-5, the channel scale factors of tga_convert_color (8.2258 and 4.0476, truncated)
    Bytes file = header(0, 0, 2, 0, 0, 0, 2, 1, 16, 0x00);
    const auto put = [&](unsigned r5, unsigned g6, unsigned b5) {
        const unsigned value = (r5 << 11) | (g6 << 5) | b5;
        file.push_back(std::uint8_t(value));
        file.push_back(std::uint8_t(value >> 8));
    };
    put(31, 63, 31);
    put(1, 2, 3);
    auto image = tga_load(file, 4);
    require(image.error == 0 && image.data.size() == 8, "565 loads");
    require(image.data[0] == 254 && image.data[1] == 254 && image.data[2] == 254 && image.data[3] == 255, "565 white: 31 * 8.2258 = 254");
    require(image.data[4] == 8 && image.data[5] == 8 && image.data[6] == 24 && image.data[7] == 255, "565 low values: 1 -> 8, 2 * 4.0476 -> 8, 3 -> 24");
    // 16 bit with one alpha bit in the descriptor: 5-5-5; alpha is 255 whatever the stored top bit
    file = header(0, 0, 2, 0, 0, 0, 1, 1, 16, 0x01);
    const unsigned v555 = (31u << 10) | (16u << 5) | 4u;
    file.push_back(std::uint8_t(v555));
    file.push_back(std::uint8_t(v555 >> 8));
    image = tga_load(file, 4);
    require(image.error == 0 && image.data == Bytes({254, 131, 32, 255}), "555: 31 -> 254, 16 -> 131, 4 -> 32");
    // bpp 15 is 5-5-5 as well
    file = header(0, 0, 2, 0, 0, 0, 1, 1, 15, 0x00);
    file.push_back(std::uint8_t(v555));
    file.push_back(std::uint8_t(v555 >> 8));
    require(tga_load(file, 4).data == Bytes({254, 131, 32, 255}), "15 bit");
}

void test_rle() {
    // 24 bit RLE, bottom-left origin: a raw packet of 3 pixels, a repeat packet of 5, a raw packet of 1, a repeat packet of 3 (12 pixels)
    Bytes file = header(0, 0, 10, 0, 0, 0, kW, kH, 24, 0x00);
    file.push_back(2);
    for (unsigned i = 0; i < 3; ++i) file.insert(file.end(), {std::uint8_t(i), std::uint8_t(i + 1), std::uint8_t(i + 2)});  // B G R
    file.push_back(0x80 | 4);
    file.insert(file.end(), {9, 8, 7});
    file.push_back(0);
    file.insert(file.end(), {50, 60, 70});
    file.push_back(0x80 | 2);
    file.insert(file.end(), {1, 2, 3});
    const auto image = tga_load(file, 3);
    require(image.error == 0, "rle loads");
    Bytes want;
    for (unsigned i = 0; i < 3; ++i) want.insert(want.end(), {std::uint8_t(i + 2), std::uint8_t(i + 1), std::uint8_t(i)});
    for (unsigned i = 0; i < 5; ++i) want.insert(want.end(), {7, 8, 9});
    want.insert(want.end(), {70, 60, 50});
    for (unsigned i = 0; i < 3; ++i) want.insert(want.end(), {3, 2, 1});
    require(image.data == want, "rle pixels (R, G, B in the bottom-first buffer)");
    // a short file: missing packet headers read as 1 (a raw packet of 2 pixels) and missing pixel bytes as 0
    Bytes shortfile = header(0, 0, 10, 0, 0, 0, 2, 1, 24, 0x00);
    const auto cut = tga_load(shortfile, 3);
    require(cut.error == 0 && cut.data == Bytes(6, 0), "a truncated rle file loads as black");
}

void test_colormap() {
    // type 1: 8 bit indices into a 24 bit colormap of 3 entries
    Bytes file = header(0, 1, 1, 0, 3, 24, 2, 2, 8, 0x00);
    file.insert(file.end(), {1, 2, 3,  4, 5, 6,  7, 8, 9});  // entries B G R
    file.insert(file.end(), {2, 0, 1, 2});
    const auto image = tga_load(file, 4);
    require(image.error == 0, "colormapped loads");
    require(image.data == Bytes({9, 8, 7, 255, 3, 2, 1, 255, 6, 5, 4, 255, 9, 8, 7, 255}), "colormapped pixels");
    // the same file without a colormap: the index is the colour (8 bit: the value lands in the blue byte, alpha 0)
    Bytes plain = header(0, 0, 1, 0, 0, 0, 1, 1, 8, 0x00);
    plain.push_back(5);
    const auto direct = tga_load(plain, 4);
    require(direct.error == 0 && direct.data == Bytes({0, 0, 5, 0}), "an 8 bit value without a colormap is the blue byte");
    // greyscale 8 bit (type 3) is converted the same way
    Bytes grey = header(0, 0, 3, 0, 0, 0, 1, 1, 8, 0x00);
    grey.push_back(200);
    require(tga_load(grey, 3).data == Bytes({0, 0, 200}), "grey 8 bit");
    // colormapped 16 bit entries (5-5-5 with alpha bit in the descriptor)
    Bytes file16 = header(0, 1, 1, 0, 1, 16, 1, 1, 8, 0x01);
    const unsigned entry = (31u << 10) | (16u << 5) | 4u;
    file16.push_back(std::uint8_t(entry));
    file16.push_back(std::uint8_t(entry >> 8));
    file16.push_back(0);
    require(tga_load(file16, 4).data == Bytes({254, 131, 32, 255}), "16 bit colormap entries");
}

void test_colormap_first_entry_and_small_bpp() {
    // the colormap loop seeks (first entry * entry size) before EVERY entry it reads, not once: with first = 1 and 3 byte entries each entry is preceded by 3 skipped bytes
    Bytes file = header(0, 1, 1, 1, 2, 24, 2, 1, 8, 0x00);
    file.insert(file.end(), {0xAA, 0xAA, 0xAA,  1, 2, 3,  0xBB, 0xBB, 0xBB,  4, 5, 6});  // skip, entry 0, skip, entry 1
    file.insert(file.end(), {1, 0});                                                      // indices
    const auto image = tga_load(file, 3);
    require(image.error == 0 && image.data == Bytes({6, 5, 4, 3, 2, 1}), "the colormap entries are read after a skip each");
    // a bits per pixel value of 0 still reads one byte per pixel (the byte count is raised to 1)
    Bytes zero = header(0, 0, 2, 0, 0, 0, 2, 1, 0, 0x00);
    zero.insert(zero.end(), {5, 6});
    require(tga_load(zero, 4).data == Bytes({0, 0, 5, 0, 0, 0, 6, 0}), "bpp 0 reads one byte per pixel");
}

void test_errors() {
    const auto good = plain24(0x00);
    require(tga_load(good, 2).error == 3 && tga_load(good, 5).error == 3, "format other than 3 and 4 is error 3");
    require(tga_load(Bytes(10, 0), 4).error == 1, "a short header is error 1");
    require(tga_load(header(0, 0, 2, 0, 0, 0, 0, 5, 24, 0), 4).error == 11, "width 0 is error 11");
    require(tga_load(header(0, 0, 0, 0, 0, 0, 2, 2, 24, 0), 4).error == 5, "image type 0 is error 5");
    require(tga_load(header(0, 1, 3, 0, 1, 24, 2, 2, 8, 0), 4).error == 6, "a grey image with a colormap is error 6");
    require(tga_load(header(0, 1, 1, 0, 1, 8, 2, 2, 8, 0), 4).error == 7, "colormap entries of 8 bits are error 7");
    require(tga_load(header(0, 1, 1, 0, 4, 24, 2, 2, 8, 0), 4).error == 8, "a short colormap is error 8");
    require(tga_load(header(0, 0, 4, 0, 0, 0, 2, 2, 24, 0), 4).error == 10, "image type 4 is error 10");
    require(tga_load(std::filesystem::path("tga_image_missing.tga"), 4).error == 2, "a missing file is error 2");
}

void test_alpha_test() {
    const Bytes flat = {1, 2, 3, 77, 4, 5, 6, 77, 7, 8, 9, 77};
    require(!videlicet::runtime::does_image_have_alpha(flat.data(), 3, 1), "the same alpha everywhere");
    const Bytes varied = {1, 2, 3, 77, 4, 5, 6, 77, 7, 8, 9, 78};
    require(videlicet::runtime::does_image_have_alpha(varied.data(), 3, 1), "a different alpha in the last pixel");
    require(!videlicet::runtime::does_image_have_alpha(varied.data(), 1, 1), "one pixel has no alpha");
}
}  // namespace

int main() {
    test_truecolor();
    test_square_right_to_left_bottom_up();
    test_origin_one_divides_by_height();
    test_high_colour();
    test_rle();
    test_colormap();
    test_colormap_first_entry_and_small_bpp();
    test_errors();
    test_alpha_test();
    if (failures) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "tga_image_tests passed\n";
    return 0;
}
