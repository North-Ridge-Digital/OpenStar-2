#include "videlicet/picture_data.hpp"
#include "videlicet/peak_writer.hpp"
#include <algorithm>
#include <atomic>
#include <limits>
#include <stdexcept>
#include <utility>

namespace videlicet::runtime {
void PictureData::touch() {
    static std::atomic<std::uint64_t> next{1};
    revision_=next++;
}
unsigned PictureData::pixel_size(unsigned format) {
    // 5BCB40, including its surprising BGRA (80E1) one-byte result.
    switch(format) {
        case 0x1900:case 0x1906:case 0x1909:case 0x80e1:return 1;
        case 0x190a:return 2;
        case 0x1907:case 0x80e0:return 3;
        case 0x1908:return 4;
        default:return 0;
    }
}
void PictureData::rebuild_data() {
    const auto area=std::uint64_t(width_)*height_;
    const auto channels=pixel_size(format_);
    // Original uses signed 32-bit size comparisons. Do not reproduce overflow
    // as an unsafe allocation. Unsupported oversized input is explicit.
    if(channels && area>std::uint64_t(std::numeric_limits<std::int32_t>::max())/channels)
        throw std::runtime_error("picture data size exceeds signed allocation range");
    const auto size=area*channels;
    if(size>recorded_size_) {
        release_data();
        if(no_image_data_) storage_=Storage::shared_no_image_data;
        else {
            bytes_.resize(static_cast<std::size_t>(size));
            storage_=Storage::owned;
        }
    }
    // Shrink does not release the pointer, but DOES reduce recorded size.
    recorded_size_=has_data()?static_cast<std::size_t>(size):0;
}
void PictureData::set_size(unsigned width,unsigned height) {
    touch();
    width_=width;height_=height;rebuild_data();
}
void PictureData::set_format(unsigned format) {touch();format_=format;rebuild_data();}
void PictureData::clear() {set_size(0,0);set_format(0);}
void PictureData::release_data() {
    touch();
    std::vector<std::uint8_t>().swap(bytes_);
    view_={};view_owner_.reset();
    storage_=Storage::absent;recorded_size_=0;known_bytes_=0;
}
void PictureData::write(std::span<const std::uint8_t> pixels) {
    if(storage_!=Storage::owned || pixels.size()!=recorded_size_)
        throw std::runtime_error("picture readback requires matching owned storage");
    touch();
    if(view_.data()) {
        // Leave the borrowed view for private storage of the same extent.
        bytes_.assign(pixels.begin(),pixels.end());
        view_={};view_owner_.reset();
    } else std::copy(pixels.begin(),pixels.end(),bytes_.begin());
    known_bytes_=std::max(known_bytes_,pixels.size());
}
void PictureData::assign_view(unsigned width,unsigned height,unsigned format,
                              std::span<const std::uint8_t> view,std::shared_ptr<const void> keep) {
    if(storage_!=Storage::absent || width_ || height_ || format_)
        throw std::logic_error("picture view assignment requires fresh picture data");
    // Equivalent to set_size, set_format, then write(view).
    touch();
    width_=width;height_=height;format_=format;
    const auto area=std::uint64_t(width_)*height_;
    const auto channels=pixel_size(format_);
    if(channels && area>std::uint64_t(std::numeric_limits<std::int32_t>::max())/channels)
        throw std::runtime_error("picture data size exceeds signed allocation range");
    const auto size=static_cast<std::size_t>(area*channels);
    // An empty extent allocates nothing, so the sequence's write() would throw.
    if(!size || no_image_data_ || view.size()!=size)
        throw std::runtime_error("picture readback requires matching owned storage");
    storage_=Storage::owned;recorded_size_=size;known_bytes_=size;
    view_=view;view_owner_=std::move(keep);
}
std::span<const std::uint8_t> PictureData::pixels() const {
    if(!contents_known()) throw std::runtime_error("picture data contents unresolved");
    if(view_.data()) return {view_.data(),recorded_size_};
    return {bytes_.data(),recorded_size_};
}
std::vector<std::uint8_t> PictureData::save_tags() const {
    peak::TagWriter writer;save_tags(writer);return std::move(writer).finish();
}
void PictureData::save_tags(peak::TagWriter& writer) const {
    const auto area=std::uint64_t(width_)*height_;
    const auto channels=pixel_size(format_);
    if(channels && area>std::uint64_t(std::numeric_limits<std::int32_t>::max())/channels)
        throw std::runtime_error("picture save size exceeds signed allocation range");
    const auto size=area*channels;
    std::span<const std::uint8_t> bytes;
    if(size) {
        bytes=pixels();
        if(bytes.size()!=size) throw std::runtime_error("picture save pixel size mismatch");
    }
    const auto integer=[&](std::uint32_t value) {
        std::uint8_t raw[4];for(unsigned i=0;i<4;++i) raw[i]=std::uint8_t(value>>(i*8));
        writer.data(raw);
    };
    writer.begin(0x0703);
    writer.begin(0x0701);integer(width_);integer(height_);writer.end(0x0701);
    writer.begin(0x0702);integer(format_);writer.end(0x0702);
    writer.begin(0x0706);writer.data(bytes);writer.end(0x0706);
    writer.begin(0x0711);integer(original_width_);integer(original_height_);writer.end(0x0711);
    writer.end(0x0703);
}
}
