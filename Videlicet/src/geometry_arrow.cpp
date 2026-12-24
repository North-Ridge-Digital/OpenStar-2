#include "videlicet/geometry.hpp"
#include <cmath>
#include <limits>
#include <stdexcept>

namespace videlicet::geometry {
// Shipped Arrow.cc, checked against Arrow.evp PLUGIN_NEW_GEOM 100011FF.
// Width/ArrowWidth are half widths. LOD is unused; no UV stream is registered.
PolygonMesh arrow(const std::map<std::string,float>& parameters) {
    const auto get=[&](const char* name,float fallback) {
        const auto it=parameters.find(name);const float value=it==parameters.end()?fallback:it->second;
        if(!std::isfinite(value)) throw std::invalid_argument("nonfinite Arrow parameter: "+std::string(name));
        return value;
    };
    const auto style=[&](const char* name) {
        const float value=get(name,1);
        if(value!=0 && value!=1) throw std::invalid_argument("unsupported Arrow endpoint style");
        return int(value);
    };
    using Point=std::array<float,3>;
    const Point p{get("Point1X",0),get("Point1Y",0),get("Point1Z",0)};
    const Point q{get("Point2X",100),get("Point2Y",0),get("Point2Z",0)};
    const float width=get("Width",5),head_width=get("ArrowWidth",15),requested=get("ArrowLength",25);
    const int s1=style("Style1"),s2=style("Style2");
    Point direction{q[0]-p[0],q[1]-p[1],q[2]-p[2]};
    const float dz=direction[2];
    const float length=std::sqrt(double(direction[0])*direction[0]+double(direction[1])*direction[1]+double(dz)*dz);
    if(!std::isfinite(length)) throw std::invalid_argument("nonfinite Arrow length");
    PolygonMesh mesh;mesh.normal=std::array<std::int16_t,3>{0,0,32767};
    if(length==0) return mesh;
    for(float& value:direction) value/=length;
    // Native XY normal is NOT renormalized after normalizing direction in 3D.
    const Point normal{-direction[1],direction[0],0};
    constexpr float fit=.82f;
    const float head=double(fit)*length<=double(requested)*2?float(length/2.0*fit):requested;
    // This check applies even when both ends are flat.
    if(head<=std::numeric_limits<float>::min()) return mesh;
    const float fraction=head/length;
    const Point a{float(p[0]+double(direction[0])*head),float(p[1]+double(direction[1])*head),float(p[2]+double(dz)*fraction)};
    const Point b{float(q[0]-double(direction[0])*head),float(q[1]-double(direction[1])*head),float(q[2]-double(dz)*fraction)};
    const auto offset=[&](Point point,float amount) {
        point[0]=float(point[0]+double(normal[0])*amount);
        point[1]=float(point[1]+double(normal[1])*amount);
        return point;
    };
    const auto strip=[&](std::vector<Point> vertices) {
        PolygonPrimitive primitive;primitive.mode=5;primitive.vertices=std::move(vertices);
        mesh.primitives.push_back(std::move(primitive));
    };
    if(s1) strip({p,offset(a,-head_width),offset(a,head_width)});
    const auto start=s1?a:p,end=s2?b:q;
    strip({offset(start,width),offset(start,-width),offset(end,width),offset(end,-width)});
    if(s2) strip({q,offset(b,head_width),offset(b,-head_width)});
    PolygonPrimitive outline;outline.mode=2;
    if(s1) outline.vertices={offset(a,width),offset(a,head_width),p,offset(a,-head_width),offset(a,-width)};
    else outline.vertices={offset(p,width),offset(p,-width)};
    if(s2) {
        for(const auto point:{offset(b,-width),offset(b,-head_width),q,offset(b,head_width),offset(b,width)})
            outline.vertices.push_back(point);
    } else {
        outline.vertices.push_back(offset(q,-width));outline.vertices.push_back(offset(q,width));
    }
    // 50C870: XY side contour with closure tested in full source XYZ.
    auto& xy=mesh.outlines.emplace_back();
    for(const auto& point:outline.vertices) xy.push_back({point[0],point[1]});
    if(outline.vertices.front()!=outline.vertices.back()) xy.push_back(xy.front());
    mesh.outline_primitives.push_back(std::move(outline));
    return mesh;
}
}
