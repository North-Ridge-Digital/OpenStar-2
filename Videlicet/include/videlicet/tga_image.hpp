#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace videlicet::runtime {
struct TgaImage {
    unsigned width = 0;
    unsigned height = 0;
    unsigned channels = 0;           // 3 (RGB) or 4 (RGBA), the `format` argument of tga_load
    std::vector<std::uint8_t> data;  // width * height * channels bytes, the bottom row first
    int error = 0;                   // TargaError of the original (0 = loaded)
};
// _tga_load 0072E0F0 with tga_get_pixel 0072DDC0, tga_convert_color 0072DE50 and tga_write_pixel_to_mem 0072DD20 (the fallback import_picture 004E2060 takes
// when the IFL reader fails). `channels` is 3 or 4; any other value is TargaError 3. The original's quirks are kept (see src/tga_image.cpp).
TgaImage tga_load(const std::vector<std::uint8_t>& file, unsigned channels);
TgaImage tga_load(const std::filesystem::path& path, unsigned channels);
// doesImageHaveAlpha 004E1210: true when the alpha byte of any pixel differs from the one before (RGBA data, 4 bytes per pixel).
bool does_image_have_alpha(const std::uint8_t* rgba, unsigned width, unsigned height);
}
