#include "videlicet/navigator.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace videlicet::runtime;

namespace {
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
bool near(double a,double b,double tolerance) {return std::fabs(a-b)<=tolerance;}
}

int main() {try {
    {
        // NavScale 10001590: uniform scale = clamp(d,near,far)-near over far-near
        // times scale/10, near 0.0001 and far 10000 from the constructor.
        NavScaleParameters p;p.scale=500;
        const float s=navscale_uniform_scale(p,9.86986f);
        check(near(s,(9.86986-0.000099999997)/(10000.0-0.000099999997)*50.0,1e-7),"NavScale ratio");
        check(near(s,0.049348,1e-5),"NavScale value at a typical map distance");
        check(navscale_uniform_scale(p,0.0f)==0.0f,"distance below near clamps to a zero scale");
        check(navscale_uniform_scale(p,-5.0f)==0.0f,"negative distance clamps to a zero scale");
        check(near(navscale_uniform_scale(p,1.0e9f),50.0,1e-4),"distance above far clamps to scale/10");
        p.scale=100;
        check(near(navscale_uniform_scale(p,5000.0f),5000.0/10000.0*10.0,1e-4),"default scale of 100 halves at mid range");
    }
    {
        // C3DMapSetting::UpdateNavigatorWindow 10003500.
        const auto off=navigator_window(false,578,241,720,480);
        check(!off.on && off.scale_x==1 && off.scale_y==1 && off.height_factor==1,"window off is neutral");
        const auto on=navigator_window(true,578,241,720,480);
        check(on.on && near(on.scale_x,578.0/720.0,1e-6) && near(on.scale_y,241.0/480.0,1e-6),"window scales are pixels over output size");
        check(near(on.height_factor,1.0/((578.0/720.0+241.0/480.0)*0.5),1e-6),"height factor is the reciprocal of the mean scale");
        bool threw=false;try {navigator_window(true,578,241,0,480);} catch(const std::invalid_argument&) {threw=true;}
        check(threw,"zero output size rejected");
    }
    {
        // Rendercamera::recompute 621400: fovx = 2*atan(aspect*tan(fovy/2)).
        const auto plain=navigator_camera_fov(45,4.0/3.0,NavigatorWindow{});
        check(near(plain.y,45,1e-6),"fovy passes through");
        check(near(plain.x,57.8224,1e-3),"4:3 with fovy 45 gives the camera's 57.8224 default fovx");
        // GetCameraFOVForWindow 1002CBB0: half-angle tangents scale by the window scales.
        const auto window=navigator_window(true,578,241,720,480);
        const auto windowed=navigator_camera_fov(45,4.0/3.0,window);
        check(near(windowed.x,2*std::atan(std::tan(plain.x*std::acos(-1.0)/360)*window.scale_x)*180/std::acos(-1.0),1e-3),"windowed fovx");
        check(near(windowed.y,2*std::atan(std::tan(45*std::acos(-1.0)/360)*window.scale_y)*180/std::acos(-1.0),1e-3),"windowed fovy");
        bool threw=false;try {navigator_camera_fov(0,4.0/3.0,NavigatorWindow{});} catch(const std::invalid_argument&) {threw=true;}
        check(threw,"non-positive fovy rejected");
    }
    {
        // VizGeoHelper::GetLatLonBBoxWidth 1001B340 on a linear type-7 window.
        videlicet::georef::Unprojected window;
        window.west=-86.1453;window.east=-82.9347;window.south=33.3277;window.north=34.5677;
        const auto extents=unprojected_extents(window);
        check(near(extents.width_degrees,3.2106,1e-4) && near(extents.height_degrees,1.24,1e-4),"window extents");
    }
    {
        // CalcPosition 10003510, flat geometry, position source 0.
        FlatNavigatorInput in;
        in.dist_calc_mode=3;in.extra_zoom=0;
        in.geometry_width=8.9;in.geometry_height=3.4;
        in.window_width_degrees=in.map_width_degrees=3.2f;
        in.window_height_degrees=in.map_height_degrees=1.2f;
        in.fov={50.0f,40.0f};
        const auto rad=std::acos(-1.0)/180;
        const double dx=8.9*0.5/std::tan(50.0*rad*0.5),dy=3.4*0.5/std::tan(40.0*rad*0.5);
        auto result=flat_navigator_distance(in);
        check(result.has_value(),"flat distance computed");
        check(near(result->absolute_distance,std::max(dx,dy),1e-3),"mode 3 fits the larger of the X and Y distances");
        check(near(result->distance,result->absolute_distance,1e-6),"no extra zoom leaves the distance unchanged");
        in.dist_calc_mode=0;check(near(flat_navigator_distance(in)->absolute_distance,dx,1e-3),"mode 0 uses X");
        in.dist_calc_mode=1;check(near(flat_navigator_distance(in)->absolute_distance,dy,1e-3),"mode 1 uses Y");
        in.dist_calc_mode=2;check(near(flat_navigator_distance(in)->absolute_distance,std::min(dx,dy),1e-3),"mode 2 uses the smaller");
        in.dist_calc_mode=4;check(near(flat_navigator_distance(in)->absolute_distance,(dx+dy)*0.5,1e-3),"mode 4 averages");
        in.dist_calc_mode=9;check(!flat_navigator_distance(in).has_value(),"an unknown mode leaves the distance unset");
        in.dist_calc_mode=3;in.extra_zoom=3;
        result=flat_navigator_distance(in);
        check(near(result->distance,result->absolute_distance*0.97,1e-4),"extra zoom of 3 percent shrinks the distance to 97 percent");
        in.map_width_degrees=0;
        check(!flat_navigator_distance(in).has_value(),"a zero map extent fails like the native code");
        in.map_width_degrees=3.2f;in.window_width_degrees=1.6f; // the window covers half the map: half the distance
        check(near(flat_navigator_distance(in)->absolute_distance,std::max(dx*0.5,dy),1e-3),"the window fraction scales the measured width");
    }
    {
        // CalcPosition, position sources 1 and 3.
        check(near(absolute_navigator_distance(400,10,1.0f),360.0,1e-3),"absolute distance minus the extra zoom");
        check(near(absolute_navigator_distance(400,0,0.5f),200.0,1e-3),"the window height factor scales absolute distances");
    }
    {
        // C3DMapSetting::ConvertPercentsToPixels 10001E90: (int)(percent / 100 * output), truncated.
        check(navigator_window_pixels(70.88f,1920)==1360 && navigator_window_pixels(59.9f,1080)==646,"percent window truncates to pixels");
        check(navigator_window_pixels(100,720)==720 && navigator_window_pixels(0,720)==0,"full and empty windows");
        // CNavFinderBase::CalcPosition's window centre (xy2LonLatNormalized(0.5,0.5)) and
        // CNavigatorCamera::setReverseCamFlat 10005AD0 at pan = tilt = 0.
        videlicet::georef::Unprojected window;
        window.west=-85.8404;window.east=-82.8356;window.south=33.2014;window.north=34.3945;
        const auto centre=unprojected_centre(window);
        check(near(centre.longitude,-84.338,1e-3) && near(centre.latitude,33.79795,1e-4),"window centre is the CMR centre the scene saved");
        const auto camera=flat_navigator_camera_position({65.818f,-26.56f,0.001f},7.65385f);
        check(camera[0]==65.818f && camera[1]==-26.56f && near(camera[2],7.65485,1e-5),"the camera sits one distance above the target");
    }
    {
        // Ground truth: Azul HD NowMetroMap, saved by viz.exe in Viz Artist's 1368x770 window (FocusOnMap
        // AbsoluteDistance 7.89057, camera 2 at 7.65385 = 97 percent of it). The percent window
        // (70.88 x 59.9, windowUnits 0) at a 1920x1080 output reproduces it within the 0.1 percent the
        // different output height (windowScaleY 0.598701 vs 0.598148) accounts for.
        const auto window_state=navigator_window(true,navigator_window_pixels(70.88f,1920),navigator_window_pixels(59.9f,1080),1920,1080);
        FlatNavigatorInput in;
        in.dist_calc_mode=3;in.extra_zoom=3;
        in.geometry_width=8.19042f;in.geometry_height=3.91357f;
        in.window_width_degrees=in.map_width_degrees=3.00473f;
        in.window_height_degrees=in.map_height_degrees=1.19305f;
        in.fov=navigator_camera_fov(45,16.0/9.0,window_state);
        const auto distance=flat_navigator_distance(in);
        check(distance.has_value() && near(distance->absolute_distance,7.89057,0.01),"HD NowMetroMap distance matches the saved AbsoluteDistance");
        check(near(distance->distance,7.65385,0.01),"HD NowMetroMap camera distance matches the saved camera");
        // Read as pixels (969 x 461 of a 1920x1080 output) it would be 40 percent too far away.
        const auto wrong=navigator_window(true,969,461,1920,1080);
        in.fov=navigator_camera_fov(45,16.0/9.0,wrong);
        check(flat_navigator_distance(in)->absolute_distance>10.5,"the pixel reading of the window is not the saved distance");
    }
    {
        // CONTAINER::calculate_local_data 0058E8E0: `function != nullptr || (get_active && scaling x,y,z > 0)`.
        check(container_visited({false,true,1,1,1}),"an active container is visited");
        check(!container_visited({false,false,1,1,1}),"an inactive container without a function is skipped");
        check(container_visited({true,false,1,1,1}),"a container carrying a function is visited although inactive");
        check(container_visited({true,true,0,0,0}),"a function container is visited even at zero scale");
        check(!container_visited({false,true,0,1,1}) && !container_visited({false,true,1,0,1}) && !container_visited({false,true,1,1,0}),
              "a zero scale on any axis skips an active container without a function");
        check(!container_visited({false,true,-1,1,1}),"a negative scale skips the container");
        // The corpus shape (SD SummaryDay): 0 root, 17 "Designs" (inactive, no function) holding the label templates
        // 25 and 29 (which carry NavScale, a function). The templates are skipped because Designs is.
        std::vector<ContainerGate> gates(4);
        std::vector<std::optional<std::size_t>> parents{std::nullopt,0,1,1};
        gates[1].active=false; // Designs
        gates[2].has_function=gates[3].has_function=true;
        const auto parent=[&](std::size_t c) {return parents[c];};
        const auto gate=[&](std::size_t c) {return gates[c];};
        check(first_unvisited_container(0,parent,gate)==std::nullopt,"the root is visited");
        check(first_unvisited_container(2,parent,gate)==std::optional<std::size_t>(1),"a template under an inactive folder is blocked at the folder");
        check(first_unvisited_container(3,parent,gate)==std::optional<std::size_t>(1),"its sibling is blocked at the same folder");
        gates[1].has_function=true; // a function on the folder lets the walk through (HD LocalDoppler containers 66/69/72)
        check(first_unvisited_container(2,parent,gate)==std::nullopt,"a function on the inactive folder visits the templates");
        gates[1].has_function=false;gates[0].active=false;
        check(first_unvisited_container(2,parent,gate)==std::optional<std::size_t>(0),"the outermost skipped container is reported");
    }
    std::cout<<"navigator tests passed\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<"navigator test failure: "<<error.what()<<"\n";return 1;
}}
