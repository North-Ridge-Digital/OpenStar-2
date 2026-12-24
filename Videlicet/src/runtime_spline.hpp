#pragma once
#include <array>
#include <cmath>
#include <vector>
#include <limits>
#include <stdexcept>

namespace videlicet::runtime::detail {
using DoublePoint2=std::array<double,2>;
// AN_CHANNEL_DATA::Calculate 41B260 walks from its retained iterator. It
// neither sorts points nor starts every query at the first point. Crossing
// a segment returns without moving the iterator to the candidate neighbor.
inline float sample_scalar_cursor(const std::vector<std::array<float,2>>& points,
                                  std::size_t& cursor,double time) {
    if(points.empty() || !std::isfinite(time)) throw std::invalid_argument("invalid scalar cursor sample");
    if(cursor>=points.size()) cursor=0;
    const auto interpolate=[&](std::size_t left,std::size_t right) {
        const auto a=points[left],b=points[right];
        const float elapsed=float(time-a[0]);
        return float(double(float(b[1]-a[1]))/float(b[0]-a[0])*elapsed+a[1]);
    };
    while(time>points[cursor][0]) {
        if(cursor+1==points.size()) return points[cursor][1];
        if(time<=points[cursor+1][0]) return interpolate(cursor,cursor+1);
        ++cursor;
    }
    while(cursor>0) {
        if(points[cursor-1][0]<=time) return interpolate(cursor-1,cursor);
        --cursor;
    }
    return points[cursor][1];
}
// Spline::calc_bez 53AEE0, shared by scalar and position-speed channels.
inline void subdivide_scalar(std::vector<std::array<float,2>>& out,
    DoublePoint2 a,DoublePoint2 b,DoublePoint2 c,DoublePoint2 d,double closeness,
    bool first=true,float previous=std::numeric_limits<float>::max(),unsigned depth=0) {
    if(depth>64 || out.size()>1000000) throw std::invalid_argument("scalar spline resource limit");
    DoublePoint2 mid{},delta{};
    for(unsigned k=0;k<2;++k) {
        mid[k]=(b[k]*3+a[k]+c[k]*3+d[k])*0.125;
        delta[k]=mid[k]-(a[k]+d[k])*0.5;
    }
    const auto square=[](double v){return v*v;};
    const double length=square(d[1]-c[1])+square(d[0]-c[0])+square(c[1]-b[1])+square(c[0]-b[0])+square(b[1]-a[1])+square(b[0]-a[0]);
    if(!(previous>length)) return;
    if(first || closeness<=delta[1]*delta[1]+delta[0]*delta[0]) {
        DoublePoint2 l1{},l2{},r1{},r2{};
        for(unsigned k=0;k<2;++k) {l1[k]=(a[k]+b[k])*0.5;l2[k]=(b[k]*2+a[k]+c[k])*0.25;r1[k]=(c[k]*2+b[k]+d[k])*0.25;r2[k]=(c[k]+d[k])*0.5;}
        const float next=first?previous:float(length);
        subdivide_scalar(out,a,l1,l2,mid,closeness,false,next,depth+1);
        subdivide_scalar(out,mid,r1,r2,d,closeness,false,next,depth+1);
    } else if(a!=d) out.push_back({float(d[0]),float(d[1])});
}

// Spline::Calculate 53B470: retain authored traversal order, collapsing only
// intermediate points in horizontal/vertical runs.
inline void simplify_scalar(std::vector<std::array<float,2>>& points) {
    std::array<float,2> previous{1231.5234f,4539.123f};
    for(std::size_t i=0;i<points.size();) {
        if(i+1<points.size() && ((previous[0]==points[i][0] && previous[0]==points[i+1][0]) ||
                                (previous[1]==points[i][1] && previous[1]==points[i+1][1])))
            points.erase(points.begin()+i);
        else {previous=points[i];++i;}
    }
}

using FloatPoint=std::array<float,3>;
// value_is_equal(Vertex3D,Vertex3D) 5CB9E0: float differences, double bound.
inline bool position_equal(FloatPoint a,FloatPoint b) {
    for(unsigned k=0;k<3;++k) if(!(double(std::abs(a[k]-b[k]))<=0.00099)) return false;
    return true;
}
struct ClosedControls { FloatPoint left{},right{}; };
// Spline3d::Calculate 53C640 closed-path second pass. This deliberately
// does not rotate by the endpoint handle angles: the original overwrites
// the first pass's controls with the shared seam direction.
inline ClosedControls closed_position_controls(FloatPoint center,FloatPoint previous,
    FloatPoint next,float left_weight,float right_weight) {
    FloatPoint l{},r{},sum{},axis{},direction{};
    for(unsigned k=0;k<3;++k) {l[k]=previous[k]-center[k];r[k]=next[k]-center[k];}
    const auto magnitude=[](FloatPoint p) {return float(std::sqrt(double(p[0]*p[0]+p[1]*p[1]+p[2]*p[2])));};
    const float ll=magnitude(l),rl=magnitude(r);
    for(unsigned k=0;k<3;++k) {
        if(ll>0) l[k]/=ll;
        if(rl>0) r[k]/=rl;
        // Preserve the original translated sum, including float cancellation.
        sum[k]=float(float(l[k]+center[k])+r[k])-center[k];
    }
    const auto cross=[](FloatPoint a,FloatPoint b) {
        return FloatPoint{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
    };
    axis=cross(sum,l);
    direction=cross(sum,axis);
    const float dl=magnitude(direction);
    if(dl>0) for(auto& component:direction) component/=dl;
    ClosedControls result;
    for(unsigned k=0;k<3;++k) {
        result.left[k]=float(double(float(direction[k]*ll))/double(1.3f))*left_weight;
        result.right[k]=float(double(float(direction[k]*rl))/double(1.3f))*right_weight;
    }
    return result;
}

// Spline3d::calc_bez 53BB60. closeness is a double, the coordinates and
// length/deviation accumulators are floats. Append endpoints, not the start.
inline void subdivide_position(std::vector<std::array<double,3>>& out,
    FloatPoint a,FloatPoint b,FloatPoint c,FloatPoint d,bool first=true,
    float previous=std::numeric_limits<float>::max(),unsigned depth=0) {
    if(depth>64 || out.size()>1000000) throw std::invalid_argument("position spline resource limit");
    FloatPoint mid{},delta{},ab{},bc{},cd{};
    for(unsigned k=0;k<3;++k) {
        mid[k]=float((b[k]*3.0+a[k]+c[k]*3.0+d[k])*0.125);
        const float chord_mid=float((a[k]+d[k])*0.5);
        delta[k]=mid[k]-chord_mid;
        ab[k]=b[k]-a[k];bc[k]=c[k]-b[k];cd[k]=d[k]-c[k];
    }
    const auto squared=[](FloatPoint v){return v[0]*v[0]+v[1]*v[1]+v[2]*v[2];};
    const float deviation=squared(delta);
    const float first_length=squared(ab),second_length=squared(bc)+first_length;
    const float length=squared(cd)+second_length;
    if(!(previous>double(length))) return;
    if(first || 0.01<=double(deviation)) {
        FloatPoint l1{},l2{},r1{},r2{};
        for(unsigned k=0;k<3;++k) {
            l1[k]=float((a[k]+b[k])*0.5);l2[k]=float((b[k]*2.0+a[k]+c[k])*0.25);
            r1[k]=float((c[k]*2.0+b[k]+d[k])*0.25);r2[k]=float((c[k]+d[k])*0.5);
        }
        const float next=first?previous:length;
        subdivide_position(out,a,l1,l2,mid,false,next,depth+1);
        subdivide_position(out,mid,r1,r2,d,false,next,depth+1);
    } else if(a!=d) out.push_back({d[0],d[1],d[2]});
}
}
