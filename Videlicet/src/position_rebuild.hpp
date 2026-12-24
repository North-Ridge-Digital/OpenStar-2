#pragma once
// AN_CHANNEL_POS::rebuild_frame_values 00426C10 on plain data, shared by the run time (runtime.cpp PositionTrack) and the document layer
// (src/scene_edit/pos_rebuild.cpp). The function builds the spline path of the distinct consecutive key positions (Spline3d::Append / Calculate
// 53C5B0 / 53C640, calc_bez 53BB60), cuts it into movement runs (AN_SEGMENT_LIST::Create_segment_from_channel 4581F0), fills each run's speed curve
// (AN_CHANNEL_POS_SEGMENT::rebuild_speed_curve 426720, closeness 1e-8) and then retimes the keys of a run that are neither near the run's ends nor locked
// (Calculate_switched_axis 41B3C0): the only member of the key list that it writes and that a scene file keeps is the key time (the others are the key's
// run time `length` and its three control positions, which Save does not write).
#include "runtime_spline.hpp"
#include "runtime_tangent.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace videlicet::runtime::detail {

struct HandleIn {
    float left_angle = 0, left_weight = 0.3f;
    std::uint32_t left_mode = 0;
    float right_angle = 0, right_weight = 0.3f;
    std::uint32_t right_mode = 0;
};
struct PosKeyIn {
    double time = 0;
    std::array<float, 3> value{};
    bool locked = false, speed_enabled = false;
    HandleIn shape;
    HandleIn speed{0, 0.3f, 1, 0, 0.3f, 1};
};
// One movement run: the keys first..last (indices into the key list) between two repeated positions.
struct PosRun {
    double start = 0, end = 0, length = 0;
    std::size_t first = 0, last = 0;
    std::vector<std::array<double, 3>> points;
    std::vector<double> distance;
    std::vector<std::array<double, 2>> speed;
};
struct PosRebuild {
    std::vector<PosRun> runs;
    std::vector<double> times;  // the key times after the retiming (double, as the engine keeps them until Save writes the float)
};

inline bool same_position_key(const std::array<float, 3>& a, const std::array<float, 3>& b) { return position_equal(a, b); }

namespace pos_rebuild_impl {
using Point3 = std::array<double, 3>;
inline Point3 point_of(const PosKeyIn& key) { return {key.value[0], key.value[1], key.value[2]}; }
inline bool same_pos(Point3 a, Point3 b) { return position_equal({float(a[0]), float(a[1]), float(a[2])}, {float(b[0]), float(b[1]), float(b[2])}); }
template <std::size_t N> using V = std::array<double, N>;
template <std::size_t N> V<N> add(V<N> a, const V<N>& b) {
    for (std::size_t i = 0; i < N; ++i) a[i] += b[i];
    return a;
}
template <std::size_t N> V<N> mul(V<N> a, double s) {
    for (auto& value : a) value *= s;
    return a;
}
template <std::size_t N> V<N> sub(V<N> a, const V<N>& b) { return add(a, mul(b, -1)); }

inline std::vector<Point3> path_points(const std::vector<PosKeyIn>& keys) {
    struct Node { Point3 p, left{}, right{}; HandleIn handle; };
    std::vector<Node> nodes;
    for (const auto& key : keys) {
        const auto p = point_of(key);
        if (nodes.empty() || !same_pos(nodes.back().p, p)) nodes.push_back({p, {}, {}, key.shape});
    }
    if (nodes.size() == 1) return {nodes[0].p};
    const auto as_float = [](Point3 p) { return FloatPoint{float(p[0]), float(p[1]), float(p[2])}; };
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        auto& node = nodes[i];
        const auto& h = node.handle;
        if (h.left_mode == 1 && h.right_mode == 1) continue;
        const bool first = i == 0, last = i + 1 == nodes.size();
        const auto center = as_float(node.p);
        auto previous = first ? center : as_float(nodes[i - 1].p);
        auto next = last ? center : as_float(nodes[i + 1].p);
        bool reflected = false;
        if (nodes.size() > 2 && first) {
            previous = reflected_point(next, center, as_float(nodes[2].p));
            reflected = true;
        } else if (nodes.size() > 2 && last) {
            next = reflected_point(previous, center, as_float(nodes[nodes.size() - 3].p));
            reflected = true;
        }
        const auto frame = tangent_frame(center, previous, next, first, last, reflected);
        if (h.left_mode == 0 && h.left_weight != 0) {
            const auto control = tangent_control(rotate_tangent(frame.direction, h.left_angle, frame.axis), frame.left_length, h.left_weight);
            node.left = {control[0], control[1], control[2]};
        }
        if (h.right_mode == 0 && h.right_weight != 0) {
            const auto control = tangent_control(rotate_tangent(frame.direction, -h.right_angle, frame.axis), frame.right_length, h.right_weight);
            node.right = {control[0], control[1], control[2]};
        }
    }
    if (nodes.size() > 3 && same_pos(nodes.front().p, nodes.back().p)) {
        for (auto* node : {&nodes.front(), &nodes.back()}) {
            const auto controls = closed_position_controls(as_float(nodes.front().p), as_float(nodes[nodes.size() - 2].p), as_float(nodes[1].p),
                                                           node->handle.left_weight, node->handle.right_weight);
            for (unsigned k = 0; k < 3; ++k) {
                if (node->handle.left_mode == 0) node->left[k] = controls.left[k];
                if (node->handle.right_mode == 0) node->right[k] = controls.right[k];
            }
        }
    }
    std::vector<Point3> out{nodes[0].p};
    for (std::size_t i = 1; i < nodes.size(); ++i) {
        const auto before = out.size();
        subdivide_position(out, as_float(nodes[i - 1].p), as_float(add(nodes[i - 1].p, nodes[i - 1].right)), as_float(sub(nodes[i].p, nodes[i].left)), as_float(nodes[i].p));
        if (out.size() == before) out.push_back(nodes[i].p);
    }
    return out;
}

