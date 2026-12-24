#include "videlicet/data_graph_point.hpp"
#include "videlicet/container_reference.hpp"
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace videlicet::datapool {
namespace {
double number(const scene::FunctionPlugin& plugin,std::string_view name,double fallback=0) {
    for(const auto& p:plugin.parameters) if(p.name==name) {
        if(auto v=std::get_if<bool>(&p.value)) return *v;
        if(auto v=std::get_if<std::uint32_t>(&p.value)) return *v;
        if(auto v=std::get_if<float>(&p.value)) return *v;
        throw std::invalid_argument("invalid DataGraphPoint numeric parameter: "+std::string(name));
    }
    return fallback;
}
std::string string(const scene::FunctionPlugin& plugin,std::string_view name) {
    for(const auto& p:plugin.parameters) if(p.name==name) {
        if(auto v=std::get_if<std::string>(&p.value);v && v->find('\0')==v->npos) return *v;
        throw std::invalid_argument("invalid DataGraphPoint string parameter: "+std::string(name));
    }
    return {};
}
}

GraphPointValues parse_graph_point(std::string_view data) {
    GraphPointValues out;
    std::optional<std::size_t> at=0;
    for(;out.count<3;++out.count) {
        if(!at) break;
        std::size_t p=*at;
        while(p<data.size() && (data[p]==' ' || data[p]=='\t')) ++p;
        if(p>=data.size()) {at.reset();out.values[out.count]=0;continue;}
        const auto start=p;
        while(p<data.size() && data[p]!=' ' && data[p]!='\t') ++p;
        out.values[out.count]=static_cast<float>(std::atof(std::string(data.substr(start,p-start)).c_str()));
        at=p;
    }
    return out;
}

DataGraphPointBinding::DataGraphPointBinding(runtime::Instance& instance,std::size_t index,Structure& scope)
    :instance_(instance),handler_([this](auto,auto data){update(data);},{},false) {
    const auto& plugin=instance.source().function_plugins.at(index);
    if(plugin.name!="DataGraphPoint" || !plugin.container) throw std::invalid_argument("expected container DataGraphPoint");
    if(!plugin.parameter_channels.empty()) throw std::invalid_argument("animated DataGraphPoint parameters not implemented");
    for(auto option:{"IsRemote","IsOther","UseConvTable"})
        if(number(plugin,option)) throw std::invalid_argument("unsupported DataGraphPoint option: "+std::string(option));
    if(number(plugin,"use_datapool_cont")) throw std::invalid_argument("DataGraphPoint DataPool container field not reconstructed");
    // attachToContainer 10001350: graph_cont, else the plugin's own container.
    target_=*plugin.container;
    if(const auto path=string(plugin,"graph_cont");!path.empty()) {
        if(path.starts_with('#')) throw std::invalid_argument("DataGraphPoint object id reference not reconstructed");
        if(const auto found=scene::numeric_container_reference(instance.source(),path)) target_=*found;
    }
    point_=int(number(plugin,"point_id",1))+int(number(plugin,"point_offset"));
    format_=static_cast<unsigned>(number(plugin,"Format",1));
    const auto& target=instance.source().containers.at(target_);
    if(target.geometry_kind==4 && target.plugin_names==std::vector<std::string>{"2DPatch"})
        throw std::invalid_argument("DataGraphPoint 2DPatch target not reconstructed");
    range_=ScalarRange(number(plugin,"dataMin"),number(plugin,"dataMax",100),number(plugin,"posMin"),number(plugin,"posMax",100),number(plugin,"clamp")!=0);
    const auto field=string(plugin,"FieldName");
    if(field.empty()) throw std::invalid_argument("DataGraphPoint requires a FieldName");
    handler_.set_notify_on_change(number(plugin,"ValChangeNotify")!=0);
    handler_.bind(scope,field);
    handler_.refresh(); // onFunctionInit 10001ED0
}
void DataGraphPointBinding::update(std::string_view data) {
    // onDataChange 100017F0.
    if(point_<1) return;
    const auto& target=instance_.source().containers.at(target_);
    const bool graph=target.geometry_kind==4 && target.plugin_names==std::vector<std::string>{"Graph"};
    const bool ribbon=target.geometry_kind==4 && target.plugin_names==std::vector<std::string>{"2DRibbon"};
    if(!graph && !ribbon) return;
    const auto parsed=parse_graph_point(data);
    const auto& v=parsed.values;
    std::optional<float> x,y,w;
    switch(format_) {
    case 0: if(parsed.count>=1) x=v[0];break;
    case 1: if(parsed.count>=1) y=range_.normalize(v[0]);break;
    case 2: if(parsed.count>=1) w=range_.normalize(v[0]);break;
    case 3:
        if(parsed.count>=1) x=v[0];
        if(parsed.count>=2) y=range_.normalize(v[1]);
        break;
    case 4:
        if(parsed.count>=1) x=v[0];
        if(parsed.count>=2) y=range_.normalize(v[1]);
        if(parsed.count>=3) w=range_.normalize(v[2]);
        break;
    default: break;
    }
    const auto index=point_-1;
    if(graph) {
        // attachToParameters 10001D10 only initializes X/Y for indices 0..49;
        // Graph has no width parameter.
        if(index>49) return;
        if(x) instance_.set_geometry_parameter(target_,"X"+std::to_string(index),*x);
        if(y) instance_.set_geometry_parameter(target_,"Y"+std::to_string(index),*y);
        return;
    }
    // C2DRibbon::onDispatcher 'DATA' (100036F0): one control point, accepted
    // only below nof_control_points; widths are clamped at zero.
    const auto& parameters=instance_.geometry_parameters(target_);
    const auto count=parameters.contains("nofControlPoints")?parameters.at("nofControlPoints"):6.0f;
    if(float(index)>=count) return;
    const auto suffix="_"+std::to_string(index+1);
    if(x) instance_.set_geometry_parameter(target_,"controlPointX"+suffix,*x);
    if(y) instance_.set_geometry_parameter(target_,"controlPointY"+suffix,*y);
    if(w) instance_.set_geometry_parameter(target_,"controlPointW"+suffix,*w>0?*w:0.0f);
}
}
