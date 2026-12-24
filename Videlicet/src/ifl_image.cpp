#include "videlicet/ifl_image.hpp"

#include <zlib.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <optional>

namespace videlicet::runtime::ifl {
namespace {

// iflColorModel numbers (the jump table of convert_from_image 004E1ED0 and the plug-ins' colorModelIsSupported)
constexpr int kLuminance = 2, kRGB = 3, kRGBPalette = 4, kRGBA = 5, kLuminanceAlpha = 13;
constexpr int kUpperLeft = 1, kLowerLeft = 4;  // iflOrientation: the origin of the rows a plug-in delivers
constexpr int kTypeBit = 1, kTypeUChar = 2, kTypeChar = 4, kTypeUShort = 8;
constexpr int kBGR = 9, kABGR = 10;

// stdio-like sequential reader over the file bytes (getc returns -1 at the end, fread fails when short)
struct Stream {
    std::span<const std::uint8_t> bytes;
    std::size_t pos = 0;
    bool eof = false;
    int getc() {
        if (pos >= bytes.size()) { eof = true; return -1; }
        return bytes[pos++];
    }
    bool read(std::uint8_t* out, std::size_t count) {
        if (bytes.size() - std::min(pos, bytes.size()) < count) { pos = bytes.size(); eof = true; return false; }
        if (count) std::memcpy(out, bytes.data() + pos, count);
        pos += count;
        return true;
    }
    void seek(std::size_t to) { pos = to; }
    void skip(std::size_t count) { pos += count; }
    std::size_t remaining() const { return pos < bytes.size() ? bytes.size() - pos : 0; }
};

// what an iflFile hands to convert_from_image: native layout, uchar or not, one color model
struct Raster {
    unsigned width = 0, height = 0, channels = 0;
    int dtype = kTypeUChar, color_model = 0, orientation = kLowerLeft;
    std::vector<std::uint8_t> data;  // width * height * channels, rows in the file's orientation, interleaved
    std::vector<std::uint8_t> colormap;  // colormap_channels interleaved entries (a palette image)
    unsigned colormap_channels = 0, colormap_size = 0;
};

struct Opened {
    bool ok = false;
    std::string message;
    Raster raster;
};
Opened fail(std::string message) {
    Opened o;
    o.message = std::move(message);
    return o;
}

// ---- BMP: iflBMP0.dll (iflBMPFile::openFile 10001EF0, Header::read 100012B0, InfoHeader::read 100015D0, getPage1/4/8/24 10002AB0 .. 10002DC0, decodePage 10002880) ----------
std::uint32_t le32(const std::uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (std::uint32_t(p[3]) << 24); }
std::uint16_t le16(const std::uint8_t* p) { return std::uint16_t(p[0] | (p[1] << 8)); }

Opened open_bmp(std::span<const std::uint8_t> file, bool decode) {
    Stream in{file};
    std::uint8_t header[14];
    if (!in.read(header, 14)) return fail("BMP: short file header");
    if (le16(header) != 19778) return fail("BMP: bad magic");
    const std::uint32_t data_offset = le32(header + 10);
    std::uint8_t size_bytes[4];
    if (!in.read(size_bytes, 4)) return fail("BMP: short info header");
    const std::uint32_t header_size = le32(size_bytes);
    std::uint32_t width, height, compression = 0, colors_used = 0;
    unsigned planes, bits;
    if (header_size == 40) {
        std::uint8_t info[36];
        if (!in.read(info, 36)) return fail("BMP: short info header");
        width = le32(info);
        height = le32(info + 4);
        planes = le16(info + 8);
        bits = le16(info + 10);
        compression = le32(info + 12);
        colors_used = le32(info + 28);
    } else {
        // any other size is read as the 12 byte OS/2 header (width and height as 16 bit values)
        std::uint8_t info[8];
        if (!in.read(info, 8)) return fail("BMP: short info header");
        width = le16(info);
        height = le16(info + 2);
        planes = le16(info + 4);
        bits = le16(info + 6);
    }
    if ((bits != 1 && bits != 4 && bits != 8 && bits != 24) || planes != 1 || compression > 2 || ((bits == 1 || bits == 24) && compression != 0) || (bits == 4 && compression == 1) ||
        (bits == 8 && compression == 2))
        return fail("BMP: unsupported header");
    Opened o;
    Raster& r = o.raster;
    r.dtype = kTypeUChar;
    r.orientation = kLowerLeft;
    r.width = width;
    r.height = height;
    if (bits == 24) {
        r.color_model = kRGB;
        r.channels = 3;
    } else {
        const std::size_t entries = colors_used ? colors_used : std::size_t(1) << bits;
        const std::size_t entry_bytes = header_size == 40 ? 4 : 3;
        if (entries > (1u << 24) || in.remaining() < entries * entry_bytes) return fail("Palette not complete in BMP file");
        std::vector<std::uint8_t> raw(entries * entry_bytes);
        in.read(raw.data(), raw.size());
        r.colormap.resize(entries * 3);
        for (std::size_t i = 0; i < entries; ++i) {  // B, G, R(, unused) -> R, G, B
            r.colormap[i * 3] = raw[i * entry_bytes + 2];
            r.colormap[i * 3 + 1] = raw[i * entry_bytes + 1];
            r.colormap[i * 3 + 2] = raw[i * entry_bytes];
        }
        r.colormap_channels = 3;
        r.colormap_size = unsigned(entries);
        r.color_model = kRGBPalette;
        r.channels = 1;
    }
    if (std::int32_t(height) <= 0 || std::int32_t(width) <= 0 || width > 0x10000 || height > 0x10000) return fail("BMP: size not supported");
    // getPage: seek to the data offset of the file header, then the rows
    if (!decode) { o.ok = true; return o; }  // iflFile::open reads the headers and the palette only
    in.seek(data_offset);
    const std::size_t w = width, h = height;
    r.data.assign(w * h * r.channels, 0);
    if (bits == 24) {
        const std::size_t row = w * 3, pad = (4 - (row & 3)) & 3;
        for (std::size_t y = 0; y < h; ++y) {
            if (!in.read(r.data.data() + y * row, row)) return fail("BMP: short pixel data");
            in.skip(pad);
            for (std::size_t x = 0; x < w; ++x) std::swap(r.data[y * row + x * 3], r.data[y * row + x * 3 + 2]);
        }
    } else if (compression != 0) {
        // decodePage: RLE8 / RLE4 into one index per byte; the delta escape and the absolute runs are the plug-in's (a delta is measured from the buffer start, an absolute
        // run is not padded to an even byte count)
        std::size_t p = 0, row_offset = 0, rows = 0;
        const auto put = [&](std::size_t at, int value) { if (at < r.data.size()) r.data[at] = std::uint8_t(value); };
        while (rows < h) {
            const int n = in.getc();
            if (n < 0) return fail("BMP: RLE data ends");
            if (n != 0) {
                const int c = in.getc();
                if (compression == 1) {
                    for (int i = 0; i < n; ++i) put(p + i, c & 0xFF);
                    p += n;
                } else {
                    const int hi = (c >> 4) & 0xF, lo = c & 0xF;
                    for (int i = 0; i < (n & ~1) / 2; ++i) { put(p, hi); put(p + 1, lo); p += 2; }
                    if (n & 1) put(p++, hi);
                }
                if (in.eof) return fail("BMP: RLE data ends");
            } else {
                const int c = in.getc();
                if (c < 0) return fail("BMP: RLE data ends");
                if (c == 0) { row_offset += w; p = row_offset; ++rows; }
                else if (c == 1) break;
                else if (c == 2) {
                    const int dx = in.getc();
                    if (dx < 0) return fail("BMP: RLE data ends");
                    const int dy = in.getc();
                    if (dy < 0) return fail("BMP: RLE data ends");
                    rows += dy;
                    p = p + dx - row_offset + w * dy;
                    row_offset = w * dy;
                } else if (compression == 1) {
                    for (int i = 0; i < c; ++i) {
                        const int v = in.getc();
                        if (v < 0) return fail("BMP: RLE data ends");
                        put(p++, v);
                    }
                } else {
                    for (int i = 0; i < (c & ~1); i += 2) {
                        const int v = in.getc();
                        if (v < 0) return fail("BMP: RLE data ends");
                        put(p, (v >> 4) & 0xF);
                        put(p + 1, v & 0xF);
                        p += 2;
                    }
                    if (c & 1) {
                        const int v = in.getc();
                        if (v < 0) return fail("BMP: RLE data ends");
                        put(p++, (v >> 4) & 0xF);
                    }
                }
                if (in.eof) return fail("BMP: RLE data ends");
            }
        }
    } else if (bits == 8) {
        const std::size_t pad = (4 - (w & 3)) & 3;
        for (std::size_t y = 0; y < h; ++y) {
            if (!in.read(r.data.data() + y * w, w)) return fail("BMP: short pixel data");
            in.skip(pad);
        }
    } else if (bits == 4) {
        const std::size_t packed = (w + 1) >> 1, stride = (packed + 3) & ~std::size_t(3);
        std::vector<std::uint8_t> row(stride);
        for (std::size_t y = 0; y < h; ++y) {
            if (!in.read(row.data(), stride)) return fail("BMP: short pixel data");
            for (std::size_t x = 0; x < w; ++x) r.data[y * w + x] = (x & 1) ? (row[x / 2] & 0xF) : (row[x / 2] >> 4);
        }
    } else {  // 1 bit
        const std::size_t packed = (w + 7) >> 3, stride = (packed + 3) & ~std::size_t(3);
        std::vector<std::uint8_t> row(stride);
        for (std::size_t y = 0; y < h; ++y) {
            if (!in.read(row.data(), stride)) return fail("BMP: short pixel data");
            for (std::size_t x = 0; x < w; ++x) r.data[y * w + x] = (row[x / 8] >> (7 - (x & 7))) & 1;
        }
    }
    o.ok = true;
    return o;
}

// ---- PPM: iflPPM0.dll (iflPPMFile::openFile 10001290, getPage 10001520, the pbmplus header reader 10001C20) -----------------------------------------------------------
Opened open_ppm(std::span<const std::uint8_t> file, bool decode) {
    Stream in{file};
    const auto next = [&]() { return in.getc(); };
    const auto skip_space = [&]() {
        int c;
        do {
            c = next();
            if (c == '#') { do c = next(); while (c != '\n' && c != -1); }
        } while (c == ' ' || c == '\t' || c == '\r' || c == '\n');
        return c;
    };
    // pm_getuint: leading white space and comments, then digits; the character after the digits is consumed
    const auto get_uint = [&](long& value) {
        int c = skip_space();
        if (c < '0' || c > '9') return false;
        value = 0;
        do {
            value = value * 10 + (c - '0');
            if (value > 0x7FFFFFFF / 10) return false;
            c = next();
        } while (c >= '0' && c <= '9');
        return true;
    };
    if (next() != 'P') return fail("PPM: bad magic number");
    const int digit = next();
    if (digit < '1' || digit > '6') return fail("PPM: bad magic number");
    long cols = 0, rows = 0, maxval = 1;
    if (!get_uint(cols) || !get_uint(rows)) return fail("PPM: header");
    const bool bitmap = digit == '1' || digit == '4';
    if (!bitmap) {
        if (!get_uint(maxval) || maxval == 0 || maxval > 65535) return fail("PPM: maxval");
    }
    if (cols <= 0 || rows <= 0) return fail("PPM: size");
    Opened o;
    Raster& r = o.raster;
    r.width = unsigned(cols);
    r.height = unsigned(rows);
    r.orientation = kUpperLeft;
    const bool color = digit == '3' || digit == '6';
    r.channels = color ? 3 : 1;
    r.color_model = color ? kRGB : kLuminance;
    r.dtype = bitmap ? kTypeBit : (maxval >= 256 ? kTypeUShort : kTypeUChar);
    o.ok = true;
    if (!decode || r.dtype != kTypeUChar) return o;  // convert_from_image refuses it; nothing to decode
    const std::size_t samples = std::size_t(r.width) * r.height * r.channels;
    r.data.assign(samples, 0);
    if (digit == '5' || digit == '6') {
        for (std::size_t i = 0; i < samples; ++i) {
            const int c = in.getc();
            if (c < 0) return fail("PPM: premature EOF");
            r.data[i] = std::uint8_t(c);
        }
    } else {  // P2 / P3: plain text samples; the stored value is the low byte
        for (std::size_t i = 0; i < samples; ++i) {
            long v;
            if (!get_uint(v)) return fail("PPM: premature EOF");
            r.data[i] = std::uint8_t(v);
        }
    }
    return o;
}

// ---- SGI: iflSGI0.dll over SGI's libimage (iflSGIFile::openFile 10001310, getPage 10001970, initColorModel 100015B0) ------------------------------------------------------
Opened open_sgi(std::span<const std::uint8_t> file, bool decode) {
    if (file.size() < 512) return fail("SGI: short header");
    const bool swapped = file[0] == 0xDA && file[1] == 0x01;
    if (!swapped && !(file[0] == 0x01 && file[1] == 0xDA)) return fail("SGI: bad magic");
    const auto u16 = [&](std::size_t at) { return unsigned(swapped ? (file[at] | (file[at + 1] << 8)) : ((file[at] << 8) | file[at + 1])); };
    const auto u32 = [&](std::size_t at) {
        return swapped ? (std::uint32_t(file[at]) | (std::uint32_t(file[at + 1]) << 8) | (std::uint32_t(file[at + 2]) << 16) | (std::uint32_t(file[at + 3]) << 24))
                       : ((std::uint32_t(file[at]) << 24) | (std::uint32_t(file[at + 1]) << 16) | (std::uint32_t(file[at + 2]) << 8) | file[at + 3]);
    };
    const bool rle = file[2] == 1;
    const unsigned bpc = file[3];
    unsigned dim = u16(4), xsize = u16(6), ysize = u16(8), zsize = u16(10);
    if (dim < 3) zsize = 1;
    if (dim < 2) ysize = 1;
    const std::uint32_t pixmax = u32(16);  // pixmin (offset 12) is >= 0: the range test only depends on the maximum
    const std::uint32_t colormap = u32(104);
    if ((bpc != 1 && bpc != 2) || xsize == 0 || ysize == 0 || zsize == 0) return fail("SGI: bad header");
    if (zsize > 4) return fail("SGI: unsupported channel count");
    if (colormap == 2 && zsize == 1) return fail("SGI: screen colormap images are not reconstructed");
    Opened o;
    Raster& r = o.raster;
    r.width = xsize;
    r.height = ysize;
    r.channels = zsize;
    r.orientation = kLowerLeft;
    r.color_model = zsize == 1 ? kLuminance : zsize == 2 ? kLuminanceAlpha : zsize == 3 ? kRGB : kRGBA;
    // iflDataTypeFromRange(pixmin, pixmax): every sample range that fits a byte is delivered as uchar, else as ushort
    r.dtype = (double(pixmax) <= 255.0) ? kTypeUChar : kTypeUShort;
    o.ok = true;
    if (!decode || r.dtype != kTypeUChar) return o;
    r.data.assign(std::size_t(xsize) * ysize * zsize, 0);
    std::vector<std::uint16_t> row(xsize);
    const std::size_t rows_total = std::size_t(ysize) * zsize;
    for (unsigned y = 0; y < ysize; ++y) {
        for (unsigned z = 0; z < zsize; ++z) {
            const std::size_t index = y + std::size_t(z) * ysize;
            if (!rle) {
                const std::size_t at = 512 + index * xsize * bpc;
                if (at + std::size_t(xsize) * bpc > file.size()) return fail("SGI: short pixel data");
                for (unsigned x = 0; x < xsize; ++x) row[x] = bpc == 1 ? file[at + x] : std::uint16_t(swapped ? (file[at + 2 * x] | (file[at + 2 * x + 1] << 8)) : ((file[at + 2 * x] << 8) | file[at + 2 * x + 1]));
            } else {
                if (512 + (index + 1) * 4 > file.size() || 512 + (rows_total + index + 1) * 4 > file.size()) return fail("SGI: short row table");
                std::size_t at = u32(512 + index * 4);
                unsigned x = 0;
                for (;;) {
                    if (at + bpc > file.size()) return fail("SGI: short pixel data");
                    unsigned pixel = bpc == 1 ? file[at] : unsigned(swapped ? (file[at] | (file[at + 1] << 8)) : ((file[at] << 8) | file[at + 1]));
                    at += bpc;
                    unsigned count = pixel & 0x7F;
                    if (count == 0) break;
                    if (pixel & 0x80) {
                        while (count--) {
                            if (at + bpc > file.size()) return fail("SGI: short pixel data");
                            const unsigned v = bpc == 1 ? file[at] : unsigned(swapped ? (file[at] | (file[at + 1] << 8)) : ((file[at] << 8) | file[at + 1]));
                            at += bpc;
                            if (x < xsize) row[x] = std::uint16_t(v);
                            ++x;
                        }
                    } else {
                        if (at + bpc > file.size()) return fail("SGI: short pixel data");
                        const unsigned v = bpc == 1 ? file[at] : unsigned(swapped ? (file[at] | (file[at + 1] << 8)) : ((file[at] << 8) | file[at + 1]));
                        at += bpc;
                        while (count--) {
                            if (x < xsize) row[x] = std::uint16_t(v);
                            ++x;
                        }
                    }
                }
            }
            for (unsigned x = 0; x < xsize; ++x) r.data[(std::size_t(y) * xsize + x) * zsize + z] = std::uint8_t(row[x]);  // the low byte of the 16 bit sample
        }
    }
    return o;
}

// ---- GIF: iflGIF0.dll (readHeader 10001940, readScreen 10001B40, getHeader 10001BE0, readColormap 100023F0, readLocalMap 100025F0, readExtension 10002800, readRaster 10002BB0, process 10002D80,
// unInterlace 10002F50) ------------------------------------------------------------------------------------------------------------------------------------------------------------
Opened open_gif(std::span<const std::uint8_t> file, bool decode) {
    Stream in{file};
    std::uint8_t sig[6];
    if (!in.read(sig, 6) || std::strncmp(reinterpret_cast<const char*>(sig), "GIF", 3) != 0 || !std::isdigit(sig[3]) || !std::isdigit(sig[4]) || !std::islower(sig[5])) return fail("GIF: bad signature");
    std::uint8_t screen[7] = {};
    if (!in.read(screen, 7)) return fail("GIF: short screen descriptor");
    std::vector<std::uint8_t> global;  // RGB triples
    unsigned global_size = 0;
    int transparent = -1;
    const auto read_colormap = [&](unsigned bits, std::vector<std::uint8_t>& out, unsigned& size) {
        size = 1u << bits;
        out.resize(std::size_t(size) * 3);
        return in.read(out.data(), out.size());
    };
    if (screen[4] & 0x80) {
        if (!read_colormap((screen[4] & 7) + 1, global, global_size)) return fail("GIF: short colormap");
    }
    struct Descriptor { unsigned w = 0, h = 0, flags = 0; };
    const auto get_header = [&](Descriptor& d) {
        std::uint8_t b[9];
        if (!in.read(b, 9)) return false;
        d.w = le16(b + 4);
        d.h = le16(b + 6);
        d.flags = b[8];
        return true;
    };
    int count = 0;
    std::size_t first_image = 0;
    for (;;) {
        const int c = in.getc();
        if (c < 0 || c == ';') break;
        if (c == 0) continue;
        if (c == 0x21) {  // extension: only those before the first image are interpreted
            const int label = in.getc();
            if (label < 0) return fail("GIF: short extension");
            if (count == 0 && label == 0xF9) {
                const int len = in.getc();
                std::uint8_t block[256];
                if (len < 0 || !in.read(block, std::size_t(len))) return fail("GIF: short extension");
                transparent = (block[0] & 1) ? block[3] : -1;
                if (in.getc() != 0) return fail("GIF: extension not terminated");
                continue;
            }
            // skip the sub blocks (a length byte of 0 ends them)
            for (;;) {
                const int len = in.getc();
                if (len < 0) return fail("GIF: short extension");
                if (len == 0) break;
                in.skip(std::size_t(len));
            }
            continue;
        }
        if (c != ',') return fail("GIF: unknown block");
        if (count == 0) first_image = in.pos;
        ++count;
        Descriptor d;
        if (!get_header(d)) return fail("GIF: short image descriptor");
        if (d.flags & 0x80) in.skip(std::size_t(3) * (1u << ((d.flags & 7) + 1)));  // a local colormap of this image
        in.getc();  // the minimum code size
        for (;;) {  // skipImage
            const int len = in.getc();
            if (len <= 0) break;
            in.skip(std::size_t(len));
        }
    }
    if (count == 0) return fail("GIF: no image");
    in.seek(first_image);
    Descriptor d;
    if (!get_header(d)) return fail("GIF: short image descriptor");
    std::vector<std::uint8_t> cmap;
    unsigned cmap_size = 0;
    if (d.flags & 0x80) {
        if (!read_colormap((d.flags & 7) + 1, cmap, cmap_size)) return fail("GIF: short colormap");
    } else {
        if (global.empty()) return fail("GIF: no colormap");
        cmap = global;
        cmap_size = global_size;
    }
    Opened o;
    Raster& r = o.raster;
    r.width = d.w;
    r.height = d.h;
    r.channels = 1;
    r.dtype = kTypeUChar;
    r.orientation = kUpperLeft;
    r.color_model = kRGBPalette;
    r.colormap_size = cmap_size;
    if (transparent >= 0) {
        r.colormap_channels = 4;
        r.colormap.resize(std::size_t(cmap_size) * 4);
        for (unsigned i = 0; i < cmap_size; ++i) {
            std::memcpy(&r.colormap[i * 4], &cmap[i * 3], 3);
            r.colormap[i * 4 + 3] = (int(i) != transparent) ? 255 : 0;
        }
    } else {
        r.colormap_channels = 3;
        r.colormap = std::move(cmap);
    }
    if (r.width == 0 || r.height == 0) return fail("GIF: empty image");
    if (!decode) { o.ok = true; return o; }
    // readRaster: LZW
    const std::size_t total = std::size_t(r.width) * r.height;
    std::vector<std::uint8_t> raster(total, 0);
    {
        const int code_size = in.getc();
        if (code_size < 0) return fail("GIF: short raster");
        const int clear = 1 << code_size, eoi = clear + 1;
        int next = clear + 2, bits = code_size + 1, mask = (1 << bits) - 1, previous = -1;
        std::array<int, 4096> prefix{};
        std::array<std::uint8_t, 4096> suffix{};
        for (int i = 0; i < clear && i < 4096; ++i) suffix[i] = std::uint8_t(i);
        std::size_t out = 0;
        std::uint8_t first = 0;
        std::array<std::uint8_t, 4096> stack;
        std::size_t sp = 0;
        std::uint32_t accum = 0;
        int have = 0;
        const auto emit = [&]() { while (sp > 0) { if (out < total) raster[out] = stack[--sp]; else --sp; ++out; } };
        bool finished = false;
        for (;;) {
            int len = in.getc();
            if (len <= 0) break;
            std::uint8_t block[256];
            if (!in.read(block, std::size_t(len))) break;
            for (int i = 0; i < len && !finished; ++i) {
                accum += std::uint32_t(block[i]) << have;
                have += 8;
                while (have >= bits && !finished) {
                    const int code = int(accum & std::uint32_t(mask));
                    accum >>= bits;
                    have -= bits;
                    if (code == eoi) { finished = true; break; }
                    if (code == clear) { bits = code_size + 1; next = clear + 2; previous = -1; mask = (1 << bits) - 1; continue; }
                    if (previous == -1) {
                        if (out < total) raster[out] = suffix[code & 4095];
                        ++out;
                        previous = code;
                        first = std::uint8_t(code);
                        continue;
                    }
                    if (code > next) continue;
                    int walk = code;
                    sp = 0;
                    if (code == next) { stack[sp++] = first; walk = previous; }
                    bool corrupt = false;
                    while (walk > clear) {
                        if (sp >= stack.size()) { corrupt = true; break; }
                        stack[sp++] = suffix[walk & 4095];
                        walk = prefix[walk & 4095];
                    }
                    if (corrupt) return fail("GIF file: corrupt image data");
                    first = suffix[walk & 4095];
                    stack[sp++] = first;
                    if (next < 4096) { prefix[next] = previous; suffix[next] = first; }
                    ++next;
                    if ((mask & next) == 0 && next < 4096) { ++bits; mask = next + mask; }
                    previous = code;
                    emit();
                }
            }
            if (finished || out >= total) break;
        }
    }
    if (d.flags & 0x40) {  // interlaced: unInterlace
        r.data.assign(total, 0);
        std::size_t src = 0;
        const auto pass = [&](unsigned start, unsigned step) {
            for (unsigned y = start; y < r.height; y += step, ++src)
                std::memcpy(&r.data[std::size_t(y) * r.width], &raster[src * r.width], r.width);
        };
        pass(0, 8);
        pass(4, 8);
        pass(2, 4);
        pass(1, 2);
    } else {
        r.data = std::move(raster);
    }
    o.ok = true;
    return o;
}

// ---- PNG: iflPNG0.dll over libpng (iflPNGFile::openFile 100012E0, getPage 10001AD0; png_set_expand when the depth is 2..7 or a tRNS chunk precedes the data) ---------------------
std::uint32_t be32(const std::uint8_t* p) { return (std::uint32_t(p[0]) << 24) | (std::uint32_t(p[1]) << 16) | (std::uint32_t(p[2]) << 8) | p[3]; }

Opened open_png(std::span<const std::uint8_t> file, bool decode) {
    static const std::uint8_t signature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    if (file.size() < 8 || std::memcmp(file.data(), signature, 8) != 0) return fail("PNG: not a PNG file");
    std::size_t at = 8;
    struct Header { std::uint32_t width = 0, height = 0; unsigned depth = 0, color = 0, compression = 0, filter = 0, interlace = 0; } ih;
    bool have_header = false, have_palette = false, have_trns = false;
    std::vector<std::uint8_t> palette, trns, idat;
    for (;;) {
        if (at + 12 > file.size()) return fail("PNG: chunk header");
        const std::uint32_t length = be32(&file[at]);
        const char* type = reinterpret_cast<const char*>(&file[at + 4]);
        if (at + 12 + std::size_t(length) > file.size()) return fail("PNG: chunk data");
        const std::uint8_t* data = &file[at + 8];
        // critical chunks are CRC checked (the crc covers the type and the data)
        const bool critical = (file[at + 4] & 0x20) == 0;
        if (critical && be32(data + length) != crc32(crc32(0, &file[at + 4], 4), data, length)) return fail("PNG: bad CRC value");
        if (std::memcmp(type, "IHDR", 4) == 0) {
            if (length != 13) return fail("PNG: bad IHDR");
            ih = {be32(data), be32(data + 4), data[8], data[9], data[10], data[11], data[12]};
            have_header = true;
        } else if (std::memcmp(type, "PLTE", 4) == 0) {
            if (!have_header) return fail("PNG: missing IHDR before PLTE");
            if (length % 3 != 0 || length > 768) return fail("PNG: invalid palette");
            palette.assign(data, data + length);
            have_palette = true;
        } else if (std::memcmp(type, "tRNS", 4) == 0) {
            if (!have_header || !idat.empty()) {
                // a tRNS after the data is not read by png_read_info
            } else if (ih.color == 3 ? have_palette : (ih.color == 0 || ih.color == 2)) {
                trns.assign(data, data + length);
                have_trns = true;
            }
        } else if (std::memcmp(type, "IDAT", 4) == 0) {
            if (!have_header) return fail("PNG: missing IHDR before IDAT");
            if (ih.color == 3 && !have_palette) return fail("PNG: missing PLTE before IDAT");
            idat.insert(idat.end(), data, data + length);
            // the chunks that follow are collected too (consecutive IDAT chunks)
            at += 12 + length;
            while (at + 12 <= file.size() && std::memcmp(&file[at + 4], "IDAT", 4) == 0) {
                const std::uint32_t more = be32(&file[at]);
                if (at + 12 + std::size_t(more) > file.size()) break;
                idat.insert(idat.end(), &file[at + 8], &file[at + 8] + more);
                at += 12 + more;
            }
            break;
        } else if (std::memcmp(type, "IEND", 4) == 0) {
            return fail("PNG: no image in file");
        } else if (critical) {
            return fail("PNG: unknown critical chunk");
        }
        at += 12 + length;
    }
    if (ih.width == 0 || ih.height == 0 || ih.width > 0x7FFFFFFF || ih.height > 0x7FFFFFFF) return fail("PNG: invalid image size");
    if (ih.depth != 1 && ih.depth != 2 && ih.depth != 4 && ih.depth != 8 && ih.depth != 16) return fail("PNG: invalid bit depth");
    if (ih.color != 0 && ih.color != 2 && ih.color != 3 && ih.color != 4 && ih.color != 6) return fail("PNG: invalid color type");
    if ((ih.color == 3 && ih.depth > 8) || ((ih.color == 2 || ih.color == 4 || ih.color == 6) && ih.depth < 8)) return fail("PNG: invalid color type / bit depth combination");
    if (ih.compression != 0) return fail("PNG: unsupported PNG compression");
    if (ih.filter != 0 || ih.interlace > 1) return fail("PNG: unknown filter or interlace method");
    const unsigned samples = ih.color == 0 ? 1 : ih.color == 2 ? 3 : ih.color == 3 ? 1 : ih.color == 4 ? 2 : 4;
    // the transformations the plug-in asks for: png_set_expand when 2 <= depth < 8 or a tRNS chunk was read
    const bool expand = (ih.depth > 1 && ih.depth < 8) || have_trns;
    unsigned out_depth = ih.depth, out_color = ih.color;
    if (expand) {
        if (ih.color == 3) out_color = have_trns ? 6 : 2;
        else if (ih.color == 0) { out_color = have_trns ? 4 : 0; }
        else if (ih.color == 2 && have_trns) out_color = 6;
        if (ih.depth < 8) out_depth = 8;
    }
    Opened o;
    Raster& r = o.raster;
    r.width = ih.width;
    r.height = ih.height;
    r.orientation = kUpperLeft;
    r.dtype = out_depth == 1 ? kTypeBit : out_depth == 8 ? kTypeUChar : kTypeUShort;
    r.color_model = out_color == 0 ? kLuminance : out_color == 2 ? kRGB : out_color == 3 ? kRGBPalette : out_color == 4 ? kLuminanceAlpha : kRGBA;
    r.channels = out_color == 0 ? 1 : out_color == 2 ? 3 : out_color == 3 ? 1 : out_color == 4 ? 2 : 4;
    if (out_color == 3) {
        r.colormap = palette;
        r.colormap_channels = 3;
        r.colormap_size = unsigned(palette.size() / 3);
        if (r.colormap_size == 0) return fail("PNG: missing palette");
    }
    o.ok = true;
    if (!decode || r.dtype != kTypeUChar) return o;
    if (std::uint64_t(r.width) * r.height * 4 > 0x40000000) return fail("PNG: image too large");
    // inflate the concatenated IDAT data
    const unsigned bits_per_pixel = ih.depth * samples;
    const auto row_bytes = [&](unsigned width) { return (std::size_t(width) * bits_per_pixel + 7) / 8; };
    struct Pass { unsigned x0, y0, dx, dy; };
    static const Pass adam7[7] = {{0, 0, 8, 8}, {4, 0, 8, 8}, {0, 4, 4, 8}, {2, 0, 4, 4}, {0, 2, 2, 4}, {1, 0, 2, 2}, {0, 1, 1, 2}};
    static const Pass whole[1] = {{0, 0, 1, 1}};
    const Pass* passes = ih.interlace ? adam7 : whole;
    const unsigned pass_count = ih.interlace ? 7 : 1;
    std::size_t raw_size = 0;
    for (unsigned p = 0; p < pass_count; ++p) {
        const unsigned pw = (r.width + passes[p].dx - 1 - passes[p].x0) / passes[p].dx, ph = (r.height + passes[p].dy - 1 - passes[p].y0) / passes[p].dy;
        if (r.width > passes[p].x0 && r.height > passes[p].y0 && pw && ph) raw_size += (row_bytes(pw) + 1) * ph;
    }
    std::vector<std::uint8_t> raw(raw_size);
    z_stream z{};
    if (inflateInit(&z) != Z_OK) return fail("PNG: zlib");
    z.next_in = idat.data();
    z.avail_in = unsigned(idat.size());
    z.next_out = raw.data();
    z.avail_out = unsigned(raw.size());
    const int zr = inflate(&z, Z_FINISH);
    const std::size_t produced = raw.size() - z.avail_out;
    inflateEnd(&z);
    (void)zr;  // a damaged stream leaves the rest of the image as zeros (libpng's longjmp in getPage returns OK)
    std::vector<std::uint8_t> decoded(std::size_t(r.width) * r.height * samples * (ih.depth == 16 ? 2 : 1), 0);  // unpacked samples, file orientation
    // unfilter and (for depth < 8) unpack each pass
    const unsigned bytes_pp = std::max(1u, bits_per_pixel / 8);
    std::size_t src = 0;
    std::vector<std::uint8_t> sample_buffer;
    for (unsigned p = 0; p < pass_count; ++p) {
        if (!(r.width > passes[p].x0 && r.height > passes[p].y0)) continue;
        const unsigned pw = (r.width + passes[p].dx - 1 - passes[p].x0) / passes[p].dx, ph = (r.height + passes[p].dy - 1 - passes[p].y0) / passes[p].dy;
        if (!pw || !ph) continue;
        const std::size_t rb = row_bytes(pw);
        std::vector<std::uint8_t> previous(rb, 0), current(rb);
        for (unsigned y = 0; y < ph; ++y) {
            if (src + 1 + rb > produced) goto done;
            const int filter = raw[src];
            std::memcpy(current.data(), &raw[src + 1], rb);
            src += 1 + rb;
            for (std::size_t i = 0; i < rb; ++i) {
                const int a = i >= bytes_pp ? current[i - bytes_pp] : 0, b = previous[i], c = i >= bytes_pp ? previous[i - bytes_pp] : 0;
                switch (filter) {
                case 1: current[i] = std::uint8_t(current[i] + a); break;
                case 2: current[i] = std::uint8_t(current[i] + b); break;
                case 3: current[i] = std::uint8_t(current[i] + ((a + b) >> 1)); break;
                case 4: {
                    const int pa = std::abs(b - c), pb = std::abs(a - c), pc = std::abs(a + b - 2 * c);
                    current[i] = std::uint8_t(current[i] + ((pa <= pb && pa <= pc) ? a : (pb <= pc ? b : c)));
                    break;
                }
                default: break;
                }
            }
            // place the pixels of this row
            const unsigned yy = passes[p].y0 + y * passes[p].dy;
            for (unsigned x = 0; x < pw; ++x) {
                const unsigned xx = passes[p].x0 + x * passes[p].dx;
                for (unsigned s = 0; s < samples; ++s) {
                    unsigned v;
                    const std::size_t sample_index = std::size_t(x) * samples + s;
                    if (ih.depth == 8) v = current[sample_index];
                    else if (ih.depth == 16) v = (current[sample_index * 2] << 8) | current[sample_index * 2 + 1];
                    else {
                        const std::size_t bit = sample_index * ih.depth;
                        v = (current[bit / 8] >> (8 - ih.depth - (bit % 8))) & ((1u << ih.depth) - 1);
                    }
                    const std::size_t at_out = (std::size_t(yy) * r.width + xx) * samples + s;
                    if (ih.depth == 16) { decoded[at_out * 2] = std::uint8_t(v >> 8); decoded[at_out * 2 + 1] = std::uint8_t(v); }
                    else decoded[at_out] = std::uint8_t(v);
                }
            }
            previous = current;
        }
    }
done:
    if (ih.depth == 16) return o;  // dtype is ushort: refused by convert_from_image
    // png_do_expand and the final layout
    const std::size_t pixels = std::size_t(r.width) * r.height;
    r.data.assign(pixels * r.channels, 0);
    const unsigned max_sample = (1u << ih.depth) - 1;
    const auto scale = [&](unsigned v) { return std::uint8_t(ih.depth == 8 ? v : v * 255 / max_sample); };
    for (std::size_t i = 0; i < pixels; ++i) {
        if (ih.color == 3 && expand) {
            const unsigned index = decoded[i];
            r.data[i * r.channels] = index * 3 + 2 < palette.size() ? palette[index * 3] : 0;
            r.data[i * r.channels + 1] = index * 3 + 2 < palette.size() ? palette[index * 3 + 1] : 0;
            r.data[i * r.channels + 2] = index * 3 + 2 < palette.size() ? palette[index * 3 + 2] : 0;
            if (r.channels == 4) r.data[i * 4 + 3] = index < trns.size() ? trns[index] : 255;
        } else if (ih.color == 0) {
            const unsigned v = decoded[i];
            r.data[i * r.channels] = scale(v);
            if (r.channels == 2) {
                const unsigned key = trns.size() >= 2 ? (trns[0] << 8 | trns[1]) : 0;
                r.data[i * 2 + 1] = (trns.size() >= 2 && v == (ih.depth == 8 ? (key & 0xFF) : key)) ? 0 : 255;
            }
        } else if (ih.color == 2 && out_color == 6) {
            for (unsigned s = 0; s < 3; ++s) r.data[i * 4 + s] = decoded[i * 3 + s];
            const bool keyed = trns.size() >= 6 && decoded[i * 3] == trns[1] && decoded[i * 3 + 1] == trns[3] && decoded[i * 3 + 2] == trns[5];
            r.data[i * 4 + 3] = keyed ? 0 : 255;
        } else {
            for (unsigned s = 0; s < samples; ++s) r.data[i * samples + s] = decoded[i * samples + s];
        }
    }
    return o;
}

// ---- JFIF: iflJFIF0.dll over libjpeg (iflJFIFFile::openFile 100013D0: gray -> luminance, RGB / YCbCr -> RGB, CMYK -> a color model that import refuses) ----------------------------
Opened open_jfif(std::span<const std::uint8_t> file, bool decode) {
    JpegImage image;
    std::string error;
    if (!jpeg_decode(file, image, error, !decode)) return fail("JFIF: " + error);
    Opened o;
    Raster& r = o.raster;
    r.width = image.width;
    r.height = image.height;
    r.dtype = kTypeUChar;
    r.orientation = kUpperLeft;
    switch (image.out_color_space) {
    case 1: r.channels = 1; r.color_model = kLuminance; break;
    case 2: r.channels = 3; r.color_model = kRGB; break;
    case 4: r.channels = 4; r.color_model = 8; break;  // iflCMYK: convert_from_image prints "color model 8 not supported"
    default: return fail("JFIF: unsupported color space");
    }
    if (decode) r.data = std::move(image.pixels);
    o.ok = true;
    return o;
}

// ---- the text readers (XBM, XPM): fgets(buffer, 4096, stream) over the binary descriptor iflFile::open 1000BC40 opened (O_BINARY: the '\r' of a CRLF file stays in the line) ------
struct LineReader {
    Stream in;
    // fgets: false at the end of the file when nothing is read; the line keeps its '\n'; at most 4095 characters
    bool fgets(std::string& line) {
        if (in.remaining() == 0) return false;
        line.clear();
        while (line.size() < 4095) {
            const int c = in.getc();
            if (c < 0) break;
            line.push_back(char(c));
            if (c == '\n') break;
        }
        const auto nul = line.find('\0');  // the plug-ins see a C string
        if (nul != std::string::npos) line.resize(nul);
        return true;
    }
};
bool c_isspace(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
std::size_t skip_spaces(const std::string& s, std::size_t at) {
    while (at < s.size() && c_isspace((unsigned char)s[at])) ++at;
    return at;
}
// sscanf's literal matching: a blank in the format skips any white space (none too), other characters must match
bool match_literal(const std::string& s, std::size_t& at, const char* literal) {
    for (const char* f = literal; *f; ++f) {
        if (*f == ' ') { at = skip_spaces(s, at); continue; }
        if (at >= s.size() || s[at] != *f) return false;
        ++at;
    }
    return true;
}
// sscanf %d (the CRT's: white space, a sign, decimal digits; the value wraps)
bool scan_int(const std::string& s, std::size_t& at, int& value) {
    at = skip_spaces(s, at);
    bool negative = false;
    if (at < s.size() && (s[at] == '+' || s[at] == '-')) negative = s[at++] == '-';
    if (at >= s.size() || s[at] < '0' || s[at] > '9') return false;
    std::uint32_t v = 0;
    while (at < s.size() && s[at] >= '0' && s[at] <= '9') v = v * 10 + std::uint32_t(s[at++] - '0');
    value = int(negative ? 0u - v : v);
    return true;
}
// sscanf %s: white space, then the characters up to the next white space
bool scan_word(const std::string& s, std::size_t& at, std::string& word) {
    at = skip_spaces(s, at);
    const std::size_t from = at;
    while (at < s.size() && !c_isspace((unsigned char)s[at])) ++at;
    word = s.substr(from, at - from);
    return at > from;
}

// ---- XBM: iflXBM0.dll (iflXBMFile::getLine 10001210, openFile 10001300, getPage 100016B0). The format database has no `match` line for XBM: iflFile::open reaches it by the
// ".xbm" suffix only. The plug-in delivers 1-bit data (iflBit, color model 1), which convert_from_image 004E1ED0 refuses ("Data format 1 not supported"), so the bits are never read.
// getLine: the next line that is not blank and not a comment ("/*" at the start, up to the line with "*/"); 15 at the end of the file or for a line of 4095 characters
int xbm_get_line(LineReader& reader, std::string& line) {
    for (;;) {
        if (!reader.fgets(line) || line.size() == 4095) return 15;
        if (line.compare(0, 2, "/*") == 0) {
            if (line.find("*/") == std::string::npos) {
                bool closed = false;
                while (reader.fgets(line) && line.size() != 4095)
                    if (line.find("*/") != std::string::npos) { closed = true; break; }
                if (!closed) return 15;
            }
            continue;
        }
        if (skip_spaces(line, 0) < line.size()) return 0;
    }
}
Opened open_xbm(std::span<const std::uint8_t> file) {
    LineReader reader{Stream{file}};
    std::string line;
    int width = 0, height = 0;
    for (;;) {
        if (xbm_get_line(reader, line) != 0) return fail("XBM: premature end of the header (status 15)");
        // sscanf(line, "#define %*s%n %d", &n, &value) == 1; the name's tail before %n says which value it is
        std::size_t at = 0;
        std::string name;
        int value = 0;
        if (!match_literal(line, at, "#define ") || !scan_word(line, at, name)) break;
        const std::size_t n = at;
        if (!scan_int(line, at, value)) break;
        const auto tail = [&](const char* suffix) { const std::size_t k = std::strlen(suffix); return n >= k && line.compare(n - k, k, suffix) == 0; };
        if (tail("_width")) width = value;
        else if (tail("_height")) height = value;
        // "_x_hot" / "_y_hot": the hot spot (getItem), not used by the import
    }
    // "static unsigned %s %*[^[] [] = {" or "static %s %*[^[] [] = {": the element type, "char" (8 bit) or "short" (16 bit)
    std::string type;
    std::size_t at = 0;
    bool typed = match_literal(line, at, "static unsigned ") && scan_word(line, at, type);
    if (!typed) {
        at = 0;
        typed = match_literal(line, at, "static ") && scan_word(line, at, type);
    }
    if (width < 1 || height < 1 || !typed || (type != "char" && type != "short")) return fail("XBM: bad header (status 7)");
    Opened o;
    Raster& r = o.raster;
    r.width = unsigned(width);
    r.height = unsigned(height);
    r.channels = 1;
    r.dtype = kTypeBit;
    r.color_model = 1;  // iflNegative
    r.orientation = kUpperLeft;
    o.ok = true;
    return o;
}

// ---- Raw: iflRaw0.dll (iflRawFile::openFile 10001650 -> decodeArgs 100011C0). No `match` line either (".raw" suffix only); the page size comes from the arguments after a '%' in the
// file name (iflFile::parseFileName 1000B900), and a plain name has none: decodeArgs answers 3 (iflBADPARAMS) because the width is 0
Opened open_raw() { return fail("Raw: no size arguments in the file name (iflRawFile::decodeArgs 100011C0 answers status 3)"); }

// ---- XPM: iflXPM0.dll (iflXPMFile::getLine 10001220, parseColor 10001320, openFile 100015C0, getPage 10001D70). A palette image: uchar indices for up to 256 colors, ushort
// (refused by convert_from_image) for more; the colormap has 3 uchar channels.
int xpm_get_line(LineReader& reader, std::string& line, bool first) {
    if (!reader.fgets(line) || line.size() == 4095) return 15;
    if (!first && line.compare(0, 2, "/*") == 0) {  // one comment is skipped: the line after it is answered as it is
        if (line.find("*/") == std::string::npos) {
            bool closed = false;
            while (reader.fgets(line) && line.size() != 4095)
                if (line.find("*/") != std::string::npos) { closed = true; break; }
            if (!closed) return 15;
        }
        if (!reader.fgets(line) || line.size() == 4095) return 15;
    }
    return 0;
}
// sscanf %Nx (the CRT's: white space, an optional sign and 0x prefix, at most `width` characters in all)
bool scan_hex(const std::string& s, std::size_t& at, unsigned width, int& value) {
    at = skip_spaces(s, at);
    unsigned used = 0;
    bool negative = false;
    if (used < width && at < s.size() && (s[at] == '+' || s[at] == '-')) { negative = s[at] == '-'; ++at; ++used; }
    const auto digit = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
    std::uint32_t v = 0;
    bool any = false;
    if (used + 1 < width && at + 1 < s.size() && s[at] == '0' && (s[at + 1] == 'x' || s[at + 1] == 'X')) { at += 2; used += 2; any = true; }
    while (used < width && at < s.size() && digit(s[at]) >= 0) { v = v * 16 + std::uint32_t(digit(s[at++])); ++used; any = true; }
    if (!any) return false;
    value = int(negative ? 0u - v : v);
    return true;
}
// parseColor: "#" + 3, 6, 9 or 12 hex digits; anything else is a name looked up in /usr/lib/X11/rgb.txt, a file the units do not have (fopen fails: status 13)
int xpm_parse_color(const std::string& text, int& red, int& green, int& blue) {
    if (text.empty() || text[0] != '#') return 13;
    std::size_t at = 1;
    switch (text.size()) {
    case 4:  // "#%1x%1x%1x", then >> -4: the shift count is masked to 28 by SAR, so every 1-digit component becomes 0
        if (scan_hex(text, at, 1, red) && scan_hex(text, at, 1, green)) scan_hex(text, at, 1, blue);
        red >>= 28; green >>= 28; blue >>= 28;
        return 0;
    case 7:  // "#%2x%2x%0X": a width of 0 makes the CRT's %X read nothing (sscanf answers 2; msvcrt.dll, x86 and x64, tested): blue stays 0
        if (scan_hex(text, at, 2, red)) scan_hex(text, at, 2, green);
        return 0;
    case 10:
        if (scan_hex(text, at, 3, red) && scan_hex(text, at, 3, green)) scan_hex(text, at, 3, blue);
        red >>= 4; green >>= 4; blue >>= 4;
        return 0;
    case 13:
        if (scan_hex(text, at, 4, red) && scan_hex(text, at, 4, green)) scan_hex(text, at, 4, blue);
        red >>= 8; green >>= 8; blue >>= 8;
        return 0;
    default: return 7;
    }
}
Opened open_xpm(std::span<const std::uint8_t> file, bool decode) {
    LineReader reader{Stream{file}};
    std::string line;
    if (xpm_get_line(reader, line, true) != 0) return fail("XPM: empty file (status 15)");
    if (line.compare(0, 9, "/* XPM */") != 0) return fail("XPM: no \"/* XPM */\" line (status 6)");
    if (xpm_get_line(reader, line, false) != 0) return fail("XPM: premature end of file (status 15)");
    if (line.compare(0, 11, "static char") != 0) return fail("XPM: no \"static char\" line (status 7)");
    if (xpm_get_line(reader, line, false) != 0) return fail("XPM: premature end of file (status 15)");
    // sscanf(line, "\"%d %d %d %d\",", &width, &height, &ncolors, &cpp) == 4
    int width = 0, height = 0, ncolors = 0, cpp = 0;
    {
        std::size_t at = 0;
        if (!match_literal(line, at, "\"") || !scan_int(line, at, width) || !match_literal(line, at, " ") || !scan_int(line, at, height) || !match_literal(line, at, " ") ||
            !scan_int(line, at, ncolors) || !match_literal(line, at, " ") || !scan_int(line, at, cpp))
            return fail("XPM: bad values line (status 7)");
    }
    if (width < 1 || height < 1 || ncolors < 1 || cpp < 1 || cpp > 4) return fail("XPM: bad values (status 7)");
    if (ncolors - 1 > 0xFFFF) return fail("XPM: more than 65536 colors (status 4)");
    Opened o;
    Raster& r = o.raster;
    r.width = unsigned(width);
    r.height = unsigned(height);
    r.channels = 1;
    r.dtype = ncolors - 1 > 255 ? kTypeUShort : kTypeUChar;
    r.color_model = kRGBPalette;
    r.orientation = kUpperLeft;
    r.colormap_channels = 3;
    r.colormap_size = unsigned(ncolors);
    r.colormap.assign(std::size_t(ncolors) * 3, 0);
    // the key of a pixel: its cpp characters (signed chars) shifted in; cpp 1 and 2 index a table of 256 / 65536 entries, cpp 3 and 4 keep a list searched from the start
    const std::size_t table_size = cpp == 1 ? 256 : cpp == 2 ? 65536 : 0;
    std::vector<int> index_of(table_size, -1);  // -1: not set (the original's table is uninitialised memory there)
    std::vector<int> keys;
    const auto key_at = [&](const std::string& s, std::size_t at) {
        int key = 0;
        for (int i = 0; i < cpp; ++i) key = (key << 8) + int(static_cast<signed char>(at + i < s.size() ? s[at + i] : 0));
        return key;
    };
    static const char* const kKeys[5] = {"s", "m", "g4", "g", "c"};  // the table at 10005020 (compared with strncmp over the word's length: "g" finds "g4")
    for (int color = 0; color < ncolors; ++color) {
        if (xpm_get_line(reader, line, false) != 0) return fail("XPM: premature end of the colors (status 15)");
        std::size_t at = skip_spaces(line, 0);
        if (at >= line.size() || line[at] != '"') return fail("XPM: a color line does not start with '\"' (status 7)");
        ++at;
        const int key = key_at(line, at);
        at += std::size_t(cpp);
        // the words after the key: a context key (s m g4 g c) and its value; the value of the highest context wins (s never does); a word after a key is always a value word,
        // the words of a value are joined with one blank
        int current = 0, best = 1;
        bool after_key = false;
        std::string value;
        for (;;) {
            const std::size_t from = skip_spaces(line, at);
            std::size_t to = from;
            while (to < line.size() && !c_isspace((unsigned char)line[to]) && line[to] != '"') ++to;
            if (to == from) break;
            const std::string word = line.substr(from, to - from);
            int kind = 6;
            if (!after_key) {
                kind = 1;
                for (const char* k : kKeys) {
                    if (std::strncmp(k, word.c_str(), word.size()) == 0) break;
                    ++kind;
                }
            }
            if (kind <= 5) {
                current = kind;
                after_key = true;
                if (kind > best) { best = kind; value.clear(); }
            } else {
                if (current == 0) return fail("XPM: a color value before its key (status 7)");
                if (current == best) {
                    if (after_key) after_key = false;
                    else value += ' ';
                    value += word;
                }
            }
            at = to;
            if (to < line.size() && line[to] == '"') break;
        }
        if (best == 1 || value.empty()) return fail("XPM: a color line without a color (status 7)");
        int red = 0, green = 0, blue = 0;
        xpm_parse_color(value, red, green, blue);  // a failure is reported by iflError only: the color stays black
        r.colormap[std::size_t(color) * 3] = std::uint8_t(red);
        r.colormap[std::size_t(color) * 3 + 1] = std::uint8_t(green);
        r.colormap[std::size_t(color) * 3 + 2] = std::uint8_t(blue);
        if (cpp > 2) keys.push_back(key);
        else {
            if (key < 0 || std::size_t(key) >= table_size) return fail("XPM: a key with a character above 127 (the original writes outside its table)");
            index_of[std::size_t(key)] = color;
        }
    }
    o.ok = true;
    if (!decode || r.dtype != kTypeUChar) return o;  // convert_from_image refuses ushort indices
    // getPage: the pixels run on through the quoted lines (one comment line is skipped); a line that starts with '}' ends the pixels early (iflError, the call still succeeds)
    const std::size_t total = std::size_t(width) * std::size_t(height);
    r.data.assign(total, 0);  // INFERRED: pixels missing at an early end stay 0 (the buffer of import_rgb_palette_image 004E1CD0 is cleared; getTile's own buffer is not known)
    std::size_t done = 0;
    for (;;) {
        if (xpm_get_line(reader, line, false) != 0) return o;  // premature end of file: iflError, success
        std::size_t at = skip_spaces(line, 0);
        if (at >= line.size() || line[at] != '"') {
            if (at < line.size() && line[at] == '}') return o;
            return fail("XPM: a pixel line does not start with '\"' (status 7)");
        }
        ++at;
        if (at < line.size() && line[at] == '"') continue;
        for (;;) {
            const int key = key_at(line, at);
            at += std::size_t(cpp);
            int index = 0;
            if (cpp > 2) {
                const auto found = std::find(keys.begin(), keys.end(), key);
                if (found == keys.end()) return fail("XPM: a pixel whose characters are not a color (status 7)");
                index = int(found - keys.begin());
            } else {
                if (key < 0 || std::size_t(key) >= table_size || index_of[std::size_t(key)] < 0) return fail("XPM: a pixel whose characters are not a color (the original reads uninitialised memory)");
                index = index_of[std::size_t(key)];
            }
            r.data[done] = std::uint8_t(index);
            if (++done >= total) return o;
            if (at < line.size() && line[at] == '"') break;
            if (at >= line.size()) return fail("XPM: a pixel line without its closing '\"' (the original reads past the line)");
        }
    }
}

// ---- FIT: iflFIT0.dll (iflFITFile::readHeader 10001360, openFile 10001720, calcPageParams 10001610, getPage 100017F0) and ifl0.dll's iflFile::getTile 1000C1B0
// (iflFileGetOrSetTile 1000C1F0: page reads, iflMapTile 1000EE80 / iflMapFlipTrans 1000ED90 with the iflOrientationIsLow / IsLeft / IsTrans tables, iflConverter::resetStrides
// 10009C60 for the page layout) as convert_from_image 004E1ED0 asks for the tile (0, 0, 0) of x * y * 1, interleaved, its own data type, lower left origin ------------------
// The big endian header: "IT", the version "01" / "02", then 32 bit x, y, z, c sizes, data type, order, color model, orientation (IT01 stores it 0 based: + 1), page x, y,
// z, c sizes; IT02 then the minimum and maximum (doubles) and the data offset (header 80 bytes), IT01 the data offset (header 56 bytes). Page (px, py, pz, pc) number
// x / px + pages_x * (y / py + pages_y * (z / pz + pages_z * (c / pc))) is iflDataSize(type, px * py * pz * pc) bytes at data offset + number * size; inside a page the
// samples follow the order (1 interleaved: c, x, y, z; 2 sequential: x, c, y, z; 4 separate: x, y, c, z).
constexpr bool kOrientationIsLow[9] = {1, 0, 0, 1, 1, 0, 0, 1, 1};   // ifl0.dll 100199F8
constexpr bool kOrientationIsLeft[9] = {1, 1, 0, 0, 1, 1, 0, 0, 1};  // 10019A08
constexpr bool kOrientationIsTrans[9] = {0, 0, 0, 0, 0, 1, 1, 1, 1}; // 10019A18
Opened open_fit(std::span<const std::uint8_t> file, bool decode) {
    if (file.size() < 4 || file[0] != 'I' || file[1] != 'T') return fail("FIT: bad magic (readHeader status 6)");
    const bool v2 = file[2] == '0' && file[3] == '2';
    if (!v2 && !(file[2] == '0' && file[3] == '1')) return fail("FIT: unknown version (readHeader status 7)");
    const std::size_t header = v2 ? 80 : 56;
    if (file.size() < header) return fail("FIT: short header (the original reads past the 80 byte buffer it filled)");
    const auto i32 = [&](std::size_t at) { return std::int32_t(be32(file.data() + at)); };
    const int xsize = i32(4), ysize = i32(8), zsize = i32(12), csize = i32(16), dtype = i32(20), order = i32(24), cm = i32(28);
    const int orientation = v2 ? i32(32) : i32(32) + 1;
    const int px = i32(36), py = i32(40), pz = i32(44), pc = i32(48);
    const std::int64_t offset = v2 ? i32(72) : i32(52);
    if (xsize <= 0 || ysize <= 0 || zsize <= 0 || csize <= 0) return fail("FIT: bad image size");
    if (px <= 0 || py <= 0 || pz <= 0 || pc <= 0) return fail("FIT: a page size of 0 or less (calcPageParams divides by it): not reconstructed");
    if (orientation < 1 || orientation > 8) return fail("FIT: orientation " + std::to_string(orientation) + " is not an iflOrientation");
    Opened o;
    Raster& r = o.raster;
    // iflMapSize 1000F090: a transposed orientation swaps x and y against the lower left origin
    const bool trans = kOrientationIsTrans[orientation];
    r.width = unsigned(trans ? ysize : xsize);
    r.height = unsigned(trans ? xsize : ysize);
    r.channels = unsigned(csize);
    r.dtype = dtype;
    r.color_model = cm;
    r.orientation = kLowerLeft;  // getTile delivers the lower left origin; the mapping is done here
    o.ok = true;
    if (!decode || (dtype != kTypeUChar && dtype != kTypeChar)) return o;
    if (cm == kRGBPalette) return fail("FIT: a palette image (import_rgb_palette_image asks the file for its colormap; iflFITFile has none): not reconstructed");
    if (order != 1 && order != 2 && order != 4) return fail("FIT: order " + std::to_string(order) + " is not an iflOrder");
    if (pc != csize) return fail("FIT: pages of " + std::to_string(pc) + " of " + std::to_string(csize) + " channels: not reconstructed");
    if (std::int64_t(xsize) * ysize * csize > (std::int64_t(1) << 31)) return fail("FIT: image too large");
    const std::int64_t pages_x = (xsize - 1) / px + 1, pages_y = (ysize - 1) / py + 1;
    const std::int64_t page_bytes = std::int64_t(px) * py * pz * pc;
    if (page_bytes > (std::int64_t(1) << 31)) return fail("FIT: page too large");
    // iflMapFlipTrans(lower left, file orientation): flip x / flip y of the file tile, transposed
    const int lowerleft = kLowerLeft;
    bool flip_x, flip_y;
    if (trans) {
        flip_x = kOrientationIsLow[orientation] != kOrientationIsLow[lowerleft];
        flip_y = kOrientationIsLeft[orientation] != kOrientationIsLeft[lowerleft];
    } else {
        flip_x = kOrientationIsLeft[orientation] != kOrientationIsLeft[lowerleft];
        flip_y = kOrientationIsLow[orientation] != kOrientationIsLow[lowerleft];
    }
    r.data.assign(std::size_t(r.width) * r.height * r.channels, 0);
    // one page buffer for every page (getTile mallocs it once; a read short at the end of the file leaves the earlier bytes: INFERRED zero before the first read)
    std::vector<std::uint8_t> page(std::size_t(page_bytes), 0);
    for (std::int64_t page_y = 0; page_y < pages_y; ++page_y)
        for (std::int64_t page_x = 0; page_x < pages_x; ++page_x) {
            const std::int64_t at = offset + (page_x + pages_x * page_y) * page_bytes;   // z = 0, c = 0
            if (at >= 0 && std::uint64_t(at) < file.size()) {
                const std::size_t count = std::min<std::size_t>(page.size(), file.size() - std::size_t(at));
                std::memcpy(page.data(), file.data() + at, count);
            }
            const int x0 = int(page_x * px), y0 = int(page_y * py);
            const int nx = std::min(px, xsize - x0), ny = std::min(py, ysize - y0);
            for (int y = 0; y < ny; ++y)
                for (int x = 0; x < nx; ++x)
                    for (int c = 0; c < csize; ++c) {
                        std::size_t index = 0;
                        if (order == 1) index = (std::size_t(y) * px + x) * csize + c;
                        else if (order == 2) index = (std::size_t(y) * csize + c) * px + x;
                        else index = (std::size_t(c) * py + y) * px + x;
                        // the file pixel (fx, fy) -> the lower left picture: undo the flips, then the transposition
                        int fx = x0 + x, fy = y0 + y;
                        if (flip_x) fx = xsize - 1 - fx;
                        if (flip_y) fy = ysize - 1 - fy;
                        const int dx = trans ? fy : fx, dy = trans ? fx : fy;
                        r.data[(std::size_t(dy) * r.width + dx) * csize + c] = page[index];
                    }
        }
    return o;
}

// ---- convert_from_image 004E1ED0 / import_rgb_palette_image 004E1CD0 ---------------------------------------------------------------------------------------------------------
void flip(std::vector<std::uint8_t>& data, unsigned width, unsigned height, unsigned channels) {
    const std::size_t row = std::size_t(width) * channels;
    for (unsigned y = 0; y < height / 2; ++y) std::swap_ranges(data.begin() + std::ptrdiff_t(y * row), data.begin() + std::ptrdiff_t((y + 1) * row), data.begin() + std::ptrdiff_t((height - 1 - y) * row));
}
unsigned PictureChannels(unsigned gl) { return gl == 0x1909 ? 1 : gl == 0x190A ? 2 : gl == 0x1908 ? 4 : 3; }
void convert(Opened& opened, Result& result) {
    Raster& r = opened.raster;
    if (r.dtype != kTypeUChar && r.dtype != kTypeChar) {
        result.message = "IFL import : Data format " + std::to_string(r.dtype) + " not supported.";
        return;
    }
    unsigned channels = r.channels;
    unsigned gl = 0;
    std::vector<std::uint8_t> pixels = std::move(r.data);
    switch (r.color_model) {
    case kLuminance: gl = 0x1909; break;
    case kRGB: gl = 0x1907; break;
    case kRGBA: gl = 0x1908; break;
    case kLuminanceAlpha: gl = 0x190A; break;
    case kBGR: gl = 0x80E0; break;
    // GL_ABGR_EXT: PICTURE_DATA::set_size allocates nothing for it (pixel size 0, 005BCB40), so convert_from_image prints its failure (INFERRED from the size table)
    case kABGR: result.message = "image import: failed to set size " + std::to_string(r.width) + "/" + std::to_string(r.height) + "."; return;
    case kRGBPalette: {
        channels = r.colormap_channels;
        gl = channels == 1 ? 0x1909 : channels == 2 ? 0x190A : channels == 3 ? 0x1907 : 0x1908;
        std::vector<std::uint8_t> expanded(std::size_t(r.width) * r.height * channels);
        const unsigned last = r.colormap_size ? r.colormap_size - 1 : 0;
        for (std::size_t i = 0; i < std::size_t(r.width) * r.height; ++i) {
            const unsigned index = std::min<unsigned>(pixels[i], last);  // iflLut::getVal clamps the index
            for (unsigned c = 0; c < channels; ++c) expanded[i * channels + c] = r.colormap[std::size_t(index) * channels + c];
        }
        pixels = std::move(expanded);
        break;
    }
    default:
        result.message = "color model " + std::to_string(r.color_model) + " not supported.";
        return;
    }
    if (r.color_model != kRGBPalette && channels != PictureChannels(gl)) {
        result.message = "the file has " + std::to_string(channels) + " channels for a " + std::to_string(PictureChannels(gl)) + " channel picture (getTile writes past the picture): not reconstructed";
        return;
    }
    if (r.orientation == kUpperLeft) flip(pixels, r.width, r.height, channels);
    result.width = r.width;
    result.height = r.height;
    result.gl_format = gl;
    result.pixels = std::move(pixels);
    result.converted = true;
}

}  // namespace

const char* format_name(Format format) {
    switch (format) {
    case Format::SGI: return "SGI";
    case Format::TIFF: return "TIFF";
    case Format::JFIF: return "JFIF";
    case Format::FIT: return "FIT";
    case Format::GIF: return "GIF";
    case Format::PPM: return "PPM";
    case Format::PNG: return "PNG";
    case Format::XPM: return "XPM";
    case Format::BMP: return "BMP";
    case Format::XBM: return "XBM";
    case Format::Raw: return "Raw";
    default: return "";
    }
}

Format format_by_magic(std::span<const std::uint8_t> f) {
    const auto at = [&](std::size_t i) -> int { return i < f.size() ? f[i] : -1; };
    const auto starts = [&](const char* s) { const std::size_t n = std::strlen(s); if (f.size() < n) return false; return std::memcmp(f.data(), s, n) == 0; };
    // the entries of ifl_database0 in file order; formats without a DLL (PCD, Alias, SOFTIMAGE, NITF, MV ...) match too but cannot be opened: they end the search like a miss
    if ((at(0) == 0x01 && at(1) == 0xDA) || (at(0) == 0xDA && at(1) == 0x01)) return Format::SGI;
    if ((at(0) == 'I' && at(1) == 'I' && at(2) == '*' && at(3) == 0) || (at(0) == 'M' && at(1) == 'M' && at(2) == 0 && at(3) == '*')) return Format::TIFF;
    if (at(0) == 0xFF && at(1) == 0xD8) return Format::JFIF;
    if (starts("IT01") || starts("IT02")) return Format::FIT;
    if (f.size() > 2055 && std::memcmp(f.data() + 2048, "PCD_IPI", 7) == 0) return Format::None;
    if (starts("PCD_OPA")) return Format::None;
    if (starts("GIF87a") || starts("GIF89a")) return Format::GIF;
    if (at(0) == 'P' && at(1) >= '1' && at(1) <= '6') return Format::PPM;
    if (f.size() >= 8 && at(0) == 0x89 && at(1) == 'P' && at(2) == 'N' && at(3) == 'G' && at(4) == 0x0D && at(5) == 0x0A && at(6) == 0x1A && at(7) == 0x0A) return Format::PNG;
    // Alias: short(0) > 0 && short(2) > 0 && (short(8) == 8 || short(8) == 24)  (big endian, signed)
    if (f.size() >= 10) {
        const int s0 = std::int16_t((f[0] << 8) | f[1]), s2 = std::int16_t((f[2] << 8) | f[3]), s8 = std::int16_t((f[8] << 8) | f[9]);
        if (s0 > 0 && s2 > 0 && (s8 == 8 || s8 == 24)) return Format::None;
    }
    if (f.size() >= 92 && be32(f.data()) == 0x5380f634 && be32(f.data() + 88) == 0x50494354) return Format::None;
    if (starts("/* XPM */")) return Format::XPM;
    if (starts("NITF")) return Format::None;
    if (starts("BM")) return Format::BMP;
    if (starts("MOVI")) return Format::None;
    return Format::None;
}

// iflDatabase::findByFileName 1000AD60 as iflFile::open 1000BC40 calls it when no magic matched: the formats without a `match` line, by a case-sensitive suffix of the whole name
// (longer than the suffix). YUV (.yuv) and DOQ (.doq) have no DLL: iflDatabase::getFormat fails like a miss.
Format format_by_suffix(std::string_view name) {
    const auto ends = [&](std::string_view tail) { return name.size() > tail.size() && name.substr(name.size() - tail.size()) == tail; };
    if (ends(".raw")) return Format::Raw;
    if (ends(".xbm")) return Format::XBM;
    return Format::None;
}

Result read(std::span<const std::uint8_t> file, bool decode, std::string_view name) {
    Result result;
    // iflFileDesc::iflFileDesc 1000CAC0 -> iflFile::parseFileName 1000B900: a '#' starts a format name and a '%' plug-in arguments, so the IFL opens the part of the name before
    // them (another file, or none) - the bytes given here are not what it reads
    if (name.find('#') != std::string_view::npos || name.find('%') != std::string_view::npos) {
        result.message = "the IFL reads '#' and '%' in a file name as a format name / plug-in arguments (iflFile::parseFileName 1000B900): not reconstructed";
        return result;
    }
    result.format = format_by_magic(file);
    result.by_magic = result.format != Format::None;
    if (result.format == Format::None) result.format = format_by_suffix(name);
    Opened opened;
    switch (result.format) {
    case Format::BMP: opened = open_bmp(file, decode); break;
    case Format::PPM: opened = open_ppm(file, decode); break;
    case Format::SGI: opened = open_sgi(file, decode); break;
    case Format::GIF: opened = open_gif(file, decode); break;
    case Format::PNG: opened = open_png(file, decode); break;
    case Format::JFIF: opened = open_jfif(file, decode); break;
    case Format::XPM: opened = open_xpm(file, decode); break;
    case Format::FIT: opened = open_fit(file, decode); break;
    case Format::XBM: opened = open_xbm(file); break;
    case Format::Raw: opened = open_raw(); break;
    case Format::TIFF: result.message = "TIFF is read by libtiff"; return result;
    case Format::None: result.message = "no IFL format matches the file"; return result;
    default: result.message = std::string(format_name(result.format)) + " files are not reconstructed"; return result;
    }
    if (!opened.ok) {
        result.message = opened.message;
        return result;
    }
    result.opened = true;
    result.width = opened.raster.width;  // the header's size (iflFile::getDimensions) also when convert_from_image refuses the data
    result.height = opened.raster.height;
    if (decode) convert(opened, result);
    return result;
}

}  // namespace videlicet::runtime::ifl
