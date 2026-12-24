#pragma once
#include "videlicet/datapool_handler.hpp"
#include "videlicet/system_time.hpp"
#include <array>
#include <optional>

namespace videlicet::datapool {
struct DataTimeCalendar {
    unsigned year=1970,month=1,day=1,hour=0,minute=0,second=0,millisecond=0;
};
DataTimeCalendar machine_calendar(runtime::WallTime);
// One context per loaded plugin module/engine, shared even in multi-pool mode.
struct DataTimeContext {
    std::int64_t previous_input=0;
    std::function<DataTimeCalendar()> clock=[] {return machine_calendar(std::chrono::system_clock::now());};
    std::optional<DataTimeCalendar> frame_calendar;
    DataTimeCalendar now() const {return frame_calendar?*frame_calendar:clock();}
};
class DataTimeBinding {
public:
    DataTimeBinding(runtime::Instance&,std::size_t,Structure& input_scope,Structure& global_pool,
                    std::shared_ptr<DataTimeContext>);
    void per_frame();
    void action(unsigned handle);
    void parameter_changed(unsigned handle);
private:
    runtime::Instance& instance_;
    std::size_t plugin_;
    Structure& scope_;
    Structure& pool_;
    std::shared_ptr<DataTimeContext> context_;
    std::array<std::shared_ptr<Value>,16> outputs_{};
    std::array<int,8> previous_{};
    std::array<std::string,7> days_;
    std::array<std::string,12> months_;
    std::array<std::string,24> hours_;
    const Field* input_=nullptr;
    Structure* input_parent_=nullptr;
    std::string input_name_;
    HandlerBridge handler_;
    std::string text(const char*,std::string fallback={}) const;
    int number(const char*,int fallback=0) const;
    void reset();
    void init_names();
    void init_fields();
    void check_local_scope();
    void update(std::optional<std::string_view> data);
    void publish(unsigned,const std::string&);
};
}
