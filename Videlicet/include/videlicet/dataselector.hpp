#pragma once
#include "videlicet/datapool_handler.hpp"
#include "videlicet/runtime.hpp"
namespace videlicet::datapool {
class DataSelectorBinding {
public:
    // Local scalar immediate selection, with or without Value ReScaling. Instance/scope outlive binding.
    DataSelectorBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope);
private:
    runtime::Instance& instance_;
    std::size_t container_=0;
    bool one_based_=false,until_=false,scale_=false;
    float data_min_=0,data_max_=100;
    HandlerBridge handler_;
    void update(std::string_view data);
};
}
