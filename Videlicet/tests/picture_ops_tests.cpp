// The image editor's operations (src/picture_ops.cpp): PICTURE_DATA::Scale 005C0390, Flip 005BEC70, Crop 005C0660, Invert 005BD6A0, Convert_to_format 005BD7F0 and
// PICTURE::get_is_pow_of_two 005B4E00, with synthetic pictures. The expected values are written by hand from the decompile (docs/ARTIST_GL.md section 5).
#include "videlicet/picture_ops.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace videlicet;
using runtime::PictureData;

namespace {
[[noreturn]] void fail(const std::string& what) { throw std::runtime_error(what); }
void require(bool ok, const std::string& what) {
    if (!ok) fail(what);
}
PictureData make(unsigned w, unsigned h, unsigned format, const std::vector<std::uint8_t>& bytes) {
    PictureData d;
    d.set_size(w, h);
    d.set_format(format);
    d.write(bytes);
    return d;
}
std::vector<std::uint8_t> bytes(const PictureData& d) {
    const auto v = d.pixels();
    return {v.begin(), v.end()};
}
void expect(const PictureData& d, unsigned w, unsigned h, unsigned format, const std::vector<std::uint8_t>& wanted, const std::string& what) {
    require(d.width() == w && d.height() == h && d.format() == format, what + ": extent / format " + std::to_string(d.width()) + "x" + std::to_string(d.height()) + " " + std::to_string(d.format()));
    if (bytes(d) != wanted) {
        std::string got;
        for (auto b : bytes(d)) got += std::to_string(b) + " ";
        fail(what + ": pixels differ: " + got);
    }
}

// bilinear resampling of a uniform picture may truncate to one below the value
bool near_uniform(const PictureData& d, int value) {
    for (auto b : bytes(d))
        if (int(b) != value && int(b) != value - 1) return false;
    return true;
}

void pow_of_two() {
    // get_pow_of_two rounds to the nearest power of two with a minimum of 2: 1 is not one, 2 is
    require(!render::picture_is_pow_of_two(0), "0");
    require(!render::picture_is_pow_of_two(1), "1 is not a power of two for the engine");
    require(render::picture_is_pow_of_two(2), "2");
    require(!render::picture_is_pow_of_two(3), "3");
    require(render::picture_is_pow_of_two(4), "4");
    require(!render::picture_is_pow_of_two(6), "6");
    require(render::picture_is_pow_of_two(8), "8");
    require(render::picture_is_pow_of_two(1024), "1024");
    require(!render::picture_is_pow_of_two(1000), "1000");
}

void flip() {
    // 2 x 3 RGB, rows (y) 0..2: pixel value = 10 * y + x in all three bytes
    std::vector<std::uint8_t> rgb;
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 2; ++x)
            for (int c = 0; c < 3; ++c) rgb.push_back(std::uint8_t(10 * y + x + c * 100 / 100));
    auto d = make(2, 3, 0x1907, rgb);
    render::picture_flip(d, 'X');  // rows swapped, the middle row stays
    expect(d, 2, 3, 0x1907, {20, 21, 22, 21, 22, 23, 10, 11, 12, 11, 12, 13, 0, 1, 2, 1, 2, 3}, "flip X");
    render::picture_flip(d, 'x');  // 120 is the same
    expect(d, 2, 3, 0x1907, rgb, "flip x twice");
    render::picture_flip(d, 'Y');  // columns swapped
    expect(d, 2, 3, 0x1907, {1, 2, 3, 0, 1, 2, 11, 12, 13, 10, 11, 12, 21, 22, 23, 20, 21, 22}, "flip Y");
    // anything else than X / x flips the columns, an odd width keeps the middle column
    auto odd = make(3, 1, 0x1909, {1, 2, 3});
    render::picture_flip(odd, 'Q');
    expect(odd, 3, 1, 0x1909, {3, 2, 1}, "flip with another letter");
    // a 4 byte pixel moves as a whole
    auto rgba = make(2, 1, 0x1908, {1, 2, 3, 4, 5, 6, 7, 8});
    render::picture_flip(rgba, 'Y');
    expect(rgba, 2, 1, 0x1908, {5, 6, 7, 8, 1, 2, 3, 4}, "flip rgba");
    // no data: nothing happens
    PictureData none;
    render::picture_flip(none, 'X');
    require(!none.has_data(), "flip without data");
}

