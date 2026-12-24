#pragma once
// The image editor's operations on a picture's original data: PICTURE_DATA::Scale 005C0390, Flip 005BEC70, Crop 005C0660, Invert 005BD6A0, Convert_to_format 005BD7F0
// (docs/ARTIST_GL.md section 5). They act on PictureData like the engine's PICTURE_DATA does; the console lines the engine prints for a refused request are returned as text.
#include "videlicet/picture_data.hpp"

#include <memory>
#include <string>

namespace videlicet::runtime {class StillPicture;}
namespace videlicet::peak {struct File;}
namespace videlicet::render {

// PICTURE::get_is_pow_of_two 005B4E00: value == get_pow_of_two(value) (005B4DA0 rounds to the nearest power of two with a minimum of 2, so 1 is not one).
bool picture_is_pow_of_two(int value);

// Each returns the text the engine prints to its console when it refuses the request ("" when it did the work or had nothing to do).
// Scale: PICTURE_DATA::Scale. No data: "PICTURE_DATA: scale - cannot resize image without image data"; a size outside 1..8192: "... invalid image size ..."; repeated half scaling
// for equal power of two ratios (5B6DC0), PICTURE::scale_image 5B62A0 for ratios (integer divisions) within 0.5..2, else gluScaleImage.
std::string picture_scale(runtime::PictureData& data, int x, int y);
// Flip: 'X' (or 'x') swaps the rows (pixel (x, y) with (x, height - 1 - y)), anything else swaps the columns.
void picture_flip(runtime::PictureData& data, char how);
// Crop: left, right, up (the rows at the end of the buffer) and down (the first rows); negative values add black (zero) pixels. A resulting size outside 1..8192 prints
// "PICTURE: crop - resulting picture size is invalid: width=<w> height=<h>" and changes nothing.
std::string picture_crop(runtime::PictureData& data, int left, int right, int up, int down);
// Invert: f is GL_ALPHA (0x1906), GL_RGB (0x1907) or GL_RGBA (0x1908, everything).
void picture_invert(runtime::PictureData& data, int f);
// Convert_to_format between ALPHA / LUMINANCE / LUMINANCE_ALPHA / RGB / RGBA; a combination without a case leaves the picture as it is. Without data only the format is set.
void picture_convert_to_format(runtime::PictureData& data, unsigned f);
// Blur: PICTURE_DATA::Blur 005BEEB0 (value 1..100; box blur with the interpolated taps of the engine, see src/picture_ops.cpp).
void picture_blur(runtime::PictureData& data, float value);

// The in-memory PICTURE of a Peak_Image file (PICTURE::Load): pixels in the file's format, the 0711 original size, the load policy (compression mode, attribution, force free) and
// the georeference. Throws when the file cannot be decoded.
std::shared_ptr<runtime::StillPicture> picture_from_peak(const peak::File& file);

}  // namespace videlicet::render
