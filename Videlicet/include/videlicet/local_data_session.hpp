#pragma once
#include "videlicet/datatable.hpp"
#include "videlicet/datatext.hpp"
#include "videlicet/dataimage.hpp"
#include "videlicet/dataswitch.hpp"
#include "videlicet/dataselector.hpp"
#include "videlicet/data_driver.hpp"
#include "videlicet/datacondition.hpp"
#include "videlicet/data_action.hpp"
#include "videlicet/data_material.hpp"
#include "videlicet/data_in_range.hpp"
#include "videlicet/data_graph_point.hpp"
#include "videlicet/data_math_object.hpp"
#include "videlicet/data_trackers.hpp"
#include "videlicet/data_3d_object.hpp"
#include "videlicet/data_multi_param.hpp"
#include "videlicet/datakeytime.hpp"
#include "videlicet/datapool_registry.hpp"
#include "videlicet/data_time.hpp"
#include "videlicet/data_clock.hpp"

namespace videlicet::datapool {
// Local plugin integration with either an explicitly selected engine pool or
// an isolated diagnostic pool. Instance outlives it; registry lifetime is shared.
class LocalDataSession {
public:
    LocalDataSession(runtime::Instance& instance,Schemas schemas,std::optional<double> refresh_period=std::nullopt,bool diagnostic_partial=false,runtime::DirectorTriggerDispatch dispatch={},std::shared_ptr<runtime::ConvertCaseContext> case_context={},PoolSelection pools={});
    // One field of this session's plugins in runtime::per_field_order (after animation, before geometry).
    void per_frame(runtime::WallTime now=std::chrono::system_clock::now());
    // The same field, driven by a caller that interleaves other per-field plugins (the engine's Scrollers,
    // I2Scroller, imageClip): begin_field, then field_plugin for every function plugin in order, then end_field.
    void begin_field(runtime::WallTime now);
    void field_plugin(std::size_t plugin);
    void end_field();
    DataTimeBinding& time_binding(std::size_t plugin) {return *times_.at(plugin);}
    DataTimeBinding* find_time_binding(std::size_t plugin) {const auto found=times_.find(plugin);return found==times_.end()?nullptr:found->second.get();}
    DataClockBinding& clock_binding(std::size_t plugin) {return *clocks_.at(plugin);}
    const auto& binding_diagnostics() const {return diagnostics_;}
    Structure& pool() {return pool_;}
    Structure& scope(std::size_t plugin);
    Object& object(std::size_t plugin);
    // Initial local DataObject registration, including objects loaded unnamed.
    // Rebinding an already-active object is explicitly unsupported.
    void bind_object(std::size_t plugin,std::string field);
    const auto& pending_plugins() const {return pending_;}
    // Local ControlDPObject callback lane; input is already trimmed. No wire parser.
    bool control_input(std::size_t plugin,std::string_view input);
    const std::string& control_field(std::size_t plugin) const;
    std::size_t object_count() const {return objects_.size();}
    std::size_t text_count() const {return texts_.size();}
    std::size_t image_count() const {return images_.size();}
    std::size_t switch_count() const {return switches_.size();}
    std::size_t selector_count() const {return selectors_.size();}
    std::size_t condition_count() const {return conditions_.size();}
    std::size_t key_time_count() const {return key_times_.size();}
    std::size_t action_count() const {return actions_.size();}
    std::size_t action_table_count() const {return action_tables_.size();}
    const auto& unsupported_plugins() const {return unsupported_;}
    // Register function plugins appended since construction (runtime container
    // copies), skipping plugins on removed containers, then retry bindings.
    void register_new_plugins();
    // Renderer measurement for DataObjectTracker/DataParamTracker per-field
    // work (bounding boxes and post-layout geometry parameters).
    void set_measure(MeasureFunction measure) {measure_=std::move(measure);}
    bool needs_measurement() const {return !object_trackers_.empty() || !param_trackers_.empty();}
    // Host command path for plugins that call EVEREST::send_command on a
    // container (Data3DObject). Commands issued before it is set are queued.
    void set_container_command(ContainerCommand command);
    // A FUNCTION SET reached `plugin`'s parameter: runs that plugin's changed callback where
    // reconstructed (DataKeyFrame range parameters). Called by DataMultiParam and the command path.
    void function_changed(std::size_t plugin,const std::string& parameter);
private:
    runtime::Instance& instance_;
    Schemas schemas_;
    std::shared_ptr<PoolRegistry> registry_;
    std::unique_ptr<Structure> isolated_pool_;
    Structure& pool_;
    std::shared_ptr<DataTimeContext> time_context_;
    std::map<std::size_t,std::size_t> owners_;
    std::map<std::size_t,Object*> objects_;
    // A runtime copy's binding id is taken at PLUGIN_INIT_FUNCTION, but its field
    // name is only formed on the first input (setFieldName is lazy), so `field`
    // stays empty until then.
    struct Control {std::size_t target;std::string field;unsigned id=0;};
    unsigned local_control_counter_=0;
    unsigned next_control_id();
    std::string live_string(std::size_t plugin,const std::string& name) const;
    std::map<std::size_t,Control> controls_;
    std::map<std::size_t,std::string> controlled_fields_;
    std::map<std::size_t,std::string> object_fields_;
    std::vector<std::size_t> attempted_,pending_;
    // Per plugin: drops the binding initialize_bindings created for it (used when a DataObject rebinds).
    std::map<std::size_t,std::function<void()>> removers_;
    std::vector<std::function<void(std::size_t)>> binding_watchers();
    std::optional<double> refresh_period_;
    bool diagnostic_partial_=false;
    runtime::DirectorTriggerDispatch director_dispatch_;
    std::shared_ptr<runtime::ConvertCaseContext> case_context_;
    std::vector<std::size_t> building_,unsupported_;
    std::size_t known_plugins_=0;
    std::vector<std::unique_ptr<DataTextBinding>> texts_;
    std::vector<std::unique_ptr<DataImageBinding>> images_;
    std::vector<std::unique_ptr<DataSwitchBinding>> switches_;
    std::vector<std::unique_ptr<DataSelectorBinding>> selectors_;
    std::map<std::size_t,std::unique_ptr<DataDriverBinding>> drivers_;
    std::map<std::size_t,std::unique_ptr<DataTimeBinding>> times_;
    std::map<std::size_t,std::unique_ptr<DataClockBinding>> clocks_;
    std::vector<std::string> diagnostics_;
    std::vector<std::unique_ptr<DataConditionBinding>> conditions_;
    std::vector<std::unique_ptr<DataKeyTimeBinding>> key_times_;
    std::vector<std::unique_ptr<DataActionBinding>> actions_;
    std::vector<std::unique_ptr<DataActionTableBinding>> action_tables_;
    std::vector<std::unique_ptr<DataMaterialBinding>> materials_;
    std::vector<std::unique_ptr<DataMaterialIndexBinding>> material_indexes_;
    std::vector<std::unique_ptr<DataInRangeBinding>> in_ranges_;
    std::vector<std::unique_ptr<DataGraphPointBinding>> graph_points_;
    std::vector<std::unique_ptr<DataMathObjectBinding>> math_objects_;
    std::map<std::size_t,std::unique_ptr<DataObjectTrackerBinding>> object_trackers_;
    std::map<std::size_t,std::unique_ptr<DataParamTrackerBinding>> param_trackers_;
    std::vector<std::unique_ptr<DataMathBinding>> maths_;
    MeasureFunction measure_;
    bool warned_unmeasured_=false;
    std::vector<std::unique_ptr<Data3DObjectBinding>> objects_3d_;
    std::vector<std::unique_ptr<DataMultiParamBinding>> multi_params_;
    ContainerCommand container_command_;
    std::vector<std::pair<std::size_t,std::string>> queued_commands_;
    ContainerCommand container_command();
    Structure* object_at(std::size_t container);
    std::optional<DataTimeCalendar> field_calendar_;
    // Stand-in for BASE::id(SCENE) in per-scene MatTablePointer_<id> names.
    int scene_serial_=0;
    void run_data_pool_plugin(std::size_t plugin);
    std::optional<std::size_t> parent_handler(std::size_t plugin) const;
    Structure* resolved_scope(std::size_t plugin);
    Object* resolved_object(std::size_t plugin);
    void initialize_bindings();
};
}
