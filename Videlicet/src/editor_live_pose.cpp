// A5b: see editor_live_pose.hpp
#include "editor_live_pose.hpp"

#include <algorithm>

namespace videlicet {

std::size_t write_editor_live_pose(scene_edit::SceneEditor& edit, const runtime::Instance& view) {
    const auto& containers = view.source().containers;
    const auto& pose = view.pose();
    std::vector<scene_edit::SceneEditor::LivePose> poses;
    poses.reserve(containers.size());
    const auto vec = [](const scene::Vec3& v) { return doc::Vec3{v.x, v.y, v.z}; };
    for (std::size_t i = 0; i < containers.size() && i < pose.size(); ++i) {
        if (containers[i].in_geometry) continue;  // the members of a pooled group geometry stand for the container whose geometry they are, not for a document container
        scene_edit::SceneEditor::LivePose p;
        if (pose[i].position) p.position = vec(*pose[i].position);
        if (pose[i].rotation) p.rotation = vec(*pose[i].rotation);
        if (pose[i].scaling) p.scaling = vec(*pose[i].scaling);
        p.alpha = pose[i].alpha;
        if (i < view.owners().size() && view.owners()[i]) {  // the director local time of the pose (runtime.cpp apply_director_pose)
            const std::size_t d = *view.owners()[i];
            if (d < view.directors().size()) p.time = std::max(0.0, view.playback(d).pose_time() - static_cast<double>(view.directors()[d].start));
        }
        if (const auto& mask = view.window_mask(i)) p.window_mask = std::array<float, 4>{mask->x, mask->y, mask->width, mask->height};
        poses.push_back(std::move(p));
    }
    return edit.write_live_pose(poses);
}

}  // namespace videlicet
