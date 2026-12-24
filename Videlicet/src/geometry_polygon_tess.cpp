#include "videlicet/geometry.hpp"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <deque>
#include <exception>
#include <memory>
#include <stdexcept>

namespace videlicet::geometry {
namespace {
using XYZ=std::array<float,3>;
struct Tessellation {
    PolygonMesh mesh;
    std::deque<XYZ> vertices; // Stable addresses for GLU, including combine vertices.
    std::exception_ptr failure;
    GLenum error=0;
};
// Never unwind through GLU's C callbacks. DATA variants keep state per invocation
// rather than reproducing the original process-global scratch iterators.
void CALLBACK begin(GLenum mode,void* data) noexcept {
    auto& t=*static_cast<Tessellation*>(data);
    if(t.failure) return;
    try {t.mesh.primitives.push_back({mode,{}});} catch(...) {t.failure=std::current_exception();}
}
void CALLBACK vertex(void* vertex_data,void* data) noexcept {
    auto& t=*static_cast<Tessellation*>(data);
    if(t.failure) return;
    try {t.mesh.primitives.back().vertices.push_back(*static_cast<XYZ*>(vertex_data));}
    catch(...) {t.failure=std::current_exception();}
}
void CALLBACK combine(GLdouble coords[3],void*[4],GLfloat[4],void** output,void* data) noexcept {
    auto& t=*static_cast<Tessellation*>(data);
    *output=nullptr;
    if(t.failure) return;
    try {
        // tess_combine 495800 stores coordinates as float, ignoring weights.
        t.vertices.push_back({float(coords[0]),float(coords[1]),float(coords[2])});
        *output=&t.vertices.back();
    } catch(...) {t.failure=std::current_exception();}
}
void CALLBACK error(GLenum code,void* data) noexcept {
    auto& t=*static_cast<Tessellation*>(data);
    if(!t.error) t.error=code;
}
void CALLBACK end(void*) noexcept {}
}
PolygonMesh polygon_mesh(const scene::Container::Polygon& polygon) {
    if(polygon.has_animation) throw std::invalid_argument("animated polygon geometry is not implemented");
    Tessellation state;
    const auto priorities=spline_priorities(polygon);
    for(std::size_t i=0;i<polygon.splines.size();++i) {
        if(polygon.splines[i].points.size()>1)
            state.mesh.outlines.push_back(spline_contour(polygon.splines[i],priorities[i]));
    }
    std::unique_ptr<GLUtesselator,decltype(&gluDeleteTess)> tess(gluNewTess(),gluDeleteTess);
    if(!tess) throw std::bad_alloc();
    gluTessCallback(tess.get(),GLU_TESS_BEGIN_DATA,reinterpret_cast<void(CALLBACK*)()>(begin));
    gluTessCallback(tess.get(),GLU_TESS_VERTEX_DATA,reinterpret_cast<void(CALLBACK*)()>(vertex));
    gluTessCallback(tess.get(),GLU_TESS_COMBINE_DATA,reinterpret_cast<void(CALLBACK*)()>(combine));
    gluTessCallback(tess.get(),GLU_TESS_ERROR_DATA,reinterpret_cast<void(CALLBACK*)()>(error));
    gluTessCallback(tess.get(),GLU_TESS_END_DATA,reinterpret_cast<void(CALLBACK*)()>(end));
    // 495950 uses default winding, normal and tolerance, one polygon containing
    // all EPolygon spline contours. Preserve GLU's primitive grouping/order.
    gluTessBeginPolygon(tess.get(),&state);
    for(const auto& outline:state.mesh.outlines) {
        gluTessBeginContour(tess.get());
        for(auto p:outline) {
            state.vertices.push_back({p[0],p[1],0});
            GLdouble coords[3]{p[0],p[1],0};
            gluTessVertex(tess.get(),coords,&state.vertices.back());
        }
        gluTessEndContour(tess.get());
    }
    gluTessEndPolygon(tess.get());
    if(state.failure) std::rethrow_exception(state.failure);
    if(state.error) throw std::runtime_error("polygon tessellation failed: "+std::to_string(state.error));
    // geBaseObject::convert_to_geom 48DA20: clear outline subgeometry (V
    // layout), set constant +Z normal and copy every contour as LINE_LOOP.
    for(const auto& outline:state.mesh.outlines) {
        PolygonPrimitive primitive;primitive.mode=2;
        for(auto p:outline) primitive.vertices.push_back({p[0],p[1],0});
        state.mesh.outline_primitives.push_back(std::move(primitive));
    }
    return std::move(state.mesh);
}
}
