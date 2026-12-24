#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
namespace videlicet::runtime {
// ICON's four-byte big-endian dimensions followed by RGB bytes. This is not
// Windows ICO and does not by itself implement PICTURE thumbnail generation.
class Icon {
public:
    static Icon from_rgb(unsigned width,unsigned height,std::span<const std::uint8_t> rgb);
    unsigned width() const;
    unsigned height() const;
    std::span<const std::uint8_t> packed() const {return packed_;}
    std::span<const std::uint8_t> rgb() const {return {packed_.data()+4,packed_.size()-4};}
    std::vector<std::uint8_t> save_bytes() const; // ICON::Save 5CC210, P6 header.
    static std::string filename(std::string_view directory,std::string_view location);
    // ICON::Load 005CC380 for a binary PPM ("P6 <w> <h> 255" and one separator, then w*h*3 bytes; a "#" line after the magic is skipped). nullopt for anything the loader
    // answers with an empty icon (not P6, zero size, missing "255", fewer pixel bytes than w*h*3). A P5 file is not handled (no pool has one).
    static std::optional<Icon> load_bytes(std::span<const std::uint8_t> bytes);
private:
    std::vector<std::uint8_t> packed_=std::vector<std::uint8_t>(4);
};
}
