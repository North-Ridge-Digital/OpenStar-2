#include "videlicet/geometry.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace videlicet::geometry {
namespace {
struct Point{float x,y,z;};
struct TexPoint{float x,y;};
std::array<std::int16_t,3> pack_normal(std::array<float,3> n) {
    std::array<std::int16_t,3> packed{};
    for(unsigned k=0;k<3;++k) packed[k]=static_cast<std::int16_t>(n[k]*32767.0);
    return packed;
}
}
// G:\viz\plugin\Src\Cube.cc PLUGIN_NEW_GEOM: a tessellated, optionally
// beveled cube. Six independently-hideable faces, twelve edge bevels, and
// eight corner triangles when beveled. Bevel/corner strips call no evTexCoord,
// but the host's texture coordinate is a sticky current value: GEOM_PLUGIN::evTexCoord
// 49E020 only writes EV_SUBGEOM::cur_texcoord, and evVertex 49DF80 appends it with every
// vertex (add_VNT 4B4E20, the subgeometry was opened with texcoords by evNewGeom 49DD70).
// Those vertices therefore repeat the last face vertex's coordinate. When the
// bevel consumes an entire edge on a cube with equal X/Y/Z size, only the
// eight corner triangles are emitted ("only_corners") -- preserved exactly,
// not "fixed."
PolygonMesh cube(const std::map<std::string,float>& parameters,unsigned lod) {
    const auto get=[&](const char* name,float fallback) {
        auto it=parameters.find(name);const float v=it==parameters.end()?fallback:it->second;
        if(!std::isfinite(v)) throw std::invalid_argument("nonfinite Cube parameter");
        return v;
    };
    if(lod>5) throw std::invalid_argument("invalid Cube LOD");
    constexpr float divisors[]{1,1.6f,2,2.6f,4,5.3f};
    const float tesselation_f=get("tesselation",1);
    if(tesselation_f!=std::floor(tesselation_f)) throw std::invalid_argument("non-integral Cube tesselation");
    // Registration ranges are GUI hints: Plugin::Load_Parameter 606290 / Set_Parameter 6078F0
    // store values unclamped. The step is int(double(tesselation) / divisor), at least 1.
    const int step=std::max(1,int(double(tesselation_f)/double(divisors[lod])));

    const bool show_with_size_0=get("show_with_size_0",1)!=0;
    const bool show_top=get("Top",1)!=0,show_bottom=get("Bottom",1)!=0;
    const bool show_front=get("Front",1)!=0,show_back=get("Back",1)!=0;
    const bool show_left=get("Left",1)!=0,show_right=get("Right",1)!=0;
    int datacentery=int(get("center_Y",0)); // 0=Center,1=Bottom,2=Top

    float datasizex=get("size_X",100),datasizey=get("size_Y",100),datasizez=get("size_Z",100);

    PolygonMesh mesh;
    if(!show_with_size_0 && (datasizex==0 || datasizey==0 || datasizez==0)) return mesh;

    if(datasizey<0) {
        datasizey=-datasizey;
        datacentery=datacentery==1?2:(datacentery==2?1:datacentery);
    }

    float bevel=get("bevel",0);
    // Cube.evp PLUGIN_NEW_GEOM 100011AF gates the bevel strips and corners on the
    // stored parameter (data+20), not on the bevel clamped to half a size below.
    const float data_bevel=bevel;
    bool only_corners=false;
    if(bevel>datasizex/2.0f) {only_corners=true;bevel=datasizex/2.0f;}
    if(bevel>datasizey/2.0f) {only_corners=true;bevel=datasizey/2.0f;}
    if(bevel>datasizez/2.0f) {only_corners=true;bevel=datasizez/2.0f;}
    if(only_corners && (datasizex!=datasizey || datasizex!=datasizez)) only_corners=false;

    const float boarderx=datasizex/2.0f,bevel_boarderx=datasizex/2.0f-bevel,sizex=datasizex-bevel*2.0f;
    const float boardery=datasizey/2.0f,bevel_boardery=datasizey/2.0f-bevel,sizey=datasizey-bevel*2.0f;
    const float boarderz=datasizez/2.0f,bevel_boarderz=datasizez/2.0f-bevel,sizez=datasizez-bevel*2.0f;
    float offsety=0;
    if(datacentery==1) offsety=boardery;
    if(datacentery==2) offsety=-boardery;

    const int n=(step+1)*(step+1);
    std::vector<Point> v(n*6);
    std::vector<TexPoint> tc(n*6);
    const float fx=sizex/step,fy=sizey/step,fz=sizez/step;
    int vert=0;
    // front
    for(int y=0;y<=step;++y) for(int x=0;x<=step;++x) {
        v[vert]={fx*x-bevel_boarderx,fy*y-bevel_boardery+offsety,boarderz};
        tc[vert]={1.0f/step*x,1.0f/step*y};++vert;
    }
    // left
    for(int y=0;y<=step;++y) for(int z=0;z<=step;++z) {
        v[vert]={-boarderx,fy*y-bevel_boardery+offsety,fz*z-bevel_boarderz};
        tc[vert]={1.0f/step*z,1.0f/step*y};++vert;
    }
    // right
    for(int y=0;y<=step;++y) for(int z=step;z>=0;--z) {
        v[vert]={boarderx,fy*y-bevel_boardery+offsety,fz*z-bevel_boarderz};
        tc[vert]={1.0f-1.0f/step*z,1.0f/step*y};++vert;
    }
    // back
    for(int y=0;y<=step;++y) for(int x=step;x>=0;--x) {
        v[vert]={fx*x-bevel_boarderx,fy*y-bevel_boardery+offsety,-boarderz};
        tc[vert]={1.0f-1.0f/step*x,1.0f/step*y};++vert;
    }
    // bottom
    for(int z=0;z<=step;++z) for(int x=0;x<=step;++x) {
        v[vert]={fx*x-bevel_boarderx,-boardery+offsety,fz*z-bevel_boarderz};
        tc[vert]={1.0f/step*x,1.0f/step*z};++vert;
    }
    // top
    for(int z=step;z>=0;--z) for(int x=0;x<=step;++x) {
        v[vert]={fx*x-bevel_boarderx,boardery+offsety,fz*z-bevel_boarderz};
        tc[vert]={1.0f/step*x,1.0f-1.0f/step*z};++vert;
    }

    const int offsetfront=0,offsetleft=n,offsetright=n*2,offsetback=n*3,offsetbottom=n*4,offsettop=n*5;

    const auto push_face=[&](std::array<float,3> normal,int base) {
        auto& p=mesh.primitives.emplace_back();p.mode=5;p.normal=pack_normal(normal); // EV_TRIANGLE_STRIP
        for(int x=step;x>=0;--x) {
            p.texcoords.push_back({pack_texture_coordinate(tc[base+x].x),pack_texture_coordinate(tc[base+x].y)});
            p.vertices.push_back({v[base+x].x,v[base+x].y,v[base+x].z});
            p.texcoords.push_back({pack_texture_coordinate(tc[base+x+step+1].x),pack_texture_coordinate(tc[base+x+step+1].y)});
            p.vertices.push_back({v[base+x+step+1].x,v[base+x+step+1].y,v[base+x+step+1].z});
        }
    };
    if(!only_corners) {
        if(show_front) for(int y=0;y<step;++y) push_face({0,0,1},offsetfront+y*(step+1));
        if(show_left) for(int y=0;y<step;++y) push_face({-1,0,0},offsetleft+y*(step+1));
        if(show_right) for(int y=0;y<step;++y) push_face({1,0,0},offsetright+y*(step+1));
        if(show_back) for(int y=0;y<step;++y) push_face({0,0,-1},offsetback+y*(step+1));
        if(show_bottom) for(int y=0;y<step;++y) push_face({0,-1,0},offsetbottom+y*(step+1));
        if(show_top) for(int y=0;y<step;++y) push_face({0,1,0},offsettop+y*(step+1));
    }

    // The sticky evTexCoord value at the first bevel vertex: the last face vertex's
    // coordinate. INFERRED: with every face hidden (or only_corners) the original repeats
    // whatever the subgeometry held from an earlier build (EV_SUBGEOM::clear 4B4A40 does not
    // reset cur_texcoord; a new EV_SUBGEOM 4B4960 starts at 0,0); a fresh geometry is modelled.
    std::array<std::int16_t,2> sticky{0,0};
    for(const auto& p:mesh.primitives) if(!p.texcoords.empty()) sticky=p.texcoords.back();
    if(data_bevel>0.0f) {
        constexpr float d=0.70710678f;
        const auto edge=[&](std::array<float,3> normal,auto&& indices) {
            auto& p=mesh.primitives.emplace_back();p.mode=5;p.normal=pack_normal(normal);
            for(int y=0;y<=step;++y) {
                const auto [a,b]=indices(y);
                p.vertices.push_back({v[a].x,v[a].y,v[a].z});
                p.vertices.push_back({v[b].x,v[b].y,v[b].z});
            }
            p.texcoords.assign(p.vertices.size(),sticky);
        };
        if(!only_corners) {
            if(show_left && show_front) edge({-d,0,d},[&](int y){return std::pair{offsetleft+y*(step+1)+step,offsetfront+y*(step+1)};});
            if(show_right && show_front) edge({d,0,d},[&](int y){return std::pair{offsetfront+y*(step+1)+step,offsetright+y*(step+1)};});
            if(show_right && show_back) edge({d,0,-d},[&](int y){return std::pair{offsetright+y*(step+1)+step,offsetback+y*(step+1)};});
            if(show_left && show_back) edge({-d,0,-d},[&](int y){return std::pair{offsetback+y*(step+1)+step,offsetleft+y*(step+1)};});
            if(show_top && show_front) edge({0,d,d},[&](int y){int x=step-y;return std::pair{offsetfront+(step+1)*(step+1)-1-y,offsettop+x};});
            if(show_top && show_right) edge({d,d,0},[&](int y){return std::pair{offsetright+(step+1)*(step+1)-1-y,offsettop+(step-y)*(step+1)+step};});
            if(show_left && show_top) edge({-d,d,0},[&](int y){return std::pair{offsetleft+(step+1)*(step+1)-1-y,offsettop+y*(step+1)};});
            if(show_top && show_back) edge({0,d,-d},[&](int y){return std::pair{offsetback+(step+1)*(step+1)-1-y,offsettop+(step+1)*(step+1)-1-step+y};});
            if(show_bottom && show_front) edge({0,-d,d},[&](int y){int x=step-y;return std::pair{offsetbottom+(step+1)*(step+1)-1-y,offsetfront+x};});
            if(show_left && show_bottom) edge({-d,-d,0},[&](int y){int x=step-y;return std::pair{offsetbottom+(step+1)*x,offsetleft+x};});
            if(show_right && show_bottom) edge({d,-d,0},[&](int y){return std::pair{offsetbottom+y*(step+1)+step,offsetright+step-y};});
            if(show_back && show_bottom) edge({0,-d,-d},[&](int y){return std::pair{offsetbottom+y,offsetback+step-y};});
        }
        const auto corner=[&](std::array<float,3> normal,int a,int b,int c) {
            auto& p=mesh.primitives.emplace_back();p.mode=5;p.normal=pack_normal(normal);
            for(int idx:{a,b,c}) p.vertices.push_back({v[idx].x,v[idx].y,v[idx].z});
            p.texcoords.assign(p.vertices.size(),sticky);
        };
        if(show_top && show_front && show_left)
            corner({-d,d,d},offsetfront+(step+1)*(step+1)-1-step,offsettop,offsetleft+(step+1)*(step+1)-1);
        if(show_top && show_front && show_right)
            corner({d,d,d},offsetright+(step+1)*(step+1)-1-step,offsettop+step,offsetfront+(step+1)*(step+1)-1);
        if(show_top && show_back && show_right)
            corner({d,d,-d},offsetback+(step+1)*(step+1)-1-step,offsettop+(step+1)*(step+1)-1,offsetright+(step+1)*(step+1)-1);
        if(show_top && show_back && show_left)
            corner({-d,d,-d},offsetleft+(step+1)*(step+1)-1-step,offsettop+(step+1)*(step+1)-1-step,offsetback+(step+1)*(step+1)-1);
        if(show_bottom && show_front && show_left)
            corner({-d,-d,d},offsetbottom+(step+1)*(step+1)-1-step,offsetfront,offsetleft+step);
        if(show_bottom && show_front && show_right)
            corner({d,-d,d},offsetbottom+(step+1)*(step+1)-1,offsetright,offsetfront+step);
        if(show_bottom && show_back && show_right)
            corner({d,-d,-d},offsetbottom+step,offsetback,offsetright+step);
        if(show_bottom && show_back && show_left)
            corner({-d,-d,-d},offsetbottom,offsetleft,offsetback+step);
    }
    return mesh;
}
}
