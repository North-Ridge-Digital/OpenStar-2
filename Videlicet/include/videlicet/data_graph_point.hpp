#pragma once
#include "videlicet/datapool.hpp"
#include "videlicet/datapool_handler.hpp"
#include "videlicet/datapool_range.hpp"
#include "videlicet/runtime.hpp"
#include <array>
#include <string_view>

namespace videlicet::datapool {
// _getFloat 10001160 over DataGraphPoint input: up to three values, where
// running off the end costs one extra (zero) parse before the loop stops.
struct GraphPointValues {std::array<float,3> values{};int count=0;};
GraphPointValues parse_graph_point(std::string_view data);

// DataGraphPoint.evp: writes Graph X<n>/Y<n> control-point parameters.
class DataGraphPointBinding {
public:
    DataGraphPointBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope);
private:
    runtime::Instance& instance_;
    std::size_t target_=0;
    int point_=0;
    unsigned format_=1;
    ScalarRange range_{0,100,0,100,false};
    HandlerBridge handler_;
    void update(std::string_view data);
};
}
