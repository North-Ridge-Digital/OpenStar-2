#pragma once
#include "videlicet/datapool_handler.hpp"
#include "videlicet/runtime.hpp"

namespace videlicet::datapool {
// Local scalar callback lane. Caller resolves DataObject scope and keeps both
// the scene instance and scope alive longer than this non-movable binding.
class DataTextBinding {
public:
    DataTextBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope);
private:
    runtime::Instance& instance_;
    std::size_t container_=0;
    std::string prefix_,suffix_;
    std::string until_="[",from_="]",delimiter_="::",range_="1-5";
    bool trim_=false,empty_=false,remove_until_=false,remove_from_=false,choose_entry_=false,choose_bytes_=false;
    unsigned entry_=1;
    bool replace_eol_=false;
    unsigned case_mode_=0;
    HandlerBridge handler_;
    void update(std::string_view data);
};
}
