#pragma once
#include "videlicet/geometry.hpp"
#include "videlicet/geoimage.hpp"
#include "videlicet/rfx_smoke.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <vector>
#include <string>

namespace videlicet::render::detail {
// Cross-frame memo of pure, deterministic derivations whose inputs are fully
// captured by their key. Performance only: a hit returns exactly what a
// recomputation would produce. Bounded so animated inputs cannot grow it.
struct DerivedCache {
    // Object-space bounds per primitive: {min x,y,z, max x,y,z}.
    using PrimitiveBoxes=std::vector<std::array<float,6>>;
    static PrimitiveBoxes primitive_boxes(const geometry::PolygonMesh& mesh) {
        PrimitiveBoxes boxes;boxes.reserve(mesh.primitives.size());
        for(const auto& primitive:mesh.primitives) {
            std::array<float,6> box{1e30f,1e30f,1e30f,-1e30f,-1e30f,-1e30f};
            for(const auto& v:primitive.vertices) for(int k=0;k<3;++k) {box[k]=std::min(box[k],v[k]);box[k+3]=std::max(box[k+3],v[k]);}
            boxes.push_back(box);
        }
        return boxes;
    }
    struct SharedMesh {
        std::shared_ptr<const geometry::PolygonMesh> mesh;std::array<float,3> low{},high{};
        std::shared_ptr<const PrimitiveBoxes> boxes;
    };
    std::map<std::string,SharedMesh> map_overlays;
    struct GeoImageCached {
        geometry::GeoImageMesh info;
        std::shared_ptr<const geometry::PolygonMesh> mesh;
    };
    // Projected map meshes depend only on the authored parameters, image
    // dimensions, georeference records and base geometry bounds.
    std::map<std::string,GeoImageCached> geoimages;
    // Managerless 3DBorder Dummy_Cache_Folder -> {scanned, .shp files found}.
    std::map<std::string,std::pair<bool,std::vector<std::filesystem::path>>> shape_folders;
    // RFxSmoke joint simulation after `fields` live steps (preroll included),
    // valid while every emitter input in `key` is bit-identical. A later time
    // continues from here; an earlier time or any input change replays.
    struct RfxHistory {
        std::string key;
        std::int64_t fields=-1;
        runtime::rfx_smoke::RandomState random=1;
        std::map<std::size_t,std::pair<runtime::rfx_smoke::EmitterState,std::string>> emitters;
    };
    std::map<std::uintptr_t,RfxHistory> rfx; // keyed by Instance address
    template<class Map> static void bound(Map& map,std::size_t limit=256) {if(map.size()>=limit) map.clear();}
};
}
