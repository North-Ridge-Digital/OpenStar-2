#pragma once
#include <optional>
#include <utility>
namespace videlicet::viz {
// The primary display's current mode (System::System 00665E30, EnumDisplaySettingsA ENUM_CURRENT_SETTINGS); nullopt when unknown.
std::optional<std::pair<int,int>> host_desktop_size();
}
