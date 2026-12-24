#include "videlicet/geometry.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace videlicet::geometry {
unsigned resolve_detail(unsigned setting,float lod_scale,float size,
                        const std::array<float,16>& combined,unsigned output_width,
                        int renderer_type,unsigned previous) {
    if(!std::isfinite(size)) throw std::invalid_argument("nonfinite geometry size");
    if(size<=0) return previous;
    if(setting!=999) return setting;
    if(!std::isfinite(lod_scale)) throw std::invalid_argument("nonfinite LOD scale");
    for(auto value:combined) if(!std::isfinite(value)) throw std::invalid_argument("nonfinite LOD matrix");
    const float x=combined[1]*combined[1]+combined[0]*combined[0]+combined[2]*combined[2];
    const float y=combined[5]*combined[5]+combined[4]*combined[4]+combined[6]*combined[6];
    const float z=combined[9]*combined[9]+combined[8]*combined[8]+combined[10]*combined[10];
    const float maximum=std::max({x,y,z});
    // Original IEEE division behavior is intentional for a collapsed transform.
    const float scale=1.0-lod_scale/100.0;
    const float metric=combined[14]*combined[14]/(maximum*size*size)*scale*scale;
    if(renderer_type==25 || renderer_type==24 || renderer_type==23 ||
       renderer_type==20 || renderer_type==21 || renderer_type==17) {
        if(metric>90.0) return 2;
        if(metric>30.0) return 1;
        return 0;
    }
    const std::array<double,5> limits=output_width<=1279
        ?std::array<double,5>{0.390625,1.5625,6.25,25,100}
        :std::array<double,5>{0.97,3.76,18.49,65,300};
    for(unsigned level=5;level>0;--level) if(metric>limits[level-1]) return level;
    return 0;
}
}
