#pragma once
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string_view>
namespace videlicet::datapool::detail {
// Legacy atoi numeric-prefix lane; reject overflow rather than emulate CRT UB.
inline std::int32_t integer_prefix(std::string_view data) {
    if(data.find('\0')!=data.npos) throw std::invalid_argument("NUL in integer data");
    const auto start=data.find_first_not_of(" \t\r\n\v\f");
    if(start==data.npos) return 0;
    data.remove_prefix(start);
    bool negative=false;
    if(data.starts_with('-') || data.starts_with('+')) {negative=data.front()=='-';data.remove_prefix(1);}
    std::uint64_t number=0;
    const auto limit=std::uint64_t(std::numeric_limits<std::int32_t>::max())+(negative?1:0);
    for(char c:data) {
        if(c<'0' || c>'9') break;
        number=number*10+unsigned(c-'0');
        if(number>limit) throw std::out_of_range("integer data atoi overflow");
    }
    return static_cast<std::int32_t>(negative?-static_cast<std::int64_t>(number):static_cast<std::int64_t>(number));
}
}
