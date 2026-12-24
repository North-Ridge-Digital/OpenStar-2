#pragma once
#include "videlicet/render.hpp"
#include "videlicet/road_labels.hpp"
#include "videlicet/runtime.hpp"
#include <array>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// Runtime side of the map label placement (docs/MAP_LABEL_SOLVER.md): the
// I2RoadLabelManager Cut / Place commands and I2DesignAutoLayout Place, applied
// to a live scene instance. The pure algorithms live in road_labels.hpp; this
// layer measures the scene (I2Map plane, label boxes, map camera), calls them,
// and writes the answers back as container mutations.
namespace videlicet::render {
struct MapLabelOptions {
    std::filesystem::path pool;                        // $DATA_ROOT
    std::vector<std::filesystem::path> map_directories; // CMR lookup for the georeference window
    unsigned output_width=720,output_height=486;        // VizMapsPerField.m_winSizeX/Y
    double output_aspect=4.0/3.0;
    // The layout-only passes (I2Map plane, design boxes). When set they run on the
    // caller's persistent session (its context, decoded assets and derived caches
    // survive between calls); otherwise each pass builds a fresh context and
    // decodes every font and image again.
    std::function<Result(const FrameSelection&)> measure_frame;
};
// State I2RoadLabelManager keeps between Cut and Place.
struct RoadLabelState {
    std::vector<road_labels::Road> roads; // sorted
    std::vector<std::string> diagnostics;
    bool cut_done=false;
    // Georeference window (west, south, east, north) Cut read; ROAD sends its centre to every road design.
    std::array<double,4> window{};
    bool have_window=false;
    // Clones made by Place, in order, with the road each received (ROAD message).
    std::vector<std::pair<std::size_t,std::size_t>> designs; // container, road index
};
struct MapLabelReport {
    std::size_t roads=0,designs=0,with_candidates=0,shown=0;
    std::size_t init_runs=0;        // CLabelManager::Init runs during the layout (one per Recalculate)
    std::size_t per_field_inits=0;  // Init runs a following field would add (0: m_bInit is clear after the layout)
    std::size_t cities=0,cities_shown=0; // I2DataPointDesign labels that survived DeleteInactive / were shown
    std::vector<std::string> diagnostics;
    struct Label {std::size_t container=0;std::string road;std::size_t candidates=0;int preset=-1;bool shown=false;float x=0,y=0;};
    std::vector<Label> labels;
};
// I2RoadLabelManager Cut (case 2): I2Map georeference window + texture size, shapefile cut, road order.
RoadLabelState road_label_cut(runtime::Instance& instance,std::size_t manager,const MapLabelOptions& options);
// I2RoadLabelManager Place (case 3): delete previous designs under DesignTargetContainer, clone the
// matching design for each of the first min(roads, 2*MaxLabels) roads, set RoadLabel, attach the road.
void road_label_place(runtime::Instance& instance,std::size_t manager,RoadLabelState& state,const MapLabelOptions& options);
// I2DesignAutoLayout Place (DoLayout): candidates (pass 2), LabelManager solve, show/hide, alpha,
// HideInactiveRoadLables. `layout` is the I2DesignAutoLayout plugin index.
MapLabelReport road_label_layout(runtime::Instance& instance,std::size_t layout,RoadLabelState& state,const MapLabelOptions& options);
// The same DoLayout for any I2DesignAutoLayout container: data point (city) designs run INIT / PASS / SETP /
// DeleteInactive through three recalculations (docs/MAP_LABEL_DATA_POINTS.md); `roads` is null when the scene
// has no I2RoadLabelManager (RadSat). Road designs without a ROAD message keep no presets and are hidden.
MapLabelReport design_auto_layout(runtime::Instance& instance,std::size_t layout,RoadLabelState* roads,const MapLabelOptions& options);
// The whole chain for every I2RoadLabelManager in the scene (offline render).
std::vector<MapLabelReport> place_map_labels(runtime::Instance& instance,const MapLabelOptions& options);
// The I2DesignAutoLayout plugin the manager's DesignTargetContainer names.
std::optional<std::size_t> road_label_layout_plugin(const runtime::Instance& instance,std::size_t manager);
}
