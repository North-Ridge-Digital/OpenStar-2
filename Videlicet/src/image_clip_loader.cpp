#include "videlicet/image_clip_loader.hpp"
#include "videlicet/image_clip_mips.hpp"
#include "videlicet/image_clip_conversion.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/image_clip_field.hpp"
#include <limits>
#include <stdexcept>
#include <algorithm>
#include <cctype>

namespace videlicet::runtime::image_clip {
OrdinaryLoadOptions ordinary_load_options(const Instance& instance,std::size_t plugin,bool allow_georeferenced) {
    if(instance.source().function_plugins.at(plugin).name!="imageClip")
        throw std::invalid_argument("imageClip load options require imageClip");
    if(!allow_georeferenced && instance.function_bool(plugin,"m_iGeoRef").value_or(false))
        throw std::runtime_error("imageClip georeferenced preparation is unreconstructed");
    OrdinaryLoadOptions result;
    result.memory_type=instance.function_integer(plugin,"iMemoryType").value_or(2);
    const auto optimize=instance.function_integer(plugin,"scaleImages").value_or(0);
    if(optimize<0 || optimize>1)throw std::invalid_argument("invalid imageClip optimization mode");
    result.optimize_memory=optimize!=0;
    result.mipmaps=instance.function_bool(plugin,"mipMapImages").value_or(true);
    result.internal_format=instance.function_integer(plugin,"m_iInternalFormat").value_or(0);
    if(instance.function_bool(plugin,"m_iCropImage").value_or(false))result.crop=CropOptions{
        instance.function_float(plugin,"m_fCropLeft").value_or(0),instance.function_float(plugin,"m_fCropRight").value_or(100),
        instance.function_float(plugin,"m_fCropBottom").value_or(0),instance.function_float(plugin,"m_fCropTop").value_or(100)};
    const auto limit=instance.function_integer(plugin,"m_iKeepUnder").value_or(0);
    if(limit<0 || limit>5)throw std::invalid_argument("invalid imageClip Keep Under");
    result.sizing=SizeOptions{instance.function_bool(plugin,"m_iScaleFactorImage").value_or(false),result.optimize_memory,
        instance.function_float(plugin,"m_fScaleFactor").value_or(100),unsigned(limit)};
    return result;
}
const LoadedMipLayout& PreparedClip::layout() const {
    return std::visit([](const auto& value)->const LoadedMipLayout& {return value.layout();},storage);
}
std::size_t PreparedClip::count() const {return std::visit([](const auto& value){return value.count();},storage);}
std::int32_t PreparedClip::lookup(std::int32_t relative_frame) const {
    return lookup_loaded_frame(frame_keys,relative_frame);
}
std::span<const std::uint8_t> PreparedClip::frame(std::size_t index) const {
    return std::visit([&](const auto& value){return value.frame(index);},storage);
}
namespace {
PreparedClip load(std::span<const std::filesystem::path> paths,
                  OrdinaryLoadOptions options,const ImageImporter& importer,const CandidateLoadHooks* hooks,
                  std::span<const std::int32_t> candidate_keys={}) {
    if(paths.empty() || !importer)throw std::invalid_argument("imageClip requires selected images and importer");
    if(options.memory_type!=0 && options.memory_type!=1)
        throw std::invalid_argument("imageClip streaming loader is unreconstructed");
    if(options.internal_format<0 || options.internal_format>6)
        throw std::invalid_argument("invalid imageClip internal format");
    if(!candidate_keys.empty() && candidate_keys.size()!=paths.size())
        throw std::invalid_argument("imageClip candidate key count must match candidate path count");
    PreparedClip result;std::vector<std::vector<PictureData>> chains;chains.reserve(paths.size());
    unsigned width=0,height=0,format=0;
    std::optional<CropRect> crop;
    for(std::size_t candidate=0;candidate<paths.size();++candidate) {
        const auto& path=paths[candidate];
        if(hooks) {
            if(!hooks->exists(path))continue;
            auto extension=path.extension().string();
            std::transform(extension.begin(),extension.end(),extension.begin(),[](unsigned char c){return char(std::tolower(c));});
            if(extension!=".vbn" && !hooks->is_importable(path))continue;
        }
        ImportedFrame imported;
        try {imported=import_frame(path,importer);}
        catch(const ImportFailure& error) {
            if(!hooks)throw;
            result.diagnostics.push_back(path.string()+": "+error.what());continue;
        }
        auto& pixels=imported.pixels;
        if(chains.empty()) {
            width=pixels.width();height=pixels.height();
            if(options.crop)crop=crop_rect(width,height,*options.crop);
        }
        else if(pixels.width()!=width || pixels.height()!=height)
            throw std::runtime_error("imageClip source dimensions differ: "+path.string());
        // Original 1000A92B: resource registration follows successful import
        // and original-dimension validation, before conversion/operations.
        if(hooks)hooks->resource_add(path);
        if(options.internal_format==6)pixels=key_on_black(pixels);
        if(chains.empty()) {
            constexpr unsigned formats[]{0,0x1906,0x1909,0x190a,0x1907,0x1908};
            format=options.internal_format>0 && options.internal_format<6?formats[options.internal_format]:pixels.format();
        }
        if(options.internal_format==6 && pixels.format()!=format)
            throw std::runtime_error("imageClip keyed frames have incompatible packed formats: "+path.string());
        if(pixels.format()!=format)
            pixels=convert_pixels(pixels,format);
        if(crop)pixels=crop_pixels(pixels,*crop);
        if(options.sizing) {
            if(chains.empty()) {
                auto sizing=*options.sizing;sizing.optimize_memory=options.optimize_memory;
                result.selected_size=select_size(pixels.width(),pixels.height(),sizing);
            }
            const auto& size=*result.selected_size;
            if(size.needs_scale)pixels=resize_pixels(pixels,size.width,size.height);
        }
        if(result.frame_keys.size()>=std::size_t(std::numeric_limits<std::int32_t>::max()))
            throw std::length_error("imageClip successful frame count exceeds native range");
        result.frame_keys.push_back(candidate_keys.empty()?
            static_cast<std::int32_t>(result.frame_keys.size()):candidate_keys[candidate]);
        result.sources.push_back(path);
        for(auto& message:imported.diagnostics)result.diagnostics.push_back(path.string()+": "+message);
        // Native +94/+98 gate, not unconditional generation from the hidden
        // mipmaps default. Ordinary imports have no existing VBN child chain.
        if(options.optimize_memory && options.mipmaps)chains.push_back(generate_mips(pixels));
        else {chains.emplace_back();chains.back().push_back(std::move(pixels));}
    }
    if(chains.empty())throw std::runtime_error("imageClip has no successfully imported frames");
    std::vector<MipChainView> views;views.reserve(chains.size());
    for(const auto& chain:chains) {
        auto& view=views.emplace_back();for(const auto& level:chain)view.push_back(level.pixels());
    }
    const auto output_width=chains.front().front().width(),output_height=chains.front().front().height();
    if(options.memory_type==0)result.storage=ContiguousFrames::pack(output_width,output_height,format,views);
    else result.storage=ArrayFrames::pack(output_width,output_height,format,views);
    return result;
}
}
PreparedClip load_ordinary_clip(std::span<const std::filesystem::path> paths,
                               OrdinaryLoadOptions options,const ImageImporter& importer) {
    return load(paths,options,importer,nullptr);
}
PreparedClip load_ordinary_candidates(std::span<const std::filesystem::path> paths,
        OrdinaryLoadOptions options,const ImageImporter& importer,const CandidateLoadHooks& hooks,
        std::span<const std::int32_t> candidate_keys) {
    if(!hooks.exists || !hooks.is_importable || !hooks.resource_add)
        throw std::invalid_argument("incomplete imageClip candidate hooks");
    return load(paths,options,importer,&hooks,candidate_keys);
}
}
