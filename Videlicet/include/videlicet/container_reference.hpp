#pragma once
#include "videlicet/scene.hpp"
#include <string_view>
#include <stdexcept>

namespace videlicet::scene {
// SCENETREE::search_for_container_level 65B290; same-tree T0 form 65B7B0.
// An absent ordinal is an unresolved reference; unsupported grammars are not.
inline std::optional<std::size_t> numeric_container_reference(const Scene& source,std::string_view path) {
    if(path.starts_with("T0/")) path.remove_prefix(3);
    while(path.starts_with('/')) path.remove_prefix(1);
    while(path.ends_with('/')) path.remove_suffix(1);
    const auto* siblings=&source.roots;
    std::optional<std::size_t> target;
    while(!path.empty()) {
        const auto end=path.find('/');const auto part=path.substr(0,end);
        std::size_t ordinal=0;
        for(char ch:part) {
            if(ch<'0'||ch>'9') throw std::runtime_error("container reference syntax not reconstructed");
            if(ordinal>source.containers.size()) return std::nullopt;
            ordinal=ordinal*10+std::size_t(ch-'0');
        }
        if(!ordinal || ordinal>siblings->size()) return std::nullopt;
        target=(*siblings)[ordinal-1];siblings=&source.containers[*target].children;
        if(end==std::string_view::npos) break;
        path.remove_prefix(end+1);
    }
    return target;
}
}
