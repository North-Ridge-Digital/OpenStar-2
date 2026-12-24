// CVPhotoshopFileReader (src/psd_reader.cpp) against hand built Photoshop files: the header, the layer records, raw and PackBits channel data, the channel order
// (alpha -1 into the last byte), the skipped user mask (-2), the names, the bottom first rows, the combined image's channel limit, and the error texts.
#include "videlicet/psd_reader.hpp"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace psd = videlicet::runtime::psd;

namespace {

void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}

struct Writer {
    std::vector<std::uint8_t> b;
    void u8(int v) {b.push_back(std::uint8_t(v));}
    void u16(int v) {u8(v >> 8); u8(v);}
    void u32(long v) {u16(int(v >> 16)); u16(int(v & 0xFFFF));}
    void raw(const std::vector<std::uint8_t>& v) {b.insert(b.end(), v.begin(), v.end());}
    void str(const std::string& s) {for (char c : s) u8(c);}
    std::size_t size() const {return b.size();}
    void patch32(std::size_t at, long v) {b[at] = std::uint8_t(v >> 24); b[at + 1] = std::uint8_t(v >> 16); b[at + 2] = std::uint8_t(v >> 8); b[at + 3] = std::uint8_t(v);}
};

// PackBits of one row: literal runs only (the reader must decode them) plus one repeat run when the row is constant
std::vector<std::uint8_t> pack(const std::vector<std::uint8_t>& row) {
    std::vector<std::uint8_t> out;
    bool constant = row.size() > 1;
    for (auto v : row) constant = constant && v == row[0];
    if (constant) {out.push_back(std::uint8_t(1 - int(row.size()))); out.push_back(row[0]); return out;}
    out.push_back(0x80);  // a no-op header the reader skips
    out.push_back(std::uint8_t(row.size() - 1));
    out.insert(out.end(), row.begin(), row.end());
    return out;
}

// the value of channel c at (x, y) (y = 0 is the file's first row)
std::uint8_t value(int layer, int c, int x, int y) {return std::uint8_t(10 + layer * 50 + c * 13 + x * 3 + y * 7);}

struct LayerSpec {
    int top, left, h, w;
    std::vector<int> ids;
    std::string name;
    bool rle;
};

std::vector<std::uint8_t> channel_data(int layer, int id, int w, int h, bool rle) {
    Writer d;
    d.u16(rle ? 1 : 0);
    std::vector<std::vector<std::uint8_t>> rows;
    for (int y = 0; y < h; ++y) {
        std::vector<std::uint8_t> row;
        for (int x = 0; x < w; ++x) row.push_back(id == -2 ? 0xEE : value(layer, id < 0 ? 9 : id, x, y));
        rows.push_back(row);
    }
    if (rle) {
        std::vector<std::vector<std::uint8_t>> packed;
        for (auto& r : rows) packed.push_back(pack(r));
        for (auto& p : packed) d.u16(int(p.size()));
        for (auto& p : packed) d.raw(p);
    } else for (auto& r : rows) d.raw(r);
    return d.b;
}

std::vector<std::uint8_t> make_file(int channels, int mode, int h, int w, const std::vector<LayerSpec>& layers, bool combined_rle) {
    Writer f;
    f.str("8BPS"); f.u16(1); for (int i = 0; i < 6; ++i) f.u8(0);
    f.u16(channels); f.u32(h); f.u32(w); f.u16(8); f.u16(mode);
    f.u32(0);                                    // colour mode data
    f.u32(4); f.str("8BIM");                    // image resources (skipped by length)
    const auto lm_at = f.size(); f.u32(0);      // layer and mask information length
    if (!layers.empty()) {
        const auto li_at = f.size(); f.u32(0);  // layer info length
        f.u16(-int(layers.size()));             // a negative count (first alpha = merged transparency): its absolute value
        std::vector<std::vector<std::vector<std::uint8_t>>> data;
        for (std::size_t n = 0; n < layers.size(); ++n) {
            const auto& L = layers[n];
            f.u32(L.top); f.u32(L.left); f.u32(L.top + L.h); f.u32(L.left + L.w);
            f.u16(int(L.ids.size()));
            std::vector<std::vector<std::uint8_t>> chans;
            for (int id : L.ids) {chans.push_back(channel_data(int(n), id, L.w, L.h, L.rle)); f.u16(id); f.u32(long(chans.back().size()));}
            data.push_back(chans);
            f.str("8BIM"); f.str("norm"); f.u8(255); f.u8(0); f.u8(0); f.u8(0);
            Writer extra;
            extra.u32(0); extra.u32(0);
            extra.u8(int(L.name.size())); extra.str(L.name);
            while (extra.size() % 4) extra.u8(0);
            f.u32(long(extra.size())); f.raw(extra.b);
        }
        for (auto& chans : data) for (auto& c : chans) f.raw(c);
        f.patch32(li_at, long(f.size() - li_at - 4));
    }
    f.patch32(lm_at, long(f.size() - lm_at - 4));
    // the combined image: channel planes, one after the other
    Writer d;
    d.u16(combined_rle ? 1 : 0);
    std::vector<std::vector<std::uint8_t>> rows;
    for (int c = 0; c < channels; ++c)
        for (int y = 0; y < h; ++y) {
            std::vector<std::uint8_t> row;
            for (int x = 0; x < w; ++x) row.push_back(value(7, c, x, y));
            rows.push_back(row);
        }
    if (combined_rle) {
        std::vector<std::vector<std::uint8_t>> packed;
        for (auto& r : rows) packed.push_back(pack(r));
        for (auto& p : packed) d.u16(int(p.size()));
        for (auto& p : packed) d.raw(p);
    } else for (auto& r : rows) d.raw(r);
    f.raw(d.b);
    return f.b;
}