void invert() {
    const std::vector<std::uint8_t> rgba{10, 20, 30, 40, 50, 60, 70, 80};
    auto d = make(2, 1, 0x1908, rgba);
    render::picture_invert(d, 0x1906);  // alpha only
    expect(d, 2, 1, 0x1908, {10, 20, 30, 215, 50, 60, 70, 175}, "invert alpha of RGBA");
    d = make(2, 1, 0x1908, rgba);
    render::picture_invert(d, 0x1907);  // colour only
    expect(d, 2, 1, 0x1908, {245, 235, 225, 40, 205, 195, 185, 80}, "invert rgb of RGBA");
    d = make(2, 1, 0x1908, rgba);
    render::picture_invert(d, 0x1908);  // everything
    expect(d, 2, 1, 0x1908, {245, 235, 225, 215, 205, 195, 185, 175}, "invert all of RGBA");
    // luminance alpha: alpha is the second byte, colour the first
    const std::vector<std::uint8_t> la{1, 2, 3, 4};
    d = make(2, 1, 0x190A, la);
    render::picture_invert(d, 0x1906);
    expect(d, 2, 1, 0x190A, {1, 253, 3, 251}, "invert alpha of LA");
    d = make(2, 1, 0x190A, la);
    render::picture_invert(d, 0x1907);
    expect(d, 2, 1, 0x190A, {254, 2, 252, 4}, "invert colour of LA");
    // an ALPHA picture: ALPHA and ALL invert it, RGB does nothing; an RGB picture: RGB and ALL, ALPHA does nothing
    d = make(2, 1, 0x1906, {0, 255});
    render::picture_invert(d, 0x1907);
    expect(d, 2, 1, 0x1906, {0, 255}, "invert rgb of ALPHA");
    render::picture_invert(d, 0x1906);
    expect(d, 2, 1, 0x1906, {255, 0}, "invert alpha of ALPHA");
    d = make(1, 1, 0x1907, {1, 2, 3});
    render::picture_invert(d, 0x1906);
    expect(d, 1, 1, 0x1907, {1, 2, 3}, "invert alpha of RGB");
    render::picture_invert(d, 0x1907);
    expect(d, 1, 1, 0x1907, {254, 253, 252}, "invert rgb of RGB");
    // luminance (1909) with RGB: all bytes
    d = make(2, 1, 0x1909, {0, 100});
    render::picture_invert(d, 0x1907);
    expect(d, 2, 1, 0x1909, {255, 155}, "invert rgb of LUMINANCE");
}

void convert() {
    // RGB -> ALPHA / LUMINANCE: the first byte of the pixel
    auto d = make(2, 1, 0x1907, {1, 2, 3, 4, 5, 6});
    render::picture_convert_to_format(d, 0x1906);
    expect(d, 2, 1, 0x1906, {1, 4}, "rgb to alpha");
    d = make(2, 1, 0x1907, {1, 2, 3, 4, 5, 6});
    render::picture_convert_to_format(d, 0x1909);
    expect(d, 2, 1, 0x1909, {1, 4}, "rgb to luminance");
    d = make(2, 1, 0x1907, {1, 2, 3, 4, 5, 6});
    render::picture_convert_to_format(d, 0x1908);
    expect(d, 2, 1, 0x1908, {1, 2, 3, 255, 4, 5, 6, 255}, "rgb to rgba");
    d = make(2, 1, 0x1907, {1, 2, 3, 4, 5, 6});
    render::picture_convert_to_format(d, 0x190A);
    expect(d, 2, 1, 0x190A, {1, 255, 4, 255}, "rgb to luminance alpha");
    // RGBA -> ALPHA: the alpha byte; -> RGB: dropped; -> LA: red and alpha
    const std::vector<std::uint8_t> rgba{1, 2, 3, 4, 5, 6, 7, 8};
    d = make(2, 1, 0x1908, rgba);
    render::picture_convert_to_format(d, 0x1906);
    expect(d, 2, 1, 0x1906, {4, 8}, "rgba to alpha");
    d = make(2, 1, 0x1908, rgba);
    render::picture_convert_to_format(d, 0x1907);
    expect(d, 2, 1, 0x1907, {1, 2, 3, 5, 6, 7}, "rgba to rgb");
    d = make(2, 1, 0x1908, rgba);
    render::picture_convert_to_format(d, 0x190A);
    expect(d, 2, 1, 0x190A, {1, 4, 5, 8}, "rgba to luminance alpha");
    // LA -> ALPHA: the second byte; -> RGB: the first replicated; -> RGBA: replicated with the alpha; -> LUMINANCE: the first
    const std::vector<std::uint8_t> la{9, 8, 7, 6};
    d = make(2, 1, 0x190A, la);
    render::picture_convert_to_format(d, 0x1906);
    expect(d, 2, 1, 0x1906, {8, 6}, "la to alpha");
    d = make(2, 1, 0x190A, la);
    render::picture_convert_to_format(d, 0x1907);
    expect(d, 2, 1, 0x1907, {9, 9, 9, 7, 7, 7}, "la to rgb");
    d = make(2, 1, 0x190A, la);
    render::picture_convert_to_format(d, 0x1908);
    expect(d, 2, 1, 0x1908, {9, 9, 9, 8, 7, 7, 7, 6}, "la to rgba");
    d = make(2, 1, 0x190A, la);
    render::picture_convert_to_format(d, 0x1909);
    expect(d, 2, 1, 0x1909, {9, 7}, "la to luminance");
    // ALPHA / LUMINANCE -> RGB, RGBA, LA, and between the two (same bytes, new format)
    d = make(2, 1, 0x1906, {5, 6});
    render::picture_convert_to_format(d, 0x1907);
    expect(d, 2, 1, 0x1907, {5, 5, 5, 6, 6, 6}, "alpha to rgb");
    d = make(2, 1, 0x1906, {5, 6});
    render::picture_convert_to_format(d, 0x1908);
    expect(d, 2, 1, 0x1908, {5, 5, 5, 5, 6, 6, 6, 6}, "alpha to rgba");
    d = make(2, 1, 0x1909, {5, 6});
    render::picture_convert_to_format(d, 0x190A);
    expect(d, 2, 1, 0x190A, {5, 5, 6, 6}, "luminance to la");
    d = make(2, 1, 0x1906, {5, 6});
    render::picture_convert_to_format(d, 0x1909);
    expect(d, 2, 1, 0x1909, {5, 6}, "alpha to luminance");
    // the same format, a combination without a case, and a picture without data
    d = make(1, 1, 0x1907, {1, 2, 3});
    render::picture_convert_to_format(d, 0x1907);
    expect(d, 1, 1, 0x1907, {1, 2, 3}, "same format");
    render::picture_convert_to_format(d, 0x80E0);
    expect(d, 1, 1, 0x1907, {1, 2, 3}, "no case for BGR");
    PictureData none;
    render::picture_convert_to_format(none, 0x1907);
    require(none.format() == 0x1907 && !none.has_data(), "format without data");
}

