#pragma once
#include "videlicet/runtime.hpp"
#include "videlicet/scene.hpp"
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace videlicet::runtime {

// Pooled Peak_Geom group geometries, loaded once per location (Geompool).
class GeometryPool {
public:
    explicit GeometryPool(std::filesystem::path pool):pool_(std::move(pool)) {}
    // "GEOM*a/b" -> <pool>\GEOM\a\b.peak. Null when no such pool file exists
    // (the engine's "GEOMETRY location invalid"); malformed files throw.
    std::shared_ptr<const scene::Scene> load(const std::string& location);
private:
    std::filesystem::path pool_;
    std::map<std::string,std::shared_ptr<const scene::Scene>> cache_;
};

// CONTAINER::command 57B9D0 "GEOM SET <location>" on a live container.
// Returns the engine's error text, or an empty string on success.
std::string set_container_geometry(Instance& instance,GeometryPool& pool,std::size_t container,const std::string& location);

// CONTAINER::Load 578FF0 case 0x309 for every container of a freshly loaded
// scene: the pooled geometry is attached as the container's geometry; a
// location the pool cannot create clears geometry_active (LABEL_28). The
// saved 0306 state is otherwise kept. Returns one diagnostic per reference
// that could not be attached (missing pool file, or a pooled geometry this
// reconstruction rejects).
std::vector<std::string> apply_pool_geometry_references(Instance& instance,GeometryPool& pool);

}  // namespace videlicet::runtime
