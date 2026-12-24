#pragma once
namespace videlicet::runtime {
class StillPicture;
class PicturePoolMembership {
public:
    virtual ~PicturePoolMembership()=default;
    virtual void last_reference(StillPicture&) noexcept=0;
};
}
