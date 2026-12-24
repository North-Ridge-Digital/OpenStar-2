#pragma once
#include "videlicet/scene.hpp"
#include "videlicet/picture_data.hpp"
#include <span>

namespace videlicet::runtime {
// Resource-local scheduling state. Scene counters are supplied by the renderer;
// this does not invent scene change tracking or allocate a graphics texture.
class DynamicImageResource {
public:
    DynamicImageResource(std::size_t owner,scene::DynamicImage picture,scene::SubsceneImage viewer)
        : owner_(owner),picture_(picture),viewer_(viewer) {
        original_image_.set_no_image_data(picture.type==2 && viewer.update_mode!=4);
        original_image_.set_format(picture.format);
    }
    // Fresh loaded PICTURE ownership, not SDK set_dynamic/mode transitions.
    // Dimension setup is deferred until the video configuration is available.
    void prepare_original_image(unsigned width,unsigned height);
    const PictureData& original_image() const {return original_image_;}
    void write_original_pixels(std::span<const std::uint8_t> pixels) {original_image_.write(pixels);}
    void free_pixel_data(); // 6686B0 policy, dynamic original storage only.
    std::size_t owner() const {return owner_;}
    const scene::DynamicImage& picture() const {return picture_;}
    const scene::SubsceneImage& viewer() const {return viewer_;}
    bool visible() const {return visible_;}
    bool needs_render() const {return need_render_;}
    bool marked_for_clear() const {return mark_for_clear_;}
    void set_mark_for_clear(bool value) {mark_for_clear_=value;} // 469310, +1 only.
    std::int32_t last_scene_change() const {return last_scene_change_;}
    std::int32_t last_update() const {return last_update_;}
    void set_visible(bool value) {visible_=value;}
    void set_need_render(bool value);
    // 661790 resource-local side effects. Unlike set_need_render(true), this
    // preserves raw visibility and last_update. Original also advances the
    // process System redraw counter by 2; that dispatcher is still pending.
    void force_redraw_dynamic();
    // Resource-local valid RENDER dispatch (663040): invalidates last scene
    // change even when its mode gate rejects; accepts COMMAND/GRAB.
    // True tells the dispatcher to advance its System redraw counter; the
    // process-wide dispatcher/counter is not implemented by this object.
    bool command_render();
    // 63BAF0 gate followed by 63CA60's scene-presence/change-counter checks.
    // A consumed request stays consumed even if no scene is available.
    bool begin_update(std::optional<std::int32_t> scene_change);
private:
    std::size_t owner_;
    scene::DynamicImage picture_;
    scene::SubsceneImage viewer_;
    PictureData original_image_;
    bool original_size_initialized_=false;
    bool visible_=true,need_render_=false,mark_for_clear_=false;
    std::int32_t last_scene_change_=-1,last_update_=0;
};

// Ordered type-2 registration view. The caller retains resources and supplies
// the original registration order; no scene-counter or visibility inference.
class DynamicImageScheduler {
public:
    // 63BE90/63BF10 reset the cursor even on duplicate add / absent removal.
    void registration_changed() {next_=0;}
    // 63CA60's pre-context AUTO request selection. Selects at most one image;
    // it does not itself consume requests or decide whether a scene can draw.
    std::optional<std::size_t> request_next_auto(std::span<DynamicImageResource> images);
    // 63B950, called after the successful-context redraw traversal, including
    // passes with no actual refresh. Later projection re-establishes visibility.
    void reset_visibility(std::span<DynamicImageResource> images) const;
private:
    std::size_t next_=0;
};
}
