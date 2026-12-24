#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace videlicet::render::detail {
// MSVCR71 rand 7C366BE9: caller owns the emulated CRT-thread state.
inline std::uint32_t textfx_random_next(std::uint32_t& state) {
    state=state*0x343fdu+0x269ec3u;
    return (state>>16)&0x7fffu;
}
inline std::vector<std::size_t> textfx_random_order(std::size_t count,std::uint32_t& state) {
    if(count>std::size_t(std::numeric_limits<std::int32_t>::max()))
        throw std::runtime_error("TFxAlpha character count exceeds original signed range");
    std::vector<std::size_t> order(count);
    std::iota(order.begin(),order.end(),0);
    // 10001EF7..10001F3C: count swaps over the full range. The upper extent
    // and scale are float operands, but their product remains on the x87 stack.
    const float scale=std::bit_cast<float>(std::uint32_t(0x38000100));
    for(std::size_t i=0;i<count;++i) {
        const auto next=textfx_random_next(state);
        const auto at=std::size_t(double(next)*float(count-1)*double(scale));
        if(at>=count) throw std::runtime_error("TFxAlpha random index outside character range");
        std::swap(order[i],order[at]);
    }
    return order;
}
}
