#pragma once

#include "videlicet/scene.hpp"
#include <array>
#include <cstdint>

namespace videlicet::georef {

// Owned values, not the original process's pointer-bearing projection handle.
struct GeoTiff {
    float version = 0;
    std::int32_t change_id = 0, scale_count = 0, transform_count = 0, tiepoint_count = 0;
    std::array<float,3> pixel_scale{};
    std::array<float,16> transform{};
    std::array<double,6> tiepoints{};
    std::int32_t definition_valid = 0;
    std::int16_t model = 0, pcs = 0, gcs = 0, length_unit = 0;
    double meters_per_unit = 0;
    std::int16_t angle_unit = 0;
    double degrees_per_unit = 0;
    std::int16_t datum = 0, prime_meridian = 0;
    double prime_meridian_longitude = 0;
    std::int16_t ellipsoid = 0;
    double semi_major = 0, semi_minor = 0;
    std::int16_t projection_code = 0, projection = 0, ct_projection = 0;
    std::int32_t parameter_count = 0;
    std::array<double,20> parameters{};
    std::array<std::int32_t,20> parameter_ids{};
    std::int32_t map_system = 0, zone = 0;
};

// GeoRefGeotiff::Load's 2500 record, with native count caps. Malformed payloads
// are rejected, rather than allowing uninitialized legacy storage into math.
GeoTiff decode_geotiff(const scene::Georeference& record);

struct NormalizedPoint { float x=0, y=0, z=0; };
struct GeographicPoint { double longitude=0, latitude=0, height=0; };

// Geographic and Mercator conversions through the original raster transform.
// Other projections throw explicitly at construction; they are not silently
// replaced by the native failed-PROJ-setup linear fallback.
class GeoTiffProjection {
public:
    explicit GeoTiffProjection(GeoTiff data);
    const GeoTiff& data() const { return data_; }
    bool to_normalized(int width,int height,GeographicPoint point,
                       NormalizedPoint& output,bool wrap=false) const;
    // Native inverse errors can return false with nonzero fallback coordinates.
    bool from_normalized(int width,int height,NormalizedPoint point,
                         GeographicPoint& output) const;
private:
    bool image_to_model(double& x,double& y) const;
    bool model_to_image(double& x,double& y) const;
    GeoTiff data_;
    bool geographic_=false,projected_=false;
    double a_=0, e_=0, k_=0, lon0_=0, x0_=0, y0_=0, to_meter_=1;
};

} // namespace videlicet::georef
