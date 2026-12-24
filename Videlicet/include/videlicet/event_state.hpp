#pragma once
#include "videlicet/scene.hpp"
#include <functional>
#include <optional>
namespace videlicet::runtime {
// Event-channel passed-state only. The director owns pause timing and clock state.
class EventState {
public:
    struct Pause {std::size_t key;double start,end;};
    explicit EventState(std::vector<scene::EventKey> keys);
    void reset(double time,bool reverse);
    void reset_all(bool passed);
    std::optional<double> stop(double time,bool reverse,const std::function<void()>& next_tag={});
    std::optional<Pause> pause(double time,bool reverse) const;
    void finish_pause(std::size_t key);
    // AN_KEY_EVENT PAUSE_LENGTH SET edits the key field only; passed state is kept.
    void set_pause_length(std::size_t key,float seconds) {keys_.at(key).pause_length=seconds;}
    bool passed(std::size_t key) const {return passed_.at(key);}
private:
    std::vector<scene::EventKey> keys_;
    std::vector<bool> passed_;
};

// A director's action actors (AN_CHANNEL_ACTION): passed flags and count downs. A key that
// fires yields its command text; executing it (AN_KEY_ACTION::execute 448060's command
// split and Communication::Process_Command) is the engine's (split_action_text).
class ActionState {
public:
    struct Fired {std::size_t channel,key;std::string text;std::int32_t mode;};
    explicit ActionState(std::vector<scene::ActionChannel> channels={});
    // AN_CHANNEL_ACTION::Reset 4168E0 (passed = key behind time, or within 0.01 s).
    void reset(double time,bool reverse);
    // ResetAll 4166C0.
    void reset_all(bool passed);
    // Reset_all_action_CountDown 416710: current = count down value.
    void reset_count_down();
    // check_for_event 416A40 for every channel in order (AN_DIRECTOR::set_timeline_action 437AC0):
    // an unpassed key reached (forward: time > key or |key - time| <= 0.01; reverse: key > time or
    // within 0.01) becomes passed and fires when its direction allows (forward <= 1, reverse 0 or 2).
    void check(double time,bool reverse,std::vector<Fired>& fired);
    bool empty() const {return channels_.empty();}
private:
    struct KeyState {bool passed=false;std::int32_t count_down=0;};
    void execute(std::size_t channel,std::size_t key,std::vector<Fired>& fired);
    std::vector<scene::ActionChannel> channels_;
    std::vector<std::vector<KeyState>> state_;
};
// AN_KEY_ACTION::execute 448060 after the count down: the text split at ';' (a field ending in
// '\\' continues with ';' and the next field), each trimmed; non-TASK commands get THIS_SCENE and
// THIS_EDITOR replaced. `task` marks mode 1 (run in a thread with the raw text).
struct ActionCommand {std::string text;bool task=false;};
std::vector<ActionCommand> split_action_text(const std::string& text,std::int32_t mode,const std::string& this_scene,const std::string& this_editor);
}
