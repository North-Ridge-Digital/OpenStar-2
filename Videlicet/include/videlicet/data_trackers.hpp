#pragma once
#include "videlicet/datapool.hpp"
#include "videlicet/datapool_handler.hpp"
#include "videlicet/runtime.hpp"
#include <array>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace videlicet::datapool {
// Renderer-to-data feedback for one field. bounds follow
// __api__container_get_bounding_box_no_inactive_nodes 5EB170, which is
// CONTAINER::calculate_bounding_box 58AB30 (absent = empty/failed); parameters
// and visibility are the container's state after that field's layout
// callbacks (TextBG's GEOMETRY writes), i.e. what GEOMETRY::get / get_active see.
struct FieldMeasurements {
    std::map<std::size_t,std::array<float,6>> bounds;
    std::map<std::size_t,std::map<std::string,float>> parameters;
    std::map<std::size_t,bool> visibility;
};
using MeasureFunction=std::function<FieldMeasurements(const std::vector<std::size_t>&)>;
// DataObject/DataStructure scope on a container (for the 'VALS' dispatcher).
using ObjectAtContainer=std::function<Structure*(std::size_t container)>;

// DataObjectTracker.evp: perFrame 100015F0 writes a "%.2f" rendering of the
// container's position/rotation/scaling/bounding-box size/active state into
// DestField (scene pool, or a DataObject member via 'VALS', setValue 10001300).
class DataObjectTrackerBinding {
public:
    DataObjectTrackerBinding(runtime::Instance&,std::size_t plugin,Structure& pool,ObjectAtContainer objects);
    std::size_t container() const {return container_;}
    void per_frame(const FieldMeasurements&);
private:
    runtime::Instance& instance_;
    Structure& pool_;
    ObjectAtContainer objects_;
    std::size_t container_=0;
    std::string dest_;
    std::optional<std::size_t> object_container_;
    bool use_object_=false,track_hidden_=true,always_=false;
    unsigned type_=0,format_=6;
    std::array<float,3> offset_{},scale_{1,1,1};
    std::array<float,3> previous_{-1,-1,-1};
};

// DataParamTracker.evp: perFrame 100017E0 writes a geometry parameter of its
// container into its own bound field (setValue 10001210).
class DataParamTrackerBinding {
public:
    DataParamTrackerBinding(runtime::Instance&,std::size_t plugin,Structure& scope);
    std::size_t container() const {return container_;}
    void per_frame(const FieldMeasurements&);
private:
    std::size_t container_=0;
    std::string parameter_;
    bool always_=true;
    float previous_=3.4028235e38f;
    HandlerBridge handler_;
};

// DataMath.evp: result = arg1 (op) arg2 on scene-pool fields it creates on
// load (RegisterField 100012D0, onDataChange 10001810, calculation 10001540).
std::string data_math_calculate(unsigned operation,unsigned digits,const std::string& arg1,const std::string& arg2);
class DataMathBinding {
public:
    DataMathBinding(runtime::Instance&,std::size_t plugin,Structure& pool);
private:
    Structure& pool_;
    Value* arg1_=nullptr;
    Value* arg2_=nullptr;
    Value* result_=nullptr;
    std::string literal_;
    unsigned operation_=0,digits_=3;
    bool lock_=false;
    HandlerBridge arg1_handler_,arg2_handler_;
    Value& register_field(const std::string& name);
    void update();
};
}
