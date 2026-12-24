#include "videlicet/georeference.hpp"
#include <stdexcept>

namespace videlicet::georef {
std::optional<Resolved> closest(const scene::Scene& scene,std::size_t container,
                                bool search_tree,const ImageLookup& image) {
    std::optional<std::size_t> index=container;
    std::size_t visits=0;
    while(index) {
        if(++visits>scene.containers.size()) throw std::invalid_argument("cyclic georeference ancestry");
        const auto& node=scene.containers.at(*index);
        const auto picture=image(*index);
        const auto* reference=node.georeference?&*node.georeference:nullptr;
        // CONTAINER ctor 57A8B0 initializes georef_active to false. Native keeps
        // an inactive container reference if no eligible image replaces it.
        if((!reference || !node.georeference_active.value_or(false)) && picture &&
           picture->georeference && picture->georeference->type!=0)
            reference=picture->georeference;
        if(reference) return Resolved{reference,*index,picture?picture->width:0,picture?picture->height:0};
        if(!search_tree) return std::nullopt;
        index=node.parent;
    }
    return std::nullopt;
}
BaseSelection geoimage_base(const scene::Scene& scene,std::size_t container,
    std::optional<std::size_t> explicit_container,bool has_explicit_reference,
    const ImageLookup& image,const std::function<bool(std::size_t)>& uses_base) {
    if(has_explicit_reference)
        return {explicit_container,explicit_container?closest(scene,*explicit_container,false,image):std::nullopt};
    auto index=scene.containers.at(container).parent;
    std::size_t visits=0;
    while(index) {
        if(++visits>scene.containers.size()) throw std::invalid_argument("cyclic GeoImage base ancestry");
        const auto& node=scene.containers.at(*index);
        const auto reference=closest(scene,*index,false,image);
        if(reference && !(node.geometry_kind==4 && node.plugin_names==std::vector<std::string>{"GeoImage"} && uses_base(*index)))
            return {index,reference};
        index=node.parent;
    }
    return {};
}
}
