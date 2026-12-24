#include "videlicet/geometry.hpp"
#include <cmath>
#include <algorithm>
#include <stdexcept>
namespace videlicet::geometry {
using Spline=scene::Container::Polygon::Spline;
using XY=std::array<float,2>;
bool spline_can_close(const Spline& s) {return (s.style&0x80)!=0 && s.points.size()>2;}
bool spline_ccw(const Spline& s) {
    if(s.points.size()<3) return false;
    std::size_t lowest=0;
    for(std::size_t i=0;i<s.points.size();++i) {
        const auto p=s.points[i].position,q=s.points[lowest].position;
        if(!std::isfinite(p[0]) || !std::isfinite(p[1])) throw std::invalid_argument("nonfinite spline point");
        if(p[1]<q[1] || (p[1]==q[1] && p[0]>q[0])) lowest=i;
    }
    const auto a=s.points[(lowest+s.points.size()-1)%s.points.size()].position;
    const auto b=s.points[lowest].position,c=s.points[(lowest+1)%s.points.size()].position;
    return a[0]*b[1]-b[0]*a[1]+c[0]*a[1]-c[1]*a[0]+c[1]*b[0]-c[0]*b[1]>0;
}
static std::vector<std::vector<XY>> calculated_points(const Spline& s) {
    if(!std::isfinite(s.closeness) || s.closeness<=0) throw std::invalid_argument("invalid spline closeness");
    if(s.points.size()<2) return {};
    std::vector<std::vector<XY>> sub(s.points.size());
    for(const auto& p:s.points) {
        for(float value:p.position) if(!std::isfinite(value)) throw std::invalid_argument("nonfinite spline point");
        for(const auto& h:p.handles) for(float value:h.position)
            if(!std::isfinite(value)) throw std::invalid_argument("nonfinite spline handle");
    }
    std::size_t emitted=0;
    const auto bezier=[&](auto&& self,XY a,XY b,XY c,XY d,bool force,unsigned depth,std::vector<XY>& out)->void {
        if(depth>32 || emitted>1000000) throw std::runtime_error("spline subdivision limit");
        XY mid{},line{},left1{},left2{},right1{},right2{};
        for(unsigned k=0;k<2;++k) {
            mid[k]=(b[k]*3.0+a[k]+c[k]*3.0+d[k])*0.125;
            line[k]=(a[k]+d[k])*0.5;
            left1[k]=(a[k]+b[k])*0.5;left2[k]=(b[k]*2.0+a[k]+c[k])*0.25;
            right1[k]=(c[k]*2.0+b[k]+d[k])*0.25;right2[k]=(c[k]+d[k])*0.5;
        }
        const float dx=mid[0]-line[0],dy=mid[1]-line[1],distance=dx*dx+dy*dy;
        if(!force && s.closeness>distance) {
            if(a!=d) {out.push_back(d);++emitted;}return;
        }
        self(self,a,left1,left2,mid,false,depth+1,out);
        self(self,mid,right1,right2,d,false,depth+1,out);
    };
    for(std::size_t i=0;i<s.points.size();++i) {
        const auto& p=s.points[i];
        if(i+1==s.points.size() && !spline_can_close(s)) continue;
        const auto& q=s.points[(i+1)%s.points.size()];
        const XY right=p.handles.size()>1?p.handles[1].position:XY{};
        const XY left=q.handles.empty()?XY{}:q.handles[0].position;
        if(right==XY{} && left==XY{}) continue;
        const XY end{q.position[0]-p.position[0],q.position[1]-p.position[1]};
        const XY control{left[0]+q.position[0]-p.position[0],left[1]+q.position[1]-p.position[1]};
        bezier(bezier,{},right,control,end,true,0,sub[i]);
        if(!sub[i].empty()) sub[i].pop_back(); // Calculate removes segment endpoint
    }
    return sub;
}
std::vector<XY> spline_contour(const Spline& s,unsigned priority) {
    const auto sub=calculated_points(s);
    if(s.points.size()<2) return {};
    std::vector<XY> out;
    const bool forward=spline_ccw(s)!=bool(priority&1);
    for(std::size_t n=0;n<s.points.size();++n) {
        const auto i=forward?n:s.points.size()-1-n;const auto& p=s.points[i];
        const auto anchor=[&] {out.push_back(p.position);if(p.state&0x4000) out.push_back(p.position);};
        if(forward) anchor();
        for(std::size_t j=0;j<sub[i].size();++j) {
            const auto v=sub[i][forward?j:sub[i].size()-1-j];
            out.push_back({p.position[0]+v[0],p.position[1]+v[1]});
        }
        if(!forward) anchor();
    }
    return out;
}
std::vector<unsigned> spline_priorities(const scene::Container::Polygon& polygon) {
    struct Outline {std::vector<XY> points; XY low{},high{};};
    std::vector<Outline> outlines;
    for(const auto& s:polygon.splines) {
        const auto sub=calculated_points(s);
        Outline outline;
        for(std::size_t i=0;i<s.points.size();++i) {
            const auto p=s.points[i].position;
            for(float value:p) if(!std::isfinite(value)) throw std::invalid_argument("nonfinite spline point");
            outline.points.push_back(p);
            if(i<sub.size()) for(auto v:sub[i]) outline.points.push_back({p[0]+v[0],p[1]+v[1]});
        }
        if(!outline.points.empty()) {
            outline.low=outline.high=outline.points.front();
            for(auto p:outline.points) for(unsigned k=0;k<2;++k) {
                outline.low[k]=std::min(outline.low[k],p[k]);
                outline.high[k]=std::max(outline.high[k],p[k]);
            }
        }
        outlines.push_back(std::move(outline));
    }
    std::vector<unsigned> result(outlines.size());
    for(std::size_t i=0;i<outlines.size();++i) {
        if(outlines[i].points.empty()) continue;
        const auto p=outlines[i].points.front();
        for(std::size_t j=0;j<outlines.size();++j) {
            const auto& o=outlines[j];
            if(i==j || o.points.empty() || p[0]<o.low[0] || p[1]<o.low[1] || p[0]>o.high[0] || p[1]>o.high[1]) continue;
            bool inside=false;
            for(std::size_t n=0,previous=o.points.size()-1;n<o.points.size();previous=n++) {
                const auto a=o.points[n],b=o.points[previous];
                if((p[1]>=a[1] && b[1]>p[1]) || (p[1]>=b[1] && a[1]>p[1])) {
                    if((p[1]-a[1])*(b[0]-a[0])/(b[1]-a[1])+a[0]>p[0]) inside=!inside;
                }
            }
            if(inside) result[i]=(result[i]+1)&0xffff; // original m_wPriority
        }
    }
    return result;
}
}
