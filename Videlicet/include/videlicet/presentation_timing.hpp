#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include "videlicet/scene.hpp"
#include <span>
#include <stdexcept>
#include <string>

namespace videlicet::presentation {
struct Pause { double frame, weight; std::string name; };

// Controller-side forward, pause-only schedule, NOT the engine event dispatcher.
// VizDirector::CalcUsableTime and VizDirectorEvent::Duration distribute the
// scene's spare frames in proportion to authored pause durations.
inline double pause_timeline_frame(double elapsed, double scene_duration,
                                  double timeline_duration, std::span<const Pause> pauses) {
    const auto valid=[](double x){return std::isfinite(x)&&x>=0;};
    if(!valid(elapsed)||!valid(scene_duration)||!valid(timeline_duration))
        throw std::invalid_argument("invalid presentation timing");
    double total=0,previous=-1;
    for(const auto& pause:pauses) {
        if(!valid(pause.frame)||!valid(pause.weight)||pause.frame<previous||pause.frame>timeline_duration)
            throw std::invalid_argument("invalid pause schedule");
        previous=pause.frame;total+=pause.weight;
    }
    if(!std::isfinite(total)) throw std::invalid_argument("pause weight overflow");
    const double spare=std::max(0.0,scene_duration-timeline_duration);
    double held=0;
    for(const auto& pause:pauses) {
        const double begin=pause.frame+held;
        const double duration=total==0?0:(pause.weight/total)*spare;
        if(elapsed<begin) break;
        if(elapsed<begin+duration) return pause.frame;
        held+=duration;
    }
    return elapsed-held;
}

// Load-time controller PAUSE_LENGTH writes for a validated pause-only layout.
// Configures a scene copy before startup, not live mutation or wire dispatch.
// The controller addresses events by key name, as VizDirector::ScheduleEvents
// writes KEY*$name*PAUSE_LENGTH SET per layout event before playback; the
// manifest carries that name from the mounted SceneLayout. Engine event times
// are float seconds that need not land on layout frame positions, so position
// or tolerance matching would be an approximation. Reject unmatched,
// duplicated, unnamed or non-pause engine events instead.
inline void configure_pause_lengths(scene::Timeline& timeline,double scene_duration,
                                    double timeline_duration,std::span<const Pause> pauses,
                                    double period) {
    if(!std::isfinite(period) || period<=0) throw std::invalid_argument("invalid pause period");
    (void)pause_timeline_frame(0,scene_duration,timeline_duration,pauses);
    if(timeline.events.size()!=pauses.size()) throw std::invalid_argument("layout/event count mismatch");
    double total=0;
    for(const auto& pause:pauses) {
        if(pause.name.empty()) throw std::invalid_argument("unnamed layout pause");
        total+=pause.weight;
    }
    auto updated=timeline.events;
    std::vector<bool> used(updated.size(),false);
    for(const auto& pause:pauses) {
        std::optional<std::size_t> match;
        for(std::size_t i=0;i<updated.size();++i)
            if(updated[i].name==pause.name) {
                if(match) throw std::invalid_argument("ambiguous pause name");
                match=i;
            }
        if(!match || used[*match] || updated[*match].value!=3)
            throw std::invalid_argument("layout pause does not identify a named engine pause");
        used[*match]=true;
        const double seconds=total==0?0:pause.weight*std::max(0.0,scene_duration-timeline_duration)/total*period;
        if(!std::isfinite(seconds) || seconds>std::numeric_limits<float>::max())
            throw std::invalid_argument("pause duration overflow");
        updated[*match].pause_length=static_cast<float>(seconds);
    }
    timeline.events=std::move(updated);
}
}
