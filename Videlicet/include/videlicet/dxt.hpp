#pragma once
#include <cstdint>
#include <span>
#include <vector>
namespace videlicet::runtime {
// Original CPU CompressImageDXT1/5, not driver-selected GPU compression.
// Input RGBA rows retain their order; dimensions must be positive multiples of 4.
std::vector<std::uint8_t> compress_picture_dxt(std::span<const std::uint8_t> rgba,unsigned width,unsigned height,unsigned mode);
}
