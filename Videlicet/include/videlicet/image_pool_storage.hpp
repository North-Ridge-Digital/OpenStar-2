#pragma once
#include "image_pool.hpp"
#include "icon.hpp"
#include <filesystem>
namespace videlicet::runtime {
// Explicit host storage boundary, not a Viz path normalization rule. Root must
// already exist and be a trusted directory (no concurrent external replacement).
ImagePool::SaveOperations image_pool_storage(const std::filesystem::path& root,
    bool on_air,unsigned container_compression,
    std::function<void(StillPicture&,std::string_view)> save_icon={});
// Encodes/writes ICON output; generation remains an explicit recovered callback.
ImagePool::SaveOperations image_pool_storage_with_icons(const std::filesystem::path& root,
    bool on_air,unsigned container_compression,std::function<Icon(StillPicture&)> generate_icon);
}
