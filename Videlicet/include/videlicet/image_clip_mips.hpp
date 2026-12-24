#pragma once
#include "picture_data.hpp"
#include <vector>
namespace videlicet::runtime::image_clip {
// Fresh ordinary chain, including an owned base level. 10008EF0 with divisor 2.
// Existing imported VBN chains and their retained tails are a separate path.
std::vector<PictureData> generate_mips(const PictureData& base);
// Ordinary 100058E0 resize: changed target dimensions must be 1..2048.
PictureData resize_pixels(const PictureData& source,unsigned width,unsigned height);
}
