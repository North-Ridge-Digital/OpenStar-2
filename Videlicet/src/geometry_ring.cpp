#include "videlicet/geometry.hpp"
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace videlicet::geometry {
PolygonMesh circle(const std::map<std::string,float>& parameters,unsigned lod) {
    const auto i=parameters.find("corners");const float corners=i==parameters.end()?80:i->second;
    if(lod>5 || !std::isfinite(corners) || std::floor(corners)!=corners)
        throw std::invalid_argument("unsupported Circle corners/LOD");
    // Circle.evp PLUGIN_NEW_GEOM 1000102E: (__int64)((double)corners / div[LOD]), at least 3.
    // The 3..300 registration range is a GUI hint (Plugin::Load_Parameter 606290 does not clamp).
    const float divisors[]{1,1.6f,2,2.6f,4,5.3f};
    int steps=int(double(corners)/double(divisors[lod]));if(steps<3) steps=3;
    PolygonMesh mesh;mesh.primitives.emplace_back();mesh.outlines.emplace_back();
    auto& fan=mesh.primitives.back();fan.mode=6;
    fan.vertices.push_back({0,0,0});fan.texcoords.push_back({16383,16383});
    for(int n=0;n<=steps;++n) {
        // 10001118: n * 2pi / steps on the x87 stack, stored as float; cos/sin (CRT, 53-bit precision control) of that
        // float are used unrounded: the float helpers 10001292/100012AA return ST0, so only the products are rounded.
        const float angle=float(double(n)*(2*std::numbers::pi)/double(steps));
        const double c=std::cos(double(angle)),s=std::sin(double(angle));
        fan.vertices.push_back({float(c*50.0),float(s*50.0),0});
        const float u=float(c*0.5+0.5),v=float(s*0.5+0.5);
        fan.texcoords.push_back({static_cast<std::int16_t>(u*32767.0),static_cast<std::int16_t>(v*32767.0)});
        if(n<steps) mesh.outlines.back().push_back({fan.vertices.back()[0],fan.vertices.back()[1]});
    }
    PolygonPrimitive contour;contour.mode=2;
    for(int n=0;n<steps;++n) {
        contour.vertices.push_back(fan.vertices[n+1]);
        contour.texcoords.push_back(fan.texcoords[n+1]);
    }
    mesh.outline_primitives.push_back(std::move(contour));
    return mesh;
}
PolygonMesh ring(const std::map<std::string,float>& p,unsigned lod) {
    const auto get=[&](const char* name,float fallback) {
        const auto i=p.find(name);const float v=i==p.end()?fallback:i->second;
        if(!std::isfinite(v)) throw std::invalid_argument("nonfinite Ring parameter");
        return v;
    };
    const float corners=get("corners",150),outer=get("OuterRadius",50),angle=get("Angle",360);
    float inner=get("InnerRadius",25),rotation=get("Rotation",360);
    // Registration ranges (Ring.evp PLUGIN_INIT) are GUI hints: Plugin::Load_Parameter 606290
    // and Set_Parameter 6078F0 store values unclamped, and PLUGIN_NEW_GEOM 100010E5 only
    // returns early on a zero outer radius or angle.
    if(lod>5 || std::floor(corners)!=corners)
        throw std::invalid_argument("unsupported Ring parameters/LOD");
    PolygonMesh mesh;
    if(outer==0 || angle==0) return mesh;
    const float divisor[6]{1,1.6f,2,2.6f,4,5.3f};
    // 100010E5: both quotients are truncated from double.
    int steps=angle==360?int(corners):angle>0?int(double(corners)/(360.0/angle)):0;
    rotation-=int(rotation/360.0)*360.0;
    steps=int(double(steps)/double(divisor[lod]));if(steps<3) steps=3;
    if(inner>outer) inner=outer;
    if(inner<0) inner=0;
    const float end=(2*std::numbers::pi)/(360.0/angle);
    const float start=rotation==0?0:float((2*std::numbers::pi)/(360.0/rotation));
    std::vector<std::array<float,2>> outside,inside;
    for(int i=0;i<=steps;++i) {
        // 100012BC: i * end / steps + pi/2 + start on the x87 stack (53-bit precision control), stored as float;
        // the cos/sin table (10001769 / 10001781) holds floats.
        const float theta=float(double(i)*double(end)/double(steps)+(std::numbers::pi/2)+double(start));
        const float c=float(std::cos(double(theta))),s=float(std::sin(double(theta)));  // CRT double cos/sin, not cosf
        outside.push_back({-c*outer,s*outer});inside.push_back({-c*inner,s*inner});
    }
    PolygonPrimitive primitive;primitive.mode=inner==0?6:5;
    const auto vertex=[&](auto v) {primitive.vertices.push_back({v[0],v[1],0});};
    if(inner==0 && angle!=360) primitive.vertices.push_back({0,0,0});
    for(int i=steps;i>=0;--i) {
        if(inner!=0) vertex(inside[i]);
        vertex(outside[i]);
    }
    mesh.primitives.push_back(std::move(primitive));
    mesh.outlines.emplace_back();
    const int omit=angle==360?1:0;
    if(inner==0 && angle!=360) mesh.outlines.back().push_back({0,0});
    for(int i=steps-omit;i>=0;--i) mesh.outlines.back().push_back(outside[i]);
    if(inner!=0) {
        if(angle==360) mesh.outlines.emplace_back();
        for(int i=0;i<=steps-omit;++i) mesh.outlines.back().push_back(inside[i]);
    }
    // Ring.cc evNewGeom(...,true,false,false): even its evTexCoord calls
    // cannot add UVs to the normal-only vertex layout selected by 49DF80.
    for(const auto& outline:mesh.outlines) {
        PolygonPrimitive contour;contour.mode=2;
        for(const auto& p:outline) contour.vertices.push_back({p[0],p[1],0});
        mesh.outline_primitives.push_back(std::move(contour));
    }
    return mesh;
}
}
