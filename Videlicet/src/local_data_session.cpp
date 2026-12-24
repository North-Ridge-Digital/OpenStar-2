#include "videlicet/local_data_session.hpp"
#include "videlicet/control_dp_object.hpp"
#include "videlicet/datapool_data.hpp"
#include <algorithm>
#include <stdexcept>
#include <cstdio>
#include <cstdlib>

namespace videlicet::datapool {
namespace {
using Removers=std::map<std::size_t,std::function<void()>>;
using Watcher=std::function<void(std::size_t)>;
// A vector-held binding created for plugin i is the one element past the size seen before creation.
template<class V> Watcher watch_vector(Removers& removers,V& vec) {
    const auto before=vec.size();
    return [&removers,&vec,before](std::size_t plugin) {
        if(vec.size()<=before) return;
        auto* raw=vec[before].get();
        removers[plugin]=[&vec,raw] {
            vec.erase(std::remove_if(vec.begin(),vec.end(),[&](const auto& item) {return item.get()==raw;}),vec.end());
        };
    };
}
template<class M> Watcher watch_map(Removers& removers,M& map) {
    return [&removers,&map](std::size_t plugin) {
        if(map.contains(plugin)) removers[plugin]=[&map,plugin] {map.erase(plugin);};
    };
}
Structure& select_pool(const std::shared_ptr<PoolRegistry>& registry,int scene_id,Structure* isolated) {
    if(!registry) return *isolated;
    auto* pool=registry->get(scene_id,false);
    if(!pool) throw std::invalid_argument("data session requires a resolved engine pool");
    return *pool;
}
std::string parameter(const scene::FunctionPlugin& plugin,std::string_view name) {
    for(const auto& p:plugin.parameters) if(p.name==name) {
        if(auto v=std::get_if<std::string>(&p.value)) return *v;
        throw std::invalid_argument("invalid DataObject string parameter");
    }
    throw std::invalid_argument("missing DataObject parameter: "+std::string(name));
}
void local_options(const scene::FunctionPlugin& plugin) {
    for(const auto& p:plugin.parameters) if(p.name=="IsRemote" || p.name=="IsOther") {
        // Both key plugins use getCurrentContainer for the animation target;
        // getParentHandler resolves DATA from the requesting plugin separately.
        if((plugin.name=="DataKeyTime" || plugin.name=="DataKeyFrame" || plugin.name=="DataKeyFrame2") && p.name=="IsOther") continue;
        const auto enabled=std::get_if<bool>(&p.value);
        if(!enabled || *enabled) throw std::invalid_argument("non-local data scope not implemented");
    }
}
}
LocalDataSession::LocalDataSession(runtime::Instance& instance,Schemas schemas,std::optional<double> refresh_period,bool diagnostic_partial,runtime::DirectorTriggerDispatch dispatch,std::shared_ptr<runtime::ConvertCaseContext> case_context,PoolSelection pools)
    :instance_(instance),schemas_(pools.registry?pools.registry->schemas():std::move(schemas)),registry_(std::move(pools.registry)),
     isolated_pool_(registry_?nullptr:std::make_unique<Structure>("scene")),
     pool_(select_pool(registry_,pools.scene_id,isolated_pool_.get())),
     time_context_(registry_?registry_->time_context():std::make_shared<DataTimeContext>()),
     refresh_period_(refresh_period),diagnostic_partial_(diagnostic_partial),director_dispatch_(std::move(dispatch)),case_context_(std::move(case_context)) {
    if(isolated_pool_) schemas_.bind(pool_); // A registry owns its schema factory.
    static int scene_serials=0;
    scene_serial_=++scene_serials;
    const auto& source=instance.source();
    for(std::size_t i=0;i<source.function_plugins.size();++i) {
        const auto& p=source.function_plugins[i];
        if(p.name=="DataObject" || p.name=="DataArray" || p.name=="DataStructure") {
            if(!p.container || *p.container>=source.containers.size())
                throw std::invalid_argument("data scope requires a valid container");
            if(!owners_.emplace(*p.container,i).second)
                throw std::invalid_argument("multiple data scopes on one container not implemented");
        }
        if(p.name=="DataTable") initialize_data_table(pool_,schemas_,p);
        else if(p.name=="DataPool") {} // run at after-load below
        else if(p.name=="DataMaterialTable") {
            try {initialize_material_table(instance,i,pool_,scene_serial_);}
            catch(const std::exception& error) {
                if(!diagnostic_partial_) throw;
                unsupported_.push_back(i);diagnostics_.push_back("DataMaterialTable #"+std::to_string(i)+": "+error.what());
            }
        }
        else if(p.name.starts_with("Data") && p.name!="DataObject" && p.name!="DataText" && p.name!="DataImage" && p.name!="DataSwitch" && p.name!="DataSelector" && p.name!="DataCondition" && p.name!="DataAnim" && p.name!="DataNumber" && p.name!="DataParameter" && p.name!="DataPosition" && p.name!="DataRotation" && p.name!="DataKeyFrame" && p.name!="DataKeyFrame2" && p.name!="DataAction" && p.name!="DataActionTable" && p.name!="DataMaterial" && p.name!="DataMaterialIndex" && p.name!="DataInRange" && p.name!="DataGraphPoint" && p.name!="DataMathObject" &&
                p.name!="DataObjectTracker" && p.name!="DataParamTracker" && p.name!="DataMath" && p.name!="Data3DObject" && p.name!="DataMultiParam")
            if(p.name!="DataTime" && p.name!="DataClock" && (p.name!="DataKeyTime" || !refresh_period)) unsupported_.push_back(i);
    }
    for(std::size_t i=0;i<source.function_plugins.size();++i) {
        const auto& p=source.function_plugins[i];
        if(p.name!="ControlDPObject") continue;
        const auto id=next_control_id();
        if(!p.container) throw std::invalid_argument("ControlDPObject requires a container");
        auto owner=owners_.find(*p.container);
        if(owner==owners_.end() || source.function_plugins[owner->second].name!="DataObject")
            throw std::invalid_argument("ControlDPObject DataStructure creation/binding not implemented");
        const auto type=parameter(source.function_plugins[owner->second],"TypeStr");
        if(type.empty()) throw std::invalid_argument("ControlDPObject empty-type fallback not implemented");
        const auto field="DP_"+std::to_string(id)+"_"+type;
        if(!controlled_fields_.emplace(owner->second,field).second)
            throw std::invalid_argument("multiple ControlDPObject bindings on one object");
        controls_.emplace(i,Control{owner->second,field,id});
    }
    known_plugins_=source.function_plugins.size();
    initialize_bindings();
    // PLUGIN_AFTER_LOAD in plugin order: DataPool 10002370 (UpdateOnLoad) and
    // ControlDPObject 100026F0, which runs input_changed on its authored input.
    for(std::size_t i=0;i<source.function_plugins.size();++i) {
        const auto& name=source.function_plugins[i].name;
        if(name=="DataPool") {
            try {run_data_pool_plugin(i);}
            catch(const std::invalid_argument& error) {
                if(!diagnostic_partial_) throw;
                unsupported_.push_back(i);diagnostics_.push_back("DataPool #"+std::to_string(i)+": "+error.what());
            }
        } else if(name=="ControlDPObject" && controls_.contains(i)) {
            std::string input;
            for(const auto& v:source.function_plugins[i].parameters) if(v.name=="input")
                if(auto s=std::get_if<std::string>(&v.value)) input=*s;
            try {(void)control_input(i,input);}
            catch(const std::invalid_argument& error) {
                if(!diagnostic_partial_) throw;
                diagnostics_.push_back("ControlDPObject #"+std::to_string(i)+" load input: "+error.what());
            }
        }
    }
}
unsigned LocalDataSession::next_control_id() {
    // binding::binding 100030D0: myCounter = static_counter++, reset to 0 at 999999.
    if(registry_) return registry_->allocate_control_id();
    const auto id=local_control_counter_;
    if(++local_control_counter_>999998) local_control_counter_=0;
    return id;
}
std::string LocalDataSession::live_string(std::size_t plugin,const std::string& name) const {
    if(auto value=instance_.function_string(plugin,name)) return *value;
    return parameter(instance_.source().function_plugins.at(plugin),name);
}
void LocalDataSession::register_new_plugins() {
    const auto& source=instance_.source();
    const auto first=known_plugins_;
    for(std::size_t i=first;i<source.function_plugins.size();++i) {
        const auto& p=source.function_plugins[i];
        if(p.container && instance_.removed(*p.container)) {attempted_.push_back(i);continue;}
        if(p.name=="DataObject" || p.name=="DataArray" || p.name=="DataStructure") {
            if(!p.container || !owners_.emplace(*p.container,i).second) {
                unsupported_.push_back(i);diagnostics_.push_back(p.name+" #"+std::to_string(i)+": copied data scope not registered");
            }
        }
    }
    for(std::size_t i=first;i<source.function_plugins.size();++i) {
        const auto& p=source.function_plugins[i];
        if(p.container && instance_.removed(*p.container)) continue;
        if(p.name=="ControlDPObject") {
            // A copied container gets new plugin instances (PLUGIN_INIT_FUNCTION
            // 10003840 -> binding::binding), so a new binding id. binding::bind
            // 100034D0 takes the copy's own local DataObject; setFieldName 100012A0
            // names the field only when input first changes (input_changed 10002230).
            const auto id=next_control_id();
            const auto owner=p.container?owners_.find(*p.container):owners_.end();
            if(owner==owners_.end() || source.function_plugins[owner->second].name!="DataObject" ||
               controlled_fields_.contains(owner->second)) {
                unsupported_.push_back(i);attempted_.push_back(i);
                diagnostics_.push_back("ControlDPObject #"+std::to_string(i)+": copied plugin without its own DataObject not reconstructed");
                continue;
            }
            controlled_fields_.emplace(owner->second,std::string{}); // awaits the first input
            controls_.emplace(i,Control{owner->second,std::string{},id});
        } else if(p.name=="DataTable") {
            unsupported_.push_back(i);attempted_.push_back(i);
            diagnostics_.push_back(p.name+" #"+std::to_string(i)+": copied plugin not reconstructed");
        }
    }
    known_plugins_=source.function_plugins.size();
    initialize_bindings();
}
void LocalDataSession::run_data_pool_plugin(std::size_t index) {
    // DataPool.evp: the plugin itself holds no binding. Its load-time effect
    // is PLUGIN_AFTER_LOAD 10002370 -> PLUGIN_CHANGED_CALLBACK(0) when
    // UpdateOnLoad is set: parseCommand(Data) on the scene pool. UDP,
    // multicast and automatic COPY/LINK are separate lanes, not reconstructed.
    const auto& p=instance_.source().function_plugins.at(index);
    const auto number=[&](std::string_view name)->unsigned {
        for(const auto& v:p.parameters) if(v.name==name) {
            if(auto n=std::get_if<bool>(&v.value)) return *n;
            if(auto n=std::get_if<std::uint32_t>(&v.value)) return *n;
            throw std::invalid_argument("invalid DataPool plugin numeric parameter");
        }
        return 0;
    };
    for(auto name:{"EnableUDP","EnableMC","AutoCopy","AutoLink"})
        if(number(name)) throw std::invalid_argument("DataPool plugin "+std::string(name)+" not reconstructed");
    if(!p.parameter_channels.empty()) throw std::invalid_argument("animated DataPool plugin parameters not implemented");
    if(!number("UpdateOnLoad")) return;
    std::string data;
    for(const auto& v:p.parameters) if(v.name=="Data") {
        if(auto s=std::get_if<std::string>(&v.value)) data=*s;
        else throw std::invalid_argument("invalid DataPool plugin Data parameter");
    }
    // CHANGED_CALLBACK case 0: "___X___" prefix makes X an alternate ';'.
    // (Its off-air trailing-LF trim cannot change parseCommand's statements.)
    if(data.size()>8 && data.compare(0,3,"___")==0 && data.compare(4,3,"___")==0) {
        const char separator=data[3];
        data.erase(0,8);
        for(auto& c:data) if(c==separator) c=';';
    }
    (void)execute_data(pool_,data);
}
std::vector<std::function<void(std::size_t)>> LocalDataSession::binding_watchers() {
    return {watch_vector(removers_,texts_),watch_vector(removers_,images_),watch_vector(removers_,switches_),
            watch_vector(removers_,selectors_),watch_vector(removers_,conditions_),watch_vector(removers_,key_times_),
            watch_vector(removers_,actions_),watch_vector(removers_,action_tables_),watch_vector(removers_,materials_),
            watch_vector(removers_,material_indexes_),watch_vector(removers_,in_ranges_),watch_vector(removers_,graph_points_),
            watch_vector(removers_,math_objects_),watch_vector(removers_,maths_),watch_vector(removers_,objects_3d_),
            watch_vector(removers_,multi_params_),watch_map(removers_,drivers_),watch_map(removers_,times_),
            watch_map(removers_,clocks_),watch_map(removers_,object_trackers_),watch_map(removers_,param_trackers_)};
}
void LocalDataSession::initialize_bindings() {
    const auto& source=instance_.source();
    pending_.clear();
    for(const auto& [container,plugin]:owners_)
        if(source.function_plugins[plugin].name=="DataObject" && !resolved_object(plugin)) pending_.push_back(plugin);
    for(std::size_t i=0;i<source.function_plugins.size();++i) {
      const auto& name=source.function_plugins[i].name;
      if(name!="DataText" && name!="DataImage" && name!="DataSwitch" && name!="DataSelector" &&
         name!="DataCondition" && name!="DataKeyTime" && name!="DataAnim" && name!="DataNumber" &&
         name!="DataParameter" && name!="DataPosition" && name!="DataRotation" && name!="DataKeyFrame" && name!="DataKeyFrame2" && name!="DataTime" && name!="DataClock" &&
         name!="DataAction" && name!="DataActionTable" && name!="DataMaterial" && name!="DataMaterialIndex" &&
         name!="DataInRange" && name!="DataGraphPoint" && name!="DataMathObject" &&
         name!="DataObjectTracker" && name!="DataParamTracker" && name!="DataMath" && name!="Data3DObject" && name!="DataMultiParam") continue;
      if(name=="DataKeyTime" && !refresh_period_) continue;
      if(std::find(attempted_.begin(),attempted_.end(),i)!=attempted_.end()) continue;
      try {
        // DataClock, DataMath and DataObjectTracker address the scene pool
        // (vizDataHandler::getDataPool), not a parent DataObject scope.
        const bool pool_only=name=="DataClock" || name=="DataMath" || name=="DataObjectTracker";
        auto* resolved=pool_only?&pool_:resolved_scope(i);
        if(!resolved) {pending_.push_back(i);continue;}
        auto& scope=*resolved;
        const auto watchers=binding_watchers();
        if(name=="DataClock")
            clocks_.emplace(i,std::make_unique<DataClockBinding>(instance_,i,pool_,time_context_));
        else if(source.function_plugins[i].name=="DataTime")
            times_.emplace(i,std::make_unique<DataTimeBinding>(instance_,i,scope,pool_,time_context_));
        else if(source.function_plugins[i].name=="DataText")
            texts_.push_back(std::make_unique<DataTextBinding>(instance_,i,scope));
        else if(source.function_plugins[i].name=="DataImage")
            images_.push_back(std::make_unique<DataImageBinding>(instance_,i,scope,container_command()));
        else if(source.function_plugins[i].name=="DataSwitch")
            switches_.push_back(std::make_unique<DataSwitchBinding>(instance_,i,scope));
        else if(source.function_plugins[i].name=="DataSelector")
            selectors_.push_back(std::make_unique<DataSelectorBinding>(instance_,i,scope));
        else if(source.function_plugins[i].name=="DataCondition")
            conditions_.push_back(std::make_unique<DataConditionBinding>(instance_,i,scope,pool_));
        else if(source.function_plugins[i].name=="DataAction")
            actions_.push_back(std::make_unique<DataActionBinding>(instance_,i,scope,pool_));
        else if(source.function_plugins[i].name=="DataActionTable")
            action_tables_.push_back(std::make_unique<DataActionTableBinding>(instance_,i,scope,pool_));
        else if(source.function_plugins[i].name=="DataMaterial")
            materials_.push_back(std::make_unique<DataMaterialBinding>(instance_,i,scope));
        else if(source.function_plugins[i].name=="DataMaterialIndex")
            material_indexes_.push_back(std::make_unique<DataMaterialIndexBinding>(instance_,i,scope,pool_,scene_serial_));
        else if(source.function_plugins[i].name=="DataInRange")
            in_ranges_.push_back(std::make_unique<DataInRangeBinding>(instance_,i,scope,pool_));
        else if(source.function_plugins[i].name=="DataGraphPoint")
            graph_points_.push_back(std::make_unique<DataGraphPointBinding>(instance_,i,scope));
        else if(name=="DataObjectTracker")
            object_trackers_.emplace(i,std::make_unique<DataObjectTrackerBinding>(instance_,i,pool_,
                [this](std::size_t container) {return object_at(container);}));
        else if(name=="DataParamTracker")
            param_trackers_.emplace(i,std::make_unique<DataParamTrackerBinding>(instance_,i,scope));
        else if(name=="DataMath")
            maths_.push_back(std::make_unique<DataMathBinding>(instance_,i,pool_));
        else if(name=="DataMultiParam")
            multi_params_.push_back(std::make_unique<DataMultiParamBinding>(instance_,i,scope,container_command(),
                [this](std::size_t plugin,const std::string& parameter) {function_changed(plugin,parameter);}));
        else if(name=="Data3DObject")
            objects_3d_.push_back(std::make_unique<Data3DObjectBinding>(instance_,i,scope,container_command()));
        else if(source.function_plugins[i].name=="DataMathObject")
            math_objects_.push_back(std::make_unique<DataMathObjectBinding>(instance_,i,scope,pool_));
        else if(source.function_plugins[i].name=="DataKeyTime" && refresh_period_)
            key_times_.push_back(std::make_unique<DataKeyTimeBinding>(instance_,i,scope,*refresh_period_));
        else if(source.function_plugins[i].name=="DataAnim" || source.function_plugins[i].name=="DataNumber" || source.function_plugins[i].name=="DataParameter" ||
                source.function_plugins[i].name=="DataPosition" || source.function_plugins[i].name=="DataRotation" || source.function_plugins[i].name=="DataKeyFrame" ||
                source.function_plugins[i].name=="DataKeyFrame2")
            drivers_.emplace(i,std::make_unique<DataDriverBinding>(instance_,i,scope,director_dispatch_,case_context_));
        for(const auto& watch:watchers) watch(i);
      } catch(const std::invalid_argument& error) {
        if(!diagnostic_partial_) throw;
        unsupported_.push_back(i);diagnostics_.push_back(source.function_plugins[i].name+" #"+std::to_string(i)+": "+error.what());
      }
      attempted_.push_back(i);
    }
}
void LocalDataSession::per_frame(runtime::WallTime now) {
    begin_field(now);
    try {
        for(const auto& step:runtime::per_field_order(instance_))
            if(step.plugin) field_plugin(*step.plugin);
    } catch(...) {end_field();throw;}
    end_field();
}
void LocalDataSession::begin_field(runtime::WallTime now) {
    field_calendar_=time_context_->frame_calendar;
    time_context_->frame_calendar=machine_calendar(now);
}
void LocalDataSession::end_field() {
    time_context_->frame_calendar=field_calendar_;
}
void LocalDataSession::field_plugin(std::size_t i) {
    // PLUGIN_EXEC_PER_FIELD of one function plugin, at its place in the tree walk (runtime::per_field_order).
    if(auto found=drivers_.find(i);found!=drivers_.end()) found->second->per_frame();
    if(auto found=times_.find(i);found!=times_.end()) found->second->per_frame();
    if(auto found=clocks_.find(i);found!=clocks_.end()) found->second->per_frame();
    const auto object=object_trackers_.find(i);
    const auto param=param_trackers_.find(i);
    if(object==object_trackers_.end() && param==param_trackers_.end()) return;
    if(!measure_) {
        if(!warned_unmeasured_) diagnostics_.push_back("trackers: no renderer measurement available; not updated");
        warned_unmeasured_=true;
        return;
    }
    // A tracker measures the scene as the plugins before it in this field's walk left it.
    if(object!=object_trackers_.end()) object->second->per_frame(measure_({object->second->container()}));
    if(param!=param_trackers_.end()) param->second->per_frame(measure_({param->second->container()}));
}
void LocalDataSession::function_changed(std::size_t plugin,const std::string& parameter) {
    // The changed callback of a FUNCTION SET target. Only DataKeyFrame::onParamChange is reconstructed here.
    if(auto found=drivers_.find(plugin);found!=drivers_.end()) found->second->param_changed(parameter);
}
ContainerCommand LocalDataSession::container_command() {
    return [this](std::size_t container,const std::string& command) {
        if(container_command_) container_command_(container,command);
        else queued_commands_.emplace_back(container,command);
    };
}
void LocalDataSession::set_container_command(ContainerCommand command) {
    container_command_=std::move(command);
    if(!container_command_) return;
    auto queued=std::move(queued_commands_);
    queued_commands_.clear();
    for(const auto& [container,text]:queued) container_command_(container,text);
}
Structure* LocalDataSession::object_at(std::size_t container) {
    const auto found=owners_.find(container);
    if(found==owners_.end()) return nullptr;
    if(instance_.source().function_plugins[found->second].name!="DataObject")
        throw std::invalid_argument("'VALS' to DataArray/DataStructure not implemented");
    return resolved_object(found->second);
}
std::optional<std::size_t> LocalDataSession::parent_handler(std::size_t plugin) const {
    const auto& source=instance_.source();
    const auto& p=source.function_plugins.at(plugin);
    local_options(p);
    auto container=p.container;
    // 10017140 includes the same container, but excludes the requesting handler.
    for(std::size_t steps=0;container;++steps) {
        if(steps>=source.containers.size() || *container>=source.containers.size())
            throw std::invalid_argument("invalid data-scope parent chain");
        if(auto found=owners_.find(*container);found!=owners_.end() && found->second!=plugin) {
            if(source.function_plugins[found->second].name!="DataObject")
                throw std::invalid_argument("indexed DataArray/DataStructure scope not implemented");
            return found->second;
        }
        container=source.containers[*container].parent;
    }
    return {};
}
Structure& LocalDataSession::scope(std::size_t plugin) {
    auto* result=resolved_scope(plugin);
    if(!result) throw std::logic_error("data scope is awaiting object binding");
    return *result;
}
Structure* LocalDataSession::resolved_scope(std::size_t plugin) {
    auto parent=parent_handler(plugin);
    return parent?resolved_object(*parent):&pool_;
}
Object& LocalDataSession::object(std::size_t plugin) {
    auto* result=resolved_object(plugin);
    if(!result) throw std::logic_error("DataObject is awaiting binding");
    return *result;
}
Object* LocalDataSession::resolved_object(std::size_t plugin) {
    if(auto found=objects_.find(plugin);found!=objects_.end()) return found->second;
    const auto& p=instance_.source().function_plugins.at(plugin);
    if(p.name!="DataObject") throw std::invalid_argument("expected DataObject plugin");
    if(std::find(building_.begin(),building_.end(),plugin)!=building_.end())
        throw std::invalid_argument("cyclic DataObject scope");
    if(!p.parameter_channels.empty()) throw std::invalid_argument("animated DataObject binding not implemented");
    const auto field=object_fields_.contains(plugin)?object_fields_.at(plugin):
        controlled_fields_.contains(plugin)?controlled_fields_.at(plugin):parameter(p,"FieldName");
    if(field.empty()) return nullptr;
    const auto type=live_string(plugin,"TypeStr");
    if(field.empty() || field.find_first_of("/:[]")!=field.npos || field.find('\0')!=field.npos || !schemas_.types().contains(type))
        throw std::invalid_argument("unsupported DataObject field/type");
    building_.push_back(plugin);
    try {
        auto* parent=resolved_scope(plugin);
        if(!parent) {building_.pop_back();return nullptr;}
        auto existing=parent->get_field(field);
        auto node=dynamic_cast<Object*>(existing?existing:parent->get_field(type+":"+field));
        if(!node || node->type_name()!=type) throw std::invalid_argument("DataObject type switch not implemented");
        objects_.emplace(plugin,node);
        building_.pop_back();return node;
    } catch(...) {building_.pop_back();throw;}
}
void LocalDataSession::bind_object(std::size_t plugin,std::string field) {
    const auto& p=instance_.source().function_plugins.at(plugin);
    if(p.name!="DataObject" || !p.container) throw std::invalid_argument("expected container DataObject");
    if(field.empty() || field.find_first_of("/:[]")!=field.npos || field.find('\0')!=field.npos ||
       !schemas_.types().contains(parameter(p,"TypeStr"))) throw std::invalid_argument("unsupported DataObject field/type");
    if(const auto bound=objects_.find(plugin);bound!=objects_.end()) {
        // The scroller sets FieldName before this call, and register_new_plugins may already have resolved
        // the object through it; then the 'FIEL' rebind names the node this plugin is bound to.
        auto* scope_owner=resolved_scope(plugin);
        const auto type=parameter(p,"TypeStr");
        auto* existing=scope_owner?scope_owner->get_field(field):nullptr;
        if(!existing && scope_owner) existing=scope_owner->get_field(type+":"+field);
        if(existing==bound->second) return;
        // Validate the target before touching any binding, so a bad name leaves the object as it was.
        const auto* node=dynamic_cast<const Object*>(existing);
        if(!node || node->type_name()!=type) throw std::invalid_argument("DataObject type switch not implemented");
    }
    if(controlled_fields_.contains(plugin)) throw std::invalid_argument("ControlDPObject owns DataObject binding");
    object_fields_.insert_or_assign(plugin,std::move(field));
    // Rebinding an active DataObject points it at another node. Every plugin whose data scope runs through
    // it (same or descendant container, nested DataObjects transitively) must bind again below the new node:
    // drop those bindings and let initialize_bindings create them afresh (each binding refreshes on bind).
    if(objects_.contains(plugin)) {
        std::vector<std::size_t> affected{plugin};
        for(bool grew=true;grew;) {
            grew=false;
            for(std::size_t i=0;i<instance_.source().function_plugins.size();++i) {
                if(std::find(affected.begin(),affected.end(),i)!=affected.end()) continue;
                std::optional<std::size_t> parent;
                try {parent=parent_handler(i);} catch(const std::exception&) {continue;}
                if(parent && std::find(affected.begin(),affected.end(),*parent)!=affected.end()) {affected.push_back(i);grew=true;}
            }
        }
        for(const auto i:affected) {
            if(auto found=removers_.find(i);found!=removers_.end()) {found->second();removers_.erase(found);}
            objects_.erase(i);
            attempted_.erase(std::remove(attempted_.begin(),attempted_.end(),i),attempted_.end());
            unsupported_.erase(std::remove(unsupported_.begin(),unsupported_.end(),i),unsupported_.end());
        }
    }
    initialize_bindings();
}
const std::string& LocalDataSession::control_field(std::size_t plugin) const {
    return controls_.at(plugin).field;
}
bool LocalDataSession::control_input(std::size_t plugin,std::string_view input) {
    // input_changed 10002230 trims " \t\n"; an empty result sends nothing.
    const auto first=input.find_first_not_of(" \t\n");
    input=first==input.npos?std::string_view{}:input.substr(first,input.find_last_not_of(" \t\n")-first+1);
    auto& binding=controls_.at(plugin);
    if(input.empty()) return true;
    if(binding.field.empty()) {
        // setFieldName 100012A0 on the first input: DP_<id>_ + the local
        // DataObject's current TypeStr (default_field_id -> "DataObject").
        auto type=live_string(binding.target,"TypeStr");
        if(type.empty()) throw std::invalid_argument("ControlDPObject empty-type fallback not implemented");
        binding.field="DP_"+std::to_string(binding.id)+"_"+type;
        controlled_fields_.insert_or_assign(binding.target,binding.field);
        initialize_bindings();
    }
    const auto& p=instance_.source().function_plugins.at(plugin);
    if(!p.parameter_channels.empty()) throw std::invalid_argument("animated ControlDPObject options not implemented");
    const auto number=[&](std::string_view name)->unsigned {
        for(const auto& v:p.parameters) if(v.name==name) {
            if(auto n=std::get_if<std::uint32_t>(&v.value)) return *n;
            if(auto n=std::get_if<bool>(&v.value)) return *n;
            throw std::invalid_argument("invalid ControlDPObject numeric parameter");
        }
        throw std::invalid_argument("missing ControlDPObject parameter");
    };
    // sendToDP 10001A20: COPY/LINK/DATA go to the scene's DataPool function (SCENE::local, get_function
    // "DataPool", created as BUILT_IN*FUNCTION*DataPool when missing), whatever scope the target DataObject
    // resolved its DP_<id>_<type> field in. A DataObject nested under another DataObject therefore binds the
    // field below its parent (setFieldName 100012A0 'FIEL'/'TYPE'), while the input lands in the root pool.
    const auto type=number("type");
    if(type==1) throw std::invalid_argument("ControlDPObject object LINK not implemented");
    bool result=true;
    for(const auto& command:control_object_commands(binding.field,type,number("isTable")!=0,parameter(p,"tableName"),input)) {
        if(command.operation=="COPY") result=execute_object_copy(pool_,command) && result;
        else if(command.operation=="DATA") (void)execute_data(pool_,command.payload);
        else throw std::invalid_argument("unsupported ControlDPObject command");
    }
    return result;
}
}
