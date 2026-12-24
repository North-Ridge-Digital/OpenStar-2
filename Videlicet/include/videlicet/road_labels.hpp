#pragma once
#include "videlicet/shapefile.hpp"
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Map road-label placement: I2RoadLabelManager (Cut / Place), I2RoadLabelDesign
// (candidate generation), LabelManager (conflict solver and show/hide) and
// I2DesignAutoLayout (DoLayout sequencing). Everything here is pure: the
// runtime hooks in viz_engine.cpp and the offline renderer feed it measured
// scene state and apply its answers. docs/MAP_LABEL_SOLVER.md maps each
// function to the plugin address it reproduces.
namespace videlicet::road_labels {

// ---- I2RoadLabelManager: Cut -------------------------------------------------
// The cut rectangle is the container's closest georeference lon/lat box
// (api__georef_getLonLatBBox) and the texture size in pixels (this+0x18/0x1C).
struct Window {double west=0,south=0,east=0,north=0;};
struct CutParameters {
    Window window;
    int image_width=0,image_height=0;
    std::size_t type_column=0,label_column=1; // ShpRoadTypeColumn / ShpRoadLabelColumn
};
// Road object of 0x1C bytes built by sub_100013B0.
struct Road {
    char type=0;                                  // first character of the type column
    std::string label;                            // label column, at most 6 characters
    std::vector<std::int32_t> part_starts;        // vertex index each part begins at
    std::vector<std::array<double,2>> vertices;   // normalized to the cut rectangle
    std::vector<std::int32_t> cumulative;         // pixels; one running sum, int-truncated per vertex
    std::int32_t length() const {return cumulative.empty()?0:cumulative.back();} // sub_10001650
};
struct CutSummary {std::size_t records=0,ignored=0,full=0,cut=0;};
// sub_10005100. Returns the roads in shapefile order (unsorted). A file whose
// shape type is not polyline (3) yields none, as the worker leaves at once.
std::vector<Road> cut(const shapefile::File& shp,const shapefile::Table& dbf,const CutParameters& parameters,
                      CutSummary* summary=nullptr);
// sub_10004D60 as a strict weak "before" predicate: type priority I>U>S>O>other,
// ties by longer pixel length.
bool road_before(const Road& a,const Road& b);
// The worker's std::sort (VS2008 introsort, unstable: ties keep the original's order).
void order(std::vector<Road>& roads);

// ---- I2RoadLabelManager: Place -----------------------------------------------
struct PlaceStep {std::size_t road=0,design=0;};
// The clone loop of sub_10005960 case 3. `design_types` are the RoadType strings
// of the manager container's I2RoadLabelDesign children in order; the first one
// that is empty or starts with the road's type char is copied. Roads without a
// design are skipped and do not count toward min(roads, 2*max_labels).
std::vector<PlaceStep> plan_place(const std::vector<Road>& sorted,int max_labels,const std::vector<std::string>& design_types);

// ---- I2RoadLabelDesign: candidate positions -----------------------------------
struct Candidate {float x=0,y=0,z=0;};
struct DesignView {
    // +0x24..0x30: the I2Map container's untransformed geometry box.
    float min_x=0,max_x=0,max_y=0,min_y=0;
    // +0x34..0x40: the same box in world space (matrix of the I2Map container),
    // shrunk by the I2Map OPTS clip percentages.
    float view_min_x=0,view_min_y=0,view_max_x=0,view_max_y=0;
    float label_width=0,label_height=0; // +0x1C/0x20: world-space box of the label container
    float z=0;                          // +0x5C: the label container's initial position z
};
struct ClipPercent {float left=0,right=0,top=0,bottom=0;};
// sub_10006B50: apply the I2Map clip percentages to the world-space box.
void apply_clip(DesignView& view,const ClipPercent& clip);
// sub_10006330: distance from a point to the nearest edge of the untransformed box.
float edge_distance(const DesignView& view,float x,float y);
// sub_100014C0: the last vertex whose cumulative length is below `distance`.
const std::array<double,2>* vertex_before(const Road& road,std::int32_t distance);
// INIT with pass 2 (sub_10006D10): candidates in GETP order (sorted by
// ascending edge distance with the VS2008 introsort, sub_100067B0).
std::vector<Candidate> candidates(const Road& road,int pixel_step,int pixel_margin,const DesignView& view);

// ---- LabelManager: FALP conflict solver --------------------------------------
// One label preset as GETP returns it (CLabelDataPreset 1000xxxx). `left..top` is the label box
// (evVertex2D[4] order left-bottom, right-bottom, right-top, left-top). A tip based label
// (LabelRet.collisionMode 0, 2DLabel/LabelIt) also reports a caption box and the joint that links
// the tip to it; the I2 road and data point designs use collision mode 1 and never fill those.
struct Preset {
    float left=0,bottom=0,right=0,top=0;float tip_x=0,tip_y=0;
    float joint_x=0,joint_y=0;
    float caption_left=0,caption_bottom=0,caption_right=0,caption_top=0;
};
struct SolverLabel {
    std::vector<Preset> presets;
    int collision_mode=1;   // LabelRet.collisionMode: 0 tip based (caption + tip/joint), 1 bounding box
    float lat=0,lon=0;      // LabelRet lat/lon, used by the 30 degree prefilter
    int priority=1;         // LabelRet.priorityMode: the subset priority (0 lowest, 2 dominates)
    int view_distance_mode=0; // LabelRet.viewDistanceMode (clamped to 0..130 by SearchLabels)
    int hop=0;                // LabelRet.iHopId
};
struct SolveResult {
    std::vector<int> selected;                   // final preset per label, -1 when it has none
    std::vector<std::pair<int,int>> set_calls;   // (label, preset) in SetLabelPreset dispatch order
    std::size_t refinement_passes=0;
};
struct Rect {float left=0,bottom=0,right=0,top=0;};
struct Point {float x=0,y=0;};
// LabelManager::RectRectIntersection 10002F60. Returns true when the rectangles
// touch or overlap; `overlap` receives (overlapWidth+overlapHeight)/(width+height of the first).
bool rect_rect_intersection(const Rect& a,const Rect& b,float* overlap);
bool rect_rect_intersection(const Preset& a,const Preset& b,float* overlap); // the label boxes
// LabelManager::PointRectIntersection 100031C0 (strict inequalities on all four sides).
bool point_rect_intersection(const Point& point,const Rect& rect);
// LabelManager::segment_segment_intersection 10002DE0 (the double precision form SegmentSegmentIntersection 10003170 calls).
bool segment_segment_intersection(const Point& a1,const Point& a2,const Point& b1,const Point& b2);
// LabelManager::SegmentRectIntersection 10003210: the segment against the four rectangle edges
// (left-bottom -> right-bottom -> right-top -> left-top -> left-bottom).
bool segment_rect_intersection(const Point& p1,const Point& p2,const Rect& rect);
// LabelManager::LabelsIntersected 10003560 (preset form). Mode 1 against mode 1 is the label box test;
// a mode 0 label contributes its caption box, its tip and the tip to joint segment. The
// first three-argument overload is the mode 1 / mode 1 form.
bool presets_intersect(const Preset& a,const Preset& b,float* overlap);
bool presets_intersect(const Preset& a,int mode_a,const Preset& b,int mode_b,float* overlap);
// GetLabelPresetsData + FALP_BuildAdjacencyMatrix 1000E1A0 +
// FALP_BuildMaximumNonconflictList 100073B0 for one subset (all labels given are one subset).
SolveResult solve(const std::vector<SolverLabel>& labels);

// ---- LabelManager: subsets (SearchLabels 10010060, GetSubset 10004DA0, AddSubset 1000FC50) --------
// Labels are grouped by (viewDistanceMode, priorityMode, hop). The subsets are kept ordered by descending
// viewDistanceMode (a new subset goes before the first one with a smaller mode, after equal ones). Init then runs
// GetLabelPresetsData / FALP_BuildAdjacencyMatrix / FALP_BuildMaximumNonconflictList for subset 0, 1, ... in that
// order; the presets chosen by an earlier subset become obstacles for the later ones.
struct ViewDistanceRange {float min=0,max=0;}; // m_pViewDistanceRanges[mode]
struct SubsetOptions {
    bool focus_on_map=false;                // SearchLabels zeroes viewDistanceMode and hop in a FocusOnMap scene
    std::vector<ViewDistanceRange> ranges;  // indexed by view distance mode; a missing entry reads as (0,0)
};
struct SubsetKey {int view_distance_mode=0,priority=1,hop=0;};
struct SubsetSolveResult : SolveResult {
    std::vector<std::size_t> label_order;   // m_LabelData: label indices subset by subset (the HideAndShowLabels order)
    std::vector<SubsetKey> subsets;         // the subsets in solve order
    std::vector<std::size_t> subset_of;     // per label index, its subset
};
// The label's view distance mode and hop as SearchLabels stores them.
SubsetKey subset_key(const SolverLabel& label,const SubsetOptions& options);
// Labels in discovery order -> Init's per-subset solve. With one subset this is solve().
SubsetSolveResult solve_subsets(const std::vector<SolverLabel>& labels,const SubsetOptions& options);

// ---- LabelManager: HideAndShowLabels 10005BF0 (FocusOnMap / plain scenes) ------
struct ShownLabel {
    bool has_presets=false;
    int selected=-1;         // selected preset index
    Preset box;              // the selected preset's data (SetLabelPreset copies it into the label)
    int collision_mode=1;
    float lat=0,lon=0;
    int priority=1;
};
enum class ScreenCulling {center=0,inside=1,partial=2,none=3};
struct ScreenWindow {double left=0,right=0,bottom=0,top=0;};
// evVertex3D::project of a point with z=0 through the map camera, window pixels.
using Projector=std::function<std::array<double,2>(double x,double y)>;
// Returns the final m_nVisibilityMode per label: 2 shown, 0 hidden.
std::vector<int> visibility(const std::vector<ShownLabel>& labels,ScreenCulling culling,const ScreenWindow& window,const Projector& project);
// CLabelData::SetAlpha targets after HideAndShowLabels(0.0): 100 for shown, 0 otherwise.
inline float alpha_for(int visibility) {return visibility==2?100.0f:0.0f;}
// The alpha stage at the end of HideAndShowLabels(alphaTime): `current` is CLabelData.m_fCurrentAlpha (100 for a
// new label), `alpha` the value CLabelData::SetAlpha 10003ED0 receives, if it is called at all. An alphaTime of 0
// or 1 (Init passes 0) sets 100 / 0 at once; a larger one steps the label by 100/alphaTime per call (the
// navigator's TICK passes AlphaTime). The stored value is not clamped, as in the engine.
struct FadeStep {float current=100;std::optional<float> alpha;};
FadeStep fade_step(float current,bool shown,float alpha_time);

// ---- I2DesignAutoLayout ------------------------------------------------------
// One child of DesignDestination while DoLayout runs.
struct LayoutChild {
    bool active=true;
    std::optional<float> alpha;   // nullopt: the container has no alpha object
    bool road_design=false;       // carries I2RoadLabelDesign
};
// HideInactiveRoadLables 10001E10: children that are active with alpha above 0 (or no alpha)
// are counted, and those with a road design stay active only while count <= max_labels.
// Returns the new active flag for every child (unchanged where the walk does not touch it).
std::vector<bool> hide_inactive_road_labels(const std::vector<LayoutChild>& children,int max_labels);
}
