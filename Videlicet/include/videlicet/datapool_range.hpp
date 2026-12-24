#pragma once
#include <optional>
#include <cstdint>
#include <string_view>

namespace videlicet::datapool {
// vizDataHandler scalar range (setRanges index -1 / normalizeData index -1).
class ScalarRange {
public:
    ScalarRange(float data_min,float data_max,float value_min,float value_max,bool clamp);
    float normalize(float input) const;
    std::int32_t normalize_integer(std::int32_t input) const;
private:
    float data_min_,data_max_,value_min_,factor_=1;
    bool clamp_,identity_;
};
// DataKeyTime KeyType 0 conversion. Period is seconds per refresh, not FPS.
// Invalid/empty numeric text is a no-op. No integer truncation in this branch.
std::optional<double> key_time_seconds(std::string_view text,const ScalarRange& range,
                                     bool input_seconds,double refresh_period);
}