void crop() {
    // 4 x 3 luminance, value = 10 * y + x
    std::vector<std::uint8_t> v;
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 4; ++x) v.push_back(std::uint8_t(10 * y + x));
    auto d = make(4, 3, 0x1909, v);
    require(render::picture_crop(d, 1, 1, 0, 0).empty(), "crop left right");
    expect(d, 2, 3, 0x1909, {1, 2, 11, 12, 21, 22}, "crop left 1 right 1");
    d = make(4, 3, 0x1909, v);
    require(render::picture_crop(d, 0, 0, 1, 0).empty(), "crop up");  // up drops the last rows of the buffer
    expect(d, 4, 2, 0x1909, {0, 1, 2, 3, 10, 11, 12, 13}, "crop up 1");
    d = make(4, 3, 0x1909, v);
    require(render::picture_crop(d, 0, 0, 0, 1).empty(), "crop down");  // down drops the first rows
    expect(d, 4, 2, 0x1909, {10, 11, 12, 13, 20, 21, 22, 23}, "crop down 1");
    // a negative offset adds black pixels at that side
    d = make(2, 2, 0x1909, {1, 2, 3, 4});
    render::picture_crop(d, -1, 0, 0, 0);
    expect(d, 3, 2, 0x1909, {0, 1, 2, 0, 3, 4}, "crop left -1");
    d = make(2, 2, 0x1909, {1, 2, 3, 4});
    render::picture_crop(d, 0, -1, 0, -1);
    expect(d, 3, 3, 0x1909, {0, 0, 0, 1, 2, 0, 3, 4, 0}, "crop right -1 down -1");
    d = make(2, 2, 0x1909, {1, 2, 3, 4});
    render::picture_crop(d, 0, 0, -1, 0);
    expect(d, 2, 3, 0x1909, {1, 2, 3, 4, 0, 0}, "crop up -1");
    // a resulting size of 0 or less, or above 8192, prints the engine's line and changes nothing
    d = make(2, 2, 0x1909, {1, 2, 3, 4});
    const auto line = render::picture_crop(d, 1, 1, 0, 0);
    require(line == "PICTURE: crop - resulting picture size is invalid: width=0 height=2", "crop message: " + line);
    expect(d, 2, 2, 0x1909, {1, 2, 3, 4}, "crop invalid unchanged");
    require(!render::picture_crop(d, -8191, 0, 0, 0).empty(), "crop above 8192");
    // pixels of 3 bytes move whole
    d = make(2, 1, 0x1907, {1, 2, 3, 4, 5, 6});
    render::picture_crop(d, 1, 0, 0, 0);
    expect(d, 1, 1, 0x1907, {4, 5, 6}, "crop rgb");
}

