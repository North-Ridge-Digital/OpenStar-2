#pragma once
#include "picture_data.hpp"
namespace videlicet::runtime::image_clip {
struct CropOptions {float left=0,right=100,bottom=0,top=100;};
struct CropRect {unsigned left=0,bottom=0,right=0,top=0;};
// 10006C90's valid ordinary percentage path: truncate endpoints, reduce
// resulting dimensions to multiples of four; full-image selection bypasses it.
CropRect crop_rect(unsigned width,unsigned height,CropOptions options);
// Ordinary owned pixel copy from 10005A80. Coordinates address stored rows.
PictureData crop_pixels(const PictureData& source,CropRect rect);
}
