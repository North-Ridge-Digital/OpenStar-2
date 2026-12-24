#pragma once
#include <cstdint>
#include <memory>
#include <span>
#include <vector>
namespace videlicet::peak {class TagWriter;}

namespace videlicet::runtime {
// PICTURE_DATA's ordinary allocation kernel (5BD1B0). Shared no-image-data
// storage is represented explicitly, never dereferenced as a private buffer.
// Allocations have unknown contents until written; diagnostic zero-filled
// backing bytes must not be exposed as original initialized image pixels.
class PictureData {
public:
    enum class Storage { absent, owned, shared_no_image_data };
    static unsigned pixel_size(unsigned format);
    void set_no_image_data(bool value) {no_image_data_=value;} // 5B3ED0
    // Process-unique stamp of the last content/extent/format mutation. Equal
    // stamps mean identical pixels and layout; lets a consumer (the GL texture
    // cache) tell an unchanged picture from a rewritten one without hashing.
    std::uint64_t revision() const {return revision_;}
    void set_size(unsigned width,unsigned height); // 5BD240
    void set_format(unsigned format); // 5BD260
    void set_original_size(unsigned width,unsigned height) {original_width_=width;original_height_=height;} // 4E10C0
    void clear(); // 5BD630: zero dimensions/format, not pointer release.
    void release_data(); // set_data(nullptr,0), 5BCF60.
    void write(std::span<const std::uint8_t> pixels);
    // Observable state identical to set_size+set_format+write(view), but the
    // bytes are borrowed from immutable storage kept alive by `keep` (e.g. a
    // decoded pool image) instead of copied. Any later write/growth/release
    // leaves the borrowed view. Performance only.
    void assign_view(unsigned width,unsigned height,unsigned format,
                     std::span<const std::uint8_t> view,std::shared_ptr<const void> keep);
    unsigned width() const {return width_;}
    unsigned height() const {return height_;}
    unsigned original_width() const {return original_width_;}
    unsigned original_height() const {return original_height_;}
    unsigned format() const {return format_;}
    Storage storage() const {return storage_;}
    bool has_data() const {return storage_!=Storage::absent;}
    bool contents_known() const {return storage_==Storage::owned && known_bytes_>=recorded_size_;}
    std::size_t recorded_size() const {return recorded_size_;}
    // Throws for uninitialized/shared/absent storage instead of inventing pixels.
    std::span<const std::uint8_t> pixels() const;
    // PICTURE_DATA::Save 5BCFB0, FE 0703 block. Not a complete Peak_Image file.
    std::vector<std::uint8_t> save_tags() const;
    void save_tags(peak::TagWriter& writer) const;
private:
    void rebuild_data();
    unsigned width_=0,height_=0,format_=0;
    unsigned original_width_=0,original_height_=0;
    bool no_image_data_=false;
    Storage storage_=Storage::absent;
    std::uint64_t revision_=0;
    void touch();
    std::size_t recorded_size_=0,known_bytes_=0;
    std::vector<std::uint8_t> bytes_;
    // Borrowed pixels (assign_view); when set, bytes_ is unused.
    std::span<const std::uint8_t> view_;
    std::shared_ptr<const void> view_owner_;
};
}
