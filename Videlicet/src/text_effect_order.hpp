#pragma once
#include <array>
#include <cmath>
#include <span>
#include <stdexcept>
#include <vector>
namespace videlicet::render::detail {
// 100014B0/10001530/10001D54: tolerance-based selection is not a strict
// weak ordering; do not pass this comparator to std::sort.
inline std::vector<std::size_t> textfx_position_order(
    std::span<const std::array<float,2>> points,float half_width,float half_height,unsigned mode) {
    if(mode>3 || !std::isfinite(half_width) || !std::isfinite(half_height))
        throw std::runtime_error("invalid TFxAlpha position order");
    for(const auto& p:points) if(!std::isfinite(p[0]) || !std::isfinite(p[1]))
        throw std::runtime_error("nonfinite TFxAlpha character position");
    std::vector<std::size_t> order;std::vector<bool> used(points.size());
    for(std::size_t n=0;n<points.size();++n) {
        float x=mode==0?9999999.f:-9999999.f,y=mode==3?9999999.f:-9999999.f;
        std::size_t best=points.size();
        for(std::size_t i=0;i<points.size();++i) if(!used[i]) {
            const auto [px,py]=points[i];
            const bool same_x=std::abs(double(px)-x)<=half_width;
            const bool same_y=std::abs(double(py)-y)<=half_height;
            const bool replace=mode==0?py>double(y)+half_height || (same_y && px<x):
                mode==1?py>double(y)+half_height || (same_y && px>x):
                mode==2?px>double(x)+half_width || (same_x && py>y):
                        px>double(x)+half_width || (same_x && py<y);
            if(replace) {best=i;x=px;y=py;}
        }
        if(best==points.size()) throw std::runtime_error("TFxAlpha order has no candidate within original sentinels");
        order.push_back(best);used[best]=true;
    }
    return order;
}
}
