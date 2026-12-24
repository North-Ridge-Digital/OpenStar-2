#pragma once
#include <bit>
#include <cstdint>
namespace videlicet::runtime {
// OBJECTBASE +30 is a signed WORD. Native add/sub wrap at 16 bits.
class ObjectReferences {
public:
    std::int16_t value() const {return std::bit_cast<std::int16_t>(bits_);}
    void create() {bits_=std::uint16_t(bits_+1u);}
    std::int16_t release() {
        bits_=std::uint16_t(bits_-1u);
        const auto result=value();if(result<0)++negative_releases_;return result;
    }
    // Diagnostic count of the native warning branch; not a clamp to zero.
    std::uint64_t negative_releases() const {return negative_releases_;}
private:
    std::uint16_t bits_=0;
    std::uint64_t negative_releases_=0;
};
}
