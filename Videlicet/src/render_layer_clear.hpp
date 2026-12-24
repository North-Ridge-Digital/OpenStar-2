#pragma once
#include <array>
#include <optional>
#include <cstdint>
#include <stdexcept>

namespace videlicet::render::detail {
// RENDERER_BASE::zbuffer_clear 62D3B0. Layer presence is independent of
// mask value; duplicate scene pointers are counted as separate occupied slots.
using LayerMasks=std::array<std::optional<std::uint32_t>,13>;
template<class DepthWrite>
void clear_layer_depth(unsigned hardware,unsigned layer,const LayerMasks& masks,
                       DepthWrite&& depth_write) {
    if(layer>=masks.size()) throw std::invalid_argument("layer index outside renderer slots");
    if(hardware!=12 && hardware!=15) {
        if(!masks[layer]) throw std::invalid_argument("layer clear requires an occupied scene slot");
        depth_write(true);
        glStencilMask(0xff);
        glClearStencil(static_cast<GLint>(*masks[layer]));
        glClear(GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
        glStencilFunc(GL_NEVER,(~*masks[layer])&0xff,0xff);
        return;
    }
    unsigned occupied=0;
    for(const auto& mask:masks) occupied+=mask.has_value();
    // Original fixed endpoints at 8B1930/8B1938 are 1/3 and 2/3. The
    // partition branch divides 1 by occupied slots, not distinct scenes.
    if(layer==12 || (layer==6 && occupied==2))
        glDepthRange(0.0,1.0/static_cast<double>(occupied));
    else glDepthRange(1.0/3.0,2.0/3.0);
    depth_write(true);
    for(unsigned primary:{0u,6u,12u}) if(masks[primary]) {
        glStencilFunc(GL_NEVER,(~*masks[primary])&0xff,0xff);
        break;
    }
}
}
