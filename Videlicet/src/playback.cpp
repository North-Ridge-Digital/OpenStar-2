#include "videlicet/playback.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace videlicet::runtime {
namespace {
bool near_float(double a, double b) {
    return std::abs(static_cast<float>(a) - static_cast<float>(b)) <= 0.01;
}
}
DirectorPlayback::DirectorPlayback(double period, double start, double end, double offset)
    : period_(period), start_(start), end_(end), offset_(offset) {
    if (!std::isfinite(period) || period <= 0 || !std::isfinite(start) ||
        !std::isfinite(end) || !std::isfinite(offset) || start < 0 || end < 0)
        throw std::invalid_argument("invalid playback timing");
}

std::uint32_t DirectorPlayback::quantize(double seconds) const {
    if (!std::isfinite(seconds) || seconds < 0)
        throw std::invalid_argument("playback time must be finite and nonnegative");
    const auto scaled = seconds / period_;
    if (!std::isfinite(scaled) || scaled > std::numeric_limits<std::uint32_t>::max()-1.0)
        throw std::invalid_argument("playback frame counter overflow");
    // x87 ROUND under the normal nearest-even control word, independent of
    // the host rounding mode. Original non-default control words are untested.
    auto n = static_cast<std::uint32_t>(std::floor(scaled));
    const auto fraction = scaled - n;
    if (fraction > 0.5 || (fraction == 0.5 && (n & 1))) ++n;
    if (n * period_ < seconds && !near_float(n * period_, seconds)) ++n;
    return n;
}

void DirectorPlayback::set_bounds(double start,double end) {
    if(!std::isfinite(start) || !std::isfinite(end) || start<0 || end<0)
        throw std::invalid_argument("invalid playback bounds");
    start_=start;end_=end;
}

double DirectorPlayback::show(double seconds, bool classify) {
    const auto frames = quantize(seconds); // validate before changing state
    frames_ = frames;
    reverse_span_ = end_;
    active_ = false;
    goto_target_.reset();
    show_state_ = 0;
    if (classify) {
        if (seconds < offset_ || near_float(seconds,0)) show_state_ = 1;
        else if (seconds > end_ || near_float(seconds, end_)) show_state_ = 2;
    }
    pause_.reset();
    // Show_animation 43AA20: the event channel resets at tmp, the action actors at tmp - offset.
    if(show_state_) {events_.reset_all(false);actions_.reset_all(false);}
    else {events_.reset(seconds,false);actions_.reset(seconds-offset_,false);}
    return pose_time_ = seconds; // pose uses requested time, not quantized time
}

double DirectorPlayback::start(std::uint32_t retrace,bool reverse,std::optional<double> master) {
    events_.reset_all(false);pause_.reset();
    actions_.reset_all(false);actions_.reset_count_down();  // Start_animation 43A490
    reverse_ = reverse;
    last_retrace_ = retrace & ~std::uint32_t{1};
    frames_ = 0;
    show_state_ = 1;
    active_ = true;
    if (reverse) {
        // 43BEA0 START REVERSE sets master_time_reverse = get_end(); Start_animation
        // then set_timeline(end). The old-style status gate (m_iDirectorStatus 2) is
        // cleared again before the first Update.
        // A stage START REVERSE (45D030) has already written the stage's end (master).
        reverse_span_ = master.value_or(end_);
        return pose_time_ = end_;
    }
    return pose_time_ = 0;
}

int DirectorPlayback::resume(std::uint32_t retrace,bool reverse) {
    if (active_) return 1;
    reverse_ = reverse; // play_animation_reverse is set before the retrace bookkeeping
    if (last_retrace_ != retrace) last_retrace_ = retrace & ~std::uint32_t{1};
    pose_time_ = std::min(timeline(), reverse_span_); // set_timeline(time)
    pause_.reset();
    active_ = true;
    if (reverse) {
        // 43A680 reverse branch: the frame clock restarts at master_time_reverse - time;
        // the event channel is reset at M - (M - time) - offset, evaluated in that order.
        const double clock = reverse_span_ - pose_time_;
        events_.reset(reverse_span_ - clock - offset_, true);
        actions_.reset(reverse_span_ - clock - offset_, true);  // Reset_action(event_reset_time) 43A7FC
        frames_ = static_cast<std::uint32_t>(static_cast<std::int64_t>(clock / period_));
        // Return codes compare the reversed clock with start/end as compiled.
        if (start_ >= clock) return 3;
        return clock == end_ ? 0 : 2;
    }
    events_.reset(pose_time_-offset_,false);
    // 43A680: event_reset_time = time - offset, -0.1 when that is 0 (a key at 0 fires again)
    actions_.reset(pose_time_-offset_==0 ? -0.1 : pose_time_-offset_,false);
    if (end_ <= pose_time_) return 3;
    return pose_time_ == 0 ? 0 : 2;
}

int DirectorPlayback::resume_reverse(std::uint32_t retrace) {
    if (!active_) reverse_span_ = std::max(end_, timeline());
    return resume(retrace, true);
}