void scale() {
    // equal power of two ratios: half scaling (box average of 2 x 2)
    auto d = make(4, 2, 0x1909, {0, 0, 100, 100, 0, 0, 100, 100});
    require(render::picture_scale(d, 2, 1).empty(), "halve");
    require(d.width() == 2 && d.height() == 1, "halved extent");
    require(bytes(d) == std::vector<std::uint8_t>({0, 100}), "halved pixels");
    // the same size is a no-op; no data and a size outside 1..8192 print the engine's lines
    d = make(2, 2, 0x1909, {1, 2, 3, 4});
    require(render::picture_scale(d, 2, 2).empty(), "same size");
    expect(d, 2, 2, 0x1909, {1, 2, 3, 4}, "same size unchanged");
    require(render::picture_scale(d, 0, 4) == "PICTURE_DATA: scale - invalid image size: width=0 height=4", "invalid size message");
    require(render::picture_scale(d, 8193, 4) == "PICTURE_DATA: scale - invalid image size: width=8193 height=4", "too wide message");
    expect(d, 2, 2, 0x1909, {1, 2, 3, 4}, "invalid size unchanged");
    PictureData none;
    require(render::picture_scale(none, 2, 2) == "PICTURE_DATA: scale - cannot resize image without image data", "no data message");
    // integer divided ratios inside 0.5 .. 2: PICTURE::scale_image (bilinear, centre sampled): a uniform picture stays uniform
    d = make(3, 3, 0x1907, std::vector<std::uint8_t>(27, 77));
    require(render::picture_scale(d, 2, 2).empty(), "scale_image");
    require(d.width() == 2 && d.height() == 2 && near_uniform(d, 77), "scale_image uniform");
    // ratios beyond 2 or below 0.5 (width / x is an integer division: 2 / 8 is 0) go through gluScaleImage
    d = make(2, 2, 0x1907, std::vector<std::uint8_t>(12, 200));
    require(render::picture_scale(d, 8, 8).empty(), "glu enlarge");
    require(d.width() == 8 && d.height() == 8 && d.format() == 0x1907 && bytes(d).size() == 8 * 8 * 3 && near_uniform(d, 200), "glu uniform");
    // a picture that is a power of two in only one direction is not halved
    d = make(4, 3, 0x1909, std::vector<std::uint8_t>(12, 9));
    require(render::picture_scale(d, 2, 3).empty(), "mixed");
    require(d.width() == 2 && d.height() == 3, "mixed extent");
}
}  // namespace

// PICTURE_DATA::Blur 005BEEB0: hand computed from the kernel (docs/ARTIST_GL.md section 5). scale 100: s = exp(0.25) = 1.284025, k = log(s) = 0.25;
// the one row picture {0, 100, 200}: the vertical sums cancel (the centre -2c plus the two clamped edge taps), the horizontal ones are
// x = 0: -0 + (100 + 0.284025 * 100) + 0 = 128.40; 128.40 * 0.25 + 0 -> 32
// x = 1: -200 + 200 (right edge) + 0 (left edge) = 0 -> 100
// x = 2: -400 + 200 (right edge) + (100 + (-0.284025) * 100) = -128.40; -128.40 * 0.25 + 200 = 167.9 -> 167
void blur() {
    auto d = make(3, 1, 0x1909, {0, 100, 200});
    render::picture_blur(d, 100.0f);
    expect(d, 3, 1, 0x1909, {32, 100, 167}, "blur of a luminance row");
    // a picture of one value is unchanged, whatever the format
    d = make(4, 3, 0x1907, std::vector<std::uint8_t>(4 * 3 * 3, 77));
    render::picture_blur(d, 50.0f);
    expect(d, 4, 3, 0x1907, std::vector<std::uint8_t>(4 * 3 * 3, 77), "blur of a uniform RGB picture");
    // the colour channels are blurred one by one: R rises, G is constant, B falls
    d = make(3, 1, 0x1907, {0, 50, 200, 100, 50, 100, 200, 50, 0});
    render::picture_blur(d, 100.0f);
    expect(d, 3, 1, 0x1907, {32, 50, 167, 100, 50, 100, 167, 50, 32}, "blur of an RGB row");
    // no data: nothing happens; a format without a case in the switch is left alone
    PictureData none;
    render::picture_blur(none, 10.0f);
    require(!none.has_data(), "blur without data");
}

int main() {
    try {
        pow_of_two();
        flip();
        invert();
        convert();
        crop();
        scale();
        blur();
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
    std::cout << "picture_ops_tests: all groups passed\n";
    return 0;
}
