#pragma once
#include "object_registry.hpp"
#include "still_picture.hpp"
#include <functional>
#include <memory>
#include <string_view>
namespace videlicet::runtime {
class ImagePoolState;
// Ordinary in-memory Imagepool. Disk load/save and command transport are separate.
class ImagePool {
public:
    struct Hooks {
        std::function<void(std::string_view)> command;
        std::function<void(StillPicture&)> retire_image;
        std::function<void()> memory_update;
        // RENDER_TEXTURE::removeImageItem occurs before CPU-buffer destruction.
        std::function<void(StillPicture&)> remove_image_item;
    };
    explicit ImagePool(std::shared_ptr<ObjectRegistry> objects,Hooks hooks={});
    const std::shared_ptr<ObjectRegistry>& objects() const;
    std::int32_t system_number() const;
    std::shared_ptr<StillPicture> create(bool capability0=false);
    std::shared_ptr<StillPicture> create_api_image(unsigned width,unsigned height,unsigned format,bool capability0=false);
    std::shared_ptr<StillPicture> find(std::int32_t id) const;
    int has_location(std::string_view location) const;
    int has_location(const StillPicture* image) const;
    std::vector<std::int32_t> ids() const;
    int which_element() const;
    std::uint32_t saved_change(std::size_t index) const;
    ObjectChange& change_state();
    void set_auto_free(bool enabled);
    bool auto_free() const;
    void set_background_loading(bool active);
    bool close(std::int32_t id,bool force=false);
    // 6114E0: explicit zero-reference sweep; native Boolean argument is unused.
    bool cleanup(bool legacy_argument=false);
    struct SaveOperations {
        std::string directory;
        bool on_air=false;
        unsigned container_compression=0;
        std::function<void(std::string_view)> create_directory;
        // Host supplies recovered icon creation + icon-file save, before image save.
        std::function<void(StillPicture&,std::string_view)> save_icon;
        std::function<void(std::string_view,std::span<const std::uint8_t>)> write_image;
    };
    static std::string filename(std::string_view directory,std::string_view location);
    bool save_to_database(std::int32_t id,std::string_view location,const SaveOperations& operations);
    bool save_api_image(std::int32_t id,std::optional<std::string_view> name,const SaveOperations& operations);
    // RAII release cannot throw. Callback failures are retained for the host.
    void rethrow_pending_error();
private:
    std::shared_ptr<ImagePoolState> state_;
};
}
