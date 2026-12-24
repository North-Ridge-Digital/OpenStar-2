#include "videlicet/geometry.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace videlicet;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
int main() {try {
    using geometry::cylinder;
    {
        // Defaults: height=diameter=100, corners=80, full 360 sweep, no
        // bevel/hole. step=corners/div[0]=80. Outside wall is one strip of
        // step+1=81 rungs (162 vertices); flat top/bottom (no bevel, no
        // hole) are triangle fans of 1 center + 81 rim vertices = 82 each.
        const auto mesh=cylinder({},0);
        check(mesh.size()==3,"default cylinder produces outside wall + top fan + bottom fan");
        check(mesh[0].primitive.mode==5 && mesh[0].primitive.vertices.size()==162,"outside wall strip vertex count");
        check(mesh[0].normals.size()==162,"outside wall normal count matches vertices");
        check(mesh[1].primitive.mode==6 && mesh[1].primitive.vertices.size()==82,"top fan vertex count");
        check(mesh[2].primitive.mode==6 && mesh[2].primitive.vertices.size()==82,"bottom fan vertex count");
        // Outside-wall normals are unit-length (cos/sin pairs, y=0).
        for(const auto& n:mesh[0].normals) {
            const float x=n[0]/32767.0f,y=n[1]/32767.0f,z=n[2]/32767.0f;
            check(y==0.0f,"outside wall normal has zero Y component");
            check(std::abs(std::sqrt(x*x+y*y+z*z)-1.0f)<0.01f,"outside wall normal is unit length");
        }
        // Top fan center then rim: apex at (0,size/2,0), rim on the outer radius.
        check(mesh[1].primitive.vertices[0][1]>49.9f,"top fan center vertex is at +height/2");
        check(mesh[2].primitive.vertices[0][1]<-49.9f,"bottom fan center vertex is at -height/2");
    }
    {
        // show_with_size_0=false collapses to an empty geometry when any of
        // height/diameter/angle is exactly zero, matching Cylinder.cc's
        // early-return guard (checked before any clamping/negation logic).
        check(cylinder({{"height",0},{"show_with_size_0",0}},0).empty(),"zero height with show_with_size_0=0 is empty");
        check(cylinder({{"diameter",0},{"show_with_size_0",0}},0).empty(),"zero diameter with show_with_size_0=0 is empty");
        check(cylinder({{"angle",0},{"show_with_size_0",0}},0).empty(),"zero angle with show_with_size_0=0 is empty");
        // Without the flag disabled, zero size still produces geometry (the
        // default show_with_size_0=true keeps the guard from firing).
        check(!cylinder({{"height",0}},0).empty(),"zero height with default show_with_size_0=1 still emits geometry");
    }
    {
        // Bevel + hole (both under their only_corners clamps): inside wall,
        // vertex-color-free strip caps (not fans, since hole!=0), plus 4
        // bevel faces (top/bottom outer/inner), on top of the outside wall.
        const auto mesh=cylinder({{"bevel",10},{"hole",30}},0);
        check(mesh.size()==8,"beveled hollow cylinder: outside+inside+top+bottom+4 bevel faces");
        for(const auto& primitive:mesh) check(primitive.primitive.mode==5,"beveled hollow cylinder has no triangle fans");
    }
    {
        // A 180-degree partial sweep adds two flat radial side planes (each
        // 4 vertices in the bevel=0/hole=0 case) on top of the outside wall
        // and flat top/bottom fans.
        const auto mesh=cylinder({{"angle",180}},0);
        check(mesh.size()==5,"partial sweep adds two side planes");
        check(mesh[3].primitive.vertices.size()==4 && mesh[4].primitive.vertices.size()==4,"side plane vertex counts");
    }
    {
        // LOD increases the divisor (div[5]=5.3), coarsening step and so
        // reducing the outside wall's vertex count relative to LOD 0.
        const auto fine=cylinder({},0);
        const auto coarse=cylinder({},5);
        check(coarse[0].primitive.vertices.size()<fine[0].primitive.vertices.size(),"higher LOD coarsens tessellation");
        // 1000121B truncates double quotients: 80 / 1.6f -> 49 (wall 2*(49+1)), and the
        // partial-sweep step 16 / (360 / 315) -> 14 (float division gives 13).
        check(cylinder({{"corners",80}},1)[0].primitive.vertices.size()==100,"Cylinder LOD step truncated in double");
        check(cylinder({{"corners",16},{"angle",315}},0)[0].primitive.vertices.size()==30,"Cylinder partial step truncated in double");
    }
    {
        // Nonfinite parameters reject, matching the other geometry plugins'
        // precedent (Rectangle/Fade_Rectangle).
        bool caught=false;
        try {cylinder({{"height",std::numeric_limits<float>::quiet_NaN()}},0);} catch(const std::exception&) {caught=true;}
        check(caught,"nonfinite Cylinder parameter rejected");
    }
    std::cout<<"Cylinder tests passed\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<"Cylinder test failure: "<<error.what()<<"\n";return 1;
}}