double DirectorPlayback::stop() {
    // Stop_animation 43B010: a reverse play turns the clock back into the pose first
    // (current_frame = (int64)((M - clock) / refresh), one more when the grid time lies more
    // than 0.0099999998 below the pose, compared as floats), then Show_animation(current_frame
    // * refresh) and returns that time: STOP answers the pose, not the clock run backwards.
    if (reverse_) {
        reverse_ = false;
        const double pose = reverse_span_ - timeline();
        // INFERRED: a pose below 0 cannot be reached (Update ends a reverse play below start);
        // clamped rather than wrapped into the unsigned counter.
        if (pose <= 0) frames_ = 0;
        else {
            auto frames = static_cast<std::uint32_t>(static_cast<std::int64_t>(pose / period_));
            const double grid = frames * period_;
            if (pose > grid && std::abs(static_cast<float>(grid) - static_cast<float>(pose)) > 0.0099999998f) ++frames;
            frames_ = frames;
        }
    }
    return show(timeline(), false);
}

double DirectorPlayback::goto_trio(double from,double to,std::uint32_t retrace) {
    (void)quantize(from);(void)quantize(to);
    // 43BEA0 first poses the source through set_timeline (435D50), which
    // does not change current_frame. SHOW is conditional on the clock time.
    // master_time_reverse = get_end(); the section plays backwards when to <= from.
    reverse_span_=end_;
    active_=false;
    pose_time_=from;
    if(from!=timeline()) show(from);
    goto_target_=to;
    resume(retrace,to<=from);
    return pose_time_;
}

std::optional<double> DirectorPlayback::tick(std::uint32_t retrace) {
    if (!active_) return std::nullopt;
    // Original unsigned counter subtraction, followed by signed-negative test.
    const std::uint32_t delta = retrace - last_retrace_;
    if (delta > std::numeric_limits<std::int32_t>::max()) {
        last_retrace_ = retrace;
        return std::nullopt;
    }
    if (delta > std::numeric_limits<std::uint32_t>::max() - frames_)
        throw std::invalid_argument("playback frame counter overflow");
    last_retrace_ = retrace;
    frames_ += delta;
    show_state_ = 0;
    // The clock (current_timeline_in_double) snaps to end/start; reverse playback
    // poses master_time_reverse minus the clock.
    auto clock = timeline();
    if (near_float(clock, end_)) clock = end_;
    else if (near_float(clock, start_)) clock = start_;
    auto seconds = reverse_ ? reverse_span_ - clock : clock;
    const auto truncate_frames=[&](double time) {
        const double count=time/period_;
        if(!std::isfinite(count) || count<0 || count>std::numeric_limits<std::uint32_t>::max())
            throw std::invalid_argument("event frame counter overflow");
        frames_=static_cast<std::uint32_t>(count);
    };
    if(pause_) {
        if(reverse_ ? seconds>pause_->end : seconds<pause_->end) return std::nullopt;
        seconds=pause_->start;
        truncate_frames(reverse_ ? reverse_span_-seconds : seconds);
        events_.finish_pause(pause_->key);pause_.reset();
    } else if(auto pause=events_.pause(seconds-offset_,reverse_)) {
        // The frame clock restarts at the pause key: M - key - offset in reverse.
        if(reverse_) truncate_frames(reverse_span_-pause->start-offset_);
        pause->start+=offset_;pause->end+=offset_;
        seconds=pause->start;
        if(!reverse_) truncate_frames(seconds);
        pause_=pause;
    }
    if(const auto stop=events_.stop(seconds-offset_,reverse_)) {
        seconds=*stop+offset_;
        check_actions(seconds,reverse_);  // Update 439100: set_timeline_action(offset + tmp_time)
        frames_=quantize(seconds);active_=false;pose_time_=seconds;
        goto_target_.reset();reverse_=false;
        return seconds;
    }
    bool reached_target=false;
    if (reverse_) {
        // END_REVERSE: below start or at the GOTO target the clock becomes the
        // pose again (current_frame = time / refresh_rate) and the flag clears.
        if(goto_target_ && *goto_target_>seconds) {
            seconds=*goto_target_;goto_target_.reset();reached_target=true;
        }
        if (seconds > end_) return std::nullopt;
        check_actions(seconds,true);
        pose_time_ = seconds;
        if (start_ <= seconds && !reached_target) return seconds;
        frames_ = static_cast<std::uint32_t>(static_cast<std::int64_t>(seconds / period_));
        reverse_ = false;
        active_ = false;
        return seconds;
    }
    if(goto_target_ && seconds>*goto_target_) {
        seconds=*goto_target_;goto_target_.reset();reached_target=true;
    }
    if (seconds < start_) return std::nullopt;
    check_actions(seconds,false);
    pose_time_ = seconds;
    if (seconds > end_ || reached_target) active_ = false; // exact end stays active for this tick
    return seconds;
}
} // namespace videlicet::runtime
