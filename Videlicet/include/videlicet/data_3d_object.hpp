#pragma once
#include "videlicet/datapool.hpp"
#include "videlicet/datapool_handler.hpp"
#include "videlicet/runtime.hpp"
#include <functional>
#include <string>

namespace videlicet::datapool {
// EVEREST::send_command on behalf of a container: the host formats the
// container's object number and runs "#<n>*<command>" through its command path.
using ContainerCommand=std::function<void(std::size_t container,const std::string& command)>;

// Data3DObject.evp onDataChange 10002000: the container's geometry becomes
// the pool GEOM object Prefix+data+Suffix (trailing LFs trimmed), sent as
// "-1 #<id>*GEOM SET GEOM*<name>" only when the name changed.
std::string data_3d_object_name(const std::string& prefix,const std::string& data,const std::string& suffix);
class Data3DObjectBinding {
public:
    Data3DObjectBinding(runtime::Instance&,std::size_t plugin,Structure& scope,ContainerCommand command);
private:
    std::size_t container_=0;
    std::string prefix_,suffix_;
    std::optional<std::string> previous_;
    ContainerCommand command_;
    HandlerBridge handler_;
    void update(std::string_view data);
};
}
