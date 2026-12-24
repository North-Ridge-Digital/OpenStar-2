#include "videlicet/geometry.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace videlicet;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
int main() {try {
    using geometry::cube;
    {
        // Default: step=1 (tesselation=1, lod=0 divisor=1), unbeveled 100^3
        // cube, all six faces shown -> one triangle strip per face.
        const auto mesh=cube({},0);
        check(mesh.primitives.size()==6,"default cube emits one strip per face");
        for(const auto& p:mesh.primitives) {
            check(p.mode==5,"cube strips are EV_TRIANGLE_STRIP");
            check(p.vertices.size()==4,"step=1 face strip has 2*(step+1) vertices");
            check(p.texcoords.size()==4,"face strips carry texcoords");
            check(p.colors.empty(),"Cube.cc never calls evColor -- no vertex colors");
            check(p.normal.has_value(),"every Cube strip carries its own evNormal");
        }
        // Front face (pushed first: normal (0,0,1) packs to {0,0,32767}) strip
        // order, hand-derived from generate-then-draw index arithmetic:
        // (50,-50,50), (50,50,50), (-50,-50,50), (-50,50,50).
        const auto& front=mesh.primitives.front();
        check(front.normal==std::array<std::int16_t,3>{0,0,32767},"front strip normal is +Z");
        check(front.vertices[0]==std::array<float,3>{50,-50,50},"front strip first vertex");
        check(front.vertices[1]==std::array<float,3>{50,50,50},"front strip second vertex");
        check(front.vertices[2]==std::array<float,3>{-50,-50,50},"front strip third vertex");
        check(front.vertices[3]==std::array<float,3>{-50,50,50},"front strip fourth vertex");
    }
    {
        // tesselation=2 at lod 0 -> step=2: two y-row strips per face, each
        // with 2*(step+1)=6 vertices.
        const auto mesh=cube({{"tesselation",2}},0);
        check(mesh.primitives.size()==12,"step=2 emits two strips per face");
        for(const auto& p:mesh.primitives) check(p.vertices.size()==6,"step=2 strip vertex count");
    }
    {
        // Hiding one face removes exactly its strip(s).
        const auto mesh=cube({{"Top",0}},0);
        check(mesh.primitives.size()==5,"hidden face is not emitted");
    }
    {
        // show_with_size_0=false with any zero dimension yields an empty mesh
        // (Cube.cc returns immediately after evNewGeom/evEndGeom with no strips).
        const auto mesh=cube({{"show_with_size_0",0},{"size_X",0}},0);
        check(mesh.primitives.empty(),"zero-size cube with show_with_size_0 off is empty");
        // The same zero size with show_with_size_0 left at its true default
        // still generates geometry (only degenerate along that axis).
        const auto shown=cube({{"size_X",0}},0);
        check(!shown.primitives.empty(),"zero-size cube with show_with_size_0 on still draws");
    }
    {
        // Negative size_Y mirrors into datacentery: Bottom(1)<->Top(2). A
        // negative-height Bottom-centered cube should match a positive-height
        // Top-centered cube of the same magnitude.
        const auto negative=cube({{"size_Y",-40},{"center_Y",1}},0);
        const auto positive=cube({{"size_Y",40},{"center_Y",2}},0);
        check(negative.primitives.size()==positive.primitives.size(),"negated-Y mirror topology");
        for(std::size_t i=0;i<negative.primitives.size();++i)
            check(negative.primitives[i].vertices==positive.primitives[i].vertices,
                  "negated size_Y + Bottom equals positive size_Y + Top");
    }
    {
        // bevel=10 < half of every 100 dimension: full topology, 6 faces +
        // 12 edge bevels + 8 corners = 26 strips (step=1, all faces shown).
        const auto mesh=cube({{"bevel",10}},0);
        check(mesh.primitives.size()==26,"beveled cube: 6 faces + 12 edges + 8 corners");
        // Edge and corner strips call no evTexCoord: the host's sticky current
        // coordinate (evTexCoord 49E020 / add_VNT 4B4E20) repeats the last face
        // vertex's, here the top face's last vertex (u 0, v 1).
        for(std::size_t i=6;i<mesh.primitives.size();++i) {
            check(mesh.primitives[i].texcoords.size()==mesh.primitives[i].vertices.size(),"bevel strips carry the sticky texcoord");
            for(const auto& t:mesh.primitives[i].texcoords) check(t==std::array<std::int16_t,2>{0,32767},"bevel texcoord is the last face texcoord");
        }
        check(mesh.primitives[5].texcoords.back()==std::array<std::int16_t,2>{0,32767},"top face ends at (0,1)");
        check(mesh.primitives[6].vertices.size()==4,"edge bevel strip has 2*(step+1) vertices");
        const auto& corner=mesh.primitives.back();
        check(corner.vertices.size()==3,"corner strip is a 3-vertex triangle");
    }
    {
        // bevel exceeding half of every (equal) dimension collapses to
        // only_corners: main faces and edges are skipped, only the 8 corner
        // triangles remain.
        const auto mesh=cube({{"bevel",60},{"size_X",100},{"size_Y",100},{"size_Z",100}},0);
        check(mesh.primitives.size()==8,"only_corners emits exactly the 8 corner triangles");
        for(const auto& p:mesh.primitives) check(p.vertices.size()==3,"only_corners strips are triangles");
    }
    {
        // only_corners requires equal X/Y/Z; an oversized bevel on an
        // unequal cube instead clamps per-axis without dropping to corners.
        const auto mesh=cube({{"bevel",60},{"size_X",100},{"size_Y",200},{"size_Z",100}},0);
        check(mesh.primitives.size()==26,"unequal-axis oversized bevel keeps full topology");
    }
    {
        // The 100011AF bevel gate reads the stored bevel, not the one clamped to
        // half a size: a negative size clamps the bevel below zero, yet the edge
        // strips and corners are still emitted.
        const auto mesh=cube({{"size_X",-100},{"bevel",10}},0);
        check(mesh.primitives.size()==26,"negative size: bevel gate on the stored parameter");
    }
    {
        // Registration ranges are GUI hints (Plugin::Load_Parameter 606290 and
        // Set_Parameter 6078F0 do not clamp): out-of-range values build geometry.
        check(cube({{"tesselation",0}},0).primitives.size()==6,"tesselation 0 builds step 1");
        check(cube({{"tesselation",101}},0).primitives.size()==6*101,"tesselation 101 accepted");
        check(cube({{"bevel",-1}},0).primitives.size()==6,"negative bevel: no bevel strips");
        check(cube({{"size_X",1001}},0).primitives.front().vertices[0][0]==500.5f,"size beyond the GUI range accepted");
        // LOD step truncates the double quotient: 8 / 1.6 is 4 (float division gives 5).
        check(cube({{"tesselation",8}},1).primitives.size()==6*4,"LOD step truncated in double");
        bool caught=false;try {cube({},6);} catch(const std::exception&){caught=true;}
        check(caught,"lod above 5 rejected");
        caught=false;try {cube({{"size_X",std::numeric_limits<float>::quiet_NaN()}},0);} catch(const std::exception&){caught=true;}
        check(caught,"nonfinite parameter rejected");
    }
    std::cout<<"Cube geometry tests passed\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<"Cube geometry test failure: "<<error.what()<<"\n";return 1;
}}
