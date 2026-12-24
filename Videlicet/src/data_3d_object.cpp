#include "videlicet/data_3d_object.hpp"
#include <stdexcept>

namespace videlicet::datapool {
namespace {
std::string string(const scene::FunctionPlugin& p,std::string_view name) {
    for(const auto& v:p.parameters) if(v.name==name) {
        if(auto s=std::get_if<std::string>(&v.value);s && s->find('\0')==s->npos) return *s;
        throw std::invalid_argument("invalid Data3DObject string parameter: "+std::string(name));
    }
    return {};
}
bool number(const scene::FunctionPlugin& p,std::string_view name) {
    for(const auto& v:p.parameters) if(v.name==name) {
        if(auto n=std::get_if<bool>(&v.value)) return *n;
        if(auto n=std::get_if<std::uint32_t>(&v.value)) return *n!=0;
        throw std::invalid_argument("invalid Data3DObject numeric parameter: "+std::string(name));
    }
    return false;
}
}
std::string data_3d_object_name(const std::string& prefix,const std::string& data,const std::string& suffix) {
    // Every branch of the original concatenation reduces to prefix+data+suffix.
    auto name=prefix+data+suffix;
    while(!name.empty() && name.back()=='\n') name.pop_back();
    if(name.size()>=1000) throw std::invalid_argument("Data3DObject name exceeds its 1000-byte buffer");
    return name;
}
Data3DObjectBinding::Data3DObjectBinding(runtime::Instance& instance,std::size_t index,Structure& scope,ContainerCommand command)
    :command_(std::move(command)),handler_([this](auto,auto data){update(data);},{},false) {
    const auto& p=instance.source().function_plugins.at(index);
    if(p.name!="Data3DObject" || !p.container) throw std::invalid_argument("expected container Data3DObject");
    if(!p.parameter_channels.empty()) throw std::invalid_argument("animated Data3DObject parameters not implemented");
    for(auto option:{"IsRemote","IsOther","UseConvTable"})
        if(number(p,option)) throw std::invalid_argument("unsupported Data3DObject option: "+std::string(option));
    if(!command_) throw std::invalid_argument("Data3DObject requires an engine command context");
    container_=*p.container;
    prefix_=string(p,"Prefix");suffix_=string(p,"Suffix");
    const auto field=string(p,"FieldName");
    if(field.empty()) throw std::invalid_argument("Data3DObject requires a FieldName");
    handler_.set_notify_on_change(number(p,"ValChangeNotify"));
    handler_.bind(scope,field);
    handler_.refresh();
}
void Data3DObjectBinding::update(std::string_view data) {
    if(data.find('\0')!=data.npos) throw std::invalid_argument("NUL in Data3DObject data");
    auto name=data_3d_object_name(prefix_,std::string(data),suffix_);
    // prev_names is keyed by container id; unchanged names send nothing.
    if(previous_ && *previous_==name) return;
    command_(container_,"GEOM SET GEOM*"+name);
    previous_=std::move(name);
}
}
