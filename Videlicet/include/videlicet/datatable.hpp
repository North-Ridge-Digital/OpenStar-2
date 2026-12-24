#pragma once
#include "videlicet/datapool_schema.hpp"
#include "videlicet/scene.hpp"
#include <stdexcept>

namespace videlicet::datapool {
// DataTable.evp INIT_FUNCTION/registerHashTable fresh-table lane.
// The caller supplies its scene pool and invokes this during plugin init;
// this is not a substitute for the engine-wide plugin lifecycle.
inline PluginHashTable& initialize_data_table(Structure& pool,const Schemas& schemas,
                                             const scene::FunctionPlugin& plugin) {
    if(plugin.name!="DataTable") throw std::invalid_argument("expected DataTable plugin");
    const auto parameter=[&](std::string_view name)->std::string {
        for(const auto& parameter:plugin.parameters) {
            if(parameter.name!=name) continue;
            if(auto value=std::get_if<std::string>(&parameter.value)) return *value;
            throw std::invalid_argument("DataTable parameter is not a string");
        }
        throw std::invalid_argument("missing DataTable parameter: "+std::string(name));
    };
    auto name=parameter("TableName"),type=parameter("TypeStr");
    // GUI Type is an index into the original type registry, not a portable ID.
    // Empty/unknown TypeStr fallback and table replacement need separate RE.
    if(type.empty() || !schemas.types().contains(type))
        throw std::invalid_argument("DataTable type fallback not implemented: "+type);
    if(name.empty() || name.find_first_of("/:[]")!=name.npos || name.find('\0')!=name.npos)
        throw std::invalid_argument("unsupported DataTable name");
    if(pool.get_field(name)) throw std::invalid_argument("DataTable collision/reinitialization not implemented");
    auto snapshot=std::make_shared<Schemas>(schemas);
    auto table=std::make_unique<PluginHashTable>(name,type,
        [snapshot,type](std::string item){return snapshot->create(type,std::move(item));});
    return static_cast<PluginHashTable&>(pool.add(std::move(table)));
}
}
