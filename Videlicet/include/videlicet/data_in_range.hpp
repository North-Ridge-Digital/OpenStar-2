#pragma once
#include "videlicet/datapool.hpp"
#include "videlicet/datapool_handler.hpp"
#include "videlicet/runtime.hpp"
#include <optional>
#include <string>
#include <vector>

namespace videlicet::datapool {
// DataInRange.evp Range (Range::Range 10001100 / check_value 100011C0).
struct ValueRange {
    float left=0,right=0;
    bool left_inclusive=false,right_inclusive=false;
    std::optional<std::string> value;
    const std::string* check(float f) const;
};
// onParamChange(4) 10001C40: ';'-separated descriptions, '#' comments, and
// an unterminated trailing description is dropped.
std::vector<ValueRange> parse_ranges(std::string_view text);

class DataInRangeBinding {
public:
    DataInRangeBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope,Structure& pool);
private:
    Structure& pool_;
    std::string result_;
    bool global_=false;
    std::vector<ValueRange> ranges_;
    HandlerBridge handler_;
    void update(std::string_view data);
};
}
