#include "videlicet/runtime.hpp"
#include "runtime_spline.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace videlicet::runtime {
namespace {
using P=std::array<double,2>;
}

IntegerTrack::IntegerTrack(const scene::Channel& channel):channel_(channel) {
    for(std::size_t i=0;i<channel.keys.size();++i) {
        const auto& key=channel.keys[i];
        if(key.value.size()!=1 || !std::isfinite(key.value[0]) || !std::isfinite(key.time) ||
           double(key.value[0])<std::numeric_limits<std::int32_t>::min() ||
           double(key.value[0])>std::numeric_limits<std::int32_t>::max() ||
           (i && key.time<channel.keys[i-1].time)) throw std::invalid_argument("invalid integer animation key");
        // AN_KEY_INT::Load 44CF50 reads float storage then truncates to int.
        values_.push_back(static_cast<std::int32_t>(key.value[0]));
    }
}

std::optional<std::int32_t> IntegerTrack::sample(double seconds) const {
    if(!std::isfinite(seconds)) throw std::invalid_argument("nonfinite integer sample time");
    if(values_.size()<2) return std::nullopt;
    const double period=double(channel_.keys.back().time)*(channel_.swing?2:1);
    if(channel_.loop) {
        if(period==0) throw std::invalid_argument("zero integer loop period");
        const double total=std::bit_cast<std::int32_t>(channel_.loop_count)*period;
        if(seconds>total) seconds=total-0.0001;
        seconds=(seconds/period-std::trunc(seconds/period))*period;
    }
    if(channel_.swing && seconds>period*0.5) seconds=period-seconds;
    if(seconds<channel_.keys.front().time) return values_.front();
    for(std::size_t i=1;i<values_.size();++i) if(seconds<channel_.keys[i].time) {
        const double start=channel_.keys[i-1].time,end=channel_.keys[i].time;
        const double value=(double(values_[i])-values_[i-1])*(seconds-start)/(end-start)+values_[i-1];
        auto integer=static_cast<std::int32_t>(value);
        // 421E19 compares the fractional remainder with double 0.49999999
        // (873D90), after truncation toward zero. Negatives are asymmetric.
        if(value-integer>=0.49999999) ++integer;
        return integer;
    }
    return values_.back();
}

FloatTrack::FloatTrack(const scene::Channel& channel,double closeness):channel_(channel) {
    if(!std::isfinite(closeness) || closeness<=0) throw std::invalid_argument("invalid scalar spline tolerance");
    for(std::size_t i=0;i<channel.keys.size();++i) {
        const auto& key=channel.keys[i];const auto& h=key.shape;
        if(key.value.size()!=1 || !std::isfinite(key.value[0]) || !std::isfinite(key.time) ||
           !std::isfinite(h.left_angle) || !std::isfinite(h.right_angle) || !std::isfinite(h.left_weight) || !std::isfinite(h.right_weight))
            throw std::invalid_argument("invalid scalar key");
    }
    if(channel.keys.size()<2) return;
    struct Node {std::array<float,2> p{},left{},right{};};
    std::vector<Node> nodes;
    double lx=0,ly=0,rx=0,ry=0;
    for(std::size_t i=0;i<channel.keys.size();++i) {
        const auto& key=channel.keys[i];const auto& h=key.shape;
        // Original rounds trig results and products to float before interval scaling.
        const float lxf=float(std::cos(double(h.left_angle)))*h.left_weight;
        const float lyf=float(std::sin(double(h.left_angle)))*h.left_weight;
        const float rxf=float(std::cos(-double(h.right_angle)))*h.right_weight;
        const float ryf=float(std::sin(-double(h.right_angle)))*h.right_weight;
        if(i) {lx=(double(key.time)-channel.keys[i-1].time)*lxf;ly=(double(key.value[0])-channel.keys[i-1].value[0])*lyf;}
        if(i+1<channel.keys.size()) {rx=(double(channel.keys[i+1].time)-key.time)*rxf;ry=(double(key.value[0])-channel.keys[i+1].value[0])*ryf;}
        if(h.left_mode==1) lx=ly=0;
        if(h.right_mode==1) rx=ry=0;
        nodes.push_back({{key.time,key.value[0]},{float(lx),float(ly)},{float(rx),float(ry)}});
    }
    points_.push_back(nodes[0].p);
    for(std::size_t i=1;i<nodes.size();++i) {
        const auto& a=nodes[i-1];const auto& d=nodes[i];P b{},c{};
        for(unsigned k=0;k<2;++k) {b[k]=float(a.p[k]+a.right[k]);c[k]=float(d.p[k]-d.left[k]);}
        detail::subdivide_scalar(points_,{a.p[0],a.p[1]},b,c,{d.p[0],d.p[1]},closeness);
    }
    detail::simplify_scalar(points_);
}

