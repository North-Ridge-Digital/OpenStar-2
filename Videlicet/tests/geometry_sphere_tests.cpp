#include "videlicet/geometry.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace videlicet;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
static float len(const std::array<float,3>& v) {return std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);}
int main() {try {
    using geometry::sphere;
    {
        // Defaults (Sphere.cc): tesselation=40, LOD 0 (div 1.0) -> step 40. One
        // triangle strip per latitude band (40), each with step+1=41 longitude
        // pairs = 82 vertices, with matching per-vertex normals and texcoords.
        const auto mesh=sphere({},0);
        check(mesh.size()==40,"default sphere has one strip per latitude band");
        for(const auto& strip:mesh) {
            check(strip.primitive.mode==5,"strip mode is EV_TRIANGLE_STRIP");
            check(strip.primitive.vertices.size()==82,"strip has 41 vertex pairs");
            check(strip.normals.size()==82 && strip.primitive.texcoords.size()==82,"normal and texcoord per vertex");
            check(strip.primitive.colors.empty(),"sphere has no vertex colours");
        }
        // Every vertex lies on the radius-50 sphere.
        for(const auto& strip:mesh) for(const auto& v:strip.primitive.vertices)
            check(std::abs(len(v)-50.0f)<0.01f,"vertex is on the radius-50 sphere");
        // Poles: the first strip starts at the south pole row (y=-50), the last
        // strip ends at the north pole row (y=+50).
        check(std::abs(mesh.front().primitive.vertices[0][1]+50.0f)<0.01f,"first strip starts at the -Y pole");
        check(std::abs(mesh.back().primitive.vertices[1][1]-50.0f)<0.01f,"last strip ends at the +Y pole");
        // Normals equal the (unit) direction of the vertex from the centre.
        const auto& strip=mesh[10];
        for(std::size_t i=0;i<strip.primitive.vertices.size();++i) {
            const auto& v=strip.primitive.vertices[i];
            const auto& n=strip.normals[i];
            check(std::abs(n[0]/32767.0f-v[0]/50.0f)<0.01f && std::abs(n[1]/32767.0f-v[1]/50.0f)<0.01f &&
                  std::abs(n[2]/32767.0f-v[2]/50.0f)<0.01f,"normal matches vertex direction");
        }
    }
    {
        // Texture mode 0 (Absolute): u falls from 1 at lon=0 to 0 at lon=step;
        // v is the latitude fraction, offset row first then current row.
        const auto mesh=sphere({{"tesselation",4}},0);
        check(mesh.size()==4,"tesselation 4 gives 4 bands");
        const auto& tc=mesh[1].primitive.texcoords; // lat=2: ty_offset=0.25, ty=0.5
        check(tc.size()==10,"4 steps -> 5 pairs");
        check(tc[0][0]==geometry::pack_texture_coordinate(1.0f) && tc[8][0]==geometry::pack_texture_coordinate(0.0f),
              "absolute u spans 1..0 over the longitude");
        check(tc[0][1]==geometry::pack_texture_coordinate(0.25f) && tc[1][1]==geometry::pack_texture_coordinate(0.5f),
              "v is offset row then current row");
    }
    {
        // Texture modes 1 and 2 scale u by the open angle; with angle_lon=180,
        // factor=0.5: Relative starts at 0.5, Centred at 0.5+(1-0.5)/2=0.75.
        const auto relative=sphere({{"tesselation",4},{"angle_lon",180},{"texture",1}},0);
        const auto centred=sphere({{"tesselation",4},{"angle_lon",180},{"texture",2}},0);
        check(relative[0].primitive.texcoords[0][0]==geometry::pack_texture_coordinate(0.5f),"relative starts at 1-factor");
        check(centred[0].primitive.texcoords[0][0]==geometry::pack_texture_coordinate(0.75f),"centred starts at 0.5+(1-factor)/2");
        // The strip end of the relative mapping reaches 0, centred reaches 0.25.
        check(relative[0].primitive.texcoords[8][0]==geometry::pack_texture_coordinate(0.0f),"relative ends at 0");
        check(centred[0].primitive.texcoords[8][0]==geometry::pack_texture_coordinate(0.25f),"centred ends at start-(1-factor)");
    }
    {
        // Open angle: angle_lon=0 is a full sweep (open_lon=2*pi), so the last
        // longitude column coincides with the first (a closed seam); a half
        // open sphere (angle 180) has open_lon=pi, so it does not close.
        const auto closed=sphere({{"tesselation",8}},0);
        const auto& s=closed[3].primitive.vertices;
        check(std::abs(s[0][0]-s[s.size()-2][0])<0.01f && std::abs(s[0][2]-s[s.size()-2][2])<0.01f,"full sweep closes the seam");
        const auto half=sphere({{"tesselation",8},{"angle_lon",180}},0);
        const auto& h=half[3].primitive.vertices;
        check(std::abs(h[0][0]-h[h.size()-2][0])>1.0f || std::abs(h[0][2]-h[h.size()-2][2])>1.0f,"half sweep leaves the seam open");
    }
    {
        // LOD divisor table {1,1.6,2,2.6,4,5.3}: tesselation 40 -> 40,24,20,15,10,7
        // steps (_PLUGIN_NEW_GEOM 100010D0 truncates the double quotient: 40 / 1.6f is
        // 24.99999); steps below 3 clamp to 3.
        const int expected[6]={40,24,20,15,10,7};
        for(unsigned lod=0;lod<6;++lod)
            check(int(sphere({},lod).size())==expected[lod],"LOD divisor step count");
        check(sphere({{"tesselation",3}},5).size()==3,"step clamps to a minimum of 3");
        check(sphere({{"tesselation",3}},9).size()==3,"out-of-range LOD uses the last divisor");
    }
    {
        // Rotation only shifts the longitude origin: the pole rows are unchanged
        // but an equator vertex moves.
        const auto base=sphere({{"tesselation",8}},0);
        const auto rotated=sphere({{"tesselation",8},{"rotation_lon",90}},0);
        check(std::abs(base[3].primitive.vertices[0][1]-rotated[3].primitive.vertices[0][1])<0.001f,"rotation keeps latitude");
        check(std::abs(base[3].primitive.vertices[0][0]-rotated[3].primitive.vertices[0][0])>1.0f ||
              std::abs(base[3].primitive.vertices[0][2]-rotated[3].primitive.vertices[0][2])>1.0f,"rotation moves longitude");
    }
    {
        bool caught=false;
        try {sphere({{"tesselation",std::numeric_limits<float>::quiet_NaN()}},0);} catch(const std::exception&) {caught=true;}
        check(caught,"nonfinite parameter rejected");
    }
    std::cout<<"Sphere tests passed\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<"Sphere test failure: "<<error.what()<<"\n";return 1;
}}
