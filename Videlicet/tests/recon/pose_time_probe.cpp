// Engine fidelity: where does an engine-saved pose member lie on its animation curve? (docs/ARTIST_ANIMATION.md, the scenes of the live pose replay that keep a few differing fields)
//
//   pose_time_probe <scene.peak> <T seconds> [--tol X]
//
// The scene is shown at T on every director (the replay's render model). For every container group with a channel of two or more keys whose stored member differs from the render model's pose,
// the channel is evaluated on a fine grid of the director local time (minus the container offset) and the times at which it produces the stored value (within the tolerance) are listed, together
// with the time the render model used. If the differences are a clock difference the offsets t* - t are the same for every member of a director; if the stored value is on no point of the
// curve the member is not a pose of this channel at all.
#include "anim_update.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/scene_save.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>

using namespace videlicet;
using namespace videlicet::scene_edit;

namespace {
void flatten(const std::vector<doc::ContainerNode>& nodes, std::vector<const doc::ContainerDoc*>& out) {
    for (const auto& n : nodes) {
        out.push_back(&n.container);
        flatten(n.children, out);
    }
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    double tolerance = 2e-5;
    for (int i = 3; i + 1 < argc; ++i)
        if (std::string(argv[i]) == "--tol") tolerance = std::stod(argv[i + 1]);
    const double T = std::stod(argv[2]);
    std::ifstream in(argv[1], std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), {});
    const auto loaded = scene_save::load_scene_file(std::vector<std::uint8_t>(text.begin(), text.end()));
    const auto file = peak::load(argv[1]);
    runtime::Instance view(scene::read(file, peak::parse_tags(file.payload)));
    view.configure_playback(1001.0 / 60000.0);
    for (std::size_t d = 0; d < view.directors().size(); ++d) view.show_director(d, T);
    std::vector<const doc::ContainerDoc*> docs;
    flatten(loaded.scene.tree.roots, docs);
    std::cout << std::setprecision(9) << "directors:";
    for (std::size_t d = 0; d < view.directors().size(); ++d)
        std::cout << " [" << view.directors()[d].name << " start " << view.directors()[d].start << " pose_time " << view.playback(d).pose_time() << "]";
    std::cout << "\n";
    for (std::size_t i = 0; i < docs.size() && i < view.pose().size(); ++i) {
        const auto& c = *docs[i];
        if (!view.owners()[i]) continue;
        const std::size_t d = *view.owners()[i];
        const double local = std::max(0.0, view.playback(d).pose_time() - static_cast<double>(view.directors()[d].start));
        const double offset = c.animation ? static_cast<double>(c.animation->offset) : 0.0;
        const auto& pose = view.pose()[i];
        struct Item {
            const char* name;
            const doc::AnimChannel* ch;
            std::array<float, 3> saved, ours;
            std::size_t n;
        };
        std::vector<Item> items;
        const auto group = [&](const std::optional<doc::AnimGroup>& g) -> const doc::AnimChannel* { return g && !g->channels.empty() && g->channels[0].keys.size() >= 2 ? &g->channels[0] : nullptr; };
        if (auto* ch = group(c.transformation.position.animation); ch && pose.position)
            items.push_back({"position", ch, {c.transformation.position.pos.x, c.transformation.position.pos.y, c.transformation.position.pos.z}, {pose.position->x, pose.position->y, pose.position->z}, 3});
        if (auto* ch = group(c.transformation.rotation.animation); ch && pose.rotation)
            items.push_back({"rotation", ch, {c.transformation.rotation.rot.x, c.transformation.rotation.rot.y, c.transformation.rotation.rot.z}, {pose.rotation->x, pose.rotation->y, pose.rotation->z}, 3});
        if (auto* ch = group(c.transformation.scaling.animation); ch && pose.scaling)
            items.push_back({"scaling", ch, {c.transformation.scaling.scale.x, c.transformation.scaling.scale.y, c.transformation.scaling.scale.z}, {pose.scaling->x, pose.scaling->y, pose.scaling->z}, 3});
        if (c.alpha)
            if (auto* ch = group(c.alpha->object.animation); ch && pose.alpha)
                items.push_back({"alpha", ch, {static_cast<float>(static_cast<double>(c.alpha->object.alpha) * 100.0), 0, 0}, {static_cast<float>(static_cast<double>(*pose.alpha) * 100.0), 0, 0}, 1});
        for (const auto& it : items) {
            bool differs = false;
            for (std::size_t k = 0; k < it.n; ++k)
                if (std::fabs(static_cast<double>(it.saved[k]) - it.ours[k]) > 1e-9 * std::max(1.0, std::fabs(static_cast<double>(it.saved[k])))) differs = true;
            if (!differs) continue;
            ChannelSampler sampler(*it.ch);
            const double used = local - offset;
            std::cout << "container " << i << " '" << c.name << "' director " << view.directors()[d].name << " " << it.name << " used t=" << used << " (local " << local << ", offset " << offset
                      << ") saved";
            for (std::size_t k = 0; k < it.n; ++k) std::cout << " " << it.saved[k];
            std::cout << " ours";
            for (std::size_t k = 0; k < it.n; ++k) std::cout << " " << it.ours[k];
            std::cout << " keys " << it.ch->keys.front().time << ".." << it.ch->keys.back().time << (it.ch->loop ? " loop" : "") << (it.ch->swing ? " swing" : "") << "\n   t* (value equals the saved one):";
            const double last = it.ch->keys.back().time * (it.ch->swing ? 2 : 1) * (it.ch->loop ? it.ch->loop_counter : 1);
            int found = 0;
            const auto error_at = [&](double t) {
                const auto v = sampler.at(t);
                if (!v) return 1e30;
                double worst = 0;
                for (std::size_t k = 0; k < it.n; ++k) worst = std::max(worst, std::fabs(static_cast<double>(v->f[k]) - it.saved[k]) / std::max(1.0, std::fabs(static_cast<double>(it.saved[k]))));
                return worst;
            };
            const double grid = 1.0 / 6000.0;
            double prev2 = 1e30, prev1 = 1e30, best = 1e30, best_t = 0;
            try {
                for (double t = -0.5; t <= last + 0.5 && found < 8; t += grid) {
                    const double e = error_at(t);
                    if (e < best) best = e, best_t = t;
                    if (prev1 <= prev2 && prev1 <= e && prev1 < 1e-2) {  // local minimum at t - grid: refine inside [t - 2 grid, t]
                        double lo = t - 2 * grid, hi = t;
                        for (int n = 0; n < 60; ++n) {
                            const double a = lo + (hi - lo) / 3, b = hi - (hi - lo) / 3;
                            if (error_at(a) < error_at(b)) hi = b; else lo = a;
                        }
                        const double tm = (lo + hi) / 2, em = error_at(tm);
                        if (em < best) best = em, best_t = tm;
                        if (em <= tolerance) {
                            ++found;
                            std::cout << " " << tm << " (" << (tm - used) << " s = " << ((tm - used) / (1001.0 / 60000.0)) << " fields, err " << em << ")";
                        }
                    }
                    prev2 = prev1;
                    prev1 = e;
                }
            } catch (const std::exception&) {
            }
            if (!found) std::cout << " none; closest t=" << best_t << " off by " << best;
            std::cout << "\n";
        }
    }
    return 0;
}
