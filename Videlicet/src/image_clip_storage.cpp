#include "videlicet/image_clip_storage.hpp"
#include <limits>
#include <stdexcept>

namespace videlicet::runtime::image_clip {
namespace {
std::pair<LoadedMipLayout,std::size_t> packed_layout(int width,int height,std::uint32_t format,
                                                   std::span<const MipChainView> frames) {
    unsigned channels=0;
    switch(format) {
        case 0x1906:case 0x1909:channels=1;break;
        case 0x190a:channels=2;break;
        case 0x1907:channels=3;break;
        case 0x1908:channels=4;break;
        default:throw std::invalid_argument("unreconstructed imageClip packed format");
    }
    if(width<=0 || height<=0 || frames.empty() || frames.front().empty() || frames.front().size()>32)
        throw std::invalid_argument("invalid imageClip packed layout");
    const auto base=std::uint64_t(width)*std::uint64_t(height)*channels;
    if(base>std::uint64_t(std::numeric_limits<std::int32_t>::max()))
        throw std::length_error("imageClip base level exceeds signed native size");
    const LoadedMipLayout layout{width,height,int(frames.front().size()-1),int(base),format};
    std::size_t stride=0;
    std::size_t level_bytes=base;
    for(std::size_t i=0;i<frames.front().size();++i) {stride+=level_bytes;level_bytes/=4;}
    if(stride>std::size_t(std::numeric_limits<std::int32_t>::max())/frames.size())
        throw std::length_error("imageClip packed allocation exceeds signed native size");
    return {layout,stride};
}
}
ContiguousFrames ContiguousFrames::pack(int width,int height,std::uint32_t format,
                                      std::span<const MipChainView> frames) {
    const auto [layout,stride]=packed_layout(width,height,format,frames);
    ContiguousFrames result;result.layout_=layout;result.stride_=stride;
    const auto base=std::size_t(layout.base_level_bytes);
    std::size_t level_bytes=base;
    // Original trusts every chain's topology and pointers; reject malformed
    // inputs instead of reproducing its uninitialized reads or heap overwrite.
    for(const auto& chain:frames) {
        if(chain.size()!=frames.front().size())throw std::invalid_argument("inconsistent imageClip mip chains");
        level_bytes=base;
        for(const auto level:chain) {
            if(level.size()<level_bytes)throw std::out_of_range("truncated imageClip source mip");
            level_bytes/=4;
        }
    }
    result.count_=frames.size();result.bytes_.reserve(result.stride_*result.count_);
    for(const auto& chain:frames) {
        level_bytes=base;
        for(const auto level:chain) {
            result.bytes_.insert(result.bytes_.end(),level.begin(),level.begin()+level_bytes);
            level_bytes/=4;
        }
    }
    return result;
}
std::span<const std::uint8_t> ContiguousFrames::frame(std::size_t index) const {
    if(index>=count_)throw std::out_of_range("imageClip frame index outside packed allocation");
    return std::span<const std::uint8_t>(bytes_).subspan(index*stride_,stride_);
}
ArrayFrames ArrayFrames::pack(int width,int height,std::uint32_t format,
                             std::span<const MipChainView> frames) {
    const auto [layout,stride]=packed_layout(width,height,format,frames);
    // Native malloc leaves unwritten tails unknown and overlong chains corrupt
    // memory. Neither may be represented as successful initialized imagery.
    for(const auto& chain:frames) {
        std::size_t total=0;
        for(const auto mip:chain) {
            if(mip.size()>stride-total)throw std::out_of_range("imageClip array mip exceeds allocation");
            total+=mip.size();
        }
        if(total!=stride)throw std::out_of_range("imageClip array frame has uninitialized tail");
    }
    ArrayFrames result;result.layout_=layout;result.stride_=stride;result.frames_.reserve(frames.size());
    for(const auto& chain:frames) {
        auto& destination=result.frames_.emplace_back();destination.reserve(stride);
        for(const auto mip:chain)destination.insert(destination.end(),mip.begin(),mip.end());
    }
    return result;
}
}
