#pragma once
#include <cstdint>
#include "picture_compressed_data.hpp"
#include <string>
#include <vector>
namespace videlicet::runtime {
struct PictureAttribution {
    std::int32_t main=0;
    std::string name;
    std::vector<std::string> entries;
};
// Decoded inputs to a fresh ordinary PICTURE load, not mutable owner state.
// 5BB260 defaults; 5BB440 tags 076C / 0762.
struct PictureLoadPolicy {
    std::int32_t compression_mode=4;
    bool force_free=false;
    bool has_saved_compressed_data=false; // Payload reuse is a separate decode/definition path.
    PictureCompressedData saved_compressed;
    PictureAttribution attribution;
};
}
