#pragma once
// AN_CHANNEL_POS::rebuild_frame_values 00426C10 on the document: the engine calls it after every change of a position channel (key value / lock / handle / time /
// delete / CHANGE_INTERPOLATE / CLOSE_PATH, Update_key, Move_key, Scale_key, Cleanup) and at the end of Load. The saved effect is the retiming of the interior keys
// that are neither locked nor near the ends of their movement run (the shared algorithm is src/position_rebuild.hpp).
#include "videlicet/scene_doc.hpp"

#include <vector>

namespace videlicet::scene_edit {

// Rewrites the times of the retimed keys of a Pos channel (kind Pos, keys in time order). Returns the number of keys whose stored (float) time changed.
std::size_t rebuild_pos_channel(doc::AnimChannel& channel);

}  // namespace videlicet::scene_edit
