#pragma once
#include "image_clip_selection.hpp"
#include "image_clip_blend.hpp"
namespace videlicet::runtime {class Instance;}
namespace videlicet::runtime::image_clip {
class FileList;
// 10006F50's top-level dispatch: bTimeMode (offset 0x2C, confirmed) selects
// between indexed playback (playMode 0x04, animPos 0x08, m_fAnimPos 0x0C,
// playSpeed 0x1C, all confirmed) and time-window positioning, which reuses
// the same m_fAnimPos control as a 0..100 percentage (raw value / 100;
// registered range is 0..10000) via FileList::time_at. iChangeTiming (0x38,
// confirmed: On Median/On Time) selects find()'s on_time bias in the
// non-blend time path. The time path's own blend-vs-plain-lookup gate is a
// large-offset (~3610) internal cached flag in the original, not a directly
// registered parameter; using the evaluated m_iBlendImages checkbox here is
// an inference (the cached flag is plausibly derived from it, e.g. also
// requiring a resolved blend shader) and is not yet confirmed equivalent.
// m_iBlendImagesMode feeds update_blend's smoothing pass count unchanged.
// Indexed mode 4 (Anim-Dissolve) has its own blending via
// select_indexed_frame's blend parameter, gated the same inferred way here.
// See docs/IMAGE_CLIP_PARAMETERS.md for the full recovered offset table.
struct FrameSelectionOptions {
    bool time_mode=false,on_time=false,blending=false;
    int smoothing=0; // m_iBlendImagesMode, passed through unchanged to update_blend.
    float percent=0; // m_fAnimPos itself (0..100 percent of the window; time_at divides by 100), used only when time_mode.
    IndexedSelectionOptions indexed; // Used only when !time_mode.
};
// Evaluated bTimeMode/iChangeTiming/m_iBlendImages/m_iBlendImagesMode/playMode/
// playSpeed/animPos/m_fAnimPos. Does not populate indexed.first/last/
// available_first/available_last: those are the loaded clip's own bounds
// (from the numbered-scan/candidate loader), not scene parameters, and remain
// the caller's responsibility.
FrameSelectionOptions frame_selection_options(const Instance& instance,std::size_t plugin);
// 10006F50. indexed_state is only advanced when !options.time_mode; time mode
// keeps no persistent per-field state of its own beyond the shared BlendState.
std::int32_t select_frame(const FrameSelectionOptions& options,IndexedSelectionState& indexed_state,
    const FileList& files,BlendState* blend=nullptr,BlendTarget target=BlendTarget::none,
    const BlendPublisher& publish={});
}
