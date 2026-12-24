#pragma once
#include <cstdint>
#include <string>
#include <string_view>

// FUNCTION*<plugin>*<parameter> INVOKE for the plugin buttons that the engine itself does not model
// elsewhere (docs/PLUGIN_BUTTONS_EVIDENCE.md).
namespace videlicet::runtime::plugin_buttons {

// Parameter type of a push button (Plugin::par_type == 6, Plugin::command 00607C60).
constexpr std::uint32_t push_button_type=6;

enum class Invoke {
    // Plugin::command 00607C60, INVOKE branch: the parameter is not a push button, so nothing runs and the
    // command answers an empty line (FUNC_PLUGIN::command 005C3FA0 then does not mark the object changed).
    no_effect,
    // The button's handler only sends commands to a media graph the engine does not model. The command
    // succeeds and answers an empty line, as the engine's does; the graph is not driven.
    graph_command,
    // The button's handler is not reconstructed for this plugin (or the scene does not declare the parameter).
    not_reconstructed,
};

struct Disposition {
    Invoke kind=Invoke::not_reconstructed;
    // graph_command: what CVMoViz::action_button_* sends to its CVGraphObject (MoViz.evp ExecAction 1000B390).
    std::string graph_commands;
};

// declared_type is the saved type of the parameter in the scene, or 0 when the scene does not declare it.
Disposition classify_invoke(std::string_view plugin,std::string_view parameter,std::uint32_t declared_type);

// CVMoViz::changed_arg_clip_file_ 1000AF90 (parameter 0, ClipURI): every backslash of the stored path is
// replaced by a slash in place before the clip is loaded.
std::string moviz_clip_uri_changed(std::string_view value);

}
