#include "videlicet/geometry.hpp"
#include <cmath>
#include <stdexcept>

namespace videlicet::geometry {
namespace {
template<std::size_t N>
std::array<float,N> mix(const std::array<float,N>& a,const std::array<float,N>& b,float t) {
    std::array<float,N> result{};
    for(std::size_t k=0;k<N;++k) result[k]=(1.0f-t)*a[k]+t*b[k];
    return result;
}
using Point=std::array<float,3>;
Point add(Point a,Point b) {for(unsigned k=0;k<3;++k) a[k]+=b[k];return a;}
Point subtract(Point a,Point b) {for(unsigned k=0;k<3;++k) a[k]-=b[k];return a;}
Point scale(Point a,float s) {for(auto& v:a) v*=s;return a;}
Point cross(Point a,Point b) {
    return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
}
double dot(Point a,Point b) {return double(a[0])*b[0]+double(a[1])*b[1]+double(a[2])*b[2];}
Point normalized(Point a) {
    const double length=std::sqrt(dot(a,a));
    if(length>0) for(auto& v:a) v=float(v/length);
    return a; // 10005210 leaves a zero-length vector unchanged.
}
// 100054B0: midpoint of closest points; exactly parallel lines use the
// midpoint of their supplied origins. Do not introduce an epsilon cutoff.
Point intersection(Point p,Point d,Point q,Point e) {
    const auto n=cross(d,e);const double squared=dot(n,n);
    if(squared==0) return scale(add(p,q),.5f);
    const float inverse=1.0f/float(squared);
    const auto delta=subtract(q,p);
    const auto triple=[](Point a,Point b,Point c) {
        return double(a[0])*b[1]*c[2]-double(a[0])*b[2]*c[1]+
            double(b[0])*c[1]*a[2]-double(a[1])*b[0]*c[2]+
            double(a[1])*b[2]*c[0]-double(c[0])*a[2]*b[1];
    };
    const auto a=add(p,scale(d,float(triple(delta,e,n)*inverse)));
    const auto b=add(q,scale(e,float(triple(delta,d,n)*inverse)));
    return a==b?a:scale(add(a,b),.5f);
}
}
// Nquad.evp 100023C0 (filled panel) and 10001320 (outline subdivision).
// Geometry owns its data. The serialized data_ptr is a foreign process address.
PolygonMesh nquad(const std::map<std::string,float>& parameters) {
    const auto get=[&](const char* name,float fallback) {
        const auto it=parameters.find(name);const float value=it==parameters.end()?fallback:it->second;
        if(!std::isfinite(value)) throw std::invalid_argument("nonfinite Nquad parameter: "+std::string(name));
        return value;
    };
    const auto integer=[&](const char* name,int fallback,int low,int high) {
        const float value=get(name,float(fallback));
        if(value<low || value>high || value!=std::floor(value))
            throw std::invalid_argument("invalid Nquad parameter: "+std::string(name));
        return int(value);
    };
    const int ii=integer("II",1,1,100),jj=integer("JJ",1,1,100);
    const int orientation=integer("orientation",0,0,1);
    const int cx=integer("centerX",0,0,2),cy=integer("centerY",0,0,2);
    const bool tile=integer("texCoord",0,0,1)==1;
    const bool border=get("isBorder",0)!=0;
    const float top=get("widthT",100)*.5f,bottom=get("widthL",100)*.5f;
    const float h=get("height",300)*.5f,d=get("depth",0)*.5f,s=get("shift",0)*.5f;
    const int transverse=orientation?cy:cx,longitudinal=orientation?cx:cy;
    float x=0,y=0,z=0,halfwidth=(bottom+top)*.5f;
    if(longitudinal==1) {x=s;y=h;z=d;halfwidth=bottom;}
    if(longitudinal==2) {x=-s;y=-h;z=-d;halfwidth=top;}
    if(transverse==1) x+=halfwidth;
    if(transverse==2) x-=halfwidth;
    using Point=std::array<float,3>;
    using UV=std::array<float,2>;
    // P00, P10, P11, P01; orientation also changes which width/depth is at each end.
    std::array<Point,4> corners;
    if(orientation) corners={Point{y-h,x-top+s,z+d},Point{y+h,x-s-bottom,z-d},
                            Point{y+h,x-s+bottom,z-d},Point{y-h,x+top+s,z+d}};
    else corners={Point{x-s-bottom,y-h,z-d},Point{x-s+bottom,y-h,z-d},
                  Point{x+s+top,y+h,z+d},Point{x+s-top,y+h,z+d}};
    std::array<UV,4> uv={UV{get("fTxU_00",0),get("fTxV_00",0)},
                         UV{get("fTxU_10",1),get("fTxV_10",0)},
                         UV{get("fTxU_11",1),get("fTxV_11",1)},
                         UV{get("fTxU_01",0),get("fTxV_01",1)}};
    const auto original=corners;const auto original_uv=uv;
    const auto crop=[&](const char* name,std::array<unsigned,2> ends,std::array<unsigned,2> opposite) {
        const float amount=get(name,0);
        // Native negative crops are ignored; over-100 values extrapolate.
        if(amount<=0) return;
        const float fraction=amount*.0099999998f;
        for(unsigned k=0;k<2;++k) {
            corners[ends[k]]=mix(original[ends[k]],original[opposite[k]],fraction);
            if(tile) uv[ends[k]]=mix(original_uv[ends[k]],original_uv[opposite[k]],fraction);
        }
    };
    if(orientation) {crop("cropH",{0,3},{1,2});crop("cropL",{1,2},{0,3});}
    else {crop("cropH",{2,3},{1,0});crop("cropL",{0,1},{3,2});}
    PolygonMesh mesh;
    // Native normal depends on height/depth, not shear, width or crop.
    const double length=std::sqrt(double(h)*h+double(d)*d);
    if(length==0) throw std::invalid_argument("degenerate Nquad height/depth normal");
    const Point normal=orientation?Point{float(d/length),0,float(h/length)}:
                                   Point{0,float(-d/length),float(h/length)};
    std::array<std::int16_t,3> packed{};
    for(unsigned k=0;k<3;++k) packed[k]=static_cast<std::int16_t>(normal[k]*32767.0);
    mesh.normal=packed;
    const auto emit=[](PolygonPrimitive& batch,const Point& p,const UV& t) {
        for(float value:p) if(!std::isfinite(value)) throw std::invalid_argument("nonfinite Nquad vertex");
        batch.vertices.push_back(p);
        batch.texcoords.push_back({pack_texture_coordinate(t[0]),pack_texture_coordinate(t[1])});
    };
    const auto extrusion_contours=[&] {
        // CContour::operator= 50C870 imports only X/Y, but tests closure in
        // source XYZ. Simple side walls discard source Z; DrawCaps 50F950
        // independently retains it. Keep both streams rather than flatten caps.
        for(const auto& contour:mesh.outline_primitives) {
            auto& xy=mesh.outlines.emplace_back();
            for(const auto& point:contour.vertices) xy.push_back({point[0],point[1]});
            if(!contour.vertices.empty() && contour.vertices.front()!=contour.vertices.back())
                xy.push_back(xy.front());
        }
    };
    if(border) {
        // evNewGeom("BorderH",2,false,true,false) discards the evNormal
        // calls from its vertex stream, unlike the filled panel path.
        mesh.normal.reset();
        // The native border grows OUTSIDE the cropped panel. Rotate corner
        // labels for Left-Right before computing the same three edge normals.
        std::array<Point,4> b;
        for(unsigned k=0;k<4;++k) b[k]=corners[(k+unsigned(orientation))%4];
        const float high=get("borderH",10),low=get("borderL",10);
        const auto nt=normalized(cross(normal,subtract(b[2],b[3])));
        const auto nr=normalized(cross(normal,subtract(b[1],b[2])));
        const auto nl=normalized(cross(normal,subtract(b[3],b[0])));
        const auto top0=add(b[3],scale(nt,high)),top1=add(b[2],scale(nt,high));
        const auto bottom0=add(b[0],scale(nt,-low));
        const auto right0=add(b[2],scale(nr,high)),right1=add(b[1],scale(nr,low));
        const auto left0=add(b[3],scale(nl,high)),left1=add(b[0],scale(nl,low));
        const auto dt=subtract(top1,top0),dr=subtract(right0,right1),dl=subtract(left0,left1);
        const std::array<Point,4> outer={intersection(bottom0,dt,left1,dl),
            intersection(bottom0,dt,right0,dr),intersection(top0,dt,right0,dr),intersection(top0,dt,left1,dl)};
        // Four clockwise patches. U allocates exactly one quarter to each
        // side regardless of its length; V is 0 at the panel and 1 outside.
        // Border UVs intentionally ignore the panel's custom UV settings.
        if(jj==1) {mesh.primitives.emplace_back();mesh.primitives.back().mode=5;}
        for(unsigned side=0;side<4;++side) {
            const unsigned a=3-side,b1=(a+3)%4;
            const float u0=float(side)*.25f,u1=float(side+1)*.25f;
            const auto vertex=[&](PolygonPrimitive& batch,float u,float v) {
                const auto inner=mix(b[a],b[b1],u),edge=mix(outer[a],outer[b1],u);
                emit(batch,mix(inner,edge,v),UV{u0+(u1-u0)*u,v});
            };
            if(jj==1) {
                // endpoint flags 1,1,1,3 concatenate one closed strip.
                auto& batch=mesh.primitives.back();
                for(int i=0;i<ii+(side==3?1:0);++i) {
                    const float u=float(i)/ii;vertex(batch,u,1);vertex(batch,u,0);
                }
            } else if(ii==1) {
                // 10001580 has a distinct one-column branch: a,b -> c,d.
                PolygonPrimitive batch;batch.mode=5;
                for(int j=0;j<=jj;++j) {
                    const float v=float(j)/jj;vertex(batch,0,v);vertex(batch,1,v);
                }
                mesh.primitives.push_back(std::move(batch));
            } else {
                for(int j=0;j<jj;++j) {
                    PolygonPrimitive batch;batch.mode=5;
                    for(int i=0;i<=ii;++i) {
                        const float u=float(i)/ii;
                        vertex(batch,u,float(j+1)/jj);vertex(batch,u,float(j)/jj);
                    }
                    mesh.primitives.push_back(std::move(batch));
                }
            }
        }
        // Two separate native contours, not a single outline across the hole.
        const auto edge=[&](PolygonPrimitive& contour,Point a,Point b1,float u0,float u1,float v) {
            for(int i=0;i<ii;++i) {
                const float t=float(i)/ii;
                emit(contour,mix(a,b1,t),UV{u0+(u1-u0)*t,v});
            }
        };
        PolygonPrimitive outside,inside;outside.mode=inside.mode=2;
        for(unsigned side=0;side<4;++side) {
            const unsigned a=(side+(orientation?3u:0u))%4,b1=(a+1)%4;
            const float u0=a==3?1.0f:float(3-a)*.25f,u1=float(3-b1)*.25f;
            edge(outside,outer[a],outer[b1],u0,u1,1);
            const unsigned c=(4-side)%4,d1=(c+3)%4;
            const float v0=c==3?0.0f:float(3-c)*.25f;
            edge(inside,b[c],b[d1],v0,v0+.25f,0);
        }
        mesh.outline_primitives.push_back(std::move(outside));
        mesh.outline_primitives.push_back(std::move(inside));
        extrusion_contours();
        return mesh;
    }
    if(ii==1 && jj==1) {
        PolygonPrimitive fan;fan.mode=6; // SDK evNewMesh(2), not GL_QUADS.
        for(unsigned k=0;k<4;++k) emit(fan,corners[k],uv[k]);
        mesh.primitives.push_back(std::move(fan));
    } else {
        for(int i=0;i<ii;++i) {
            const float u0=float(i)/ii,u1=float(i+1)/ii;
            const auto a=mix(corners[0],corners[1],u0),b=mix(corners[0],corners[1],u1);
            const auto c=mix(corners[3],corners[2],u0),d1=mix(corners[3],corners[2],u1);
            const auto ta=mix(uv[0],uv[1],u0),tb=mix(uv[0],uv[1],u1);
            const auto tc=mix(uv[3],uv[2],u0),td=mix(uv[3],uv[2],u1);
            PolygonPrimitive strip;strip.mode=5;
            for(int j=0;j<=jj;++j) {
                const float v=float(j)/jj;
                emit(strip,mix(a,c,v),mix(ta,tc,v));emit(strip,mix(b,d1,v),mix(tb,td,v));
            }
            mesh.primitives.push_back(std::move(strip));
        }
    }
    PolygonPrimitive outline;outline.mode=2;
    // Orientation 1 starts at P10. Each edge includes its start, excludes its end.
    for(unsigned side=0;side<4;++side) {
        const unsigned a=(side+unsigned(orientation))%4,b=(a+1)%4;
        const int steps=(a%2)?jj:ii;
        for(int i=0;i<steps;++i) {
            const float t=float(i)/steps;
            emit(outline,mix(corners[a],corners[b],t),mix(uv[a],uv[b],t));
        }
    }
    mesh.outline_primitives.push_back(std::move(outline));
    extrusion_contours();
    return mesh;
}
}
