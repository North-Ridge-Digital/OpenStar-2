// The IFL image readers (src/ifl_image.cpp, src/ifl_jpeg.cpp): files built here byte by byte from the file formats, and a few JPEG files whose expected pixels come from an independent decoder
// (tests/recon/gen_ifl_fixtures.py). Expected values follow the decompiled plug-ins (iflBMP0 / iflPPM0 / iflSGI0 / iflGIF0 / iflPNG0 / iflJFIF0 / iflXPM0 / iflXBM0 / iflRaw0 / iflFIT0.dll) and viz.exe's convert_from_image 004E1ED0.
#include "videlicet/ifl_image.hpp"

#include <zlib.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "ifl_fixtures.inc"

using namespace videlicet::runtime::ifl;
using Bytes = std::vector<std::uint8_t>;

namespace {
int failures = 0;
void require(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::cerr << "FAIL: " << what << '\n';
    }
}
void put16le(Bytes& b, unsigned v) { b.push_back(v & 255); b.push_back(v >> 8); }
void put32le(Bytes& b, std::uint32_t v) { for (int i = 0; i < 4; ++i) b.push_back((v >> (8 * i)) & 255); }
void put32be(Bytes& b, std::uint32_t v) { for (int i = 3; i >= 0; --i) b.push_back((v >> (8 * i)) & 255); }
void text(Bytes& b, const std::string& s) { b.insert(b.end(), s.begin(), s.end()); }

// the pixel (x, y) with y counted from the top, from the bottom-first result
const std::uint8_t* at(const Result& r, unsigned channels, unsigned x, unsigned y) { return &r.pixels[(std::size_t(r.height - 1 - y) * r.width + x) * channels]; }
bool pixel_is(const Result& r, unsigned channels, unsigned x, unsigned y, std::initializer_list<int> want) {
    const auto* p = at(r, channels, x, y);
    unsigned i = 0;
    for (const int v : want) if (p[i++] != v) return false;
    return true;
}

void test_ppm() {
    Bytes p6;
    text(p6, "P6\n# a comment\n3 2\n255\n");
    p6.insert(p6.end(), {255, 0, 0, 0, 255, 0, 0, 0, 255, 10, 20, 30, 40, 50, 60, 70, 80, 90});
    auto r = read(p6);
    require(r.format == Format::PPM && r.opened && r.converted && r.width == 3 && r.height == 2 && r.gl_format == 0x1907, "P6 loads as RGB");
    require(pixel_is(r, 3, 0, 0, {255, 0, 0}) && pixel_is(r, 3, 2, 0, {0, 0, 255}) && pixel_is(r, 3, 1, 1, {40, 50, 60}), "P6 pixels, the first row is the top row");
    require(r.pixels[0] == 10 && r.pixels[3 * 3] == 255, "and the result holds the bottom row first");
    Bytes p5;
    text(p5, "P5 2 2 255\n");
    p5.insert(p5.end(), {1, 2, 3, 4});
    r = read(p5);
    require(r.converted && r.gl_format == 0x1909 && pixel_is(r, 1, 1, 0, {2}) && pixel_is(r, 1, 0, 1, {3}), "P5 loads as luminance");
    Bytes p3;
    text(p3, "P3 2 1 100\n1 2 3  4 5 6\n");
    r = read(p3);
    require(r.converted && pixel_is(r, 3, 1, 0, {4, 5, 6}), "P3 keeps the sample values (no scaling to the maximum)");
    Bytes p4;
    text(p4, "P4 8 1\n");
    p4.push_back(0xAA);
    r = read(p4);
    require(r.opened && !r.converted && r.message.find("Data format 1") != std::string::npos, "a bit map opens and is refused by convert_from_image");
    Bytes wide;
    text(wide, "P5 1 1 1000\n");
    wide.insert(wide.end(), {0, 5});
    r = read(wide);
    require(r.opened && !r.converted && r.message.find("Data format 8") != std::string::npos, "a maximum of 256 or more is a 16 bit file");
    Bytes bad;
    text(bad, "P6 x y\n");
    require(!read(bad).opened, "a damaged header does not open");
}

