#pragma once
#include "videlicet/geotiff.hpp"
#include <optional>
#include <string_view>

namespace videlicet::georef {
// GeoRefUnprojected (type 7). Dimensions do not participate in its normalized
// conversion; bounds are doubles, but the VGR/API float setter rounds to float.
struct Unprojected {
    double west=-180,east=180,south=-90,north=90;
    bool to_normalized(GeographicPoint point,NormalizedPoint& output,bool wrap=false) const;
    bool from_normalized(NormalizedPoint point,GeographicPoint& output) const;
};
Unprojected decode_unprojected(const scene::Georeference& record);
scene::Georeference unprojected_record(const Unprojected& value);
struct VgrUpdate {
    bool success=false;
    std::optional<Unprojected> value; // No value: successful no-op header.
};
// imageClip 10002D20, not the distinct engine ImportVGR reader. Existing type-7
// bounds survive a same-type set; absent/other types use constructor defaults.
VgrUpdate read_clip_vgr(std::string_view text,std::optional<Unprojected> existing={});
}
