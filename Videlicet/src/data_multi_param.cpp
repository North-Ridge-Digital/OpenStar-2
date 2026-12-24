#include "videlicet/data_multi_param.hpp"
#include "videlicet/container_reference.hpp"
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

namespace videlicet::datapool {
namespace {
using Kind=MultiParamItem::Kind;
double number(const scene::FunctionPlugin& p,std::string_view name,double fallback=0) {
    for(const auto& param:p.parameters) if(param.name==name) {
        if(auto v=std::get_if<bool>(&param.value)) return double(*v);
        if(auto v=std::get_if<std::uint32_t>(&param.value)) return double(*v);
        if(auto v=std::get_if<float>(&param.value)) return double(*v);
        throw std::invalid_argument("invalid DataMultiParam number");
    }
    return fallback;
}
std::string text(const scene::FunctionPlugin& p,std::string_view name,std::string fallback={}) {
    for(const auto& param:p.parameters) if(param.name==name) {
        if(auto v=std::get_if<std::string>(&param.value)) return *v;
        throw std::invalid_argument("invalid DataMultiParam string");
    }
    return fallback;
}
// istream::operator>>(char*) over an istrstream: whitespace-delimited word. Sets `eof` when the
// word runs to the end of the text, which makes every later extraction fail.
bool read_word(std::string_view source,std::size_t& at,bool& eof,std::string& word) {
    if(eof) return false;
    while(at<source.size() && std::isspace(static_cast<unsigned char>(source[at]))) ++at;
    if(at>=source.size()) {eof=true;return false;}
    const auto start=at;
    while(at<source.size() && !std::isspace(static_cast<unsigned char>(source[at]))) ++at;
    word.assign(source.substr(start,at-start));
    if(at>=source.size()) eof=true;
    return true;
}
Kind kind_of(const std::string& type) {
    if(type=="GEOMETRY") return Kind::geometry;
    if(type=="FUNCTION") return Kind::function;
    if(type=="POSITION") return Kind::position;
    if(type=="ROTATION") return Kind::rotation;
    if(type=="SCALING") return Kind::scaling;
    if(type=="CENTER") return Kind::center;
    if(type=="ACTIVE") return Kind::active;
    if(type=="COMMAND") return Kind::command;
    return Kind::ignored;
}
unsigned axes_of(const std::string& name) {
    if(name=="X") return 0;
    if(name=="Y") return 1;
    if(name=="Z") return 2;
    if(name=="XY") return 3;
    if(name=="XZ") return 4;
    if(name=="YZ") return 5;
    return 6;
}
// DataParameter::getXYZData 100012C0; a failed sscanf leaves the untouched components.
void xyz_data(unsigned format,const std::string& data,float& x,float& y,float& z) {
    switch(format) {
    case 0: x=static_cast<float>(std::atof(data.c_str()));break;
    case 1: y=static_cast<float>(std::atof(data.c_str()));break;
    case 2: z=static_cast<float>(std::atof(data.c_str()));break;
    case 3: std::sscanf(data.c_str(),"%f %f",&x,&y);break;
    case 4: std::sscanf(data.c_str(),"%f %f",&x,&z);break;
    case 5: std::sscanf(data.c_str(),"%f %f",&y,&z);break;
    case 6: std::sscanf(data.c_str(),"%f %f %f",&x,&y,&z);break;
    default: break;
    }
}
}
std::vector<MultiParamItem> parse_multi_param_format(std::string_view format) {
    std::vector<MultiParamItem> items;
    std::size_t at=0;bool eof=false;
    while(!eof) {
        std::string type,name,parameter;
        if(!read_word(format,at,eof,type)) break;
        if(type!="IGNORE" && type!="ACTIVE") {
            if(!read_word(format,at,eof,name)) break;
            if(type=="GEOMETRY" || type=="FUNCTION" || type=="COMMAND")
                if(!read_word(format,at,eof,parameter)) break;
        }
        MultiParamItem item;
        item.kind=kind_of(type);item.plugin=name;item.name=parameter;
        if(item.kind==Kind::position || item.kind==Kind::rotation || item.kind==Kind::scaling || item.kind==Kind::center)
            item.format=axes_of(name);
        items.push_back(std::move(item));
    }
    return items;
}
std::string multi_param_trim(std::string_view piece) {
    std::size_t begin=0;
    while(begin<piece.size() && (piece[begin]==' ' || piece[begin]=='\t' || piece[begin]=='\n' || piece[begin]=='\r')) ++begin;
    auto end=piece.size();
    // The trailing trim never removes the first kept character (loop stops at the string start).
    while(end>begin+1 && (piece[end-1]==' ' || piece[end-1]=='\t')) --end;
    return std::string(piece.substr(begin,end-begin));
}
std::vector<std::string> multi_param_split(std::string_view data,char separator,std::size_t parameters) {
    std::vector<std::string> pieces;
    std::size_t at=0;bool more=true;
    while(more && pieces.size()<parameters) {
        const auto found=data.find(separator,at);
        if(found==std::string_view::npos) {pieces.emplace_back(data.substr(at));more=false;}
        else {pieces.emplace_back(data.substr(at,found-at));at=found+1;}
    }
    return pieces;
}
DataMultiParamBinding::DataMultiParamBinding(runtime::Instance& instance,std::size_t index,Structure& scope,ContainerCommand command,FunctionChanged changed)
    :instance_(instance),command_(std::move(command)),changed_(std::move(changed)),handler_([this](auto,auto data){update(data);},{},false) {
    const auto& p=instance.source().function_plugins.at(index);
    if(p.name!="DataMultiParam" || !p.container) throw std::invalid_argument("expected container DataMultiParam");
    if(!p.parameter_channels.empty()) throw std::invalid_argument("animated DataMultiParam parameters not implemented");
    for(auto option:{"IsRemote","UseConvTable"})
        if(number(p,option)) throw std::invalid_argument("nonlocal/converted DataMultiParam unsupported");
    owner_=*p.container;
    if(number(p,"IsOther")) {
        // vizPluginData::getCurrentContainer 100154F0 (see DataKeyFrame in data_driver.cpp).
        const auto which=number(p,"WhichOther");
        if(which==0 || which==1 || which==2) {
            for(int step=0;step<(which==0?1:which==1?2:3);++step) {
                const auto parent=instance.source().containers.at(owner_).parent;
                if(!parent) throw std::invalid_argument("DataMultiParam target has no parent");
                owner_=*parent;
            }
        } else if(which==3) {
            const auto path=text(p,"RemoteContainer");
            if(path.starts_with('#')) throw std::invalid_argument("DataMultiParam remote object id not reconstructed");
            if(const auto target=scene::numeric_container_reference(instance.source(),path)) owner_=*target;
        } else throw std::invalid_argument("unsupported DataMultiParam target");
    }
    // onDataChange: the first character of Separator, a space when the string is empty.
    const auto separator=text(p,"Separator","|");
    separator_=separator.empty()?' ':separator.front();
    items_=parse_multi_param_format(text(p,"Format"));
    for(const auto& item:items_) {
        if(item.kind==Kind::geometry || item.kind==Kind::scaling || item.kind==Kind::center || item.kind==Kind::active)
            throw std::invalid_argument("DataMultiParam GEOMETRY/SCALING/CENTER/ACTIVE parameters not reconstructed (no corpus use)");
        if(item.kind==Kind::command && !command_) throw std::invalid_argument("DataMultiParam COMMAND requires an engine command context");
    }
    const auto field=text(p,"FieldName");
    if(field.empty() || field.find_first_of("/[]:")!=field.npos || field.find('\0')!=field.npos)
        throw std::invalid_argument("DataMultiParam requires a direct FieldName");
    handler_.set_notify_on_change(number(p,"ValChangeNotify")!=0);
    handler_.bind(scope,field);
    handler_.refresh(); // onFunctionInit 10002890: parseFormat, then refresh.
}
void DataMultiParamBinding::update(std::string_view data) {
    if(data.find('\0')!=data.npos) throw std::invalid_argument("NUL in DataMultiParam data");
    if(instance_.removed(owner_)) return; // BASE::valid() fails for a removed container.
    const auto pieces=multi_param_split(data,separator_,items_.size());
    for(std::size_t i=0;i<pieces.size();++i) apply(items_[i],multi_param_trim(pieces[i]));
}
void DataMultiParamBinding::apply(const MultiParamItem& item,const std::string& data) {
    switch(item.kind) {
    case Kind::command:
        // "0 #<id>*<plugin> <name> <data>" through EVEREST::send_command.
        command_(owner_,item.plugin+" "+item.name+" "+data);
        return;
    case Kind::position: {
        auto value=instance_.pose()[owner_].position.value_or(scene::Vec3{});
        xyz_data(item.format,data,value.x,value.y,value.z);
        instance_.set_plugin_position(owner_,value);
        return;
    }
    case Kind::rotation: {
        auto value=instance_.pose()[owner_].rotation.value_or(scene::Vec3{});
        xyz_data(item.format,data,value.x,value.y,value.z);
        instance_.set_plugin_rotation(owner_,value);
        return;
    }
    case Kind::function: {
        // PLUGIN_PARAMETER::Init resolves the registered parameter; an unknown plugin or
        // parameter is invalid and setData returns without doing anything.
        const auto& functions=instance_.source().function_plugins;
        std::optional<std::size_t> target;
        for(std::size_t i=0;i<functions.size();++i)
            if(functions[i].container==owner_ && functions[i].name==item.plugin) {target=i;break;}
        if(!target) return;
        const scene::PluginParameter* declared=nullptr;
        for(const auto& parameter:functions[*target].parameters) if(parameter.name==item.name) {declared=&parameter;break;}
        if(!declared) return;
        // setData formats the converted value and sends "-1 #<id>*FUNCTION*<plugin>*<param> SET <text>";
        // the engine's SET parses that text again according to the stored parameter type.
        char formatted[100];
        if(std::holds_alternative<float>(declared->value)) {
            const float value=static_cast<float>(std::atof(data.c_str()));
            std::snprintf(formatted,sizeof(formatted),"%.4f",double(value));
            instance_.set_function_float(*target,item.name,static_cast<float>(std::atof(formatted)));
        } else if(std::holds_alternative<std::uint32_t>(declared->value) || std::holds_alternative<bool>(declared->value)) {
            const int value=std::atoi(data.c_str());
            if(std::holds_alternative<bool>(declared->value)) instance_.set_function_bool(*target,item.name,value!=0);
            else instance_.set_function_integer(*target,item.name,value);
        } else if(std::holds_alternative<std::string>(declared->value)) {
            if(declared->type==11) instance_.set_function_multiline(*target,item.name,data);
            else instance_.set_function_string(*target,item.name,data);
        } else {
            diagnostics_.push_back("DataMultiParam: FUNCTION "+item.plugin+"*"+item.name+" has an unsupported parameter type; not set");
            return;
        }
        if(changed_) changed_(*target,item.name); // Plugin::command 607C60 runs the changed callback on every SET.
        return;
    }
    default: return; // IGNORE / unknown type: the slot is consumed, nothing is set.
    }
}
}