Bytes bmp_header(unsigned file_size, unsigned data_offset) {
    Bytes b;
    text(b, "BM");
    put32le(b, file_size);
    put32le(b, 0);
    put32le(b, data_offset);
    return b;
}
void test_bmp() {
    // 24 bit, 3 x 2, rows padded to 4 bytes, bottom row first, B G R
    Bytes b = bmp_header(0, 54);
    put32le(b, 40); put32le(b, 3); put32le(b, 2); put16le(b, 1); put16le(b, 24); put32le(b, 0); put32le(b, 0); put32le(b, 0); put32le(b, 0); put32le(b, 0); put32le(b, 0);
    for (int y = 0; y < 2; ++y) {
        for (int x = 0; x < 3; ++x) b.insert(b.end(), {std::uint8_t(30 + y * 10 + x), std::uint8_t(20 + y * 10 + x), std::uint8_t(10 + y * 10 + x)});
        b.insert(b.end(), {0, 0, 0});  // 9 bytes + 3 of padding
    }
    auto r = read(b);
    require(r.format == Format::BMP && r.converted && r.gl_format == 0x1907 && r.width == 3 && r.height == 2, "24 bit BMP");
    require(pixel_is(r, 3, 0, 1, {10, 20, 30}) && pixel_is(r, 3, 2, 0, {22, 32, 42}), "the stored bottom row is the last row, B and R swapped");
    // 8 bit with a palette of 3 entries (4 bytes each) and an index beyond it (the lookup clamps to the last entry)
    Bytes p = bmp_header(0, 54 + 12);
    put32le(p, 40); put32le(p, 2); put32le(p, 2); put16le(p, 1); put16le(p, 8); put32le(p, 0); put32le(p, 0); put32le(p, 0); put32le(p, 0); put32le(p, 3); put32le(p, 0);
    p.insert(p.end(), {3, 2, 1, 0, 6, 5, 4, 0, 9, 8, 7, 0});  // B G R x
    p.insert(p.end(), {0, 1, 0, 0, 2, 5, 0, 0});
    r = read(p);
    require(r.converted && r.gl_format == 0x1907 && pixel_is(r, 3, 0, 1, {1, 2, 3}) && pixel_is(r, 3, 1, 1, {4, 5, 6}) && pixel_is(r, 3, 1, 0, {7, 8, 9}), "8 bit BMP through its palette, an index past the end takes the last entry");
    // RLE8: bottom row 4 x index 1, end of line, then 1 1 2 2, end of bitmap
    Bytes e = bmp_header(0, 54 + 12);
    put32le(e, 40); put32le(e, 4); put32le(e, 2); put16le(e, 1); put16le(e, 8); put32le(e, 1); put32le(e, 0); put32le(e, 0); put32le(e, 0); put32le(e, 3); put32le(e, 0);
    e.insert(e.end(), {3, 2, 1, 0, 6, 5, 4, 0, 9, 8, 7, 0});
    e.insert(e.end(), {4, 1, 0, 0, 2, 1, 2, 2, 0, 1});
    r = read(e);
    require(r.converted && pixel_is(r, 3, 0, 1, {4, 5, 6}) && pixel_is(r, 3, 3, 1, {4, 5, 6}) && pixel_is(r, 3, 0, 0, {4, 5, 6}) && pixel_is(r, 3, 2, 0, {7, 8, 9}), "RLE8 BMP");
    // 1 bit with a 2 entry palette; 4 bit
    Bytes one = bmp_header(0, 54 + 8);
    put32le(one, 40); put32le(one, 9); put32le(one, 1); put16le(one, 1); put16le(one, 1); put32le(one, 0); put32le(one, 0); put32le(one, 0); put32le(one, 0); put32le(one, 2); put32le(one, 0);
    one.insert(one.end(), {0, 0, 0, 0, 255, 255, 255, 0});
    one.insert(one.end(), {0xA0, 0x80, 0, 0});  // 1010 0000 1
    r = read(one);
    require(r.converted && pixel_is(r, 3, 0, 0, {255, 255, 255}) && pixel_is(r, 3, 1, 0, {0, 0, 0}) && pixel_is(r, 3, 8, 0, {255, 255, 255}), "1 bit BMP");
    Bytes four = bmp_header(0, 54 + 16);
    put32le(four, 40); put32le(four, 3); put32le(four, 1); put16le(four, 1); put16le(four, 4); put32le(four, 0); put32le(four, 0); put32le(four, 0); put32le(four, 0); put32le(four, 4); put32le(four, 0);
    for (int i = 0; i < 4; ++i) four.insert(four.end(), {std::uint8_t(i), std::uint8_t(i * 2), std::uint8_t(i * 3), 0});
    four.insert(four.end(), {0x12, 0x30, 0, 0});
    r = read(four);
    require(r.converted && pixel_is(r, 3, 0, 0, {3, 2, 1}) && pixel_is(r, 3, 1, 0, {6, 4, 2}) && pixel_is(r, 3, 2, 0, {9, 6, 3}), "4 bit BMP (B G R palette entries become R G B)");
    // a bad palette / a bad compression
    Bytes bad = bmp_header(0, 54);
    put32le(bad, 40); put32le(bad, 2); put32le(bad, 2); put16le(bad, 1); put16le(bad, 24); put32le(bad, 1); put32le(bad, 0); put32le(bad, 0); put32le(bad, 0); put32le(bad, 0); put32le(bad, 0);
    require(!read(bad).opened, "24 bit with a compression does not open");
}

