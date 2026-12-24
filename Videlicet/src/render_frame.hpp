#pragma once
#include "videlicet/render.hpp"

namespace videlicet::render::detail {
struct Context;
// Draw into the caller's newly initialized, current context. This does not
// promise arbitrary cross-frame GL state reuse or persistent texture ownership.
Result frame_in_context(const runtime::Instance& instance,const std::filesystem::path& pool,
                        Context& context,double output_aspect,const FrameSelection& selection,
                        const FrameResources& resources);
}
