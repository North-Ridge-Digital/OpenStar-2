#include "color_selector.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace videlicet::artist::color_selector {
namespace {

// The dll converts float -> __int64 (truncation) and stores the low byte.
std::uint8_t to_byte(double value) {return static_cast<std::uint8_t>(static_cast<std::int64_t>(value));}

void put(std::vector<std::uint8_t>& out, std::size_t pixel, const std::array<float, 3>& rgb) {
    for (std::size_t c = 0; c < 3; ++c) out[pixel * 3 + c] = to_byte(rgb[c]);
}

// The marker of colorbar / hsvbar: int(current * width) is blackened when it lies in 0..width (width itself is the slot after the row in the dll's buffer: not shown).
void mark(std::vector<std::uint8_t>& row, int width, double current) {
    const auto at = static_cast<std::int64_t>(current * static_cast<double>(width));
    if (at < 0 || at >= width) return;
    for (std::size_t c = 0; c < 3; ++c) row[std::size_t(at) * 3 + c] = 0;
}

Picture repeat_rows(const std::vector<std::uint8_t>& row, int width, int height) {  // Tk_PhotoPutBlock of the one row, once per photo row
    Picture p;
    p.width = width;
    p.height = height;
    for (int y = 0; y < height; ++y) p.rgb.insert(p.rgb.end(), row.begin(), row.end());
    return p;
}

float max_of(const std::array<double, 3>& v) {  // the dll keeps the running maximum in a float
    float m = float(v[0]);
    if (m < v[1]) m = float(v[1]);
    if (m < v[2]) m = float(v[2]);
    return m;
}

}  // namespace

void hsv_to_rgb(float hue, float saturation, float value, std::array<float, 3>& rgb) {
    if (saturation == 0.0f) {
        rgb = {value, value, value};
        return;
    }
    const float h = hue == 360.0f ? 0.0f : hue * 0.016666668f;  // degrees to sextants, 360 wraps to 0
    const int sextant = static_cast<int>(std::floor(h));
    const double f = double(h) - sextant;
    const float p = float((1.0 - saturation) * value);
    const float q = float((1.0 - f * saturation) * value);           // falling edge
    const float t = float((1.0 - (1.0 - f) * saturation) * value);   // rising edge
    switch (sextant) {
    case 0: rgb = {value, t, p}; break;
    case 1: rgb = {q, value, p}; break;
    case 2: rgb = {p, value, t}; break;
    case 3: rgb = {p, q, value}; break;
    case 4: rgb = {t, p, value}; break;
    case 5: rgb = {value, p, q}; break;
    default: break;  // unchanged, as in the dll
    }
}

Picture colorbar(int width, int height, const std::array<double, 3>& left, const std::array<double, 3>& right, double current) {
    if (width <= 0) return repeat_rows({}, 0, height);
    std::array<float, 3> start{}, step{};
    for (std::size_t c = 0; c < 3; ++c) {
        start[c] = float(left[c]);
        step[c] = float((right[c] - double(start[c])) / double(width));
    }
    std::vector<std::uint8_t> row(std::size_t(width) * 3);
    for (int x = 0; x < width; ++x)
        for (std::size_t c = 0; c < 3; ++c) row[std::size_t(x) * 3 + c] = to_byte(double(step[c]) * x + start[c]);
    mark(row, width, current);
    return repeat_rows(row, width, height);
}

Picture hsvbar(int width, int height, const std::array<double, 3>& rgb, double current) {
    if (width <= 0) return repeat_rows({}, 0, height);
    const float value = max_of(rgb);
    const float step = float(360.0 / double(width));
    std::vector<std::uint8_t> row(std::size_t(width) * 3);
    std::array<float, 3> colour{};
    for (int x = 0; x < width; ++x) {
        hsv_to_rgb(float(double(x) * step), 1.0f, value, colour);
        put(row, std::size_t(x), colour);
    }
    mark(row, width, current);
    return repeat_rows(row, width, height);
}

