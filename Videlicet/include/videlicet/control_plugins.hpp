#pragma once
#include "videlicet/runtime.hpp"

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// ControlAction.evp (ControlAction.pdb) and I2Scroller.evp (I2Scroller.pdb).
// See docs/CONTROL_ACTION.md.
namespace videlicet::runtime::control {

// PLUGIN_INIT 100025F0 + control_registrator::register_common_fields 10017CC0,
// registration order; the obj/previous_value user-data slots hold no parameter.
scene::FunctionPlugin control_action_plugin();

// split 10003860: runs of ';' separate actions; a ';' preceded by '\' does not
// split (the backslash stays in the action text); empty actions never occur.
std::vector<std::string> split_actions(std::string_view actions);
// resolve_variables 10001310: every "THIS_SCENE" becomes the local scene's
// vizutil::location ("#<scene object id>", 100063C0).
std::string resolve_variables(std::string action,std::string_view scene_id);

// Per-instance ControlAction state: previous_value user data (action_binding::
// plugin_init_function 10004330 allocates it as an empty string).
struct ControlActionState {std::string previous;};
struct ControlActionDispatch {
    int method=0; // action_method radio: 0 = Viz command (vizutil::execute), 1 = parent ControlObject.
    std::vector<std::string> actions; // Resolved, in order.
};
// PLUGIN_CHANGED_CALLBACK 10003C50 for the `input` parameter -> input_changed
// 10003BB0: unless on_value_change is set and the value is unchanged, run
// exec_action 10003B10 (nothing for a null action); then previous = input.
std::optional<ControlActionDispatch> control_action_input(ControlActionState& state,const Instance& instance,
                                                          std::size_t plugin,std::string_view scene_id);

// I2Scroller: PLUGIN_EXEC_ACTION 10003DC0 -> CI2Scroller::OnCommand 10003AB0,
// PLUGIN_EXEC_PER_FIELD 10003A90 -> OnExecPerField 10003910.
struct I2ScrollerHooks {
    // CONTAINER::get_bounding_box (local subtree box: lbb xyz, rtf xyz).
    std::function<std::optional<std::array<float,6>>(std::size_t container)> bounds;
    // EVEREST::send_command with an answer: true when the command succeeded.
    std::function<bool(const std::string& command)> execute;
    // "GEOM*#n" object number for a container's geometry.
    std::function<std::string(std::size_t container)> geometry_object;
    std::function<void(const std::string& message)> log;
};
class I2ScrollerSession {
public:
    I2ScrollerSession(Instance& instance,std::size_t plugin,I2ScrollerHooks hooks);
    std::size_t plugin() const {return plugin_;}
    std::size_t container() const {return container_;}
    // Push buttons: 1 = OnElementSourceChanged, 2 = OnScrollEvent.
    void command(int id);
    void field();
    bool ready_to_reinit() const {return ready_to_reinit_;}
    bool ready_to_fire() const {return ready_to_fire_;}
    int scrolled() const {return scrolled_;}
private:
    Instance& instance_;
    std::size_t plugin_,container_;
    I2ScrollerHooks hooks_;
    bool ready_to_reinit_=false,ready_to_fire_=false;
    int scrolled_=0;
    void set_variable_speed();
    std::optional<std::size_t> hide_on_end() const;
    void log(const std::string& message) const {if(hooks_.log) hooks_.log(message);}
};
// Owning containers of I2Scroller function plugins, as plugin indices.
std::vector<std::size_t> i2_scroller_plugins(const Instance& instance);

} // namespace videlicet::runtime::control
