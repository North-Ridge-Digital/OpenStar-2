// AN_CHANNEL_POS::rebuild_frame_values 00426C10, document side (see pos_rebuild.hpp).
#include "pos_rebuild.hpp"

#include "../position_rebuild.hpp"

namespace videlicet::scene_edit {

std::size_t rebuild_pos_channel(doc::AnimChannel& channel) {
    if (channel.kind != doc::ChannelKind::Pos || channel.keys.size() < 2) return 0;
    using namespace videlicet::runtime::detail;
    const auto handle = [](const doc::BezierHandle& h) { return HandleIn{h.left_angle, h.left_weight, h.left_mode, h.right_angle, h.right_weight, h.right_mode}; };
    std::vector<PosKeyIn> keys;
    keys.reserve(channel.keys.size());
    for (const auto& k : channel.keys)
        keys.push_back({static_cast<double>(k.time), {k.value[0], k.value[1], k.value[2]}, static_cast<bool>(k.locked), static_cast<bool>(k.use_speed_handle), handle(k.handle), handle(k.speed_handle)});
    const PosRebuild result = rebuild_position_channel(keys);
    std::size_t changed = 0;
    for (std::size_t i = 0; i < channel.keys.size(); ++i) {
        const float t = static_cast<float>(result.times[i]);
        if (t != channel.keys[i].time) {
            channel.keys[i].time = t;
            ++changed;
        }
    }
    return changed;
}

}  // namespace videlicet::scene_edit
