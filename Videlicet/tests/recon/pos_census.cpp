// Census of the position (Pos) animation channels of a unit and the fixed point test of AN_CHANNEL_POS::rebuild_frame_values 00426C10.
//
//   pos_census <scene-root> [--list N]
//
// For every Pos channel with two or more keys (container position, camera position, light position) the retiming of the document layer
// (src/scene_edit/pos_rebuild.cpp, the algorithm of src/position_rebuild.hpp) is run on a copy; the engine saved the file after its own rebuild, so every stored
// time must be a fixed point. Counts channels, keys, the reachable edge cases (unlocked interior keys, equal times, keys closer than 0.01 s, closed paths, handle
// states) and the number of channels / keys whose retimed time differs from the stored one. Read-only.
#include "pos_rebuild.hpp"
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

namespace {
struct Stats {
    long scenes = 0, scenes_with_pos = 0, channels = 0, channels_one_key = 0, channels_checked = 0, keys = 0;
    long channels_locked_all = 0, channels_unlocked_interior = 0, keys_unlocked_interior = 0, keys_locked = 0, keys_speed = 0;
    long equal_time_pairs = 0, close_pairs = 0, closed = 0, closed_first_last_equal = 0;
    long handle_default = 0, handle_other = 0, speed_default = 0, speed_other = 0, handle_lock_nonzero = 0, speed_lock_nonzero = 0;
    long channels_mismatch = 0, keys_mismatch = 0, channels_swing_loop = 0, repeated_positions = 0;
    long weights_05 = 0, weights_03 = 0, weights_other = 0, name_nonempty = 0;
    std::map<std::string, long> by_owner;
    std::map<std::string, long> mismatch_by_owner;
    long printed = 0;
};
Stats st;
long list_limit = 0;
std::string current_scene;

bool is_default_handle(const doc::BezierHandle& h, float weight) {
    return h.left_angle == 0 && h.right_angle == 0 && h.left_mode == 0 && h.right_mode == 0 && h.left_weight == weight && h.right_weight == weight && h.lock_mode == 0;
}

void examine(const doc::AnimChannel& ch, const std::string& owner) {
    ++st.channels;
    ++st.by_owner[owner];
    if (ch.keys.size() < 2) {
        if (!ch.keys.empty()) ++st.channels_one_key;
        return;
    }
    ++st.channels_checked;
    st.keys += static_cast<long>(ch.keys.size());
    if (ch.swing || ch.loop) ++st.channels_swing_loop;
    if (ch.closed) {
        ++st.closed;
        if (ch.keys.front().value == ch.keys.back().value) ++st.closed_first_last_equal;
    }
    bool any_unlocked_interior = false;
    for (std::size_t i = 0; i < ch.keys.size(); ++i) {
        const auto& k = ch.keys[i];
        if (k.locked) ++st.keys_locked;
        if (k.use_speed_handle) ++st.keys_speed;
        if (!k.name.empty()) ++st.name_nonempty;
        if (i > 0 && i + 1 < ch.keys.size() && !k.locked) {
            ++st.keys_unlocked_interior;
            any_unlocked_interior = true;
        }
        if (i > 0) {
            const float d = std::fabs(ch.keys[i].time - ch.keys[i - 1].time);
            if (d == 0) ++st.equal_time_pairs;
            else if (d <= 0.0099999998f) ++st.close_pairs;
            if (ch.keys[i].value == ch.keys[i - 1].value) ++st.repeated_positions;
        }
        if (is_default_handle(k.handle, 0.5f)) ++st.handle_default;
        else ++st.handle_other;
        if (k.handle.lock_mode != 0) ++st.handle_lock_nonzero;
        if (k.speed_handle.left_angle == 0 && k.speed_handle.right_angle == 0 && k.speed_handle.left_weight == 0.3f && k.speed_handle.right_weight == 0.3f && k.speed_handle.left_mode == 0 &&
            k.speed_handle.right_mode == 0)
            ++st.speed_default;
        else ++st.speed_other;
        if (k.speed_handle.lock_mode != 0) ++st.speed_lock_nonzero;
        if (k.handle.left_weight == 0.5f) ++st.weights_05;
        else if (k.handle.left_weight == 0.3f) ++st.weights_03;
        else ++st.weights_other;
    }
    if (any_unlocked_interior) ++st.channels_unlocked_interior;
    doc::AnimChannel copy = ch;
    const std::size_t changed = scene_edit::rebuild_pos_channel(copy);
    if (changed) {
        ++st.channels_mismatch;
        st.keys_mismatch += static_cast<long>(changed);
        ++st.mismatch_by_owner[owner];
        if (st.printed < list_limit) {
            ++st.printed;
            std::cout.precision(9); std::cout << "MISMATCH " << current_scene << " " << owner << " keys=" << ch.keys.size() << " changed=" << changed << "\n";
            for (std::size_t i = 0; i < ch.keys.size(); ++i)
                if (ch.keys[i].time != copy.keys[i].time)
                    std::cout << "   key " << i + 1 << " stored " << ch.keys[i].time << " rebuilt " << copy.keys[i].time << " locked=" << ch.keys[i].locked.byte+0 << " speed=" << ch.keys[i].use_speed_handle.byte+0
                              << " value " << ch.keys[i].value[0] << " " << ch.keys[i].value[1] << " " << ch.keys[i].value[2] << "\n";
        }
    }
}

bool scene_has_pos = false;
void walk(const std::vector<doc::ContainerNode>& nodes) {
    for (const auto& n : nodes) {
        const auto& a = n.container.transformation.position.animation;
        if (a && !a->channels.empty() && a->channels[0].kind == doc::ChannelKind::Pos && !a->channels[0].keys.empty()) {
            scene_has_pos = true;
            examine(a->channels[0], "container position");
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
            ++st.scenes;
            scene_has_pos = false;
            current_scene = e.path().lexically_relative(argv[1]).string();
            walk(loaded.scene.tree.roots);
            for (const auto& c : loaded.scene.cameras)
                if (c.animation && !c.animation->channels.empty() && !c.animation->channels[0].keys.empty()) {
                    scene_has_pos = true;
                    examine(c.animation->channels[0], "camera position");
                }
            for (const auto& l : loaded.scene.lights)
                if (l.animation && !l.animation->channels.empty() && !l.animation->channels[0].keys.empty()) {
                    scene_has_pos = true;
                    examine(l.animation->channels[0], "light position");
                }
            if (scene_has_pos) ++st.scenes_with_pos;
        } catch (const std::exception&) {
        }
    }
    std::cout << "scenes " << st.scenes << ", with Pos keys " << st.scenes_with_pos << "\n"
              << "Pos channels with keys " << st.channels << " (one key " << st.channels_one_key << ", checked " << st.channels_checked << ", keys " << st.keys << ")\n"
              << "channels with unlocked interior keys " << st.channels_unlocked_interior << ", unlocked interior keys " << st.keys_unlocked_interior << ", locked keys " << st.keys_locked
              << ", speed handle keys " << st.keys_speed << "\n"
              << "equal-time key pairs " << st.equal_time_pairs << ", pairs closer than 0.01 s " << st.close_pairs << ", pairs with equal value " << st.repeated_positions << "\n"
              << "closed channels " << st.closed << " (first == last value: " << st.closed_first_last_equal << "), swing/loop channels " << st.channels_swing_loop << "\n"
              << "handles default(0.5 weights) " << st.handle_default << ", other " << st.handle_other << ", lock_mode != 0: " << st.handle_lock_nonzero << ", left weight 0.5 / 0.3 / other " << st.weights_05
              << " / " << st.weights_03 << " / " << st.weights_other << "\n"
              << "speed handles default " << st.speed_default << ", other " << st.speed_other << ", lock_mode != 0: " << st.speed_lock_nonzero << ", named keys " << st.name_nonempty << "\n";
    for (const auto& [k, v] : st.by_owner) std::cout << "owner " << k << ": " << v << " channels, mismatching " << st.mismatch_by_owner[k] << "\n";
    std::cout << "FIXED POINT: channels whose retimed times differ from the stored ones " << st.channels_mismatch << " of " << st.channels_checked << " (keys " << st.keys_mismatch << " of " << st.keys
              << ")\n";
    return 0;
}
