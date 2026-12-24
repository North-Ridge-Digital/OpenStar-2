#pragma once
#include "videlicet/runtime.hpp"
#include "videlicet/datapool_handler.hpp"
#include "videlicet/datapool_range.hpp"
namespace videlicet::datapool {
// Local geometry-key callback; instance and scope must outlive the binding.
class DataKeyTimeBinding {
public:
    DataKeyTimeBinding(runtime::Instance&,std::size_t plugin,Structure&,double refresh_period);
private:
    runtime::Instance& instance_;
    std::size_t target_=0;
    std::string key_;
    ScalarRange range_{0,100,0,100,false};
    bool seconds_=false;
    double period_;
    HandlerBridge handler_;
};
}
