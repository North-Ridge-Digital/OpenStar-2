// Engine fidelity: AN_CONTAINER::Animate 004322E0 (every group at `time - offset`) and AN_CHANNEL_ROTATE::DoAnimateCalculation 4296C0 (three scalar splines),
// checked against a corpus. For every scene:
//   1. offsets: the runtime loader's container animation offset (scene::read, tag 0C07/0C29) against the A1 document's AnimationBlock::offset;
//   2. QUATERNION keys: rotation keys whose interpolation is QUATERNION (the runtime and the document evaluate those with scalar splines / refuse);
//   3. direct pose check: for every container with a rotation channel or a nonzero offset, the runtime Instance's pose after show_director(T) equals the independent
//      evaluation of the document channel (the A5b ChannelSampler: the engine's per kind DoAnimateCalculation) at the director local time minus the offset, on a grid.
//
//   rotation_offset_census <scene-root> [--list N] [--step S]
#include "anim_update.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/scene_save.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace fs = std::filesystem;
using namespace videlicet;
using namespace videlicet::scene_edit;

namespace {
struct Totals {
    long scenes = 0, unreadable = 0, mismatched_tree = 0;
    long offsets_doc = 0, offsets_runtime = 0, offset_mismatch = 0, offset_scenes = 0;
    long rotation_channels = 0, quaternion_channels = 0, quaternion_keys = 0;
    long checked_channels = 0, exact_channels = 0, close_channels = 0, differing_channels = 0, samples = 0, quaternion_skipped = 0;
    long rotation_checked = 0, rotation_exact = 0, offset_checked = 0, offset_exact = 0;
} total;
long list_limit = 0, printed = 0;
double step = 0.0501;

void flatten(const std::vector<doc::ContainerNode>& nodes, std::vector<const doc::ContainerDoc*>& out) {
    for (const auto& n : nodes) {
        out.push_back(&n.container);
        flatten(n.children, out);
    }
}

struct Probe {
    std::size_t container = 0;
    int kind = 0;  // 1 position, 2 rotation, 3 scaling, 5 alpha
    const doc::AnimChannel* channel = nullptr;
    double offset = 0;
    bool exact = true, close = true, any = false;
    double worst = 0;
};

bool equal_bits(float a, float b) { return a == b || (std::isnan(a) && std::isnan(b)); }

void scene_check(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), {});
    const std::vector<std::uint8_t> bytes(text.begin(), text.end());
    scene_save::LoadedScene loaded;
    peak::File file;
    scene::Scene scene;
    try {
        loaded = scene_save::load_scene_file(bytes);
        file = peak::load(path);
        scene = scene::read(file, peak::parse_tags(file.payload));
    } catch (const std::exception&) {
        ++total.unreadable;
        return;
    }
    ++total.scenes;
    std::vector<const doc::ContainerDoc*> docs;
    flatten(loaded.scene.tree.roots, docs);
    std::size_t n = 0;
    while (n < scene.containers.size() && !scene.containers[n].in_geometry) ++n;
    if (n != docs.size()) {
        ++total.mismatched_tree;
        return;
    }
    std::vector<Probe> probes;
    bool scene_has_offset = false;
    for (std::size_t i = 0; i < n; ++i) {
        const auto& c = *docs[i];
        const double doc_offset = c.animation ? static_cast<double>(c.animation->offset) : 0.0;
        const double run_offset = static_cast<double>(scene.containers[i].animation_offset);
        if (doc_offset != 0) ++total.offsets_doc, scene_has_offset = true;
        if (run_offset != 0) ++total.offsets_runtime;
        if (doc_offset != run_offset) {
            ++total.offset_mismatch;
            if (list_limit && printed < list_limit) {
                ++printed;
                std::cout << "offset mismatch " << path.string() << " container " << i << " doc " << doc_offset << " runtime " << run_offset << "\n";
            }
        }
        const auto add = [&](int kind, const std::optional<doc::AnimGroup>& g) {
            if (!g || g->channels.empty() || g->channels[0].keys.size() < 2) return;
            Probe p;
            p.container = i;
            p.kind = kind;
            p.channel = &g->channels[0];
            p.offset = doc_offset;
            if (kind == 2) {
                ++total.rotation_channels;
                long q = 0;
                for (const auto& k : p.channel->keys)
                    if (k.interpolation == 1) ++q;
                if (q) ++total.quaternion_channels, total.quaternion_keys += q;
            }
            if (kind == 2 || doc_offset != 0) probes.push_back(p);
        };
        add(1, c.transformation.position.animation);
        add(2, c.transformation.rotation.animation);
        add(3, c.transformation.scaling.animation);
        if (c.alpha) add(5, c.alpha->object.animation);
    }
    if (scene_has_offset) ++total.offset_scenes;
    if (probes.empty()) return;
    // the grid: director times from 0 to the end of the longest probed channel (offset, swing and loops included), at most 400 samples per scene
    double end = 0;
    for (const auto& p : probes) {
        double last = p.channel->keys.back().time * (p.channel->swing ? 2 : 1);
        if (p.channel->loop) last *= p.channel->loop_counter;
        end = std::max(end, last + p.offset);
    }
    end = std::min(end + 0.5, 40.0);
    const double stride = std::max(step, end / 400.0);
    try {
        runtime::Instance view(scene);
        view.configure_playback(1001.0 / 60000.0);
        std::vector<ChannelSampler> samplers;
        for (const auto& p : probes) samplers.emplace_back(*p.channel);
        for (double t = 0; t <= end; t += stride) {
            for (std::size_t d = 0; d < view.directors().size(); ++d) view.show_director(d, t);
            for (std::size_t k = 0; k < probes.size(); ++k) {
                auto& p = probes[k];
                if (p.container >= view.owners().size() || !view.owners()[p.container]) continue;
                const std::size_t d = *view.owners()[p.container];
                const double local = std::max(0.0, view.playback(d).pose_time() - static_cast<double>(view.directors()[d].start));
                std::optional<KeyValue> expected;
                try {
                    expected = samplers[k].at(local - p.offset);
                } catch (const std::exception&) {
                    ++total.quaternion_skipped;
                    continue;
                }
                if (!expected) continue;
                const auto& pose = view.pose()[p.container];
                std::array<float, 3> got{};
                std::size_t components = 3;
                if (p.kind == 1 && pose.position) got = {pose.position->x, pose.position->y, pose.position->z};
                else if (p.kind == 2 && pose.rotation) got = {pose.rotation->x, pose.rotation->y, pose.rotation->z};
                else if (p.kind == 3 && pose.scaling) got = {pose.scaling->x, pose.scaling->y, pose.scaling->z};
                else if (p.kind == 5) {
                    components = 1;
                    float a = static_cast<float>(static_cast<double>(expected->f[0]) / 100.0);
                    expected->f[0] = a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
                    if (!pose.alpha) continue;
                    got[0] = *pose.alpha;
                } else
                    continue;
                p.any = true;
                ++total.samples;
                for (std::size_t c = 0; c < components; ++c) {
                    const double diff = std::fabs(static_cast<double>(got[c]) - static_cast<double>(expected->f[c]));
                    p.worst = std::max(p.worst, diff);
                    if (!equal_bits(got[c], expected->f[c])) p.exact = false;
                    if (diff > 1e-4 * std::max(1.0, std::fabs(static_cast<double>(expected->f[c])))) p.close = false;
                }
            }
        }
    } catch (const std::exception& e) {
        std::cerr << path.string() << ": " << e.what() << "\n";
        return;
    }
    for (const auto& p : probes) {
        if (!p.any) continue;
        ++total.checked_channels;
        if (p.exact) ++total.exact_channels;
        if (p.close) ++total.close_channels;
        if (!p.close) {
            ++total.differing_channels;
            if (list_limit && printed < list_limit) {
                ++printed;
                std::cout << "differs " << path.string() << " container " << p.container << " kind " << p.kind << " worst " << p.worst << " offset " << p.offset << "\n";
            }
        }
        if (p.kind == 2) ++total.rotation_checked, total.rotation_exact += p.exact;
        if (p.offset != 0) ++total.offset_checked, total.offset_exact += p.exact;
    }
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    for (int i = 2; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--list") list_limit = std::stol(argv[i + 1]);
        if (std::string(argv[i]) == "--step") step = std::stod(argv[i + 1]);
    }
    for (const auto& e : fs::recursive_directory_iterator(argv[1]))
        if (e.is_regular_file() && e.path().extension() == ".peak") scene_check(e.path());
    const auto& t = total;
    std::cout << "scenes " << t.scenes << " (unreadable " << t.unreadable << ", container count differs between the loaders " << t.mismatched_tree << ")\n"
              << "offsets: document " << t.offsets_doc << ", runtime " << t.offsets_runtime << ", containers where they differ " << t.offset_mismatch << ", scenes with an offset " << t.offset_scenes << "\n"
              << "rotation channels (2+ keys) " << t.rotation_channels << ", with QUATERNION keys " << t.quaternion_channels << " (" << t.quaternion_keys << " keys)\n"
              << "direct pose check: " << t.checked_channels << " channels, " << t.samples << " samples; bit-identical " << t.exact_channels << ", within 1e-4 " << t.close_channels << ", differing " << t.differing_channels
              << " (QUATERNION samples skipped " << t.quaternion_skipped << ")\n"
              << "  rotation: " << t.rotation_exact << " of " << t.rotation_checked << " bit-identical; with an offset: " << t.offset_exact << " of " << t.offset_checked << " bit-identical\n";
    return 0;
}
