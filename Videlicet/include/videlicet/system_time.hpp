#pragma once
#include "videlicet/runtime.hpp"
#include <chrono>
namespace videlicet::runtime {
using WallTime=std::chrono::system_clock::time_point;
struct SystemTimeOptions {
    std::string format="H:M:S",system_zone,zone;
    int language=0,seconds_offset=0,hours_offset=0;
    bool lowercase=false;
};
// Real_time.evp registers System_time. Inject wall time, never director time.
std::string format_system_time(const SystemTimeOptions&,WallTime);
std::vector<std::string> update_system_time(Instance&,WallTime now=std::chrono::system_clock::now());
// ShowTimeCode.evp PLUGIN_EXEC_PER_FIELD 100010D0: every stored instance whose
// own container has a Text geometry gets `timecode` (api__get_time_code_char
// 5E89E0 = Global::IntTimeToChar of the engine clock). Returns instances written.
std::size_t update_show_time_code(Instance&,const std::string& timecode);
}
