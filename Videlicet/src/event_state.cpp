#include "videlicet/event_state.hpp"
#include <cmath>
#include <algorithm>
#include <stdexcept>
namespace videlicet::runtime {
namespace {
bool near(double a,double b) {return std::abs(float(a)-float(b))<=0.01f;}
void finite(double value) {if(!std::isfinite(value)) throw std::invalid_argument("nonfinite event time");}
}
EventState::EventState(std::vector<scene::EventKey> keys):keys_(std::move(keys)),passed_(keys_.size(),false) {
    for(const auto& key:keys_) {finite(key.time);finite(key.pause_length);}
}
void EventState::reset(double time,bool reverse) {
    finite(time);
    for(std::size_t i=0;i<keys_.size();++i) {
        const auto& key=keys_[i];
        if(key.value==0 || key.value==3 || key.value==4)
            passed_[i]=(reverse?key.time>time:time>key.time) || near(key.time,time);
    }
}
void EventState::reset_all(bool passed) {std::fill(passed_.begin(),passed_.end(),passed);}
std::optional<double> EventState::stop(double time,bool reverse,const std::function<void()>& next_tag) {
    finite(time);
    for(std::size_t n=0;n<keys_.size();++n) {
        const auto i=reverse?keys_.size()-1-n:n;
        const auto& key=keys_[i];
        if(passed_[i] || key.direction==(reverse?1:2)) continue;
        if((reverse?key.time<=time:time<=key.time) && !near(key.time,time)) return {};
        if(key.value==0) {passed_[i]=true;return key.time;}
        if(!reverse && key.value==4) {
            if(!next_tag) throw std::invalid_argument("NextTag event requires playlist callback");
            passed_[i]=true;next_tag();
        }
    }
    return {};
}
std::optional<EventState::Pause> EventState::pause(double time,bool reverse) const {
    finite(time);
    // Original pause check traverses forward in both playback directions and
    // does not consult the direction flag. Detection does not mark it passed.
    for(std::size_t i=0;i<keys_.size();++i) {
        const auto& key=keys_[i];
        if(key.value!=3 || passed_[i]) continue;
        if((reverse?key.time>time:time>key.time) || near(key.time,time))
            return Pause{i,key.time,reverse?key.time-key.pause_length:key.time+key.pause_length};
    }
    return {};
}
void EventState::finish_pause(std::size_t index) {
    if(keys_.at(index).value!=3) throw std::invalid_argument("not a timed-pause event");
    passed_[index]=true;
}
}

namespace videlicet::runtime {
namespace {
// |(float)key - (float)time| <= 0.0099999998 as compiled (the float difference of 416A40 / 4168E0).
bool within_action_tolerance(double key,double time) {
    return std::fabs(static_cast<float>(static_cast<double>(static_cast<float>(key))-time))<=0.0099999998;
}
}
ActionState::ActionState(std::vector<scene::ActionChannel> channels):channels_(std::move(channels)) {
    for(const auto& channel:channels_) {
        std::vector<KeyState> keys(channel.keys.size());
        for(std::size_t k=0;k<keys.size();++k) keys[k].count_down=channel.keys[k].count_down_value;  // Load 447E40: current = value
        state_.push_back(std::move(keys));
    }
}
void ActionState::reset(double time,bool reverse) {
    for(std::size_t c=0;c<channels_.size();++c)
        for(std::size_t k=0;k<channels_[c].keys.size();++k) {
            const double key=channels_[c].keys[k].time;
            state_[c][k].passed=(reverse ? key>time : time>key) || within_action_tolerance(key,time);
        }
}
void ActionState::reset_all(bool passed) {
    for(auto& keys:state_) for(auto& key:keys) key.passed=passed;
}
void ActionState::reset_count_down() {
    for(std::size_t c=0;c<channels_.size();++c)
        for(std::size_t k=0;k<channels_[c].keys.size();++k) state_[c][k].count_down=channels_[c].keys[k].count_down_value;
}
void ActionState::execute(std::size_t channel,std::size_t key,std::vector<Fired>& fired) {
    const auto& value=channels_[channel].keys[key];
    if(value.text.empty()) return;  // execute 448060: an empty value does nothing (count down untouched)
    if(value.use_count_down) {
        auto& current=state_[channel][key].count_down;
        const bool negative=current-1<0;
        --current;
        if(negative) return;
    }
    fired.push_back({channel,key,value.text,value.mode});
}
void ActionState::check(double time,bool reverse,std::vector<Fired>& fired) {
    for(std::size_t c=0;c<channels_.size();++c) {
        const auto& keys=channels_[c].keys;
        const auto visit=[&](std::size_t k) {
            auto& state=state_[c][k];
            if(state.passed) return;
            const double at=keys[k].time;
            if(!((reverse ? at>time : time>at) || within_action_tolerance(at,time))) return;
            state.passed=true;
            const auto direction=keys[k].direction;
            if(reverse ? (direction==0 || direction==2) : direction<=1) execute(c,k,fired);
        };
        if(reverse) for(std::size_t k=keys.size();k-->0;) visit(k);
        else for(std::size_t k=0;k<keys.size();++k) visit(k);
    }
}
std::vector<ActionCommand> split_action_text(const std::string& text,std::int32_t mode,const std::string& this_scene,const std::string& this_editor) {
    std::vector<std::string> fields;
    {
        std::string field;
        for(const char ch:text) {
            if(ch==';') {fields.push_back(field);field.clear();}
            else field+=ch;
        }
        fields.push_back(field);
    }
    std::vector<ActionCommand> out;
    for(std::size_t i=0;i<fields.size();++i) {
        std::string command=fields[i];
        while(!command.empty() && command.back()=='\\' && i+1<fields.size()) {
            command.back()=';';
            command+=fields[++i];
        }
        const auto first=command.find_first_not_of(' ');  // OTC_String::trim
        if(first==std::string::npos) continue;
        command=command.substr(first,command.find_last_not_of(' ')-first+1);
        if(mode==1) {out.push_back({command,true});continue;}
        const auto replace_all=[&](const std::string& word,const std::string& with) {
            for(auto at=command.find(word);at!=std::string::npos;at=command.find(word)) command.replace(at,word.size(),with);
        };
        replace_all("THIS_SCENE",this_scene);
        replace_all("THIS_EDITOR",this_editor);
        out.push_back({command,false});
    }
    return out;
}
}
