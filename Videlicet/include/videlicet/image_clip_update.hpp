#pragma once
#include "picture_data.hpp"
#include <functional>
namespace videlicet::runtime {class StillPicture;}
namespace videlicet::runtime::image_clip {
struct FrameUpdateCallbacks {
    std::function<void()> object_changed;
    std::function<void()> save_and_attach;
    std::function<void()> configure_texture;
};
// Ordinary already-created image, non-import-mode branch of 100065E0.
// Caller has selected/processed the frame and supplies the texture configuration
// and (when non-standalone) native save/reattach operations. No playback implied.
void update_frame(StillPicture& picture,const PictureData& frame,bool standalone,
                  const FrameUpdateCallbacks& callbacks);
}