struct SpeedNode { double time, distance; HandleIn handle; };
inline std::vector<V<2>> speed_points(const std::vector<SpeedNode>& nodes) {
    struct Control { std::array<float, 2> point, left, right; };
    std::vector<Control> controls;
    double lx = 0, ly = 0, rx = 0, ry = 0;
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const auto& n = nodes[i];
        const auto& h = n.handle;
        const float lxf = float(std::cos(double(h.left_angle))) * h.left_weight;
        const float lyf = float(std::sin(double(h.left_angle))) * h.left_weight;
        const float rxf = float(std::cos(double(h.right_angle))) * h.right_weight;
        const float ryf = float(std::sin(double(h.right_angle))) * h.right_weight;
        if (i) {
            lx = (n.time - nodes[i - 1].time) * lxf;
            ly = (n.distance - nodes[i - 1].distance) * lyf;
        }
        if (i + 1 < nodes.size()) {
            rx = (nodes[i + 1].time - n.time) * rxf;
            ry = (n.distance - nodes[i + 1].distance) * ryf;
        }
        if (h.left_mode == 1) lx = ly = 0;
        if (h.right_mode == 1) rx = ry = 0;
        controls.push_back({{float(n.time), float(n.distance)}, {float(lx), float(ly)}, {float(rx), float(ry)}});
    }
    if (controls.empty()) throw std::invalid_argument("empty position speed curve");
    std::vector<std::array<float, 2>> points{controls.front().point};
    for (std::size_t i = 1; i < controls.size(); ++i) {
        const auto& a = controls[i - 1];
        const auto& d = controls[i];
        subdivide_scalar(points, {a.point[0], a.point[1]}, {float(a.point[0] + a.right[0]), float(a.point[1] + a.right[1])},
                         {float(d.point[0] - d.left[0]), float(d.point[1] - d.left[1])}, {d.point[0], d.point[1]}, 0.00000001);
    }
    simplify_scalar(points);
    std::vector<V<2>> out;
    for (const auto& p : points) out.push_back({p[0], p[1]});
    return out;
}

// AN_CHANNEL_DATA::Calculate_switched_axis 41B3C0 restarts from the first point. The points hold floats; the disassembly (cvtss2sd / subsd / divsd / mulsd / addsd)
// shows that the interpolation is carried out in double precision and the result is a double (an earlier reconstruction rounded every step to float, which
// changes the last bit of a retimed key in 3 of the 4,158 corpus channels).
inline double inverse_speed(const std::vector<V<2>>& points, float value) {
    if (!(points.front()[1] <= double(value))) return points.front()[0];
    for (std::size_t i = 1; i < points.size(); ++i)
        if (points[i][1] > double(value)) {
            const auto a = points[i - 1], b = points[i];
            return (b[0] - a[0]) / (b[1] - a[1]) * (double(value) - a[1]) + a[0];
        }
    return points.back()[0];
}
}  // namespace pos_rebuild_impl

