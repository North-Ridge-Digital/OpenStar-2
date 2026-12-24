#include "videlicet/geometry.hpp"
#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <numbers>
#include <limits>

namespace videlicet::geometry {
std::vector<ShadedPolygonPrimitive> polygon_extrusion_mesh(const PolygonMesh& flat,const scene::Container::Extrusion& e) {
    if(e.expert_mode) throw std::invalid_argument("expert polygon extrusion pending");
    if(e.simple.closed) throw std::invalid_argument("closed polygon extrusion assembly pending");
    if(!std::isfinite(e.shading_angle)) throw std::invalid_argument("nonfinite extrusion shading angle");
    const auto path=extrusion_profile_path(extrusion_sample_path(e.simple),extrusion_bevel_profile(e));
    const float radians=std::min(e.shading_angle,89.999901f)*(std::numbers::pi/180.0);
    const float cosine=std::cos(double(radians)),threshold=1.0-cosine;
    std::vector<ShadedPolygonPrimitive> result;
    const auto append=[&](PolygonPrimitive primitive,const std::vector<std::array<float,3>>& normals) {
        ShadedPolygonPrimitive batch;batch.primitive=std::move(primitive);
        for(auto normal:normals) {
            std::array<std::int16_t,3> packed{};
            for(unsigned k=0;k<3;++k) {
                if(!std::isfinite(normal[k]) || std::abs(normal[k])>1.00001f)
                    throw std::runtime_error("invalid extrusion normal");
                packed[k]=static_cast<std::int16_t>(normal[k]*32767.0);
            }
            batch.normals.push_back(packed);
        }
        result.push_back(std::move(batch));
    };
    for(auto cap:extrusion_caps(flat.primitives,path,true,false))
        append(cap.primitive,std::vector<std::array<float,3>>(cap.primitive.vertices.size(),cap.normal));
    for(const auto& outline:flat.outlines) {
        auto sides=extrusion_side_faces(extrusion_contour(outline,threshold),path);
        const auto normals=extrusion_shade(sides,threshold);
        for(std::size_t i=0;i<sides.size();++i) append(std::move(sides[i]),normals[i]);
    }
    for(auto cap:extrusion_caps(flat.primitives,path,false,e.backface))
        append(cap.primitive,std::vector<std::array<float,3>>(cap.primitive.vertices.size(),cap.normal));
    return result;
}
namespace {
using XYZ=std::array<float,3>;
XYZ difference(XYZ a,XYZ b) {return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
float vector_length(XYZ v) {
    const float square=double(v[0])*v[0]+double(v[1])*v[1]+double(v[2])*v[2];
    return float(std::sqrt(double(square)));
}
void finite_vertex(XYZ v) {
    for(float x:v) if(!std::isfinite(x)) throw std::invalid_argument("nonfinite extrusion shading vertex");
}
}
std::array<float,3> extrusion_normal(XYZ a,XYZ b,XYZ c) {
    finite_vertex(a);finite_vertex(b);finite_vertex(c);
    const auto u=difference(a,b),v=difference(c,b);
    // NV 50FFF0 uses (c-b) cross (a-b), not the opposite orientation.
    XYZ result{float(double(v[1])*u[2]-double(v[2])*u[1]),
               float(double(v[2])*u[0]-double(v[0])*u[2]),
               float(double(v[0])*u[1]-double(v[1])*u[0])};
    const float length=vector_length(result);
    if(length>0) for(auto& x:result) x/=length;
    return result;
}
float extrusion_corner_measure(XYZ origin,XYZ a,XYZ b) {
    finite_vertex(origin);finite_vertex(a);finite_vertex(b);
    const float x=vector_length(difference(a,origin)),y=vector_length(difference(b,origin)),z=vector_length(difference(a,b));
    // cosAngle 510180 returns 1+cos, rounded to float. Degenerate edges
    // intentionally retain IEEE NaN, so the original comparisons stay false.
    return float((double(y)*y+double(x)*x-double(z)*z)/((double(x)+x)*y)+1.0);
}
std::vector<std::vector<XYZ>> extrusion_shade(const std::vector<PolygonPrimitive>& strips,float threshold,bool closed) {
    if(!std::isfinite(threshold)) throw std::invalid_argument("nonfinite extrusion shade threshold");
    std::vector<std::vector<XYZ>> result;
    const auto add=[](XYZ a,XYZ b) {for(unsigned k=0;k<3;++k) a[k]+=b[k];return a;};
    const auto normalized=[](XYZ a) {const float length=vector_length(a);if(length>0) for(auto& v:a) v/=length;return a;};
    for(const auto& strip:strips) {
        if(strip.mode!=5 || strip.vertices.size()%2 || (!strips.empty() && strip.vertices.size()!=strips.front().vertices.size()))
            throw std::invalid_argument("inconsistent extrusion shading strips");
        for(auto p:strip.vertices) finite_vertex(p);
        result.emplace_back(strip.vertices.size());
    }
    for(std::size_t s=0;s<strips.size();++s) {
        const auto& v=strips[s].vertices;const auto count=v.size();
        if(count<4) continue;
        const auto* prev=s?&strips[s-1].vertices:closed?&strips.back().vertices:nullptr;
        const auto* next=s+1<strips.size()?&strips[s+1].vertices:closed?&strips.front().vertices:nullptr;
        for(std::size_t i=0;i<count;i+=2) {
            const auto a=v[i],b=v[i+1];
            const auto l=v[i?i-2:count-4],lb=v[i?i-1:count-3];
            const auto r=v[i+2<count?i+2:2],rb=v[i+3<count?i+3:3];
            const bool left=(a==r && i>0) || (i==count-2 && extrusion_corner_measure(a,l,r)>=threshold);
            XYZ n1{},n2{};
            if(left) {
                const auto n=extrusion_normal(a,l,b);n1=n2=n;
                if(prev && !(threshold<=extrusion_corner_measure(a,(*prev)[i],b)))
                    n1=add(n1,extrusion_normal(a,(*prev)[i],l));
                if(next && threshold>extrusion_corner_measure(b,a,(*next)[i+1]))
                    n2=add(n2,extrusion_normal(b,lb,(*next)[i+1]));
                n1=normalized(n1);n2=normalized(n2);
            } else {
                const auto n=extrusion_normal(a,b,r);n1=n2=n;
                bool smooth1=false,smooth2=false,around=false;
                if(prev && threshold>extrusion_corner_measure(a,(*prev)[i],b)) {
                    n1=add(n1,extrusion_normal(a,r,(*prev)[i]));smooth1=true;
                }
                if(next && !(threshold<=extrusion_corner_measure(b,a,(*next)[i+1]))) {
                    n2=add(n2,extrusion_normal(b,(*next)[i+1],rb));smooth2=true;
                }
                if(a!=l && threshold>extrusion_corner_measure(a,l,r)) {
                    const auto other=extrusion_normal(l,b,a);
                    n1=add(n1,other);n2=add(n2,other);around=true;
                }
                if(smooth1 || around) n1=normalized(n1);
                if(smooth2 || around) n2=normalized(n2);
            }
            result[s][i]=n1;result[s][i+1]=n2;
        }
    }
    return result;
}
std::vector<ExtrusionCap> extrusion_caps(const std::vector<PolygonPrimitive>& faces,
    const std::vector<ExtrusionPathPoint>& path,bool front,bool back) {
    if(path.empty()) throw std::invalid_argument("extrusion caps need a path");
    for(auto p:{path.front().position,path.back().position})
        for(float v:p) if(!std::isfinite(v)) throw std::invalid_argument("nonfinite cap endpoint");
    std::vector<ExtrusionCap> result;
    const auto make=[&](const PolygonPrimitive& face,bool reverse) {
        if(face.mode!=4 && face.mode!=5 && face.mode!=6) throw std::invalid_argument("unsupported extrusion cap primitive");
        if((!face.texcoords.empty() && face.texcoords.size()!=face.vertices.size()) ||
           (!face.colors.empty() && face.colors.size()!=face.vertices.size()))
            throw std::invalid_argument("extrusion cap attribute count mismatch");
        // DrawCaps 50F950 retains front geVertex objects via v_set 49A200.
        // Back vertices are newly allocated via v_add 49A540. V3 initializes
        // its texture vector to zero (499400); VC3 leaves its color word
        // uninitialized (499440), so do not invent deterministic back colors.
        if(reverse && !face.colors.empty())
            throw std::invalid_argument("colored back extrusion cap initialization unresolved");
        ExtrusionCap cap;cap.primitive.mode=face.mode;cap.normal={0,0,reverse?-1.0f:1.0f};
        const auto translation=reverse?path.back().position:path.front().position;
        const auto append=[&](std::size_t i) {
            auto p=face.vertices[i];
            for(unsigned k=0;k<3;++k) {
                if(!std::isfinite(p[k])) throw std::invalid_argument("nonfinite cap vertex");
                p[k]+=translation[k];
            }
            cap.primitive.vertices.push_back(p);
            if(!face.texcoords.empty()) cap.primitive.texcoords.push_back(reverse?
                std::array<std::int16_t,2>{0,0}:face.texcoords[i]);
            if(!face.colors.empty()) cap.primitive.colors.push_back(face.colors[i]);
        };
        if(!reverse) {for(std::size_t i=0;i<face.vertices.size();++i) append(i);}
        else if(!face.vertices.empty()) {
            if(face.mode==5) {
                append(0); // Degenerate leading vertex flips strip parity.
                for(std::size_t i=0;i<face.vertices.size();++i) append(i);
            } else if(face.mode==6) {
                append(0);
                for(std::size_t i=face.vertices.size();i>1;--i) append(i-1);
            } else for(std::size_t i=face.vertices.size();i>0;--i) append(i-1);
        }
        return cap;
    };
    // Front faces remain in their original slots; appended back faces follow.
    if(front) for(const auto& face:faces) result.push_back(make(face,false));
    if(back) for(const auto& face:faces) result.push_back(make(face,true));
    return result;
}
std::vector<std::array<float,3>> extrusion_sample_path(const scene::Container::Extrusion::Path& path) {
    if(path.interpolate && path.points.size()>=2)
        throw std::invalid_argument("interpolated extrusion path pending");
    std::vector<std::array<float,3>> result;
    for(const auto& point:path.points) {
        const auto p=point.position;
        if(!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
            throw std::invalid_argument("nonfinite extrusion anchor");
        result.push_back({p.x,p.y,p.z});
    }
    // Calculate 530460 copies anchors directly when interpolation is off.
    // It closes only paths with more than two anchors, avoiding a second
    // closure vertex when the authored endpoints already match.
    if(path.closed && result.size()>2 && result.front()!=result.back()) result.push_back(result.front());
    return result;
}
std::vector<ExtrusionPathPoint> extrusion_profile_path(
    const std::vector<std::array<float,3>>& samples,const std::vector<BevelVertex>& profile) {
    using XYZ=std::array<float,3>;
    if(samples.size()<2) throw std::invalid_argument("extrusion sampled path needs two points");
    for(auto p:samples) for(float v:p) if(!std::isfinite(v)) throw std::invalid_argument("nonfinite extrusion sampled path");
    float previous=-1;
    for(auto v:profile) {
        if(!std::isfinite(v.position) || !std::isfinite(v.offset) || v.position<0 || v.position>1 || v.position<previous)
            throw std::invalid_argument("invalid extrusion bevel profile");
        previous=v.position;
    }
    const auto length=[](XYZ a,XYZ b) {
        const float x=b[0]-a[0],y=b[1]-a[1],z=b[2]-a[2];
        const float squared=double(x)*x+double(y)*y+double(z)*z;
        return float(std::sqrt(double(squared)));
    };
    std::vector<ExtrusionPathPoint> out;
    if(profile.empty()) {for(auto p:samples) out.push_back({p,0});return out;}
    float total=0;
    for(std::size_t i=1;i<samples.size();++i) total+=length(samples[i-1],samples[i]);
    if(!std::isfinite(total) || total<=0) throw std::invalid_argument("degenerate extrusion sampled path");
    std::size_t bevel=profile.front().position<0.01?1:0;
    float cumulative=0;
    for(std::size_t i=1;i<samples.size();++i) {
        const auto a=samples[i-1],b=samples[i];
        out.push_back({a,0});
        const float segment=length(a,b);cumulative+=segment;
        XYZ direction{b[0]-a[0],b[1]-a[1],b[2]-a[2]};
        if(segment>0) for(auto& v:direction) v/=segment;
        while(bevel<profile.size()) {
            const float target=profile[bevel].position*total,difference=target-cumulative;
            if(std::abs(difference)<0.01) {++bevel;break;}
            if(cumulative<=target) break;
            const float distance=segment-(cumulative-target);
            XYZ p{};
            for(unsigned k=0;k<3;++k) {const float delta=distance*direction[k];p[k]=a[k]+delta;}
            out.push_back({p,0});++bevel;
        }
    }
    out.push_back({samples.back(),0});
    out.front().bevel=profile.front().offset;
    float traveled=0,value=0;
    for(std::size_t i=1;i<out.size();++i) {
        traveled+=length(out[i-1].position,out[i].position);
        const float position=traveled/total;
        // Original rescans each point. An exact knot selects the first match;
        // beyond the last knot, the preceding output bevel value is retained.
        for(std::size_t j=1;j<profile.size();++j) {
            const auto a=profile[j-1],b=profile[j];
            if(position==b.position) {value=b.offset;break;}
            if(b.position>position) {
                const float slope=(a.offset-b.offset)/(a.position-b.position);
                const float intercept=a.offset-a.position*slope;
                value=slope*position+intercept;break;
            }
        }
        out[i].bevel=value;
    }
    return out;
}
std::vector<PolygonPrimitive> extrusion_side_faces(
    const std::vector<ExtrusionContourPoint>& contour,const std::vector<ExtrusionPathPoint>& path) {
    using XYZ=std::array<float,3>;
    std::vector<PolygonPrimitive> out;
    if(contour.size()<3 || path.size()<2) return out;
    for(const auto& p:contour) {
        for(float v:p.position) if(!std::isfinite(v)) throw std::invalid_argument("nonfinite extrusion contour");
        if(!std::isfinite(p.bevel_scale)) throw std::invalid_argument("nonfinite extrusion bevel scale");
    }
    const auto normalize=[](XYZ v) {
        const float squared=double(v[0])*v[0]+double(v[1])*v[1]+double(v[2])*v[2];
        const float length=std::sqrt(double(squared));
        if(length>0) for(auto& x:v) x/=length;
        return v;
    };
    const auto subtract=[](XYZ a,XYZ b) {return XYZ{a[0]-b[0],a[1]-b[1],a[2]-b[2]};};
    const auto ring=[&](const ExtrusionPathPoint& p) {
        for(float v:p.position) if(!std::isfinite(v)) throw std::invalid_argument("nonfinite extrusion path");
        if(!std::isfinite(p.bevel)) throw std::invalid_argument("nonfinite extrusion path bevel");
        std::vector<XYZ> base,result;
        for(const auto& c:contour) base.push_back({p.position[0]+c.position[0],p.position[1]+c.position[1],p.position[2]+0.0f});
        const auto offset=[&](std::size_t i,std::size_t before,std::size_t after) {
            const auto a=normalize(subtract(base[i],base[before])),b=normalize(subtract(base[i],base[after]));
            auto direction=normalize({a[0]+b[0],a[1]+b[1],a[2]+b[2]});
            const float scale=p.bevel*contour[i].bevel_scale;
            for(auto& v:direction) v*=scale;
            return direction;
        };
        XYZ current{};
        // If the contour begins with a collinear/duplicated point, carry the
        // last nonzero corner offset through the wrap, as 5127C0 does.
        if(p.bevel!=0 && contour.front().bevel_scale==0) {
            const auto last=contour.size()-2;auto i=last;
            while(i>0 && contour[i].bevel_scale==0) --i;
            if(i>0) current=offset(i,i-1,i>=last?0:i+1);
        }
        for(std::size_t i=0;i<contour.size();++i) {
            if(p.bevel!=0 && contour[i].bevel_scale!=0)
                current=offset(i,i==0?contour.size()-2:i-1,i+1==contour.size()?1:i+1);
            result.push_back({base[i][0]+current[0],base[i][1]+current[1],base[i][2]+current[2]});
        }
        return result;
    };
    auto front=ring(path.front());
    for(std::size_t segment=1;segment<path.size();++segment) {
        auto back=ring(path[segment]);
        PolygonPrimitive face;face.mode=5; // StartNewFace 50F180
        for(std::size_t i=0;i<contour.size();++i) {
            face.vertices.push_back(front[i]);face.vertices.push_back(back[i]);
            if(i!=0 && i+1!=contour.size() && contour[i].corner) {
                face.vertices.push_back(front[i]);face.vertices.push_back(back[i]);
            }
        }
        out.push_back(std::move(face));front=std::move(back);
    }
    return out;
}
std::vector<ExtrusionContourPoint> extrusion_contour(
    const std::vector<std::array<float,2>>& outline,float shade_threshold,bool close) {
    using XY=std::array<float,2>;
    if(!std::isfinite(shade_threshold)) throw std::invalid_argument("nonfinite extrusion shade threshold");
    std::vector<ExtrusionContourPoint> out;
    for(auto p:outline) {
        if(!std::isfinite(p[0]) || !std::isfinite(p[1])) throw std::invalid_argument("nonfinite extrusion contour");
        out.push_back({p});
    }
    if(close && !out.empty() && out.front().position!=out.back().position) out.push_back(out.front());
    if(out.size()<3) return out;
    const auto distance=[](XY a,XY b) {
        const float x=a[0]-b[0],y=a[1]-b[1];
        const float squared=double(x)*x+double(y)*y;
        return float(std::sqrt(double(squared)));
    };
    for(std::size_t i=0;i<out.size();++i) {
        const auto a=out[i==0?out.size()-2:i-1].position;
        const auto b=out[i].position,c=out[i+1==out.size()?1:i+1].position;
        if(i>0) {
            const float ab=distance(a,b),bc=distance(b,c),ac=distance(a,c);
            const double cosine=(double(bc)*bc+double(ab)*ab-double(ac)*ac)/((double(ab)+ab)*bc);
            out[i].corner=float(cosine+1.0)>double(shade_threshold);
        }
        const float orientation=(double(b[1])-c[1])*a[0]+(double(c[1])-a[1])*b[0]+(double(a[1])-b[1])*c[0];
        if(orientation<=0.0001 && orientation>=-0.0001) continue;
        const float ab=distance(a,b),bc=distance(b,c);
        const XY normal{-(b[1]-a[1])/ab,(b[0]-a[0])/ab};
        const XY next_normal{-(c[1]-b[1])/bc,(c[0]-b[0])/bc};
        out[i].normal=normal;
        const XY a1{a[0]+normal[0],a[1]+normal[1]},a2{b[0]+normal[0],b[1]+normal[1]};
        const XY b1{c[0]+next_normal[0],c[1]+next_normal[1]},b2{b[0]+next_normal[0],b[1]+next_normal[1]};
        // Intersection_2D 4C3CF0: float denominator/parameter, double X
        // differences. Caller ignores segment-membership result.
        const double ax=double(a2[0])-a1[0],bx=double(b2[0])-b1[0];
        const double ay=double(a2[1])-a1[1],by=double(b2[1])-b1[1];
        const float denominator=by*ax-ay*bx;
        XY intersection{};
        if(denominator!=0) {
            const double dy=double(a1[1])-b1[1],dx=double(a1[0])-b1[0];
            const float t=(dy*bx-by*dx)/denominator;
            intersection={float(t*ax+a1[0]),float(ay*t+a1[1])};
        }
        float scale=distance(intersection,b);
        if(scale>2) scale=2;
        out[i].bevel_scale=scale*(orientation>0?1.0f:-1.0f);
    }
    return out;
}
namespace {
// Spline::Append/Calculate/calc_bez 53B3D0/53B470/53AEE0. This older
// 2D spline is not the EPolygon sampler: it has double recursion, a decreasing
// control-edge-length guard, and removes axis-collinear intermediate points.
std::vector<BevelVertex> curved_bevel_profile(const scene::Container::Extrusion& e,float length) {
    using XY=std::array<double,2>;
    struct Node {std::array<float,2> p,left,right;};
    if(!std::isfinite(e.bevel_closeness)) throw std::invalid_argument("nonfinite extrusion bevel closeness");
    const double value=e.bevel_closeness/500.0;
    double closeness=value<=1?value*value:std::sqrt(value);
    if(closeness==0) closeness=.01; // Spline::set_closeness 41F6E0.
    const float f=std::min(e.bevel_size,float(double(length)*.5))/length;
    const unsigned variant=(e.bevel_type-3)%3;
    const float h=variant==0?float(f*.3):variant==1?float(f*.5):f;
    std::vector<Node> nodes;
    if(e.bevel_type<6) {
        nodes={{{0,0},{0,0},{h,0}},{{f,f},{0,h},{0,0}}};
        if(e.backface) {nodes.push_back({{1-f,f},{0,0},{0,-h}});nodes.push_back({{1,0},{h,0},{0,0}});}
    } else {
        nodes={{{0,0},{0,0},{0,h}},{{f,f},{h,0},{0,0}}};
        if(e.backface) {nodes.push_back({{1-f,f},{0,0},{h,0}});nodes.push_back({{1,0},{0,-h},{0,0}});}
    }
    std::vector<std::array<float,2>> sampled{{0,0}};
    const auto distance=[](XY a,XY b) {const double x=a[0]-b[0],y=a[1]-b[1];return x*x+y*y;};
    const auto bezier=[&](auto&& self,XY a,XY b,XY c,XY d,bool force,float previous,unsigned depth)->void {
        if(depth>64 || sampled.size()>1000000) throw std::runtime_error("extrusion bevel subdivision limit");
        const double size=distance(c,d)+distance(b,c)+distance(a,b);
        if(!(previous>size)) return;
        XY mid{},line{},l1{},l2{},r1{},r2{};
        for(unsigned k=0;k<2;++k) {
            mid[k]=(3*b[k]+a[k]+3*c[k]+d[k])*.125;line[k]=(a[k]+d[k])*.5;
            l1[k]=(a[k]+b[k])*.5;l2[k]=(2*b[k]+a[k]+c[k])*.25;
            r1[k]=(2*c[k]+b[k]+d[k])*.25;r2[k]=(c[k]+d[k])*.5;
        }
        if(force || closeness<=distance(mid,line)) {
            const float next=force?previous:float(size);
            self(self,a,l1,l2,mid,false,next,depth+1);
            self(self,mid,r1,r2,d,false,next,depth+1);
        } else if(a!=d) sampled.push_back({float(d[0]),float(d[1])});
    };
    for(std::size_t i=1;i<nodes.size();++i) {
        const auto& a=nodes[i-1];const auto& b=nodes[i];
        // Calculate stores these control-point additions/subtractions as float
        // before entering its double-precision recursive helper.
        const XY c1{float(a.p[0]+a.right[0]),float(a.p[1]+a.right[1])};
        const XY c2{float(b.p[0]-b.left[0]),float(b.p[1]-b.left[1])};
        bezier(bezier,XY{a.p[0],a.p[1]},c1,c2,XY{b.p[0],b.p[1]},true,
               std::numeric_limits<float>::max(),0);
    }
    // 53B470's sentinels are outside normalized profile coordinates. Preserve
    // endpoints; remove only interior runs with three exactly equal X or Y.
    for(std::size_t i=1;i+1<sampled.size();) {
        const auto a=sampled[i-1],b=sampled[i],c=sampled[i+1];
        if((a[0]==b[0] && b[0]==c[0]) || (a[1]==b[1] && b[1]==c[1])) sampled.erase(sampled.begin()+i);
        else ++i;
    }
    std::vector<BevelVertex> out;
    for(const auto& p:sampled) out.push_back({p[0],p[1]*length}); // 508B50.
    if(!e.backface) out.push_back({1,out.empty()?0:out.back().offset});
    return out;
}
}
std::vector<BevelVertex> extrusion_bevel_profile(const scene::Container::Extrusion& e) {
    if(e.expert_mode) throw std::invalid_argument("expert extrusion profile is not a simple bevel");
    if(e.simple.points.size()<2) throw std::invalid_argument("extrusion path needs two anchors");
    if(!std::isfinite(e.bevel_size)) throw std::invalid_argument("nonfinite extrusion bevel");
    // MakeExtrusion uses the first two authored anchors, not total path length.
    // The downstream extrusion stage maps this normalized profile to its path.
    if(e.bevel_size<=0) return {};
    const auto a=e.simple.points[0].position,b=e.simple.points[1].position;
    const float dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z;
    const float length=std::sqrt(dx*dx+dy*dy+dz*dz);
    if(!std::isfinite(length) || length<=0) throw std::invalid_argument("degenerate extrusion bevel path");
    if(e.bevel_type>8) return {}; // MakeExtrusion's switch default uses no bevel.
    if(e.bevel_type>=3) return curved_bevel_profile(e,length);
    const double factor=e.bevel_type==0?1.7320508:e.bevel_type==2?0.5773502700000001:1.0;
    const float fraction=e.bevel_type==1?e.bevel_size/length:float(e.bevel_size*factor/length);
    // Type 1 compares authored size before division; 0/2 compare the rounded
    // float fraction. Retain duplicate midpoint entries at the equality case.
    const bool fits=e.bevel_type==1?e.bevel_size<=double(length)*0.5:fraction<=0.5;
    std::vector<BevelVertex> out{{0,0}};
    if(fits) {
        out.push_back({fraction,e.bevel_size});
        out.push_back({float(1.0-fraction),e.bevel_size});
    } else out.push_back({0.5f,float(double(length)*0.5/factor)});
    // Original tests m_bBackface here, not m_bBevelBack.
    if(e.backface) out.push_back({1,0});
    else out.back().position=1;
    return out;
}
}
