#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <stdexcept>
#include "videlicet/scene.hpp"

namespace videlicet::runtime {
// Maxsize.evp (SDK "Tools" plugin, no PDB) PLUGIN_EXEC_PER_FIELD 1000111B.
// Parameters, in registration order (PLUGIN_INIT 10001000): DEFAULT_SCALE_X,
// DEFAULT_SCALE_Y (float, 1.0), WIDTH_X (float "Max Width", 1000.0), SCALEY
// (bool, 0), plus an "Initialize text scale" push button.
//
// Each field the plugin, on its own container:
//   1. reads the container scaling (x0,y0,z),
//   2. sets scaling to (DEFAULT_SCALE_X, DEFAULT_SCALE_Y, z),
//   3. measures the container's local bounding box (api__container_get_bounding_box
//      5EB0A0 -> CONTAINER::calculate_bounding_box 58AB30: own transform excluded,
//      so the width is at unit scale), width = xmax - xmin,
//   4. if width > WIDTH_X: scale x by WIDTH_X/width (and y too when SCALEY,
//      otherwise y is restored to the value read in step 1, not the default).
// The plugin's working copies of the three parameters are refreshed by
// PLUGIN_INIT_FUNCTION (run on the first execute, FUNC_PLUGIN::execute 5C2E20,
// after the scene's parameters are loaded), PLUGIN_CHANGED_CALLBACK and the
// button (PLUGIN_EXEC_ACTION 1), so they always equal the current parameters.
struct MaxsizeParameters {
    float default_scale_x=1,default_scale_y=1,max_width=1000;
    bool scale_y=false;
};
// `previous` is the container scaling before the plugin runs; `x_range` is the
// local bounding box {xmin,xmax}, absent when the container has no geometry
// (the original ignores calculate_bounding_box's failure and reads
// uninitialized stack floats; no shrink is applied here).
inline scene::Vec3 maxsize_scaling(const MaxsizeParameters& p,scene::Vec3 previous,std::optional<std::array<float,2>> x_range) {
    for(float value:{p.default_scale_x,p.default_scale_y,p.max_width,previous.x,previous.y,previous.z})
        if(!std::isfinite(value)) throw std::runtime_error("nonfinite Maxsize input");
    scene::Vec3 result{p.default_scale_x,p.default_scale_y,previous.z};
    if(!x_range) return result;
    if(!std::isfinite((*x_range)[0]) || !std::isfinite((*x_range)[1])) throw std::runtime_error("nonfinite Maxsize bounds");
    // x87 evaluation: the width is a difference of two stored floats and each
    // scale is (current * max) / width, rounded to float when stored.
    const double w=double((*x_range)[1])-double((*x_range)[0]);
    if(w>double(p.max_width)) {
        result.x=float(double(p.default_scale_x)*double(p.max_width)/w);
        result.y=p.scale_y?float(double(p.default_scale_y)*double(p.max_width)/w):previous.y;
    }
    return result;
}
}
