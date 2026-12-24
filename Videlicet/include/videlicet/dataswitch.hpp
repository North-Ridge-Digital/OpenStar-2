#pragma once
#include "videlicet/datapool_handler.hpp"
#include "videlicet/runtime.hpp"
namespace videlicet::datapool {
class DataSwitchBinding {
public:
    // Local scalar lane; instance and scope must outlive this binding.
    DataSwitchBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope);
private:
    runtime::Instance& instance_;
    std::size_t container_=0;
    HandlerBridge handler_;
    void update(std::string_view data);
};
}
