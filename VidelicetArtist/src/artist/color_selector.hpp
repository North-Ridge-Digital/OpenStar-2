#pragma once
// update_color_selector (tix4180.dll sub_1002B720, registered by Everest_Init 1002B5F0): the colour editors' gradient bars, hue bar and colour circle, and the
// screen colour picker (main/color_editor.itk, main/color_band_editor.itk). The Tcl-free part: what the command writes into the photo image, as RGB rows. The host
// (src/artist/host.cpp) parses the Tcl words, reads the photo's size and puts the pixels (Tk_PhotoGetSize / Tk_PhotoPutBlock), as the dll does.
// Behaviour taken from the Hex-Rays output of the tix4180.dll the units ship (sha256 290571225bdd192cf6b90e3af31f16a63637f2ada1a10a78e6d6b7d987f92376); docs/ARTIST_TCL_HOST.md
// section "update_color_selector".
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace videlicet::artist::color_selector {

// The usage / error texts of the dll (the hsvbar one says "hvsbar", as the original does).
inline constexpr const char* usage_text = "Usage: update_color_selector ImageName Type [args]";
inline constexpr const char* usage_colorbar = "Usage: update_color_selector ImageName colorbar left_r g b right_r g b current_value(0.0 - 1.0)";
inline constexpr const char* usage_hsvbar = "Usage: update_color_selector ImageName hvsbar r g b current_value(0.0 - 1.0)";
inline constexpr const char* usage_colorcircle = "Usage: update_color_selector ImageName colorcircle current_r g b background_r g b";
inline constexpr const char* usage_colorpicker = "Usage: update_color_selector ImageName colorpicker x y scale";
inline constexpr const char* image_not_found = "Image for found";  // sic

// sub_1002C060: HSV (hue in degrees, saturation 0..1, value in the caller's scale) to RGB. A hue whose sextant is outside 0..5 leaves `rgb` unchanged (the dll writes nothing).
void hsv_to_rgb(float hue, float saturation, float value, std::array<float, 3>& rgb);

// One row of `width` RGB pixels, repeated for every row of the photo (colorbar, hsvbar), or the whole picture (colorcircle).
struct Picture {
    int width = 0, height = 0;
    std::vector<std::uint8_t> rgb;  // width * height * 3, rows top first
};

// colorbar left_r g b right_r g b current: a linear gradient from left to right (steps (right - left) / width per pixel, values truncated to a byte), the pixel at
// int(current * width) black.
Picture colorbar(int width, int height, const std::array<double, 3>& left, const std::array<double, 3>& right, double current);
// hsvbar r g b current: the hue circle at full saturation and the value max(r, g, b), hue = x * 360 / width; the marker as for colorbar.
Picture hsvbar(int width, int height, const std::array<double, 3>& rgb, double current);
// colorcircle r g b bg_r g b: hue around the centre, saturation = distance / (width / 2 - 1), value max(r, g, b); outside the circle the background. The dll fills its buffer
// column by column and puts it as rows: the picture is the transposed of the circle it computes (equal for a square photo, as the scripts use).
Picture colorcircle(int width, int height, const std::array<double, 3>& rgb, const std::array<double, 3>& background);

// The parsed command. Words are the Tcl words after the command name: ImageName Type args...
struct Request {
    enum class Kind { colorbar, hsvbar, colorcircle, colorpicker, other } kind = Kind::other;
    std::array<double, 3> a{}, b{};
    double current = 0;
    int x = 0, y = 0, scale = 0;  // colorpicker
};
// nullopt + `error` for a usage error (the dll's TCL_ERROR texts). Kind::other: an unknown type, which the dll accepts and ignores (TCL_OK, empty result).
std::optional<Request> parse(const std::vector<std::string>& words, std::string& error);

// colorpicker x y scale: the screen around (x, y), (width / scale + 1) x (height / scale + 1) pixels, magnified by `scale` into the photo; the answer is the centre pixel's
// colour as "%f %f %f" of r / 255, g / 255, b / 255. `screen(x, y)` gives a pixel of the captured area as 0x00BBGGRR (GetPixel).
Picture colorpicker(int width, int height, int scale, const std::function<std::uint32_t(int, int)>& screen, std::string& answer);

}  // namespace videlicet::artist::color_selector
