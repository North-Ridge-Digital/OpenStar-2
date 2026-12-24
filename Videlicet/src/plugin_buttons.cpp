#include "videlicet/plugin_buttons.hpp"
#include <algorithm>
#include <array>

namespace videlicet::runtime::plugin_buttons {
namespace {
// MoViz.evp PLUGIN_INIT registers the push buttons with handles 18..25 and CVMoViz::ExecAction 1000B390
// dispatches them. Every handler talks to m_GraphObject_ (the DirectShow graph), then SCENE::redraw.
struct MovizButton {std::string_view name,commands;};
constexpr std::array<MovizButton,8> moviz_buttons{{
    {"ButtonEject","CmdEject"},                                   // 18 action_button_eject_ 1000B480
    {"ButtonLoad","CmdLoad(ClipURI)"},                            // 19 action_button_load_ 1000B4E0
    {"ButtonRewind","CmdSeek(PositionIn*10000)"},                 // 20 action_button_rewind_ 1000B580
    {"ButtonStop","CmdStop"},                                     // 21 action_button_stop_ 1000B5F0
    {"ButtonPlay","CmdPlay"},                                     // 22 action_button_play_ 1000B640
    {"ButtonPause","CmdPause"},                                   // 23 action_button_pause_ 1000B690
    {"ButtonPlayFromStart","CmdSeek(PositionIn*10000);CmdPlay"},  // 24 action_button_play_from_start_ 1000B6F0
    {"ButtonClear","2x2 texture"},                                // 25 action_button_clear_ 1000B750 (replaces the picture)
}};
}

Disposition classify_invoke(std::string_view plugin,std::string_view parameter,std::uint32_t declared_type) {
    if(declared_type==0) return {};
    if(declared_type!=push_button_type) return {Invoke::no_effect,{}};
    if(plugin=="MoViz") {
        for(const auto& button:moviz_buttons)
            if(button.name==parameter) {
                // ButtonClear replaces the clip picture with a 2x2 texture: a visible effect we do not reproduce.
                if(parameter=="ButtonClear") return {};
                return {Invoke::graph_command,std::string(button.commands)};
            }
    }
    return {};
}

std::string moviz_clip_uri_changed(std::string_view value) {
    std::string result(value);
    std::replace(result.begin(),result.end(),'\\','/');
    return result;
}
}