void test_sgi() {
    // 3 x 2 RGB, 8 bit, verbatim: planes, bottom row first
    Bytes h(512, 0);
    h[0] = 0x01; h[1] = 0xDA; h[2] = 0; h[3] = 1; h[5] = 3; h[7] = 3; h[9] = 2; h[11] = 3; h[19] = 200;
    Bytes v = h;
    for (int z = 0; z < 3; ++z) for (int y = 0; y < 2; ++y) for (int x = 0; x < 3; ++x) v.push_back(std::uint8_t(z * 50 + y * 10 + x));
    auto r = read(v);
    require(r.format == Format::SGI && r.converted && r.gl_format == 0x1907 && r.width == 3 && r.height == 2, "SGI verbatim RGB");
    require(pixel_is(r, 3, 1, 1, {1, 51, 101}) && pixel_is(r, 3, 2, 0, {12, 62, 112}), "the first stored row is the bottom row");
    // the same image run length encoded (row tables, then rows: literal runs 0x80|n or repeats n)
    Bytes rle = h;
    rle[2] = 1;
    std::vector<Bytes> rows;
    for (int z = 0; z < 3; ++z) for (int y = 0; y < 2; ++y) {
        Bytes row;
        row.push_back(0x83);
        for (int x = 0; x < 3; ++x) row.push_back(std::uint8_t(z * 50 + y * 10 + x));
        row.push_back(0);
        rows.push_back(row);
    }
    std::uint32_t offset = 512 + 6 * 8;
    Bytes starts, lengths, data;
    for (const auto& row : rows) { put32be(starts, offset); put32be(lengths, std::uint32_t(row.size())); offset += std::uint32_t(row.size()); data.insert(data.end(), row.begin(), row.end()); }
    rle.insert(rle.end(), starts.begin(), starts.end());
    rle.insert(rle.end(), lengths.begin(), lengths.end());
    rle.insert(rle.end(), data.begin(), data.end());
    const auto r2 = read(rle);
    require(r2.converted && r2.pixels == r.pixels, "SGI RLE gives the verbatim image");
    // a maximum above 255 is a 16 bit image: opens, refused
    Bytes wide = h;
    wide[3] = 2;
    wide[17] = 1;  // pixmax 256
    wide.resize(512 + 3 * 2 * 3 * 2);
    const auto r3 = read(wide);
    require(r3.opened && !r3.converted && r3.message.find("Data format 8") != std::string::npos, "SGI with a range beyond a byte");
    // little endian file (magic DA 01) with 2 channels: luminance alpha
    Bytes le(512, 0);
    le[0] = 0xDA; le[1] = 0x01; le[3] = 1; le[4] = 3; le[6] = 2; le[8] = 1; le[10] = 2; le[16] = 255;
    le.insert(le.end(), {10, 20, 200, 210});
    const auto r4 = read(le);
    require(r4.converted && r4.gl_format == 0x190A && pixel_is(r4, 2, 0, 0, {10, 200}) && pixel_is(r4, 2, 1, 0, {20, 210}), "swapped SGI, luminance alpha");
}

