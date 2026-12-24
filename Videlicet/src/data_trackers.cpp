#include "videlicet/data_trackers.hpp"
#include "videlicet/container_reference.hpp"
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

namespace videlicet::datapool {
namespace {
const scene::FunctionPlugin& plugin_of(runtime::Instance& instance,std::size_t index,std::string_view name) {
    const auto& p=instance.source().function_plugins.at(index);
    if(p.name!=name || !p.container) throw std::invalid_argument("expected container "+std::string(name));
    if(!p.parameter_channels.empty()) throw std::invalid_argument("animated "+std::string(name)+" parameters not implemented");
    return p;
}
double number(const scene::FunctionPlugin& p,std::string_view name,double fallback=0) {
    for(const auto& v:p.parameters) if(v.name==name) {
        if(auto n=std::get_if<bool>(&v.value)) return *n;
        if(auto n=std::get_if<std::uint32_t>(&v.value)) return *n;
        if(auto n=std::get_if<float>(&v.value)) return *n;
        throw std::invalid_argument("invalid "+p.name+" numeric parameter: "+std::string(name));
    }
    return fallback;
}
std::string string(const scene::FunctionPlugin& p,std::string_view name) {
    for(const auto& v:p.parameters) if(v.name==name) {
        if(auto s=std::get_if<std::string>(&v.value);s && s->find('\0')==s->npos) return *s;
        throw std::invalid_argument("invalid "+p.name+" string parameter: "+std::string(name));
    }
    return {};
}
void local_only(const scene::FunctionPlugin& p) {
    for(auto option:{"IsRemote","IsOther","UseConvTable"})
        if(number(p,option)) throw std::invalid_argument(p.name+" option "+std::string(option)+" not implemented");
}
// setValue's container selection: whichObjContainer 0/1/2 climb one/two/three
// parents from the plugin's container (level_up_2), 3 uses objContainer.
std::optional<std::size_t> object_container(runtime::Instance& instance,const scene::FunctionPlugin& p) {
    const auto which=number(p,"whichObjContainer");
    auto at=*p.container;
    if(which==0 || which==1 || which==2) {
        for(int step=0;step<=int(which);++step) {
            const auto parent=instance.source().containers.at(at).parent;
            if(!parent) return std::nullopt;
            at=*parent;
        }
        return at;
    }
    if(which==3) {
        const auto path=string(p,"objContainer");
        if(path.starts_with('#')) throw std::invalid_argument(p.name+" objContainer object id not reconstructed");
        return scene::numeric_container_reference(instance.source(),path);
    }
    throw std::invalid_argument("invalid "+p.name+" whichObjContainer");
}
// 'VALS' (0x5356414C) to the container's DataObject: PDataObject::onDispatcher
// 10001240 splits "name||||value" and sets an existing member only.
void send_vals(Structure* object,const std::string& name,const std::string& value) {
    if(!object) return;
    if(auto* field=dynamic_cast<Value*>(object->get_field(name))) field->set(value);
}
std::string printf_string(const char* format,auto... values) {
    char buffer[1024];
    const int n=std::snprintf(buffer,sizeof(buffer),format,values...);
    if(n<0 || n>=int(sizeof(buffer))) throw std::invalid_argument("tracker value exceeds its buffer");
    return buffer;
}
}

DataObjectTrackerBinding::DataObjectTrackerBinding(runtime::Instance& instance,std::size_t index,Structure& pool,ObjectAtContainer objects)
    :instance_(instance),pool_(pool),objects_(std::move(objects)) {
    const auto& p=plugin_of(instance,index,"DataObjectTracker");
    local_only(p);
    container_=*p.container;
    dest_=string(p,"DestField");
    use_object_=number(p,"useObjContainer")!=0;
    if(use_object_) object_container_=object_container(instance,p);
    type_=unsigned(number(p,"type"));
    format_=unsigned(number(p,"Format",6));
    if(format_>6) throw std::invalid_argument("invalid DataObjectTracker Format");
    // Screen coordinates (type 4, getScreenCoords 100014F0) project through
    // the current camera; absolute transforms use world matrices. Not used.
    if(type_==4) throw std::invalid_argument("DataObjectTracker screen coordinates not reconstructed");
    if(type_>5) throw std::invalid_argument("invalid DataObjectTracker type");
    if(type_<=2 && number(p,"absolute")) throw std::invalid_argument("DataObjectTracker absolute transforms not reconstructed");
    track_hidden_=number(p,"trackWhenHidden",1)!=0;
    always_=number(p,"alwaysUpdate")!=0;
    offset_={float(number(p,"offX")),float(number(p,"offY")),float(number(p,"offZ"))};
    scale_={float(number(p,"scaleX",1)),float(number(p,"scaleY",1)),float(number(p,"scaleZ",1))};
}
void DataObjectTrackerBinding::per_frame(const FieldMeasurements& measured) {
    // perFrame 100015F0.
    const auto visible=measured.visibility.find(container_);
    const bool active=visible!=measured.visibility.end()?visible->second:instance_.visible(container_);
    if(!track_hidden_ && !active) return;
    std::array<float,3> v{};
    const auto& pose=instance_.pose().at(container_);
    const auto vec=[](const std::optional<scene::Vec3>& value,scene::Vec3 fallback) {
        const auto x=value.value_or(fallback);return std::array<float,3>{x.x,x.y,x.z};
    };
    switch(type_) {
    case 0: v=vec(pose.position,{0,0,0});break;
    case 1: v=vec(pose.rotation,{0,0,0});break;
    case 2: v=vec(pose.scaling,{1,1,1});break;
    case 3:
        // Failed/empty bounds report 0 in every axis.
        if(const auto box=measured.bounds.find(container_);box!=measured.bounds.end())
            v={box->second[3]-box->second[0],box->second[4]-box->second[1],box->second[5]-box->second[2]};
        break;
    case 5: v.fill(active?1.0f:0.0f);break;
    }
    const bool unchanged=!always_ && previous_==v;
    previous_=v;
    if(unchanged) return;
    const auto a=[&](unsigned i){return double(v[i]*scale_[i]+offset_[i]);};
    std::string text;
    switch(format_) {
    case 0: text=printf_string("%.2f",a(0));break;
    case 1: text=printf_string("%.2f",a(1));break;
    case 2: text=printf_string("%.2f",a(2));break;
    case 3: text=printf_string("%.2f %.2f",a(0),a(1));break;
    case 4: text=printf_string("%.2f %.2f",a(0),a(2));break;
    case 5: text=printf_string("%.2f %.2f",a(1),a(2));break;
    case 6: text=printf_string("%.2f %.2f %.2f",a(0),a(1),a(2));break;
    }
    // setValue 10001300.
    if(use_object_) {
        if(object_container_) send_vals(objects_(*object_container_),dest_,text);
        return;
    }
    if(auto* field=dynamic_cast<Value*>(pool_.get_field(dest_))) field->set(text);
}

DataParamTrackerBinding::DataParamTrackerBinding(runtime::Instance& instance,std::size_t index,Structure& scope)
    :handler_([](auto,auto){},{},false) {
    const auto& p=plugin_of(instance,index,"DataParamTracker");
    local_only(p);
    container_=*p.container;
    // Only the geometry lane (paramType 0) on a local target is reconstructed.
    if(number(p,"paramType")!=0) throw std::invalid_argument("DataParamTracker function/alpha parameters not reconstructed");
    if(number(p,"useObjContainer")) throw std::invalid_argument("DataParamTracker object-container output not reconstructed");
    parameter_=string(p,"paramName");
    // PLUGIN_PARAMETER types come from the geometry plugin's registrations:
    // Noggi width/height and Rectangle width/height are floats ("%f").
    const auto& c=instance.source().containers.at(container_);
    const bool noggi=c.plugin_names==std::vector<std::string>{"Noggi"},rectangle=c.plugin_names==std::vector<std::string>{"Rectangle"};
    if(!(noggi || rectangle) || (parameter_!="width" && parameter_!="height"))
        throw std::invalid_argument("DataParamTracker parameter registration type not reconstructed");
    always_=number(p,"alwaysUpdate",1)!=0;
    const auto field=string(p,"FieldName");
    if(field.empty()) throw std::invalid_argument("DataParamTracker requires a FieldName");
    handler_.bind(scope,field);
}
void DataParamTrackerBinding::per_frame(const FieldMeasurements& measured) {
    // perFrame 100017E0: no bound field, nothing to write.
    auto* field=const_cast<Value*>(handler_.field());
    if(!field) return;
    const auto parameters=measured.parameters.find(container_);
    if(parameters==measured.parameters.end()) return;
    const auto value=parameters->second.find(parameter_);
    if(value==parameters->second.end()) return;
    if(!always_ && previous_==value->second) return;
    field->set(printf_string("%f",double(value->second)));
    previous_=value->second;
}

std::string data_math_calculate(unsigned operation,unsigned digits,const std::string& arg1,const std::string& arg2) {
    const double s=std::atof(arg1.c_str()),m=std::atof(arg2.c_str());
    const int si=std::atoi(arg1.c_str()),mi=std::atoi(arg2.c_str());
    const auto integer=[](int value){return printf_string("%d",value);};
    double r=0;
    switch(operation) {
    case 0: r=m+s;break;
    case 1: r=s-m;break;
    case 2: r=m*s;break;
    case 3: r=m==0.0?0.0:s/m;break;
    case 4: return integer(mi==0?0:si/mi);
    case 5: return integer(mi==0?0:si%mi);
    case 6: r=std::pow(s,m);break;
    case 7: return integer(si!=0 && mi!=0);
    case 8: return integer(si!=0 || mi!=0);
    case 9: r=std::cos(s);break;
    case 10: r=std::sin(s);break;
    case 13: return integer(si+1);
    case 14: return integer(si-1);
    case 15: r=s>=m?m:s;break; // minimum
    case 16: r=s>m?s:m;break;  // maximum
    case 17: r=(m+s)*0.5;break;
    default: throw std::invalid_argument("DataMath operation not reconstructed");
    }
    const auto format="%."+std::to_string(digits)+"f";
    char buffer[100];
    const int n=std::snprintf(buffer,sizeof(buffer),format.c_str(),r);
    if(n<0 || n>=int(sizeof(buffer))) throw std::invalid_argument("DataMath result exceeds its 100-byte buffer");
    return buffer;
}

DataMathBinding::DataMathBinding(runtime::Instance& instance,std::size_t index,Structure& pool)
    :pool_(pool),arg1_handler_([this](auto,auto){update();},{},false),arg2_handler_([this](auto,auto){update();},{},false) {
    const auto& p=plugin_of(instance,index,"DataMath");
    local_only(p);
    operation_=unsigned(number(p,"operation"));
    // 11 draws from the shared CRT rand() stream and 12 parses a clock string
    // into mistyped sscanf targets; neither is modeled.
    if(operation_>17 || operation_==11 || operation_==12) throw std::invalid_argument("DataMath operation not reconstructed");
    digits_=unsigned(number(p,"NOFDigits",3));
    if(digits_>8) throw std::invalid_argument("invalid DataMath decimal places");
    const auto arg1=string(p,"arg1"),arg2=string(p,"arg2"),result=string(p,"result");
    // onLoad 100011A0 / onParamChange 0-2: arg2 is a literal when it starts
    // with '-', '+' or a digit (an empty arg2 is a field lookup in DataMath).
    const char lead=arg2.empty()?'\0':arg2.front();
    const bool literal=lead=='-' || lead=='+' || std::isdigit(static_cast<unsigned char>(lead));
    if(literal) literal_=arg2;
    arg1_=&register_field(arg1);
    if(!literal) arg2_=&register_field(arg2);
    result_=&register_field(result);
    arg1_handler_.bind(*arg1_);
    if(arg2_) arg2_handler_.bind(*arg2_);
}
Value& DataMathBinding::register_field(const std::string& name) {
    // RegisterField 100012D0: look up in the scene pool, create a DataValue
    // there when missing; "[n]"/"[a-b]" sizes are not reconstructed.
    if(name.empty() || name.find_first_of("[]")!=name.npos) throw std::invalid_argument("DataMath field name not reconstructed");
    if(auto* existing=pool_.get_field(name)) {
        auto* value=dynamic_cast<Value*>(existing);
        if(!value) throw std::invalid_argument("DataMath field is not a value");
        return *value;
    }
    return dynamic_cast<Value&>(pool_.add(std::make_unique<Value>(name)));
}
void DataMathBinding::update() {
    // onDataChange 10001810 (scalar lane).
    if(lock_) return;
    const auto text=data_math_calculate(operation_,digits_,arg1_->get(),arg2_?arg2_->get():literal_);
    lock_=true;
    try {result_->set(text);} catch(...) {lock_=false;throw;}
    lock_=false;
}
}
