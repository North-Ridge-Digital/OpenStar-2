#pragma once
#include "still_picture.hpp"
#include "picture_reference.hpp"
#include <memory>

namespace videlicet::runtime {
// Ordinary primary-image part of TEXTURE. Native reference leases are separate
// from shared_ptr safety pins; secondary/video/dynamic copies
// remain separate. Hooks connect combined-image work and change observers.
class StillTexture {
public:
    StillTexture()=default;
    ~StillTexture(){picture_.reset();}
    StillTexture(const StillTexture&)=delete;
    StillTexture& operator=(const StillTexture&)=delete;
    void enable_affect_image_quality(bool enabled) {affect_=enabled;} // 6686A0: flag only.
    const std::shared_ptr<StillPicture>& image() const {return picture_.shared();}
    ObjectChange& change_state() {return change_;}
    const ObjectChange& change_state() const {return change_;}
    int quality() const {return affects()?picture_->quality():quality_;}
    int optimize() const {return affects()?picture_->requested_optimization():optimize_;}
    int color_quality() const {return affects()?picture_->color_quality():color_;}
    int compression() const {return affects()?picture_->compression():compression_;}
    void set_quality(int value) {if(affects()) picture_->set_quality(value);quality_=value;}
    void set_optimize(int value,bool capability11) {
        if(affects()) picture_->select_optimization(capability11);
        optimize_=value;
    }
    void set_color_quality(int value) {if(affects()) picture_->set_color_quality(value);color_=value;}
    void set_compression(int value) {if(affects()) picture_->set_compression(value);compression_=value;}
    // 669930 ordinary replacement. Settings are read from the OLD effective
    // owner before releasing it. Same-image assignment is a no-op.
    void set_image(std::shared_ptr<StillPicture> next,bool capability11,
        const std::function<void()>& rebuild_combined,const std::function<void()>& object_changed) {
        if(picture_.shared()==next) return;
        if(!rebuild_combined || !object_changed) throw std::invalid_argument("missing texture attachment callbacks");
        const int q=quality(),o=optimize(),c=color_quality(),saved_compression=compression();
        picture_.assign_unreferenced(std::move(next));
        rebuild_combined();
        if(picture_) {
            picture_.acquire();
            set_quality(q);set_color_quality(c);set_optimize(o,capability11);set_compression(saved_compression);
            change_.changed();
            object_changed();
            last_image_changed_=-1;
        }
    }
    int last_image_changed() const {return last_image_changed_;}
    void set_last_image_changed(int value) {last_image_changed_=value;}
    float draw_scale() const {return draw_scale_;}
    // 668B20's ordinary primary-image refresh sequence. Caller handles OCS
    // gates/target enables, reload policy, upload, matrix storage and GL bind.
    // No providers, combined images or subimage updates are dispatched here.
    template<class Define,class Matrix,class Bind>
    bool prepare_draw(std::uint32_t context,float scale,Define define,Matrix calculate,Bind bind) {
        if(!picture_) return false;
        if(picture_->closed()) throw std::logic_error("cannot draw closed pool image");
        if(picture_->target()!=0x0de1) throw std::invalid_argument("ordinary texture draw requires 2D picture target");
        if(scale>0 && draw_scale_!=scale) {
            draw_scale_=scale;
            calculate(draw_scale_,picture_->geometry());
        }
        if(picture_->texture_handles().must_redefine(context)) {
            define(*picture_.shared());
            if(picture_->force_free_pixel_data() && picture_->texture_data().has_data()) picture_->free_pixel_data();
        }
        if(std::bit_cast<std::uint32_t>(last_image_changed_)!=picture_->change_state().value()) {
            calculate(draw_scale_,picture_->geometry());
            // Read AFTER calculation, as the original does.
            last_image_changed_=std::bit_cast<std::int32_t>(picture_->change_state().value());
        }
        bind(picture_->texture_handles().get_handle(context));
        return true;
    }
private:
    bool affects() const {return picture_ && affect_;}
    PictureReference picture_;
    ObjectChange change_;
    int quality_=3,optimize_=0,color_=1,compression_=0,last_image_changed_=-1;
    bool affect_=true;
    float draw_scale_=1;
};
}
