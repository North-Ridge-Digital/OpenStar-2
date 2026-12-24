#pragma once
#include "runtime_spline.hpp"
#include <algorithm>
#include <numbers>

namespace videlicet::runtime::detail {
inline FloatPoint subtract(FloatPoint a,FloatPoint b) {
    for(unsigned k=0;k<3;++k) a[k]-=b[k];
    return a;
}
inline float magnitude(FloatPoint p) {
    return float(std::sqrt(double(p[0]*p[0]+p[1]*p[1]+p[2]*p[2])));
}
inline FloatPoint normalized(FloatPoint p,float length) {
    if(length>0) for(auto& v:p) v/=length;
    return p;
}
inline FloatPoint cross_product(FloatPoint a,FloatPoint b) {
    return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
}

// Point_to_Line 52DBA0, including distance_to_line 4C51F0's zero gate.
// SDK evVertex3D.h/evPlugin_MATH.h establish the half-pi constant's meaning.
inline FloatPoint projected_point(FloatPoint a,FloatPoint b,FloatPoint c) {
    const auto ac=subtract(c,a),ab=subtract(b,a);
    const auto backwards=subtract(a,b);
    const float line_length=magnitude(backwards);
    const auto unit=normalized(backwards,line_length);
    const float ac_squared=ac[0]*ac[0]+ac[1]*ac[1]+ac[2]*ac[2];
    const double projection=ac[1]*unit[1]+ac[0]*unit[0]+unit[2]*ac[2];
    const float distance=line_length!=0?float(double(ac_squared)-projection*projection):ac_squared;
    if(distance==0) return c;
    const float ac_length=magnitude(ac),ab_length=magnitude(ab);
    const double dot=ac[1]*ab[1]+ac[0]*ab[0]+ac[2]*ab[2];
    const float cosine=std::clamp(float(dot/(ab_length*ac_length)),-1.0f,1.0f);
    const float angle=float(std::acos(double(cosine)));
    const float complement=float(std::numbers::pi/2)-angle;
    const float projected_length=float(std::sin(double(complement)))*ac_length;
    const auto direction=normalized(ab,ab_length);
    FloatPoint result{};
    for(unsigned k=0;k<3;++k) result[k]=a[k]+direction[k]*projected_length;
    return result;
}
inline FloatPoint reflected_point(FloatPoint a,FloatPoint b,FloatPoint c) {
    const auto projection=projected_point(a,b,c);
    FloatPoint result{};
    for(unsigned k=0;k<3;++k) result[k]=projection[k]-(c[k]-projection[k]);
    return result;
}

struct TangentFrame {FloatPoint direction{},axis{};float left_length=0,right_length=0;};
// Spline3d::Calculate 53C640 first pass, after endpoint-neighbor selection.
inline TangentFrame tangent_frame(FloatPoint center,FloatPoint previous,FloatPoint next,
    bool first,bool last,bool reflected) {
    auto left=subtract(previous,center),right=subtract(next,center);
    TangentFrame result;
    result.left_length=magnitude(left);result.right_length=magnitude(right);
    left=normalized(left,result.left_length);right=normalized(right,result.right_length);
    FloatPoint sum{};
    for(unsigned k=0;k<3;++k) sum[k]=right[k]+left[k];
    result.axis=cross_product(sum,left);
    result.direction=reflected?sum:cross_product(sum,result.axis);
    if(reflected && last) for(auto& v:result.direction) v=-0.0f-v;
    if(result.direction==FloatPoint{}) {
        result.direction=subtract(center,previous);
        if(result.direction==FloatPoint{}) result.direction=subtract(center,next);
        if(first) for(auto& v:result.direction) v=-0.0f-v;
    }
    const auto d=result.direction;
    const float length=float(std::sqrt(double(d[1]*d[1]+d[0]*d[0]+d[2]*d[2])));
    result.direction=normalized(result.direction,length);
    if(result.axis==FloatPoint{}) result.axis={0,0,1};
    return result;
}

// 53C640 converts stored radians to degrees; Matrix::rotate 5DDCE0
// converts back to radians, with a float rounding point at each step.
inline FloatPoint rotate_tangent(FloatPoint p,float angle,FloatPoint axis) {
    if(angle==0) return p;
    const float degrees=angle*float(180.0/std::numbers::pi);
    const float radians=degrees*float(std::numbers::pi/180.0);
    axis=normalized(axis,magnitude(axis));
    const float x=axis[0],y=axis[1],z=axis[2];
    const float c=float(std::cos(double(radians))),s=float(std::sin(double(radians)));
    const float t=float(1.0-double(c)),xt=x*t,yt=y*t;
    const float xy=float(y*double(xt)),xz=float(z*double(xt)),yz=float(z*double(yt));
    const float sx=x*s,sy=float(y*double(s)),sz=z*s;
    const float xx=float(x*double(xt)+c),yy=float(y*double(yt)+c),zz=z*t*z+c;
    return {p[0]*xx+p[1]*(xy-sz)+p[2]*(sy+xz),
            p[0]*(sz+xy)+p[1]*yy+p[2]*(yz-sx),
            p[0]*(xz-sy)+p[1]*(sx+yz)+p[2]*zz};
}
inline FloatPoint tangent_control(FloatPoint direction,float length,float weight) {
    for(auto& v:direction) v=float(double(float(v*length))/double(1.3f))*weight;
    return direction;
}
}
