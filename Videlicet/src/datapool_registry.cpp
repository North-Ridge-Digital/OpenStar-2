#include "videlicet/datapool_registry.hpp"
#include "videlicet/data_time.hpp"

namespace videlicet::datapool {
std::shared_ptr<DataTimeContext> PoolRegistry::time_context() {
    if(!time_context_) time_context_=std::make_shared<DataTimeContext>();
    return time_context_;
}
Structure* PoolRegistry::get(int scene_id,bool remember_scene) {
    Structure* pool=nullptr;
    if(multi_) {
        if(scene_id==-1) {
            scene_id=last_scene_;
            if(scene_id==-1) return nullptr;
        }
        auto& entry=scenes_[scene_id];
        if(!entry) {
            entry=std::make_unique<Structure>("Scene-#"+std::to_string(scene_id));
            schemas_.bind(*entry);
        }
        pool=entry.get();
    } else {
        if(!global_) {
            global_=std::make_unique<Structure>("DataPool");
            schemas_.bind(*global_);
        }
        pool=global_.get();
    }
    if(remember_scene) last_scene_=scene_id;
    return pool;
}
}
