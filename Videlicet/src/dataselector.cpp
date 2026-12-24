#include "videlicet/dataselector.hpp"
#include "datapool_integer.hpp"
#include <cstdlib>

namespace videlicet::datapool {
DataSelectorBinding::DataSelectorBinding(runtime::Instance& instance,std::size_t index,Structure& scope)
    :instance_(instance),handler_([this](auto,auto data){update(data);},{},false) {
    const auto& plugin=instance.source().function_plugins.at(index);
    if(plugin.name!="DataSelector" || !plugin.container) throw std::invalid_argument("expected container DataSelector");
    const auto number=[&](std::string_view name,bool required=false)->unsigned {
        for(const auto& p:plugin.parameters) if(p.name==name) {
            if(auto v=std::get_if<bool>(&p.value)) return *v;
            if(auto v=std::get_if<std::uint32_t>(&p.value)) return *v;
            throw std::invalid_argument("invalid DataSelector option");
        }
        if(required) throw std::invalid_argument("missing DataSelector option: "+std::string(name));
        return 0;
    };
    for(auto name:{"IsRemote","IsOther","UseConvTable"})
        if(number(name)) throw std::invalid_argument("unsupported DataSelector option: "+std::string(name));
    if(number("enableDissolve",true)) throw std::invalid_argument("unsupported DataSelector option: enableDissolve");
    scale_=number("useScale",true)!=0;
    const auto real=[&](std::string_view name,float fallback) {
        for(const auto& p:plugin.parameters) if(p.name==name) {
            if(auto v=std::get_if<float>(&p.value)) return *v;
            throw std::invalid_argument("invalid DataSelector range");
        }
        return fallback;
    };
    data_min_=real("dataMin",0);data_max_=real("dataMax",100);
    if(!plugin.parameter_channels.empty()) throw std::invalid_argument("animated DataSelector options not implemented");
    const auto first=number("firstElement",true);
    if(first>1) throw std::invalid_argument("invalid DataSelector firstElement");
    one_based_=first==1;until_=number("selectUntil",true)!=0;
    std::string field;
    for(const auto& p:plugin.parameters) if(p.name=="FieldName") {
        if(auto v=std::get_if<std::string>(&p.value)) {field=*v;break;}
        throw std::invalid_argument("invalid DataSelector FieldName");
    }
    if(field.empty() || field.find_first_of("[]")!=field.npos || field.find('\0')!=field.npos)
        throw std::invalid_argument("DataSelector requires a scalar field");
    container_=*plugin.container;
    for(auto child:instance.source().containers.at(container_).children) (void)instance_.visible(child);
    handler_.set_notify_on_change(number("ValChangeNotify")!=0);
    handler_.bind(scope,field);
}
void DataSelectorBinding::update(std::string_view data) {
    // DataSelector.evp 100019a0: immediate unscaled direct-child activation.
    const auto& children=instance_.source().containers.at(container_).children;
    if(children.empty()) return;
    if(scale_) {
        // onDataChange 100019A0 with useScale: atof(data) is mapped from dataMin..dataMax onto the child
        // index 0..count-1; firstElement and the -1/-2 codes do not apply. Reversed limits mirror the scale.
        const std::string text(data);
        const float x=static_cast<float>(std::atof(text.c_str()));
        const bool reversed=data_min_>data_max_;
        const double low=reversed?data_max_:data_min_,high=reversed?data_min_:data_max_,count=double(children.size());
        std::int64_t index;
        if(low<x) {
            if(high>x) index=static_cast<std::int64_t>(reversed?(high-x)/(high-low)*count:(double(x)-low)/(high-low)*count);
            else index=reversed?0:std::int64_t(children.size())-1;
        } else index=reversed?std::int64_t(children.size())-1:0;
        for(std::size_t i=0;i<children.size();++i)
            instance_.set_visible(children[i],static_cast<std::int64_t>(i)==index || (until_ && static_cast<std::int64_t>(i)<index));
        return;
    }
    const auto value=detail::integer_prefix(data);
    const bool none=one_based_?value==0:value==-2;
    const bool all=value==-1;
    // Original x86 decrement wraps in the signed-minimum corner case.
    const auto target=static_cast<std::int32_t>(static_cast<std::uint32_t>(value)-(one_based_?1u:0u));
    for(std::size_t i=0;i<children.size();++i)
        instance_.set_visible(children[i],!none && (all || static_cast<std::int64_t>(i)==target ||
            (until_ && static_cast<std::int64_t>(i)<target)));
}
}
