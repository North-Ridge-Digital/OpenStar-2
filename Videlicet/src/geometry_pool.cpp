#include "videlicet/geometry_pool.hpp"
#include "videlicet/peak.hpp"
#include <stdexcept>

namespace videlicet::runtime {

std::shared_ptr<const scene::Scene> GeometryPool::load(const std::string& location) {
    if(const auto found=cache_.find(location);found!=cache_.end()) return found->second;
    // 57B9D0 strips the 4-character "GEOM" prefix and its separator.
    if(location.size()<=5 || !location.starts_with("GEOM*")) return nullptr;
    const std::filesystem::path relative=location.substr(5);
    if(relative.is_absolute() || relative.has_root_name()) return nullptr;
    for(const auto& part:relative) if(part=="..") return nullptr;
    auto path=pool_/"GEOM"/relative;path+=".peak";
    std::error_code error;
    if(!std::filesystem::is_regular_file(path,error)) return nullptr;
    const auto file=peak::load(path);
    auto geometry=std::make_shared<const scene::Scene>(scene::read_group_geometry(file,peak::parse_tags(file.payload)));
    cache_.emplace(location,geometry);
    return geometry;
}

std::string set_container_geometry(Instance& instance,GeometryPool& pool,std::size_t container,const std::string& location) {
    const auto geometry=pool.load(location);
    if(!geometry) return "GEOMETRY location invalid";
    instance.set_group_geometry(container,*geometry,location);
    return {};
}

std::vector<std::string> apply_pool_geometry_references(Instance& instance,GeometryPool& pool) {
    std::vector<std::string> diagnostics;
    const auto count=instance.source().containers.size();  // attached trees append containers; they hold no 0309 of their own
    for(std::size_t i=0;i<count;++i) {
        const auto& node=instance.source().containers[i];
        if(!node.pool_geometry_reference || node.geometry_kind) continue;
        const auto location=*node.pool_geometry_reference;
        const bool active=node.geometry_active;
        try {
            const auto geometry=pool.load(location);
            if(!geometry) {
                instance.set_geometry_active(i,false);
                diagnostics.push_back(location+": not in the geometry pool");
                continue;
            }
            instance.set_group_geometry(i,*geometry,location);
            instance.set_geometry_active(i,active);
        } catch(const std::exception& e) {
            diagnostics.push_back(location+": "+e.what());
        }
    }
    return diagnostics;
}

}  // namespace videlicet::runtime
