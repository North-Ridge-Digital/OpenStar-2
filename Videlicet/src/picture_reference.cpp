#include "videlicet/picture_reference.hpp"
#include "videlicet/still_picture.hpp"
#include <utility>
namespace videlicet::runtime {
PictureReference::PictureReference(std::shared_ptr<StillPicture> picture):picture_(std::move(picture)) {acquire();}
PictureReference::PictureReference(const PictureReference& other):picture_(other.picture_) {if(other.acquired_)acquire();}
PictureReference::PictureReference(PictureReference&& other) noexcept:picture_(std::move(other.picture_)),acquired_(std::exchange(other.acquired_,false)) {}
PictureReference& PictureReference::operator=(const PictureReference& other) {
    if(this!=&other && (picture_!=other.picture_ || acquired_!=other.acquired_)) *this=PictureReference(other);
    return *this;
}
PictureReference& PictureReference::operator=(PictureReference&& other) noexcept {
    if(this!=&other){reset();picture_=std::move(other.picture_);acquired_=std::exchange(other.acquired_,false);}return *this;
}
PictureReference& PictureReference::operator=(std::shared_ptr<StillPicture> picture) {
    if(picture_!=picture)assign_unreferenced(std::move(picture));
    acquire();return *this;
}
PictureReference::~PictureReference(){reset();}
void PictureReference::reset() noexcept {
    if(acquired_ && picture_)picture_->release_reference();
    acquired_=false;picture_.reset();
}
void PictureReference::assign_unreferenced(std::shared_ptr<StillPicture> picture) {
    if(picture && picture->closed())throw std::logic_error("cannot attach closed pool image");
    reset();picture_=std::move(picture);
}
void PictureReference::acquire() {if(picture_ && !acquired_){picture_->create_reference();acquired_=true;}}
}
