#pragma once
#include "picture_data.hpp"
namespace videlicet::runtime::image_clip {
// Owned ordinary pixel conversion from imageClip 10009290, not general
// OpenGL component expansion. No shared scratch/mutex or mip-child mutation.
PictureData convert_pixels(const PictureData& source,unsigned target_format);
// 10008FF0, including its inverted LA branch (nonzero L clears alpha).
PictureData key_on_black(const PictureData& source);
}
