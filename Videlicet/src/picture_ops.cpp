#include "videlicet/picture_ops.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/render.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/texture.hpp"
#include "render_context.hpp"

#include <GL/glu.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <stdexcept>

namespace videlicet::render {
namespace {
using runtime::PictureData;

std::vector<std::uint8_t> bytes_of(const PictureData& data) {
    if (!data.has_data()) return {};
    const auto view = data.pixels();
    return {view.begin(), view.end()};
}

// PICTURE_DATA::set_data 005BCF60 followed by the new extent: the storage is replaced by `bytes`.
void replace(PictureData& data, unsigned width, unsigned height, unsigned format, const std::vector<std::uint8_t>& bytes) {
    data.set_size(width, height);
    data.set_format(format);
    data.write(bytes);
}

// PICTURE::get_pow_of_two 005B4DA0
int pow_of_two(int value) {
    int v1 = 2;
    while (value >= (1 << v1)) {
        if (++v1 >= 32) return 1;
    }
    const int v3 = v1 - 1;
    const int result = 1 << v3;
    if (value - (1 << v3) >= (1 << (v3 - 1))) return 1 << (v3 + 1);
    return result;
}
}  // namespace

bool picture_is_pow_of_two(int value) { return value == pow_of_two(value); }

std::string picture_scale(PictureData& data, int x, int y) {
    if (!data.has_data()) return "PICTURE_DATA: scale - cannot resize image without image data";
    const int width = int(data.width()), height = int(data.height());
    if (x == width && y == height) return {};
    if (x <= 0 || y <= 0 || x > 0x2000 || y > 0x2000)
        return "PICTURE_DATA: scale - invalid image size: width=" + std::to_string(x) + " height=" + std::to_string(y);
    const unsigned format = data.format();
    auto pixels = bytes_of(data);
    float ratio = 0;
    if (picture_is_pow_of_two(x) && picture_is_pow_of_two(y) && picture_is_pow_of_two(width) && picture_is_pow_of_two(height) &&
        (ratio = float(width / x)) >= 2.0f && ratio == float(height / y)) {
        // PICTURE::scale_by_half until the ratio is reached
        unsigned w = unsigned(width), h = unsigned(height);
        try {
            int done = 1;
            if (ratio > 1.0f) {
                do {
                    pixels = texture_half(w, h, format, pixels);
                    w /= 2;
                    h /= 2;
                    done *= 2;
                } while (double(ratio) > double(float(done)));
            }
        } catch (const std::exception& e) {
            return std::string("PICTURE::scale_by_half: ") + e.what();
        }
        replace(data, w, h, format, pixels);
        return {};
    }
    const float scale_x = float(width / x), scale_y = float(height / y);  // integer divisions
    std::vector<std::uint8_t> out;
    try {
        if (scale_x > 2.0f || scale_x < 0.5f || scale_y > 2.0f || scale_y < 0.5f) {
            const unsigned channels = PictureData::pixel_size(format);
            out.resize(std::size_t(x) * std::size_t(y) * channels);
            detail::Context context(8, 8);  // System::PrepareForGluCalls
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            gluScaleImage(format, width, height, GL_UNSIGNED_BYTE, pixels.data(), x, y, GL_UNSIGNED_BYTE, out.data());
        } else {
            out = texture_scale_native(unsigned(width), unsigned(height), format, pixels, unsigned(x), unsigned(y));
        }
    } catch (const std::exception& e) {
        return std::string("PICTURE::scale_image: ") + e.what();
    }
    replace(data, unsigned(x), unsigned(y), format, out);
    return {};
}

void picture_flip(PictureData& data, char how) {
    if (!data.has_data()) return;
    const std::size_t ps = PictureData::pixel_size(data.format());
    const std::size_t w = data.width(), h = data.height();
    if (!ps || !w || !h) return;
    auto bytes = bytes_of(data);
    if (how == 'X' || how == 'x') {  // 88 / 120: pixel (x, y) <-> (x, height - 1 - y) for y < height / 2
        for (std::size_t x = 0; x < w; ++x)
            for (std::size_t y = 0; y < h / 2; ++y)
                std::swap_ranges(bytes.begin() + std::ptrdiff_t(ps * (x + y * w)), bytes.begin() + std::ptrdiff_t(ps * (x + y * w) + ps),
                                 bytes.begin() + std::ptrdiff_t(ps * (x + (h - y - 1) * w)));
    } else {  // pixel (x, y) <-> (width - 1 - x, y) for x < width / 2
        for (std::size_t x = 0; x < w / 2; ++x)
            for (std::size_t y = 0; y < h; ++y)
                std::swap_ranges(bytes.begin() + std::ptrdiff_t(ps * (x + y * w)), bytes.begin() + std::ptrdiff_t(ps * (x + y * w) + ps),
                                 bytes.begin() + std::ptrdiff_t(ps * (w - x - 1 + y * w)));
    }
    data.write(bytes);
}

std::string picture_crop(PictureData& data, int left, int right, int up, int down) {
    const int width = int(data.width()), height = int(data.height());
    const int new_width = width - left - right, new_height = height - up - down;
    if (new_width <= 0 || new_height <= 0 || new_width > 0x2000 || new_height > 0x2000)
        return "PICTURE: crop - resulting picture size is invalid: width=" + std::to_string(new_width) + " height=" + std::to_string(new_height);
    if (!data.has_data()) return {};  // the engine would read through a null data pointer; nothing to crop
    const std::size_t ps = PictureData::pixel_size(data.format());
    const auto source = bytes_of(data);
    std::vector<std::uint8_t> out(std::size_t(new_width) * std::size_t(new_height) * ps, 0);  // Set_color(0)
    const int x_begin = std::max(left, 0);
    const int x_end = right > 0 ? width - right : width;
    const int y_begin = std::max(down, 0);
    const int y_end = up > 0 ? height - up : height;
    for (int x = x_begin; x < x_end; ++x)
        for (int y = y_begin; y < y_end; ++y) {
            const int dx = x - left, dy = y - down;
            if (dx < 0 || dx >= new_width || dy < 0 || dy >= new_height) continue;
            std::memcpy(&out[ps * (std::size_t(dx) + std::size_t(dy) * std::size_t(new_width))], &source[ps * (std::size_t(x) + std::size_t(y) * std::size_t(width))], ps);
        }
    replace(data, unsigned(new_width), unsigned(new_height), data.format(), out);
    return {};
}

void picture_invert(PictureData& data, int f) {
    if (!data.has_data()) return;
    auto bytes = bytes_of(data);
    const std::size_t size = bytes.size();
    const unsigned format = data.format();
    const auto all = [&] {
        for (auto& b : bytes) b = std::uint8_t(0xFF - b);
    };
    switch (f) {
        case 0x1908: all(); break;
        case 0x1906:
            if (format == 0x1906) all();
            break;
        case 0x1907:
            if (format == 0x1907 || format == 0x1909) all();
            break;
        default: break;
    }
    if (format == 0x1908) {
        if (f == 0x1906) {
            for (std::size_t i = 3; i < size; i += 4) bytes[i] = std::uint8_t(0xFF - bytes[i]);
        } else if (f == 0x1907) {
            for (std::size_t i = 0; i < size; i += 4) {
                bytes[i] = std::uint8_t(0xFF - bytes[i]);
                bytes[i + 1] = std::uint8_t(0xFF - bytes[i + 1]);
                bytes[i + 2] = std::uint8_t(0xFF - bytes[i + 2]);
            }
        }
    } else if (format == 0x190A) {
        if (f == 0x1906) {
            for (std::size_t i = 1; i < size; i += 2) bytes[i] = std::uint8_t(0xFF - bytes[i]);
        } else if (f == 0x1907) {
            for (std::size_t i = 0; i < size; i += 2) bytes[i] = std::uint8_t(0xFF - bytes[i]);
        }
    }
    data.write(bytes);
}

void picture_convert_to_format(PictureData& data, unsigned f) {
    if (!data.has_data()) {
        data.set_format(f);
        return;
    }
    const unsigned from = data.format();
    if (f == from) return;
    const std::size_t w = data.width(), h = data.height();
    const std::size_t count = w * h;
    const auto source = bytes_of(data);
    const auto is_one = [](unsigned format) { return format == 0x1906 || format == 0x1909; };  // ALPHA / LUMINANCE
    std::vector<std::uint8_t> out;
    switch (from) {
        case 0x1906:
        case 0x1909:
            if (is_one(f)) {
                data.set_format(f);  // same bytes, another meaning
                return;
            }
            if (f == 0x1907) {
                out.resize(count * 3);
                for (std::size_t i = 0; i < count; ++i) out[i * 3] = out[i * 3 + 1] = out[i * 3 + 2] = source[i];
            } else if (f == 0x1908) {
                out.resize(count * 4);
                for (std::size_t i = 0; i < count; ++i) out[i * 4] = out[i * 4 + 1] = out[i * 4 + 2] = out[i * 4 + 3] = source[i];
            } else if (f == 0x190A) {
                out.resize(count * 2);
                for (std::size_t i = 0; i < count; ++i) out[i * 2] = out[i * 2 + 1] = source[i];
            } else return;
            break;
        case 0x1907:
            if (is_one(f)) {
                out.resize(count);
                for (std::size_t i = 0; i < count; ++i) out[i] = source[i * 3];  // the red byte
            } else if (f == 0x1908) {
                out.resize(count * 4);
                for (std::size_t i = 0; i < count; ++i) {
                    out[i * 4] = source[i * 3];
                    out[i * 4 + 1] = source[i * 3 + 1];
                    out[i * 4 + 2] = source[i * 3 + 2];
                    out[i * 4 + 3] = 0xFF;
                }
            } else if (f == 0x190A) {
                out.resize(count * 2);
                for (std::size_t i = 0; i < count; ++i) {
                    out[i * 2] = source[i * 3];
                    out[i * 2 + 1] = 0xFF;
                }
            } else return;
            break;
        case 0x1908:
            if (is_one(f)) {
                out.resize(count);
                for (std::size_t i = 0; i < count; ++i) out[i] = source[i * 4 + 3];  // the alpha byte
            } else if (f == 0x1907) {
                out.resize(count * 3);
                for (std::size_t i = 0; i < count; ++i) {
                    out[i * 3] = source[i * 4];
                    out[i * 3 + 1] = source[i * 4 + 1];
                    out[i * 3 + 2] = source[i * 4 + 2];
                }
            } else if (f == 0x190A) {
                out.resize(count * 2);
                for (std::size_t i = 0; i < count; ++i) {
                    out[i * 2] = source[i * 4];
                    out[i * 2 + 1] = source[i * 4 + 3];
                }
            } else return;
            break;
        case 0x190A:
            if (f == 0x1906) {
                out.resize(count);
                for (std::size_t i = 0; i < count; ++i) out[i] = source[i * 2 + 1];
            } else if (f == 0x1907) {
                out.resize(count * 3);
                for (std::size_t i = 0; i < count; ++i) out[i * 3] = out[i * 3 + 1] = out[i * 3 + 2] = source[i * 2];
            } else if (f == 0x1908) {
                out.resize(count * 4);
                for (std::size_t i = 0; i < count; ++i) {
                    out[i * 4] = out[i * 4 + 1] = out[i * 4 + 2] = source[i * 2];
                    out[i * 4 + 3] = source[i * 2 + 1];
                }
            } else if (f == 0x1909) {
                out.resize(count);
                for (std::size_t i = 0; i < count; ++i) out[i] = source[i * 2];
            } else return;
            break;
        default: return;
    }
    replace(data, unsigned(w), unsigned(h), f, out);
}

std::shared_ptr<runtime::StillPicture> picture_from_peak(const peak::File& file) {
    const auto tree = peak::parse_tags(file.payload);
    const auto u32 = [](const std::vector<std::uint8_t>& b, std::size_t offset) {
        if (offset > b.size() || b.size() - offset < 4) throw std::runtime_error("truncated image field");
        std::uint32_t value = 0;
        for (unsigned i = 0; i < 4; ++i) value |= std::uint32_t(b[offset + i]) << (8 * i);
        return value;
    };
    const auto image = decode_image(file);
    auto picture = std::make_shared<runtime::StillPicture>(false);
    picture->original().set_format(image.source_format);
    picture->original().set_size(image.width, image.height);
    picture->original().write(image.source_format == 0x1908 ? image.rgba : image.native_pixels);
    for (const auto& n : tree.nodes)
        if (n.group == 7 && n.subtype == 0x11) picture->original().set_original_size(u32(n.raw, 0), u32(n.raw, 4));
    if (image.picture_load_policy) picture->apply_load_policy(*image.picture_load_policy);
    picture->georeference() = image.georeference;
    return picture;
}

// PICTURE_DATA::Blur 005BEEB0 (docs/ARTIST_GL.md section 5): a new picture of the same extent; every pixel gets `k * (S + T) + original` where k = log(exp(scale / 400)) as floats and S / T
// are the horizontal and the vertical sums of the engine's interpolated taps: the centre counted twice with weight -2 (once in each sum) plus the picture sampled at x +- s and y +- s
// (s = exp(scale / 400)) with a linear interpolation between the two nearest pixels. The engine's arithmetic is kept: float storage of every partial sum, double products, the
// fractional part of the vertical plus tap taken from x (not y: a defect of the original), truncation to int and a store of the low byte; multi byte pixels are processed per byte
// of get_pixel's big endian word and packed with integer adds (a result outside 0..255 carries into the next byte). x87 extended precision is not reproduced (double).
void picture_blur(PictureData& data, float scale) {
    if (!data.has_data()) return;
    const unsigned format = data.format();
    const unsigned ps = PictureData::pixel_size(format);
    if (format != 0x1906 && format != 0x1909 && format != 0x1907 && format != 0x1908 && format != 0x190A) return;  // the other formats fall to the switch's default: nothing is written
    const int w = int(data.width()), h = int(data.height());
    if (w <= 0 || h <= 0) return;
    const auto source = bytes_of(data);
    auto out = source;
    const float scalea = float(std::exp(double(scale) / 400.0));
    const float k = float(std::log(double(scalea)));
    // get_pixel's word: the bytes of the pixel, the first the most significant; component j (0 = bits 24..31) of a pixel
    const auto pixel_word = [&](int px, int py) {
        const std::uint8_t* p = &source[ps * (std::size_t(px) + std::size_t(py) * std::size_t(w))];
        std::uint32_t v = 0;
        for (unsigned i = 0; i < ps; ++i) v = (v << 8) | p[i];
        return v;
    };
    const auto component = [&](std::uint32_t word, int j) -> int { return int((word >> (8 * (3 - j))) & 0xFFu); };
    for (int y = 0; y < h; ++y) {
        const float yf = float(y);
        const float yplus = float(double(yf) + double(scalea));
        const float yminus = float(double(yf) - double(scalea));
        const int row_plus = int(float(std::floor(double(yplus))));
        const int row_minus = int(float(std::ceil(double(yminus))));
        for (int x = 0; x < w; ++x) {
            const float xf = float(x);
            const float xplus = float(double(xf) + double(scalea));
            const float xminus = float(double(xf) - double(scalea));
            const int col_plus = int(float(std::floor(double(xplus))));
            const float col_plus_f = float(col_plus);
            const int col_minus = int(float(std::ceil(double(xminus))));
            const float col_minus_f = float(col_minus);
            const std::uint32_t centre = pixel_word(x, y);
            // the words the taps read
            const std::uint32_t h_hi = col_plus < w - 1 ? pixel_word(col_plus + 1, y) : 0, h_lo = col_plus < w - 1 ? pixel_word(col_plus, y) : pixel_word(w - 1, y);
            const std::uint32_t m_a = col_minus > 0 ? pixel_word(col_minus, y) : pixel_word(0, y), m_b = col_minus > 0 ? pixel_word(col_minus - 1, y) : 0;
            const std::uint32_t v_hi = row_plus < h - 1 ? pixel_word(x, row_plus + 1) : 0, v_lo = row_plus < h - 1 ? pixel_word(x, row_plus) : pixel_word(x, h - 1);
            const std::uint32_t n_a = row_minus > 0 ? pixel_word(x, row_minus) : pixel_word(x, 0), n_b = row_minus > 0 ? pixel_word(x, row_minus - 1) : 0;
            const double x_fraction_plus = double(xplus) - double(col_plus_f);   // also the vertical plus tap's fraction
            const double x_fraction_minus = double(xminus) - double(col_minus_f);
            const double y_fraction_minus = double(yminus) - double(float(row_minus));
            int result[4] = {0, 0, 0, 0};
            for (int j = ps == 1 ? 3 : 0; j < 4; ++j) {
                const int c = component(centre, j);
                float sum_h = float(-2 * c);
                if (col_plus < w - 1) {
                    const int lo = component(h_lo, j), hi = component(h_hi, j);
                    sum_h = float(double(float(hi - lo)) * x_fraction_plus + double(float(lo)) + double(sum_h));
                } else {
                    sum_h = float(double(float(component(h_lo, j))) + double(sum_h));
                }
                if (col_minus > 0) {
                    const int a = component(m_a, j), b = component(m_b, j);
                    sum_h = float(double(float(a - b)) * x_fraction_minus + double(float(a)) + double(sum_h));
                } else {
                    sum_h = float(double(component(m_a, j)) + double(sum_h));
                }
                float sum_v = float(-2 * c);
                if (row_plus < h - 1) {
                    const int lo = component(v_lo, j), hi = component(v_hi, j);
                    sum_v = float(double(float(hi - lo)) * x_fraction_plus + double(float(lo)) + double(sum_v));
                } else {
                    sum_v = float(double(float(component(v_lo, j))) + double(sum_v));
                }
                if (row_minus > 0) {
                    const int a = component(n_a, j), b = component(n_b, j);
                    sum_v = float(double(float(a - b)) * y_fraction_minus + double(float(a)) + double(sum_v));
                } else {
                    sum_v = float(double(component(n_a, j)) + double(sum_v));
                }
                result[j] = int((double(sum_v) + double(sum_h)) * double(k) + double(c));   // truncation toward zero
            }
            std::uint8_t* destination = &out[ps * (std::size_t(x) + std::size_t(y) * std::size_t(w))];
            if (ps == 1) {
                destination[0] = std::uint8_t(result[3]);
            } else {
                std::uint32_t packed = std::uint32_t(result[0]);
                packed = (packed << 8) + std::uint32_t(result[1]);
                packed = (packed << 8) + std::uint32_t(result[2]);
                packed = (packed << 8) + std::uint32_t(result[3]);
                const std::uint8_t bytes4[4] = {std::uint8_t(packed >> 24), std::uint8_t(packed >> 16), std::uint8_t(packed >> 8), std::uint8_t(packed)};
                for (unsigned i = 0; i < ps; ++i) destination[i] = bytes4[4 - ps + i];
            }
        }
    }
    data.write(out);
}

}  // namespace videlicet::render
