#pragma once
#include "videlicet/data_time.hpp"

namespace videlicet::datapool {
// DataClock.evp: scene-owned producer, outputs in the selected engine pool.
class DataClockBinding {
public:
    DataClockBinding(runtime::Instance&,std::size_t,Structure&,std::shared_ptr<DataTimeContext>);
    void per_frame();
    void parameter_changed(unsigned handle);
private:
    runtime::Instance& instance_;
    std::size_t plugin_;
    std::shared_ptr<DataTimeContext> context_;
    std::array<std::shared_ptr<Value>,14> outputs_{};
    std::array<unsigned,7> previous_{};
    int number(const char*,int fallback=0) const;
    void publish(unsigned,const std::string&);
};
}
