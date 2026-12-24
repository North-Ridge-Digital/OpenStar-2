// gp_SYSTEM->lpOrigDevMode: System::System 00665E30 sets dmSize = 156 and calls
// EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &lpOrigDevMode): the primary display's
// current mode when the engine starts. FULLSCREEN and the USER_DEFINED position styles of
// CONFIGURATION_DATA::Set_Output 005661C0 read its dmPelsWidth / dmPelsHeight.
#include "host_desktop.hpp"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace videlicet::viz {
std::optional<std::pair<int,int>> host_desktop_size() {
#ifdef _WIN32
    DEVMODEA mode{};
    mode.dmSize=sizeof(DEVMODEA);
    mode.dmDriverExtra=0;
    if(!EnumDisplaySettingsA(nullptr,ENUM_CURRENT_SETTINGS,&mode)) return std::nullopt;
    if(mode.dmPelsWidth==0 || mode.dmPelsHeight==0) return std::nullopt;
    return std::make_pair(static_cast<int>(mode.dmPelsWidth),static_cast<int>(mode.dmPelsHeight));
#else
    return std::nullopt;
#endif
}
}