// LZW codes of a GIF: `code_bits` wide, LSB first, in sub blocks of at most 255 bytes
Bytes gif_data(int min_code, const std::vector<int>& codes) {
    Bytes bytes;
    std::uint32_t accum = 0;
    int have = 0;
    for (const int c : codes) {
        accum |= std::uint32_t(c) << have;
        have += min_code + 1;
        while (have >= 8) { bytes.push_back(accum & 255); accum >>= 8; have -= 8; }
    }
    if (have) bytes.push_back(accum & 255);
    Bytes out;
    out.push_back(std::uint8_t(min_code));
    out.push_back(std::uint8_t(bytes.size()));
    out.insert(out.end(), bytes.begin(), bytes.end());
    out.push_back(0);
    return out;
}
Bytes gif_file(unsigned w, unsigned h, bool interlaced, int transparent, const std::vector<int>& indices_in_stored_order) {
    Bytes g;
    text(g, "GIF89a");
    put16le(g, w); put16le(g, h);
    g.insert(g.end(), {0xF2, 0, 0});  // a global colormap of 8 entries
    for (int i = 0; i < 8; ++i) g.insert(g.end(), {std::uint8_t(i * 10), std::uint8_t(i * 10 + 1), std::uint8_t(i * 10 + 2)});
    if (transparent >= 0) g.insert(g.end(), {0x21, 0xF9, 4, 1, 0, 0, std::uint8_t(transparent), 0});
    g.push_back(0x2C);
    put16le(g, 0); put16le(g, 0); put16le(g, w); put16le(g, h);
    g.push_back(interlaced ? 0x40 : 0);
    std::vector<int> codes{8};  // clear
    for (const int i : indices_in_stored_order) codes.push_back(i);
    codes.push_back(9);  // end of information
    const auto data = gif_data(3, codes);
    g.insert(g.end(), data.begin(), data.end());
    g.push_back(0x3B);
    return g;
}
void test_gif() {
    auto r = read(gif_file(2, 2, false, -1, {0, 1, 2, 3}));
    require(r.format == Format::GIF && r.converted && r.gl_format == 0x1907 && r.width == 2 && r.height == 2, "GIF through its colormap");
    require(pixel_is(r, 3, 0, 0, {0, 1, 2}) && pixel_is(r, 3, 1, 0, {10, 11, 12}) && pixel_is(r, 3, 0, 1, {20, 21, 22}) && pixel_is(r, 3, 1, 1, {30, 31, 32}), "GIF pixels, top row first in the file");
    r = read(gif_file(2, 2, false, 1, {0, 1, 2, 3}));
    require(r.converted && r.gl_format == 0x1908 && pixel_is(r, 4, 0, 0, {0, 1, 2, 255}) && pixel_is(r, 4, 1, 0, {10, 11, 12, 0}), "a transparent index makes the colormap RGBA with alpha 0 for that entry");
    r = read(gif_file(1, 4, true, -1, {0, 2, 1, 3}));
    require(r.converted && pixel_is(r, 3, 0, 0, {0, 1, 2}) && pixel_is(r, 3, 0, 1, {10, 11, 12}) && pixel_is(r, 3, 0, 2, {20, 21, 22}) && pixel_is(r, 3, 0, 3, {30, 31, 32}), "an interlaced GIF is put back in row order (stored 0 2 1 3)");
    Bytes bad;
    text(bad, "GIF8");
    require(!read(bad).opened, "a short signature does not open");
}