// `keys` are in time order. Fewer than two keys: no runs (the engine clears its segment list and returns), times unchanged.
inline PosRebuild rebuild_position_channel(const std::vector<PosKeyIn>& keys) {
    using namespace pos_rebuild_impl;
    PosRebuild result;
    result.times.reserve(keys.size());
    for (const auto& k : keys) result.times.push_back(k.time);
    if (keys.size() < 2) return result;
    const auto points = path_points(keys);
    // Walk forward once: searching from the beginning aliases later returns to an already-visited position with the earlier occurrence.
    std::vector<std::size_t> key_points(keys.size());
    std::size_t cursor = 0;
    for (std::size_t i = 1; i < keys.size(); ++i) {
        if (!same_pos(point_of(keys[i - 1]), point_of(keys[i]))) {
            auto found = std::find_if(points.begin() + std::min(cursor + 1, points.size()), points.end(), [&](const auto& p) { return same_pos(p, point_of(keys[i])); });
            if (found == points.end()) throw std::invalid_argument("position key missing from spline");
            cursor = std::size_t(found - points.begin());
        }
        key_points[i] = cursor;
    }
    // 4581F0 calls the preceding key's virtual equality operator (44D440). Repeated positions open a new run; zero-duration runs are discarded.
    const auto append_run = [&](std::size_t first, std::size_t last) {
        const double start = keys[first].time, end = keys[last].time;
        if (start == end) return;
        PosRun run;
        run.start = start;
        run.end = end;
        run.first = first;
        run.last = last;
        const auto begin = key_points[first], finish = key_points[last];
        run.points.assign(points.begin() + begin, points.begin() + finish + 1);
        run.distance.push_back(0);
        for (std::size_t i = 1; i < run.points.size(); ++i) {
            const auto& a = run.points[i - 1];
            const auto& b = run.points[i];
            const float dx = float(b[0]) - float(a[0]), dy = float(b[1]) - float(a[1]), dz = float(b[2]) - float(a[2]);
            run.length += float(std::sqrt(double(dx * dx + dy * dy + dz * dz)));
            run.distance.push_back(run.length);
        }
        std::vector<double> times, distances;
        for (std::size_t i = first; i <= last; ++i) {
            times.push_back(keys[i].time);
            distances.push_back(run.length == 0 ? 0 : double(float(run.distance[key_points[i] - begin])) / run.length);
        }
        const auto near_endpoint = [&](double t) { return std::abs(float(t) - float(start)) <= 0.01f || std::abs(float(t) - float(end)) <= 0.01f; };
        const auto rebuild = [&] {
            std::vector<SpeedNode> nodes;
            for (std::size_t i = first; i <= last; ++i) {
                const auto& key = keys[i];
                const double time = times[i - first];
                if (near_endpoint(time) || key.locked || key.speed_enabled) {
                    auto handle = key.speed;
                    if (!key.speed_enabled) handle.left_mode = handle.right_mode = 1;
                    nodes.push_back({(time - start) / (end - start), distances[i - first], handle});
                }
            }
            return speed_points(nodes);
        };
        run.speed = rebuild();
        for (std::size_t i = first; i <= last; ++i) {
            const auto& key = keys[i];
            if (!near_endpoint(times[i - first]) && !key.locked) times[i - first] = start + (end - start) * inverse_speed(run.speed, float(distances[i - first]));
        }
        run.speed = rebuild();
        for (std::size_t i = first; i <= last; ++i) result.times[i] = times[i - first];
        result.runs.push_back(std::move(run));
    };
    std::size_t first = 0;
    for (std::size_t i = 1; i < keys.size(); ++i) {
        if (same_pos(point_of(keys[i - 1]), point_of(keys[i]))) {
            append_run(first, i - 1);
            first = i;
        }
    }
    append_run(first, keys.size() - 1);
    return result;
}

}  // namespace videlicet::runtime::detail
