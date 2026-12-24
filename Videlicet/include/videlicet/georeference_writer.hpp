#pragma once
#include "scene.hpp"
#include "peak_writer.hpp"
namespace videlicet::georef {
// Recovered GeoRef::Save dispatcher: none, GeoTIFF and unprojected.
// Other types fail explicitly rather than silently discarding metadata.
void save_georeference(peak::TagWriter& writer,const scene::Georeference& record);
}