// ---- PNG ---------------------------------------------------------------------------------------------------------------------------------------------------------------------
void chunk(Bytes& out, const char* type, const Bytes& data, bool damage_crc = false) {
    put32be(out, std::uint32_t(data.size()));
    const Bytes t(type, type + 4);
    out.insert(out.end(), t.begin(), t.end());
    out.insert(out.end(), data.begin(), data.end());
    std::uint32_t crc = crc32(crc32(0, t.data(), 4), data.data(), unsigned(data.size()));
    if (damage_crc) ++crc;
    put32be(out, crc);
}
Bytes png(unsigned w, unsigned h, int depth, int color, const Bytes& scanlines, const Bytes& plte = {}, const Bytes& trns = {}, bool bad_crc = false) {
    Bytes f{0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    Bytes ihdr;
    put32be(ihdr, w); put32be(ihdr, h);
    ihdr.insert(ihdr.end(), {std::uint8_t(depth), std::uint8_t(color), 0, 0, 0});
    chunk(f, "IHDR", ihdr, bad_crc);
    if (!plte.empty()) chunk(f, "PLTE", plte);
    if (!trns.empty()) chunk(f, "tRNS", trns);
    uLongf size = compressBound(uLong(scanlines.size()));
    Bytes z(size);
    compress2(z.data(), &size, scanlines.data(), uLong(scanlines.size()), 6);
    z.resize(size);
    chunk(f, "IDAT", z);
    chunk(f, "IEND", {});
    return f;
}
void test_png() {
    // RGB 2 x 4 with every filter type
    const std::uint8_t px[4][2][3] = {{{10, 20, 30}, {40, 50, 60}}, {{70, 80, 90}, {100, 110, 120}}, {{130, 140, 150}, {160, 170, 180}}, {{190, 200, 210}, {220, 230, 240}}};
    Bytes raw;
    for (int y = 0; y < 4; ++y) {
        Bytes line;
        for (int x = 0; x < 2; ++x) line.insert(line.end(), px[y][x], px[y][x] + 3);
        raw.push_back(std::uint8_t(y + 1));  // filters 1 (sub), 2 (up), 3 (average), 4 (paeth)
        for (int i = 0; i < 6; ++i) {
            const int a = i >= 3 ? px[y][i / 3 - 1][i % 3] : 0, b = y ? px[y - 1][i / 3][i % 3] : 0, c = (i >= 3 && y) ? px[y - 1][i / 3 - 1][i % 3] : 0;
            int predicted = 0;
            switch (y + 1) {
            case 1: predicted = a; break;
            case 2: predicted = b; break;
            case 3: predicted = (a + b) / 2; break;
            default: { const int pa = std::abs(b - c), pb = std::abs(a - c), pc = std::abs(a + b - 2 * c); predicted = (pa <= pb && pa <= pc) ? a : (pb <= pc ? b : c); }
            }
            raw.push_back(std::uint8_t(line[i] - predicted));
        }
    }
    auto r = read(png(2, 4, 8, 2, raw));
    require(r.format == Format::PNG && r.converted && r.gl_format == 0x1907 && r.width == 2 && r.height == 4, "RGB PNG");
    bool same = true;
    for (int y = 0; y < 4; ++y) for (int x = 0; x < 2; ++x) same = same && pixel_is(r, 3, x, y, {px[y][x][0], px[y][x][1], px[y][x][2]});
    require(same, "all five filter types");
    // RGBA and gray alpha pass through, gray stays luminance
    Bytes rgba{0, 1, 2, 3, 4, 5, 6, 7, 8};
    r = read(png(2, 1, 8, 6, rgba));
    require(r.converted && r.gl_format == 0x1908 && pixel_is(r, 4, 1, 0, {5, 6, 7, 8}), "RGBA PNG");
    r = read(png(2, 1, 8, 4, Bytes{0, 9, 8, 7, 6}));
    require(r.converted && r.gl_format == 0x190A && pixel_is(r, 2, 0, 0, {9, 8}), "gray alpha PNG");
    r = read(png(2, 1, 8, 0, Bytes{0, 77, 88}));
    require(r.converted && r.gl_format == 0x1909 && pixel_is(r, 1, 1, 0, {88}), "gray PNG");
    // gray 2 bit is expanded (png_set_expand) to 8 bit: value * 85
    r = read(png(4, 1, 2, 0, Bytes{0, 0x1B}));
    require(r.converted && r.gl_format == 0x1909 && pixel_is(r, 1, 0, 0, {0}) && pixel_is(r, 1, 1, 0, {85}) && pixel_is(r, 1, 2, 0, {170}) && pixel_is(r, 1, 3, 0, {255}), "2 bit gray PNG");
    // palette 8 bit stays a palette image (expanded by import_rgb_palette_image to RGB)
    const Bytes palette{255, 0, 0, 0, 255, 0, 0, 0, 255};
    r = read(png(3, 1, 8, 3, Bytes{0, 0, 1, 2}, palette));
    require(r.converted && r.gl_format == 0x1907 && pixel_is(r, 3, 0, 0, {255, 0, 0}) && pixel_is(r, 3, 2, 0, {0, 0, 255}), "palette PNG");
    // a tRNS chunk turns the expanded palette image into RGBA
    r = read(png(3, 1, 8, 3, Bytes{0, 0, 1, 2}, palette, Bytes{10, 20}));
    require(r.converted && r.gl_format == 0x1908 && pixel_is(r, 4, 0, 0, {255, 0, 0, 10}) && pixel_is(r, 4, 1, 0, {0, 255, 0, 20}) && pixel_is(r, 4, 2, 0, {0, 0, 255, 255}), "palette with tRNS");
    // RGB with a colour key
    r = read(png(2, 1, 8, 2, Bytes{0, 1, 2, 3, 4, 5, 6}, {}, Bytes{0, 4, 0, 5, 0, 6}));
    require(r.converted && r.gl_format == 0x1908 && pixel_is(r, 4, 0, 0, {1, 2, 3, 255}) && pixel_is(r, 4, 1, 0, {4, 5, 6, 0}), "RGB with a tRNS colour key");
    // 16 bit: opens, refused
    r = read(png(1, 1, 16, 0, Bytes{0, 1, 2}));
    require(r.opened && !r.converted && r.message.find("Data format 8") != std::string::npos, "16 bit PNG");
    // a damaged IHDR checksum does not open
    require(!read(png(1, 1, 8, 0, Bytes{0, 1}, {}, {}, true)).opened, "bad CRC");
    // Adam7: 5 x 5 RGB, every pixel its own colour, every pass with filter 0
    static const int x0[7] = {0, 4, 0, 2, 0, 1, 0}, y0[7] = {0, 0, 4, 0, 2, 0, 1}, dx[7] = {8, 8, 4, 4, 2, 2, 1}, dy[7] = {8, 8, 8, 4, 4, 2, 2};
    Bytes inter;
    for (int p = 0; p < 7; ++p) {
        for (int y = y0[p]; y < 5; y += dy[p]) {
            if (x0[p] >= 5) continue;
            inter.push_back(0);
            for (int x = x0[p]; x < 5; x += dx[p]) inter.insert(inter.end(), {std::uint8_t(x * 40), std::uint8_t(y * 40), std::uint8_t(x + y)});
        }
    }
    Bytes f = png(5, 5, 8, 2, inter);
    f[8 + 8 + 12] = 1;  // IHDR interlace byte
    // the IHDR checksum covers it: rebuild the chunk
    {
        Bytes fresh{0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
        Bytes ihdr;
        put32be(ihdr, 5); put32be(ihdr, 5);
        ihdr.insert(ihdr.end(), {8, 2, 0, 0, 1});
        chunk(fresh, "IHDR", ihdr);
        uLongf size = compressBound(uLong(inter.size()));
        Bytes z(size);
        compress2(z.data(), &size, inter.data(), uLong(inter.size()), 6);
        z.resize(size);
        chunk(fresh, "IDAT", z);
        chunk(fresh, "IEND", {});
        f = fresh;
    }
    r = read(f);
    bool ok = r.converted && r.width == 5 && r.height == 5;
    for (int y = 0; ok && y < 5; ++y) for (int x = 0; x < 5; ++x) ok = ok && pixel_is(r, 3, x, y, {x * 40, y * 40, x + y});
    require(ok, "an interlaced PNG is put back together from the seven passes");
}

void test_jpeg() {
    for (const auto& fx : jpeg_fixtures()) {
        const auto r = read(fx.file);
        require(r.format == Format::JFIF && r.converted && r.width == fx.width && r.height == fx.height && r.gl_format == (fx.channels == 1 ? 0x1909u : 0x1907u), std::string("JPEG ") + fx.name + " loads");
        bool same = r.converted;
        for (unsigned y = 0; same && y < fx.height; ++y)
            for (unsigned x = 0; same && x < fx.width; ++x)
                for (unsigned c = 0; c < fx.channels; ++c)
                    if (at(r, fx.channels, x, y)[c] != fx.pixels[(std::size_t(y) * fx.width + x) * fx.channels + c]) same = false;
        require(same, std::string("JPEG ") + fx.name + " equals the independent decoder, pixel for pixel");
    }
    Bytes cut = jpeg_fixtures()[1].file;
    cut.resize(cut.size() / 2);
    const auto r = read(cut);
    require(!r.converted, "a truncated JPEG does not convert (and does not crash)");
}

void test_xpm() {
    Bytes x;
    text(x, "/* XPM */\r\nstatic char * t_xpm[] = {\r\n/* width height num_colors chars_per_pixel */\r\n\"3 2 4 1\",\r\n/* colors */\r\n"
            "\" \ts None\tc None\",\r\n\".\tc #FF8040\",\r\n\"X\tc #123456789abc\",\r\n\"o\tg #ffffff c #102030405060 m white\",\r\n/* pixels */\r\n\" .X\",\r\n\"oX \"};\r\n");
    auto r = read(x);
    require(r.format == Format::XPM && r.by_magic && r.opened && r.converted && r.width == 3 && r.height == 2 && r.gl_format == 0x1907, "XPM loads as a palette image with 3 channels");
    require(pixel_is(r, 3, 0, 0, {0, 0, 0}), "a named color (None): /usr/lib/X11/rgb.txt is not on the units, black");
    require(pixel_is(r, 3, 1, 0, {255, 128, 0}), "#RRGGBB: the %0X of \"#%2x%2x%0X\" reads nothing, blue stays 0");
    require(pixel_is(r, 3, 2, 0, {0x12, 0x56, 0x9a}), "#RRRRGGGGBBBB >> 8");
    require(pixel_is(r, 3, 0, 1, {0x10, 0x30, 0x50}), "the highest context key (c) wins over g and m");
    require(pixel_is(r, 3, 1, 1, {0x12, 0x56, 0x9a}) && pixel_is(r, 3, 2, 1, {0, 0, 0}), "the second row");
    Bytes s;
    text(s, "/* XPM */\nstatic char *s[] = {\n\"2 1 2 2\",\n\"aac #ABC\",\n\"bbc #A0B0C0D0E\",\n\"aabb\"\n};\n");
    r = read(s);
    require(r.converted && pixel_is(r, 3, 0, 0, {0, 0, 0}) && pixel_is(r, 3, 1, 0, {0xA0, 0x0C, 0xD0}), "#RGB is shifted by -4 (SAR masks it to 28: black); #RRRGGGBBB >> 4; two characters per pixel");
    Bytes many;
    text(many, "/* XPM */\nstatic char *m[] = {\n\"1 1 300 2\",\n");
    for (int i = 0; i < 300; ++i) { char line[32]; std::snprintf(line, sizeof line, "\"%c%c c #000000\",\n", 'A' + i / 26, 'a' + i % 26); text(many, line); }
    text(many, "\"Aa\"};\n");
    r = read(many);
    require(r.opened && !r.converted && r.message == "IFL import : Data format 8 not supported.", "more than 256 colors: ushort indices, refused by convert_from_image");
    Bytes bad;
    text(bad, "/* XPM */\nstatic char *b[] = {\n\"1 1 1 1\",\n\". #000000\",\n\".\"};\n");
    r = read(bad);
    require(!r.opened, "a color value before its key fails the open");
}

void test_xbm_raw() {
    Bytes x;
    text(x, "#define ck_width 13\n#define ck_height 2\nstatic unsigned char ck_bits[] = {\n   0xff, 0x1f, 0x01, 0x10};\n");
    auto r = read(x, true, "G:/pics/ck.xbm");
    require(r.format == Format::XBM && !r.by_magic && r.opened && r.width == 13 && r.height == 2 && !r.converted && r.message == "IFL import : Data format 1 not supported.",
            "XBM opens by its suffix and holds bits, which convert_from_image refuses");
    r = read(x, true, "G:/pics/ck.XBM");
    require(r.format == Format::None && !r.opened, "the suffix is compared case-sensitively");
    r = read(x, true, "G:/pics/ck#XBM.xbm");
    require(!r.opened, "a '#' in the name is the IFL's format selector: refused");
    Bytes s;
    text(s, "/* comment\n still */\n#define a_width 16\n#define a_height 1\n#define a_x_hot 1\nstatic short a_bits[] = { 0x1234 };\n");
    r = read(s, false, "a.xbm");
    require(r.opened && r.width == 16, "comment lines and the hot spot defines are skipped; short data");
    Bytes bad;
    text(bad, "#define a_width 16\nstatic unsigned char a_bits[] = { 0 };\n");
    require(!read(bad, false, "a.xbm").opened, "an XBM without its height fails the open");
    require(read(x, true, "pic.raw").format == Format::Raw && !read(x, true, "pic.raw").opened, "Raw opens by its suffix and needs size arguments in the name");
}

// FIT (iflFIT0.dll + ifl0.dll's getTile): a 5 x 3 visual image, value 10 + 40 c + 7 x + 3 y (y from the top), stored in each orientation 1..8 with the TIFF meaning of the
// orientation numbers (1 top left, 2 top right, 3 bottom right, 4 bottom left, 5 left top, 6 right top, 7 right bottom, 8 left bottom: rows are columns for 5..8), in pages of
// 2 x 2 (the last pages partial), in each order; the result must be the visual image, bottom row first
int visual(unsigned c, unsigned x, unsigned y) { return int(10 + 40 * c + 7 * x + 3 * y); }
Bytes fit_file(int orientation, int order, bool it01, int channels = 3, int cm = 3) {
    const int vw = 5, vh = 3;
    const bool trans = orientation >= 5;
    const int w = trans ? vh : vw, h = trans ? vw : vh;  // the stored size
    const int px = 2, py = 2;
    Bytes b;
    text(b, it01 ? "IT01" : "IT02");
    for (const int v : {w, h, 1, channels, 2, order, cm, it01 ? orientation - 1 : orientation, px, py, 1, channels}) put32be(b, std::uint32_t(v));
    const std::size_t offset = it01 ? 56 : 80;
    if (!it01) { b.resize(72, 0); put32be(b, std::uint32_t(offset)); b.resize(80, 0); }
    else put32be(b, std::uint32_t(offset));
    // the visual pixel of the stored pixel (column c, row r)
    const auto source = [&](int col, int row, int& vx, int& vy) {
        switch (orientation) {
        case 1: vx = col; vy = row; break;
        case 2: vx = vw - 1 - col; vy = row; break;
        case 3: vx = vw - 1 - col; vy = vh - 1 - row; break;
        case 4: vx = col; vy = vh - 1 - row; break;
        case 5: vx = row; vy = col; break;
        case 6: vx = vw - 1 - row; vy = col; break;
        case 7: vx = vw - 1 - row; vy = vh - 1 - col; break;
        default: vx = row; vy = vh - 1 - col; break;
        }
    };
    const int pages_x = (w - 1) / px + 1, pages_y = (h - 1) / py + 1;
    for (int page_y = 0; page_y < pages_y; ++page_y)
        for (int page_x = 0; page_x < pages_x; ++page_x) {
            Bytes page(std::size_t(px) * py * channels, 0xEE);  // outside the image: never read
            for (int y = 0; y < py; ++y)
                for (int x = 0; x < px; ++x) {
                    const int col = page_x * px + x, row = page_y * py + y;
                    if (col >= w || row >= h) continue;
                    int vx = 0, vy = 0;
                    source(col, row, vx, vy);
                    for (int c = 0; c < channels; ++c) {
                        const std::size_t index = order == 1 ? (std::size_t(y) * px + x) * channels + c : order == 2 ? (std::size_t(y) * channels + c) * px + x : (std::size_t(c) * py + y) * px + x;
                        page[index] = std::uint8_t(visual(unsigned(c), unsigned(vx), unsigned(vy)));
                    }
                }
            b.insert(b.end(), page.begin(), page.end());
        }
    return b;
}
void test_fit() {
    for (int orientation = 1; orientation <= 8; ++orientation)
        for (const int order : {1, 2, 4})
            for (const bool it01 : {false, true}) {
                const auto file = fit_file(orientation, order, it01);
                const std::string what = "FIT orientation " + std::to_string(orientation) + " order " + std::to_string(order) + (it01 ? " IT01" : " IT02");
                require(format_by_magic(file) == Format::FIT, what + ": magic");
                const auto r = read(file);
                require(r.opened && r.converted && r.gl_format == 0x1907 && r.width == 5 && r.height == 3, what + ": " + r.message);
                if (!r.converted) continue;
                bool same = true;
                for (unsigned y = 0; y < 3; ++y)
                    for (unsigned x = 0; x < 5; ++x)
                        same = same && pixel_is(r, 3, x, y, {visual(0, x, y), visual(1, x, y), visual(2, x, y)});
                require(same, what + ": pixels");
            }
    // a BGR file is delivered as GL_BGR; ABGR has no picture format; a 16 bit file is refused by convert_from_image; a model with other channels than the file's
    require(read(fit_file(1, 1, false, 3, 9)).gl_format == 0x80E0, "FIT BGR");
    require(!read(fit_file(1, 1, false, 4, 10)).converted, "FIT ABGR");
    auto wide = fit_file(1, 1, false);
    wide[23] = 8;  // iflUShort
    const auto r16 = read(wide);
    require(r16.opened && !r16.converted && r16.message == "IFL import : Data format 8 not supported.", "FIT 16 bit: " + r16.message);
    require(!read(fit_file(1, 1, false, 4, 3)).converted, "FIT: 4 channels for RGB");
    require(!read(fit_file(1, 1, false, 1, 4)).converted, "FIT palette");
    Bytes bad = fit_file(1, 1, false);
    bad[3] = '3';
    require(!read(bad).opened, "FIT unknown version");
}

void test_magic() {
    require(format_by_magic(Bytes{'B', 'M', 0}) == Format::BMP && format_by_magic(Bytes{0xFF, 0xD8, 0xFF}) == Format::JFIF && format_by_magic(Bytes{'I', 'I', '*', 0}) == Format::TIFF && format_by_magic(Bytes{'P', '6'}) == Format::PPM &&
                format_by_magic(Bytes{0x01, 0xDA}) == Format::SGI && format_by_magic(Bytes{'G', 'I', 'F', '8', '9', 'a'}) == Format::GIF && format_by_magic(Bytes{'h', 'e', 'l', 'l', 'o'}) == Format::None,
            "the magic of the format database");
}
}  // namespace

int main() {
    test_ppm();
    test_bmp();
    test_sgi();
    test_gif();
    test_png();
    test_jpeg();
    test_xpm();
    test_xbm_raw();
    test_fit();
    test_magic();
    if (failures) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "ifl_image_tests passed\n";
    return 0;
}
