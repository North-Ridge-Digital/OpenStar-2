#pragma once
#include "videlicet/runtime.hpp"
namespace videlicet::runtime {
struct DateTimeFormat {
    std::string input_format="YYYYMMDDhhmmss",output_format="%c";
    bool epoch=false;
};
// StringToDateTime + my_strftime 0x100065C0 as Rebuild 0x10006D30 runs them,
// including the recursive %c/%x/%X output-pointer back-step (docs/DATE_TIME_FORMATTER.md).
std::string format_date_time(std::string_view input,const DateTimeFormat& options);
DateTimeFormat date_time_options(const Instance&,std::size_t plugin);
void update_date_time_input(Instance&,std::size_t plugin,std::string input);
}
