#include "videlicet/geometry.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace videlicet::geometry {
namespace {
struct P{float x=0,y=0;};
P operator-(P a,P b){return{a.x-b.x,a.y-b.y};}
P operator+(P a,P b){return{a.x+b.x,a.y+b.y};}
P operator*(P a,float s){return{a.x*s,a.y*s};}
bool is_eq(P a,P b){return a.x-b.x<.010f&&a.x-b.x>-.010f&&a.y-b.y<.010f&&a.y-b.y>-.010f;}
// evVertex3D::normalize/rotR90 as linked into Graph.evp. normalize 10007736:
// length 1000AB60 = sqrt((float)(x*x) + y*y + z*z) stored as float (dot product
// 1000AB80 keeps x*x as a float, the rest in x87), then each component divided by
// it unless the length is <= 0 (zero length leaves the vector unchanged).
// The 2D ribbon keeps its double-precision length (the audit matched the 2D path;
// the float length is used where the 3D path's normals need it).
P normalize(P v) {
    const double len=std::sqrt(double(v.x)*v.x+double(v.y)*v.y);
    return len==0?v:P{float(v.x/len),float(v.y/len)};
}
P normalize_ev(P v) {
    const float xx=float(double(v.x)*v.x);
    const float dot=float(double(v.y)*v.y+xx);
    const float len=float(std::sqrt(double(dot)));
    if(!(len>0)) return v;
    return P{float(double(v.x)/len),float(double(v.y)/len)};
}
// rotR90 10002CC6 'Z': (x, y) -> (-y, x).
P rot_r90(P v) {return{-v.y,v.x};}
std::array<std::int16_t,3> pack_normal(float x,float y,float z) {
    return {static_cast<std::int16_t>(x*32767.0),static_cast<std::int16_t>(y*32767.0),static_cast<std::int16_t>(z*32767.0)};
}
// CGraph::Intersect, verbatim.
bool intersect_lines(P n1,P n2,P m1,P m2,P& out) {
    const double a1=double(n2.y)-n1.y,b1=double(n1.x)-n2.x,c1=double(n2.x)*n1.y-double(n1.x)*n2.y;
    double sgn1=a1*m1.x+b1*m1.y+c1,sgn2=a1*m2.x+b1*m2.y+c1;
    if(sgn1==0&&sgn2==0) return false;
    const double a2=double(m2.y)-m1.y,b2=double(m1.x)-m2.x,c2=double(m2.x)*m1.y-double(m1.x)*m2.y;
    sgn1=a2*n1.x+b2*n1.y+c2;sgn2=a2*n2.x+b2*n2.y+c2;
    if(sgn1==0&&sgn2==0) return false;
    const double denom=a1*b2-a2*b1;
    if(denom==0) return false;
    out={float((b1*c2-b2*c1)/denom),float((a2*c1-a1*c2)/denom)};
    return true;
}
// A point reference is either a real index into the 50-slot control-point
// array, or (only ever for the very first segment's synthetic predecessor)
// a standalone value -- mirrors the original's evVertex2D* that could point
// either into m_data.evVertex2Ds or at a local stack variable.
struct Ref{bool synthetic=false;int idx=0;P value{};
    P get(const std::array<P,50>& v) const {return synthetic?value:v[std::size_t(idx)];}
};
std::array<std::uint8_t,4> rgba_of(std::uint32_t packed) {
    std::array<std::uint8_t,4> c{};
    for(unsigned k=0;k<4;++k) c[k]=static_cast<std::uint8_t>(packed>>(8*k));
    return c;
}
std::array<std::int16_t,2> pack_uv(float u,float v) {
    return {static_cast<std::int16_t>(u*32767.0f),static_cast<std::int16_t>(v*32767.0f)};
}
}

