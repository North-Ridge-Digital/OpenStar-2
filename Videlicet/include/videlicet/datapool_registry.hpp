#pragma once
#include "videlicet/datapool_schema.hpp"

namespace videlicet::datapool {
struct DataTimeContext;
// IDataHandlerImpl::getDataPool 10014200. One registry belongs to the engine,
// not to an individual scene. Pools live until the registry is destroyed.
class PoolRegistry {
public:
    explicit PoolRegistry(bool multi=false,Schemas schemas={})
        :multi_(multi),schemas_(std::move(schemas)) {}
    Structure* get(int scene_id=-1,bool remember_scene=false);
    void set_last_scene(int scene_id) {last_scene_=scene_id;}
    int last_scene() const {return last_scene_;}
    bool multi() const {return multi_;}
    const Schemas& schemas() const {return schemas_;}
    std::shared_ptr<DataTimeContext> time_context();
    unsigned allocate_control_id() {
        const auto id=control_counter_;
        if(++control_counter_>999998) control_counter_=0;
        return id;
    }
private:
    bool multi_;
    int last_scene_=-1;
    unsigned control_counter_=0;
    std::shared_ptr<DataTimeContext> time_context_;
    Schemas schemas_;
    std::unique_ptr<Structure> global_;
    std::map<int,std::unique_ptr<Structure>> scenes_;
};
// Explicit engine pool selection. A missing registry selects the existing
// isolated diagnostic session, not an implicit process-global singleton.
struct PoolSelection {
    std::shared_ptr<PoolRegistry> registry;
    int scene_id=-1;
};
}
