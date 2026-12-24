#pragma once
// The image readers of the IFL (Image Format Library) that viz.exe's import_picture 004E2060 runs first: iflFile::open picks a format plug-in by the first bytes of the file
// (ifl_database0), the plug-in decodes the file and convert_from_image 004E1ED0 / import_rgb_palette_image 004E1CD0 fill the PICTURE. The plug-ins are ifl0.dll's
// iflBMP0 / iflPPM0 / iflSGI0 / iflGIF0 / iflPNG0 / iflJFIF0 / iflXPM0 / iflXBM0 / iflRaw0 / iflFIT0.dll (the copies in the Windows directory of the units, decompiled for this work). Platform free.
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace videlicet::runtime::ifl {

enum class Format { None, SGI, TIFF, JFIF, FIT, GIF, PPM, PNG, XPM, BMP, XBM, Raw };
const char* format_name(Format format);

// iflDatabase::findByMagic over the bundled formats that have a DLL (ifl_database0 `match` lines, in the file's order; the entries without a DLL cannot be opened)
Format format_by_magic(std::span<const std::uint8_t> file);

struct Result {
    Format format = Format::None;
    bool opened = false;     // iflFile::open succeeded (the plug-in accepted the header)
    bool by_magic = false;   // the format was found by its first bytes (iflFormat::findByMagic, which is_importable_picture 004E13D0 asks too), not by the name's suffix
    bool converted = false;  // convert_from_image succeeded: `pixels` is valid
    std::string message;     // why open or convert failed
    unsigned width = 0, height = 0;
    unsigned gl_format = 0;  // 0x1909 luminance, 0x190A luminance alpha, 0x1907 RGB, 0x1908 RGBA, 0x80E0 BGR
    std::vector<std::uint8_t> pixels;  // width * height * channels bytes, the bottom row first
};

// iflFile::open + convert_from_image for the formats listed above except TIFF (the caller uses libtiff): `opened` is false for it. The JPEG
// decoder is in ifl_jpeg.cpp. `name` is the file name import_picture passes: when no magic matches, iflFile::open picks XBM / Raw by its suffix; a name with '#' or '%' is refused.
// `decode` false stops after the header work of iflFile::open (what is_importable_picture 004E13D0 needs): the pixels are not produced.
Result read(std::span<const std::uint8_t> file, bool decode = true, std::string_view name = {});

// ifl_jpeg.cpp: the libjpeg 6b decoder as iflJFIFFile::getPage runs it (defaults: ISLOW IDCT, fancy upsampling, block smoothing). Returns false when the stream is damaged.
struct JpegImage {
    unsigned width = 0, height = 0, components = 0;  // 1 = gray, 3 = YCbCr decoded to RGB, 4 = CMYK / YCCK (as stored)
    int out_color_space = 0;                         // libjpeg's out_color_space: 1 gray, 2 RGB, 4 CMYK
    std::vector<std::uint8_t> pixels;                // top row first, interleaved
};
bool jpeg_decode(std::span<const std::uint8_t> file, JpegImage& out, std::string& error, bool header_only = false);

}  // namespace videlicet::runtime::ifl
