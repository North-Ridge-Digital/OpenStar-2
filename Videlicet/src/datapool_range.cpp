#include "videlicet/datapool_range.hpp"
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <limits>

namespace videlicet::datapool {
ScalarRange::ScalarRange(float low,float high,float out_low,float out_high,bool clamp)
    :data_min_(low),data_max_(high),value_min_(out_low),clamp_(clamp) {
    for(float n:{low,high,out_low,out_high})
        if(!std::isfinite(n)) throw std::invalid_argument("nonfinite DataPool range");
    // 10014CF0 stores the input span as float before the near-zero test.
    const float span=static_cast<float>(double(high)-low);
    identity_=(low==out_low && high==out_high) || std::abs(span)<1e-7;
    if(!identity_) {
        factor_=static_cast<float>((double(out_high)-out_low)/(double(high)-low));
        if(!std::isfinite(factor_)) throw std::invalid_argument("DataPool range factor overflow");
    }
}
float ScalarRange::normalize(float input) const {
    if(!std::isfinite(input)) throw std::invalid_argument("nonfinite DataPool range input");
    // Preserve the original ordered comparisons even for reversed bounds.
    if(clamp_) {
        if(input<data_min_) input=data_min_;
        else if(input>data_max_) input=data_max_;
    }
    const float result=identity_?input:static_cast<float>((double(input)-data_min_)*factor_+value_min_);
    if(!std::isfinite(result)) throw std::invalid_argument("DataPool range result overflow");
    return result;
}
std::int32_t ScalarRange::normalize_integer(std::int32_t input) const {
    const auto integer=[](double value) {
        if(!std::isfinite(value) || value<std::numeric_limits<std::int32_t>::min() || value>std::numeric_limits<std::int32_t>::max())
            throw std::out_of_range("DataPool integer range overflow");
        return static_cast<std::int32_t>(value);
    };
    // normalizeData_Int 10014F70 truncates clamp bounds first and does not
    // round the normalized intermediate to float before integer truncation.
    if(clamp_) {
        if(input<integer(data_min_)) input=integer(data_min_);
        else if(input>integer(data_max_)) input=integer(data_max_);
    }
    return identity_?input:integer((double(input)-data_min_)*factor_+value_min_);
}
std::optional<double> key_time_seconds(std::string_view text,const ScalarRange& range,
                                     bool input_seconds,double period) {
    if(!std::isfinite(period) || period<=0) throw std::invalid_argument("invalid refresh period");
    if(text.find('\0')!=text.npos) throw std::invalid_argument("NUL in key time data");
    if(text.empty()) return {};
    float input=0;
    const std::string terminated(text);
    if(std::sscanf(terminated.c_str(),"%f",&input)!=1) return {};
    const double normalized=range.normalize(input);
    const double seconds=input_seconds?normalized:normalized*period;
    if(!std::isfinite(seconds)) throw std::invalid_argument("key time conversion overflow");
    return seconds;
}
}
