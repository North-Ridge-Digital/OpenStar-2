#pragma once
#include "videlicet/scene.hpp"
#include <functional>

namespace videlicet::georef {
struct ImageReference {
    const scene::Georeference* georeference=nullptr;
    int width=0,height=0;
};
// The caller resolves TEXTURE.result, then image, then image2, not an inherited
// draw texture. An image may exist without a type-specific georeference.
using ImageLookup=std::function<std::optional<ImageReference>(std::size_t)>;
struct Resolved {
    const scene::Georeference* record=nullptr;
    std::size_t container=0;
    int image_width=0,image_height=0;
};
std::optional<Resolved> closest(const scene::Scene& scene,std::size_t container,
                                bool search_tree,const ImageLookup& image);
struct BaseSelection {
    std::optional<std::size_t> container;
    std::optional<Resolved> georeference;
};
// Original CGeoImage::getGeorefData. Explicit references retain their resolved
// container even when no georeference is found (BuildGeometry still uses bounds).
BaseSelection geoimage_base(const scene::Scene& scene,std::size_t container,
    std::optional<std::size_t> explicit_container,bool has_explicit_reference,
    const ImageLookup& image,const std::function<bool(std::size_t)>& uses_base);
}
