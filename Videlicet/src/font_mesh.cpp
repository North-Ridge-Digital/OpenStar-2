#define NOMINMAX
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include "videlicet/font.hpp"
#include <cmath>
#include <deque>
#include <exception>
#include <memory>
#include <stdexcept>

namespace videlicet::render {
namespace {
using TessCallback=void (CALLBACK*)();
struct TessState {
    std::deque<std::array<float,3>> vertices;
    std::vector<FontPrimitive> primitives;
    std::exception_ptr exception;
    GLenum error=0;
};
// Never unwind C++ exceptions through GLU's C callbacks.
template<class F> void guarded(TessState& state,F action) noexcept {
    if(state.exception) return;
    try {action();} catch(...) {state.exception=std::current_exception();}
}
void CALLBACK begin(GLenum mode,void* context) noexcept {
    auto& state=*static_cast<TessState*>(context);
    guarded(state,[&] {
        if(mode!=GL_TRIANGLES && mode!=GL_TRIANGLE_STRIP && mode!=GL_TRIANGLE_FAN)
            throw std::runtime_error("unexpected font tessellation primitive");
        state.primitives.push_back({mode,{}});
    });
}
void CALLBACK vertex(void* data,void* context) noexcept {
    auto& state=*static_cast<TessState*>(context);
    guarded(state,[&] {
        if(!data || state.primitives.empty()) throw std::runtime_error("invalid font tessellation vertex");
        state.primitives.back().vertices.push_back(*static_cast<std::array<float,3>*>(data));
    });
}
void CALLBACK combine(GLdouble coords[3],void* [4],GLfloat [4],void** result,void* context) noexcept {
    *result=nullptr;
    auto& state=*static_cast<TessState*>(context);
    guarded(state,[&] {
        state.vertices.push_back({float(coords[0]),float(coords[1]),float(coords[2])});
        *result=&state.vertices.back();
    });
}
void CALLBACK error(GLenum code,void* context) noexcept {
    static_cast<TessState*>(context)->error=code;
}
}
std::vector<FontPrimitive> tessellate_font_outlines(const std::vector<FontOutline>& outlines) {
    TessState state;
    // geBaseObject::tesselate_outline 495950 leaves GLU properties at defaults.
    std::unique_ptr<GLUtesselator,decltype(&gluDeleteTess)> tess(gluNewTess(),gluDeleteTess);
    if(!tess) throw std::runtime_error("cannot allocate font tessellator");
    gluTessCallback(tess.get(),GLU_TESS_BEGIN_DATA,reinterpret_cast<TessCallback>(begin));
    gluTessCallback(tess.get(),GLU_TESS_VERTEX_DATA,reinterpret_cast<TessCallback>(vertex));
    gluTessCallback(tess.get(),GLU_TESS_COMBINE_DATA,reinterpret_cast<TessCallback>(combine));
    gluTessCallback(tess.get(),GLU_TESS_ERROR_DATA,reinterpret_cast<TessCallback>(error));
    gluTessBeginPolygon(tess.get(),&state);
    for(const auto& outline:outlines) {
        gluTessBeginContour(tess.get());
        for(const auto& p:outline) {
            if(!std::isfinite(p[0]) || !std::isfinite(p[1])) throw std::runtime_error("nonfinite font outline vertex");
            state.vertices.push_back({p[0],p[1],0});
            GLdouble coords[]{p[0],p[1],0};
            gluTessVertex(tess.get(),coords,&state.vertices.back());
        }
        gluTessEndContour(tess.get());
    }
    gluTessEndPolygon(tess.get());
    if(state.exception) std::rethrow_exception(state.exception);
    if(state.error) throw std::runtime_error("font tessellation error "+std::to_string(state.error));
    return std::move(state.primitives);
}
std::vector<FontPrimitive> font_glyph_mesh(const FontGlyph& glyph,float tolerance) {
    std::vector<FontOutline> outlines;
    for(const auto& contour:glyph.contours) outlines.push_back(flatten_font_contour(contour,tolerance));
    return tessellate_font_outlines(outlines);
}
}
