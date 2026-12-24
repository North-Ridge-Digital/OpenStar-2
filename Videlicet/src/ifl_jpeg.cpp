// The JPEG decoder of the IFL's JFIF plug-in, i.e. IJG libjpeg 6b with the settings iflJFIFFile::getPage leaves at their defaults (iflJFIF0.dll 100017B0): the accurate integer IDCT
// (jidctint.c, JDCT_ISLOW), "fancy" (triangle filter) chroma upsampling for 2h1v and 2h2v (jdsample.c), replication otherwise, the fixed point YCbCr -> RGB conversion
// (jdcolor.c). Written from the libjpeg algorithms; the output is checked against an independent decoder (tests/recon/jpeg_check.py and tests/ifl_image_tests.cpp).
// Not reconstructed: arithmetic coding, 12 bit samples, lossless JPEG, block smoothing of truncated progressive files.
#include "videlicet/ifl_image.hpp"

#include <algorithm>
#include <array>
#include <cstring>

namespace videlicet::runtime::ifl {
namespace {

constexpr int kZigzag[64] = {0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,  12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
                             35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

struct HuffTable {
    bool defined = false;
    std::array<int, 18> maxcode{};
    std::array<int, 17> valoffset{};
    std::array<std::uint8_t, 256> values{};
    std::array<int, 17> mincode{};
    int count = 0;
};

struct Component {
    int id = 0, h = 1, v = 1, quant = 0;
    int dc_table = 0, ac_table = 0;
    unsigned width_in_blocks = 0, height_in_blocks = 0;  // the component's own size in blocks
    unsigned padded_blocks_w = 0, padded_blocks_h = 0;   // padded to whole MCUs
    unsigned downsampled_width = 0, downsampled_height = 0;
    std::vector<std::int16_t> coefficients;  // padded_blocks_w * padded_blocks_h * 64, natural order
    int last_dc = 0;
};

// libjpeg's bit reader (jdhuff.c): bytes with 0xFF 0x00 stuffing; a marker ends the entropy data, then zero bits are supplied
struct BitReader {
    const std::uint8_t* data = nullptr;
    std::size_t size = 0, pos = 0;
    std::uint32_t accum = 0;
    int bits = 0;       // bits in `accum` (the first one is the top bit), real and padding
    int real = 0;       // how many of them come from the file
    bool marker_seen = false;
    int marker = 0;
    bool insufficient = false;  // more bits were asked for than the entropy coded segment holds (jdhuff.c insufficient_data)
    void fill() {
        while (bits <= 24) {
            int byte = 0;
            bool genuine = false;
            if (!marker_seen && pos < size) {
                byte = data[pos++];
                genuine = true;
                if (byte == 0xFF) {
                    int next = pos < size ? data[pos] : -1;
                    while (next == 0xFF) { ++pos; next = pos < size ? data[pos] : -1; }
                    if (next == 0) ++pos;  // a stuffed FF
                    else { marker_seen = true; marker = next; if (next >= 0) ++pos; byte = 0; genuine = false; }
                }
            } else {
                marker_seen = true;
            }
            accum |= std::uint32_t(byte) << (24 - bits);
            bits += 8;
            if (genuine) real += 8;
        }
    }
    int get(int n) {
        if (n == 0) return 0;
        if (bits < n) fill();
        if (real < n) insufficient = true;
        const int v = int(accum >> (32 - n));
        accum <<= n;
        bits -= n;
        real = std::max(0, real - n);
        return v;
    }
    int bit() { return get(1); }
    void reset() { accum = 0; bits = 0; real = 0; }
};

int extend(int v, int t) { return v < (1 << (t - 1)) ? v - (1 << t) + 1 : v; }

bool build_table(HuffTable& t, const std::uint8_t counts[16], const std::uint8_t* values, int total) {
    t.defined = true;
    t.count = total;
    int code = 0, k = 0;
    for (int l = 1; l <= 16; ++l) {
        t.valoffset[l] = k - code;
        t.mincode[l] = code;
        k += counts[l - 1];
        code += counts[l - 1];
        t.maxcode[l] = counts[l - 1] ? code - 1 : -1;
        code <<= 1;
    }
    t.maxcode[17] = 0x7FFFFFFF;
    for (int i = 0; i < total && i < 256; ++i) t.values[i] = values[i];
    return true;
}

int decode_huffman(BitReader& br, const HuffTable& t) {
    int code = br.get(1);
    int l = 1;
    while (l <= 16 && (t.maxcode[l] < 0 || code > t.maxcode[l])) { code = (code << 1) | br.get(1); ++l; }
    if (l > 16) return 0;  // bogus code: libjpeg warns and returns 0
    const int index = code + t.valoffset[l];
    return (index >= 0 && index < 256) ? t.values[index] : 0;
}

// jidctint.c, the accurate integer inverse DCT (JDCT_ISLOW)
constexpr int CONST_BITS = 13, PASS1_BITS = 2;
constexpr std::int32_t F_0_298631336 = 2446, F_0_390180644 = 3196, F_0_541196100 = 4433, F_0_765366865 = 6270, F_0_899976223 = 7373, F_1_175875602 = 9633, F_1_501321110 = 12299,
                       F_1_847759065 = 15137, F_1_961570560 = 16069, F_2_053119869 = 16819, F_2_562915447 = 20995, F_3_072711026 = 25172;
inline std::int32_t descale(std::int32_t x, int n) { return (x + (std::int32_t(1) << (n - 1))) >> n; }
// the post-IDCT range limit table (prepare_range_limit_table, indexed with `& RANGE_MASK`)
std::uint8_t idct_limit(std::int32_t x) {
    x &= 1023;
    if (x < 128) return std::uint8_t(x + 128);
    if (x < 512) return 255;
    if (x < 896) return 0;
    return std::uint8_t(x - 896);
}
void idct_islow(const std::int16_t* coef, const std::uint16_t* quant, std::uint8_t* out, std::size_t stride) {
    std::int32_t ws[64];
    for (int c = 0; c < 8; ++c) {
        const auto deq = [&](int row) { return std::int32_t(coef[row * 8 + c]) * std::int32_t(quant[row * 8 + c]); };
        if (coef[8 + c] == 0 && coef[16 + c] == 0 && coef[24 + c] == 0 && coef[32 + c] == 0 && coef[40 + c] == 0 && coef[48 + c] == 0 && coef[56 + c] == 0) {
            const std::int32_t dc = deq(0) << PASS1_BITS;
            for (int r = 0; r < 8; ++r) ws[r * 8 + c] = dc;
            continue;
        }
        std::int32_t z2 = deq(2), z3 = deq(6);
        std::int32_t z1 = (z2 + z3) * F_0_541196100;
        std::int32_t tmp2 = z1 + z3 * -F_1_847759065;
        std::int32_t tmp3 = z1 + z2 * F_0_765366865;
        z2 = deq(0);
        z3 = deq(4);
        std::int32_t tmp0 = (z2 + z3) << CONST_BITS, tmp1 = (z2 - z3) << CONST_BITS;
        const std::int32_t tmp10 = tmp0 + tmp3, tmp13 = tmp0 - tmp3, tmp11 = tmp1 + tmp2, tmp12 = tmp1 - tmp2;
        tmp0 = deq(7);
        tmp1 = deq(5);
        tmp2 = deq(3);
        tmp3 = deq(1);
        z1 = tmp0 + tmp3;
        z2 = tmp1 + tmp2;
        z3 = tmp0 + tmp2;
        std::int32_t z4 = tmp1 + tmp3;
        const std::int32_t z5 = (z3 + z4) * F_1_175875602;
        tmp0 *= F_0_298631336;
        tmp1 *= F_2_053119869;
        tmp2 *= F_3_072711026;
        tmp3 *= F_1_501321110;
        z1 *= -F_0_899976223;
        z2 *= -F_2_562915447;
        z3 *= -F_1_961570560;
        z4 *= -F_0_390180644;
        z3 += z5;
        z4 += z5;
        tmp0 += z1 + z3;
        tmp1 += z2 + z4;
        tmp2 += z2 + z3;
        tmp3 += z1 + z4;
        ws[0 * 8 + c] = descale(tmp10 + tmp3, CONST_BITS - PASS1_BITS);
        ws[7 * 8 + c] = descale(tmp10 - tmp3, CONST_BITS - PASS1_BITS);
        ws[1 * 8 + c] = descale(tmp11 + tmp2, CONST_BITS - PASS1_BITS);
        ws[6 * 8 + c] = descale(tmp11 - tmp2, CONST_BITS - PASS1_BITS);
        ws[2 * 8 + c] = descale(tmp12 + tmp1, CONST_BITS - PASS1_BITS);
        ws[5 * 8 + c] = descale(tmp12 - tmp1, CONST_BITS - PASS1_BITS);
        ws[3 * 8 + c] = descale(tmp13 + tmp0, CONST_BITS - PASS1_BITS);
        ws[4 * 8 + c] = descale(tmp13 - tmp0, CONST_BITS - PASS1_BITS);
    }
    for (int r = 0; r < 8; ++r) {
        const std::int32_t* w = ws + r * 8;
        std::uint8_t* o = out + r * stride;
        std::int32_t z2 = w[2], z3 = w[6];
        std::int32_t z1 = (z2 + z3) * F_0_541196100;
        std::int32_t tmp2 = z1 + z3 * -F_1_847759065;
        std::int32_t tmp3 = z1 + z2 * F_0_765366865;
        std::int32_t tmp0 = (w[0] + w[4]) << CONST_BITS, tmp1 = (w[0] - w[4]) << CONST_BITS;
        const std::int32_t tmp10 = tmp0 + tmp3, tmp13 = tmp0 - tmp3, tmp11 = tmp1 + tmp2, tmp12 = tmp1 - tmp2;
        tmp0 = w[7];
        tmp1 = w[5];
        tmp2 = w[3];
        tmp3 = w[1];
        z1 = tmp0 + tmp3;
        z2 = tmp1 + tmp2;
        z3 = tmp0 + tmp2;
        std::int32_t z4 = tmp1 + tmp3;
        const std::int32_t z5 = (z3 + z4) * F_1_175875602;
        tmp0 *= F_0_298631336;
        tmp1 *= F_2_053119869;
        tmp2 *= F_3_072711026;
        tmp3 *= F_1_501321110;
        z1 *= -F_0_899976223;
        z2 *= -F_2_562915447;
        z3 *= -F_1_961570560;
        z4 *= -F_0_390180644;
        z3 += z5;
        z4 += z5;
        tmp0 += z1 + z3;
        tmp1 += z2 + z4;
        tmp2 += z2 + z3;
        tmp3 += z1 + z4;
        constexpr int shift = CONST_BITS + PASS1_BITS + 3;
        o[0] = idct_limit(descale(tmp10 + tmp3, shift));
        o[7] = idct_limit(descale(tmp10 - tmp3, shift));
        o[1] = idct_limit(descale(tmp11 + tmp2, shift));
        o[6] = idct_limit(descale(tmp11 - tmp2, shift));
        o[2] = idct_limit(descale(tmp12 + tmp1, shift));
        o[5] = idct_limit(descale(tmp12 - tmp1, shift));
        o[3] = idct_limit(descale(tmp13 + tmp0, shift));
        o[4] = idct_limit(descale(tmp13 - tmp0, shift));
    }
}

struct Decoder {
    std::span<const std::uint8_t> file;
    std::size_t pos = 0;
    std::string error;
    unsigned width = 0, height = 0;
    int precision = 0;
    bool progressive = false, saw_sof = false, saw_jfif = false, saw_adobe = false;
    int adobe_transform = 0, restart_interval = 0;
    std::vector<Component> comps;
    std::array<std::array<std::uint16_t, 64>, 4> quant{};
    std::array<bool, 4> quant_defined{};
    std::array<HuffTable, 4> dc_tables, ac_tables;
    int max_h = 1, max_v = 1;
    unsigned mcus_per_row = 0, mcu_rows = 0;
    bool geometry_ready = false;

    int u8() { return pos < file.size() ? file[pos++] : -1; }
    int u16() { const int a = u8(), b = u8(); return (a < 0 || b < 0) ? -1 : (a << 8) | b; }
    bool fail(std::string text) { error = std::move(text); return false; }

    void prepare_geometry() {
        if (geometry_ready) return;
        for (const auto& c : comps) { max_h = std::max(max_h, c.h); max_v = std::max(max_v, c.v); }
        mcus_per_row = (width + 8 * max_h - 1) / (8 * max_h);
        mcu_rows = (height + 8 * max_v - 1) / (8 * max_v);
        for (auto& c : comps) {
            c.width_in_blocks = unsigned((std::uint64_t(width) * c.h + std::uint64_t(8) * max_h - 1) / (std::uint64_t(8) * max_h));
            c.height_in_blocks = unsigned((std::uint64_t(height) * c.v + std::uint64_t(8) * max_v - 1) / (std::uint64_t(8) * max_v));
            c.downsampled_width = unsigned((std::uint64_t(width) * c.h + max_h - 1) / max_h);
            c.downsampled_height = unsigned((std::uint64_t(height) * c.v + max_v - 1) / max_v);
            c.padded_blocks_w = mcus_per_row * c.h;
            c.padded_blocks_h = mcu_rows * c.v;
            c.coefficients.assign(std::size_t(c.padded_blocks_w) * c.padded_blocks_h * 64, 0);
        }
        geometry_ready = true;
    }

    bool read_dqt(int length) {
        while (length > 0) {
            const int pq = u8();
            if (pq < 0) return fail("short DQT");
            const int precision_bits = pq >> 4, index = pq & 15;
            if (index > 3) return fail("bad DQT index");
            for (int i = 0; i < 64; ++i) {
                const int v = precision_bits ? u16() : u8();
                if (v < 0) return fail("short DQT");
                quant[index][kZigzag[i]] = std::uint16_t(v);
            }
            quant_defined[index] = true;
            length -= 1 + (precision_bits ? 128 : 64);
        }
        return true;
    }
    bool read_dht(int length) {
        while (length > 16) {
            const int tc = u8();
            if (tc < 0) return fail("short DHT");
            std::uint8_t counts[16];
            int total = 0;
            for (int i = 0; i < 16; ++i) { const int c = u8(); if (c < 0) return fail("short DHT"); counts[i] = std::uint8_t(c); total += c; }
            if (total > 256) return fail("bad DHT");
            std::uint8_t values[256] = {};
            for (int i = 0; i < total; ++i) { const int c = u8(); if (c < 0) return fail("short DHT"); values[i] = std::uint8_t(c); }
            const int index = tc & 15;
            if (index > 3) return fail("bad DHT index");
            build_table((tc & 0x10) ? ac_tables[index] : dc_tables[index], counts, values, total);
            length -= 17 + total;
        }
        return true;
    }
    bool read_sof(int marker, int length) {
        if (saw_sof) return fail("duplicate SOF");
        if (marker == 0xC0 || marker == 0xC1) progressive = false;
        else if (marker == 0xC2) progressive = true;
        else return fail("unsupported JPEG process");
        precision = u8();
        const int h = u16(), w = u16(), n = u8();
        if (precision != 8) return fail("unsupported JPEG data precision");
        if (h <= 0 || w <= 0 || n <= 0 || n > 4 || length != 8 + n * 3) return fail("bad SOF");
        height = unsigned(h);
        width = unsigned(w);
        comps.resize(n);
        for (auto& c : comps) {
            c.id = u8();
            const int hv = u8();
            c.quant = u8();
            c.h = hv >> 4;
            c.v = hv & 15;
            if (c.h < 1 || c.h > 4 || c.v < 1 || c.v > 4 || c.quant < 0 || c.quant > 3) return fail("bad sampling factors");
        }
        saw_sof = true;
        return true;
    }

    int out_color_space(int& jpeg_color_space) const {
        const int n = int(comps.size());
        if (n == 1) { jpeg_color_space = 1; return 1; }
        if (n == 3) {
            if (saw_jfif) jpeg_color_space = 3;
            else if (saw_adobe) jpeg_color_space = adobe_transform == 0 ? 2 : 3;
            else if (comps[0].id == 1 && comps[1].id == 2 && comps[2].id == 3) jpeg_color_space = 3;
            else if (comps[0].id == 'R' && comps[1].id == 'G' && comps[2].id == 'B') jpeg_color_space = 2;
            else jpeg_color_space = 3;
            return 2;
        }
        if (n == 4) {
            jpeg_color_space = saw_adobe ? (adobe_transform == 0 ? 4 : 5) : 4;
            if (!saw_adobe) jpeg_color_space = 4;
            return 4;
        }
        jpeg_color_space = 0;
        return 0;
    }

    // ---- entropy decoding -----------------------------------------------------------------------------------------------------------------------------------------
    struct Scan { std::vector<int> comp; int ss = 0, se = 63, ah = 0, al = 0; };

    bool decode_scan(const Scan& scan, std::size_t data_start, std::size_t& data_end) {
        BitReader br{file.data(), file.size(), data_start};
        for (auto idx : scan.comp) comps[idx].last_dc = 0;
        int eobrun = 0;
        const bool interleaved = scan.comp.size() > 1;
        unsigned mcu_w, mcu_h;
        if (interleaved) { mcu_w = mcus_per_row; mcu_h = mcu_rows; }
        else { const auto& c = comps[scan.comp[0]]; mcu_w = c.width_in_blocks; mcu_h = c.height_in_blocks; }
        int restarts_left = restart_interval;
        int next_restart = 0;
        for (unsigned my = 0; my < mcu_h; ++my) {
            for (unsigned mx = 0; mx < mcu_w; ++mx) {
                if (restart_interval && restarts_left == 0) {
                    // process_restart: discard the remaining bits, find the RSTn marker
                    br.reset();
                    if (!br.marker_seen) {
                        // scan forward to the next marker
                        while (br.pos < file.size()) {
                            if (file[br.pos] == 0xFF && br.pos + 1 < file.size() && file[br.pos + 1] != 0 && file[br.pos + 1] != 0xFF) { br.marker = file[br.pos + 1]; br.pos += 2; br.marker_seen = true; break; }
                            ++br.pos;
                        }
                    }
                    if (br.marker_seen && br.marker >= 0xD0 && br.marker <= 0xD7) { br.marker_seen = false; br.insufficient = false; }
                    next_restart = (next_restart + 1) & 7;
                    for (auto idx : scan.comp) comps[idx].last_dc = 0;
                    eobrun = 0;
                    restarts_left = restart_interval;
                }
                --restarts_left;
                const bool skip_mcu = br.insufficient;  // decode_mcu: once the data ran out the following MCUs stay zero
                for (auto idx : scan.comp) {
                    Component& c = comps[idx];
                    const unsigned bh = interleaved ? unsigned(c.h) : 1, bv = interleaved ? unsigned(c.v) : 1;
                    for (unsigned by = 0; by < bv; ++by) {
                        for (unsigned bx = 0; bx < bh; ++bx) {
                            const unsigned block_x = interleaved ? mx * c.h + bx : mx, block_y = interleaved ? my * c.v + by : my;
                            std::int16_t* coef = &c.coefficients[(std::size_t(block_y) * c.padded_blocks_w + block_x) * 64];
                            if (skip_mcu) continue;
                            if (!decode_block(br, c, coef, scan, eobrun)) return false;
                        }
                    }
                }
            }
        }
        if (br.marker_seen && br.pos >= 2 && br.pos <= file.size() && file[br.pos - 2] == 0xFF && br.marker >= 0) data_end = br.pos - 2;
        else if (br.marker_seen) data_end = file.size();
        else {
            // the reader may have prefetched bytes: look for the next marker from the first byte it has not used
            std::size_t p = br.pos >= std::size_t(br.bits / 8) ? br.pos - std::size_t(br.bits / 8) : br.pos;
            while (p + 1 < file.size() && !(file[p] == 0xFF && file[p + 1] != 0 && file[p + 1] != 0xFF)) ++p;
            data_end = p + 1 < file.size() ? p : file.size();
        }
        return true;
    }

    bool decode_block(BitReader& br, Component& c, std::int16_t* coef, const Scan& scan, int& eobrun) {
        if (!progressive) {
            const HuffTable& dc = dc_tables[c.dc_table];
            const HuffTable& ac = ac_tables[c.ac_table];
            const int s = decode_huffman(br, dc);
            int diff = 0;
            if (s) { const int r = br.get(s); diff = extend(r, s); }
            c.last_dc += diff;
            coef[0] = std::int16_t(c.last_dc);
            for (int k = 1; k < 64; ++k) {
                int sym = decode_huffman(br, ac);
                const int r = sym >> 4;
                sym &= 15;
                if (sym) {
                    k += r;
                    const int bits = br.get(sym);
                    if (k < 64) coef[kZigzag[k]] = std::int16_t(extend(bits, sym));
                } else {
                    if (r != 15) break;
                    k += 15;
                }
            }
            return true;
        }
        if (scan.ss == 0) {  // DC scan
            if (scan.ah == 0) {
                const HuffTable& dc = dc_tables[c.dc_table];
                const int s = decode_huffman(br, dc);
                int diff = 0;
                if (s) { const int r = br.get(s); diff = extend(r, s); }
                c.last_dc += diff;
                coef[0] = std::int16_t(c.last_dc * (1 << scan.al));
            } else if (br.bit()) {
                coef[0] = std::int16_t(coef[0] | (1 << scan.al));
            }
            return true;
        }
        const HuffTable& ac = ac_tables[c.ac_table];
        if (scan.ah == 0) {  // AC first
            if (eobrun > 0) { --eobrun; return true; }
            for (int k = scan.ss; k <= scan.se; ++k) {
                int sym = decode_huffman(br, ac);
                const int r = sym >> 4;
                sym &= 15;
                if (sym) {
                    k += r;
                    const int bits = br.get(sym);
                    if (k < 64) coef[kZigzag[k]] = std::int16_t(extend(bits, sym) * (1 << scan.al));
                } else {
                    if (r == 15) k += 15;
                    else {
                        eobrun = 1 << r;
                        if (r) eobrun += br.get(r);
                        --eobrun;
                        break;
                    }
                }
            }
            return true;
        }
        // AC refinement
        const int p1 = 1 << scan.al, m1 = -1 * (1 << scan.al);
        int k = scan.ss;
        if (eobrun <= 0) {
            for (; k <= scan.se; ++k) {
                int sym = decode_huffman(br, ac);
                int r = sym >> 4;
                sym &= 15;
                int s = 0;
                if (sym) {
                    s = br.bit() ? p1 : m1;
                } else if (r != 15) {
                    eobrun = 1 << r;
                    if (r) eobrun += br.get(r);
                    break;
                }
                do {
                    std::int16_t* c0 = &coef[kZigzag[k]];
                    if (*c0 != 0) {
                        if (br.bit()) {
                            if ((*c0 & p1) == 0) *c0 = std::int16_t(*c0 >= 0 ? *c0 + p1 : *c0 + m1);
                        }
                    } else {
                        if (--r < 0) break;
                    }
                    ++k;
                } while (k <= scan.se);
                if (s && k < 64) coef[kZigzag[k]] = std::int16_t(s);
            }
        }
        if (eobrun > 0) {
            for (; k <= scan.se; ++k) {
                std::int16_t* c0 = &coef[kZigzag[k]];
                if (*c0 != 0 && br.bit()) {
                    if ((*c0 & p1) == 0) *c0 = std::int16_t(*c0 >= 0 ? *c0 + p1 : *c0 + m1);
                }
            }
            --eobrun;
        }
        return true;
    }

    bool parse(bool header_only) {
        if (u16() != 0xFFD8) return fail("not a JPEG file");
        for (;;) {
            // next marker
            int c = u8();
            if (c < 0) return fail("premature end of file");
            if (c != 0xFF) continue;
            int marker;
            do marker = u8(); while (marker == 0xFF);
            if (marker < 0) return fail("premature end of file");
            if (marker == 0 || (marker >= 0xD0 && marker <= 0xD7) || marker == 0x01) continue;
            if (marker == 0xD9) break;  // EOI before any scan data
            if (marker == 0xD8) continue;
            const int length = u16();
            if (length < 2) return fail("bad marker length");
            const std::size_t next = pos + std::size_t(length - 2);
            if (next > file.size()) return fail("premature end of file");
            const int payload = length - 2;
            switch (marker) {
            case 0xC0: case 0xC1: case 0xC2:
                if (!read_sof(marker, length)) return false;
                if (header_only) return true;
                break;
            case 0xC3: case 0xC5: case 0xC6: case 0xC7: case 0xC9: case 0xCA: case 0xCB: case 0xCD: case 0xCE: case 0xCF:
                return fail("unsupported JPEG process");
            case 0xC4: if (!read_dht(payload)) return false; break;
            case 0xDB: if (!read_dqt(payload)) return false; break;
            case 0xDD: restart_interval = u16(); break;
            case 0xE0:
                if (payload >= 5 && std::memcmp(file.data() + pos, "JFIF\0", 5) == 0) saw_jfif = true;
                break;
            case 0xEE:
                if (payload >= 12 && std::memcmp(file.data() + pos, "Adobe", 5) == 0) { saw_adobe = true; adobe_transform = file[pos + 11]; }
                break;
            case 0xDA: {
                if (!saw_sof) return fail("SOS before SOF");
                prepare_geometry();
                const int ns = u8();
                if (ns < 1 || ns > 4 || length != 6 + 2 * ns) return fail("bad SOS");
                Scan scan;
                for (int i = 0; i < ns; ++i) {
                    const int id = u8(), tables = u8();
                    int found = -1;
                    for (std::size_t k = 0; k < comps.size(); ++k) if (comps[k].id == id) { found = int(k); break; }
                    if (found < 0) return fail("bad component id in SOS");
                    comps[found].dc_table = (tables >> 4) & 3;
                    comps[found].ac_table = tables & 3;
                    scan.comp.push_back(found);
                }
                scan.ss = u8();
                scan.se = u8();
                const int a = u8();
                scan.ah = a >> 4;
                scan.al = a & 15;
                if (!progressive) { scan.ss = 0; scan.se = 63; scan.ah = scan.al = 0; }
                std::size_t end = 0;
                if (!decode_scan(scan, pos, end)) return false;
                pos = end;
                continue;
            }
            default: break;
            }
            pos = next;
        }
        return true;
    }
};

}  // namespace

bool jpeg_decode(std::span<const std::uint8_t> file, JpegImage& out, std::string& error, bool header_only) {
    Decoder d;
    d.file = file;
    if (!d.parse(header_only)) {
        error = d.error;
        return false;
    }
    if (!d.saw_sof) {
        error = "no image in file";
        return false;
    }
    int jpeg_cs = 0;
    out.width = d.width;
    out.height = d.height;
    out.components = unsigned(d.comps.size());
    out.out_color_space = d.out_color_space(jpeg_cs);
    if (out.out_color_space == 0) {
        error = "unsupported number of components";
        return false;
    }
    if (header_only) return true;
    d.prepare_geometry();
    for (const auto& c : d.comps)
        if (!d.quant_defined[c.quant]) {
            error = "quantization table was not defined";
            return false;
        }
    // IDCT of every block into component planes
    struct Plane { std::vector<std::uint8_t> pixels; std::size_t stride = 0; };
    std::vector<Plane> planes(d.comps.size());
    for (std::size_t i = 0; i < d.comps.size(); ++i) {
        const Component& c = d.comps[i];
        Plane& p = planes[i];
        p.stride = std::size_t(c.padded_blocks_w) * 8;
        p.pixels.assign(p.stride * c.padded_blocks_h * 8, 0);
        for (unsigned by = 0; by < c.padded_blocks_h; ++by)
            for (unsigned bx = 0; bx < c.padded_blocks_w; ++bx)
                idct_islow(&c.coefficients[(std::size_t(by) * c.padded_blocks_w + bx) * 64], d.quant[c.quant].data(), &p.pixels[std::size_t(by) * 8 * p.stride + bx * 8], p.stride);
    }
    // upsampling to the full size (jdsample.c with do_fancy_upsampling)
    const std::size_t w = d.width, h = d.height;
    std::vector<std::vector<std::uint8_t>> full(d.comps.size(), std::vector<std::uint8_t>(w * h));
    for (std::size_t i = 0; i < d.comps.size(); ++i) {
        const Component& c = d.comps[i];
        const Plane& p = planes[i];
        const int hx = d.max_h / c.h, vx = d.max_v / c.v;
        const unsigned dw = c.downsampled_width, dh = c.downsampled_height;
        auto& dest = full[i];
        const auto at = [&](long row, long col) { return int(p.pixels[std::size_t(row) * p.stride + std::size_t(col)]); };
        // context rows: above the first and below the last real row are copies of those rows
        const auto row_clamped = [&](long row) { return row < 0 ? 0L : (row >= long(dh) ? long(dh) - 1 : row); };
        if (c.h == d.max_h && c.v == d.max_v) {
            for (std::size_t y = 0; y < h; ++y) std::memcpy(&dest[y * w], &p.pixels[y * p.stride], w);
        } else if (d.max_h % c.h || d.max_v % c.v) {
            error = "fractional sampling not implemented";
            return false;
        } else if (hx == 2 && vx == 1 && dw > 2) {  // h2v1_fancy_upsample
            for (std::size_t y = 0; y < h; ++y) {
                std::vector<std::uint8_t> line(std::size_t(dw) * 2 + 2);
                std::size_t o = 0;
                const std::size_t row = y;
                line[o++] = std::uint8_t(at(long(row), 0));
                line[o++] = std::uint8_t((at(long(row), 0) * 3 + at(long(row), 1) + 2) >> 2);
                for (unsigned x = 1; x + 1 < dw; ++x) {
                    const int in3 = at(long(row), x) * 3;
                    line[o++] = std::uint8_t((in3 + at(long(row), x - 1) + 1) >> 2);
                    line[o++] = std::uint8_t((in3 + at(long(row), x + 1) + 2) >> 2);
                }
                line[o++] = std::uint8_t((at(long(row), dw - 1) * 3 + at(long(row), dw - 2) + 1) >> 2);
                line[o++] = std::uint8_t(at(long(row), dw - 1));
                std::memcpy(&dest[y * w], line.data(), w);
            }
        } else if (hx == 2 && vx == 2 && dw > 2) {  // h2v2_fancy_upsample
            for (std::size_t y = 0; y < h; ++y) {
                const long inrow = long(y / 2);
                const long other = (y & 1) ? inrow + 1 : inrow - 1;
                const long r0 = row_clamped(inrow), r1 = row_clamped(other);
                std::vector<std::uint8_t> line(std::size_t(dw) * 2 + 2);
                std::size_t o = 0;
                const auto colsum = [&](unsigned x) { return at(r0, x) * 3 + at(r1, x); };
                int thiscolsum = colsum(0), nextcolsum = colsum(1), lastcolsum;
                line[o++] = std::uint8_t((thiscolsum * 4 + 8) >> 4);
                line[o++] = std::uint8_t((thiscolsum * 3 + nextcolsum + 7) >> 4);
                lastcolsum = thiscolsum;
                thiscolsum = nextcolsum;
                for (unsigned x = 2; x < dw; ++x) {
                    nextcolsum = colsum(x);
                    line[o++] = std::uint8_t((thiscolsum * 3 + lastcolsum + 8) >> 4);
                    line[o++] = std::uint8_t((thiscolsum * 3 + nextcolsum + 7) >> 4);
                    lastcolsum = thiscolsum;
                    thiscolsum = nextcolsum;
                }
                line[o++] = std::uint8_t((thiscolsum * 3 + lastcolsum + 8) >> 4);
                line[o++] = std::uint8_t((thiscolsum * 4 + 7) >> 4);
                std::memcpy(&dest[y * w], line.data(), w);
            }
        } else {  // replication (h2v1_upsample, h2v2_upsample, int_upsample)
            for (std::size_t y = 0; y < h; ++y)
                for (std::size_t x = 0; x < w; ++x) dest[y * w + x] = p.pixels[(y / std::size_t(vx)) * p.stride + x / std::size_t(hx)];
        }
    }
    // colour conversion (jdcolor.c)
    out.pixels.assign(w * h * (out.out_color_space == 1 ? 1 : out.out_color_space == 2 ? 3 : 4), 0);
    const auto clamp8 = [](int v) { return std::uint8_t(v < 0 ? 0 : v > 255 ? 255 : v); };
    if (out.out_color_space == 1) {
        std::memcpy(out.pixels.data(), full[0].data(), w * h);
    } else if (out.out_color_space == 2) {
        const bool ycc = jpeg_cs == 3;
        std::array<int, 256> cr_r, cb_b, cr_g, cb_g;
        const auto fix = [](double x) { return std::int32_t(x * 65536.0 + 0.5); };
        for (int i = 0; i < 256; ++i) {
            const int x = i - 128;
            cr_r[i] = (fix(1.40200) * x + 32768) >> 16;
            cb_b[i] = (fix(1.77200) * x + 32768) >> 16;
            cr_g[i] = -fix(0.71414) * x;
            cb_g[i] = -fix(0.34414) * x + 32768;
        }
        for (std::size_t i = 0; i < w * h; ++i) {
            if (ycc) {
                const int y = full[0][i], cb = full[1][i], cr = full[2][i];
                out.pixels[i * 3] = clamp8(y + cr_r[cr]);
                out.pixels[i * 3 + 1] = clamp8(y + ((cb_g[cb] + cr_g[cr]) >> 16));
                out.pixels[i * 3 + 2] = clamp8(y + cb_b[cb]);
            } else {
                for (int k = 0; k < 3; ++k) out.pixels[i * 3 + k] = full[k][i];
            }
        }
    } else {
        for (std::size_t i = 0; i < w * h; ++i)
            for (int k = 0; k < 4; ++k) out.pixels[i * 4 + k] = full[k][i];
    }
    return true;
}

}  // namespace videlicet::runtime::ifl
