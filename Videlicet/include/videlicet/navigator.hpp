#pragma once
#include <array>
#include <optional>
#include "videlicet/unprojected.hpp"

namespace videlicet::runtime {
// FocusOnMap / NavScale navigator distance (docs/NAVIGATOR_NAVSCALE.md).
//
// Sources: FocusOnMap.evp (with PDB) CNavFinderBase::CalcPosition 10003510,
// CNavFinderBase::GetCameraFov 10003260, CFocusOnMap::UpdateCameraNow 100018E0,
// CNavigatorCamera::setReverseCam 10005E10 (NavigatorPos.m_fDistance =
// rawData.cam_tgt_dist); VizMapsManager.dll CVizmapsCommon::GetCameraFOV
// 1002B7C0 / GetCameraFOVForWindow 1002CBB0; 3DMapSetting.evp
// C3DMapSetting::UpdateNavigatorWindow 10003500; NavScale.evp
// CNavScale::OnExecPerField 10001590.

// C3DMapSetting::UpdateNavigatorWindow: the scene-wide window the map is
// confined to. With the window off both scales are 1.
struct NavigatorWindow {
    bool on=false;
    float scale_x=1,scale_y=1;
    float height_factor=1; // m_fHeightFactor: GetDistanceFactor's scale for absolute positions
};
// C3DMapSetting::ConvertPercentsToPixels 10001E90, run by the constructor for
// windowUnits 0 (" Percents"; 1 is " Pixels", sUnits in Register 10004080): the
// pixel size is (int)(percent / 100.0 * outputPixels), truncated.
float navigator_window_pixels(float percent,int output_pixels);
// `width_pixels`/`height_pixels` are m_fWindowWidthPixels/HeightPixels and
// `output_width`/`output_height` are VizMapsPerField.m_winSizeX/Y.
NavigatorWindow navigator_window(bool on,float width_pixels,float height_pixels,int output_width,int output_height);

// Camera field of view in degrees.
struct CameraFov {float x=0,y=0;};
// Rendercamera::recompute (621400): with a horizontal aspect,
// fovx = 2*atan(aspect*tan(fovy/2)); then GetCameraFOVForWindow scales both
// half-angle tangents by the window scales when the window is on.
CameraFov navigator_camera_fov(float fovy_degrees,double camera_aspect,const NavigatorWindow& window);

// Lon/lat extents of a type-7 georeference as CalcPosition reads them:
// VizGeoHelper::GetLatLonBBoxWidth 1001B340 sums the longitude steps between
// four samples along the image diagonal (each step wrapped up to >= 0), and
// the height is |maxLat - minLat| from GEOREF::getLonLatBBox.
struct LonLatExtents {float width_degrees=0,height_degrees=0;};
LonLatExtents unprojected_extents(const georef::Unprojected& georeference);

// The rectangle CalcPosition measures, in the navigator container's own
// units, plus the two lon/lat extents that scale it (from the texture
// georeference; identical for the window and the map when the position
// source is the container's own texture).
struct FlatNavigatorInput {
    int dist_calc_mode=3;   // 0 X, 1 Y, 2 min, 3 max, 4 average
    float extra_zoom=0;     // fExtraZoom, percent
    float geometry_width=0,geometry_height=0; // |LLB.x-RTF.x|, |LLB.y-RTF.y|
    float window_width_degrees=0,window_height_degrees=0;
    float map_width_degrees=0,map_height_degrees=0;
    CameraFov fov;
};
struct NavigatorDistance {
    float absolute_distance=0; // m_fAbsoluteDistance
    float distance=0;          // rawData.cam_tgt_dist = NavigatorPos.m_fDistance
};
// CalcPosition, flat geometry (CheckGeometry == 2), position source 0 or 2.
// Empty when the native code returns false (a zero map extent).
std::optional<NavigatorDistance> flat_navigator_distance(const FlatNavigatorInput& input);
// CalcPosition, position source 1 or 3 (absolute distance).
float absolute_navigator_distance(float absolute_distance,float extra_zoom,float distance_factor);

// CalcPosition's window centre: GEOREF::xy2LonLatNormalized(0.5,0.5) of the
// texture georeference (the longitude/latitude the camera is aimed at, before
// the fDeltaLong/fDeltaLat offsets).
struct LonLat {double longitude=0,latitude=0;};
LonLat unprojected_centre(const georef::Unprojected& georeference);
// CNavigatorCamera::setReverseCamFlat 10005AD0 with pan = tilt = 0: the camera
// sits over the target (the root-space geo_llz2rs position of the centre),
// `distance` (rawData.cam_tgt_dist) along the map normal, looking straight down
// (get_cam_rotation of the identity gives pan = tilt = twist = 0).
std::array<float,3> flat_navigator_camera_position(const std::array<float,3>& target,float distance);

// NavScale parameters: "scale" (default 100), near 0.0001 and far 10000 from
// the constructor. The plugin only acts in a Navigator or FocusOnMap scene.
struct NavScaleParameters {
    float scale=100;
    float near_distance=0.000099999997f,far_distance=10000.0f;
};
// OnExecPerField: a uniform container scaling from the clamped distance.
float navscale_uniform_scale(const NavScaleParameters& parameters,float distance);

// Which containers run their function plugins every field (docs/NAVSCALE_EVIDENCE.md).
// CONTAINER::calculate_local_data 0058E8E0 visits a container, and through `down` its
// children, only when `function != nullptr || (get_active() && scaling.x > 0 &&
// scaling.y > 0 && scaling.z > 0)`, and FUNCTION::execute 005C49E0 (the only path to
// FUNC_PLUGIN::execute 005C2E20 -> exec_per_field) runs inside that branch. A container
// below a skipped one, such as a label-design template under an inactive container,
// never gets OnExecPerField: NavScale keeps whatever scaling the scene saved until a
// design INIT sends it 'RFSH' (0x52465348), which calls OnExecPerField directly.
// get_active 00577240 also tests the viewport mask and a ContainerFx; neither is
// modelled (no corpus container carries a viewport mask bit that blocks the main view).
struct ContainerGate {
    bool has_function=false;   // CONTAINER::function != nullptr
    bool active=true;          // CONTAINER::active (tag 0310)
    float scale_x=1,scale_y=1,scale_z=1;
};
inline bool container_visited(const ContainerGate& gate) {
    return gate.has_function || (gate.active && gate.scale_x>0.0 && gate.scale_y>0.0 && gate.scale_z>0.0);
}
// The outermost container on the path root..`index` that calculate_local_data does not
// visit (it and everything below it never run their plugins); empty when `index` itself
// is visited. `parent(i)` returns std::optional<std::size_t>, `gate(i)` a ContainerGate.
template<class Parent,class GateOf>
std::optional<std::size_t> first_unvisited_container(std::size_t index,Parent parent,GateOf gate) {
    std::optional<std::size_t> blocking;
    for(std::optional<std::size_t> at=index;at;at=parent(*at))
        if(!container_visited(gate(*at))) blocking=at;
    return blocking;
}
}
