#include "videlicet/geometry.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace videlicet::geometry {
// G:\viz\plugin\Src\Rectangle.cc: PlugInNewGeom, drawRect, drawCorner,
// _drawTriangleStrip and calcOutline. Preserve the original batch ordering.
PolygonMesh rectangle(const std::map<std::string,float>& parameters,unsigned lod,
                      const std::map<std::string,std::uint32_t>& colors) {
    const auto get=[&](const char* name,float fallback) {
        auto it=parameters.find(name);const float v=it==parameters.end()?fallback:it->second;
        if(!std::isfinite(v)) throw std::invalid_argument("nonfinite Rectangle parameter");
        return v;
    };
    if(lod>5) throw std::invalid_argument("invalid Rectangle LOD");
    const float tess=get("Tesselation",1),corners=get("corners",20),bevel=get("bevel",0);
    float w=get("width",100),h=get("height",100);
    if(tess!=std::floor(tess) || corners!=std::floor(corners))
        throw std::invalid_argument("non-integral Rectangle Tesselation/corners");
    // Registration ranges (Rectangle.evp PLUGIN_INIT 10001F00: Tesselation 1..100,
    // bevel 0..500, width/height 0..10000, corners 0..100; the SDK source's
    // 50/1000 are not the shipped build) are GUI hints only: Plugin::Load_Parameter
    // 606290 and Plugin::Set_Parameter 6078F0 store values unclamped, and
    // PlugInNewGeom (10002E60) only raises the step/corner counts to 1 and the
    // dimensions to 2*bevel.
    const bool colored=get("use_vertexcolors",0)!=0;
    const auto color=[&](const char* name) {
        const auto it=colors.find(name);const auto packed=it==colors.end()?0xffffffffu:it->second;
        std::array<std::uint8_t,4> rgba{};
        for(unsigned k=0;k<4;++k) rgba[k]=static_cast<std::uint8_t>(packed>>(8*k));
        return rgba;
    };
    const auto ul=color("upperleft"),ur=color("upperright"),ll=color("lowerleft"),lr=color("lowerright");
    constexpr float divisors[]{1,1.6f,2,2.6f,4,5.3f};
    // 10002FA1: cvtsi2ss, cvtss2sd, divsd by the widened float divisor, cvttsd2si:
    // the quotient is truncated in double (float division would round 80/1.6 up to 50).
    const int steps=std::max(1,int(double(tess)/double(divisors[lod])));
    const int arcs=bevel>0 && corners!=0?std::max(1,int(double(corners)/double(divisors[lod]))):1;
    w=std::max(w,bevel*2);h=std::max(h,bevel*2);
    PolygonMesh mesh;mesh.outlines.emplace_back();auto& outline=mesh.outlines.back();
    using Point=std::array<float,2>;
    const auto vertex=[&](PolygonPrimitive& batch,Point p) {
        batch.vertices.push_back({p[0],p[1],0});
        // normX/Y use double literals in the original before conversion to float.
        const float u=w?float((p[0]+w/2.0)/w):0, v=h?float((p[1]+h/2.0)/h):0;
        // 10001910: evTexCoord(float u, float v), packed by the SDK (no clamp in the plugin).
        batch.texcoords.push_back({pack_texture_coordinate(u),pack_texture_coordinate(v)});
        if(colored) {
            // pointColor 100014C0: each step adds the truncated delta to the byte,
            // byte + (int)(float(b - a) * f), not the SDK source's (uchar)(a + (b - a) * f);
            // the two differ by one level on falling gradients. The product is formed in double
            // (cvtss2sd, mulsd, cvttsd2si), so float(delta) * u is truncated unrounded.
            std::array<std::uint8_t,4> rgba{};
            for(unsigned k=0;k<4;++k) {
                const auto upper=static_cast<std::uint8_t>(ul[k]+int(double(float(int(ur[k])-int(ul[k])))*double(u)));
                const auto lower=static_cast<std::uint8_t>(ll[k]+int(double(float(int(lr[k])-int(ll[k])))*double(u)));
                rgba[k]=static_cast<std::uint8_t>(lower+int(double(float(int(upper)-int(lower)))*double(v)));
            }
            batch.colors.push_back(rgba);
        }
    };
    const auto strips=[&](const std::vector<Point>& points,int lines,int cols,std::size_t offset=0) {
        for(int y=0;y<lines;++y) {
            PolygonPrimitive batch;batch.mode=5;
            const auto base=offset+y*(cols+1);
            for(int x=cols;x>=0;--x) {vertex(batch,points[base+x]);vertex(batch,points[base+x+cols+1]);}
            mesh.primitives.push_back(std::move(batch));
        }
    };
    // drawRect 100026A0 / drawEdge 100010C0 (SSE2): the step is float((b - a) / steps) formed in double,
    // and each point float(i * step + base) is rounded once.
    const auto step=[&](float from,float to) {return float((double(to)-double(from))/double(float(steps)));};
    const auto at=[](int i,float d,float base) {return float(double(float(i))*double(d)+double(base));};
    const auto rect=[&](float left,float top,float right,float bottom) {
        std::vector<Point> points;
        const float dx=step(left,right),dy=step(bottom,top);
        for(int y=0;y<=steps;++y) for(int x=0;x<=steps;++x) points.push_back({at(x,dx,left),at(y,dy,bottom)});
        strips(points,steps,steps);
    };
    // Side numbers follow top, left, bottom, right traversal.
    const auto edge=[&](int side,float left,float top,float right,float bottom) {
        const float dx=step(left,right),dy=step(bottom,top);
        if(side==0) for(int i=steps;i>0;--i) outline.push_back({at(i,dx,left),top});
        if(side==1) for(int i=steps;i>0;--i) outline.push_back({left,at(i,dy,bottom)});
        if(side==2) for(int i=0;i<steps;++i) outline.push_back({at(i,dx,left),bottom});
        if(side==3) for(int i=0;i<steps;++i) outline.push_back({right,at(i,dy,bottom)});
    };
    // 10002F0E: half sizes float(w * 0.5), then the inner rectangle's sides as float(double - double).
    const float w2=float(double(w)*0.5),h2=float(double(h)*0.5);
    const float left=float(double(bevel)-double(w2)),right=float(double(w2)-double(bevel)),
                top=float(double(h2)-double(bevel)),bottom=float(double(bevel)-double(h2));
    // Rectangle.evp's M_PI is the float constant widened to double (10004540: 0x400921FB60000000).
    constexpr double pi_float=double(float(std::numbers::pi));
    const auto corner=[&](int which) {
        const Point center{which<2?left:right,(which==0 || which==3)?top:bottom};
        const float start=float((which+1)%4*(std::numbers::pi/2));
        // 10002983 / 100029E0: r = float(h * 0.5 - top) or float(h * 0.5 + bottom), in double.
        const float radius=(which==0 || which==3)?float(double(h)*0.5-double(top)):float(double(h)*0.5+double(bottom));
        std::vector<Point> points{center};
        for(int i=0;i<=arcs;++i) {
            const float angle=float(pi_float*float(i)/float(arcs)/2+start);
            // 10002A30 (x87, 53-bit precision control): _CIcos/_CIsin of the float angle stored as float, then
            // c * r / steps + center rounded once to float.
            const double c=float(std::cos(double(angle))),s=float(std::sin(double(angle)));
            points.push_back({float(c*radius/double(float(steps))+center[0]),float(s*radius/double(float(steps))+center[1])});
        }
        if(steps>1) {
            // Outer-to-inner rows, including the innermost row again. This is
            // deliberately not an independently retessellated rounded rectangle.
            for(int row=steps;row>=1;--row) {
                // 10002AE0 (SSE2 double): prad = float((j + 1) * r / steps); 10002BC0: float(c * prad + center).
                const float r=float(double(float(row))*double(radius)/double(float(steps)));
                for(int i=0;i<=arcs;++i) {
                    const float angle=float(pi_float*float(i)/float(arcs)/2+start);
                    const double c=float(std::cos(double(angle))),s=float(std::sin(double(angle)));
                    points.push_back({float(c*r+center[0]),float(s*r+center[1])});
                }
            }
        }
        PolygonPrimitive fan;fan.mode=6;
        for(int i=0;i<arcs+2;++i) vertex(fan,points[i]);
        mesh.primitives.push_back(std::move(fan));
        if(steps>1) strips(points,steps-1,arcs,arcs+2);
        const int offset=steps>1?arcs+2:1;
        for(int i=0;i<arcs;++i) outline.push_back(points[offset+i]);
    };
    if(left<0 && top>0) rect(left,top,right,bottom);
    if(bevel>0) {
        if(left<0) {rect(left,h/2,right,top);edge(0,left,h/2,right,top);} corner(0);
        if(top>0) {rect(-w/2,top,left,bottom);edge(1,-w/2,top,left,bottom);} corner(1);
        if(left<0) {rect(left,bottom,right,-h/2);edge(2,left,bottom,right,-h/2);} corner(2);
        if(top>0) {rect(right,top,w/2,bottom);edge(3,right,top,w/2,bottom);} corner(3);
    } else for(int side=0;side<4;++side) edge(side,-w/2,h/2,w/2,-h/2);
    PolygonPrimitive contour;contour.mode=2;
    for(const auto& p:outline) vertex(contour,p); // drawOutline uses the same norm/color functions.
    mesh.outline_primitives.push_back(std::move(contour));
    return mesh;
}
}
