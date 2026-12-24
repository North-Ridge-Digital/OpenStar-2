#pragma once
#include <array>
#include <bit>
#include <cstdint>
#include <stdexcept>

namespace videlicet::runtime {
// 5CA9E0 calls the nearest-power helper 5CA980, then rounds upward.
// Preserve x86 signed comparisons and wrapping, including unusual extremes.
inline std::int32_t picture_high_power(std::int32_t input) {
    auto magnitude=std::bit_cast<std::uint32_t>(input);
    if(input<0) magnitude=0u-magnitude;
    const auto signed_value=[](std::uint32_t value){return std::bit_cast<std::int32_t>(value);};
    std::uint32_t candidate=1;
    for(unsigned exponent=2;exponent<32;++exponent) {
        if(signed_value(magnitude)<signed_value(1u<<exponent)) {
            candidate=1u<<(exponent-1);
            if(signed_value(magnitude-candidate)>=signed_value(1u<<(exponent-2))) candidate=1u<<exponent;
            break;
        }
    }
    if(signed_value(candidate)<signed_value(magnitude)) candidate+=candidate;
    return signed_value(candidate);
}

// Ordinary still-picture policy. Video/device provider branches are not
// represented. Pixel ownership lives in PictureData, not this value object.
struct PictureGeometry {
    using Size=std::array<std::int32_t,2>;
    enum class Source { original, texture };
    Size original{},texture{};
    std::array<float,2> stored_scale{1,1};
    std::int32_t requested_optimization=0,effective_optimization=0;
    bool use_original=false;

    // The value object's zero-mode defaults describe the existing diagnostic
    // adapter, NOT PICTURE construction. 5BB260 initializes both modes to 1
    // before any capability query or TEXTURE attachment.
    static PictureGeometry constructed_picture() {
        PictureGeometry result;
        result.requested_optimization=result.effective_optimization=1;
        return result;
    }

    // 5B4EC0 ignores its supplied optimization argument. Caller resolves the
    // precise type-2/non-null-viewer/+10==2 exception, not any dynamic flag.
    void select_optimization(bool capability11,bool viewer_exception) {
        requested_optimization=viewer_exception?0:1;
        effective_optimization=viewer_exception?0:capability11?2:1;
    }
    void rebuild() {use_original=true;} // 5B7940, ordinary nonvideo branch.
    Size allocation_size() const {
        if(effective_optimization==1) return {picture_high_power(original[0]),picture_high_power(original[1])};
        return effective_optimization==2 || use_original?original:texture;
    }
    Source data_source() const {return use_original?Source::original:Source::texture;}
    Source definition_source(int quality) const {
        return requested_optimization==1 || quality==6?Source::original:data_source();
    }
    Size definition_size(int quality) const {
        return requested_optimization==1 || quality==6?original:allocation_size();
    }
    std::array<float,2> center() const {
        if(effective_optimization!=1) return {0.5f,0.5f};
        const auto allocated=allocation_size();
        return {float(original[0])/(float(allocated[0])*2),float(original[1])/(float(allocated[1])*2)};
    }
    std::array<float,2> scaling() const {
        if(effective_optimization!=1) return stored_scale;
        if(!original[0] || !original[1]) throw std::invalid_argument("picture mapping divides by zero source dimension");
        const auto allocated=allocation_size();
        return {float(allocated[0])/float(original[0]),float(allocated[1])/float(original[1])};
    }
};
}