Picture colorcircle(int width, int height, const std::array<double, 3>& rgb, const std::array<double, 3>& background) {
    Picture p;
    p.width = width;
    p.height = height;
    if (width <= 0 || height <= 0) return p;
    p.rgb.resize(std::size_t(width) * std::size_t(height) * 3);
    const float value = max_of(rgb);
    const std::array<float, 3> bg{float(background[0]), float(background[1]), float(background[2])};
    const float radius = float(width / 2 - 1);
    std::size_t pixel = 0;
    std::array<float, 3> colour{};
    // outer loop over the columns (dx), inner over the rows (dy), written one after the other into the buffer that is put as width x height rows
    for (int i = 0; i < width; ++i) {
        const int dx = i - width / 2;
        const float dx2 = float(dx * dx);
        for (int j = 0; j < height; ++j, ++pixel) {
            const int dy = j - height / 2;
            const double distance = std::sqrt(double(dy * dy) + dx2);
            if (distance <= radius) {
                float hue;
                if (dy == 0) hue = dx < 0 ? 360.0f : 180.0f;
                else {
                    hue = float(std::atan(double(dx) / double(dy)) * 57.29577951308232 + 90.0);
                    if (dy < 0) hue = hue + 180.0f;
                }
                hsv_to_rgb(hue, float(distance / radius), value, colour);
                put(p.rgb, pixel, colour);
            } else {
                put(p.rgb, pixel, bg);
            }
        }
    }
    return p;
}

std::optional<Request> parse(const std::vector<std::string>& words, std::string& error) {
    // words: ImageName Type args...; the dll counts argc with the command name (argc = words + 1)
    const std::size_t argc = words.size() + 1;
    if (argc < 3) {error = usage_text;return std::nullopt;}
    const auto f = [&](std::size_t i) {return std::atof(words[i].c_str());};
    Request r;
    const std::string& type = words[1];
    if (type == "colorbar") {
        if (argc < 10) {error = usage_colorbar;return std::nullopt;}
        r.kind = Request::Kind::colorbar;
        r.a = {f(2), f(3), f(4)};
        r.b = {f(5), f(6), f(7)};
        r.current = f(8);
    } else if (type == "hsvbar") {
        if (argc < 7) {error = usage_hsvbar;return std::nullopt;}
        r.kind = Request::Kind::hsvbar;
        r.a = {f(2), f(3), f(4)};
        r.current = f(5);
    } else if (type == "colorcircle") {
        if (argc < 9) {error = usage_colorcircle;return std::nullopt;}
        r.kind = Request::Kind::colorcircle;
        r.a = {f(2), f(3), f(4)};
        r.b = {f(5), f(6), f(7)};
    } else if (type == "colorpicker") {
        if (argc < 6) {error = usage_colorpicker;return std::nullopt;}
        r.kind = Request::Kind::colorpicker;
        r.x = std::atoi(words[2].c_str());
        r.y = std::atoi(words[3].c_str());
        r.scale = std::atoi(words[4].c_str());
    }
    return r;
}

Picture colorpicker(int width, int height, int scale, const std::function<std::uint32_t(int, int)>& screen, std::string& answer) {
    Picture p;
    p.width = width;
    p.height = height;
    p.rgb.resize(std::size_t(std::max(width, 0)) * std::size_t(std::max(height, 0)) * 3);
    std::size_t pixel = 0;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x, ++pixel) {
            const std::uint32_t c = screen(x / scale, y / scale);
            p.rgb[pixel * 3] = std::uint8_t(c);
            p.rgb[pixel * 3 + 1] = std::uint8_t(c >> 8);
            p.rgb[pixel * 3 + 2] = std::uint8_t(c >> 16);
        }
    const std::uint32_t centre = screen(width / scale / 2, height / scale / 2);
    char text[128];
    std::snprintf(text, sizeof text, "%f %f %f", double(std::uint8_t(centre)) * 0.00392156862745098, double(std::uint8_t(centre >> 8)) * 0.00392156862745098,
                  double(std::uint8_t(centre >> 16)) * 0.00392156862745098);
    answer = text;
    return p;
}

}  // namespace videlicet::artist::color_selector
