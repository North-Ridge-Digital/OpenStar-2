#pragma once
#include "picture_data.hpp"
#include <filesystem>
#include <functional>
#include <string>
#include <vector>
namespace videlicet::runtime::image_clip {
struct ImportedFrame {
    PictureData pixels;
    std::vector<std::string> diagnostics;
};
using ImageImporter=std::function<ImportedFrame(const std::filesystem::path&)>;
// imageClip 100098B0's ordinary external-image branch. Takes an owned copy;
// alpha-only input expands to A,A,A,A using plugin conversion 10009290.
// VBN has a separate mip-chain reader and is explicitly unsupported here.
ImportedFrame import_frame(const std::filesystem::path& path,const ImageImporter& importer);
// Explicit TIFF adapter, not the complete engine import_picture dispatcher.
// Does not attach GeoKeys, invoke callbacks, save images or advance playback.
ImportedFrame import_tiff_frame(const std::filesystem::path& path);
}
