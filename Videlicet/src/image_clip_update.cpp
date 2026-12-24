#include "videlicet/image_clip_update.hpp"
#include "videlicet/still_picture.hpp"
#include <stdexcept>
namespace videlicet::runtime::image_clip {
void update_frame(StillPicture& picture,const PictureData& frame,bool standalone,
                  const FrameUpdateCallbacks& callbacks) {
    if(picture.closed())throw std::invalid_argument("imageClip update targets a closed image");
    if(!callbacks.object_changed || !callbacks.configure_texture || (!standalone && !callbacks.save_and_attach))
        throw std::invalid_argument("incomplete imageClip frame update callbacks");
    const auto width=frame.width(),height=frame.height(),format=frame.format();
    if(!width || !height || width>8192 || height>8192 ||
       (format!=0x1906 && format!=0x1907 && format!=0x1908 && format!=0x1909 && format!=0x190a))
        throw std::invalid_argument("unsupported imageClip frame extent/format");
    // Native plugin buffers are separate from the destination picture. Snapshot
    // here also makes an aliased host adapter safe before resize/reallocation.
    const auto source=frame.pixels();const std::vector<std::uint8_t> bytes(source.begin(),source.end());
    const bool size_changed=picture.original().width()!=width || picture.original().height()!=height;
    const bool format_changed=picture.original().format()!=format;
    if(size_changed)picture.set_size(width,height,callbacks.object_changed);
    if(format_changed)picture.set_format(format,callbacks.object_changed);
    picture.original().write(bytes);
    picture.rebuild_from_api(callbacks.object_changed);
    if(!standalone)callbacks.save_and_attach();
    callbacks.configure_texture();
    if(size_changed || format_changed)picture.rebuild_from_api(callbacks.object_changed);
}
}
