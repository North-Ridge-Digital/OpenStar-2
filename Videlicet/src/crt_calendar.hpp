#pragma once
#include <mutex>

namespace videlicet::runtime::detail {
// Calendar users must not race System_time's scoped process-TZ changes.
inline std::mutex& crt_calendar_mutex() {static std::mutex mutex;return mutex;}
}
