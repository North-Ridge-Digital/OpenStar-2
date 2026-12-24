#include "videlicet/surface.hpp"
#include <cmath>
#include <algorithm>
#include <numbers>
#include <stdexcept>
namespace videlicet::surface {
TileSheetState tile_sheet(unsigned image_width,unsigned image_height,int horizontal,int vertical,int show_tile) {
    if(!image_width || !image_height || horizontal<1 || horizontal>100 || vertical<1 || vertical>100 || show_tile<1)
        throw std::invalid_argument("invalid Temo tile sheet parameters");
    TileSheetState state;
    state.tile=std::min(show_tile-1,horizontal*vertical-1);
    const float tile_width=float(image_width)/horizontal,tile_height=float(image_height)/vertical;
    const float ratio=tile_height/tile_width;
    state.height=ratio*100.0f;
    const int x_start=horizontal%2?(horizontal/2)*10:((horizontal-1)/2)*10+5;
    const int y_start=vertical%2?(vertical/2)*10:((vertical-1)/2)*10+5;
    state.map_x=float(x_start);
    // Match the source's iterative float additions.
    for(unsigned column=0;column<state.tile%unsigned(horizontal);++column) state.map_x-=10.0f;
    state.map_y=-float(y_start)*ratio;
    for(unsigned row=0;row<state.tile/unsigned(horizontal);++row) state.map_y+=10.0f*ratio;
    state.map_scale_x=state.map_scale_y=float(horizontal);
    return state;
}
std::array<double,2> coordinates(const scene::Container::TextureState& s,
    double u,double v,double x,double y,double aspect,double z,
    const runtime::PictureGeometry& picture,double draw_scale) {
    for(auto value:{s.x,s.y,s.rotation,s.scale_x,s.scale_y,s.center_x,s.center_y,s.rotation_x,s.rotation_y})
        if(!std::isfinite(value)) throw std::invalid_argument("nonfinite texture mapping");
    if(s.scale_x==0 || s.scale_y==0 || !std::isfinite(aspect) || aspect<=0)
        throw std::invalid_argument("invalid texture scale/aspect");
    if(s.type!=1 && s.type!=2)
        throw std::invalid_argument("unsupported texture coordinate generation: type="+std::to_string(s.type)+" rotX="+std::to_string(s.rotation_x)+" rotY="+std::to_string(s.rotation_y));
    const auto center=picture.center(),scale=picture.scaling();
    for(auto value:{center[0],center[1],scale[0],scale[1]})
        if(!std::isfinite(value)) throw std::invalid_argument("nonfinite picture mapping");
    if(scale[0]==0 || scale[1]==0 || !std::isfinite(draw_scale) || draw_scale<=0)
        throw std::invalid_argument("invalid picture mapping scale");
    // 667A30 ordinary still-picture branch. Cancel the raw 32767-domain
    // factors, retaining +8C draw scale and the signed-X/absolute-Y offsets.
    double a=s.type==1?x/100:draw_scale*u-double(center[0])*scale[0];
    double b=s.type==1?y/100:draw_scale*v-double(center[1])*std::abs(scale[1]);
    // 668B20: independent OBJECT_LINEAR planes, not a composed model rotation.
    // Stored sin/cos and glTexGenfv coefficients are floats. UV mapping ignores
    // these rotations; they only affect generated object coordinates.
    if(s.type==1 && (s.rotation_x!=0 || s.rotation_y!=0)) {
        const auto plane=[](float degrees,double coordinate,double depth) {
            // 464DF0/464E50 round radians before the sin/cos calls.
            const double angle=float(double(degrees)*(std::numbers::pi/180));
            const float c=float(double(float(std::cos(angle)))/100);
            const float d=float(double(float(std::sin(angle)))/100);
            return c*coordinate+d*depth;
        };
        a=plane(s.rotation_y,x,z);b=plane(s.rotation_x,y,z);
    }
    a-=s.x/10;b-=s.y/10;
    const auto radians=s.rotation*std::numbers::pi/180;
    const auto c=std::cos(radians),d=std::sin(radians);
    return {s.center_x/10+center[0]+(a*c-b*d)/(s.scale_x*double(scale[0])),
            s.center_y/10+center[1]+(a*d+b*c)/(s.scale_y*double(scale[1])*(s.type==1?aspect:1))};
}
}
