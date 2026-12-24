#pragma once
#include "videlicet/datapool_handler.hpp"
#include "videlicet/runtime.hpp"
#include <functional>

namespace videlicet::datapool {
// Local scalar pooled-image callback. Instance and scope outlive the binding.
// external_command runs "#<id>*<command>" for absolute-path images.
class DataImageBinding {
public:
    DataImageBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope,
                     std::function<void(std::size_t,const std::string&)> external_command={});
private:
    runtime::Instance& instance_;
    std::size_t container_=0;
    std::string prefix_,suffix_;
    std::function<void(std::size_t,const std::string&)> external_command_;
    HandlerBridge handler_;
    void update(std::string_view data);
};
}
