#pragma once
#include "videlicet/picture_data.hpp"
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace videlicet::runtime {
struct TiffImage {
    PictureData pixels;
    std::vector<std::string> diagnostics;
};
// GeoRefGeotiff::libtiffLoadImage (004C9170), NOT the full import_picture
// dispatcher/IFL or GeoKey importer. Returns owned RGBA, bottom row first,
// including libtiff's associated-alpha result. Throws on failed import.
TiffImage import_tiff_rgba(const std::filesystem::path& path);
// GeoRefGeotiff::libtiffLoadImageFromMemory (004C9270) over vizGeoTiffOpenFromMemory 10002D70: the same RGBA read from a buffer
TiffImage import_tiff_rgba(std::span<const std::uint8_t> bytes);
// openGTiffFile 100025C0 / openGTiffFileFromMemory 10002DC0 -> readGTiff 100023F0: whether the TIFF carries ModelPixelScale (33550), ModelTransformation (34264)
// or ModelTiepoint (33922) values, the condition for a GeoTIFF georeference (GTIFGetDefn). False when libtiff cannot open the bytes
bool tiff_has_georeference_tags(std::span<const std::uint8_t> bytes);
}
