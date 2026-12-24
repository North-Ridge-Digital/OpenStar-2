#pragma once
#include <memory>
namespace videlicet::runtime {
class StillPicture;
// One native ordinary-image reference, separate from shared_ptr safety pins.
class PictureReference {
public:
    PictureReference()=default;
    explicit PictureReference(std::shared_ptr<StillPicture> picture);
    PictureReference(const PictureReference& other);
    PictureReference(PictureReference&& other) noexcept;
    PictureReference& operator=(const PictureReference& other);
    PictureReference& operator=(PictureReference&& other) noexcept;
    PictureReference& operator=(std::shared_ptr<StillPicture> picture);
    ~PictureReference();
    explicit operator bool() const {return bool(picture_);}
    StillPicture* operator->() const {return picture_.get();}
    const std::shared_ptr<StillPicture>& shared() const {return picture_;}
    void reset() noexcept;
    // TEXTURE::set_image installs before rebuild_combined_image, then acquires.
    void assign_unreferenced(std::shared_ptr<StillPicture> picture);
    void acquire();
private:
    std::shared_ptr<StillPicture> picture_;
    bool acquired_=false;
};
}