std::optional<float> FloatTrack::sample(double seconds) const {
    if(!std::isfinite(seconds)) throw std::invalid_argument("nonfinite scalar sample time");
    if(channel_.keys.size()<2 || points_.empty()) return std::nullopt;
    const double period=double(channel_.keys.back().time)*(channel_.swing?2:1);
    if(channel_.loop) {
        if(period==0) throw std::invalid_argument("zero scalar loop period");
        const double total=channel_.loop_count*period;
        if(seconds>total) seconds=total-0.0001;
        seconds=(seconds/period-std::trunc(seconds/period))*period;
    }
    if(channel_.swing && seconds>period*0.5) seconds=period-seconds;
    return detail::sample_scalar_cursor(points_,sample_cursor_,seconds);
}

// AN_CHANNEL_SCALE 42B280: the x/y/z components are three independent
// AN_CHANNEL_DATA scalars sharing the key timeline, so each component gets
// the float channel's exact interpolation (clamped, Bezier-eased).
ScaleTrack::ScaleTrack(const scene::Channel& channel) {
    if (channel.keys.size() < 2) return; // matches the <2-key never-write rule
    for (unsigned component = 0; component < 3; ++component) {
        scene::Channel scalar;
        scalar.property = channel.property;
        scalar.swing = channel.swing;
        scalar.loop = channel.loop;
        scalar.loop_count = channel.loop_count;
        scalar.runtime_fed = channel.runtime_fed;
        for (const auto& key : channel.keys) {
            if (key.value.size() != 3 || !std::isfinite(key.value[component]) || !std::isfinite(key.time))
                throw std::invalid_argument("invalid scaling key");
            scene::Keyframe single;
            single.time = key.time;
            single.value = {key.value[component]};
            single.shape = key.shape;
            single.has_easing = key.has_easing;
            single.name = key.name;
            scalar.keys.push_back(single);
        }
        // 42C00F writes double 2.5e-5 (874618) to all three splines.
        components_.emplace_back(scalar,2.5e-5);
    }
}

std::optional<Point> ScaleTrack::sample(double seconds) const {
    if (components_.size() != 3) return std::nullopt;
    const auto x = components_[0].sample(seconds);
    const auto y = components_[1].sample(seconds);
    const auto z = components_[2].sample(seconds);
    if (!x || !y || !z) return std::nullopt;
    return Point{*x, *y, *z};
}

RotationTrack::RotationTrack(const scene::Channel& channel) : channel_(channel) {
    if (channel.keys.size() < 2) return;
    for (unsigned component = 0; component < 3; ++component) {
        scene::Channel scalar;
        scalar.property = channel.property;
        scalar.swing = channel.swing;
        scalar.loop = channel.loop;
        scalar.loop_count = channel.loop_count;
        scalar.runtime_fed = channel.runtime_fed;
        for (const auto& key : channel.keys) {
            if (key.value.size() != 3 || !std::isfinite(key.value[component]) || !std::isfinite(key.time))
                throw std::invalid_argument("invalid rotation key");
            scene::Keyframe single;
            single.time = key.time;
            single.value = {key.value[component]};
            single.shape = key.shape;
            single.has_easing = key.has_easing;
            single.name = key.name;
            scalar.keys.push_back(single);
        }
        components_.emplace_back(scalar, 0.01); // Spline::closeness set before Spline::Calculate (42A020)
    }
}

std::optional<Point> RotationTrack::sample(double seconds) const {
    if (!std::isfinite(seconds)) throw std::invalid_argument("non-finite scene time");
    if (components_.size() != 3) return std::nullopt;
    // AN_CHANNEL_BASE::calculate_animation_time, then the first / last key tests of 4296C0
    double t = seconds;
    const double period = double(channel_.keys.back().time) * (channel_.swing ? 2 : 1);
    if (channel_.loop && period != 0) {
        const double total = channel_.loop_count * period;
        if (t > total) t = total - 0.0001;
        t = (t / period - std::trunc(t / period)) * period;
    }
    if (channel_.swing && period != 0 && t > period * 0.5) t = period - t;
    const auto rotation = [](const scene::Keyframe& key) { return Point{key.value[0], key.value[1], key.value[2]}; };
    if (double(channel_.keys.front().time) > t) return rotation(channel_.keys.front());
    if (!(double(channel_.keys.back().time) > t)) return rotation(channel_.keys.back());
    std::size_t after = 1;
    while (!(double(channel_.keys[after].time) > t)) ++after;
    const auto& before = channel_.keys[after - 1];
    if (before.interpolation == 1) { // QUATERNION segment of 4296C0
        const auto& next = channel_.keys[after];
        const auto fraction = static_cast<float>((t - double(before.time)) / (double(next.time) - double(before.time)));
        const auto r = quaternion_rotation({before.value[0], before.value[1], before.value[2]}, {next.value[0], next.value[1], next.value[2]}, fraction,
                                           static_cast<std::int32_t>(before.extra_spins));
        return Point{r[0], r[1], r[2]};
    }
    const auto x = components_[0].sample(seconds);
    const auto y = components_[1].sample(seconds);
    const auto z = components_[2].sample(seconds);
    if (!x || !y || !z) return std::nullopt;
    return Point{*x, *y, *z};
}
}
