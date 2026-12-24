#pragma once
#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>

namespace videlicet::runtime {
// PICTURE +5C/+60/+64. LoadWithSave (5BB440) processes these tokens in order.
class PictureCompressedData {
public:
    void load_id(std::uint32_t value) {id_=value;}
    void load_size(std::uint32_t value) {if(id_==1 || id_==3) size_=value;}
    void load_bytes(std::span<const std::uint8_t> bytes) {
        if(!size_) return;
        // Native safety boundary: never read outside the decoded token.
        if(bytes.size()<size_) throw std::runtime_error("truncated saved compressed picture data");
        bytes_.assign(bytes.begin(),bytes.begin()+size_);
    }
    std::uint32_t id() const {return id_;}
    std::uint32_t size(std::uint32_t requested) const {return requested==id_?size_:0;}
    const std::uint8_t* data(std::uint32_t requested) const {
        return requested==id_ && !bytes_.empty()?bytes_.data():nullptr;
    }
    bool has_valid_extent(std::uint32_t requested) const {
        return requested==id_ && size_!=0 && bytes_.size()>=size_;
    }
    // GetImageCompressionOK (667690) compares loaded mode, not mutable mode.
    std::uint32_t compression_ok(std::uint32_t loaded_mode) const {
        return loaded_mode!=0 && loaded_mode==id_?size_:0;
    }
    // FreePixelData (6686B0) retains the ID while releasing pointer and size.
    void release() {std::vector<std::uint8_t>().swap(bytes_);size_=0;}
private:
    std::uint32_t id_=0,size_=0;
    std::vector<std::uint8_t> bytes_;
};
}
