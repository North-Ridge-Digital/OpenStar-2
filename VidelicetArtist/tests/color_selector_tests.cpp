// update_color_selector (src/artist/color_selector.cpp, tix4180.dll sub_1002B720 / sub_1002C060): the pixels the colour editors' photo images get. Expected values are worked
// out by hand from the dll's arithmetic (truncation to a byte, the 0.016666668 sextant constant, the transposed colour circle), see docs/ARTIST_TCL_HOST.md section 4.
#include "color_selector.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet::artist::color_selector;

namespace {
void require(bool ok, const std::string& what) {
    if (!ok) throw std::runtime_error(what);
}
std::array<int, 3> at(const Picture& p, int row, int col) {
    const std::size_t i = (std::size_t(row) * std::size_t(p.width) + std::size_t(col)) * 3;
    return {p.rgb[i], p.rgb[i + 1], p.rgb[i + 2]};
}
void pixel(const Picture& p, int row, int col, std::array<int, 3> want, const std::string& what) {
    const auto got = at(p, row, col);
    require(got == want, what + ": got " + std::to_string(got[0]) + " " + std::to_string(got[1]) + " " + std::to_string(got[2]));
}

void parsing() {
    std::string error;
    require(!parse({"img"}, error) && error == usage_text, "one word: the general usage");
    require(!parse({"img", "colorbar", "0", "0", "0", "255", "255", "255"}, error) && error == usage_colorbar, "colorbar needs 7 numbers");
    auto r = parse({"img", "colorbar", "1", "2", "3", "4", "5", "6", "0.5"}, error);
    require(r && r->kind == Request::Kind::colorbar && r->a[2] == 3 && r->b[0] == 4 && r->current == 0.5, "colorbar arguments");
    require(!parse({"img", "hsvbar", "1", "2", "3"}, error) && error == usage_hsvbar, "hsvbar needs 4 numbers");
    require(std::string(usage_hsvbar).find("hvsbar") != std::string::npos, "the hsvbar usage text keeps the dll's spelling");
    require(!parse({"img", "colorcircle", "1", "2", "3", "4", "5"}, error) && error == usage_colorcircle, "colorcircle needs 6 numbers");
    require(!parse({"img", "colorpicker", "1", "2"}, error) && error == usage_colorpicker, "colorpicker needs x y scale");
    r = parse({"img", "colorpicker", "100", "200", "4"}, error);
    require(r && r->kind == Request::Kind::colorpicker && r->x == 100 && r->y == 200 && r->scale == 4, "colorpicker arguments");
    r = parse({"img", "rainbow"}, error);
    require(r && r->kind == Request::Kind::other, "an unknown type is accepted (and ignored)");
}

void hsv() {
    std::array<float, 3> rgb{1, 2, 3};
    hsv_to_rgb(123.0f, 0.0f, 50.0f, rgb);
    require(rgb[0] == 50 && rgb[1] == 50 && rgb[2] == 50, "saturation 0: grey of the value");
    rgb = {1, 2, 3};
    hsv_to_rgb(-30.0f, 1.0f, 50.0f, rgb);
    require(rgb[0] == 1 && rgb[1] == 2 && rgb[2] == 3, "a sextant outside 0..5 writes nothing");
    hsv_to_rgb(360.0f, 1.0f, 100.0f, rgb);
    require(rgb[0] == 100 && rgb[1] == 0 && rgb[2] == 0, "360 degrees is red");
}

void bars() {
    auto p = colorbar(4, 3, {0, 0, 0}, {255, 255, 255}, 1.1);
    require(p.width == 4 && p.height == 3 && p.rgb.size() == 36, "colorbar size");
    // step 63.75 per pixel, truncated: 0, 63, 127, 191; the marker int(1.1 * 4) = 4 is outside the row
    pixel(p, 0, 0, {0, 0, 0}, "colorbar x0");
    pixel(p, 0, 1, {63, 63, 63}, "colorbar x1");
    pixel(p, 0, 2, {127, 127, 127}, "colorbar x2 (127.5 truncated)");
    pixel(p, 2, 3, {191, 191, 191}, "colorbar x3, every row the same");
    p = colorbar(4, 1, {255, 0, 10}, {0, 255, 10}, 0.5);
    pixel(p, 0, 2, {0, 0, 0}, "the marker at int(0.5 * 4) = 2 is black");
    pixel(p, 0, 1, {191, 63, 10}, "colorbar per channel: 255 - 63.75 = 191.25, 63.75");
    p = colorbar(4, 1, {255, 255, 255}, {255, 255, 255}, 0.75);
    pixel(p, 0, 3, {0, 0, 0}, "the marker on the last pixel (int(0.75 * 4) = 3)");
    // hsvbar: hue x * 60 at value max(r, g, b) = 200
    p = hsvbar(6, 2, {0, 0, 200}, 0.5);
    pixel(p, 0, 0, {200, 0, 0}, "hue 0");
    pixel(p, 0, 1, {200, 200, 0}, "hue 60");
    pixel(p, 0, 2, {0, 200, 0}, "hue 120");
    pixel(p, 0, 3, {0, 0, 0}, "the marker at int(0.5 * 6) = 3");
    p = hsvbar(6, 1, {0, 0, 200}, -1);
    pixel(p, 0, 3, {0, 199, 200}, "hue 180: 180 * 0.016666668 lies above 3, the falling edge truncates to 199");
    pixel(p, 0, 5, {200, 0, 199}, "hue 300: 5.0000003 sextants, the falling edge truncates to 199 as at 180");
}

void circle() {
    const auto p = colorcircle(5, 5, {0, 0, 255}, {10, 20, 30});
    // radius 5 / 2 - 1 = 1; buffer index = column * height + row of the computation
    pixel(p, 0, 0, {10, 20, 30}, "outside the circle: the background");
    pixel(p, 2, 2, {255, 255, 255}, "the centre: saturation 0");
    pixel(p, 2, 3, {127, 255, 0}, "dx 0, dy 1: hue 90, saturation 1");
    pixel(p, 3, 2, {0, 254, 255}, "dx 1, dy 0: hue 180 (3.0000002 sextants: 254 as in the hue bar)");
    pixel(p, 1, 2, {255, 0, 0}, "dx -1, dy 0: hue 360 = red");
    pixel(p, 2, 1, {127, 0, 255}, "dx 0, dy -1: hue 270");
    const auto wide = colorcircle(4, 2, {0, 0, 255}, {1, 2, 3});
    require(wide.width == 4 && wide.height == 2 && wide.rgb.size() == 24, "a non-square photo keeps its size");
    // radius 4 / 2 - 1 = 1: (dx -2 .. 1) x (dy -1 .. 0); computation (dx 0, dy 0) = buffer 2 * 2 + 1 = 5 -> row 1, column 1
    pixel(wide, 1, 1, {255, 255, 255}, "the transposed layout of a non-square photo");
}

void picker() {
    std::string answer;
    const auto p = colorpicker(4, 2, 2, [](int x, int y) {return std::uint32_t(x * 10) | (std::uint32_t(y * 10) << 8) | (7u << 16);}, answer);
    pixel(p, 0, 3, {10, 0, 7}, "magnified by 2: x 3 -> screen 1");
    pixel(p, 1, 0, {0, 0, 7}, "y 1 -> screen 0");
    require(answer == "0.039216 0.000000 0.027451", "the centre pixel (4 / 2 / 2, 2 / 2 / 2) as fractions: " + answer);
}
}  // namespace

int main() {
    try {
        parsing();
        hsv();
        bars();
        circle();
        picker();
    } catch (const std::exception& e) {
        std::cerr << "color_selector test failed: " << e.what() << "\n";
        return 1;
    }
    std::cout << "color_selector tests passed\n";
    return 0;
}
