#include "videlicet/navigator.hpp"
#include <cmath>
#include <stdexcept>

namespace videlicet::runtime {
namespace {
// Values the native code holds in 32-bit float locals are rounded at each
// store; x87 intermediates between stores stay in extended precision, which
// double arithmetic reproduces for these short expressions.
float f(double value) {return static_cast<float>(value);}
constexpr double degrees_to_radians_f=0.01745329238474369;     // 32-bit-rounded constant in CalcPosition
constexpr double radians_to_double_degrees=114.591552734375;   // GetCameraFOVForWindow
}

LonLatExtents unprojected_extents(const georef::Unprojected& georeference) {
    double longitude[4];
    for(int i=0;i<4;++i) {
        const float t=f(double(i)*0.3333333432674408);
        georef::GeographicPoint point;
        georeference.from_normalized({t,t,0.0f},point);
        longitude[i]=point.longitude;
    }
    double sum=0;
    for(int i=0;i<3;++i) {
        const double from=longitude[i];
        double to=longitude[i+1];
        while(to<from) to+=360.0;
        sum=sum+to-from;
    }
    return {f(sum),f(std::fabs(georeference.north-georeference.south))};
}

LonLat unprojected_centre(const georef::Unprojected& georeference) {
    georef::GeographicPoint point;
    georeference.from_normalized({0.5f,0.5f,0.0f},point);
    return {point.longitude,point.latitude};
}

std::array<float,3> flat_navigator_camera_position(const std::array<float,3>& target,float distance) {
    return {target[0],target[1],f(double(target[2])+double(distance))};
}

float navigator_window_pixels(float percent,int output_pixels) {
    return float(int(double(percent)/100.0*double(float(output_pixels))));
}

NavigatorWindow navigator_window(bool on,float width_pixels,float height_pixels,int output_width,int output_height) {
    NavigatorWindow window;
    if(!on) return window;
    if(output_width<=0 || output_height<=0) throw std::invalid_argument("invalid navigator window output size");
    window.on=true;
    window.scale_x=f(double(width_pixels)/double(output_width));
    window.scale_y=f(double(height_pixels)/double(output_height));
    window.height_factor=f(1.0/((double(window.scale_x)+double(window.scale_y))*0.5));
    return window;
}

CameraFov navigator_camera_fov(float fovy_degrees,double camera_aspect,const NavigatorWindow& window) {
    if(!std::isfinite(fovy_degrees) || !(fovy_degrees>0) || !(fovy_degrees<180) ||
       !std::isfinite(camera_aspect) || !(camera_aspect>0))
        throw std::invalid_argument("invalid camera field of view or aspect");
    const double pi=std::acos(-1.0),radians=pi/180,degrees=180/pi;
    // Rendercamera::recompute 621400 (horizontal aspect): the near plane
    // cancels out of atan(aspect*tan(fovy/2)*near/near).
    const double half=std::tan(double(fovy_degrees)*radians*0.5);
    const double xh=std::atan(double(f(camera_aspect))*half);
    CameraFov fov{f(xh*degrees+xh*degrees),fovy_degrees};
    if(window.on) {
        const auto scaled=[&](float angle,float scale) {
            const float v6=f(double(angle)*degrees_to_radians_f*0.5);
            const float v7=f(std::tan(double(v6)));
            const float v8=f(double(v7)*double(scale));
            const float v9=f(std::atan(double(v8)));
            return f(double(v9)*radians_to_double_degrees);
        };
        const float x=scaled(fov.x,window.scale_x),y=scaled(fov.y,window.scale_y);
        fov.x=x;fov.y=y;
    }
    return fov;
}

std::optional<NavigatorDistance> flat_navigator_distance(const FlatNavigatorInput& in) {
    // 10003510 keeps the FOV in float radians.
    const float fov_y=f(double(in.fov.y)*degrees_to_radians_f);
    const float fov_x=f(degrees_to_radians_f*double(in.fov.x));
    if(in.map_width_degrees==0.0f || in.map_height_degrees==0.0f) return std::nullopt;
    if(!(in.geometry_width>=0) || !(in.geometry_height>=0) ||
       !std::isfinite(in.geometry_width) || !std::isfinite(in.geometry_height))
        throw std::invalid_argument("invalid navigator geometry extent");
    const float width=f(double(in.geometry_width)*double(in.window_width_degrees)/double(in.map_width_degrees));
    const double half_width=double(width)*0.5;
    const float tan_x=f(std::tan(f(0.5*double(fov_x))));
    const float distance_x=f(half_width/double(tan_x));
    const float height=f(double(in.geometry_height)*double(in.window_height_degrees)/double(in.map_height_degrees));
    const double half_height=double(height)*0.5;
    const float tan_y=f(std::tan(f(0.5*double(fov_y))));
    const float distance_y=f(half_height/double(tan_y));
    float absolute=0;
    switch(in.dist_calc_mode) {
        case 0: absolute=distance_x;break;
        case 1: absolute=distance_y;break;
        case 2: absolute=distance_y<=distance_x?distance_y:distance_x;break;
        case 3: absolute=distance_x;if(distance_y>=distance_x) absolute=distance_y;break;
        case 4: absolute=f((double(distance_y)+double(distance_x))*0.5);break;
        default: return std::nullopt; // m_fAbsoluteDistance is left as it was.
    }
    NavigatorDistance result;
    result.absolute_distance=absolute;
    result.distance=f((100.0-double(in.extra_zoom))*double(absolute)/100.0);
    return result;
}

float absolute_navigator_distance(float absolute_distance,float extra_zoom,float distance_factor) {
    return f((1.0-double(extra_zoom)*0.009999999776482582)*(double(absolute_distance)*double(distance_factor)));
}

float navscale_uniform_scale(const NavScaleParameters& p,float distance) {
    const float span=f(double(p.far_distance)-double(p.near_distance));
    float clamped=distance;
    if(double(p.near_distance)>double(clamped)) clamped=p.near_distance;
    if(double(p.far_distance)<double(clamped)) clamped=p.far_distance;
    const double offset=double(clamped)-double(p.near_distance);
    const float ratio=f(offset/double(span));
    return f(double(ratio)*(double(p.scale)/10.0));
}
}
