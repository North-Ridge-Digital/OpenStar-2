// A5b: SceneEditor::write_live_pose: the editors' playback writes the animated pose into the document's objects as AN_*::Animate writes the engine's live objects
// (AN_POSITION::Animate 004563B0, AN_ROTATION 00457000, AN_SCALING 00457720, AN_ALPHA 004100F0, AN_WindowMask 00467020: each after its channel's DoAnimateCalculation
// returned 1, which needs two or more keys). The channel keeps the evaluated value in its `current_value` member (what the next `ADD` takes: AN_CHANNEL_*::command ADD).
// No command, no undo step: in the engine a SHOW is not an edit either, and the undo ring snapshots the objects as they are.
#include "anim_update.hpp"
#include "model.hpp"

namespace videlicet::scene_edit {

namespace {

bool animated(const std::optional<doc::AnimGroup>& group, std::size_t slot) {
    return group && slot < group->channels.size() && group->channels[slot].keys.size() >= 2;
}
bool animated(const doc::AnimChannel& channel) { return channel.keys.size() >= 2; }

using Four = std::array<float, 4>;
bool same(const doc::Vec3& a, const doc::Vec3& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
bool current_differs(const doc::AnimChannel& ch, const Four& v) { return !ch.runtime.current_value || *ch.runtime.current_value != v; }
Four four(const doc::Vec3& v) { return {v.x, v.y, v.z, 0.0f}; }

std::size_t apply(EditNode& node, const SceneEditor::LivePose& pose) {
    const doc::ContainerDoc& c = view(node);
    // what has to change, decided on the shared (const) container first: a member that already holds the pose is left alone, so that the container is not copied and the undo
    // snapshots keep sharing it
    // The render model (runtime.cpp) evaluates the channels as the engine does: AN_CONTAINER::Animate 004322E0 at `time - offset`, a rotation as three scalar splines
    // (AN_CHANNEL_ROTATE 4296C0), so its pose is the pose of AN_*::Animate. (Until the A5b follow-up the document evaluated those cases itself.)
    const doc::AnimChannel* pos_ch = pose.position && animated(c.transformation.position.animation, 0) ? &c.transformation.position.animation->channels[0] : nullptr;
    const std::optional<doc::Vec3> position_pose = pose.position;
    const doc::AnimChannel* rot_ch = pose.rotation && animated(c.transformation.rotation.animation, 0) ? &c.transformation.rotation.animation->channels[0] : nullptr;
    const std::optional<doc::Vec3> rotation_pose = pose.rotation;
    const doc::AnimChannel* scl_ch = pose.scaling && animated(c.transformation.scaling.animation, 0) ? &c.transformation.scaling.animation->channels[0] : nullptr;
    const std::optional<doc::Vec3> scaling_pose = pose.scaling;
    const doc::AnimChannel* alp_ch = pose.alpha && c.alpha && animated(c.alpha->object.animation, 0) ? &c.alpha->object.animation->channels[0] : nullptr;
    const std::optional<float> alpha_pose = pose.alpha;
    const std::optional<std::array<float, 4>> mask_pose = pose.window_mask;
    const bool position = pos_ch && position_pose && (!same(*position_pose, c.transformation.position.pos) || current_differs(*pos_ch, four(*position_pose)));
    const bool rotation = rot_ch && rotation_pose && (!same(*rotation_pose, c.transformation.rotation.rot) || current_differs(*rot_ch, four(*rotation_pose)));
    const bool scaling = scl_ch && scaling_pose && (!same(*scaling_pose, c.transformation.scaling.scale) || current_differs(*scl_ch, four(*scaling_pose)));
    // AN_ALPHA::Animate: the member is the channel value / 100 limited to 0..1; the channel keeps the percent
    const Four alpha_cv = alpha_pose ? Four{static_cast<float>(static_cast<double>(*alpha_pose) * 100.0), 0, 0, 0} : Four{};
    const bool alpha = alp_ch && alpha_pose && (*alpha_pose != c.alpha->object.alpha || current_differs(*alp_ch, alpha_cv));
    std::array<bool, 4> mask{};
    bool any_mask = false;
    if (mask_pose && c.window_mask) {
        const auto& w = c.window_mask->object;
        const float current[4] = {w.x, w.y, w.width, w.height};
        for (std::size_t i = 0; i < 4; ++i) {
            mask[i] = animated(w.animation, i) && ((*mask_pose)[i] != current[i] || current_differs(w.animation->channels[i], Four{(*mask_pose)[i], 0, 0, 0}));
            any_mask = any_mask || mask[i];
        }
    }
    if (!position && !rotation && !scaling && !alpha && !any_mask) return 0;
    doc::ContainerDoc& e = edit(node);  // copy on write: the undo snapshots keep their own copies
    std::size_t written = 0;
    if (position) {
        e.transformation.position.pos = *position_pose;
        e.transformation.position.animation->channels[0].runtime.current_value = four(*position_pose);
        ++written;
    }
    if (rotation) {
        e.transformation.rotation.rot = *rotation_pose;
        e.transformation.rotation.animation->channels[0].runtime.current_value = four(*rotation_pose);
        ++written;
    }
    if (scaling) {  // AN_SCALING::Animate writes x y z and the locking of the evaluated value; the locking of the live pose is not part of the view's pose
        e.transformation.scaling.scale = *scaling_pose;
        e.transformation.scaling.animation->channels[0].runtime.current_value = four(*scaling_pose);
        ++written;
    }
    if (alpha) {
        e.alpha->object.alpha = *alpha_pose;
        e.alpha->object.animation->channels[0].runtime.current_value = alpha_cv;
        ++written;
    }
    if (any_mask) {
        auto& w = e.window_mask->object;
        float* fields[4] = {&w.x, &w.y, &w.width, &w.height};
        for (std::size_t i = 0; i < 4; ++i)
            if (mask[i]) {
                *fields[i] = (*mask_pose)[i];
                w.animation->channels[i].runtime.current_value = Four{(*mask_pose)[i], 0, 0, 0};
                ++written;
            }
    }
    return written;
}

void walk(std::vector<EditNode>& nodes, const std::vector<SceneEditor::LivePose>& poses, std::size_t& index, std::size_t& written) {
    for (auto& node : nodes) {
        if (index >= poses.size()) return;
        written += apply(node, poses[index++]);
        walk(node.children, poses, index, written);
    }
}

}  // namespace

std::size_t SceneEditor::write_live_pose(const std::vector<LivePose>& poses) {
    std::size_t index = 0, written = 0;
    walk(impl_->state.roots, poses, index, written);
    return written;
}

}  // namespace videlicet::scene_edit
