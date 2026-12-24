#pragma once

#include "videlicet/runtime.hpp"
#include <memory>
#include <string>
#include <string_view>

namespace videlicet {

// Local diagnostic transport. This is not the Viz command wire protocol.
class Session {
public:
    explicit Session(std::shared_ptr<runtime::ObjectRegistry> objects={},std::shared_ptr<runtime::ImagePool> image_pool={});
    const std::shared_ptr<runtime::ObjectRegistry>& objects() const {return objects_;}
    const std::shared_ptr<runtime::ImagePool>& images() const {return image_pool_;}
    void replace(scene::Scene scene);
    std::string execute(std::string_view line);
private:
    std::shared_ptr<runtime::ObjectRegistry> objects_;
    std::shared_ptr<runtime::ImagePool> image_pool_;
    std::unique_ptr<runtime::Instance> instance_;
};

} // namespace videlicet
