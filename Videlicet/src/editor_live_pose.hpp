#pragma once
// A5b: the editors' stage playback (Engine::Impl::editor_playback, the per field tick of a running view) writes the view's pose into the edited document, as the engine's
// AN_*::Animate writes the live objects a SHOW / director playback animates (docs/ARTIST_ANIMATION.md "KEY UPDATE follows the engine").
#include "videlicet/runtime.hpp"
#include "videlicet/scene_edit.hpp"

namespace videlicet {

// The containers of the render model that are the document's (not the members of group geometries, which the model appends after them) in index order: one LivePose each
// from the instance's pose (position, rotation, scaling, alpha) and window masks. Returns the number of document members written.
std::size_t write_editor_live_pose(scene_edit::SceneEditor& edit, const runtime::Instance& view);

}  // namespace videlicet
