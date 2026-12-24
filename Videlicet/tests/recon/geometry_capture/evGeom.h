#pragma once
#include <array>
#include <vector>
#define EV_TRIANGLE_MESH 2
#define EV_TRIANGLE_STRIP 1
#define EV_TRIANGLE_FAN 2
namespace capture {
struct Batch {unsigned mode;std::vector<std::array<float,3>> vertices;std::vector<std::array<float,2>> uv;std::vector<unsigned long> colors;};
inline std::vector<Batch> batches;
inline std::vector<std::vector<std::array<float,2>>> outlines;
inline bool outline=false;
inline std::array<float,2> uv{};
inline unsigned long color=0xffffffff;
inline bool colored=false;
}
inline void evNewGeom(const char*,int,bool,bool,bool colored) {
    capture::batches.clear();capture::outlines.clear();capture::outline=false;
    capture::colored=colored;
}
inline void evEndGeom() {}
inline void evNewMesh(int mode) {capture::outline=false;capture::batches.push_back({mode==EV_TRIANGLE_STRIP?5u:6u,{},{}});}
inline void evNewOutline() {capture::outline=true;capture::outlines.emplace_back();}
inline void evNormal(float,float,float) {}
inline void evColor(unsigned long value) {capture::color=value;}
inline void evTexCoord(float u,float v) {capture::uv={u,v};}
inline void evVertex(float x,float y,float z) {
    if(capture::outline) capture::outlines.back().push_back({x,y});
    else {capture::batches.back().vertices.push_back({x,y,z});capture::batches.back().uv.push_back(capture::uv);
        if(capture::colored) capture::batches.back().colors.push_back(capture::color);}
}
