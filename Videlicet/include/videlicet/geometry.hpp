#pragma once
#include <map>
#include <array>
#include <string>
#include <vector>
#include "videlicet/scene.hpp"

namespace videlicet::geometry {
// EV_SUBGEOM draw_V/draw_VT wire dispatch, preserving batch and vertex order.
struct WireBatch {unsigned mode=0;std::vector<std::size_t> indices;};
std::vector<WireBatch> wire_batches(unsigned mode,std::size_t count);
bool spline_can_close(const scene::Container::Polygon::Spline& spline);
bool spline_ccw(const scene::Container::Polygon::Spline& spline);
std::vector<unsigned> spline_priorities(const scene::Container::Polygon& polygon);
std::vector<std::array<float,2>> spline_contour(const scene::Container::Polygon::Spline& spline,unsigned priority);
struct PolygonPrimitive {
    unsigned mode=0; // Original GL_TRIANGLES / GL_TRIANGLE_STRIP / GL_TRIANGLE_FAN.
    std::vector<std::array<float,3>> vertices;
    std::vector<std::array<std::int16_t,2>> texcoords;
    std::vector<std::array<std::uint8_t,4>> colors;
    // Per-strip evNormal override (Cube.cc: a fresh normal precedes each
    // evNewMesh call, unlike the single constant PolygonMesh::normal used by
    // planar generators). Empty means "inherit PolygonMesh::normal/default."
    std::optional<std::array<std::int16_t,3>> normal;
};
struct PolygonMesh {
    std::vector<std::vector<std::array<float,2>>> outlines;
    std::vector<PolygonPrimitive> primitives;
    // Original drawable outline stream; distinct from position-only extrusion input.
    std::vector<PolygonPrimitive> outline_primitives;
    // Constant SDK evNormal stream used by planar procedural geometry.
    std::optional<std::array<std::int16_t,3>> normal;
};
struct ShadedPolygonPrimitive {
    PolygonPrimitive primitive;
    std::vector<std::array<std::int16_t,3>> normals;
};
// Successful simple extrusion has no drawable outline stream: 497F70 clears
// source contours after generating faces. Keep flat outlines only as build input.
std::vector<ShadedPolygonPrimitive> polygon_extrusion_mesh(
    const PolygonMesh& flat,const scene::Container::Extrusion& extrusion);
// Flat EPolygon preparation; extrusion and animated control points are separate.
PolygonMesh polygon_mesh(const scene::Container::Polygon& polygon);
PolygonMesh ring(const std::map<std::string,float>& parameters,unsigned lod);
PolygonMesh circle(const std::map<std::string,float>& parameters,unsigned lod);
// G:\viz\plugin\Src\Cube.cc: a tessellated, optionally-beveled cube with six
// independently-hideable faces. No vertex colors; each strip (face, edge
// bevel, or corner triangle) carries its own PolygonPrimitive::normal, not
// PolygonMesh::normal, since the six faces alone need six distinct normals.
PolygonMesh cube(const std::map<std::string,float>& parameters,unsigned lod);
// Nquad panel/border paths, including separate native XY extrusion contours.
PolygonMesh nquad(const std::map<std::string,float>& parameters);
PolygonMesh arrow(const std::map<std::string,float>& parameters);
PolygonMesh rectangle(const std::map<std::string,float>& parameters,unsigned lod,
                      const std::map<std::string,std::uint32_t>& colors={});
// G:\viz\plugin\Src\Fade_Rectangle.cc: a rectangle with an exponential
// alpha falloff toward the edges (a soft/feathered panel), packed via a
// 3x3 tessellated patch grid. color follows Rectangle's packed byte order
// (byte0=R,1=G,2=B,3=A). blend_select selects Locked Blend (uniform range,
// "blend") or Single Blend (separate "blend_x"/"blend_y").
PolygonMesh fade_rectangle(const std::map<std::string,float>& parameters,std::uint32_t color=0xffffffffu);
// G:\viz\plugin\Src\Cylinder.cc: a tessellated cylinder with optional
// outer/inner bevels, a concentric hole, and a partial-angle sweep. Unlike
// the flat plugins above, its round sides carry smoothly-varying per-vertex
// normals, so it returns ShadedPolygonPrimitive (the same representation
// polygon_extrusion_mesh uses) rather than a single-normal PolygonMesh.
std::vector<ShadedPolygonPrimitive> cylinder(const std::map<std::string,float>& parameters,unsigned lod);
// G:\viz\plugin\Src\Sphere.cc: a radius-50 lat/long sphere (partial "open"
// sweep, three texture mappings) as one triangle strip per latitude band with
// per-vertex normals and texture coordinates.
std::vector<ShadedPolygonPrimitive> sphere(const std::map<std::string,float>& parameters,unsigned lod);
// G:\viz\plugin\Src\Graph.cc: a mitered 2D line/ribbon through up to 50
// (X,Y) control points, trimmed/interpolated to [startX,endX]. color follows
// the codebase's packed byte order (byte0=R,1=G,2=B,3=A) and is used as-is
// (no per-vertex fade). The "3d" extrusion parameter is not reconstructed --
// see the .cpp for why -- and throws if set.
PolygonMesh graph(const std::map<std::string,float>& parameters,std::uint32_t color=0xffffffffu);
struct BevelVertex {float position=0,offset=0;}; // Normalized path distance, contour offset.
// Recovered straight (0..2) and adaptive cubic (3..8) bevel profiles.
std::vector<BevelVertex> extrusion_bevel_profile(const scene::Container::Extrusion& extrusion);
struct ExtrusionContourPoint {
    std::array<float,2> position{},normal{};
    bool corner=false;
    float bevel_scale=0;
};
std::vector<ExtrusionContourPoint> extrusion_contour(
    const std::vector<std::array<float,2>>& outline,float shade_threshold,bool close=true);
struct ExtrusionPathPoint {std::array<float,3> position{};float bevel=0;};
struct ExtrusionCap {PolygonPrimitive primitive;std::array<float,3> normal{};};
std::array<float,3> extrusion_normal(std::array<float,3> a,std::array<float,3> b,std::array<float,3> c);
float extrusion_corner_measure(std::array<float,3> origin,std::array<float,3> a,std::array<float,3> b);
std::vector<std::vector<std::array<float,3>>> extrusion_shade(
    const std::vector<PolygonPrimitive>& strips,float shade_threshold,bool closed_path=false);
std::vector<ExtrusionCap> extrusion_caps(const std::vector<PolygonPrimitive>& faces,
    const std::vector<ExtrusionPathPoint>& path,bool front=true,bool back=true);
std::vector<std::array<float,3>> extrusion_sample_path(const scene::Container::Extrusion::Path& path);
std::vector<ExtrusionPathPoint> extrusion_profile_path(
    const std::vector<std::array<float,3>>& sampled_path,const std::vector<BevelVertex>& profile);
// Position-only simple-mode side strips. Caps and Shade are separate stages.
std::vector<PolygonPrimitive> extrusion_side_faces(
    const std::vector<ExtrusionContourPoint>& contour,const std::vector<ExtrusionPathPoint>& path);
struct Vertex {double x=0,y=0,u=0,v=0;};
// SDK evTexCoord(float): double scaling, signed truncation, low signed word.
std::int16_t pack_texture_coordinate(float value);
struct Mesh {
    std::vector<Vertex> vertices;
    bool strip=false;
    std::vector<std::array<std::int16_t,2>> texcoords;
    // evNewOutline contours, without an appended closing vertex.
    std::vector<std::vector<std::array<float,2>>> outlines;
};
// Recovered Noggi filled fan / expanded outline, not a bounding-box proxy.
Mesh noggi(const std::map<std::string,float>& parameters);
// 2DRibbon's open CVMultiplePolygonSpline coefficient stage. Component 2 is
// ribbon width, not spatial Z. Arc-length sampling and mesh emission are separate.
struct RibbonSplineSegment {
    std::array<double,3> point{},b{},c{},d{}; // point + b*u + c*u^2 + d*u^3
};
std::vector<RibbonSplineSegment> ribbon_open_spline(const std::vector<std::array<float,3>>& points);
PolygonMesh ribbon(const std::map<std::string,float>& parameters);
struct RibbonSplineSample {std::array<float,3> position{},slope{};};
class RibbonOpenSpline {
public:
    explicit RibbonOpenSpline(std::vector<std::array<float,3>> points);
    const std::vector<float>& node_lengths() const {return lengths_;}
    // Original pseudo-length: linear fraction of each node's measured length,
    // not an inverse arc-length integration within that cubic segment.
    std::optional<RibbonSplineSample> sample_pseudo(float length) const;
    // Original batch path retains a forward segment cursor and extrapolates
    // outside the range. In particular, its final slope is not zero.
    std::vector<RibbonSplineSample> sample_batch_pseudo(const std::vector<float>& lengths) const;
private:
    RibbonSplineSample evaluate(std::size_t segment,float length) const;
    std::vector<std::array<float,3>> points_;
    std::vector<RibbonSplineSegment> segments_;
    std::vector<float> lengths_;
};
// 2DRibbon's open CVSinglePolygonSpline (nofPolygons == 1): the control polygon itself.
// Calculate 10010DA0 builds one C2DLine per node pair (2D length, width ignored) and node
// lengths are their running float sum. GetControlPointCoordinates 1000FB40 gives the sample
// at a node: end nodes keep their position and take the end segment's unnormalized direction
// with scale 1; interior nodes take the miter direction with the width scaled by
// 1/sin(interior angle / 2), at most 5, that scale also returned in slope[2].
class RibbonPolylineSpline {
public:
    explicit RibbonPolylineSpline(std::vector<std::array<float,3>> points);
    const std::vector<float>& node_lengths() const {return lengths_;}
    std::optional<RibbonSplineSample> control_point(std::size_t index) const;
private:
    struct Segment {float v1x,v1y,v2x,v2y,length,dx,dy;};
    static Segment make_segment(float x1,float y1,float x2,float y2);
    std::vector<std::array<float,3>> points_;
    std::vector<Segment> segments_;
    std::vector<float> lengths_;
};
// combined is original camera result_matrix * container matrix, column-major.
// Nonpositive size retains the previous detail, even for an explicit setting.
unsigned resolve_detail(unsigned setting,float lod_scale,float size,
                        const std::array<float,16>& combined,unsigned output_width,
                        int renderer_type,unsigned previous=0);
}
