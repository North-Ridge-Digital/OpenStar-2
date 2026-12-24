#pragma once
#include "videlicet/geometry.hpp"
#include "videlicet/geotiff.hpp"
#include <functional>

namespace videlicet::geometry {
struct GeoImageProjection {
    std::function<bool(georef::GeographicPoint,georef::NormalizedPoint&,bool)> forward;
    std::function<bool(georef::NormalizedPoint,georef::GeographicPoint&)> inverse;
    std::function<void()> enable_wrap;
    bool rectangular=false; // VizGeoHelper: unprojected or GeoTIFF Model 0/2.
};
struct GeoImageInput {
    int image_width=100,image_height=100;
    std::optional<GeoImageProjection> own,base;
    std::optional<std::array<float,4>> base_bounds; // minX,minY,maxX,maxY; no world transform.
};
struct GeoImageMesh {
    PolygonMesh mesh;
    std::array<float,4> projection_bounds{};
    std::array<float,4> geographic_bounds{}; // GBOX: west,east,south,north.
    bool uses_base=false; // BASE response; distinct from finding a valid base.
    std::optional<GeoImageProjection> projection;
    // PROJ / UNPR calculations. Wire-message routing and WRFR remain separate.
    std::array<float,7> project(georef::GeographicPoint point) const;
    georef::GeographicPoint unproject(std::array<float,3> point) const;
};
// CGeoImage::BuildGeometry 100020A0. Callbacks preserve success flags AND output
// values; the manual branch intentionally uses values without testing success.
GeoImageMesh geoimage(const std::map<std::string,float>& parameters,const GeoImageInput& input);
}