void test_unpack_bits() {
    const std::vector<std::uint8_t> in = {0x02, 1, 2, 3, 0x80, 0xFE, 9, 0x00, 4};
    require(psd::unpack_bits(in) == std::vector<std::uint8_t>({1, 2, 3, 9, 9, 9, 4}), "PackBits: literal, no-op, repeat, literal");
    bool threw = false;
    try {psd::unpack_bits(std::vector<std::uint8_t>{0x03, 1});} catch (const psd::Error&) {threw = true;}
    require(threw, "PackBits: a literal run past the end");
}

void check_layer(const psd::Layer& got, int index, const LayerSpec& spec) {
    const int ch = int(spec.ids.size());
    require(got.width() == spec.w && got.height() == spec.h && got.bytes_per_pixel == ch, "layer " + std::to_string(index) + ": size / bytes per pixel");
    require(got.pixels.size() == std::size_t(spec.w * spec.h * ch), "layer " + std::to_string(index) + ": pixel bytes");
    for (int y = 0; y < spec.h; ++y)
        for (int x = 0; x < spec.w; ++x)
            for (int id : spec.ids) {
                if (id < -1 || id > 2) continue;
                const int slot = id < 0 ? ch - 1 : id;
                const auto at = (std::size_t(spec.h - 1 - y) * spec.w + x) * ch + slot;  // rows bottom first
                require(got.pixels[at] == value(index, id < 0 ? 9 : id, x, y), "layer " + std::to_string(index) + ": channel " + std::to_string(id) + " at " + std::to_string(x) + "," + std::to_string(y));
            }
}

void test_layers() {
    const std::vector<LayerSpec> specs = {
        {0, 0, 3, 4, {-1, 0, 1, 2}, "", true},          // RGBA, unnamed first layer: "Background"
        {1, 2, 2, 5, {0, 1, 2}, "Sky Blue", false},     // RGB, raw
        {0, 0, 2, 2, {0, 1, 2, -2}, "", true},          // a user mask: 4 channels, the mask's bytes are not written (stay 0); unnamed: "layer2"
        {5, 5, 0, 0, {0}, "Empty", false},              // no pixels
    };
    const auto file = make_file(3, 3, 4, 6, specs, true);
    const auto layers = psd::read_all(file);
    require(layers.size() == 5, "4 layers and the combined image: " + std::to_string(layers.size()));
    require(layers[0].name == "Background" && layers[1].name == "Sky Blue" && layers[2].name == "layer2" && layers[3].name == "Empty" && layers[4].name.empty(), "names");
    check_layer(layers[0], 0, specs[0]);
    check_layer(layers[1], 1, specs[1]);
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 2; ++x) require(layers[2].pixels[(std::size_t(1 - y) * 2 + x) * 4 + 3] == 0, "the user mask is skipped");
    require(layers[3].pixels.empty() && layers[3].bytes_per_pixel == 1, "an empty layer has no pixels");
    const auto& combined = layers[4];
    require(combined.width() == 6 && combined.height() == 4 && combined.bytes_per_pixel == 3, "combined: 6 x 4 RGB");
    for (int c = 0; c < 3; ++c)
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 6; ++x) require(combined.pixels[(std::size_t(3 - y) * 6 + x) * 3 + c] == value(7, c, x, y), "combined pixel");
}

void test_combined_limits() {
    // 5 channels in RGB mode: the first 4 (RGBA); raw data
    auto layers = psd::read_all(make_file(5, 3, 2, 3, {}, false));
    require(layers.size() == 1 && layers[0].bytes_per_pixel == 4, "5 channels: 4 bytes per pixel");
    for (int c = 0; c < 4; ++c) require(layers[0].pixels[(std::size_t(1) * 3 + 2) * 4 + c] == value(7, c, 2, 0), "RGBA from the first four planes");
    // grayscale (mode 1) with 3 channels: at most 2
    layers = psd::read_all(make_file(3, 1, 2, 2, {}, true));
    require(layers[0].bytes_per_pixel == 2, "grayscale: at most 2 bytes per pixel");
    layers = psd::read_all(make_file(1, 1, 2, 2, {}, true));
    require(layers[0].bytes_per_pixel == 1 && layers[0].pixels[0] == value(7, 0, 0, 1), "grayscale, one channel, bottom row first");
}

void test_errors() {
    auto file = make_file(3, 3, 2, 2, {}, false);
    file[0] = 'X';
    try {psd::read_all(file); require(false, "no throw");} catch (const psd::Error& e) {require(std::string(e.what()) == "invalid signature -- not a valid photoshop file", e.what());}
    file = make_file(3, 3, 2, 2, {}, false);
    file.resize(file.size() - 3);
    try {psd::read_all(file); require(false, "no throw");} catch (const psd::Error& e) {require(std::string(e.what()) == "ferror", e.what());}
    // an RLE row that unpacks to the wrong width
    file = make_file(1, 1, 1, 3, {}, true);
    // the data: compression(2) count(2) then [0x80, 0x02, a, b, c]; make the literal run 2 bytes instead of 3: [0x80, 0x01, a, b, c] -> 2 bytes then a literal of 'c'+1...
    const auto at = file.size() - 5;
    file[at + 1] = 0x01;  // literal of 2, then the third byte is read as a header (its value is small: a literal run past the end)
    try {psd::read_all(file); require(false, "no throw");} catch (const psd::Error&) {}
}

}  // namespace

int main() {
    try {
        test_unpack_bits();
        test_layers();
        test_combined_limits();
        test_errors();
    } catch (const std::exception& e) {
        std::cerr << "psd reader test failed: " << e.what() << "\n";
        return 1;
    }
    std::cout << "psd reader tests passed\n";
    return 0;
}
