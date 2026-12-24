#include "videlicet/image_clip_frame_selection.hpp"
#include "videlicet/image_clip.hpp"
#include "videlicet/runtime.hpp"
#include <stdexcept>
namespace videlicet::runtime::image_clip {
FrameSelectionOptions frame_selection_options(const Instance& instance,std::size_t plugin) {
    if(instance.source().function_plugins.at(plugin).name!="imageClip")
        throw std::invalid_argument("imageClip frame selection requires imageClip");
    FrameSelectionOptions result;
    result.time_mode=instance.function_bool(plugin,"bTimeMode").value_or(false);
    result.on_time=instance.function_integer(plugin,"iChangeTiming").value_or(0)==1;
    result.blending=instance.function_bool(plugin,"m_iBlendImages").value_or(false);
    result.smoothing=instance.function_integer(plugin,"m_iBlendImagesMode").value_or(0);
    const auto position=instance.function_float(plugin,"m_fAnimPos").value_or(0);
    result.percent=position; // 10005520: (end - start) * m_fAnimPos / 100, the division happens in time_at
    result.indexed.mode=instance.function_integer(plugin,"playMode").value_or(0);
    result.indexed.speed=instance.function_float(plugin,"playSpeed").value_or(100);
    result.indexed.image=instance.function_integer(plugin,"animPos").value_or(0);
    result.indexed.animation=position;
    return result;
}
std::int32_t select_frame(const FrameSelectionOptions& options,IndexedSelectionState& indexed_state,
    const FileList& files,BlendState* blend,BlendTarget target,const BlendPublisher& publish) {
    if(options.time_mode)
        return select_time_frame(files,options.percent,options.on_time,
            options.blending?blend:nullptr,options.smoothing,target,publish);
    return select_indexed_frame(options.indexed,indexed_state,options.blending?blend:nullptr,options.smoothing,target,publish);
}
}
