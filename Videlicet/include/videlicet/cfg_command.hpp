#pragma once
// CONFIGURATION_DATA::command 00566C00: the `MAIN*CONFIGURATION*...` protocol of the Artist UI's configuration editors, over the cfg::Data model.
// Platform free. The handler answers and errors exactly as the decompile does; what reaches the machine (video output timing, genlock, the
// sound drivers, a map server DLL, directories) goes through Environment and stays an explicit stop when the host does not provide it.
#include "videlicet/cfg_data.hpp"

#include <functional>
#include <string>
#include <vector>

namespace videlicet::cfg {

struct Reply {
    struct Item { enum class Kind { Answer, Error } kind; std::string text; };
    std::vector<Item> items;
    std::string pending;  // a command the decompile sends to the machine (hardware): not reconstructed, named here
    bool save_requested = false;  // `MAIN*CONFIGURATION SAVE`: the caller writes the file (and decides where)
    void answer(std::string text) { items.push_back({Item::Kind::Answer, std::move(text)}); }
    void error(std::string text) { items.push_back({Item::Kind::Error, std::move(text)}); }
};

struct Environment {
    // gp_SYSTEM->lpOrigDevMode: what FULLSCREEN and the USER_DEFINED position styles read
    int desktop_width = 1920, desktop_height = 1080;
    // create_directory 005CB720 (DATA_ROOT_DIRECTORY SET creates <dir>, <dir>/tmp, /archive, /audio, /device): true when the directory exists afterwards
    std::function<bool(const std::string&)> create_directory;
    bool map_server_dll_found = false;  // gp_GLOBAL->m_MapServerManager.m_bDllFound
};

// location[0] is the whole text, location[1..] the `*` separated fields (OTC_Record); my_location indexes the first field after CONFIGURATION (3 for `MAIN*CONFIGURATION*X`).
// arguments[0] is the whole argument text, arguments[1..] its blank separated fields.
Reply command(Data& data, const std::vector<std::string>& location, unsigned my_location, const std::string& cmd, const std::vector<std::string>& arguments,
              const Environment& env);

}  // namespace videlicet::cfg