// G:\viz\plugin\Src\Graph.cc: a mitered 2D line/ribbon through up to 50
// (X,Y) control points. width/height are registered but never read by
// PLUGIN_NEW_GEOM (CGraph never touches m_data.fWidth/fHeight) -- preserved
// as dead parameters here too, not used. color follows this codebase's
// packed byte order (byte0=R,1=G,2=B,3=A); unlike Fade_Rectangle, Graph's
// alpha byte is used as-is (evColor sets the whole RGBA; there is no
// separate per-vertex fade).
//
// "3d" (DrawSegment 10001D9E, equal to Graph.cc's SUPPORT_3D branch): after each
// front strip, the last segment adds its right cap, the first real segment its left
// cap, every segment a bottom and a top strip down to z = -depth, and "backside" a
// back strip with normal (0,0,-1). These strips call no evTexCoord/evColor: the host
// repeats the sticky current values (the front strip's last texcoord (0,1) and the
// line colour), see GEOM_PLUGIN::evTexCoord 49E020 in docs/PLUGIN_SDK_AUDIT.md.
PolygonMesh graph(const std::map<std::string,float>& parameters,std::uint32_t color) {
    const auto get=[&](const char* name,float fallback) {
        const auto it=parameters.find(name);const float v=it==parameters.end()?fallback:it->second;
        if(!std::isfinite(v)) throw std::invalid_argument("nonfinite Graph parameter: "+std::string(name));
        return v;
    };
    const float line_start=get("startX",0),line_end=get("endX",100);
    const float line_width=get("lineWidth",3);
    const bool interpolate=get("StartEndInterpol",1)!=0;
    const bool is_3d=get("3d",0)!=0;
    const float depth=get("depth",1);
    const bool backside=get("backside",1)!=0;
    const bool use_vertex_color=get("use_vertexcolor",0)!=0;
    std::array<P,50> vtx{};
    for(int i=0;i<50;++i) {
        const std::string xk="X"+std::to_string(i),yk="Y"+std::to_string(i);
        vtx[std::size_t(i)]={get(xk.c_str(),0),get(yk.c_str(),0)};
    }
    PolygonMesh mesh;
    mesh.normal=std::array<std::int16_t,3>{0,0,32767};
    if(line_start>=line_end) return mesh; // InitDraw's SHOW_SIZE_0-less early-out.

    // InitDraw: locate [index_first,index_last] within the control-point
    // array (stopping at the first NOT_SET==(0,0) pair, which marks unused
    // trailing slots), then interpolate or clamp the endpoints to exactly
    // line_start/line_end, optionally keeping a neighbor index (aux0/aux1)
    // for a smoothly-interpolated first/last segment.
    std::optional<int> aux0,aux1;
    float first_factor=1,last_factor=1;
    int index_first=0,i=0;
    for(;i<50;++i) {
        if(vtx[std::size_t(i)].x==0 && vtx[std::size_t(i)].y==0 &&
           i<49 && vtx[std::size_t(i+1)].x==0 && vtx[std::size_t(i+1)].y==0) break;
        if(vtx[std::size_t(i)].x<line_start) ++index_first;
        if(vtx[std::size_t(i)].x>line_end) break;
    }
    int index_last=i-1;
    if(index_first && vtx[std::size_t(index_first)].x!=line_start &&
       vtx[std::size_t(index_first)].x>vtx[std::size_t(index_first-1)].x) {
        --index_first;
        const P p1=vtx[std::size_t(index_first)],p2=vtx[std::size_t(index_first+1)];
        first_factor=(line_start-p1.x)/(p2.x-p1.x);
        if(interpolate) {
            if(index_first>0) aux0=index_first-1;
        } else {
            vtx[std::size_t(index_first)].y=p2.y-((p2.x-line_start)/(p2.x-p1.x))*(p2.y-p1.y);
            vtx[std::size_t(index_first)].x=line_start;
        }
    } else if(interpolate && index_first>0) {
        aux0=index_first-1;
    }
    if(index_last<49 && vtx[std::size_t(index_last)].x!=line_end &&
       vtx[std::size_t(index_last)].x<vtx[std::size_t(index_last+1)].x) {
        ++index_last;
        const P p1=vtx[std::size_t(index_last-1)],p2=vtx[std::size_t(index_last)];
        if(interpolate) {
            last_factor=(p2.x-line_end)/(p2.x-p1.x);
            if(index_last+1<50 && (vtx[std::size_t(index_last+1)].x!=0 || vtx[std::size_t(index_last+1)].y!=0))
                aux1=index_last+1;
            if(index_first+1==index_last && first_factor<1.0f) {
                const P tmp=(p1-p2)*(1.0f-first_factor)+p2;
                last_factor=(p2.x-line_end)/(p2.x-tmp.x);
            }
        } else {
            vtx[std::size_t(index_last)].y=p2.y-((p2.x-line_end)/(p2.x-p1.x))*(p2.y-p1.y);
            vtx[std::size_t(index_last)].x=line_end;
        }
    } else if(interpolate && index_last+1<50 &&
              (vtx[std::size_t(index_last+1)].x!=0 || vtx[std::size_t(index_last+1)].y!=0)) {
        aux1=index_last+1;
    }
    if(index_last-index_first<=0) return mesh; // InitDraw returned false: nothing to draw.

    // CalcSegmentStart: seed ptSegment[1]/[3] from the first two points of
    // (aux0,aux0+1) when available and interpolating, else
    // (index_first,index_first+1) -- always two REAL, adjacent points,
    // unlike 'cur' below which may start from a synthetic point.
    const int start_base=(aux0 && interpolate)?*aux0:index_first;
    P seg[4];
    {
        P v=normalize(vtx[std::size_t(start_base+1)]-vtx[std::size_t(start_base)]);
        v=rot_r90(v)*(line_width/2.0f);
        const P prev_pt=vtx[std::size_t(start_base)];
        seg[1]=prev_pt+v;seg[3]=prev_pt-v;
    }

    const P prev_first=vtx[std::size_t(index_first)]-vtx[std::size_t(index_first+1)];
    Ref prev{},cur,next;
    cur=(aux0 && interpolate)?Ref{false,*aux0,{}}:Ref{true,0,prev_first};
    next=Ref{false,index_first,{}};

    // CalcSegment's bool return is dropped: it is false only when cur/prev
    // are null pointers, which this port's Ref never is (prev/cur are always
    // reassigned from a real-or-synthetic value before use), so the
    // original's "if (CalcSegment(...)) draw" guard is always true here.
    const auto calc_segment=[&](Ref prev_ref,Ref cur_ref,std::optional<Ref> next_ref,P out[4]) {
        const P cur_p=cur_ref.get(vtx),prev_p=prev_ref.get(vtx);
        if(!next_ref) {
            P v=normalize(P{cur_p.x-prev_p.x,cur_p.y-prev_p.y});
            v=rot_r90(v)*(line_width/2.0f);
            const P next_top=cur_p+v,next_bot=cur_p-v;
            out[0]=out[1];out[2]=out[3];
            out[1]=next_top;out[3]=next_bot;
            return;
        }
        const P next_p=next_ref->get(vtx);
        P v=normalize(P{next_p.x-cur_p.x,next_p.y-cur_p.y});
        v=rot_r90(v)*(line_width/2.0f);
        const P cur_top=cur_p+v,next_top=next_p+v,cur_bot=cur_p-v,next_bot=next_p-v;
        v=normalize(P{cur_p.x-prev_p.x,cur_p.y-prev_p.y});
        v=rot_r90(v)*(line_width/2.0f);
        const P prev_top=cur_p+v,prev_bot=cur_p-v;
        out[0]=out[1];out[2]=out[3];
        if(is_eq(prev_top,out[1])||is_eq(cur_top,next_top)||!intersect_lines(out[1],prev_top,cur_top,next_top,out[1]))
            out[1]=prev_top;
        if(is_eq(prev_bot,out[3])||is_eq(cur_bot,next_bot)||!intersect_lines(out[3],prev_bot,cur_bot,next_bot,out[3]))
            out[3]=prev_bot;
    };
    const auto correct_segment=[&](P s[4],bool is_first) {
        if(!interpolate) return;
        if(is_first && first_factor<1.0f) {
            s[0]=s[0]+(s[1]-s[0])*first_factor;
            s[2]=s[2]+(s[3]-s[2])*first_factor;
        } else if(!is_first && last_factor<1.0f) {
            s[1]=s[1]-(s[1]-s[0])*last_factor;
            s[3]=s[3]-(s[3]-s[2])*last_factor;
        }
    };
    const auto rgba=rgba_of(color);
    const auto emit_front_strip=[&](const P s[4]) {
        PolygonPrimitive strip;strip.mode=5; // EV_TRIANGLE_STRIP.
        const std::array<P,4> order={s[1],s[0],s[3],s[2]};
        const std::array<std::array<float,2>,4> uv={{{1,0},{0,0},{1,1},{0,1}}};
        for(int k=0;k<4;++k) {
            strip.vertices.push_back({order[k].x,order[k].y,0});
            strip.texcoords.push_back(pack_uv(uv[k][0],uv[k][1]));
            if(use_vertex_color) strip.colors.push_back(rgba);
        }
        if(is_3d) strip.normal=pack_normal(0,0,1); // evNormal(0,0,1) of every front strip
        mesh.primitives.push_back(std::move(strip));
    };
    // 10001D9E's 3D strips: vertices (point, z) with the sticky texcoord/colour.
    const auto emit_side=[&](P normal_xy,float nz,std::initializer_list<std::pair<P,float>> points) {
        PolygonPrimitive strip;strip.mode=5;
        strip.normal=pack_normal(normal_xy.x,normal_xy.y,nz);
        for(const auto& [p,z]:points) {
            strip.vertices.push_back({p.x,p.y,z});
            strip.texcoords.push_back(pack_uv(0,1));
            if(use_vertex_color) strip.colors.push_back(rgba);
        }
        mesh.primitives.push_back(std::move(strip));
    };
    const auto emit_3d=[&](const P s[4],bool first,bool last) {
        const float d=-depth;
        if(last) { // right: n = rotR90(normalize(s3 - s1))
            const P n=rot_r90(normalize_ev(s[3]-s[1]));
            emit_side(n,0,{{s[1],0},{s[3],0},{s[1],d},{s[3],d}});
        }
        if(first) { // left: n = rotR90(normalize(s0 - s2))
            const P n=rot_r90(normalize_ev(s[0]-s[2]));
            emit_side(n,0,{{s[2],0},{s[0],0},{s[2],d},{s[0],d}});
        }
        // segment normal: normalize(rotR90(s0 - s1)); bottom +n, top -n
        const P n=normalize_ev(rot_r90(s[0]-s[1]));
        emit_side(n,0,{{s[3],0},{s[2],0},{s[3],d},{s[2],d}});
        emit_side(P{-n.x,-n.y},0,{{s[0],0},{s[1],0},{s[0],d},{s[1],d}});
        if(backside) emit_side(P{0,0},-1,{{s[0],d},{s[1],d},{s[2],d},{s[3],d}});
    };

    for(int idx=index_first;idx<=index_last;++idx) {
        prev=cur;cur=next;
        std::optional<Ref> next_opt;
        if(idx<index_last) {next=Ref{false,idx+1,{}};next_opt=next;}
        else if(aux1) {next=Ref{false,*aux1,{}};next_opt=next;}
        else {next_opt=std::nullopt;}
        calc_segment(prev,cur,next_opt,seg);
        if(idx==index_first && aux0) continue;
        if(idx==index_first+1) correct_segment(seg,true);
        if(idx==index_last) correct_segment(seg,false);
        emit_front_strip(seg);
        if(is_3d) emit_3d(seg,idx==index_first+1,idx==index_last);
    }
    return mesh;
}
}
