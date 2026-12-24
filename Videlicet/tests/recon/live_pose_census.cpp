// A5b census: do the engine's own saved scenes carry a live pose? (docs/ARTIST_ANIMATION.md, "KEY UPDATE follows the engine")
//
//   live_pose_census <scene-root> [--list N]
//
// AN_POSITION::Animate 004563B0, AN_ROTATION 00457000, AN_SCALING 00457720 and AN_ALPHA 004100F0 write the evaluated channel into the container's own members, which Save
// writes (TRANSFORMATION::Save 006746B0, ALPHA::Save 005368D0). A scene the engine saved after a playback / SHOW therefore holds members that lie ON the animation curve
// without being a key's value. For every container group with a channel of two or more keys the stored member is classified:
//   key        = equals the value of a key (what an Update records / the author last typed)
//   on_curve   = not a key value, but equal to the channel evaluated at some time of the keys' range (grid of one engine field): a pose left by a playback
//   off_curve  = neither
// The channel evaluation is the one KEY UPDATE uses (anim_update.cpp ChannelSampler: the runtime's tracks). Read-only.
#include "anim_update.hpp"
#include "videlicet/scene_save.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <string>

namespace fs = std::filesystem;
using namespace videlicet;
using namespace videlicet::scene_edit;

namespace {
struct Count {
    long key_first = 0, key_last = 0, key_interior = 0, channels = 0, key = 0, on_curve = 0, off_curve = 0, on_curve_exact = 0, unevaluable = 0;
};
std::map<std::string, Count> stats;
long list_limit = 0, printed = 0;
long scenes = 0, scenes_on_curve = 0;
std::string current_scene;
bool scene_on_curve = false;
constexpr double kField = 1001.0 / 60000.0;
constexpr double kTolerance = 0.0005;

bool close(const std::array<float, 4>& a, const std::array<float, 4>& b, std::size_t n, double tolerance) {
    for (std::size_t i = 0; i < n; ++i)
        if (std::fabs(static_cast<double>(a[i]) - static_cast<double>(b[i])) > tolerance) return false;
    return true;
}

void classify(const std::string& what, const doc::AnimChannel& ch, const KeyValue& member, std::size_t components) {
    if (ch.keys.size() < 2) return;
    Count& c = stats[what];
    ++c.channels;
    for (std::size_t i = 0; i < ch.keys.size(); ++i)
        if (close(key_value_of(ch.keys[i], ch.kind).f, member.f, components, kTolerance)) {
            ++c.key;
            if (i == ch.keys.size() - 1) ++c.key_last;  // a key value reached at the END of a playback (or the last typed key)
            else if (i == 0) ++c.key_first;
            else ++c.key_interior;
            return;
        }
    ChannelSampler sampler(ch);
    const double first = ch.keys.front().time, last = ch.keys.back().time;
    bool any = false, exact = false;
    try {
        for (double t = first; t <= last + kField; t += kField) {
            const auto v = sampler.at(t);
            if (!v) break;
            any = true;
            if (close(v->f, member.f, components, kTolerance)) {
                ++c.on_curve;
                scene_on_curve = true;
                exact = close(v->f, member.f, components, 0.0);
                if (exact) ++c.on_curve_exact;
                if (list_limit && exact && printed < list_limit) {
                    ++printed;
                    std::cout << "on_curve " << what << " " << current_scene << " t=" << t << (exact ? " exact" : "") << "\n";
                }
                return;
            }
        }
    } catch (const std::exception&) {
        ++c.unevaluable;
        return;
    }
    if (!any) ++c.unevaluable;
    else ++c.off_curve;
}

KeyValue vec(const doc::Vec3& v) {
    KeyValue k;
    k.f = {v.x, v.y, v.z, 0.0f};
    return k;
}
KeyValue one(float v) {
    KeyValue k;
    k.f[0] = v;
    return k;
}

void walk(const std::vector<doc::ContainerNode>& nodes) {
    for (const auto& n : nodes) {
        const auto& c = n.container;
        const auto group = [&](const std::optional<doc::AnimGroup>& g, std::size_t slot) -> const doc::AnimChannel* { return g && slot < g->channels.size() ? &g->channels[slot] : nullptr; };
        if (auto* ch = group(c.transformation.position.animation, 0)) classify("position", *ch, vec(c.transformation.position.pos), 3);
        if (auto* ch = group(c.transformation.rotation.animation, 0)) classify("rotation", *ch, vec(c.transformation.rotation.rot), 3);
        if (auto* ch = group(c.transformation.scaling.animation, 0)) classify("scaling", *ch, vec(c.transformation.scaling.scale), 3);
        if (c.alpha)
            if (auto* ch = group(c.alpha->object.animation, 0)) classify("alpha", *ch, one(static_cast<float>(static_cast<double>(c.alpha->object.alpha) * 100.0)), 1);
        if (c.window_mask) {
            const auto& w = c.window_mask->object;
            const float m[4] = {w.x, w.y, w.width, w.height};
            for (std::size_t i = 0; i < 4; ++i)
                if (auto* ch = group(w.animation, i)) classify("window_mask", *ch, one(m[i]), 1);
        }
        walk(n.children);
    }
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    for (int i = 2; i + 1 < argc; ++i)
        if (std::string(argv[i]) == "--list") list_limit = std::stol(argv[i + 1]);
    for (const auto& e : fs::recursive_directory_iterator(argv[1])) {
        if (!e.is_regular_file() || e.path().extension() != ".peak") continue;
        std::ifstream in(e.path(), std::ios::binary);
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        try {
            const auto loaded = scene_save::load_scene_file(bytes);
            ++scenes;
            scene_on_curve = false;
            current_scene = e.path().lexically_relative(argv[1]).string();
            walk(loaded.scene.tree.roots);
            if (scene_on_curve) ++scenes_on_curve;
        } catch (const std::exception&) {
        }
    }
    std::cout << "scenes " << scenes << ", scenes with a member on the curve (not a key value) " << scenes_on_curve << "\n";
    for (const auto& [what, c] : stats)
        std::cout << what << ": " << c.channels << " channels with 2+ keys; member = a key value " << c.key << " (first " << c.key_first << ", last " << c.key_last << ", interior " << c.key_interior << "), on the curve " << c.on_curve << " (bit exact " << c.on_curve_exact
                  << "), off the curve " << c.off_curve << ", unevaluable " << c.unevaluable << "\n";
    return 0;
}
