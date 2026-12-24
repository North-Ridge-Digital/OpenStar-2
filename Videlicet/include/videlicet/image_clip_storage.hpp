#pragma once
#include "image_clip_display.hpp"
#include <vector>

namespace videlicet::runtime::image_clip {
using MipChainView=std::vector<std::span<const std::uint8_t>>;
// Owns loaded mode-0 bytes. Packing corresponds to 10006940 after transforms
// and mip generation, not an image decoder or disk-cache loader.
class ContiguousFrames {
public:
    static ContiguousFrames pack(int width,int height,std::uint32_t format,
                                 std::span<const MipChainView> frames);
    const LoadedMipLayout& layout() const {return layout_;}
    std::size_t count() const {return count_;}
    std::size_t stride() const {return stride_;}
    std::span<const std::uint8_t> frame(std::size_t index) const;
private:
    LoadedMipLayout layout_;
    std::size_t count_=0,stride_=0;
    std::vector<std::uint8_t> bytes_;
};
// Mode 1: each mip span is its recorded +10 byte count, not backing capacity.
// Live loader 1000AA7C copies these counts into independently owned frames.
class ArrayFrames {
public:
    static ArrayFrames pack(int width,int height,std::uint32_t format,
                            std::span<const MipChainView> frames);
    const LoadedMipLayout& layout() const {return layout_;}
    std::size_t count() const {return frames_.size();}
    std::size_t stride() const {return stride_;}
    std::span<const std::uint8_t> frame(std::size_t index) const {return frames_.at(index);}
private:
    LoadedMipLayout layout_;
    std::size_t stride_=0;
    std::vector<std::vector<std::uint8_t>> frames_;
};
}
