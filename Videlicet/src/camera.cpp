#include "videlicet/camera.hpp"
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace videlicet::render {
unsigned subscene_camera_slot(const scene::SubsceneImage& image,unsigned default_slot) {
    if(image.viewer!=0 && image.viewer!=4)
        throw std::invalid_argument("subscene viewer does not select an ordinary camera");
    const auto slot=image.camera==0?default_slot:image.camera-1;
    if(slot>=16) throw std::invalid_argument("invalid subscene camera number");
    return slot;
}
double camera_aspect(const scene::Scene& scene,double output_aspect) {
    switch(scene.camera_aspect) {
        case 1: return 1.3333334f;
        case 2: case 3: return 1.7777778f;
        case 4:
            if(!scene.custom_camera_aspect) throw std::invalid_argument("custom camera aspect missing");
            return *scene.custom_camera_aspect;
        default: return output_aspect;
    }
}
std::array<double,4> camera_frustum(const scene::Camera& camera,double display_aspect,bool vertical_aspect) {
    if(!std::isfinite(display_aspect) || display_aspect<=0 ||
       !std::isfinite(camera.near_clip) || !std::isfinite(camera.far_clip) ||
       camera.near_clip<=0 || camera.far_clip<=camera.near_clip)
        throw std::invalid_argument("invalid camera aspect or clip planes");
    if(camera.projection==2) {
        const double bottom=camera.ortho_bounds[2],top=camera.ortho_bounds[3];
        if(!std::isfinite(bottom) || !std::isfinite(top) || bottom==top)
            throw std::invalid_argument("invalid orthographic camera bounds");
        return {bottom*display_aspect,top*display_aspect,bottom,top};
    }
    if(camera.projection!=0) throw std::invalid_argument("unsupported camera projection");
    if(
       !std::isfinite(camera.fovy) || camera.fovy<=0 || camera.fovy>=180 ||
       !std::isfinite(camera.center_x_percent) || !std::isfinite(camera.center_y_percent))
        throw std::invalid_argument("invalid camera frustum parameter");
    double top=std::tan(camera.fovy*std::numbers::pi/360)*camera.near_clip;
    const double right=vertical_aspect?top*4/3:top*display_aspect;
    if(vertical_aspect) top=right/display_aspect;
    // Load 627D30 converts percent to half-output pixels; recompute 621400
    // divides by that same half-output extent before shifting both planes.
    const double dx=right*camera.center_x_percent/100,dy=top*camera.center_y_percent/100;
    return {-right-dx,right-dx,-top-dy,top-dy};
}
std::array<float,16> camera_view(const scene::Camera& camera) {
    for(float value:{camera.pan,camera.tilt,camera.twist,
                     camera.position.x,camera.position.y,camera.position.z})
        if(!std::isfinite(value)) throw std::invalid_argument("non-finite camera view parameter");
    std::array<float,16> m{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    // Rendercamera::recompute_matrices 621400: Rz(twist)*Rx(-tilt)*Ry(-pan)*T(-p).
    // IDA verifies Matrix::rotate_* multiplies degrees by __basedata.lfData[2].
    const auto rotate=[&](int a,int b,float angle) {
        const float radians=angle*std::numbers::pi_v<float>/180;
        const float c=std::cos(radians),s=std::sin(radians);
        for(int row=0;row<4;++row) {
            const float x=m[a*4+row],y=m[b*4+row];
            m[a*4+row]=x*c+y*s;m[b*4+row]=y*c-x*s;
        }
    };
    rotate(0,1,camera.twist);
    rotate(1,2,-camera.tilt);
    rotate(2,0,-camera.pan);
    for(int row=0;row<4;++row)
        m[12+row]-=m[row]*camera.position.x+m[4+row]*camera.position.y+m[8+row]*camera.position.z;
    return m;
}
}
