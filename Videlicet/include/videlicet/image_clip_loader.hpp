#pragma once
#include "image_clip_import.hpp"
#include "image_clip_storage.hpp"
#include "image_clip_crop.hpp"
#include "image_clip_size.hpp"
#include <optional>
#include <variant>
#include <stdexcept>
namespace videlicet::runtime {class Instance;}
namespace videlicet::runtime::image_clip {
struct OrdinaryLoadOptions {
    int memory_type=0; // 0 contiguous, 1 array. Threaded mode 2 is separate.
    bool optimize_memory=false,mipmaps=true;
    int internal_format=0; // Image, Alpha, L, LA, RGB, RGBA, Key On Black.
    std::optional<CropOptions> crop;
    std::optional<SizeOptions> sizing; // Explicit sizing phase; optimization uses the shared loader flag.
};
// Evaluated scene settings; always enables sizing. Does not dispatch callbacks.
// m_iGeoRef (+0x48) is only read by 10003EB0 cleanup, 1000BD50 and 100065E0's image
// object creation; the pixel pipeline (crop, scale, convert) never tests it. The live
// session therefore passes allow_georeferenced; the default keeps rejecting it.
OrdinaryLoadOptions ordinary_load_options(const Instance&,std::size_t plugin,bool allow_georeferenced=false);
// Import adapters explicitly distinguish a native decode failure from an
// unsupported feature or programming error. Only this error is skippable.
struct ImportFailure:std::runtime_error {using std::runtime_error::runtime_error;};
struct CandidateLoadHooks {
    std::function<bool(const std::filesystem::path&)> exists,is_importable;
    std::function<void(const std::filesystem::path&)> resource_add;
};
struct PreparedClip {
    std::variant<ContiguousFrames,ArrayFrames> storage;
    std::vector<std::filesystem::path> sources;
    // Non-prebuilt-table loaded branch: compact successful-frame keys.
    // This is not the authored VLN/time table or candidate filename numbering.
    std::vector<std::int32_t> frame_keys;
    std::vector<std::string> diagnostics;
    std::optional<ClipSize> selected_size; // Includes distinct texture-allocation dimensions.
    const LoadedMipLayout& layout() const;
    std::size_t count() const;
    std::span<const std::uint8_t> frame(std::size_t index) const;
    std::int32_t lookup(std::int32_t relative_frame) const;
};
// Connect the ordinary preparation path for an already
// selected list of readable images. Does not implement scan/skip, SDK resource
// hooks, parameter registration or publication to an active plugin instance.
PreparedClip load_ordinary_clip(std::span<const std::filesystem::path> paths,
                               OrdinaryLoadOptions options,const ImageImporter& importer);
// 1000A868 candidate eligibility/import loop. Paths are already expanded and
// window-selected; callbacks preserve the engine filesystem/import registry.
// candidate_keys, when supplied, must have one entry per input path (aligned
// by index, including skipped candidates) and publishes that value as the
// successfully-loaded frame's key instead of the compact successful-frame
// counter used at 1000A94C..1000A992. This is how a caller connects an
// already-parsed VLN/time table (FileList::Entry::time, 10007DD0) as the
// loaded key source. The exact native branch that selects between the compact
// counter and a prebuilt table key is not yet isolated; this only makes the
// already-recovered VLN key data reachable as an explicit alternative.
PreparedClip load_ordinary_candidates(std::span<const std::filesystem::path> paths,
    OrdinaryLoadOptions options,const ImageImporter& importer,const CandidateLoadHooks& hooks,
    std::span<const std::int32_t> candidate_keys={});
}
