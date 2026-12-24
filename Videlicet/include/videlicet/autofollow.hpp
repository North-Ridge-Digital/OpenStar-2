#pragma once
#include <cmath>
#include <initializer_list>
#include <stdexcept>

namespace videlicet::runtime {
// Autofollow.evp PLUGIN_EXEC_PER_FIELD 10001140, single-axis cases 0/1/2.
// Bounds are LOCAL subtree extents. Position/scale come from the referenced
// container's local transform; no world-coordinate conversion is performed.
inline float autofollow_axis(float reference_position,float reference_extent,float reference_scale,
                             float own_extent,float own_scale,int previous_center,int local_center,
                             bool negative,float distance,float maximum,float progress) {
    if(previous_center<0 || previous_center>2 || local_center<0 || local_center>2)
        throw std::runtime_error("invalid Autofollow center");
    for(float value:{reference_position,reference_extent,reference_scale,own_extent,own_scale,distance,maximum,progress})
        if(!std::isfinite(value)) throw std::runtime_error("nonfinite Autofollow input");
    const float ref_signed=std::abs(reference_extent)*reference_scale;
    const float own_signed=std::abs(own_extent)*own_scale;
    float minimum;
    if(!negative) {
        const float ref_offset=previous_center==0?ref_signed:previous_center==1?std::abs(ref_signed)*0.5f:0;
        const float own_offset=local_center==0?0:local_center==1?std::abs(own_signed)*0.5f:std::abs(own_signed);
        minimum=reference_position+ref_offset+own_offset+distance;
    } else {
        const float ref_offset=previous_center==0?0:previous_center==1?std::abs(ref_signed)*0.5f:std::abs(ref_signed);
        const float own_offset=local_center==0?own_signed:local_center==1?std::abs(own_signed)*0.5f:0;
        minimum=reference_position-ref_offset-own_offset-distance;
    }
    const float endpoint=reference_position+(negative?-maximum:maximum);
    const float result=static_cast<float>(minimum+double(progress)*(endpoint-minimum)/100.0);
    if(!std::isfinite(result)) throw std::runtime_error("nonfinite Autofollow result");
    return result;
}
}
