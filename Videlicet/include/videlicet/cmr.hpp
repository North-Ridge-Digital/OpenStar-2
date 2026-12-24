#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <span>
#include <string>
#include <vector>

// Curious World Maps "Curious MultiRes Image" (.cmr) basemaps, as read by
// CMRDLLWrapper.dll (CMRWrapper vtable 100AE850) for VizMapsManager's
// CVizCmrManager. See docs/CMR_FORMAT.md.
namespace videlicet::cmr {

struct Header {
    std::string magic;
    bool licensed=false;          // "Licensed Curious MultiRes Image": encrypted tile index, read with the owner's licence (cmr_licence.hpp)
    std::int32_t table_offset=0,width=0,height=0,bits=0,tile_width=0,tile_height=0,codec=0;
    // sub_100027A0: integer + 1e-8 * fraction, corners NW,NE,SW,SE.
    std::array<double,4> latitude{},longitude{};
};
Header read_header(std::span<const std::uint8_t,0xCC> bytes);

// sub_100023D0: one channel scanline into interleaved output (stride bytes
// between samples). Returns false on overflow or unconsumed input, as the
// original does; out still receives whatever was decoded.
bool decode_scanline(std::span<const std::uint8_t> packed,std::uint8_t* out,unsigned stride,unsigned count);

namespace detail {
// sub_1001AD10: GDI+ GdipCreateBitmapFromStream, drawn unscaled into a top-down
// 32-bit BGRA buffer of width x height. False when GDI+ cannot decode the stream.
bool decode_jpeg_bgra(std::span<const std::uint8_t> jpeg,int width,int height,std::vector<std::uint8_t>& bgra);
}

class File {
public:
    // sub_10001220 open: header, per-level big-endian tile index and its
    // integrity check (negative offset = bad directory, beyond EOF = incomplete).
    explicit File(const std::filesystem::path& path);
    const Header& header() const {return header_;}
    const std::string& feature() const {return feature_;}  // licensed files: the licence feature the header names
    int max_level() const {return int(levels_.size())-1; } // sub_10002040
    // sub_10002890: tile (col,row) of level into a 512-stride RGBA buffer.
    // Error codes follow CMRWrapper vt[4]: 0 ok, 2 decode, 5 tile range, 6 level.
    bool read_tile(std::span<std::uint8_t> rgba,int col,int row,int level,int& error);
private:
    struct Level {int columns=0,rows=0;std::vector<std::uint64_t> offsets;};
    std::ifstream input_;
    Header header_;
    std::string feature_;
    std::vector<Level> levels_;
};

// CMRRFileWrapper::UpdateBox 10045080, from a fresh wrapper (all zero).
struct Bbox {float west=0,east=0,south=0,north=0;};
Bbox update_box(const Header& header);

// CWMClient GlobalUnitsToDegrees 100016A0 (bIsLong=true).
float global_units_to_degrees(std::int32_t units,float latitude,float value);

struct Request {float west=0,south=0,east=0,north=0;std::int32_t width=0,height=0;};
// CCWMClient::GetCMRRequest 100045E0; nullopt where the original returns false.
std::optional<Request> make_request(const Bbox& box,float longitude,float latitude,float width_degrees,
                                    std::int32_t texture_width,std::int32_t texture_height);

// CVizCmrManager::GetImageFromCMR 10045E90 plus its bilinear resample
// sub_100454C0. Output is GL_RGBA, row 0 = south (GL texture order).
std::vector<std::uint8_t> image_from_cmr(File& file,const Request& request);
void resample_rgba(unsigned source_width,unsigned source_height,const std::uint8_t* source,
                   unsigned width,unsigned height,std::uint8_t* output);

}
