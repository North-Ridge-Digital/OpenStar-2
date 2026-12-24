#include "videlicet/geometry.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <bit>
#include <limits>

namespace videlicet::geometry {
std::vector<WireBatch> wire_batches(unsigned mode,std::size_t count) {
    if(mode>9) throw std::invalid_argument("unknown wire primitive");
    if(!count) return {};
    std::vector<WireBatch> batches;
    const auto sequential=[&](unsigned primitive,std::size_t first,std::size_t length) {
        WireBatch batch{primitive,{}};
        for(std::size_t i=0;i<length;++i) batch.indices.push_back(first+i);
        batches.push_back(std::move(batch));
    };
    if(mode<4 || mode==9) {sequential(mode==9?2:mode,0,count);return batches;}
    if(mode==4 || mode==7) {
        const std::size_t step=mode==4?3:4;
        if(count%step) throw std::invalid_argument("incomplete wire primitive");
        for(std::size_t i=0;i<count;i+=step) sequential(2,i,step);
    } else if(mode==5 || mode==6) {
        if(count<3) throw std::invalid_argument("short wire strip/fan");
        sequential(2,0,3);
        for(std::size_t i=3;i<count;++i)
            batches.push_back({3,{mode==5?i-2:0,i,i-1}});
    } else { // Original quad-strip path, including its initial 0,1,2,3 loop.
        if(count<4 || count%2) throw std::invalid_argument("short/odd wire quad strip");
        sequential(2,0,4);
        for(std::size_t i=4;i<count;i+=2) batches.push_back({3,{i-2,i,i+1,i-1}});
    }
    return batches;
}
std::int16_t pack_texture_coordinate(float value) {
    // GEOM_PLUGIN::evTexCoord 49E020: CVTTSD2SI followed by a word store.
    // Masked invalid conversion returns INT_MIN, whose low word is zero.
    const double truncated=std::trunc(double(value)*32767.0);
    if(!std::isfinite(truncated) || truncated<std::numeric_limits<std::int32_t>::min() ||
       truncated>std::numeric_limits<std::int32_t>::max()) return 0;
    const auto integer=static_cast<std::int32_t>(truncated);
    return std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(integer));
}
Mesh noggi(const std::map<std::string,float>& p) {
    const auto get=[&](const std::string& name,double fallback) {
        auto i=p.find(name);auto value=i==p.end()?fallback:double(i->second);
        if(!std::isfinite(value)) throw std::invalid_argument("nonfinite Noggi parameter: "+name);
        return value;
    };
    auto w=get("width",100),h=get("height",100);
    const std::array<double,4> bevel{get("bevel_0",10),get("bevel_1",10),get("bevel_2",10),get("bevel_3",10)};
    for(auto b:bevel) if(b<0 || b>10000) throw std::invalid_argument("unsupported Noggi bevel");
    const auto points=get("noEdgePoints",10);
    if(points<0 || points>100 || std::floor(points)!=points) throw std::invalid_argument("invalid Noggi edge count");
    const auto n=static_cast<unsigned>(points);
    // CNoggi constructor 100013D6..100013DF divides in x87, then stores
    // m_stretch as float. Keep later expressions wide until their own stores.
    const double stretch=float(get("stretch",10)/100.0);
    const auto ha=get("hAlignment",1),va=get("vAlignment",1),type=get("geomType",0);
    if(ha<0 || ha>2 || va<0 || va>2 || (type!=0 && type!=1)) throw std::invalid_argument("invalid Noggi mode");
    if(w<0 || h<0 || w>100000 || h>100000 || std::abs(stretch)>100)
        throw std::invalid_argument("invalid Noggi dimensions/shear");
    // 1000143A..10001498 compares each wide sum against the current stored
    // dimension, rounding only on assignment (not before the comparison).
    const auto expand=[](double& dimension,double sum) {
        if(dimension<sum) dimension=float(sum);
    };
    expand(w,bevel[0]+bevel[1]);expand(w,bevel[2]+bevel[3]);
    expand(h,bevel[0]+bevel[3]);expand(h,bevel[1]+bevel[2]);
    if(w==0 || h==0) return {};
    double ox=float(ha==0?w/2:ha==2?-w/2:0);
    const double oy=float(va==0?h/2:va==2?-h/2:0);
    // 100014C8 stores Y without popping x87; X uses the unrounded half-height.
    // The top-aligned branch likewise multiplies before its single X store.
    if(va==0) ox=float(ox+(h*0.5)*stretch);
    if(va==2) ox=float(ox-(h*0.5)*stretch);
    std::vector<Vertex> path;
    const auto vertex=[&](double x,double y) {
        const double unsheared=float(static_cast<long double>(x)-static_cast<long double>(stretch)*y);
        return Vertex{x,y,float(static_cast<long double>(unsheared)/w+0.5L),float(static_cast<long double>(y)/h+0.5L)};
    };
    const auto add=[&](double unsheared_x,double y) {
        const double x=float(unsheared_x+y*stretch);
        // 10001690 checks both the previous and first path point. The DLL
        // stores coordinates, differences, squared sum and sqrt as floats.
        const auto distinct=[&](const Vertex& other) {
            const float dx=float(x)-float(other.x),dy=float(y)-float(other.y);
            const float squared=float(double(dx)*dx+double(dy)*dy);
            return double(float(std::sqrt(double(squared))))>=0.001;
        };
        if(path.empty() || (distinct(path.back()) && distinct(path.front())))
            // 100029E7..10002A1B uses the unsheared stored X, not X-shear*Y
            // reconstructed from the already rounded path coordinate.
            path.push_back(Vertex{x,y,float(unsheared_x/w+0.5),float(y/h+0.5)});
    };
    const double half_width=float(w*0.5),half_height=float(h*0.5);
    const double angle_step=float((std::numbers::pi/2)/(n+1)); // 100044E0 / (n+1), float store
    // Original constants 10004508/10004500/100044F8/100044F0. The nonzero
    // bases are float-rounded radians held in doubles, not exact multiples of pi.
    constexpr std::array<double,4> angle_base{0,0x1.921fb6p0,0x1.921fb6p1,0x1.2d97c8p2};
    for(unsigned corner=0;corner<4;++corner) {
        const auto b=bevel[corner];
        const double cx=float((corner==0 || corner==3)?half_width-b:b-half_width);
        const double cy=float(corner<2?half_height-b:b-half_height);
        if(b==0) {add(cx,cy);continue;}
        for(unsigned i=0;i<n+2;++i) {
            const double angle=float(angle_base[corner]+i*angle_step);
            // 10002982..100029BF stores trig results and then the scaled
            // coordinates separately; a single final float cast loses that.
            const double cosine=float(std::cos(angle)),sine=float(std::sin(angle));
            const double x=float(cx+b*cosine),y=float(cy+b*sine);
            add(x,y);
        }
    }
    Mesh mesh;mesh.strip=type==1;
    if(mesh.strip) {
        const auto thickness=get("outlineWidth",1);
        if(thickness<0 || thickness>10000) throw std::invalid_argument("invalid Noggi outline width");
        for(std::size_t i=0;i<path.size();++i) {
            auto a=path[(i+path.size()-1)%path.size()],b=path[i],c=path[(i+1)%path.size()];
            // 1000267C..1000272F stores differences, squared length, sqrt
            // and normalized components independently as floats.
            const auto normal=[](const Vertex& from,const Vertex& to) {
                const double dx=float(to.x-from.x),dy=float(to.y-from.y);
                const float squared=float(static_cast<long double>(dx)*dx+
                                          static_cast<long double>(dy)*dy);
                const double length=float(std::sqrt(static_cast<long double>(squared)));
                if(length==0) throw std::invalid_argument("degenerate Noggi outline");
                return std::array<double,2>{float(dy/length),-float(dx/length)};
            };
            const auto n1=normal(a,b),n2=normal(b,c);
            // 10002778 stores the dot product before adding double 1; then
            // operator+ / operator* / operator+ each store float components.
            const double dot=float(static_cast<long double>(n1[0])*n2[0]+
                                   static_cast<long double>(n1[1])*n2[1]);
            const auto divisor=1+dot;
            if(divisor==0) throw std::invalid_argument("singular Noggi outline miter");
            const double factor=float(thickness/divisor);
            const double dx=float(double(float(n1[0]+n2[0]))*factor);
            const double dy=float(double(float(n1[1]+n2[1]))*factor);
            mesh.vertices.push_back(b);
            mesh.vertices.push_back(vertex(float(b.x+dx),float(b.y+dy)));
        }
        if(!mesh.vertices.empty()) {
            const auto a=mesh.vertices[0],b=mesh.vertices[1];
            mesh.vertices.push_back(a);mesh.vertices.push_back(b);
        }
    } else {
        if(get("doCrop",0)!=0) {
            const std::array<double,4> limits{get("crop_left",-50),get("crop_right",50),get("crop_bottom",-50),get("crop_top",50)};
            for(unsigned plane=0;plane<4 && !path.empty();++plane) {
                std::vector<Vertex> clipped;
                const auto value=[&](Vertex v){return plane<2?v.x:v.y;};
                const auto inside=[&](Vertex v){return plane%2?value(v)<=limits[plane]:value(v)>=limits[plane];};
                if(inside(path[0])) clipped.push_back(path[0]);
                for(std::size_t i=0;i<path.size();++i) {
                    const auto a=path[i],b=path[(i+1)%path.size()];
                    if(inside(a)!=inside(b)) {
                        // 100017E0 always receives inside first, outside second.
                        // Its strict crossing gate returns the outside endpoint
                        // unchanged when the inside point is on the crop plane.
                        const auto in=inside(a)?a:b,out=inside(a)?b:a;
                        auto hit=out;
                        if(value(in)!=limits[plane]) {
                            const long double delta=static_cast<long double>(limits[plane])-value(in);
                            const long double span=static_cast<long double>(value(out))-value(in);
                            if(plane<2) {
                                hit.x=limits[plane];
                                hit.y=float(delta*(static_cast<long double>(out.y)-in.y)/span+in.y);
                            } else {
                                hit.x=float(delta*(static_cast<long double>(out.x)-in.x)/span+in.x);
                                hit.y=limits[plane];
                            }
                        }
                        // 10001BCC/10001C8E suppress intersections equal to
                        // either endpoint. Retained vertices keep their UVs.
                        if((hit.x!=a.x || hit.y!=a.y) && (hit.x!=b.x || hit.y!=b.y)) {
                            // Unlike authored path UVs, crop UVs undo the shear,
                            // with a separate float store before division.
                            const double unsheared=float(static_cast<long double>(hit.x)-
                                                         static_cast<long double>(stretch)*hit.y);
                            hit.u=float(static_cast<long double>(unsheared)/w+0.5L);
                            hit.v=float(static_cast<long double>(hit.y)/h+0.5L);
                            clipped.push_back(hit);
                        }
                    }
                    if(inside(b) && i+1<path.size()) clipped.push_back(b);
                }
                path=std::move(clipped);
            }
        }
        // pluginNewGeom 10002820 draws any non-empty path (only m_pathLength == 0 gives the empty geometry).
        if(path.empty()) return {};
        double minx=path[0].x,maxx=minx,miny=path[0].y,maxy=miny;
        for(auto v:path) {minx=std::min(minx,v.x);maxx=std::max(maxx,v.x);miny=std::min(miny,v.y);maxy=std::max(maxy,v.y);}
        // calcMidPoint 100020A1..100020BD stores the bbox midpoint as float.
        mesh.vertices.push_back(vertex(float((minx+maxx)/2),float((miny+maxy)/2)));
        mesh.vertices.insert(mesh.vertices.end(),path.begin(),path.end());
        mesh.vertices.push_back(path.front());
    }
    // drawTriangles passes float XY to evVertex after adding alignment.
    for(auto& v:mesh.vertices) {v.x=float(v.x+ox);v.y=float(v.y+oy);}
    if(!mesh.strip) for(const auto& v:mesh.vertices)
        mesh.texcoords.push_back({pack_texture_coordinate(float(v.u)),pack_texture_coordinate(float(v.v))});
    // drawOutline 10002360 is separate from drawTriangles. In area mode it
    // uses the cropped path, without the fan center or repeated closing point.
    // Outline mode emits the expanded contour first, then optionally the
    // original contour with the authored direction (1000242F / 1000249C).
    const auto xy=[](const Vertex& v) {return std::array<float,2>{float(v.x),float(v.y)};};
    if(!mesh.vertices.empty()) {
        auto& outer=mesh.outlines.emplace_back();
        if(!mesh.strip) {
            for(std::size_t i=1;i+1<mesh.vertices.size();++i) outer.push_back(xy(mesh.vertices[i]));
        } else {
            const std::size_t count=mesh.vertices.size()/2-1;
            for(std::size_t i=0;i<count;++i) outer.push_back(xy(mesh.vertices[2*i+1]));
            const auto direction=get("innerOutline",0);
            if(direction==1 || direction==2) {
                auto& inner=mesh.outlines.emplace_back();
                for(std::size_t i=0;i<count;++i)
                    inner.push_back(xy(mesh.vertices[2*(direction==1?count-1-i:i)]));
            }
        }
    }
    return mesh;
}
}
