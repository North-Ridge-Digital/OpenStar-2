#pragma once
#include "videlicet/peak_writer.hpp"
#include <array>
#include <bit>
#include <type_traits>
namespace videlicet::peak::detail {
template<class T> auto bytes(T value) {
    using U=std::conditional_t<sizeof(T)==8,std::uint64_t,std::conditional_t<sizeof(T)==4,std::uint32_t,std::conditional_t<sizeof(T)==2,std::uint16_t,std::uint8_t>>>;
    const auto bits=std::bit_cast<U>(value);std::array<std::uint8_t,sizeof(T)> result;
    for(unsigned i=0;i<sizeof(T);++i)result[i]=std::uint8_t(bits>>(8*i));
    return result;
}
template<class T> void field(TagWriter& writer,std::uint16_t token,T value) {
    writer.begin(token);writer.data(bytes(value));writer.end(token);
}
}
