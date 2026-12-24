#pragma once
#include "videlicet/geometry.hpp"
#include "videlicet/shapefile.hpp"
#include <memory>
#include <filesystem>
#include <functional>
#include <optional>

// 3DBorder / 3DRoads line geometry (VizMapsManager.dll + 3DLineShader).
// See docs/3D_MAP_OVERLAYS_EVIDENCE.md for the decompiled sources.
namespace videlicet::geometry {
// VizMapsManager sub_10010EB0 (Douglas-Peucker importance, 2D squared distance
// to the infinite line), with its floor of keeping the 4 most important points.
std::vector<std::array<float,3>> simplify_map_polyline(const std::vector<std::array<float,3>>& points,float tolerance);

// VizGeoHelper::SimplifyLOD tolerances in projected map units, by LOD index.
float map_lod_tolerance(int lod);

// C3DMapSetting::CalcLOD / GetCurrentLOD (lodThresholds @100096DC = 0, .025, .11).
int map_lod(int polygon_quality,float quality_factor_percent,float degrees_per_pixel,bool navigator_or_focus);

struct MapLineWidth {float half_width=0,pixel_width=0,final_alpha=1;};
// C3DBorders::CalcWidth / C3DRoads::OnExecPerField with C3DMapSetting::CalcBorderWidth.
// width_options: 0 Fixed (Pixels), 1 Scaling (km with pixel clamps), 2 Fixed (mm).
// units_per_pixel/units_per_km are in the line's local map units.
MapLineWidth map_line_width(int width_options,float line_width_pixels,float line_width_km,
    float min_pixels,float max_pixels,float min_draw_size,float units_per_pixel,float units_per_km);
// C3DMapSetting::CalcPerPixelFlat's viz units per pixel, measured in the line
// container's local units: the screen centre unprojected onto local z=0 versus
// one output pixel above it. combined is clip-from-local, column-major.
std::optional<float> map_units_per_pixel(const std::array<float,16>& combined,unsigned height);
// OnRender / OnRenderDummy draw gate.
bool map_line_drawn(const MapLineWidth& width,float min_draw_size);

struct MapLineStyle {
    float half_width=0; // 3DLineShader Width: vertices move +/- Width along the join normal.
    // Explicit per-vertex color; absent = the container's material color (glColor).
    std::optional<std::array<std::uint8_t,4>> color;
    float soft_edge=0; // SoftEdge (%): BlendAlpha with FadeSize = SoftEdge/200. Requires color.
};
// Appends GL_TRIANGLE_STRIP ribbons for one polyline (closed when its ends coincide).
void append_map_line(PolygonMesh& mesh,std::vector<std::array<float,3>> points,const MapLineStyle& style);
// 3DLineShader.frag BlendAlpha across-width alpha profile, t in [0,1].
float map_line_edge_alpha(float t,float fade_size);

// Everything a 3DBorder/3DRoads container needs once the scene lookups are done.
struct MapOverlayRequest {
    enum class Kind {border,roads} kind=Kind::border;
    std::filesystem::path shapefile; // manager SHPfile, resolved against the data root
    std::map<std::string,float> parameters; // the container's own plugin parameters
    int border_type=0; // 3DBorderManager BorderType: 0 country, 1 region, 2 sub-region
    int road_type_column=0; // 3DRoadsManager RoadTypeColumn (.dbf field index)
    std::array<std::string,5> road_types; // 3DRoadsManager RoadType1..5
    bool map_setting=true; // a 3DMapSetting scene plugin exists
    int polygon_quality=3;
    float polygon_quality_factor=20;
    bool navigator_or_focus=false; // CGeoObject m_bIsNavigatorScene || m_bIsFocusOnMapScene
    std::function<std::array<float,3>(double longitude,double latitude)> project;
    bool unprojected=false; // VizGeoHelper::IsUnProjectedMap: LOD 1/2 are not simplified
    float units_per_pixel=0,units_per_km=0,degrees_per_pixel=0;
    std::string projection_key; // identifies `project` (bit-exact bounds + a sample grid); empty: the projected lines are not cached
    std::array<float,4> material_color{1,1,1,1};
    std::optional<std::uint32_t> outline_color; // OutLineColor, packed byte0=R..byte3=A
};
PolygonMesh map_overlay(const MapOverlayRequest& request);

// A parsed shapefile (and its .dbf when asked for). Source files are immutable
// for a process, so each is parsed once and shared; safe from any thread (a
// worker may warm it at BACKGROUND LOAD while the render thread waits only for
// the file it needs). Throws what the readers throw.
struct ShapeData {shapefile::File shp;shapefile::Table dbf;bool has_table=false;};
std::shared_ptr<const ShapeData> shape_data(const std::filesystem::path& path,bool need_table);
}
