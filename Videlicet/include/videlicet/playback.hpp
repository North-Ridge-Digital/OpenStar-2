#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>
#include "videlicet/event_state.hpp"

namespace videlicet::runtime {

// Legacy retrace-clocked, no-SDI branch with stop/timed-pause events, forward and
// reverse (AN_DIRECTOR::Update 439100 play_animation_reverse: the pose is
// master_time_reverse minus the frame clock). Actions/devices and playlist NextTag
// dispatch remain separate.
class DirectorPlayback {
public:
    DirectorPlayback(double period, double start, double end, double offset);
    // Refresh cached actor bounds without changing frame/retrace/active state.
    void set_bounds(double start,double end);
    void set_events(std::vector<scene::EventKey> keys) {events_=EventState(std::move(keys));pause_.reset();}
    // The director's action actors (AN_DIRECTOR::set_timeline_action 437AC0 and its resets).
    void set_actions(std::vector<scene::ActionChannel> channels) {actions_=ActionState(std::move(channels));}
    // Action keys fired by start / resume / tick since the last call, in firing order.
    std::vector<ActionState::Fired> take_fired_actions() {return std::exchange(fired_,{});}
    // An active pause keeps the span it started with.
    void set_event_pause_length(std::size_t key,float seconds) {events_.set_pause_length(key,seconds);}
    double show(double seconds, bool classify = true);
    // Start_animation 43A490 (old style): START REVERSE (master_time_reverse = get_end())
    // poses the end and plays towards start.
    // AN_STAGE::Start_animation 45D030 writes the stage's animation end into every director's
    // master_time_reverse instead (master).
    double start(std::uint32_t retrace,bool reverse=false,std::optional<double> master={});
    // Continue_animation 43A680 (old style), use_stop true.
    int resume(std::uint32_t retrace,bool reverse=false);
    // CONTINUE REVERSE (AN_DIRECTOR::command 43BEA0): master_time_reverse = max(end, timeline).
    int resume_reverse(std::uint32_t retrace);
    // AN_STAGE::Continue_animation 45D0C0 (reverse): master_time_reverse = the stage's animation
    // end, written before Continue_animation even when the director is already running.
    void set_reverse_span(double master) { reverse_span_ = master; }
    // Resolved GOTO_TRIO section (43BEA0): plays backwards when to <= from.
    double goto_trio(double from,double to,std::uint32_t retrace);
    double stop();
    std::optional<double> tick(std::uint32_t retrace);
    bool active() const { return active_; }
    // play_animation_reverse: set by Continue, cleared when reverse playback ends or stops.
    bool reverse() const { return reverse_; }
    double reverse_span() const { return reverse_span_; }
    double timeline() const { return frames_ * period_; }
    double pose_time() const { return pose_time_; }
    std::uint32_t frames() const { return frames_; }
    unsigned show_state() const { return show_state_; }
private:
    std::uint32_t quantize(double seconds) const;
    double period_, start_, end_, offset_;
    double pose_time_ = 0;
    double reverse_span_ = 0;
    std::uint32_t frames_ = 0, last_retrace_ = 0;
    unsigned show_state_ = 0;
    bool active_ = false;
    bool reverse_ = false;
    EventState events_{{}};
    ActionState actions_{};
    std::vector<ActionState::Fired> fired_;
    // set_timeline_action 437AC0: time - offset, clamped at 0.
    void check_actions(double time,bool reverse) {actions_.check(std::max(0.0,time-offset_),reverse,fired_);}
    std::optional<EventState::Pause> pause_;
    std::optional<double> goto_target_;
};
} // namespace videlicet::runtime
