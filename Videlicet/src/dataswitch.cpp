#include "videlicet/dataswitch.hpp"
#include "datapool_integer.hpp"
#include <stdexcept>

namespace videlicet::datapool {
DataSwitchBinding::DataSwitchBinding(runtime::Instance& instance,std::size_t index,Structure& scope)
    :instance_(instance),handler_([this](auto,auto data){update(data);},{},false) {
    const auto& plugin=instance.source().function_plugins.at(index);
    if(plugin.name!="DataSwitch" || !plugin.container) throw std::invalid_argument("expected container DataSwitch");
    const auto number=[&](std::string_view name)->unsigned {
        for(const auto& p:plugin.parameters) if(p.name==name) {
            if(auto v=std::get_if<bool>(&p.value)) return *v;
            if(auto v=std::get_if<std::uint32_t>(&p.value)) return *v;
            throw std::invalid_argument("invalid DataSwitch option");
        }
        return 0;
    };
    for(auto name:{"IsRemote","IsOther","UseConvTable"})
        if(number(name)) throw std::invalid_argument("unsupported DataSwitch option: "+std::string(name));
    if(!plugin.parameter_channels.empty()) throw std::invalid_argument("animated DataSwitch options not implemented");
    std::string field;
    for(const auto& p:plugin.parameters) if(p.name=="FieldName") {
        if(auto v=std::get_if<std::string>(&p.value)) {field=*v;break;}
        throw std::invalid_argument("invalid DataSwitch FieldName");
    }
    if(field.empty() || field.find_first_of("[]")!=field.npos || field.find('\0')!=field.npos)
        throw std::invalid_argument("DataSwitch requires a scalar field");
    container_=*plugin.container;(void)instance_.visible(container_);
    handler_.set_notify_on_change(number("ValChangeNotify")!=0);
    handler_.bind(scope,field);
}
void DataSwitchBinding::update(std::string_view data) {
    // 10001080 calls atoi then CONTAINER::set_active on the current container.
    instance_.set_visible(container_,detail::integer_prefix(data)!=0);
}
}
