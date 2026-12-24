#pragma once
#include <cstdint>
#include "image_clip_blend.hpp"
namespace videlicet::runtime::image_clip {
struct IndexedSelectionOptions {
    std::int32_t mode=0; // 0 once, 1 loop, 2 swing, 3 image, 4 animation.
    std::int32_t first=0,last=0,available_first=0,available_last=0;
    float speed=100,animation=0;
    std::int32_t image=0;
};
// Explicit caller-owned state: load/action initialization is not inferred.
struct IndexedSelectionState {
    float fraction=0,displayed_position=0;
    std::int32_t current=-1,effective_last=0;
    bool backwards=false,running=false;
};
// 10006F50 indexed branch. The per-field caller commits the
// returned index to current; this helper intentionally does not do so.
// Optional blending applies to animation mode; time-mode has a separate helper.
std::int32_t select_indexed_frame(const IndexedSelectionOptions& options,IndexedSelectionState& state,
    BlendState* blend=nullptr,int smoothing=0,BlendTarget target=BlendTarget::none,const BlendPublisher& publish={});
}
