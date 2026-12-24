#include "videlicet/image_clip_import.hpp"
#include "videlicet/image_clip_conversion.hpp"
#include "videlicet/tiff_image.hpp"
#include <algorithm>
#include <cctype>
#include <stdexcept>
namespace videlicet::runtime::image_clip {
namespace {
std::string extension(const std::filesystem::path& path) {
    auto result=path.extension().string();
    std::transform(result.begin(),result.end(),result.begin(),[](unsigned char c){return char(std::tolower(c));});
    return result;
}
}
ImportedFrame import_frame(const std::filesystem::path& path,const ImageImporter& importer) {
    if(path.empty() || path.native().find(std::filesystem::path::value_type(0))!=std::filesystem::path::string_type::npos)
        throw std::invalid_argument("invalid imageClip import path");
    if(extension(path)==".vbn")throw std::runtime_error("imageClip VBN mip-chain import is unreconstructed");
    if(!importer)throw std::invalid_argument("missing imageClip image importer");
    auto source=importer(path);
    const auto& pixels=source.pixels;
    const auto format=pixels.format();
    if(format!=0x1906 && format!=0x1907 && format!=0x1908 && format!=0x1909 && format!=0x190a)
        throw std::runtime_error("imageClip imported pixel format is unreconstructed");
    if(!pixels.width() || !pixels.height() || pixels.width()>8192 || pixels.height()>8192)
        throw std::runtime_error("imageClip imported extent outside supported range");
    ImportedFrame result;result.diagnostics=std::move(source.diagnostics);
    result.pixels=convert_pixels(pixels,format==0x1906?0x1908:format);
    return result;
}
ImportedFrame import_tiff_frame(const std::filesystem::path& path) {
    const auto ext=extension(path);
    if(ext!=".tif" && ext!=".tiff")throw std::runtime_error("imageClip TIFF adapter requires a TIFF input");
    return import_frame(path,[](const auto& input){
        auto tiff=import_tiff_rgba(input);
        return ImportedFrame{std::move(tiff.pixels),std::move(tiff.diagnostics)};
    });
}
}
